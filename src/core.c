#include "virtuasaturn/core.h"
#include "cd.h"
#include "onchip.h"
#include "retail.h"
#include "scsp.h"
#include "scu.h"
#include "smpc.h"
#include "sh2.h"
#include "vdp2.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define DIAGNOSTIC_MEMORY_CAPACITY ((size_t)VS_DIAGNOSTIC_MEMORY_CAPACITY)
#define VDP2_VRAM_CAPACITY ((size_t)0x00040000)
#define VDP2_REGISTER_CAPACITY ((size_t)0x00000100)
/* Both cache-through aliases of the VDP2 register block; shared by the offset,
 * window and discovery-predicate helpers. */
static const uint32_t vdp2_register_bases[] = {
    UINT32_C(0x05f80000), UINT32_C(0x25f80000)
};
#define VDP2_REGISTER_BASE_COUNT \
    (sizeof(vdp2_register_bases) / sizeof(vdp2_register_bases[0]))
#define VIDEO_FRAME_WIDTH UINT32_C(320)
#define VIDEO_FRAME_HEIGHT UINT32_C(224)
#define VIDEO_FRAME_ROW_BYTES ((size_t)640)
#define VIDEO_FRAME_CAPACITY (VIDEO_FRAME_ROW_BYTES * (size_t)VIDEO_FRAME_HEIGHT)
#define VIDEO_FRAME_QUANTUM UINT64_C(1024)

enum {
    VIDEO_FRAME_NONE = 0,
    VIDEO_FRAME_AVAILABLE = 1,
    VIDEO_FRAME_UNSUPPORTED = 2
};

typedef struct {
    vs_guest_fault_kind kind;
    uint32_t pc;
    uint32_t opcode;
    uint32_t address;
    uint32_t opcode_valid;
    uint32_t address_valid;
} vs_guest_fault;

struct vs_instance {
    vs_profile_id profile_id;
    uint64_t reset_generation;
    uint8_t memory[VS_DIAGNOSTIC_MEMORY_CAPACITY];
    uint8_t direct_load_ram[VS_DIRECT_LOAD_RAM_CAPACITY];
    /* Retail-only backing buffers (Phase 69). They are allocated by
     * vs_retail_create and stay NULL for profiles 1-12, so no ~3 MiB is
     * embedded in every instance. free(NULL) keeps the non-retail paths
     * unchanged. */
    uint8_t *retail_bios;
    uint8_t *retail_workram_low;
    uint8_t *retail_workram_high;
    uint8_t *retail_sound_ram;
    uint8_t vdp2_vram[VDP2_VRAM_CAPACITY];
    uint8_t vdp2_registers[VDP2_REGISTER_CAPACITY];
    uint8_t video_frame[VIDEO_FRAME_CAPACITY];
    uint8_t graphics_frames[2][VIDEO_FRAME_CAPACITY];
    /* The NBG1 pre-render target: a fixed heap array in the calloc'd instance,
     * never sized from guest data and never part of the copy set. */
    uint8_t graphics_nbg1_plane[VIDEO_FRAME_CAPACITY];
    uint32_t graphics_published, graphics_pixel, graphics_display, graphics_background;
    uint32_t graphics_tile_mode;
    uint32_t graphics_prina;
    uint32_t graphics_prina_nbg1;
    uint32_t graphics_background_nbg1;
    uint32_t graphics_sptype;
    uint32_t graphics_sprite_sptype;
    uint32_t graphics_sprite_offset;
    uint64_t video_frame_id;
    uint32_t video_frame_availability;
    uint8_t workram[256];
    uint8_t vram[256];
    uint8_t pad[4];
    vs_cpu cpus[2];
    uint64_t diagnostic_ticks;
    uint64_t instructions;
    vs_graphics_work_info graphics_work;
    uint8_t vdp1_vram[0x80000];
    uint8_t vdp1_surfaces[2][0x40000];
    uint8_t vdp1_registers[0x12];
    uint16_t vdp1_command[16], vdp1_pending;
    uint32_t vdp1_word, vdp1_source, vdp1_width, vdp1_height;
    uint32_t vdp1_next_command_address;
    /* Profile-12 one-level call slot: the resume address (call-site + 0x20H)
     * and a separate valid bit, because a stored address cannot be told apart
     * from "no call in flight" by its value alone. Cleared at every run
     * boundary. */
    uint32_t vdp1_return_address;
    uint32_t vdp1_return_valid;
    uint32_t vdp1_x, vdp1_y, vdp1_pixel, vdp1_end_codes;
    uint32_t vdp1_erase_x, vdp1_erase_y, vdp1_erase_width, vdp1_erase_height;
    uint32_t vdp1_erase_pixel;
    uint16_t vdp1_erase_fill;
    uint32_t fault_device;
    vs_guest_fault_kind data_access_fault;
    uint32_t data_fault_address;
    vs_guest_fault fault;
    uint32_t fault_cpu;
    vs_fault_event fault_events[VS_FAULT_EVENT_RING_CAPACITY];
    uint32_t fault_event_count;
    uint32_t image_loaded;
    vs_input_event inputs[VS_SHARED_INPUT_CAPACITY];
    size_t input_count;
    uint32_t logical_buttons;
    uint32_t smpc_snapshot;
    uint64_t smpc_due;
    uint8_t smpc_ireg[3];
    uint8_t smpc_oreg[4];
    uint8_t smpc_sr;
    uint8_t smpc_sf;
    uint32_t smpc_pending;
    vs_scu_transfer transfer;
    uint32_t transfer_pending;
    vs_media_info media;
    uint64_t last_request_id;
    vs_media_ticket pending_ticket;
    vs_media_ticket ready_ticket;
    uint32_t media_pending;
    uint32_t media_ready;
    uint8_t media_bytes[VS_MEDIA_SECTOR_BYTES * VS_MEDIA_REQUEST_SECTORS];
    vs_scsp scsp;
    vs_scu scu;
    vs_smpc smpc;
    vs_onchip onchip;
    vs_vdp2 vdp2;
    /* Retail-only HLE CD block (Phase 73). The instance is calloc'd, so
     * profiles 1-12 carry a zeroed block and never reach it. */
    vs_cd cd;
};

static const vs_profile_info direct_diagnostic_profile = {
    "direct-diagnostic",
    "Sega Saturn target; bounded SH-2 diagnostic subset only; hardware unqualified",
    "unqualified",
    "unqualified",
    "unqualified",
    "direct diagnostic injection (copied images and bounded SH-2 subset; retail IPL/firmware/disc boot unavailable)",
    "no media support implemented",
    "unqualified",
    UINT32_C(0),
    UINT32_C(0),
    UINT32_C(0)
};

static int is_audio_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_AUDIO;
}

/* Profile 6 is provisional and built on profile 4: every graphics path, no audio.
 * Profile 7 is built on profile 6, so it inherits every profile-6 path. Profile 8
 * is built on profile 7, and profile 9 on profile 8, so each inherits every path
 * of the profile below it. Profile 10 is built on profile 9, and profile 11 is
 * built on profile 10. Profile 12 is built on profile 11. */
static int is_sh2_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2 ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_TILE ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH;
}

/* Profiles 7, 8, 9, 10, 11 and 12 own the colour-RAM window; this is the tile gate,
 * not the profile-6 inheritance predicate. */
static int is_tile_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_TILE ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH;
}

/* Profiles 8, 9, 10, 11 and 12 are the indexed-sprite profiles. The command
 * admission, the 4bpp source decode for profiles 8-11 and the profile-12 8bpp
 * split, the raw-word surface and the live-CRAM composition branches are gated
 * on this predicate so profiles 1-7 keep their RGB555 draw behavior. */
static int is_indexed_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH;
}

/* Profile 12 is the breadth profile: it shares the indexed and command
 * predicates but decodes 8bpp colour-bank sprites, one 16-bit source word per
 * dot. This exact-equality predicate gates every profile-12-only branch so
 * profiles 8-11 keep the inherited 4bpp path byte-identical. */
static int is_breadth_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH;
}

/* Profiles 9, 10, 11 and 12: admit the JP control flow, CMDLINK and the decode-time
 * next-command address. Profiles 1-8 keep the flat single-list behavior. */
static int is_command_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH;
}

/* Profile 5 is profile 4 plus the SCSP stream seam, so it shares every graphics path. */
static int is_graphics_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_GRAPHICS || is_audio_profile(profile_id) ||
           is_sh2_profile(profile_id);
}

static int is_direct_load_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD || is_graphics_profile(profile_id);
}

static int profile_exists(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_DIAGNOSTIC ||
           profile_id == VS_PROFILE_SHARED_DIAGNOSTIC || is_direct_load_profile(profile_id);
}

/* Retail is an internal-only instance, not a public profile. Exact equality
 * only; profile_exists deliberately excludes it and every other predicate is
 * left unchanged so profiles 1-12 keep their behavior. */
static int is_retail_profile(vs_profile_id profile_id)
{
    return profile_id == VS_RETAIL_PROFILE;
}

/* Profiles 10, 11 and 12 routing gate: the four SH-2 data/fetch alignment and range
 * faults are delivered to the vector-9 address-error handler (VBR+0x24) on
 * profiles 10, 11 and 12 only. Profiles 1-9 keep their typed terminal fault. Vector
 * 10 stays unrouted (D-01, D-11). */
int vs_core_address_error_routing(const vs_instance *instance)
{
    return instance != NULL &&
           (instance->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR ||
            instance->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 ||
            instance->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH);
}

static void clear_media_work(vs_instance *instance)
{
    instance->media_pending = 0;
    instance->media_ready = 0;
    instance->pending_ticket = (vs_media_ticket){0};
    instance->ready_ticket = (vs_media_ticket){0};
    (void)memset(instance->media_bytes, 0, sizeof(instance->media_bytes));
}

static int media_ticket_equal(const vs_media_ticket *a, const vs_media_ticket *b)
{
    return memcmp(a->media_id, b->media_id, sizeof(a->media_id)) == 0 &&
           a->mount_generation == b->mount_generation && a->request_id == b->request_id &&
           a->first_sector == b->first_sector && a->sector_count == b->sector_count;
}

vs_status vs_instance_media_replace(vs_instance *instance, const vs_media_descriptor *descriptor)
{
    vs_media_info candidate = {0};
    uint64_t previous_end = 0;
    if (instance == NULL || descriptor == NULL || descriptor->tracks == NULL)
        return VS_INVALID_ARGUMENT;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return VS_UNSUPPORTED;
    if (descriptor->kind != VS_MEDIA_AUTHORED_BLOCKS) return VS_UNSUPPORTED;
    if (descriptor->track_count == 0) return VS_INVALID_ARGUMENT;
    if (descriptor->track_count > VS_MEDIA_TRACK_CAPACITY) return VS_LIMIT_EXCEEDED;
    for (size_t n = 0; n < descriptor->track_count; ++n) {
        const vs_media_track track = descriptor->tracks[n];
        if (track.sector_count == 0) return VS_INVALID_ARGUMENT;
        if (track.sector_count > UINT64_MAX - track.first_sector) return VS_OVERFLOW;
        if (n != 0 && track.first_sector < previous_end) return VS_INVALID_ARGUMENT;
        if (track.sector_count > UINT64_MAX - candidate.total_sectors) return VS_OVERFLOW;
        candidate.total_sectors += track.sector_count;
        candidate.tracks[n] = track;
        previous_end = track.first_sector + track.sector_count;
    }
    if (candidate.total_sectors > VS_MEDIA_SECTOR_CAPACITY) return VS_LIMIT_EXCEEDED;
    if (instance->media.mount_generation == UINT64_MAX) return VS_OVERFLOW;
    candidate.mounted = 1;
    candidate.mount_generation = instance->media.mount_generation + 1;
    candidate.track_count = descriptor->track_count;
    (void)memcpy(candidate.media_id, descriptor->media_id, sizeof(candidate.media_id));
    instance->media = candidate;
    clear_media_work(instance);
    return VS_OK;
}

vs_status vs_instance_media_eject(vs_instance *instance)
{
    uint64_t generation;
    if (instance == NULL) return VS_INVALID_ARGUMENT;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return VS_UNSUPPORTED;
    if (!instance->media.mounted) return VS_OK;
    if (instance->media.mount_generation == UINT64_MAX) return VS_OVERFLOW;
    generation = instance->media.mount_generation + 1;
    instance->media = (vs_media_info){0};
    instance->media.mount_generation = generation;
    clear_media_work(instance);
    return VS_OK;
}

vs_status vs_instance_media_get(const vs_instance *instance, vs_media_info *out_info)
{
    if (instance == NULL || out_info == NULL) return VS_INVALID_ARGUMENT;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return VS_UNSUPPORTED;
    *out_info = instance->media;
    return VS_OK;
}

vs_status vs_instance_media_request(vs_instance *instance, uint64_t first_sector,
                                    uint64_t sector_count, vs_media_ticket *out_ticket)
{
    vs_media_ticket ticket = {0};
    int mapped = 0;
    if (instance == NULL || out_ticket == NULL) return VS_INVALID_ARGUMENT;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return VS_UNSUPPORTED;
    if (sector_count == 0) return VS_INVALID_ARGUMENT;
    if (sector_count > VS_MEDIA_REQUEST_SECTORS) return VS_LIMIT_EXCEEDED;
    if (sector_count > UINT64_MAX - first_sector) return VS_OVERFLOW;
    if (!instance->media.mounted) return VS_NOT_READY;
    for (size_t n = 0; n < instance->media.track_count; ++n) {
        const vs_media_track track = instance->media.tracks[n];
        if (first_sector >= track.first_sector &&
            first_sector + sector_count <= track.first_sector + track.sector_count) mapped = 1;
    }
    if (!mapped) return VS_INVALID_ARGUMENT;
    if (instance->media_pending) return VS_LIMIT_EXCEEDED;
    if (instance->last_request_id == UINT64_MAX) return VS_OVERFLOW;
    (void)memcpy(ticket.media_id, instance->media.media_id, sizeof(ticket.media_id));
    ticket.mount_generation = instance->media.mount_generation;
    ticket.request_id = instance->last_request_id + 1;
    ticket.first_sector = first_sector;
    ticket.sector_count = sector_count;
    instance->last_request_id = ticket.request_id;
    instance->pending_ticket = ticket;
    instance->media_pending = 1;
    *out_ticket = ticket;
    return VS_OK;
}

vs_status vs_instance_media_supply(vs_instance *instance, const vs_media_ticket *ticket,
                                   const uint8_t *bytes, size_t size)
{
    if (instance == NULL || ticket == NULL || bytes == NULL) return VS_INVALID_ARGUMENT;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return VS_UNSUPPORTED;
    if (!instance->media_pending) return VS_NOT_READY;
    if (!media_ticket_equal(ticket, &instance->pending_ticket)) return VS_INVALID_ARGUMENT;
    if (size != (size_t)ticket->sector_count * VS_MEDIA_SECTOR_BYTES) return VS_INVALID_ARGUMENT;
    (void)memcpy(instance->media_bytes, bytes, size);
    instance->ready_ticket = instance->pending_ticket;
    instance->media_ready = 1;
    instance->media_pending = 0;
    instance->pending_ticket = (vs_media_ticket){0};
    return VS_OK;
}

vs_status vs_instance_media_read(const vs_instance *instance, const vs_media_ticket *ticket,
                                 uint8_t *destination, size_t capacity, size_t *out_size)
{
    size_t size;
    if (instance == NULL || ticket == NULL || destination == NULL || out_size == NULL)
        return VS_INVALID_ARGUMENT;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return VS_UNSUPPORTED;
    if (!instance->media_ready) return VS_NOT_READY;
    if (!media_ticket_equal(ticket, &instance->ready_ticket)) return VS_INVALID_ARGUMENT;
    size = (size_t)instance->ready_ticket.sector_count * VS_MEDIA_SECTOR_BYTES;
    if (capacity < size) return VS_LIMIT_EXCEEDED;
    (void)memcpy(destination, instance->media_bytes, size);
    *out_size = size;
    return VS_OK;
}

static int memory_range_valid(uint32_t address, size_t size)
{
    if ((uint64_t)address > (uint64_t)DIAGNOSTIC_MEMORY_CAPACITY) {
        return 0;
    }
    return size <= DIAGNOSTIC_MEMORY_CAPACITY - (size_t)address;
}

vs_status vs_instance_backup_import(vs_instance *instance, const uint8_t *bytes, size_t size)
{
    if (instance == NULL || (bytes == NULL && size != 0)) return VS_INVALID_ARGUMENT;
    return VS_UNSUPPORTED;
}

vs_status vs_instance_backup_export(const vs_instance *instance, uint8_t *destination,
                                    size_t capacity, size_t *out_size)
{
    if (instance == NULL || out_size == NULL || (destination == NULL && capacity != 0))
        return VS_INVALID_ARGUMENT;
    return VS_UNSUPPORTED;
}

vs_status vs_instance_snapshot_capture(const vs_instance *instance, uint8_t *destination,
                                       size_t capacity, size_t *out_size)
{
    if (instance == NULL || out_size == NULL || (destination == NULL && capacity != 0))
        return VS_INVALID_ARGUMENT;
    return VS_UNSUPPORTED;
}

vs_status vs_instance_snapshot_restore(vs_instance *instance, const uint8_t *bytes, size_t size)
{
    if (instance == NULL || (bytes == NULL && size != 0)) return VS_INVALID_ARGUMENT;
    return VS_UNSUPPORTED;
}

static uint16_t read_u16_be(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);
}

static uint32_t read_u32_be(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
           ((uint32_t)bytes[2] << 8) | (uint32_t)bytes[3];
}

static void write_u16_be(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)(value >> 8);
    bytes[1] = (uint8_t)value;
}

static void write_u32_be(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value >> 24);
    bytes[1] = (uint8_t)(value >> 16);
    bytes[2] = (uint8_t)(value >> 8);
    bytes[3] = (uint8_t)value;
}

static uint16_t vdp2_register_word(const vs_instance *instance, size_t offset)
{
    return read_u16_be(instance->vdp2_registers + offset);
}

/* Profile 6 cycle tuple: derived from the primary VDP2 manual tables, recorded in
 * docs/qualification.md "Profile 6 cycle tuple decision" (Result A). Four NBG0 bitmap
 * reads in T0-T3, no access in T4-T7, and bank B set to no access (offsets 018 and 01A,
 * writable for profiles 6 and 7). Profiles 3-5 keep 44EF/FFFF.
 * Phase 28: profile 7 inherits this profile-6 bitmap tuple because is_sh2_profile
 * now includes 7; Phase 29 adds the CHCTLA==0x0000 tile tuple branch. */
#define VDP2_P6_CYCA0L UINT16_C(0x4444)
#define VDP2_P6_CYCA0U UINT16_C(0xffff)
#define VDP2_P6_CYCB0L UINT16_C(0xffff)
#define VDP2_P6_CYCB0U UINT16_C(0xffff)

static int vdp2_configuration_admitted(const vs_instance *instance)
{
    static const struct {
        size_t offset;
        uint16_t value;
    } expected[] = {
        {0x000U, UINT16_C(0x8000)}, /* TVMD */
        {0x00eU, UINT16_C(0x0000)}, /* RAMCTL: unsplit A/B */
        {0x010U, UINT16_C(0x44ef)}, /* CYCA0L */
        {0x012U, UINT16_C(0xffff)}, /* CYCA0U */
        {0x020U, UINT16_C(0x0101)}, /* BGON: NBG0 and opaque RGB */
        {0x028U, UINT16_C(0x0032)}, /* CHCTLA: 512x256 RGB555 bitmap */
        {0x03cU, UINT16_C(0x0000)}, /* MPOFN: base zero */
        {0x070U, UINT16_C(0x0000)}, /* SCXIN0 */
        {0x072U, UINT16_C(0x0000)}, /* SCXDN0 */
        {0x074U, UINT16_C(0x0000)}, /* SCYIN0 */
        {0x076U, UINT16_C(0x0000)}, /* SCYDN0 */
        {0x078U, UINT16_C(0x0001)}, /* ZMXIN0 */
        {0x07aU, UINT16_C(0x0000)}, /* ZMXDN0 */
        {0x07cU, UINT16_C(0x0001)}, /* ZMYIN0 */
        {0x07eU, UINT16_C(0x0000)}, /* ZMYDN0 */
        {0x0f8U, UINT16_C(0x0001)}  /* PRINA: NBG0 priority */
    };

    const int profile6 = is_sh2_profile(instance->profile_id);
    const int indexed = is_indexed_profile(instance->profile_id);

    for (size_t index = 0U; index < sizeof(expected) / sizeof(expected[0]); ++index) {
        uint16_t want = expected[index].value;
        if (profile6 && expected[index].offset == 0x010U) want = VDP2_P6_CYCA0L;
        if (profile6 && expected[index].offset == 0x012U) want = VDP2_P6_CYCA0U;
        /* Profile 8 admits the whole PRINA word only in 0..7. The comparison is
         * on the whole word so the reserved higher nibbles cannot be silently
         * accepted: a store of 0x0010 passes the write mask but is refused here.
         * Profiles 1-7 keep the exact PRINA==0x0001 expectation. */
        if (indexed && expected[index].offset == 0x0f8U) {
            if (vdp2_register_word(instance, 0x0f8U) > UINT16_C(7)) return 0;
            continue;
        }
        if (vdp2_register_word(instance, expected[index].offset) != want) {
            return 0;
        }
    }
    if (profile6 && (vdp2_register_word(instance, 0x018U) != VDP2_P6_CYCB0L ||
                     vdp2_register_word(instance, 0x01aU) != VDP2_P6_CYCB0U)) {
        return 0;
    }
    return 1;
}

/* Profile 7 tile tuple, selected by CHCTLA 0x0000 (cell, 16 colours, 1x1). The
 * pinned values come from docs/tile-profile.md; 04EF/FFFF is the cell-mode cycle
 * tuple (44EF is the bitmap tuple and is never a tile fallback). SCXIN0/SCXDN0/
 * SCYIN0/SCYDN0 are free (integer scroll), so they are not pinned here. */
static int vdp2_tile_configuration_admitted(const vs_instance *instance)
{
    static const struct {
        size_t offset;
        uint16_t value;
    } expected[] = {
        {0x000U, UINT16_C(0x8000)}, /* TVMD: display on */
        {0x00eU, UINT16_C(0x0000)}, /* RAMCTL: mode 0 */
        {0x010U, UINT16_C(0x04ef)}, /* CYCA0L: one PN + one CG read */
        {0x012U, UINT16_C(0xffff)}, /* CYCA0U */
        {0x018U, UINT16_C(0xffff)}, /* CYCB0L */
        {0x01aU, UINT16_C(0xffff)}, /* CYCB0U */
        {0x020U, UINT16_C(0x0001)}, /* BGON: N0ON, N0TPON clear */
        {0x028U, UINT16_C(0x0000)}, /* CHCTLA: 16-colour cell, 1x1 */
        {0x030U, VS_VDP2_ADMITTED_PNCN0}, /* PNCN0: one word, supplements clear */
        {0x03aU, UINT16_C(0x0000)}, /* PLSZ: 1x1 page */
        {0x03cU, UINT16_C(0x0000)}, /* MPOFN: map offset 0 */
        {0x040U, UINT16_C(0x0000)}, /* MPABN0: plane A map 0 */
        {0x042U, UINT16_C(0x0000)}, /* MPCDN0 */
        {0x078U, UINT16_C(0x0001)}, /* ZMXIN0: zoom 1.0 */
        {0x07aU, UINT16_C(0x0000)}, /* ZMXDN0 */
        {0x07cU, UINT16_C(0x0001)}, /* ZMYIN0 */
        {0x07eU, UINT16_C(0x0000)}, /* ZMYDN0 */
        {0x0e4U, UINT16_C(0x0000)}, /* CRAOFA: offset 0 */
        {0x0f8U, UINT16_C(0x0001)}  /* PRINA: priority 1 */
    };

    if (!is_tile_profile(instance->profile_id)) return 0;
    const int indexed = is_indexed_profile(instance->profile_id);
    for (size_t index = 0U; index < sizeof(expected) / sizeof(expected[0]); ++index) {
        /* Profile 8 admits the whole PRINA word only in 0..7 (see the bitmap
         * tuple above); profile 7 keeps the exact PRINA==0x0001 expectation. */
        if (indexed && expected[index].offset == 0x0f8U) {
            if (vdp2_register_word(instance, 0x0f8U) > UINT16_C(7)) return 0;
            continue;
        }
        if (vdp2_register_word(instance, expected[index].offset) != expected[index].value) return 0;
    }
    return 1;
}

/* Profile 11's NBG1 plane-A PNT base: the 6-bit MPABN1 map number plus the
 * 3-bit MPOFN NBG1 offset, times the 0x2000 map unit (1x1 page, one-word PNT,
 * 1x1 cells). The render's vram_capacity check stays the backstop. */
static uint32_t nbg1_pnt_base(const vs_instance *m)
{
    const uint32_t map = (uint32_t)(vdp2_register_word(m, 0x044U) & UINT16_C(0x3f));
    const uint32_t offset = (uint32_t)((vdp2_register_word(m, 0x03cU) >> 4U) & UINT16_C(0x7));
    return (map + offset) * UINT32_C(0x2000);
}

/* Profile 11's dual-plane tuple: N1ON=1 requires the candidate NBG1 cycle codes
 * (CYCA0L 0x0415 / CYCA0U 0xEFFF) and the full two-plane register set. MPABN1 is
 * the plane's own PNT base, so it stays free; MPOFN is pinned 0 because the map
 * unit already carries the base. */
static int vdp2_nbg1_dual_plane_configuration_admitted(const vs_instance *m)
{
    static const struct {
        size_t offset;
        uint16_t value;
    } expected[] = {
        {0x000U, UINT16_C(0x8000)}, /* TVMD: display on */
        {0x00eU, UINT16_C(0x0000)}, /* RAMCTL: unsplit A/B */
        {0x010U, UINT16_C(0x0415)}, /* CYCA0L: NBG0 PN/CG, NBG1 PN/CG */
        {0x012U, UINT16_C(0xefff)}, /* CYCA0U */
        {0x018U, UINT16_C(0xffff)}, /* CYCB0L */
        {0x01aU, UINT16_C(0xffff)}, /* CYCB0U */
        {0x028U, UINT16_C(0x0000)}, /* CHCTLA: 16-colour cell, 1x1 */
        {0x030U, VS_VDP2_ADMITTED_PNCN0}, /* PNCN0: one word */
        {0x032U, VS_VDP2_ADMITTED_PNCN0}, /* PNCN1: one word */
        {0x03aU, UINT16_C(0x0000)}, /* PLSZ: 1x1 page on both planes */
        {0x03cU, UINT16_C(0x0000)}, /* MPOFN: offset 0 */
        {0x040U, UINT16_C(0x0000)}, /* MPABN0: plane A map 0 */
        {0x042U, UINT16_C(0x0000)}, /* MPCDN0 */
        {0x046U, UINT16_C(0x0000)}, /* MPCDN1 */
        {0x078U, UINT16_C(0x0001)}, /* ZMXIN0: zoom 1.0 */
        {0x07aU, UINT16_C(0x0000)}, /* ZMXDN0 */
        {0x07cU, UINT16_C(0x0001)}, /* ZMYIN0 */
        {0x07eU, UINT16_C(0x0000)}, /* ZMYDN0 */
        {0x088U, UINT16_C(0x0001)}, /* ZMXIN1: zoom 1.0 */
        {0x08aU, UINT16_C(0x0000)}, /* ZMXDN1 */
        {0x08cU, UINT16_C(0x0001)}, /* ZMYIN1 */
        {0x08eU, UINT16_C(0x0000)}, /* ZMYDN1 */
        {0x0e4U, UINT16_C(0x0000)}  /* CRAOFA: offset 0 */
    };
    const uint16_t bg = vdp2_register_word(m, 0x020U);

    if (bg != UINT16_C(0x0002) && bg != UINT16_C(0x0003)) return 0;
    for (size_t index = 0U; index < sizeof(expected) / sizeof(expected[0]); ++index) {
        if (vdp2_register_word(m, expected[index].offset) != expected[index].value) return 0;
    }
    return 1;
}

static void publish_vdp2_frame(vs_instance *instance)
{
    const uint16_t tvmd = vdp2_register_word(instance, 0x000U);
    const uint16_t bgon = vdp2_register_word(instance, 0x020U);

    instance->video_frame_id = instance->diagnostic_ticks / VIDEO_FRAME_QUANTUM;
    if ((tvmd & UINT16_C(0x8000)) == 0U || (bgon & UINT16_C(0x0001)) == 0U) {
        (void)memset(instance->video_frame, 0, sizeof(instance->video_frame));
        instance->video_frame_availability = VIDEO_FRAME_AVAILABLE;
        return;
    }
    if (!vdp2_configuration_admitted(instance)) {
        instance->video_frame_availability = VIDEO_FRAME_UNSUPPORTED;
        return;
    }

    for (size_t y = 0U; y < (size_t)VIDEO_FRAME_HEIGHT; ++y) {
        const uint8_t *source = instance->vdp2_vram + y * 1024U;
        uint8_t *destination = instance->video_frame + y * VIDEO_FRAME_ROW_BYTES;
        for (size_t x = 0U; x < (size_t)VIDEO_FRAME_WIDTH; ++x) {
            const uint16_t rgb555 = (uint16_t)(read_u16_be(source + x * 2U) & UINT16_C(0x7fff));
            write_u16_be(destination + x * 2U, rgb555);
        }
    }
    instance->video_frame_availability = VIDEO_FRAME_AVAILABLE;
}

static int output_ranges_overlap(const void *first, size_t first_size,
                                 const void *second, size_t second_size)
{
    const uintptr_t first_start = (uintptr_t)first;
    const uintptr_t second_start = (uintptr_t)second;
    uintptr_t first_end;
    uintptr_t second_end;

    if (first_start > UINTPTR_MAX - first_size || second_start > UINTPTR_MAX - second_size) {
        return 1;
    }
    first_end = first_start + first_size;
    second_end = second_start + second_size;
    return first_start < second_end && second_start < first_end;
}

static void clear_execution_state(vs_instance *instance)
{
    clear_media_work(instance);
    (void)memset(instance->memory, 0, sizeof(instance->memory));
    (void)memset(instance->workram, 0, sizeof(instance->workram));
    if (is_direct_load_profile(instance->profile_id)) {
        (void)memset(instance->direct_load_ram, 0, sizeof(instance->direct_load_ram));
    }
    /* Retail reset clears the three RAM regions. The BIOS buffer is never
     * cleared here: vs_retail_reset reads the reset vector from it after
     * vs_instance_reset returns. */
    if (is_retail_profile(instance->profile_id)) {
        (void)memset(instance->retail_workram_low, 0, VS_RETAIL_WORKRAM_CAPACITY);
        (void)memset(instance->retail_workram_high, 0, VS_RETAIL_WORKRAM_CAPACITY);
        (void)memset(instance->retail_sound_ram, 0, VS_RETAIL_SOUND_RAM_CAPACITY);
    }
    (void)memset(instance->vdp2_vram, 0, sizeof(instance->vdp2_vram));
    (void)memset(instance->vdp2_registers, 0, sizeof(instance->vdp2_registers));
    (void)memset(instance->video_frame, 0, sizeof(instance->video_frame));
    (void)memset(instance->graphics_frames, 0, sizeof(instance->graphics_frames));
    (void)memset(instance->graphics_nbg1_plane, 0, sizeof(instance->graphics_nbg1_plane));
    instance->graphics_published = instance->graphics_pixel = 0;
    instance->graphics_display = instance->graphics_background = 0;
    instance->graphics_tile_mode = 0;
    instance->graphics_prina = 0;
    instance->graphics_prina_nbg1 = 0;
    instance->graphics_background_nbg1 = 0;
    instance->graphics_sptype = 0;
    instance->graphics_sprite_sptype = 0;
    instance->graphics_sprite_offset = 0;
    instance->video_frame_id = UINT64_C(0);
    instance->video_frame_availability = VIDEO_FRAME_NONE;
    (void)memset(instance->vram, 0, sizeof(instance->vram));
    (void)memset(instance->pad, 0, sizeof(instance->pad));
    (void)memset(instance->cpus, 0, sizeof(instance->cpus));
    instance->diagnostic_ticks = UINT64_C(0);
    instance->fault = (vs_guest_fault){0};
    instance->image_loaded = UINT32_C(0);
    instance->instructions = 0;
    instance->graphics_work = (vs_graphics_work_info){0};
    instance->graphics_work.drawing_surface = 1;
    memset(instance->vdp1_vram, 0, sizeof instance->vdp1_vram);
    memset(instance->vdp1_surfaces, 0, sizeof instance->vdp1_surfaces);
    memset(instance->vdp1_registers, 0, sizeof instance->vdp1_registers);
    memset(instance->vdp1_command, 0, sizeof instance->vdp1_command);
    instance->vdp1_pending = instance->vdp1_erase_fill = 0;
    instance->vdp1_word = instance->vdp1_source = instance->vdp1_width = instance->vdp1_height = 0;
    instance->vdp1_next_command_address = 0;
    instance->vdp1_return_address = instance->vdp1_return_valid = 0;
    instance->vdp1_x = instance->vdp1_y = instance->vdp1_pixel = instance->vdp1_end_codes = 0;
    instance->vdp1_erase_x = instance->vdp1_erase_y = instance->vdp1_erase_width = 0;
    instance->vdp1_erase_height = instance->vdp1_erase_pixel = 0;
    instance->fault_device = 0;
    instance->data_access_fault = VS_GUEST_FAULT_NONE;
    instance->data_fault_address = 0;
    instance->fault_cpu = 0;
    instance->fault_event_count = 0;
    (void)memset(instance->fault_events, 0, sizeof(instance->fault_events));
    (void)memset(instance->inputs, 0, sizeof(instance->inputs));
    instance->input_count = 0;
    instance->logical_buttons = 0;
    instance->smpc_snapshot = 0;
    instance->smpc_due = 0;
    instance->smpc_pending = 0;
    instance->smpc_sr = instance->smpc_sf = 0;
    (void)memset(instance->smpc_ireg, 0, sizeof(instance->smpc_ireg));
    (void)memset(instance->smpc_oreg, 0, sizeof(instance->smpc_oreg));
    instance->transfer = (vs_scu_transfer){0};
    instance->transfer_pending = 0;
    /* Profiles 1-4 never touch the SCSP state and the instance is calloc'd. */
    if (is_audio_profile(instance->profile_id)) vs_scsp_reset(&instance->scsp);
    /* Profiles 1-5 never touch the SCU state; only profiles 6 and 7 reset it. */
    if (is_sh2_profile(instance->profile_id)) {
        vs_scu_reset(&instance->scu);
        /* Profile 6 resets with the interrupt mask fully set (SR I=15). */
        instance->cpus[0].sr = UINT32_C(0x000000f0);
    }
    /* Only profile 7 owns colour RAM; the instance is calloc'd and this keeps
     * reset/load zeroing explicit. */
    if (is_tile_profile(instance->profile_id)) vs_vdp2_reset(&instance->vdp2);
}

/* Map a typed fault kind to the stage that produced it. This is model
 * metadata derived from the kind, not a hardware pipeline observation. */
static vs_fault_stage fault_stage_for_kind(vs_guest_fault_kind kind)
{
    switch (kind) {
    case VS_GUEST_FAULT_NONE:
        return VS_FAULT_STAGE_NONE;
    case VS_GUEST_FAULT_FETCH_ALIGNMENT:
    case VS_GUEST_FAULT_FETCH_RANGE:
    case VS_GUEST_FAULT_UNKNOWN_OPCODE:
    case VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT:
    case VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION:
        return VS_FAULT_STAGE_FETCH;
    case VS_GUEST_FAULT_DATA_ALIGNMENT:
    case VS_GUEST_FAULT_DATA_RANGE:
        return VS_FAULT_STAGE_DATA;
    case VS_GUEST_FAULT_GRAPHICS_COMMAND:
    case VS_GUEST_FAULT_GRAPHICS_CONFIGURATION:
    case VS_GUEST_FAULT_GRAPHICS_RANGE:
    case VS_GUEST_FAULT_GRAPHICS_TRANSITION:
    case VS_GUEST_FAULT_GRAPHICS_LIMIT:
    case VS_GUEST_FAULT_GRAPHICS_LINK_TARGET:
    case VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED:
    case VS_GUEST_FAULT_GRAPHICS_NBG1_MODE:
    case VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT:
    case VS_GUEST_FAULT_GRAPHICS_CALL_NESTED:
    case VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY:
        return VS_FAULT_STAGE_GRAPHICS;
    case VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH:
    case VS_GUEST_FAULT_AUDIO_UNADMITTED:
    case VS_GUEST_FAULT_AUDIO_UNINITIALIZED:
    case VS_GUEST_FAULT_AUDIO_UNSUPPORTED:
        return VS_FAULT_STAGE_AUDIO;
    case VS_GUEST_FAULT_SCU_ACCESS_WIDTH:
    case VS_GUEST_FAULT_SCU_UNADMITTED:
    case VS_GUEST_FAULT_SCU_WRITE_PROTECTED:
    case VS_GUEST_FAULT_SCU_UNIMPLEMENTED:
        return VS_FAULT_STAGE_SCU;
    case VS_GUEST_FAULT_CRAM_ACCESS_WIDTH:
    case VS_GUEST_FAULT_CRAM_UNSUPPORTED:
        return VS_FAULT_STAGE_CRAM;
    }
    return VS_FAULT_STAGE_NONE;
}

static void record_fault(vs_instance *instance,
                         vs_guest_fault_kind kind,
                         uint32_t pc,
                         uint32_t opcode,
                         uint32_t opcode_valid,
                         uint32_t address,
                         uint32_t address_valid,
                         uint32_t pc_valid)
{
    instance->fault.kind = kind;
    instance->fault.pc = pc;
    instance->fault.opcode = opcode;
    instance->fault.address = address;
    instance->fault.opcode_valid = opcode_valid;
    instance->fault.address_valid = address_valid;

    /* Append to the fixed ring; the oldest event is overwritten when full. */
    if (instance->fault_event_count >= VS_FAULT_EVENT_RING_CAPACITY) {
        (void)memmove(instance->fault_events, instance->fault_events + 1U,
                      sizeof(instance->fault_events[0]) *
                          (VS_FAULT_EVENT_RING_CAPACITY - 1U));
        instance->fault_event_count = VS_FAULT_EVENT_RING_CAPACITY - 1U;
    }
    {
        vs_fault_event *event = &instance->fault_events[instance->fault_event_count++];
        event->tick = instance->diagnostic_ticks;
        event->kind = kind;
        event->stage = fault_stage_for_kind(kind);
        event->pc = pc;
        event->address = address;
        event->pc_valid = pc_valid;
        event->address_valid = address_valid;
    }
}

/* A typed data-path refusal; range_fault reports it at its own address. */
static void set_data_fault(vs_instance *m, vs_guest_fault_kind kind, uint32_t address)
{
    m->data_access_fault = kind;
    m->data_fault_address = address;
}

static void copy_fault_to_result(const vs_guest_fault *fault, vs_advance_result *result)
{
    result->fault_kind = fault->kind;
    result->fault_pc = fault->pc;
    result->fault_opcode = fault->opcode;
    result->fault_address = fault->address;
    result->fault_pc_valid = fault->kind != VS_GUEST_FAULT_NONE ? UINT32_C(1) : UINT32_C(0);
    result->fault_opcode_valid = fault->opcode_valid;
    result->fault_address_valid = fault->address_valid;
}

vs_status vs_instance_create(vs_profile_id profile_id, vs_instance **out_instance)
{
    vs_instance *instance;

    if (out_instance == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (*out_instance != NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (!profile_exists(profile_id)) {
        return VS_UNSUPPORTED;
    }

    instance = calloc(1U, sizeof(*instance));
    if (instance == NULL) {
        return VS_OUT_OF_MEMORY;
    }

    instance->profile_id = profile_id;
    instance->graphics_work.drawing_surface = 1;
    instance->reset_generation = UINT64_C(0);
    *out_instance = instance;
    return VS_OK;
}

vs_status vs_profile_get(vs_profile_id profile_id, vs_profile_info *out_info)
{
    if (out_info == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (!profile_exists(profile_id)) {
        return VS_UNSUPPORTED;
    }

    *out_info = direct_diagnostic_profile;
    if (profile_id == VS_PROFILE_SHARED_DIAGNOSTIC) {
        out_info->name = "shared-machine-diagnostic";
        out_info->machine = "Sega Saturn target; bounded dual SH-2 and SCU diagnostic subset; hardware unqualified";
        out_info->peripherals = "diagnostic logical pad latch; physical peripherals unqualified";
        out_info->media = "bounded copied authored blocks through native API; no guest CD device or disc boot";
    } else if (is_direct_load_profile(profile_id)) {
        out_info->name = profile_id == VS_PROFILE_DIRECT_LOAD ? "direct-load-sh2-tracer" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH ? "direct-load-sh2-vdp1-breadth-provisional" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 ? "direct-load-sh2-nbg1-provisional" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR ? "direct-load-sh2-address-error-provisional" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY ? "direct-load-sh2-command-priority-provisional" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ? "direct-load-sh2-indexed-provisional" :
            is_tile_profile(profile_id) ? "direct-load-sh2-tile-provisional" :
            is_sh2_profile(profile_id) ? "direct-load-sh2-provisional" :
            is_audio_profile(profile_id) ? "direct-load-scsp-audio" : "direct-load-vdp1-graphics";
        out_info->machine = profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH ?
            "Sega Saturn target; provisional master SH-2 profile built on profile 11; graphics, no audio; "
            "interrupts available; colour RAM and the tile plane render available; 8bpp/256-colour mode-4 "
            "colour-bank sprites; VDP1 command-list control and per-sprite priority; VDP1 breadth contract "
            "pinned (8bpp/256-colour mode 4 and one-level call/return); vector 9 data/fetch alignment and "
            "range delivery to VBR+0x24 inherited from profile 10; hardware timing unavailable; hardware "
            "unqualified" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 ?
            "Sega Saturn target; provisional master SH-2 profile built on profile 10; graphics, no audio; "
            "interrupts available; colour RAM and the tile plane render available; 4bpp indexed colour-bank "
            "sprites; VDP1 command-list control and per-sprite priority; NBG1 16-colour cell-plane contract "
            "pinned; vector 9 data/fetch alignment and range delivery to VBR+0x24 inherited from profile 10; "
            "hardware timing unavailable; hardware unqualified" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR ?
            "Sega Saturn target; provisional master SH-2 profile built on profile 9; graphics, no audio; "
            "interrupts available; colour RAM and the tile plane render available; 4bpp indexed colour-bank "
            "sprites; VDP1 command-list control and per-sprite priority; SH-2 address-error contract pinned; "
            "Phase 53 vector 9 data/fetch alignment and range delivery to VBR+0x24; profiles 1-9 keep "
            "the typed terminal fault; hardware timing unavailable; hardware unqualified" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY ?
            "Sega Saturn target; provisional master SH-2 profile built on profile 8; graphics, no audio; "
            "interrupts available; colour RAM and the tile plane render available; 4bpp indexed colour-bank "
            "sprites; implements the Phase 39 VDP1 command-list control (JP next/assign/"
            "skip-next/skip-assign); implements per-sprite priority (SPTYPE 0/1, PRISA-PRISD, per-pixel comparison against NBG0); "
            "hardware timing unavailable; hardware unqualified" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ?
            "Sega Saturn target; provisional master SH-2 profile built on profile 7; graphics, no audio; "
            "interrupts available; colour RAM and the tile plane render available; 4bpp indexed colour-bank "
            "sprites; hardware timing unavailable; hardware unqualified" :
            is_tile_profile(profile_id) ?
            "Sega Saturn target; provisional master SH-2 profile built on profile 6; graphics, no audio; "
            "interrupts available; colour RAM and the tile plane render available; hardware timing "
            "unavailable; hardware unqualified" :
            is_sh2_profile(profile_id) ?
            "Sega Saturn target; provisional master SH-2 profile built on profile 4; graphics, no audio; "
            "interrupts available; hardware timing unavailable; hardware unqualified" :
            is_audio_profile(profile_id) ?
            "Sega Saturn target; master SH-2 instruction subset; main-side SCSP PCM seam with the "
            "68000 held in reset (documented-capability-only); hardware unqualified" :
            "Sega Saturn target; master SH-2 instruction subset; hardware unqualified";
        out_info->revision = "board revision unqualified";
        out_info->area = "area code unqualified";
        out_info->video_timing = "NTSC/PAL timing unqualified";
        out_info->boot_route = "direct WorkRAM-H image injection; retail IPL and firmware boot unavailable";
        out_info->media = "no CD device or disc boot implemented";
        out_info->peripherals = "one logical digital pad through byte SMPC INTBACK; synthetic polling timing; no IRQ or physical peripherals";
    }
    return VS_OK;
}

vs_status vs_video_capability(vs_profile_id profile_id,
                              vs_video_capability_info *out_capability)
{
    const vs_video_capability_info unavailable = {
        UINT32_C(0),
        VS_VIDEO_FORMAT_NONE,
        UINT32_C(0),
        UINT32_C(0)
    };

    if (out_capability == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (!profile_exists(profile_id)) {
        return VS_UNSUPPORTED;
    }

    *out_capability = unavailable;
    if (is_direct_load_profile(profile_id)) {
        *out_capability = (vs_video_capability_info){
            UINT32_C(1),
            VS_VIDEO_FORMAT_RGB555_BE,
            VIDEO_FRAME_WIDTH,
            VIDEO_FRAME_HEIGHT
        };
    }
    return VS_OK;
}

vs_status vs_graphics_profile_get(vs_profile_id profile_id, vs_graphics_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (!is_graphics_profile(profile_id)) return VS_UNSUPPORTED;
    const vs_graphics_profile_info info = {
        .stage = VS_GRAPHICS_STAGE_COMPOSITION,
        .drawing_implemented = 1,
        .composition_implemented = 1,
        .audio_available = (uint32_t)is_audio_profile(profile_id),
        .interrupts_available = (uint32_t)is_sh2_profile(profile_id),
        .time_policy = VS_GRAPHICS_TIME_SYNTHETIC,
        .order_policy = VS_GRAPHICS_ORDER_INPUT_SMPC_CPU_DEVICE,
        .memory_policy = VS_GRAPHICS_MEMORY_LIVE_AFTER_CPU,
        .register_policy = VS_GRAPHICS_REGISTERS_ALIGNED_WORD_ONLY,
        .eventual_video_format = VS_VIDEO_FORMAT_RGB555_BE,
        .surface_width = 512, .surface_height = 256,
        .visible_width = 320, .visible_height = 224,
        .ticks_per_call = VS_GRAPHICS_TICKS_PER_CALL,
        .cpu_attempts_per_tick = VS_GRAPHICS_CPU_ATTEMPTS_PER_TICK,
        .device_units_per_tick = VS_GRAPHICS_DEVICE_UNITS_PER_TICK,
        .device_units_per_call = VS_GRAPHICS_DEVICE_UNITS_PER_CALL,
        .command_records_per_list = VS_GRAPHICS_COMMAND_RECORDS_PER_LIST,
        .command_words_per_list = VS_GRAPHICS_COMMAND_WORDS_PER_LIST,
        .source_pixels_per_sprite = VS_GRAPHICS_SOURCE_PIXELS_PER_SPRITE,
        .source_reads_per_list = VS_GRAPHICS_SOURCE_READS_PER_LIST,
        .drawing_writes_per_list = VS_GRAPHICS_DRAWING_WRITES_PER_LIST,
        .erase_pixels_per_transaction = VS_GRAPHICS_ERASE_PIXELS_PER_TRANSACTION,
        .composition_pixels_per_transaction = VS_GRAPHICS_COMPOSITION_PIXELS_PER_TRANSACTION,
        .units_per_transaction = VS_GRAPHICS_UNITS_PER_TRANSACTION,
        .time_model_version = VS_TIME_MODEL_VERSION
    };
    *out_info = info;
    return VS_OK;
}

vs_status vs_instance_graphics_work_get(const vs_instance *instance, vs_graphics_work_info *out_info)
{
    if (instance == NULL || out_info == NULL) return VS_INVALID_ARGUMENT;
    if (!is_graphics_profile(instance->profile_id)) return VS_UNSUPPORTED;
    *out_info = instance->graphics_work;
    return VS_OK;
}

/* Profile 6 synthetic raster policy: 263 lines of 1024 ticks, 224 effective
 * lines, H-Blank at line tick 768, V-Blank-IN at line 224, V-Blank-OUT at the
 * end of anchor line 262. Not hardware timing; the five named sources are not
 * modeled. */
vs_status vs_raster_profile_get(vs_profile_id profile_id, vs_raster_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (!is_sh2_profile(profile_id)) return VS_UNSUPPORTED;
    *out_info = (vs_raster_profile_info){
        .lines = VS_SCU_FRAME_LINES,
        .effective_lines = VS_SCU_EFFECTIVE_LINES,
        .ticks_per_line = VS_SCU_TICKS_PER_LINE,
        .hblank_tick = VS_SCU_HBLANK_TICK,
        .vblank_in_line = VS_SCU_VBLANK_IN_LINE,
        .vblank_out_line = VS_SCU_VBLANK_OUT_LINE,
        .ticks_per_frame = VS_SCU_TICKS_PER_FRAME,
        .time_policy = VS_RASTER_TIME_SYNTHETIC,
        .source_policy = VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER,
        .not_modelled_mask = VS_RASTER_NOT_MODELLED_SLAVE_CPU |
                             VS_RASTER_NOT_MODELLED_NMI |
                             VS_RASTER_NOT_MODELLED_SMPC |
                             VS_RASTER_NOT_MODELLED_SCU_DMA |
                             VS_RASTER_NOT_MODELLED_SPRITE_END,
        .hardware_timing_qualified = UINT32_C(0),
        .time_model_version = VS_TIME_MODEL_VERSION
    };
    return VS_OK;
}

vs_status vs_instance_interrupt_work_get(const vs_instance *instance,
                                         vs_interrupt_work_info *out_info)
{
    if (instance == NULL || out_info == NULL) return VS_INVALID_ARGUMENT;
    if (!is_sh2_profile(instance->profile_id)) return VS_UNSUPPORTED;
    for (uint32_t i = 0U; i < 4U; ++i) {
        out_info->raised[i] = instance->scu.raised[i];
        out_info->accepted[i] = instance->scu.accepted[i];
    }
    out_info->sleep_ticks = instance->scu.sleep_ticks;
    out_info->last_line = instance->scu.last_line;
    out_info->last_tick_in_line = instance->scu.last_tick_in_line;
    out_info->ims = instance->scu.ims;
    out_info->ist = instance->scu.ist;
    return VS_OK;
}

vs_status vs_instance_copy_video_frame(const vs_instance *instance,
                                       uint8_t *destination,
                                       size_t capacity,
                                       vs_video_frame_info *out_info)
{
    const vs_video_frame_info info = {
        VIDEO_FRAME_WIDTH,
        VIDEO_FRAME_HEIGHT,
        (uint32_t)VIDEO_FRAME_ROW_BYTES,
        instance != NULL ? instance->video_frame_id : UINT64_C(0)
    };

    if (instance == NULL || destination == NULL || out_info == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (!is_direct_load_profile(instance->profile_id)) {
        return VS_UNSUPPORTED;
    }
    if (capacity < VIDEO_FRAME_CAPACITY) {
        return VS_LIMIT_EXCEEDED;
    }
    if (output_ranges_overlap(destination, VIDEO_FRAME_CAPACITY, out_info, sizeof(*out_info))) {
        return VS_INVALID_ARGUMENT;
    }
    if (instance->video_frame_availability == VIDEO_FRAME_NONE) {
        return VS_NOT_READY;
    }
    if (instance->video_frame_availability != VIDEO_FRAME_AVAILABLE) {
        return VS_UNSUPPORTED;
    }

    const uint8_t *published = is_graphics_profile(instance->profile_id) ?
        instance->graphics_frames[instance->graphics_published] : instance->video_frame;
    (void)memcpy(destination, published, VIDEO_FRAME_CAPACITY);
    *out_info = info;
    return VS_OK;
}

vs_status vs_audio_capability(vs_profile_id profile_id,
                              vs_audio_capability_info *out_capability)
{
    const vs_audio_capability_info unavailable = {
        UINT32_C(0),
        VS_AUDIO_FORMAT_NONE,
        UINT32_C(0),
        UINT32_C(0),
        UINT32_C(0)
    };

    if (out_capability == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (!profile_exists(profile_id)) {
        return VS_UNSUPPORTED;
    }

    *out_capability = unavailable;
    if (is_audio_profile(profile_id)) {
        *out_capability = (vs_audio_capability_info){
            UINT32_C(1),
            VS_AUDIO_FORMAT_S16,
            VS_AUDIO_CHANNELS,
            (uint32_t)VS_AUDIO_TICKS_PER_FRAME,
            UINT32_C(1)
        };
    }
    return VS_OK;
}

/* Profile 5 plays PCM slots (Phase 16) but models no sound CPU, DSP, FM, LFO,
 * noise, DMA, timers, interrupts, exact envelope, interpolation, 18-bit DAC,
 * hardware timing or alternate/reverse loop modes. */
#define AUDIO_UNAVAILABLE_FEATURES (VS_AUDIO_UNAVAILABLE_SOUND_CPU | VS_AUDIO_UNAVAILABLE_DSP | VS_AUDIO_UNAVAILABLE_FM | \
    VS_AUDIO_UNAVAILABLE_LFO | VS_AUDIO_UNAVAILABLE_NOISE | VS_AUDIO_UNAVAILABLE_DMA | \
    VS_AUDIO_UNAVAILABLE_TIMERS | VS_AUDIO_UNAVAILABLE_INTERRUPTS | \
    VS_AUDIO_UNAVAILABLE_EXACT_ENVELOPE | VS_AUDIO_UNAVAILABLE_INTERPOLATION | \
    VS_AUDIO_UNAVAILABLE_DAC_18BIT | VS_AUDIO_UNAVAILABLE_HARDWARE_TIMING | \
    VS_AUDIO_UNAVAILABLE_ALTERNATE_LOOP)

vs_status vs_audio_profile_get(vs_profile_id profile_id, vs_audio_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (!is_audio_profile(profile_id)) return VS_UNSUPPORTED;
    const vs_audio_profile_info info = {
        .format = VS_AUDIO_FORMAT_S16,
        .channels = VS_AUDIO_CHANNELS,
        .time_policy = VS_AUDIO_TIME_SYNTHETIC,
        .unavailable_features = AUDIO_UNAVAILABLE_FEATURES,
        .ticks_per_frame = VS_AUDIO_TICKS_PER_FRAME,
        .fifo_capacity_frames = VS_AUDIO_FIFO_FRAMES,
        .read_frames_per_call = VS_AUDIO_READ_FRAMES_PER_CALL,
        .frames_per_advance = VS_AUDIO_FRAMES_PER_ADVANCE,
        .time_model_version = VS_TIME_MODEL_VERSION
    };
    *out_info = info;
    return VS_OK;
}

/* Profile 7 tile capability: the pinned research contract recorded in
 * docs/tile-profile.md. The plane render and the colour RAM window are
 * available; hardware timing is not. */
vs_status vs_vdp2_tile_profile_get(vs_profile_id profile_id, vs_vdp2_tile_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (!is_tile_profile(profile_id)) return VS_UNSUPPORTED;
    *out_info = (vs_vdp2_tile_profile_info){
        .tile_plane_available = 1,
        .color_ram_available = 1,
        .cell_width = 8,
        .cell_height = 8,
        .bits_per_dot = 4,
        .colors = 16,
        .cram_entries = 2048,
        .palette_bits = 7,
        .dot_bits = 4,
        .plane_width_cells = 64,
        .plane_height_cells = 64,
        .integer_scroll_available = 1,
        .priority_under_sprites = 1,
        .unavailable_features = VS_VDP2_TILE_UNAVAILABLE_HARDWARE_TIMING,
        .hardware_timing_qualified = 0
    };
    return VS_OK;
}

/* Profiles 8 and 12 indexed-sprite capability: the pinned contract frozen in
 * 34-GATE.md and recorded in 34-RESEARCH.md, extended by the profile-12 VDP1
 * breadth contract in docs/vdp1-breadth-profile.md. Profile 8 keeps its 4bpp
 * mode-0 answer; profile 12 reports 8bpp/256-colour mode 4 and clears the 8bpp,
 * per-sprite-priority and command-list unavailable bits. The drawing surface
 * holds raw 16-bit colour-bank words decoded through CRAM; hardware timing is
 * unavailable. The required pointer precedes the profile check and the output is
 * unchanged on refusal. */
vs_status vs_vdp1_sprite_profile_get(vs_profile_id profile_id,
                                     vs_vdp1_sprite_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (profile_id != VS_PROFILE_DIRECT_LOAD_SH2_INDEXED &&
        profile_id != VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH) return VS_UNSUPPORTED;
    *out_info = (vs_vdp1_sprite_profile_info){
        .indexed_mode_available = 1,
        .color_mode = 0,
        .bits_per_pixel = 4,
        .colors = 16,
        .palette_bits = 7,
        .code_bits = 4,
        .transparent_code = 0,
        .end_code = 0x0f,
        .cram_entries = 2048,
        .surface_encoding = VS_VDP1_SURFACE_INDEXED_BANK_WORD,
        .cram_write_policy = VS_VDP1_CRAM_LIVE,
        .raster_sample_policy = VS_VDP1_SAMPLE_TILE_LATCHED_BITMAP_LIVE,
        .priority_tie_policy = VS_VDP1_TIE_SPRITE_OVER_NBG0,
        .priority_min = 0,
        .priority_max = 7,
        .priority_transparent = 0,
        .ecd_available = 1,
        .spd_available = 0,
        .cmdmod_mode0 = 1,
        .cmdcolr_palette_bits = 7,
        .cmdcolr_low_bits_zero = 1,
        .unavailable_features = VS_VDP1_SPRITE_UNAVAILABLE_PER_SPRITE_PRIORITY |
                                VS_VDP1_SPRITE_UNAVAILABLE_8BPP |
                                VS_VDP1_SPRITE_UNAVAILABLE_MIXED_MODE |
                                VS_VDP1_SPRITE_UNAVAILABLE_COMMAND_LIST |
                                VS_VDP1_SPRITE_UNAVAILABLE_HARDWARE_TIMING,
        .hardware_timing_qualified = 0,
        .time_model_version = VS_TIME_MODEL_VERSION
    };
    if (profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH) {
        out_info->color_mode = 4;
        out_info->bits_per_pixel = 8;
        out_info->colors = 256;
        out_info->palette_bits = 8;
        out_info->code_bits = 8;
        out_info->end_code = 0xff;
        out_info->cmdmod_mode0 = 0;
        out_info->cmdcolr_palette_bits = 8;
        out_info->unavailable_features &=
            ~(VS_VDP1_SPRITE_UNAVAILABLE_8BPP |
              VS_VDP1_SPRITE_UNAVAILABLE_PER_SPRITE_PRIORITY |
              VS_VDP1_SPRITE_UNAVAILABLE_COMMAND_LIST);
    }
    return VS_OK;
}

/* Profiles 9 and 12 command-record and priority capability: the pinned contract
 * frozen in 38-GATE.md, extended by the profile-12 VDP1 breadth contract in
 * docs/vdp1-breadth-profile.md. The command-list control is implemented in
 * Phase 39 and the per-sprite priority fields are implemented in Phase 40.
 * Profile 9 reports call/return deferred; profile 12 reports jp_call=1,
 * jp_return=1, bits_per_pixel=8 and clears the 8bpp and call/return unavailable
 * bits. Hardware timing is unavailable. The required pointer precedes the profile
 * check and the output is unchanged on refusal; the query never indexes by the
 * raw id. */
vs_status vs_vdp1_command_profile_get(vs_profile_id profile_id,
                                      vs_vdp1_command_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (profile_id != VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY &&
        profile_id != VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH) return VS_UNSUPPORTED;
    *out_info = (vs_vdp1_command_profile_info){
        .command_list_available = 1,
        .jp_next = 1,
        .jp_assign = 1,
        .jp_skip_next = 1,
        .jp_skip_assign = 1,
        .jp_call = 0,
        .jp_return = 0,
        .cmdctrl_jp_first_bit = 12,
        .cmdctrl_jp_last_bit = 14,
        .cmdlink_vram_divisor = 8,
        .cmdlink_alignment = 0x20,
        .cmdlink_max_target = 0x7ffe0,
        .fetched_word_cap = 4096,
        .command_record_bytes = 32,
        .sptype_type0_available = 1,
        .sptype_type1_available = 1,
        .pr_type0_first_bit = 15,
        .pr_type0_last_bit = 14,
        .pr_type1_first_bit = 15,
        .pr_type1_last_bit = 13,
        .priority_registers = 4,
        .priority_fields_per_register = 2,
        .priority_bits = 3,
        .priority_min = 0,
        .priority_max = 7,
        .priority_transparent = 0,
        .priority_larger_wins = 1,
        .priority_tie_sprite = 1,
        .surface_encoding = VS_VDP1_SURFACE_INDEXED_BANK_WORD,
        .cram_write_policy = VS_VDP1_CRAM_LIVE,
        .raster_sample_policy = VS_VDP1_SAMPLE_TILE_LATCHED_BITMAP_LIVE,
        .bits_per_pixel = 4,
        .cram_entries = 2048,
        .unavailable_features = VS_VDP1_COMMAND_UNAVAILABLE_8BPP |
                                VS_VDP1_COMMAND_UNAVAILABLE_CALL_RETURN |
                                VS_VDP1_COMMAND_UNAVAILABLE_HARDWARE_TIMING,
        .hardware_timing_qualified = 0,
        .time_model_version = VS_TIME_MODEL_VERSION
    };
    if (profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH) {
        out_info->jp_call = 1;
        out_info->jp_return = 1;
        out_info->bits_per_pixel = 8;
        out_info->unavailable_features =
            VS_VDP1_COMMAND_UNAVAILABLE_HARDWARE_TIMING;
    }
    return VS_OK;
}

/* The all-or-nothing drain writes every pending frame, so a full FIFO must fit
 * one read call; the overlap check below is sized by that FIFO bound. */
_Static_assert(VS_AUDIO_FIFO_FRAMES <= VS_AUDIO_READ_FRAMES_PER_CALL,
               "all-or-nothing drain must fit one read call");

vs_status vs_instance_audio_read(vs_instance *instance, int16_t *destination,
                                 size_t capacity_frames, vs_audio_read_info *out_info)
{
    vs_audio_read_info info;
    size_t checked_frames;

    if (instance == NULL || destination == NULL || out_info == NULL) return VS_INVALID_ARGUMENT;
    if (!is_audio_profile(instance->profile_id)) return VS_UNSUPPORTED;
    /* A successful drain writes pending * 4 bytes with pending <= capacity_frames
     * and pending <= the FIFO, so check exactly that range. Clamping before the
     * multiply also keeps the checked byte length from overflowing. */
    checked_frames = capacity_frames < (size_t)VS_AUDIO_FIFO_FRAMES ?
        capacity_frames : (size_t)VS_AUDIO_FIFO_FRAMES;
    if (output_ranges_overlap(destination, checked_frames * VS_AUDIO_BYTES_PER_FRAME,
                              out_info, sizeof(*out_info))) {
        return VS_INVALID_ARGUMENT;
    }
    if (capacity_frames < vs_scsp_pending(&instance->scsp)) return VS_LIMIT_EXCEEDED;
    info.frames = vs_scsp_pending(&instance->scsp);
    info.first_frame_id = vs_scsp_first_frame_id(&instance->scsp);
    if (info.frames != 0U) vs_scsp_drain(&instance->scsp, destination);
    *out_info = info;
    return VS_OK;
}

vs_status vs_instance_reset(vs_instance *instance)
{
    if (instance == NULL) {
        return VS_INVALID_ARGUMENT;
    }

    instance->reset_generation += UINT64_C(1);
    clear_execution_state(instance);
    return VS_OK;
}

vs_status vs_instance_get_state(const vs_instance *instance, vs_instance_state *out_state)
{
    vs_instance_state state;

    if (instance == NULL || out_state == NULL) {
        return VS_INVALID_ARGUMENT;
    }

    state.reset_generation = instance->reset_generation;
    *out_state = state;
    return VS_OK;
}

vs_status vs_instance_get_cpu_state(const vs_instance *instance, vs_cpu_state *out_state)
{
    vs_cpu_state state = {0};
    const vs_cpu *cpu;

    if (instance == NULL || out_state == NULL) return VS_INVALID_ARGUMENT;
    if (!is_sh2_profile(instance->profile_id)) return VS_UNSUPPORTED;

    cpu = &instance->cpus[0];
    (void)memcpy(state.registers, cpu->registers, sizeof(state.registers));
    state.pc = cpu->pc;
    state.pr = cpu->pr;
    state.sr = cpu->sr;
    state.gbr = cpu->gbr;
    state.vbr = cpu->vbr;
    state.mach = cpu->mach;
    state.macl = cpu->macl;
    state.delay_pending = cpu->delay_pending;
    state.delay_target = cpu->delay_target;

    *out_state = state;
    return VS_OK;
}

vs_status vs_instance_fault_history_get(const vs_instance *instance,
                                        vs_fault_history *out_history)
{
    vs_fault_history history = {0};
    uint32_t index;

    if (instance == NULL || out_history == NULL) return VS_INVALID_ARGUMENT;

    history.count = instance->fault_event_count;
    for (index = 0U; index < instance->fault_event_count; ++index) {
        history.events[index] = instance->fault_events[index];
    }
    *out_history = history;
    return VS_OK;
}

vs_status vs_instance_load(vs_instance *instance,
                           const uint8_t *bytes,
                           size_t size,
                           uint32_t load_address,
                           uint32_t entry_address)
{
    uint32_t image_end;

    if (instance == NULL || bytes == NULL || size == 0U) {
        return VS_INVALID_ARGUMENT;
    }
    if (instance->profile_id != VS_PROFILE_DIRECT_DIAGNOSTIC) {
        return VS_UNSUPPORTED;
    }
    if (size > VS_DIAGNOSTIC_IMAGE_CAPACITY) {
        return VS_LIMIT_EXCEEDED;
    }
    if ((size & 1U) != 0U || (load_address & UINT32_C(1)) != 0U ||
        (entry_address & UINT32_C(1)) != 0U || !memory_range_valid(load_address, size)) {
        return VS_INVALID_ARGUMENT;
    }

    image_end = load_address + (uint32_t)size;
    if (entry_address < load_address || (uint64_t)entry_address + UINT64_C(2) > image_end) {
        return VS_INVALID_ARGUMENT;
    }

    clear_execution_state(instance);
    (void)memcpy(&instance->memory[load_address], bytes, size);
    instance->cpus[0].pc = entry_address;
    instance->image_loaded = UINT32_C(1);
    return VS_OK;
}

vs_status vs_instance_load_direct(vs_instance *instance,
                                  const uint8_t *bytes,
                                  size_t size,
                                  uint32_t load_address,
                                  uint32_t entry_address)
{
    if (instance == NULL || bytes == NULL || size == 0U) return VS_INVALID_ARGUMENT;
    if (!is_direct_load_profile(instance->profile_id)) return VS_UNSUPPORTED;
    if (size > VS_DIRECT_LOAD_IMAGE_CAPACITY) return VS_LIMIT_EXCEEDED;
    if ((size & 1U) != 0U || (load_address & UINT32_C(1)) != 0U ||
        load_address < UINT32_C(0x06000000) ||
        load_address >= VS_DIRECT_LOAD_STACK_BASE ||
        size > (size_t)(VS_DIRECT_LOAD_STACK_BASE - load_address)) {
        return VS_INVALID_ARGUMENT;
    }
    if ((entry_address & UINT32_C(1)) != 0U || entry_address < load_address ||
        (uint64_t)(entry_address - load_address) + UINT64_C(2) > (uint64_t)size) {
        return VS_INVALID_ARGUMENT;
    }

    clear_execution_state(instance);
    (void)memcpy(instance->direct_load_ram + (load_address - UINT32_C(0x06000000)), bytes, size);
    instance->cpus[0].pc = entry_address;
    instance->cpus[0].registers[15] = VS_DIRECT_LOAD_STACK_TOP;
    instance->image_loaded = UINT32_C(1);
    return VS_OK;
}

static int window_valid(uint32_t address, size_t size, uint32_t base, size_t capacity)
{
    return address >= base && (uint64_t)address - base <= capacity &&
           size <= capacity - (size_t)(address - base);
}

static int vdp2_vram_offset(uint32_t address, size_t size, size_t *out_offset)
{
    static const uint32_t bases[] = {UINT32_C(0x05e00000), UINT32_C(0x25e00000)};

    for (size_t index = 0U; index < sizeof(bases) / sizeof(bases[0]); ++index) {
        if (window_valid(address, size, bases[index], VDP2_VRAM_CAPACITY)) {
            *out_offset = (size_t)(address - bases[index]);
            return 1;
        }
    }
    return 0;
}

static int vdp2_register_offset(uint32_t address, size_t size, size_t *out_offset)
{
    for (size_t index = 0U; index < VDP2_REGISTER_BASE_COUNT; ++index) {
        if (window_valid(address, size, vdp2_register_bases[index], VDP2_REGISTER_CAPACITY)) {
            *out_offset = (size_t)(address - vdp2_register_bases[index]);
            return 1;
        }
    }
    return 0;
}

static int vdp2_register_write_mask(const vs_instance *m, size_t offset, uint16_t *out_mask)
{
    /* Profile 9 admits the two 3-bit fields (bits 2-0 and 10-8) of the four
     * sprite-priority registers; a reserved bit faults at the store. Profiles
     * 1-8 keep profile 8's PRISA=0x7777 admission and its PRISB-PRISD refusal. */
    if (is_command_profile(m->profile_id) &&
        (offset == 0xf0U || offset == 0xf2U || offset == 0xf4U || offset == 0xf6U)) {
        *out_mask = UINT16_C(0x0707);
        return 1;
    }
    /* Profile 12's sprite offset register (SPCAOS2-0 at 1800E6H, bits 6-4).
     * Gated on the exact profile so profiles 8-11 keep refusing both the store
     * and the read. */
    if (m->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH && offset == 0x0e6U) {
        *out_mask = UINT16_C(0x0070); return 1;
    }
    if (is_graphics_profile(m->profile_id)) {
        if (offset == 0xe0) {*out_mask=0x073f; return 1;}
        if (offset == 0xec) {*out_mask=0xffff; return 1;}
        if (offset == 0xf0) {*out_mask=0x7777; return 1;}
    }
    /* Profile 11's NBG1 registers: PNCN1, MPABN1/MPCDN1 and the SCX/SCY/ZM
     * integer and fraction words. Gated on the exact profile, never on
     * is_tile_profile, so profiles 7-10 keep refusing both the store and the
     * read. */
    if (m->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1) {
        switch (offset) {
        case 0x032U: /* PNCN1 */
        case 0x044U: /* MPABN1 */
        case 0x046U: /* MPCDN1 */
        case 0x080U: /* SCXIN1 */
        case 0x082U: /* SCXDN1 */
        case 0x084U: /* SCYIN1 */
        case 0x086U: /* SCYDN1 */
        case 0x088U: /* ZMXIN1 */
        case 0x08aU: /* ZMXDN1 */
        case 0x08cU: /* ZMYIN1 */
        case 0x08eU: /* ZMYDN1 */
            *out_mask = UINT16_C(0xffff); return 1;
        default: break;
        }
    }
    switch (offset) {
    case 0x000U: *out_mask = UINT16_C(0x81f7); return 1; /* TVMD */
    case 0x00eU: *out_mask = UINT16_C(0xb3ff); return 1; /* RAMCTL */
    case 0x018U: /* fall through */
    case 0x01aU: /* CYCB0L/U: writable for profiles 6 and 7 (see VDP2_P6_CYCB0L) */
        if (!is_sh2_profile(m->profile_id)) return 0;
        *out_mask = UINT16_C(0xffff); return 1;
    case 0x010U: /* fall through */
    case 0x012U: *out_mask = UINT16_C(0xffff); return 1; /* CYCA0L/U */
    case 0x020U: *out_mask = UINT16_C(0x1f3f); return 1; /* BGON */
    case 0x028U: *out_mask = UINT16_C(0x3f7f); return 1; /* CHCTLA */
    case 0x030U: /* fall through */
    case 0x03aU: /* fall through */
    case 0x040U: /* fall through */
    case 0x042U: /* fall through */
    case 0x0e4U: /* PNCN0/PLSZ/MPABN0/MPCDN0/CRAOFA: profile 7 only */
        if (!is_tile_profile(m->profile_id)) return 0;
        *out_mask = UINT16_C(0xffff); return 1;
    case 0x03cU: *out_mask = UINT16_C(0x7777); return 1; /* MPOFN */
    case 0x070U: /* fall through */
    case 0x072U: /* fall through */
    case 0x074U: /* fall through */
    case 0x076U: /* fall through */
    case 0x078U: /* fall through */
    case 0x07aU: /* fall through */
    case 0x07cU: /* fall through */
    case 0x07eU: *out_mask = UINT16_C(0xffff); return 1; /* NBG0 scroll/zoom */
    case 0x0f8U: *out_mask = UINT16_C(0x7777); return 1; /* PRINA */
    default: return 0;
    }
}

static int vdp2_register_readable(const vs_instance *m, size_t offset)
{
    if (m->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1) {
        switch (offset) {
        case 0x032U: case 0x044U: case 0x046U:
        case 0x080U: case 0x082U: case 0x084U: case 0x086U:
        case 0x088U: case 0x08aU: case 0x08cU: case 0x08eU:
            return 1;
        default: break;
        }
    }
    if (m->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH && offset == 0x0e6U) return 1;
    return offset == 0x000U || offset == 0x00eU ||
           offset == 0x030U || offset == 0x03aU ||
           offset == 0x040U || offset == 0x042U || offset == 0x0e4U ||
           (offset >= 0x070U && offset <= 0x07eU) || offset == 0x0f8U;
}

static int vdp2_access_pointer(const vs_instance *instance, uint32_t address, size_t size,
                               int write, const uint8_t **out_pointer)
{
    size_t offset;

    if ((size != 2U && size != 4U) || (address & (uint32_t)(size - 1U)) != 0U) {
        return 0;
    }
    if (vdp2_vram_offset(address, size, &offset)) {
        *out_pointer = instance->vdp2_vram + offset;
        return 1;
    }
    if (!vdp2_register_offset(address, size, &offset)) {
        return 0;
    }
    /* Profile 6 exposes the TVSTAT shadow as a word-only read at offset 0x004;
     * a longword read still falls through to the generic refusal. */
    if (!write && is_sh2_profile(instance->profile_id) &&
        offset == 0x004U && size == 2U) {
        *out_pointer = instance->vdp2_registers + 0x004U;
        return 1;
    }
    for (size_t half = 0U; half < size; half += 2U) {
        uint16_t ignored;
        const size_t register_offset = offset + half;
        if (!vdp2_register_write_mask(instance, register_offset, &ignored) ||
            (!write && !vdp2_register_readable(instance, register_offset))) {
            return 0;
        }
    }
    *out_pointer = instance->vdp2_registers + offset;
    return 1;
}

/* Retail-only VDP2 counter model (exact is_retail_profile gate). The 256-byte
 * register window admits word-only, 2-byte aligned accesses to TVMD (0x000),
 * TVSTAT (0x004), HCNT (0x008) and VCNT (0x00A); every other offset, width or
 * alignment is a typed DATA_RANGE refusal with no commit. TVMD stores only the
 * writable bits; the three counters are read-only and are written by the
 * deterministic retail tick, never a host clock.
 * This helper tests the start address only, so a crossing access still reaches
 * the model's typed refusal; the discovery predicate below applies the
 * size-aware test to keep such an access out of the stub path. */
static int vdp2_register_window(uint32_t address)
{
    for (size_t index = 0U; index < VDP2_REGISTER_BASE_COUNT; ++index) {
        if (address >= vdp2_register_bases[index] &&
            address < vdp2_register_bases[index] + VDP2_REGISTER_CAPACITY)
            return 1;
    }
    return 0;
}

/* The four modelled VDP2 registers (TVMD, TVSTAT, HCNT, VCNT). Discovery
 * records every in-window access but stubs only an unmodelled offset wholly
 * inside the window, so a wrong-width, misaligned or window-crossing refusal on
 * a modelled register is never masked. The four registers are 16-bit, so the
 * comparison masks the low address bit: a byte or misaligned-word access to a
 * register's upper byte is still a modelled access (the model's typed refusal
 * stands). An access that crosses out of the window is an address fault, never
 * a stubbable unmodelled offset. */
static int vdp2_retail_modelled_address(uint32_t address, size_t size)
{
    size_t offset;

    if (!vdp2_register_window(address)) return 0;
    /* A window-crossing access is an address fault, never a stubbable
     * unmodelled offset; vdp2_register_offset is the size-aware window test. */
    if (!vdp2_register_offset(address, size, &offset)) return 1;
    offset &= ~(size_t)1; /* 2-byte register granularity */
    return offset == (size_t)0x000 || offset == (size_t)0x004 ||
           offset == (size_t)0x008 || offset == (size_t)0x00a;
}

static vs_guest_fault_kind vdp2_retail_read(const vs_instance *instance,
                                            uint32_t address, size_t size,
                                            uint32_t *out_value,
                                            uint32_t *fault_address)
{
    size_t offset;

    if (size != 2U || (address & 1U) != 0U ||
        !vdp2_register_offset(address, size, &offset)) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_DATA_RANGE;
    }
    switch (offset) {
    case 0x000U: /* TVMD */
    case 0x004U: /* TVSTAT */
    case 0x008U: /* HCNT */
    case 0x00aU: /* VCNT */
        *out_value = (uint32_t)vdp2_register_word(instance, offset);
        return VS_GUEST_FAULT_NONE;
    default:
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_DATA_RANGE;
    }
}

static vs_guest_fault_kind vdp2_retail_write(vs_instance *instance,
                                             uint32_t address, size_t size,
                                             uint32_t value,
                                             uint32_t *fault_address)
{
    const uint16_t word = (uint16_t)value;
    size_t offset;

    if (size != 2U || (address & 1U) != 0U ||
        !vdp2_register_offset(address, size, &offset) ||
        offset != 0x000U || (word & (uint16_t)~UINT16_C(0x81f7)) != 0U) {
        if (fault_address != NULL) *fault_address = address;
        return VS_GUEST_FAULT_DATA_RANGE;
    }
    /* TVMD is the only writable register; the read-only counters and every
     * other offset refuse before any mutation. */
    write_u16_be(instance->vdp2_registers + offset, word);
    return VS_GUEST_FAULT_NONE;
}

static const uint8_t *direct_load_ram_pointer(const vs_instance *instance,
                                              uint32_t address, size_t size)
{
    if (window_valid(address, size, UINT32_C(0x06000000), VS_DIRECT_LOAD_RAM_CAPACITY))
        return instance->direct_load_ram + (address - UINT32_C(0x06000000));
    if (window_valid(address, size, UINT32_C(0x26000000), VS_DIRECT_LOAD_RAM_CAPACITY))
        return instance->direct_load_ram + (address - UINT32_C(0x26000000));
    return NULL;
}

/* Retail map: four backing buffers, each physical address paired with its
 * cache-through alias. Both aliases of a pair resolve to one buffer and one
 * offset. BIOS is read-only, so a write returns NULL and range_fault records
 * the typed refusal; no device value is ever synthesized. Anything outside the
 * four windows returns NULL. */
static uint8_t *retail_data_pointer(const vs_instance *instance, uint32_t address,
                                    size_t size, int write)
{
    if (!write && window_valid(address, size, UINT32_C(0x00000000), VS_RETAIL_BIOS_CAPACITY))
        return instance->retail_bios + (address - UINT32_C(0x00000000));
    if (!write && window_valid(address, size, UINT32_C(0x20000000), VS_RETAIL_BIOS_CAPACITY))
        return instance->retail_bios + (address - UINT32_C(0x20000000));
    if (window_valid(address, size, UINT32_C(0x00200000), VS_RETAIL_WORKRAM_CAPACITY))
        return instance->retail_workram_low + (address - UINT32_C(0x00200000));
    if (window_valid(address, size, UINT32_C(0x20200000), VS_RETAIL_WORKRAM_CAPACITY))
        return instance->retail_workram_low + (address - UINT32_C(0x20200000));
    if (window_valid(address, size, UINT32_C(0x06000000), VS_RETAIL_WORKRAM_CAPACITY))
        return instance->retail_workram_high + (address - UINT32_C(0x06000000));
    if (window_valid(address, size, UINT32_C(0x26000000), VS_RETAIL_WORKRAM_CAPACITY))
        return instance->retail_workram_high + (address - UINT32_C(0x26000000));
    if (window_valid(address, size, UINT32_C(0x05A00000), VS_RETAIL_SOUND_RAM_CAPACITY))
        return instance->retail_sound_ram + (address - UINT32_C(0x05A00000));
    if (window_valid(address, size, UINT32_C(0x25A00000), VS_RETAIL_SOUND_RAM_CAPACITY))
        return instance->retail_sound_ram + (address - UINT32_C(0x25A00000));
    return NULL;
}

vs_status vs_retail_create(vs_instance **out_instance)
{
    vs_instance *instance;

    if (out_instance == NULL || *out_instance != NULL) return VS_INVALID_ARGUMENT;

    instance = calloc(1U, sizeof(*instance));
    if (instance == NULL) return VS_OUT_OF_MEMORY;

    instance->profile_id = VS_RETAIL_PROFILE;
    instance->graphics_work.drawing_surface = 1;
    instance->reset_generation = UINT64_C(0);
    instance->retail_bios = calloc(1U, VS_RETAIL_BIOS_CAPACITY);
    instance->retail_workram_low = calloc(1U, VS_RETAIL_WORKRAM_CAPACITY);
    instance->retail_workram_high = calloc(1U, VS_RETAIL_WORKRAM_CAPACITY);
    instance->retail_sound_ram = calloc(1U, VS_RETAIL_SOUND_RAM_CAPACITY);
    if (instance->retail_bios == NULL || instance->retail_workram_low == NULL ||
        instance->retail_workram_high == NULL || instance->retail_sound_ram == NULL) {
        free(instance->retail_bios);
        free(instance->retail_workram_low);
        free(instance->retail_workram_high);
        free(instance->retail_sound_ram);
        free(instance);
        return VS_OUT_OF_MEMORY;
    }

    *out_instance = instance;
    return VS_OK;
}

vs_status vs_retail_load_bios(vs_instance *instance, const uint8_t *bytes, size_t size)
{
    if (instance == NULL || bytes == NULL) return VS_INVALID_ARGUMENT;
    if (!is_retail_profile(instance->profile_id)) return VS_UNSUPPORTED;
    if (size > VS_RETAIL_BIOS_CAPACITY) return VS_LIMIT_EXCEEDED;
    if (size != VS_RETAIL_BIOS_CAPACITY) return VS_INVALID_ARGUMENT;

    (void)memcpy(instance->retail_bios, bytes, size);
    return VS_OK;
}

/* Installs the host-supplied sector reader on the retail CD block. The core
 * never opens a file: the probe owns the descriptor and the callback supplies
 * bytes. A null reader, a null instance or a non-retail instance refuses with
 * no state change. */
vs_status vs_retail_set_sector_source(vs_instance *instance,
                                      vs_cd_sector_reader read, void *context)
{
    if (instance == NULL) return VS_INVALID_ARGUMENT;
    if (!is_retail_profile(instance->profile_id)) return VS_UNSUPPORTED;
    if (read == NULL) return VS_INVALID_ARGUMENT;
    instance->cd.source.read = read;
    instance->cd.source.context = context;
    return VS_OK;
}

/* Installs the 408-byte TOC on the retail CD block. A null TOC, a null
 * instance, a non-retail instance or any other size refuses with no state
 * change. */
vs_status vs_retail_set_toc(vs_instance *instance, const uint8_t *toc, size_t size)
{
    if (instance == NULL || toc == NULL) return VS_INVALID_ARGUMENT;
    if (!is_retail_profile(instance->profile_id)) return VS_UNSUPPORTED;
    if (size != (size_t)VS_CD_TOC_BYTES) return VS_INVALID_ARGUMENT;
    (void)memcpy(instance->cd.toc, toc, size);
    instance->cd.toc_size = size;
    instance->cd.toc_offset = 0U;
    return VS_OK;
}

vs_status vs_retail_reset(vs_instance *instance)
{
    vs_status status;

    if (instance == NULL) return VS_INVALID_ARGUMENT;
    if (!is_retail_profile(instance->profile_id)) return VS_UNSUPPORTED;

    /* The PAL 313-line model is derived from the single probe/raster frame
     * length; this assertion stops the line count from silently drifting. */
    _Static_assert(VS_RETAIL_TICKS_PER_FRAME % VS_SCU_TICKS_PER_LINE == 0,
                   "retail frame length must be a whole number of raster lines");

    status = vs_instance_reset(instance);
    if (status != VS_OK) return status;

    /* clear_execution_state resets the SCU only for is_sh2_profile, so the
     * retail admission resets its own block before the reset vector runs. The
     * PAL reset calls vs_scu_reset first, then installs the retail geometry. */
    vs_scu_reset_pal(&instance->scu, VS_RETAIL_TICKS_PER_FRAME);

    /* The SMPC engine is idle with every documented register at its reset
     * value before the reset vector can issue a command. */
    vs_smpc_reset(&instance->smpc);

    /* Retail reset installs the manual's on-chip register values before the
     * reset vector can access them. */
    vs_onchip_reset(&instance->onchip);

    /* The CD block is idle with the documented CS2 reset values before the
     * reset vector can access it. */
    vs_cd_reset(&instance->cd);

    instance->cpus[0].pc = read_u32_be(instance->retail_bios);
    instance->cpus[0].registers[15] = read_u32_be(instance->retail_bios + 4U);
    instance->cpus[0].sr = UINT32_C(0x000000f0);
    instance->cpus[0].vbr = 0;
    instance->image_loaded = UINT32_C(1);
    return VS_OK;
}

vs_status vs_retail_cpu_state_get(const vs_instance *instance, vs_cpu_state *out_state)
{
    vs_cpu_state state = {0};
    const vs_cpu *cpu;

    if (instance == NULL || out_state == NULL) return VS_INVALID_ARGUMENT;
    if (!is_retail_profile(instance->profile_id)) return VS_UNSUPPORTED;

    cpu = &instance->cpus[0];
    (void)memcpy(state.registers, cpu->registers, sizeof(state.registers));
    state.pc = cpu->pc;
    state.pr = cpu->pr;
    state.sr = cpu->sr;
    state.gbr = cpu->gbr;
    state.vbr = cpu->vbr;
    state.mach = cpu->mach;
    state.macl = cpu->macl;
    state.delay_pending = cpu->delay_pending;
    state.delay_target = cpu->delay_target;

    *out_state = state;
    return VS_OK;
}

vs_status vs_retail_command_state_get(const vs_instance *instance,
                                      vs_retail_command_state *out_state)
{
    vs_retail_command_state state;

    if (instance == NULL || out_state == NULL) return VS_INVALID_ARGUMENT;
    if (!is_retail_profile(instance->profile_id)) return VS_UNSUPPORTED;

    /* OREG31 is the documented last-command status byte; the CD block's
     * last_command is its latched opcode. Both are the existing state fields. */
    state.smpc_last_command = instance->smpc.oreg[VS_SMPC_OREG_COUNT - 1U];
    state.cd_last_command = instance->cd.last_command;

    *out_state = state;
    return VS_OK;
}

vs_status vs_retail_cpu_reset_states_get(const vs_instance *instance,
                                         vs_retail_cpu_reset_states *out_states)
{
    vs_retail_cpu_reset_states states;

    if (instance == NULL || out_states == NULL) return VS_INVALID_ARGUMENT;
    if (!is_retail_profile(instance->profile_id)) return VS_UNSUPPORTED;

    /* The master SH-2 is always running after reset. The slave SH-2 and the
     * 68000 follow the documented SMPC model flags, so no second stored state
     * can drift from the command engine. A 68000 "running" value models the
     * release only: no instruction, vector fetch or execution path exists. */
    states.master = VS_RETAIL_CPU_RUNNING;
    states.slave = instance->smpc.slave_on != 0U ? VS_RETAIL_CPU_RUNNING
                                                 : VS_RETAIL_CPU_HELD;
    states.m68k = instance->smpc.sndres != 0U ? VS_RETAIL_CPU_RUNNING
                                              : VS_RETAIL_CPU_HELD;

    *out_states = states;
    return VS_OK;
}

void vs_retail_discovery_enable(vs_instance *instance)
{
    if (instance == NULL) return;
    if (!is_retail_profile(instance->profile_id)) return;
    vs_onchip_discovery_enable(&instance->onchip);
}

/* Shared getter: retail-only, no partial copy. The four access lists share the
 * entry type (retail.h derives it from onchip.h), so a whole-struct copy cannot
 * silently drop a future field. The SMPC command log is a fifth, separately
 * typed list with its own getter. */
static int retail_discovery_copy(const vs_instance *instance,
                                 const vs_onchip_discovery_entry *entries,
                                 uint32_t count,
                                 vs_retail_discovery_entry *out_entries,
                                 size_t capacity, size_t *out_count)
{
    size_t index;

    if (instance == NULL || out_entries == NULL || out_count == NULL) return 0;
    if (!is_retail_profile(instance->profile_id)) return 0;
    if (capacity < (size_t)count) return 0;
    for (index = 0U; index < (size_t)count; ++index) {
        out_entries[index] = entries[index];
    }
    *out_count = (size_t)count;
    return 1;
}

int vs_retail_discovery_get(const vs_instance *instance,
                            vs_retail_discovery_entry *out_entries,
                            size_t capacity, size_t *out_count)
{
    if (instance == NULL) return 0;
    return retail_discovery_copy(instance, instance->onchip.discovery_entries,
                                 instance->onchip.discovery_count, out_entries,
                                 capacity, out_count);
}

int vs_retail_discovery_get_scu(const vs_instance *instance,
                                vs_retail_discovery_entry *out_entries,
                                size_t capacity, size_t *out_count)
{
    if (instance == NULL) return 0;
    return retail_discovery_copy(instance, instance->onchip.scu_discovery_entries,
                                 instance->onchip.scu_discovery_count, out_entries,
                                 capacity, out_count);
}

int vs_retail_discovery_get_vdp2(const vs_instance *instance,
                                 vs_retail_discovery_entry *out_entries,
                                 size_t capacity, size_t *out_count)
{
    if (instance == NULL) return 0;
    return retail_discovery_copy(instance, instance->onchip.vdp2_discovery_entries,
                                 instance->onchip.vdp2_discovery_count, out_entries,
                                 capacity, out_count);
}

int vs_retail_discovery_get_smpc(const vs_instance *instance,
                                 vs_retail_discovery_entry *out_entries,
                                 size_t capacity, size_t *out_count)
{
    if (instance == NULL) return 0;
    return retail_discovery_copy(instance, instance->onchip.smpc_discovery_entries,
                                 instance->onchip.smpc_discovery_count, out_entries,
                                 capacity, out_count);
}

/* The command log has its own entry type, so it copies directly under the same
 * retail-only no-partial-copy contract. */
int vs_retail_discovery_get_smpc_commands(const vs_instance *instance,
                                          vs_retail_smpc_command_entry *out_entries,
                                          size_t capacity, size_t *out_count)
{
    size_t index;

    if (instance == NULL || out_entries == NULL || out_count == NULL) return 0;
    if (!is_retail_profile(instance->profile_id)) return 0;
    if (capacity < (size_t)instance->onchip.smpc_command_count) return 0;
    for (index = 0U; index < (size_t)instance->onchip.smpc_command_count; ++index)
        out_entries[index] = instance->onchip.smpc_command_entries[index];
    *out_count = (size_t)instance->onchip.smpc_command_count;
    return 1;
}

/* The CD access list reuses the shared entry type and copy contract. */
int vs_retail_discovery_get_cd(const vs_instance *instance,
                               vs_retail_discovery_entry *out_entries,
                               size_t capacity, size_t *out_count)
{
    if (instance == NULL) return 0;
    return retail_discovery_copy(instance, instance->onchip.cd_discovery_entries,
                                 instance->onchip.cd_discovery_count, out_entries,
                                 capacity, out_count);
}

/* The CD command log has its own entry type, so it copies directly under the
 * same retail-only no-partial-copy contract. */
int vs_retail_discovery_get_cd_commands(const vs_instance *instance,
                                        vs_retail_cd_command_entry *out_entries,
                                        size_t capacity, size_t *out_count)
{
    size_t index;

    if (instance == NULL || out_entries == NULL || out_count == NULL) return 0;
    if (!is_retail_profile(instance->profile_id)) return 0;
    if (capacity < (size_t)instance->onchip.cd_command_count) return 0;
    for (index = 0U; index < (size_t)instance->onchip.cd_command_count; ++index)
        out_entries[index] = instance->onchip.cd_command_entries[index];
    *out_count = (size_t)instance->onchip.cd_command_count;
    return 1;
}

vs_status vs_retail_read_memory(const vs_instance *instance, uint32_t address,
                                uint8_t *destination, size_t size)
{
    const uint8_t *source;

    if (instance == NULL || (destination == NULL && size != 0U))
        return VS_INVALID_ARGUMENT;
    if (!is_retail_profile(instance->profile_id)) return VS_UNSUPPORTED;

    source = retail_data_pointer(instance, address, size, 0);
    if (source == NULL) return VS_INVALID_ARGUMENT;
    if (size != 0U) (void)memcpy(destination, source, size);
    return VS_OK;
}

/* Only the documented cache-through byte view is admitted. IREG/COMREG
 * are write-only; SR/OREG are read-only. No ordinary RAM-copy path uses this. */
static const uint8_t *smpc_read(const vs_instance *instance, uint32_t address, size_t size)
{
    if (size != 1U) return NULL;
    if (address == UINT32_C(0x20100063)) return &instance->smpc_sf;
    if (address == UINT32_C(0x20100061)) return &instance->smpc_sr;
    if (address >= UINT32_C(0x20100021) && address <= UINT32_C(0x20100027) && (address & 1U))
        return &instance->smpc_oreg[(address-UINT32_C(0x20100021))/2U];
    return NULL;
}

static int smpc_write(vs_instance *instance, uint32_t address, size_t size, uint32_t value)
{
    const uint8_t byte = (uint8_t)value;
    if (size != 1U || instance->smpc_pending) return 0;
    if (address == UINT32_C(0x20100063)) {
        if (byte != 1U || instance->smpc_sf != 0U) return 0;
        instance->smpc_sf = 1U;
        return 1;
    }
    if (address >= UINT32_C(0x20100001) && address <= UINT32_C(0x20100005) && (address & 1U)) {
        const size_t index = (address-UINT32_C(0x20100001))/2U;
        const uint8_t admitted[] = {0U,0xcaU,0xf0U};
        if (instance->smpc_sf != 1U || byte != admitted[index]) return 0;
        instance->smpc_ireg[index] = byte;
        return 1;
    }
    if (address == UINT32_C(0x2010001f)) {
        /* Issue consumes this tick; completion needs a later dispatch tick.
         * Counter admission policy, not a Saturn timing restriction. */
        if (byte != 0x10U || instance->smpc_sf != 1U ||
            instance->smpc_ireg[0] != 0U || instance->smpc_ireg[1] != 0xcaU ||
            instance->smpc_ireg[2] != 0xf0U || instance->diagnostic_ticks >= UINT64_MAX - 1U) return 0;
        instance->smpc_snapshot = instance->logical_buttons;
        instance->smpc_due = instance->diagnostic_ticks + 1U;
        instance->smpc_pending = 1U;
        return 1;
    }
    return 0;
}

static void complete_smpc(vs_instance *instance)
{
    /* Public order: Up Down Left Right Start A B C X Y Z L R. */
    static const uint8_t bytes[] = {2,2,2,2,2,2,2,2,3,3,3,3,3};
    static const uint8_t masks[] = {0x10,0x20,0x40,0x80,8,4,1,2,0x40,0x20,0x10,8,0x80};
    if (!instance->smpc_pending || instance->smpc_due != instance->diagnostic_ticks) return;
    instance->smpc_oreg[0]=0xf1U; instance->smpc_oreg[1]=2U;
    instance->smpc_oreg[2]=instance->smpc_oreg[3]=0xffU;
    for (size_t bit=0;bit<13;++bit)
        if (instance->smpc_snapshot & (UINT32_C(1)<<bit))
            instance->smpc_oreg[bytes[bit]] &= (uint8_t)~masks[bit];
    instance->smpc_sr=0xccU;
    instance->smpc_sf=0;
    instance->smpc_pending=0;
}

static int graphics_pending(const vs_instance *m)
{
    const vs_graphics_job job = m->graphics_work.job;
    return job == VS_GRAPHICS_JOB_FETCH || job == VS_GRAPHICS_JOB_READ ||
           job == VS_GRAPHICS_JOB_WRITE || job == VS_GRAPHICS_JOB_ERASE ||
           job == VS_GRAPHICS_JOB_COMPOSING;
}

/* Disabled TV ignores inactive controls. With TV on, sprites remain active;
 * NBG0-off ignores only its own bitmap controls, never other active layers.
 * Profile 7 selects the tile tuple (CHCTLA 0x0000) or the inherited bitmap tuple
 * (CHCTLA 0x0032) by CHCTLA; any other active value is refused here, before the
 * FBCR composition trigger can publish a pixel. Returns the typed fault kind:
 * every legacy refusal is GRAPHICS_CONFIGURATION and only the profile-11 N1ON
 * branch can return NBG1_MODE or NBG1_CONFLICT. */
static vs_guest_fault_kind graphics_composition_admitted(const vs_instance *m)
{
    const uint16_t tv = vdp2_register_word(m, 0);
    const uint16_t bg = vdp2_register_word(m, 0x20);
    const uint16_t chctla = vdp2_register_word(m, 0x028U);
    /* Profile 8 draws indexed sprites, so it pins the all-palette 16-bit/dot
     * sprite tuple SPCTL=0x0000; profiles 1-7 keep the RGB tuple 0x0020.
     * Profile 9 admits SPTYPE 0 (0x0000) and SPTYPE 1 (0x0001); types 2-F are
     * refused here, before the FBCR=3 trigger can publish a pixel. */
    const uint16_t expected_spctl = is_indexed_profile(m->profile_id) ?
        UINT16_C(0x0000) : UINT16_C(0x0020);
    const uint16_t spctl = vdp2_register_word(m, 0xe0);
    const int spctl_ok = is_command_profile(m->profile_id) ?
        (spctl <= UINT16_C(0x0001)) : (spctl == expected_spctl);
    /* Profile 9 reads its per-sprite priority from PRISA-PRISD, so it must not
     * pin PRISA to the profile-8 value 2. */
    const int prisa_ok = is_command_profile(m->profile_id) ?
        1 : (vdp2_register_word(m, 0xf0) == 2);
    if (tv == 0) return VS_GUEST_FAULT_NONE;
    if (tv != 0x8000 || !spctl_ok || !prisa_ok ||
        vdp2_register_word(m, 0xec) != 0) return VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
    /* Profile 8 validates the whole PRINA word at the trigger independently of
     * the NBG0 tuple: a sprites-only composition (BGON=0) must still refuse a
     * reserved higher nibble instead of silently masking it to priority 0.
     * Profile 11 excepts only an admitted dual-plane word: nothing outside the
     * NBG0 field (bits 2-0) and the NBG1 field (bits 10-8) may be set. */
    if (is_indexed_profile(m->profile_id) &&
        vdp2_register_word(m, 0x0f8U) > UINT16_C(7)) {
        if (!(m->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 &&
              (vdp2_register_word(m, 0x0f8U) & (uint16_t)~UINT16_C(0x0707)) == 0U)) {
            return VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
        }
    }
    /* NBG0 off: sprites remain active and no background source is selected, so
     * an arbitrary CHCTLA must not refuse a sprites-only composition. */
    if (bg == 0U) return VS_GUEST_FAULT_NONE;
    /* Profile 11's NBG1 dual-plane branch: N1ON (BGON bit 1) selects it. An
     * unsupported NBG1 mode or a 16.77M-colour NBG0 is a distinct typed fault;
     * the last good frame is retained. */
    if (m->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 &&
        (bg & UINT16_C(0x0002)) != 0U) {
        if ((bg & UINT16_C(0x0200)) != 0U || (chctla & UINT16_C(0x3f00)) != 0U)
            return VS_GUEST_FAULT_GRAPHICS_NBG1_MODE;
        /* The pinned RGB555 bitmap tuple (0x0032) is a legitimate single-plane
         * NBG0 mode; with N1ON set it is an unsupported combination, not a
         * display conflict. The 16.77M-colour encoding is not pinned in the
         * repo, so the conflict kind is reserved for a non-cell, non-bitmap
         * mode and recorded as [I] policy. */
        if (chctla == UINT16_C(0x0032))
            return VS_GUEST_FAULT_GRAPHICS_NBG1_MODE;
        if ((chctla & UINT16_C(0x0030)) == UINT16_C(0x0030))
            return VS_GUEST_FAULT_GRAPHICS_NBG1_CONFLICT;
        if (chctla != 0x0000U || !vdp2_nbg1_dual_plane_configuration_admitted(m))
            return VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
        return VS_GUEST_FAULT_NONE;
    }
    if (chctla == 0x0000U) {
        /* Tile: BGON bit 0 is N0ON (0 or 1); the plane is transparent when off. */
        if (bg != 0x0000U && bg != 0x0001U) return VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
        return bg == 0 || vdp2_tile_configuration_admitted(m) ?
            VS_GUEST_FAULT_NONE : VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
    }
    if (chctla == 0x0032U) {
        /* Inherited bitmap: BGON 0x0101 is NBG0 plus opaque RGB. */
        if (bg != 0x0000U && bg != 0x0101U) return VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
        return bg == 0 || vdp2_configuration_admitted(m) ?
            VS_GUEST_FAULT_NONE : VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
    }
    return VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
}

static void graphics_fault(vs_instance *m, vs_guest_fault_kind kind, uint32_t address,
                           uint32_t valid);

static const uint8_t *graphics_memory(const vs_instance *m, uint32_t address, size_t size)
{
    if (window_valid(address, size, UINT32_C(0x05c00000), sizeof m->vdp1_vram))
        return m->vdp1_vram + (address - UINT32_C(0x05c00000));
    if (window_valid(address, size, UINT32_C(0x05c80000), sizeof m->vdp1_surfaces[0]))
        return m->vdp1_surfaces[m->graphics_work.drawing_surface] + (address - UINT32_C(0x05c80000));
    return NULL;
}

static int graphics_register_write(vs_instance *m, uint32_t address, size_t size, uint32_t value)
{
    vs_graphics_work_info *w = &m->graphics_work;
    const uint32_t offset = address - UINT32_C(0x05d00000);
    vs_guest_fault_kind failure = VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
    if (size != 2 || offset > 0x0a || (offset & 1)) goto refuse;
    /* A word store drives only the low 16 bits, including sign-extended MOV.W sources. */
    value = (uint16_t)value;
    if (offset == 0 && value != 0) goto refuse;
    if (offset == 4) {
        if (value > 1) goto refuse;
        failure = VS_GUEST_FAULT_GRAPHICS_TRANSITION;
        if (value == 0) {
            if (graphics_pending(m)) goto refuse;
        } else {
            if (w->job != VS_GRAPHICS_JOB_IDLE && w->job != VS_GRAPHICS_JOB_CHANGED) goto refuse;
            const uint32_t front = w->front_surface, drawing = w->drawing_surface;
            const uint32_t edsr = (w->edsr & 2U) >> 1;
            const uint64_t last_cpu = w->last_cpu_attempts, last_device = w->last_device_units;
            const uint64_t total_cpu = w->total_cpu_attempts, total_device = w->total_device_units;
            *w = (vs_graphics_work_info){.last_cpu_attempts=last_cpu, .last_device_units=last_device,
                .total_cpu_attempts=total_cpu, .total_device_units=total_device,
                .front_surface=front, .drawing_surface=drawing, .edsr=edsr,
                .job=VS_GRAPHICS_JOB_FETCH, .command_address=0x05c00000};
            /* Profile 12 latches SPTYPE at the draw/FETCH trigger, before the
             * sprite READ decodes any source word. The same value drives both
             * the source CC refusal and the priority comparator, so a guest
             * SPCTL write between the draw and the FBCR=3 composition cannot
             * make the two paths disagree on the PR/CC bit width. */
            if (is_breadth_profile(m->profile_id))
                m->graphics_sprite_sptype = vdp2_register_word(m, 0x0e0U) & UINT16_C(0x0f);
            m->vdp1_word = 0;
            m->vdp1_next_command_address = 0;
            /* The PTMR=1 list start is the load-bearing run boundary: a return
             * in a new list run must not pop a call left by the previous run. */
            m->vdp1_return_address = 0;
            m->vdp1_return_valid = 0;
            write_u16_be(m->vdp1_registers + 0x10, (uint16_t)edsr);
        }
    } else if (offset == 2) {
        if (value != 2 && value != 3) goto refuse;
        failure = VS_GUEST_FAULT_GRAPHICS_TRANSITION;
        if (value == 2) {
            if (w->job != VS_GRAPHICS_JOB_DRAWN) goto refuse;
            const uint16_t left = read_u16_be(m->vdp1_registers + 8);
            const uint16_t right = read_u16_be(m->vdp1_registers + 10);
            const uint32_t x = ((left >> 9) & 63U) * 8U, y = left & 511U;
            const uint32_t end = (right >> 9) * 8U, bottom = right & 511U;
            failure = VS_GUEST_FAULT_GRAPHICS_RANGE;
            if (end <= x || end > 512 || bottom < y || bottom >= 256) goto refuse;
            m->vdp1_erase_x=x; m->vdp1_erase_y=y;
            m->vdp1_erase_width=end-x; m->vdp1_erase_height=bottom-y+1;
            m->vdp1_erase_pixel=0;
            m->vdp1_erase_fill=read_u16_be(m->vdp1_registers+6);
            w->job=VS_GRAPHICS_JOB_ERASE;
        } else {
            if (w->job != VS_GRAPHICS_JOB_ERASED) goto refuse;
            /* Defensive duplicate of the run-boundary reset: the FBCR=3
             * composition trigger ends the draw run, so a return in a later
             * list cannot consume a call from this one. */
            m->vdp1_return_address = 0;
            m->vdp1_return_valid = 0;
            failure = graphics_composition_admitted(m);
            if (failure != VS_GUEST_FAULT_NONE) goto refuse;
            /* Latch the tile-vs-bitmap source at trigger time so a mid-composition
             * CHCTLA write cannot switch the source under the pre-render. */
            m->graphics_tile_mode = (uint32_t)(is_tile_profile(m->profile_id) &&
                                               vdp2_register_word(m, 0x028U) == 0x0000U);
            m->graphics_display = vdp2_register_word(m, 0) == 0x8000;
            /* Latch PRINA at the trigger so a mid-composition PRINA write cannot
             * change the priority of the remaining pixels; the latched word was
             * validated by graphics_composition_admitted above (0..7, or the
             * admitted dual-plane word on profile 11). */
            m->graphics_prina = vdp2_register_word(m, 0x0f8U) & UINT16_C(7);
            /* Profile 11 latches the NBG1 enable and its PRINA field (bits 10-8)
             * with the rest of the frame state, so a mid-composition write
             * cannot switch the second plane under the compositor. */
            m->graphics_background_nbg1 =
                (uint32_t)((vdp2_register_word(m, 0x020U) & UINT16_C(0x0002)) != 0U);
            m->graphics_prina_nbg1 =
                (uint32_t)((vdp2_register_word(m, 0x0f8U) >> 8U) & UINT16_C(7));
            /* Profile 9 latches SPTYPE with the rest of the admitted frame state
             * so a mid-composition SPCTL write cannot change the PR bit width
             * under the pre-render. */
            if (is_command_profile(m->profile_id))
                m->graphics_sptype = vdp2_register_word(m, 0x0e0U) & UINT16_C(0x0f);
            /* Profile 12 latches the sprite offset with the rest of the frame
             * state so a mid-composition 1800E6H write cannot change the CRAM
             * index under the pre-render. */
            if (is_breadth_profile(m->profile_id))
                m->graphics_sprite_offset =
                    (uint32_t)((vdp2_register_word(m, 0x0e6U) >> 4U) & UINT16_C(7));
            m->graphics_background = m->graphics_tile_mode ?
                (uint32_t)(vdp2_register_word(m, 0x020U) & 1U) :
                (uint32_t)(vdp2_register_word(m, 0x020U) == 0x0101);
            m->graphics_pixel = 0;
            const uint32_t front=w->front_surface;
            w->front_surface=w->drawing_surface; w->drawing_surface=front;
            w->job=VS_GRAPHICS_JOB_COMPOSING;
            /* Tile background into the back buffer before the sprite overlay. On
             * an out-of-range character the back buffer is dirty but never
             * flipped, so the last good published frame is retained. */
            if (m->graphics_tile_mode && m->graphics_background) {
                const vs_guest_fault_kind kf = is_indexed_profile(m->profile_id) ?
                    vs_vdp2_tile_render_marked(
                        &m->vdp2, m->vdp2_vram, sizeof m->vdp2_vram,
                        vdp2_register_word(m, 0x070U), vdp2_register_word(m, 0x074U),
                        vdp2_register_word(m, 0x020U),
                        m->graphics_frames[m->graphics_published ^ 1U]) :
                    vs_vdp2_tile_render(
                        &m->vdp2, m->vdp2_vram, sizeof m->vdp2_vram,
                        vdp2_register_word(m, 0x070U), vdp2_register_word(m, 0x074U),
                        vdp2_register_word(m, 0x020U),
                        m->graphics_frames[m->graphics_published ^ 1U]);
                if (kf != VS_GUEST_FAULT_NONE) {
                    graphics_fault(m, kf, UINT32_C(0x05e00000), 0);
                    w->job = VS_GRAPHICS_JOB_CHANGED;
                    return 1;
                }
            }
            /* Profile 11's NBG1 pre-render: the plane renders from its own PNT
             * base with independent SCXIN1/SCYIN1 into the third buffer. The
             * fraction words are never read (11.8 with the fraction dropped).
             * On an out-of-range fetch the frame is never flipped, so the last
             * good published frame is retained. */
            if (m->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1 &&
                m->graphics_tile_mode && m->graphics_background_nbg1) {
                const vs_guest_fault_kind kf = vs_vdp2_nbg1_render_marked(
                    &m->vdp2, m->vdp2_vram, sizeof m->vdp2_vram, nbg1_pnt_base(m),
                    vdp2_register_word(m, 0x080U), vdp2_register_word(m, 0x084U),
                    vdp2_register_word(m, 0x020U), m->graphics_nbg1_plane);
                if (kf != VS_GUEST_FAULT_NONE) {
                    graphics_fault(m, kf, UINT32_C(0x05e00000), 0);
                    w->job = VS_GRAPHICS_JOB_CHANGED;
                    return 1;
                }
            }
        }
    } else {
        failure = VS_GUEST_FAULT_GRAPHICS_TRANSITION;
        /* Profile 8's EWDR is a raw indexed word; the pinned transparent erase
         * fill 0x0000 is the only admitted value. The value check deliberately
         * runs before the pending check: a nonzero EWDR reports a
         * GRAPHICS_CONFIGURATION fault regardless of a pending job. */
        if (offset == 6 && is_indexed_profile(m->profile_id) && value != 0) {
            failure = VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
            goto refuse;
        }
        if (graphics_pending(m)) goto refuse;
        failure = VS_GUEST_FAULT_GRAPHICS_RANGE;
        if (offset == 8 && ((value & 0x8000U) || (value & 511U) >= 256)) goto refuse;
        if (offset == 10 && ((value >> 9) == 0 || (value >> 9) > 64 || (value & 511U) >= 256)) goto refuse;
    }
    write_u16_be(m->vdp1_registers + offset, (uint16_t)value);
    return 1;
refuse:
    set_data_fault(m, failure, address);
    return 0;
}

static void graphics_fault(vs_instance *m, vs_guest_fault_kind kind, uint32_t address, uint32_t valid)
{
    /* Device faults have no CPU program counter; the ring must agree with the
     * advance result, which clears fault_pc_valid for the same faults. */
    record_fault(m, kind, 0, 0, 0, address, valid, 0);
    m->fault_device=1;
}

/* Profile 8's trigger-latched tile frame carries an internal bit-15 opacity
 * marker: a clear bit is a transparent cell and the publication mask removes
 * the marker. Profiles 1-7 read the unmarked frame verbatim. */
static uint16_t tile_background_word(const vs_instance *m, uint32_t pixel)
{
    const uint16_t word = read_u16_be(m->graphics_frames[m->graphics_published ^ 1U] + pixel * 2U);
    if (is_indexed_profile(m->profile_id) && (word & UINT16_C(0x8000)) == 0U) return 0U;
    return word;
}

/* Profile 8 interprets CMDXA/CMDYA as signed 16-bit coordinates and clips the
 * destination rectangle to the 512x256 drawing surface. Returns nonzero and the
 * word index only when the destination pixel is in-surface; a negative or
 * over-surface pixel is skipped without wrapping to another row or past the
 * surface. */
static int indexed_surface_index(const vs_instance *m, uint32_t pixel, uint32_t *out_index)
{
    const int32_t x = (int32_t)(int16_t)m->vdp1_x + (int32_t)(pixel % m->vdp1_width);
    const int32_t y = (int32_t)(int16_t)m->vdp1_y + (int32_t)(pixel / m->vdp1_width);
    if (x < 0 || x > 511 || y < 0 || y > 255) return 0;
    *out_index = (uint32_t)y * 512U + (uint32_t)x;
    return 1;
}

/* The shared sprite tail: advance the pixel cursor, reset the row-end state on a
 * row boundary, and choose the next job. Both a stored write and a skipped
 * clipped pixel run it exactly once. */
static void finish_sprite_pixel(vs_instance *m, vs_graphics_work_info *w)
{
    ++m->vdp1_pixel;
    if (m->vdp1_pixel % m->vdp1_width == 0) m->vdp1_end_codes = 0;
    if (m->vdp1_pixel == m->vdp1_width * m->vdp1_height) {
        if (is_command_profile(m->profile_id))
            w->command_address = m->vdp1_next_command_address;
        else
            w->command_address += 32;
        m->vdp1_word = 0; w->job = VS_GRAPHICS_JOB_FETCH;
    } else {
        w->job = VS_GRAPHICS_JOB_READ;
    }
}

/* One unit per invocation; all noncharged transitions take constant work. */
static void graphics_step(vs_instance *m)
{
    vs_graphics_work_info *w=&m->graphics_work;
    if (!graphics_pending(m)) return;
    /* A clipped profile-8 pixel is skipped before the per-step charge: the
     * source READ already charged one read, and the skipped WRITE charges no
     * drawing write, transaction unit or device unit. */
    if (w->job == VS_GRAPHICS_JOB_WRITE && is_indexed_profile(m->profile_id)) {
        uint32_t surface_index;
        if (!indexed_surface_index(m, m->vdp1_pixel, &surface_index)) {
            finish_sprite_pixel(m, w);
            return;
        }
    }
    uint64_t *category = w->job == VS_GRAPHICS_JOB_FETCH ? &w->command_words :
        w->job == VS_GRAPHICS_JOB_READ ? &w->source_reads :
        w->job == VS_GRAPHICS_JOB_WRITE ? &w->drawing_writes :
        w->job == VS_GRAPHICS_JOB_COMPOSING ? &w->composition_pixels : &w->erase_pixels;
    const uint64_t cap = w->job == VS_GRAPHICS_JOB_FETCH ? VS_GRAPHICS_COMMAND_WORDS_PER_LIST :
        w->job == VS_GRAPHICS_JOB_READ ? VS_GRAPHICS_SOURCE_READS_PER_LIST :
        w->job == VS_GRAPHICS_JOB_WRITE ? VS_GRAPHICS_DRAWING_WRITES_PER_LIST :
        w->job == VS_GRAPHICS_JOB_COMPOSING ? VS_GRAPHICS_COMPOSITION_PIXELS_PER_TRANSACTION : VS_GRAPHICS_ERASE_PIXELS_PER_TRANSACTION;
    const uint32_t address = w->job == VS_GRAPHICS_JOB_FETCH ? w->command_address + m->vdp1_word*2 :
        w->job == VS_GRAPHICS_JOB_READ ?
            (is_indexed_profile(m->profile_id) && !is_breadth_profile(m->profile_id) ?
                 0x05c00000U+m->vdp1_source+m->vdp1_pixel/2U :
                 0x05c00000U+m->vdp1_source+m->vdp1_pixel*2U) : 0;
    if (*category >= cap) {
        /* The 4,096 fetched-word cap is the sole enforced list bound. A
         * profile-9 FETCH at the cap is a list exhaustion; every other cap and
         * every non-FETCH job keeps the generic graphics limit. The record
         * counter stays reported work info and is never a bound. */
        if (is_command_profile(m->profile_id) && w->job == VS_GRAPHICS_JOB_FETCH)
            graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED, address, 1);
        else
            graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LIMIT, address, address != 0);
        return;
    }
    if (w->transaction_units >= VS_GRAPHICS_UNITS_PER_TRANSACTION) {
        graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LIMIT, address, address != 0); return;
    }
    if (w->job == VS_GRAPHICS_JOB_COMPOSING && m->video_frame_id == UINT64_MAX) {
        graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LIMIT, 0, 0); return;
    }
    if (is_command_profile(m->profile_id) && w->job == VS_GRAPHICS_JOB_FETCH) {
        /* Profile 9 derives the next record address from guest data. Guard the
         * fetch site before the per-word charge and the unguarded read so an
         * out-of-range or misaligned target can never bill an unfetched word or
         * dereference outside vdp1_vram. The 0x7FFE0 upper bound leaves room for
         * the full 16-word record fetch. */
        const uint32_t offset = w->command_address - UINT32_C(0x05c00000);
        if ((offset & UINT32_C(0x1F)) != 0U || offset > UINT32_C(0x7FFE0)) {
            graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LINK_TARGET, w->command_address, 1);
            return;
        }
    }
    ++*category; ++w->transaction_units; ++w->total_device_units; ++w->last_device_units;
    if (w->job == VS_GRAPHICS_JOB_COMPOSING) {
        const uint32_t p = m->graphics_pixel;
        const uint32_t offset = (p / 320U * 512U + p % 320U) * 2U;
        uint16_t color = 0;
        if (m->graphics_display) {
            const uint16_t sprite = read_u16_be(m->vdp1_surfaces[w->front_surface] + offset);
            if (is_indexed_profile(m->profile_id)) {
                /* Profile 8 resolves priority per pixel. The sprite is opaque
                 * when its raw 4-bit code is nonzero; NBG0 tile opacity is the
                 * internal bit-15 marker and the bitmap path is raw-opaque. A
                 * zero priority is transparent, the larger 3-bit priority wins
                 * and an equal priority gives the sprite the tie (34-GATE item
                 * 3). Effective NBG0 opacity requires the raw opacity AND a
                 * nonzero PRINA, so PRINA=0 makes an opaque tile transparent. */
                uint32_t sprite_priority;
                if (is_command_profile(m->profile_id)) {
                    /* Profile 9 reads PR2-PR0 from the raw surface word, per the
                     * latched SPTYPE. Type 0 carries PR1-PR0 in bits 15-14 (PR2
                     * reads 0); type 1 carries PR2-PR0 in bits 15-13. PR2-PR0
                     * select one of the two 3-bit fields in PRISA-PRISD
                     * (38-GATE rows 1-5). The field is read live, matching
                     * profile 8's live PRISA read. */
                    const uint32_t sptype = is_breadth_profile(m->profile_id) ?
                        m->graphics_sprite_sptype : m->graphics_sptype;
                    const uint32_t pr = (sptype == 0U) ?
                        (((uint32_t)sprite >> 14U) & UINT32_C(0x3)) :
                        (((uint32_t)sprite >> 13U) & UINT32_C(0x7));
                    const size_t pr_offset = 0x0f0U + (size_t)(pr >> 1U) * 2U;
                    const uint32_t pr_shift = (pr & 1U) ? 8U : 0U;
                    sprite_priority =
                        ((uint32_t)vdp2_register_word(m, pr_offset) >> pr_shift) & 7U;
                } else {
                    sprite_priority = vdp2_register_word(m, 0x0f0U) & 7U;
                }
                const uint32_t nbg0_priority = m->graphics_prina;
                /* Profile 12 tests the full 8-bit dot; a zero dot is the
                 * transparent code and any nonzero dot is opaque. Profiles 8-11
                 * keep the inherited 4-bit test. */
                const int sprite_opaque = is_breadth_profile(m->profile_id) ?
                    ((sprite & UINT16_C(0x00FF)) != 0U) :
                    ((sprite & UINT16_C(0x000F)) != 0U);
                uint16_t nbg0_word = 0U;
                int nbg0_raw_opaque = 0;

                if (m->graphics_background) {
                    if (m->graphics_tile_mode) {
                        nbg0_word = tile_background_word(m, p);
                        nbg0_raw_opaque = (nbg0_word & UINT16_C(0x8000)) != 0U;
                    } else {
                        nbg0_word = read_u16_be(m->vdp2_vram + offset);
                        nbg0_raw_opaque = 1;
                    }
                }
                /* Decode the sprite CRAM entry once: the profile-11 three-layer
                 * branch and the legacy two-layer branch both publish it.
                 * Profile 12 reads the 11-bit index (bank bits 10-8 plus the
                 * 8-bit dot) from the raw word and adds the latched sprite
                 * offset to the high-order 3 bits; the 0x7FF mask wraps modulo
                 * 2,048 so no unmasked index reaches the CRAM array. Profiles
                 * 8-11 keep the inherited 7-bit palette * 16 + 4-bit code
                 * mapping. */
                const uint16_t sprite_color = is_breadth_profile(m->profile_id) ?
                    m->vdp2.cram[(((uint32_t)sprite & UINT32_C(0x7FF)) +
                                  ((uint32_t)m->graphics_sprite_offset << 8U)) &
                                 UINT32_C(0x7FF)] :
                    m->vdp2.cram[((sprite >> 4U) & UINT16_C(0x007F)) * 16U +
                                 (sprite & UINT16_C(0x000F))];
                if (m->profile_id == VS_PROFILE_DIRECT_LOAD_SH2_NBG1) {
                    /* The NBG1 plane is read only when its latched enable is set;
                     * the pick reduces to the two-layer result when it is off or
                     * its priority is 0, so the profile-11 single-plane frame is
                     * byte-identical to profile 10. */
                    uint16_t nbg1_word = 0U;
                    int nbg1_raw_opaque = 0;
                    if (m->graphics_background_nbg1) {
                        nbg1_word = read_u16_be(m->graphics_nbg1_plane + p * 2U);
                        nbg1_raw_opaque = (nbg1_word & UINT16_C(0x8000)) != 0U;
                    }
                    switch (vs_vdp2_priority_pick_three(sprite_priority, sprite_opaque,
                                                        nbg0_priority, nbg0_raw_opaque,
                                                        m->graphics_prina_nbg1,
                                                        nbg1_raw_opaque)) {
                    case VS_VDP2_LAYER_SPRITE: color = sprite_color; break;
                    case VS_VDP2_LAYER_NBG0:
                        color = (uint16_t)(nbg0_word & UINT16_C(0x7fff)); break;
                    case VS_VDP2_LAYER_NBG1:
                        color = (uint16_t)(nbg1_word & UINT16_C(0x7fff)); break;
                    default: color = 0U; break;
                    }
                } else if (vs_vdp2_priority_sprite_wins(sprite_priority, sprite_opaque,
                                                        nbg0_priority, nbg0_raw_opaque)) {
                    color = sprite_color;
                } else if (nbg0_raw_opaque && nbg0_priority != 0U) {
                    color = (uint16_t)(nbg0_word & UINT16_C(0x7fff));
                } else {
                    color = 0U;
                }
            } else {
                if (sprite && !(sprite & 0x8000U)) {
                    graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_CONFIGURATION, 0x05c80000U + offset, 1); return;
                }
                color = sprite & 0x8000U ? sprite : m->graphics_background ?
                    (m->graphics_tile_mode ?
                        tile_background_word(m, p) :
                        read_u16_be(m->vdp2_vram + offset)) : 0;
            }
        }
        write_u16_be(m->graphics_frames[m->graphics_published ^ 1U] + p * 2U, color & 0x7fffU);
        if (++m->graphics_pixel == VS_GRAPHICS_COMPOSITION_PIXELS_PER_TRANSACTION) {
            m->graphics_published ^= 1U;
            ++m->video_frame_id;
            m->video_frame_availability = VIDEO_FRAME_AVAILABLE;
            w->job = VS_GRAPHICS_JOB_CHANGED;
        }
        return;
    }
    if (w->job == VS_GRAPHICS_JOB_FETCH) {
        /* The profile-9 fetch-site guard above validated the target before the
         * per-word charge, so this read is always inside vdp1_vram. */
        m->vdp1_command[m->vdp1_word++]=read_u16_be(m->vdp1_vram+(address-0x05c00000U));
        if (m->vdp1_word != 16) return;
        ++w->command_records;
        const uint16_t *c=m->vdp1_command;
        const int indexed = is_indexed_profile(m->profile_id);
        const int command = is_command_profile(m->profile_id);
        if (command) {
            /* END is bit 15 and is checked before JP: only exactly 0x8000 with a
             * zero payload terminates, so an END bit with JP or payload bits is a
             * command fault rather than a jump. */
            if (c[0] & UINT16_C(0x8000)) {
                if (c[0] != UINT16_C(0x8000)) goto command_fault;
                for (unsigned i=1;i<16;++i) if (c[i]) goto command_fault;
                w->edsr |= 2; write_u16_be(m->vdp1_registers+0x10,(uint16_t)w->edsr);
                w->job=VS_GRAPHICS_JOB_DRAWN; return;
            }
            const uint32_t jp=(uint32_t)(c[0]>>12U)&7U;
            /* Profile 12 admits JP 2/3/6/7 (call/return) in addition to
             * 0/1/4/5; profiles 9/10/11 keep the inherited 0/1/4/5 set. The
             * new branch sits inside the exact-equality breadth predicate. */
            const int breadth_jp = is_breadth_profile(m->profile_id) &&
                                   (jp==2U||jp==3U||jp==6U||jp==7U);
            if ((c[0]&UINT16_C(0x0FFF))!=0U ||
                !(jp==0U||jp==1U||jp==4U||jp==5U||breadth_jp)) goto command_fault;
            uint32_t next;
            if (jp==1U||jp==5U||jp==2U||jp==6U) {
                /* CMDLINK is a VRAM address / 8; a 16-bit value times 8 fits in
                 * uint32_t. Validate before any fetch. */
                const uint32_t target=(uint32_t)c[1]*8U;
                if ((target&UINT32_C(0x1F))!=0U || target>UINT32_C(0x7FFE0)) {
                    graphics_fault(m,VS_GUEST_FAULT_GRAPHICS_LINK_TARGET,
                                   UINT32_C(0x05C00000)+target,1); return;
                }
                next=UINT32_C(0x05C00000)+target;
            } else if (jp==3U||jp==7U) {
                /* Return: pop the resume slot; CMDLINK is ignored, so a nonzero
                 * or misaligned CMDLINK on a return is not validated. */
                if (!m->vdp1_return_valid) {
                    graphics_fault(m,VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY,
                                   w->command_address,1); return;
                }
                next=m->vdp1_return_address;
            } else {
                next=w->command_address+32U;
            }
            /* A sequential advance from 0x7FFE0 would land at 0x80000, past the
             * last record; raise LINK_TARGET because no fetch can occur. */
            if ((next-UINT32_C(0x05C00000))>UINT32_C(0x7FFE0)) {
                graphics_fault(m,VS_GUEST_FAULT_GRAPHICS_LINK_TARGET,next,1); return;
            }
            if (jp==2U||jp==6U) {
                /* Call: test the valid bit before writing so a nested call never
                 * overwrites the held slot, then push and validate the resume
                 * (call-site + 0x20H) at decode against the sequential bounds. */
                if (m->vdp1_return_valid) {
                    graphics_fault(m,VS_GUEST_FAULT_GRAPHICS_CALL_NESTED,
                                   w->command_address,1); return;
                }
                const uint32_t resume=w->command_address+32U;
                if (((resume-UINT32_C(0x05C00000))&UINT32_C(0x1F))!=0U ||
                    (resume-UINT32_C(0x05C00000))>UINT32_C(0x7FFE0)) {
                    graphics_fault(m,VS_GUEST_FAULT_GRAPHICS_LINK_TARGET,resume,1); return;
                }
                m->vdp1_return_address=resume; m->vdp1_return_valid=1;
            } else if (jp==3U||jp==7U) {
                m->vdp1_return_valid=0;
            }
            m->vdp1_next_command_address=next;
            if (jp==2U||jp==3U||jp==4U||jp==5U||jp==6U||jp==7U) {
                /* Call, return and both skip modes transition at decode and never
                 * draw; only JP 0/1 reach the draw path. */
                w->command_address=next; m->vdp1_word=0; w->job=VS_GRAPHICS_JOB_FETCH; return;
            }
        } else {
            if (c[0] != 0 && c[0] != 0x8000) goto command_fault;
        }
        for (unsigned i=1;i<16;++i) {
            const int used = (i==2 || i==4 || i==5 || i==6 || i==7) ||
                             (i==3 && indexed) || (i==1 && command);
            if (((!command && c[0] == 0x8000) || !used) && c[i]) goto command_fault;
        }
        if (c[0] == 0x8000) {
            w->edsr |= 2; write_u16_be(m->vdp1_registers+0x10,(uint16_t)w->edsr);
            w->job=VS_GRAPHICS_JOB_DRAWN; return;
        }
        if (indexed) {
            /* Mode 0 (16-colour colour bank) with ECD 0/1 and SPD 0, leaving the
             * 7-bit palette (bits 10-4). Profile 8 requires PR bits 15-14, CC
             * bits 13-11 and low 4 bits zero. Profile 9 admits PR bits 15-13 as
             * its model-policy priority carrier while still refusing CC bits
             * 12-11 and low bits 3-0. Profile 12 admits colour mode 4 only: the
             * mask 0xFF5F leaves ECD (bit 7) and the mode field bit 5 free, the
             * mode check requires bits 5-3 to be exactly 4, and CMDCOLR bits 7-0,
             * the source alignment and the size high bits are refused. */
            const int common_bad = (c[2] & UINT16_C(0xFF7F)) != 0 ||
                                   (c[4] & 3U) != 0 || (c[5] & 0xC000U) != 0;
            if (is_breadth_profile(m->profile_id)) {
                if ((c[2] & UINT16_C(0xFF5F)) != 0 ||
                    ((c[2] >> 3U) & 7U) != 4U ||
                    (c[3] & UINT16_C(0x00FF)) != 0 ||
                    (c[4] & 3U) != 0 || (c[5] & UINT16_C(0xC000U)) != 0) {
                    goto command_fault;
                }
            } else if (is_command_profile(m->profile_id)) {
                if (common_bad || (c[3] & UINT16_C(0x180F)) != 0) goto command_fault;
            } else if (common_bad || (c[3] & UINT16_C(0xF80F)) != 0) {
                goto command_fault;
            }
        } else if (c[2] != 0x0028 || (c[5]&0xc000U)) {
            goto command_fault;
        }
        m->vdp1_width=((c[5]>>8)&63U)*8; m->vdp1_height=c[5]&255U;
        m->vdp1_source=(uint32_t)c[4]*8; m->vdp1_x=c[6]; m->vdp1_y=c[7];
        const uint32_t pixels=m->vdp1_width*m->vdp1_height;
        /* Profile 12 reads one 16-bit word per dot, so its source span is
         * pixels*2; profiles 8-11 keep the two-nibbles-per-byte span. */
        const uint32_t span=(indexed && !is_breadth_profile(m->profile_id)) ?
            pixels/2U : pixels*2U;
        /* Profiles 1-7 keep the exact rectangle-fit fault; profile 8 admits any
         * signed rectangle and clips it in the write path. */
        if (!pixels || pixels > VS_GRAPHICS_SOURCE_PIXELS_PER_SPRITE ||
            m->vdp1_source > sizeof m->vdp1_vram || span > sizeof m->vdp1_vram-m->vdp1_source ||
            (!indexed &&
             (m->vdp1_x > 512 || m->vdp1_width > 512-m->vdp1_x ||
              m->vdp1_y > 256 || m->vdp1_height > 256-m->vdp1_y))) {
            graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_RANGE, w->command_address, 1); return;
        }
        m->vdp1_pixel=m->vdp1_end_codes=0; w->source_address=0x05c00000U+m->vdp1_source;
        w->job=VS_GRAPHICS_JOB_READ; return;
    }
    if (w->job == VS_GRAPHICS_JOB_ERASE) {
        const uint32_t p=m->vdp1_erase_pixel++;
        const uint32_t index=(m->vdp1_erase_y+p/m->vdp1_erase_width)*512+m->vdp1_erase_x+p%m->vdp1_erase_width;
        write_u16_be(m->vdp1_surfaces[w->front_surface]+index*2,m->vdp1_erase_fill);
        if (m->vdp1_erase_pixel == m->vdp1_erase_width*m->vdp1_erase_height) w->job=VS_GRAPHICS_JOB_ERASED;
        return;
    }
    if (w->job == VS_GRAPHICS_JOB_READ) {
        w->source_address=address;
        if (is_breadth_profile(m->profile_id)) {
            /* One 16-bit big-endian word per dot. The low 8 bits are the dot,
             * bits 15-13 carry the source PR/CC per the live SPTYPE. A non-zero
             * CC is a typed command refusal (colour calculation is impossible in
             * colour-bank mode); 0xFF is the end code only under ECD=0, and 0x00
             * is the transparent code. */
            const uint16_t word=read_u16_be(m->vdp1_vram+m->vdp1_source+m->vdp1_pixel*2U);
            const uint32_t dot=(uint32_t)(word & UINT16_C(0x00FF));
            /* The draw/FETCH latch, not the live register: the comparator reads
             * the same latched value at composition. */
            const uint32_t sptype=m->graphics_sprite_sptype;
            const uint32_t cc=(sptype == 0U) ?
                (((uint32_t)word >> 11U) & UINT32_C(7)) :
                (((uint32_t)word >> 11U) & UINT32_C(3));
            const uint32_t ecd=((uint32_t)m->vdp1_command[2] & UINT32_C(0x0080)) != 0U;
            if (cc != 0U) {
                graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_COMMAND, address, 1);
                return;
            }
            if (ecd == 0U && dot == 0xFFU) {
                if (++m->vdp1_end_codes == 2U)
                    m->vdp1_pixel += m->vdp1_width-1-m->vdp1_pixel%m->vdp1_width;
            } else if (dot != 0U) {
                /* Bank bits 12-8 come from CMDCOLR (bits 10-8 are CRAM-relevant;
                 * bits 12-11 are carried but unused), the source PR/CC rides in
                 * surface bits 15-13 so the comparator reads it, and the dot
                 * supplies bits 7-0. */
                m->vdp1_pending=(uint16_t)((m->vdp1_command[3] & UINT16_C(0x1F00)) |
                                           (word & UINT16_C(0xE000)) | (uint16_t)dot);
                w->job=VS_GRAPHICS_JOB_WRITE; return;
            }
        } else if (is_indexed_profile(m->profile_id)) {
            /* Two pixels per byte, high nibble left. The end code 0xF is
             * undrawn and ends the row on its second occurrence unless ECD=1;
             * code 0 is transparent. */
            const uint32_t packed=m->vdp1_vram[m->vdp1_source+m->vdp1_pixel/2U];
            const uint32_t code=(m->vdp1_pixel & 1U) ? (packed & 0x0fU) : (packed >> 4U);
            const uint32_t ecd=((uint32_t)m->vdp1_command[2] >> 7U) & 1U;
            if (ecd == 0U && code == 0x0fU) {
                if (++m->vdp1_end_codes == 2)
                    m->vdp1_pixel += m->vdp1_width-1-m->vdp1_pixel%m->vdp1_width;
            } else if (code != 0U) {
                m->vdp1_pending=(uint16_t)((m->vdp1_command[3] & UINT16_C(0xFFF0)) | code);
                w->job=VS_GRAPHICS_JOB_WRITE; return;
            }
        } else {
            const uint16_t pixel=read_u16_be(m->vdp1_vram+m->vdp1_source+m->vdp1_pixel*2);
            if (pixel && pixel < 0x7fff) {graphics_fault(m,VS_GUEST_FAULT_GRAPHICS_COMMAND,address,1);return;}
            if (pixel & 0x8000U) {m->vdp1_pending=pixel;w->job=VS_GRAPHICS_JOB_WRITE;return;}
            if (pixel == 0x7fff && ++m->vdp1_end_codes == 2)
                m->vdp1_pixel += m->vdp1_width-1-m->vdp1_pixel%m->vdp1_width;
        }
    } else {
        uint32_t index;
        if (is_indexed_profile(m->profile_id)) {
            /* The top-of-step guard already skipped an out-of-surface pixel, but
             * consume the bounds result here too so the store never depends on a
             * distant invariant: a future path that reaches WRITE without the
             * guard cannot write an uninitialized index. */
            if (!indexed_surface_index(m, m->vdp1_pixel, &index)) {
                finish_sprite_pixel(m, w);
                return;
            }
        } else {
            index=(m->vdp1_y+m->vdp1_pixel/m->vdp1_width)*512+m->vdp1_x+m->vdp1_pixel%m->vdp1_width;
        }
        write_u16_be(m->vdp1_surfaces[w->drawing_surface]+index*2,m->vdp1_pending);
    }
    finish_sprite_pixel(m, w);
    return;
command_fault:
    graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_COMMAND, w->command_address, 1);
}

/* A full guest data access must fit one admitted RAM, VRAM, or register span. */
static const uint8_t *data_pointer(const vs_instance *instance, uint32_t address,
                                  size_t size, int write)
{
    if (is_retail_profile(instance->profile_id))
        return retail_data_pointer(instance, address, size, write);
    if (is_direct_load_profile(instance->profile_id)) {
        if (is_graphics_profile(instance->profile_id)) {
            const uint8_t *graphics=graphics_memory(instance,address,size);
            if (graphics && (!write || window_valid(address,size,0x05c00000,0x80000))) return graphics;
            if (!write && address == 0x05d00010 && size == 2) return instance->vdp1_registers+0x10;
        }
        const uint8_t *pointer = direct_load_ram_pointer(instance, address, size);
        if (pointer != NULL) return pointer;
        pointer = smpc_read(instance, address, size);
        if (!write && pointer != NULL) return pointer;
        if (vdp2_access_pointer(instance, address, size, write, &pointer))
            return pointer;
        return NULL;
    }
    if (memory_range_valid(address,size)) return instance->memory + address;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return NULL;
    if (window_valid(address,size,UINT32_C(0x06000000),256))
        return instance->workram + (address-UINT32_C(0x06000000));
    if (!write && window_valid(address,size,UINT32_C(0x05c00000),256))
        return instance->vram + (address-UINT32_C(0x05c00000));
    if (!write && window_valid(address,size,UINT32_C(0x01000000),4))
        return instance->pad + (address-UINT32_C(0x01000000));
    return NULL;
}

static uint8_t *write_data_pointer(vs_instance *instance, uint32_t address, size_t size)
{
    if (is_retail_profile(instance->profile_id))
        return retail_data_pointer(instance, address, size, 1);
    if (is_direct_load_profile(instance->profile_id)) {
        if (window_valid(address,size,UINT32_C(0x06000000),VS_DIRECT_LOAD_RAM_CAPACITY))
            return instance->direct_load_ram + (address-UINT32_C(0x06000000));
        if (window_valid(address,size,UINT32_C(0x26000000),VS_DIRECT_LOAD_RAM_CAPACITY))
            return instance->direct_load_ram + (address-UINT32_C(0x26000000));
        return NULL;
    }
    if (memory_range_valid(address,size)) return instance->memory + address;
    if (instance->profile_id == VS_PROFILE_SHARED_DIAGNOSTIC &&
        window_valid(address,size,UINT32_C(0x06000000),256)) {
        return instance->workram + (address-UINT32_C(0x06000000));
    }
    return NULL;
}

typedef enum {
    CORE_PASSIVE_WRITE_BYTES,
    CORE_PASSIVE_WRITE_VDP2_REGISTERS,
    CORE_PASSIVE_WRITE_CRAM
} core_passive_write_kind;

typedef struct {
    uint8_t *destination;
    size_t size;
    core_passive_write_kind kind;
    /* CORE_PASSIVE_WRITE_CRAM only: enough state for commit to apply the mode-0
     * mirror through the same seam an ordinary store uses. */
    vs_vdp2 *cram_state;
    uint32_t cram_address;
    uint32_t cram_mode;
} core_passive_write;

/* Prepare a side-effect-free RAM, VRAM, or admitted VDP2-register write. Both
 * ordinary guest stores and exception-frame preflight use this policy so a
 * frame cannot pass an address/value check that a normal store would refuse. */
static int prepare_passive_guest_write(vs_instance *instance, uint32_t address, size_t size,
                                       uint32_t value, core_passive_write *out_write,
                                       vs_guest_fault_kind *out_refusal_kind)
{
    const uint8_t *checked_pointer;

    if (out_refusal_kind != NULL) *out_refusal_kind = VS_GUEST_FAULT_NONE;
    if (out_write == NULL) return 0;
    out_write->destination = NULL;
    out_write->size = size;
    out_write->kind = CORE_PASSIVE_WRITE_BYTES;
    out_write->cram_state = NULL;
    out_write->cram_address = 0;
    out_write->cram_mode = 0;

    if (is_direct_load_profile(instance->profile_id)) {
        /* Colour RAM is committed through the typed seam (mode-0 mirror), so a
         * CRAM-destined exception-frame stack write validates here and commits
         * through vs_vdp2_cram_write. The SR/PC writes are aligned longs. */
        if (is_tile_profile(instance->profile_id) && vs_vdp2_cram_in_window(address, size)) {
            const uint32_t cram_mode =
                (uint32_t)((vdp2_register_word(instance, 0x00eU) >> 12U) & 3U);
            if ((size != 2U && size != 4U) || cram_mode != 0U) return 0;
            out_write->kind = CORE_PASSIVE_WRITE_CRAM;
            out_write->cram_state = &instance->vdp2;
            out_write->cram_address = address;
            out_write->cram_mode = cram_mode;
            return 1;
        }
        uint8_t *ram = write_data_pointer(instance, address, size);
        if (ram != NULL) {
            out_write->destination = ram;
            return 1;
        }
        if (is_graphics_profile(instance->profile_id) &&
            window_valid(address, size, UINT32_C(0x05c00000), sizeof instance->vdp1_vram)) {
            out_write->destination = instance->vdp1_vram +
                                     (address - UINT32_C(0x05c00000));
            return 1;
        }
        if (!vdp2_access_pointer(instance, address, size, 1, &checked_pointer)) return 0;
        {
            size_t offset;
            if (vdp2_vram_offset(address, size, &offset)) {
                out_write->destination = instance->vdp2_vram + offset;
                return 1;
            }
            if (!vdp2_register_offset(address, size, &offset)) return 0;
            for (size_t half = 0U; half < size; half += 2U) {
                uint16_t mask;
                const uint16_t word = size == 2U ? (uint16_t)value :
                                      (half == 0U ? (uint16_t)(value >> 16U) : (uint16_t)value);
                if (!vdp2_register_write_mask(instance, offset + half, &mask) ||
                    (word & (uint16_t)~mask) != 0U) {
                    /* A reserved value bit is a device admission refusal, not an
                     * address fault: type it so the profile-10 divert keeps it
                     * terminal instead of entering the vector-9 handler. */
                    if (out_refusal_kind != NULL)
                        *out_refusal_kind = VS_GUEST_FAULT_DATA_RANGE;
                    return 0;
                }
            }
            out_write->destination = instance->vdp2_registers + offset;
            out_write->kind = CORE_PASSIVE_WRITE_VDP2_REGISTERS;
            return 1;
        }
    }

    checked_pointer = data_pointer(instance, address, size, 1);
    if (checked_pointer == NULL) return 0;
    out_write->destination = write_data_pointer(instance, address, size);
    return out_write->destination != NULL;
}

static void commit_passive_guest_write(const core_passive_write *write, uint32_t value)
{
    if (write->kind == CORE_PASSIVE_WRITE_CRAM) {
        uint32_t fault_address;
        /* Prepared above, so this cannot refuse; the mode-0 mirror still applies. */
        (void)vs_vdp2_cram_write(write->cram_state, write->cram_address, write->size, value,
                                 write->cram_mode, &fault_address);
    } else if (write->kind == CORE_PASSIVE_WRITE_VDP2_REGISTERS) {
        for (size_t half = 0U; half < write->size; half += 2U) {
            const uint16_t word = write->size == 2U ? (uint16_t)value :
                                  (half == 0U ? (uint16_t)(value >> 16U) : (uint16_t)value);
            write_u16_be(write->destination + half, word);
        }
    } else if (write->size == 1U) {
        write->destination[0] = (uint8_t)value;
    } else if (write->size == 2U) {
        write_u16_be(write->destination, (uint16_t)value);
    } else {
        write_u32_be(write->destination, value);
    }
}

/* Whether an address names a modelled CD register or port at some valid width.
 * Discovery uses this so a wrong-width, odd-address or read-only access to a
 * modelled location stays a real refusal; only an unmodelled offset is stubbed.
 * MPEGRGB (+0x28) and every other control offset are unmodelled. */
static int cd_modelled_address(uint32_t address)
{
    static const uint32_t control_offsets[] = {
        UINT32_C(0x00), VS_CD_HIRQ, VS_CD_HIRQMASK,
        VS_CD_CR1, VS_CD_CR2, VS_CD_CR3, VS_CD_CR4
    };
    uint32_t offset;
    size_t index;

    if (address >= VS_CD_REG_BASE && address < VS_CD_REG_BASE + VS_CD_REG_BYTES)
        offset = address - VS_CD_REG_BASE;
    else if (address >= VS_CD_REG_ALIAS && address < VS_CD_REG_ALIAS + VS_CD_REG_BYTES)
        offset = address - VS_CD_REG_ALIAS;
    else
        return (address >= VS_CD_DATA_PORT_BASE &&
                address < VS_CD_DATA_PORT_BASE + UINT32_C(4)) ||
               (address >= VS_CD_DATA_PORT_ALIAS &&
                address < VS_CD_DATA_PORT_ALIAS + UINT32_C(4)) ||
               (address >= VS_CD_INFO_PORT_BASE &&
                address < VS_CD_INFO_PORT_BASE + UINT32_C(2)) ||
               (address >= VS_CD_INFO_PORT_ALIAS &&
                address < VS_CD_INFO_PORT_ALIAS + UINT32_C(2));

    for (index = 0U; index < sizeof control_offsets / sizeof control_offsets[0];
         ++index) {
        if (offset == control_offsets[index]) return 1;
    }
    return 0;
}

/* A 16-bit CR4 write at either control alias triggers the latched command. */
static int cd_cr4_write_address(uint32_t address, size_t size)
{
    return size == 2U &&
           (address == VS_CD_REG_BASE + VS_CD_CR4 ||
            address == VS_CD_REG_ALIAS + VS_CD_CR4);
}

static int write_guest_data_ex(vs_instance *instance, uint32_t address, size_t size,
                               uint32_t value, vs_guest_fault_kind *out_refusal_kind)
{
    core_passive_write write;

    if (out_refusal_kind != NULL) *out_refusal_kind = VS_GUEST_FAULT_NONE;
    if (is_retail_profile(instance->profile_id) && vs_onchip_in_window(address)) {
        /* An on-chip refusal commits nothing and is recorded as DATA_RANGE by
         * the guest range-fault path; never synthesize a store. */
        return vs_onchip_write(&instance->onchip, address, size, value,
                               instance->cpus[0].pc, instance->diagnostic_ticks);
    }
    if (is_retail_profile(instance->profile_id) && vs_onchip_in_cache_window(address)) {
        /* Documented cache/SDRAM no-op: a documented width is performed with no
         * state change; a wrong width is a typed refusal that commits nothing. */
        return vs_onchip_cache_write(address, size);
    }
    if (is_retail_profile(instance->profile_id) && vs_scu_in_window(address)) {
        /* Retail-only SCU admission with the discovery contract: record every
         * in-window access, then let the model answer or refuse. Only an
         * unmodelled offset is stubbed, and only while the list has room. */
        uint32_t fault_address;
        int recorded = 1;
        vs_guest_fault_kind kind;

        if (instance->onchip.discovery)
            recorded = vs_onchip_discovery_record_scu(
                &instance->onchip, address, size, 1, instance->cpus[0].pc,
                instance->diagnostic_ticks);
        kind = vs_scu_retail_write(&instance->scu, address, size, value, &fault_address);
        if (kind == VS_GUEST_FAULT_NONE) return 1;
        if (!instance->onchip.discovery ||
            vs_scu_retail_modelled_offset(address - VS_SCU_REG_BASE)) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (!recorded) {
            set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
            return 0;
        }
        return 1; /* unmodelled discovery write: ignored, no state change */
    }
    if (is_retail_profile(instance->profile_id) && vdp2_register_window(address)) {
        /* Retail-only VDP2 counter admission with the same discovery contract:
         * modelled answers and refusals stand; only an unmodelled offset is
         * stubbed while the list has room. */
        uint32_t fault_address;
        int recorded = 1;
        vs_guest_fault_kind kind;

        if (instance->onchip.discovery)
            recorded = vs_onchip_discovery_record_vdp2(
                &instance->onchip, address, size, 1, instance->cpus[0].pc,
                instance->diagnostic_ticks);
        kind = vdp2_retail_write(instance, address, size, value, &fault_address);
        if (kind == VS_GUEST_FAULT_NONE) return 1;
        if (!instance->onchip.discovery ||
            vdp2_retail_modelled_address(address, size)) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (!recorded) {
            set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
            return 0;
        }
        return 1; /* unmodelled discovery write: ignored, no state change */
    }
    if (is_retail_profile(instance->profile_id) && vs_smpc_in_window(address)) {
        /* Retail-only SMPC admission with the same discovery contract as SCU
         * and VDP2: record every in-window access before the model, let a
         * modelled answer or refusal stand, and stub only an unmodelled offset
         * while the list has room. A COMREG write additionally logs the command
         * and IREG snapshot before the model, so a refused or unknown command
         * is named; a full command log refuses a new tuple with no state
         * change. */
        uint32_t offset = 0U;
        uint32_t fault_address;
        int recorded = 1;
        vs_guest_fault_kind kind;

        (void)vs_smpc_offset(address, &offset);
        if (instance->onchip.discovery)
            recorded = vs_onchip_discovery_record_smpc(
                &instance->onchip, address, size, 1, instance->cpus[0].pc,
                instance->diagnostic_ticks);
        if (instance->onchip.discovery && offset == VS_SMPC_COMREG) {
            if (!vs_onchip_discovery_record_smpc_command(
                    &instance->onchip, (uint8_t)value, instance->smpc.ireg,
                    instance->cpus[0].pc, instance->diagnostic_ticks)) {
                set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
                return 0;
            }
        }
        kind = vs_smpc_write(&instance->smpc, address, size, value,
                             instance->diagnostic_ticks, &fault_address);
        if (kind == VS_GUEST_FAULT_NONE) return 1;
        if (!instance->onchip.discovery || vs_smpc_modelled_offset(offset)) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (!recorded) {
            set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
            return 0;
        }
        return 1; /* unmodelled discovery write: ignored, no state change */
    }
    if (is_retail_profile(instance->profile_id) && vs_cd_in_window(address)) {
        /* Retail-only HLE CD block with the discovery contract: record every
         * in-window access before the model, let a modelled answer or refusal
         * stand, and stub only an unmodelled offset while the list has room. A
         * CR4 trigger additionally logs the command tuple; a full command log
         * refuses a new tuple before the CR4 write latches or triggers
         * anything. */
        const int cr4_write = cd_cr4_write_address(address, size);
        uint32_t fault_address;
        int recorded = 1;
        vs_guest_fault_kind kind;

        if (instance->onchip.discovery)
            recorded = vs_onchip_discovery_record_cd(
                &instance->onchip, address, size, 1, instance->cpus[0].pc,
                instance->diagnostic_ticks);
        if (instance->onchip.discovery && cr4_write) {
            const uint16_t cr[4] = {
                instance->cd.cr[0], instance->cd.cr[1], instance->cd.cr[2],
                (uint16_t)value
            };
            if (!vs_onchip_discovery_cd_command_fits(
                    &instance->onchip,
                    (uint8_t)(instance->cd.cr[0] & UINT16_C(0x00ff)), cr)) {
                set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
                return 0;
            }
        }
        kind = vs_cd_write(&instance->cd, address, size, value,
                           instance->diagnostic_ticks, &fault_address);
        if (instance->onchip.discovery && cr4_write) {
            if (kind == VS_GUEST_FAULT_NONE) {
                /* Accepted trigger: log the post-model tuple. */
                (void)vs_onchip_discovery_record_cd_command(
                    &instance->onchip, instance->cd.last_command,
                    instance->cd.cr, instance->cd.status,
                    instance->cd.last_refusal, instance->cpus[0].pc,
                    instance->diagnostic_ticks);
            } else {
                /* A busy (or otherwise refused) CR4 write returns before
                 * latching cr[3] or last_command, so the prospective tuple is
                 * the only record of the attempted command. */
                const uint16_t cr[4] = {
                    instance->cd.cr[0], instance->cd.cr[1], instance->cd.cr[2],
                    (uint16_t)value
                };
                (void)vs_onchip_discovery_record_cd_command(
                    &instance->onchip,
                    (uint8_t)(instance->cd.cr[0] & UINT16_C(0x00ff)), cr,
                    instance->cd.status, instance->cd.last_refusal,
                    instance->cpus[0].pc, instance->diagnostic_ticks);
            }
        }
        if (kind == VS_GUEST_FAULT_NONE) return 1;
        if (!instance->onchip.discovery || cd_modelled_address(address)) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (!recorded) {
            set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
            return 0;
        }
        return 1; /* unmodelled discovery write: ignored, no state change */
    }
    if (is_direct_load_profile(instance->profile_id)) {
        if (is_sh2_profile(instance->profile_id) && vs_scu_in_window(address)) {
            uint32_t fault_address;
            const vs_guest_fault_kind kind =
                vs_scu_write(&instance->scu, address, size, value, &fault_address);
            if (kind == VS_GUEST_FAULT_NONE) return 1;
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (is_tile_profile(instance->profile_id) && vs_vdp2_cram_in_window(address, size)) {
            /* CRMD is the RAMCTL bits 13:12 of the 16-bit register word; the
             * byte view vdp2_registers[0x00eU] would always read 0. */
            uint32_t fault_address;
            const uint32_t cram_mode =
                (uint32_t)((vdp2_register_word(instance, 0x00eU) >> 12U) & 3U);
            const vs_guest_fault_kind kind =
                vs_vdp2_cram_write(&instance->vdp2, address, size, value, cram_mode, &fault_address);
            if (kind == VS_GUEST_FAULT_NONE) return 1;
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (is_audio_profile(instance->profile_id) && vs_scsp_in_window(address)) {
            uint32_t fault_address;
            const vs_guest_fault_kind kind =
                vs_scsp_write16(&instance->scsp, address, size, value, &fault_address);
            if (kind == VS_GUEST_FAULT_NONE) return 1;
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        /* SNDON/SNDOFF would release the sound CPU that profile 5 holds in reset. */
        if (is_audio_profile(instance->profile_id) && address == UINT32_C(0x2010001f) && size == 1U &&
            ((uint8_t)value == 0x06U || (uint8_t)value == 0x07U)) {
            set_data_fault(instance, VS_GUEST_FAULT_AUDIO_UNSUPPORTED, address);
            return 0;
        }
        if (is_graphics_profile(instance->profile_id)) {
            if (address >= 0x05d00000 && address < 0x05d00100)
                return graphics_register_write(instance,address,size,value);
        }
        if (address >= UINT32_C(0x20100000) && address <= UINT32_C(0x201000ff)) {
            if (smpc_write(instance, address, size, value)) return 1;
            /* An SMPC protocol refusal is a device admission failure, not an
             * address fault: type it so the profile-10 divert keeps it terminal
             * instead of entering the vector-9 handler. */
            if (out_refusal_kind != NULL) *out_refusal_kind = VS_GUEST_FAULT_DATA_RANGE;
            return 0;
        }
        if (!prepare_passive_guest_write(instance, address, size, value, &write,
                                         out_refusal_kind)) return 0;
        commit_passive_guest_write(&write, value);
        return 1;
    }

    if (!prepare_passive_guest_write(instance, address, size, value, &write,
                                     out_refusal_kind)) return 0;
    commit_passive_guest_write(&write, value);
    return 1;
}

vs_status vs_instance_load_shared(vs_instance *instance, const uint8_t *bytes,
                                  size_t size, uint32_t master_entry, uint32_t slave_entry)
{
    if (instance == NULL || bytes == NULL || size == 0) return VS_INVALID_ARGUMENT;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return VS_UNSUPPORTED;
    if (size > VS_DIAGNOSTIC_IMAGE_CAPACITY) return VS_LIMIT_EXCEEDED;
    if ((size & 1U) || (master_entry & 1U) || (slave_entry & 1U) ||
        (uint64_t)master_entry+2 > size || (uint64_t)slave_entry+2 > size)
        return VS_INVALID_ARGUMENT;
    clear_execution_state(instance);
    (void)memcpy(instance->memory,bytes,size);
    instance->cpus[0].pc=master_entry;
    instance->cpus[1].pc=slave_entry;
    instance->image_loaded=1;
    return VS_OK;
}

vs_status vs_instance_schedule_input(vs_instance *instance,
                                     const vs_input_event *events, size_t count)
{
    if (instance == NULL || (count && events == NULL)) return VS_INVALID_ARGUMENT;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC &&
        !is_direct_load_profile(instance->profile_id)) return VS_UNSUPPORTED;
    if (count > VS_SHARED_INPUT_CAPACITY-instance->input_count) return VS_LIMIT_EXCEEDED;
    for (size_t i=0;i<count;++i) {
        if ((events[i].buttons & ~VS_SHARED_BUTTON_MASK) ||
            events[i].timestamp < instance->diagnostic_ticks || events[i].timestamp == UINT64_MAX)
            return VS_INVALID_ARGUMENT;
        for (size_t j=0;j<i;++j)
            if (events[j].timestamp==events[i].timestamp) return VS_INVALID_ARGUMENT;
        for (size_t j=0;j<instance->input_count;++j)
            if (instance->inputs[j].timestamp==events[i].timestamp) return VS_INVALID_ARGUMENT;
    }
    for (size_t i=0;i<count;++i) instance->inputs[instance->input_count++]=events[i];
    return VS_OK;
}

vs_status vs_instance_schedule_scu_transfer(vs_instance *instance, const vs_scu_transfer *transfer)
{
    if (instance == NULL || transfer == NULL) return VS_INVALID_ARGUMENT;
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return VS_UNSUPPORTED;
    if (transfer->byte_count != 4 ||
        transfer->source_address < UINT32_C(0x06000000) ||
        transfer->source_address > UINT32_C(0x06000100) ||
        transfer->destination_address < UINT32_C(0x05c00000) ||
        transfer->destination_address > UINT32_C(0x05c00100)) return VS_UNSUPPORTED;
    if ((transfer->source_address & 3U) || (transfer->destination_address & 3U) ||
        !window_valid(transfer->source_address,4,UINT32_C(0x06000000),256) ||
        !window_valid(transfer->destination_address,4,UINT32_C(0x05c00000),256) ||
        transfer->timestamp < instance->diagnostic_ticks || transfer->timestamp == UINT64_MAX)
        return VS_INVALID_ARGUMENT;
    if (instance->transfer_pending) return VS_LIMIT_EXCEEDED;
    instance->transfer=*transfer;
    instance->transfer_pending=1;
    return VS_OK;
}

vs_status vs_instance_read_memory(const vs_instance *instance,
                                  uint32_t address,
                                  uint8_t *destination,
                                  size_t size)
{
    const uint8_t *source;
    if (instance == NULL || (destination == NULL && size != 0U)) {
        return VS_INVALID_ARGUMENT;
    }
    source=is_direct_load_profile(instance->profile_id) ?
           direct_load_ram_pointer(instance, address, size) :
           data_pointer(instance,address,size,0);
    if (!source && is_graphics_profile(instance->profile_id))
        source=graphics_memory(instance,address,size);
    /* Profile 5: sound RAM and the guest-view register file, no init gate. */
    if (!source && is_audio_profile(instance->profile_id))
        return vs_scsp_peek(&instance->scsp, address, destination, size) ? VS_OK : VS_INVALID_ARGUMENT;
    if (source == NULL) return VS_INVALID_ARGUMENT;
    if (size != 0U) {
        (void)memcpy(destination, source, size);
    }
    return VS_OK;
}

/* Internal bus for src/sh2.c (declared in src/sh2.h, not in the installed header). */
vs_sh2_rules vs_core_rules(const vs_instance *instance)
{
    if (instance->profile_id == VS_PROFILE_SHARED_DIAGNOSTIC) return VS_SH2_RULES_SHARED;
    if (is_retail_profile(instance->profile_id)) return VS_SH2_RULES_PROFILE6;
    if (is_sh2_profile(instance->profile_id)) return VS_SH2_RULES_PROFILE6;
    if (is_direct_load_profile(instance->profile_id)) return VS_SH2_RULES_DIRECT;
    return VS_SH2_RULES_DIAGNOSTIC;
}

int vs_core_fetch16(const vs_instance *instance, uint32_t address, uint16_t *out_word)
{
    const uint8_t *source;
    if (is_retail_profile(instance->profile_id))
        source = retail_data_pointer(instance, address, 2U, 0);
    else
        source = is_direct_load_profile(instance->profile_id) ?
                 direct_load_ram_pointer(instance, address, 2U) :
                 (memory_range_valid(address, 2U) ? instance->memory + address : NULL);
    if (source == NULL) return 0;
    *out_word = read_u16_be(source);
    return 1;
}

int vs_core_read(vs_instance *instance, uint32_t address, size_t width, uint32_t *out_value)
{
    const uint8_t *source;
    uint8_t scsp_word[2];
    if (is_retail_profile(instance->profile_id) && vs_onchip_in_window(address)) {
        /* The on-chip seam returns a value so a refusal leaves the destination
         * register unwritten; an unmodelled offset or wrong width is refused. */
        uint32_t value;
        if (!vs_onchip_read(&instance->onchip, address, width, &value,
                            instance->cpus[0].pc, instance->diagnostic_ticks))
            return 0;
        *out_value = value;
        return 1;
    }
    if (is_retail_profile(instance->profile_id) && vs_onchip_in_cache_window(address)) {
        /* Documented cache/SDRAM no-op: a documented width reads 0; a wrong
         * width is a typed refusal that leaves the destination unwritten. */
        uint32_t value;
        if (!vs_onchip_cache_read(address, width, &value)) return 0;
        *out_value = value;
        return 1;
    }
    if (is_tile_profile(instance->profile_id) && vs_vdp2_cram_in_window(address, width)) {
        /* CRAM returns a value so a refusal leaves the destination register
         * unwritten; width/alignment/mode faults are typed. */
        uint32_t value;
        uint32_t fault_address;
        const uint32_t cram_mode =
            (uint32_t)((vdp2_register_word(instance, 0x00eU) >> 12U) & 3U);
        const vs_guest_fault_kind kind =
            vs_vdp2_cram_read(&instance->vdp2, address, width, cram_mode, &value, &fault_address);
        if (kind != VS_GUEST_FAULT_NONE) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        *out_value = value;
        return 1;
    }
    if (is_retail_profile(instance->profile_id) && vs_scu_in_window(address)) {
        /* Retail-only SCU admission with the discovery contract: record every
         * in-window access, then let the model answer or refuse. A modelled
         * refusal stands; only an unmodelled offset is stubbed (read 0) while
         * the list has room. */
        uint32_t value;
        uint32_t fault_address;
        int recorded = 1;
        vs_guest_fault_kind kind;

        if (instance->onchip.discovery)
            recorded = vs_onchip_discovery_record_scu(
                &instance->onchip, address, width, 0, instance->cpus[0].pc,
                instance->diagnostic_ticks);
        kind = vs_scu_retail_read(&instance->scu, address, width, &value, &fault_address);
        if (kind == VS_GUEST_FAULT_NONE) {
            *out_value = value;
            return 1;
        }
        if (!instance->onchip.discovery ||
            vs_scu_retail_modelled_offset(address - VS_SCU_REG_BASE)) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (!recorded) {
            set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
            return 0;
        }
        *out_value = UINT32_C(0); /* unmodelled discovery read: stubbed */
        return 1;
    }
    if (is_retail_profile(instance->profile_id) && vdp2_register_window(address)) {
        /* Retail-only VDP2 counter admission with the same discovery contract:
         * modelled answers and refusals stand; only an unmodelled offset is
         * stubbed (read 0) while the list has room. */
        uint32_t value;
        uint32_t fault_address;
        int recorded = 1;
        vs_guest_fault_kind kind;

        if (instance->onchip.discovery)
            recorded = vs_onchip_discovery_record_vdp2(
                &instance->onchip, address, width, 0, instance->cpus[0].pc,
                instance->diagnostic_ticks);
        kind = vdp2_retail_read(instance, address, width, &value, &fault_address);
        if (kind == VS_GUEST_FAULT_NONE) {
            *out_value = value;
            return 1;
        }
        if (!instance->onchip.discovery ||
            vdp2_retail_modelled_address(address, width)) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (!recorded) {
            set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
            return 0;
        }
        *out_value = UINT32_C(0); /* unmodelled discovery read: stubbed */
        return 1;
    }
    if (is_retail_profile(instance->profile_id) && vs_smpc_in_window(address)) {
        /* Retail-only SMPC admission with the discovery contract: record every
         * in-window access, then let the model answer or refuse. A modelled
         * refusal stands; only an unmodelled offset is stubbed (read 0) while
         * the list has room. */
        uint32_t offset = 0U;
        uint32_t value;
        uint32_t fault_address;
        int recorded = 1;
        vs_guest_fault_kind kind;

        (void)vs_smpc_offset(address, &offset);
        if (instance->onchip.discovery)
            recorded = vs_onchip_discovery_record_smpc(
                &instance->onchip, address, width, 0, instance->cpus[0].pc,
                instance->diagnostic_ticks);
        kind = vs_smpc_read(&instance->smpc, address, width, &value, &fault_address);
        if (kind == VS_GUEST_FAULT_NONE) {
            *out_value = value;
            return 1;
        }
        if (!instance->onchip.discovery || vs_smpc_modelled_offset(offset)) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (!recorded) {
            set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
            return 0;
        }
        *out_value = UINT32_C(0); /* unmodelled discovery read: stubbed */
        return 1;
    }
    if (is_retail_profile(instance->profile_id) && vs_cd_in_window(address)) {
        /* Retail-only HLE CD block with the discovery contract: record every
         * in-window access, let a modelled answer or refusal stand, and stub
         * only an unmodelled offset (read 0) while the list has room. */
        uint32_t value;
        uint32_t fault_address;
        int recorded = 1;
        vs_guest_fault_kind kind;

        if (instance->onchip.discovery)
            recorded = vs_onchip_discovery_record_cd(
                &instance->onchip, address, width, 0, instance->cpus[0].pc,
                instance->diagnostic_ticks);
        kind = vs_cd_read(&instance->cd, address, width, &value, &fault_address);
        if (kind == VS_GUEST_FAULT_NONE) {
            *out_value = value;
            return 1;
        }
        if (!instance->onchip.discovery || cd_modelled_address(address)) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        if (!recorded) {
            set_data_fault(instance, VS_GUEST_FAULT_DATA_RANGE, address);
            return 0;
        }
        *out_value = UINT32_C(0); /* unmodelled discovery read: stubbed */
        return 1;
    }
    if (is_sh2_profile(instance->profile_id) && vs_scu_in_window(address)) {
        /* The SCU window returns a value so a refusal leaves the destination
         * register unwritten; width/alignment/address faults are typed. */
        uint32_t value;
        uint32_t fault_address;
        const vs_guest_fault_kind kind =
            vs_scu_read(&instance->scu, address, width, &value, &fault_address);
        if (kind != VS_GUEST_FAULT_NONE) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        *out_value = value;
        return 1;
    }
    if (is_audio_profile(instance->profile_id) && vs_scsp_in_window(address)) {
        /* Register reads need write-only masks and the init gate, so the SCSP
         * returns a value; a refusal leaves the destination register unwritten. */
        uint16_t word;
        uint32_t fault_address;
        const vs_guest_fault_kind kind =
            vs_scsp_read16(&instance->scsp, address, width, &word, &fault_address);
        if (kind != VS_GUEST_FAULT_NONE) {
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
        write_u16_be(scsp_word, word);
        source = scsp_word;
    } else {
        source = data_pointer(instance, address, width, 0);
        if (source == NULL) return 0;
    }
    if (width == 1U) *out_value = (uint32_t)source[0];
    else if (width == 2U) *out_value = (uint32_t)read_u16_be(source);
    else *out_value = read_u32_be(source);
    return 1;
}

int vs_core_write(vs_instance *instance, uint32_t address, size_t width, uint32_t value)
{
    vs_guest_fault_kind refusal = VS_GUEST_FAULT_NONE;
    if (write_guest_data_ex(instance, address, width, value, &refusal)) return 1;
    /* A typed device refusal (SMPC protocol, VDP2 reserved value bits) is
     * recorded here so range_fault keeps it terminal on every profile, including
     * profile 10. The low-level helper stays side-effect-free on these refusals
     * when no out-parameter is requested, so its atomicity contract is unchanged. */
    if (refusal != VS_GUEST_FAULT_NONE)
        set_data_fault(instance, refusal, address);
    return 0;
}

static vs_guest_fault_kind exception_frame_write_refusal_kind(const vs_instance *instance,
                                                              uint32_t address, size_t size)
{
    /* An ordinary long store to the VDP1 register window reaches the device
     * width gate, which reports GRAPHICS_CONFIGURATION before any device work. */
    if (is_graphics_profile(instance->profile_id) && size != 2U &&
        address >= UINT32_C(0x05d00000) && address < UINT32_C(0x05d00100)) {
        return VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
    }
    return VS_GUEST_FAULT_DATA_RANGE;
}

int vs_core_exception_frame(vs_instance *instance, uint32_t stack_pointer,
                            uint32_t saved_pc, uint32_t saved_sr,
                            uint32_t vector_address, uint32_t *out_handler,
                            vs_guest_fault_kind *out_fault_kind,
                            uint32_t *out_fault_address)
{
    const uint32_t sr_address = stack_pointer - UINT32_C(4);
    const uint32_t pc_address = stack_pointer - UINT32_C(8);
    core_passive_write sr_write, pc_write;
    const uint8_t *vector_bytes;
    uint32_t handler;

    if (out_fault_kind != NULL) *out_fault_kind = VS_GUEST_FAULT_NONE;
    if (out_fault_address != NULL) *out_fault_address = UINT32_C(0);
    if (instance == NULL || out_handler == NULL || out_fault_kind == NULL ||
        out_fault_address == NULL) {
        return 0;
    }
    /* The retail instance also routes invalid opcodes and TRAPA into this frame
     * (src/sh2.c PROFILE6 rules). Its map admits the WorkRAM-high frame writes
     * and the BIOS vector read, so admit it here rather than reporting a
     * readable vector address as an out-of-map data fault. */
    if (!is_sh2_profile(instance->profile_id) &&
        !is_retail_profile(instance->profile_id)) {
        *out_fault_kind = VS_GUEST_FAULT_DATA_RANGE;
        *out_fault_address = vector_address;
        return 0;
    }

    if ((sr_address & UINT32_C(3)) != 0U) {
        *out_fault_kind = VS_GUEST_FAULT_DATA_ALIGNMENT;
        *out_fault_address = sr_address;
        return 0;
    }
    if (!prepare_passive_guest_write(instance, sr_address, 4U, saved_sr, &sr_write, NULL)) {
        *out_fault_kind = exception_frame_write_refusal_kind(instance, sr_address, 4U);
        *out_fault_address = sr_address;
        return 0;
    }
    if ((pc_address & UINT32_C(3)) != 0U) {
        *out_fault_kind = VS_GUEST_FAULT_DATA_ALIGNMENT;
        *out_fault_address = pc_address;
        return 0;
    }
    if (!prepare_passive_guest_write(instance, pc_address, 4U, saved_pc, &pc_write, NULL)) {
        *out_fault_kind = exception_frame_write_refusal_kind(instance, pc_address, 4U);
        *out_fault_address = pc_address;
        return 0;
    }
    if ((vector_address & UINT32_C(3)) != 0U) {
        *out_fault_kind = VS_GUEST_FAULT_DATA_ALIGNMENT;
        *out_fault_address = vector_address;
        return 0;
    }
    vector_bytes = data_pointer(instance, vector_address, 4U, 0);
    if (vector_bytes == NULL) {
        *out_fault_kind = VS_GUEST_FAULT_DATA_RANGE;
        *out_fault_address = vector_address;
        return 0;
    }

    handler = read_u32_be(vector_bytes);
    if (vector_bytes == pc_write.destination) handler = saved_pc;
    else if (vector_bytes == sr_write.destination) handler = saved_sr;

    /* Every fallible access is prepared above. Commit in architectural order. */
    commit_passive_guest_write(&sr_write, saved_sr);
    commit_passive_guest_write(&pc_write, saved_pc);
    *out_handler = handler;
    return 1;
}

void vs_core_record_fault(vs_instance *instance, vs_guest_fault_kind kind, uint32_t pc,
                          uint32_t opcode, uint32_t opcode_valid, uint32_t address,
                          uint32_t address_valid)
{
    record_fault(instance, kind, pc, opcode, opcode_valid, address, address_valid,
                 kind != VS_GUEST_FAULT_NONE ? UINT32_C(1) : UINT32_C(0));
}

vs_guest_fault_kind vs_core_data_fault(const vs_instance *instance, uint32_t *out_address)
{
    if (instance->data_access_fault != VS_GUEST_FAULT_NONE)
        *out_address = instance->data_fault_address;
    return instance->data_access_fault;
}

int vs_core_interrupt_request_eligible(const vs_instance *instance, const vs_cpu *cpu,
                                      uint32_t source_level)
{
    uint32_t current_level;

    if (instance == NULL || cpu == NULL ||
        (!is_sh2_profile(instance->profile_id) && !is_retail_profile(instance->profile_id)) ||
        cpu != &instance->cpus[0] || !instance->image_loaded ||
        instance->fault.kind != VS_GUEST_FAULT_NONE ||
        instance->data_access_fault != VS_GUEST_FAULT_NONE || source_level == 0U ||
        source_level > UINT32_C(15) || cpu->interrupt_inhibit_next != 0U) {
        return 0;
    }
    current_level = (cpu->sr & VS_SH2_SR_I) >> 4U;
    return source_level > current_level;
}

/* Raises the modelled external A-Bus input. Only input 16 (External Interrupt
 * 00) is modelled, and only on the retail instance; every other input or
 * instance is refused without a state change, so the CD block (Phase 73) can
 * call one constant. The table-driven raise keeps the IST bit and the count in
 * the one SCU source table. */
int vs_scu_raise_external(vs_instance *instance, uint32_t input)
{
    if (instance == NULL || !is_retail_profile(instance->profile_id) || input != 16U)
        return 0;
    vs_scu_raise(&instance->scu, VS_SCU_SOURCE_EXTERNAL0);
    return 1;
}

/* Raises SCU internal source 7 (SMPC) through the same table. The retail tick
 * loop raises it on an INTBACK completion; --scu-self-test calls this to prove
 * the source-table delivery without the command engine. */
int vs_scu_raise_smpc(vs_instance *instance)
{
    if (instance == NULL || !is_retail_profile(instance->profile_id))
        return 0;
    vs_scu_raise(&instance->scu, VS_SCU_SOURCE_SMPC);
    return 1;
}

static int terminal_waiting(const vs_instance *instance, uint32_t injected_level)
{
    int terminal;

    if (!instance->cpus[0].waiting_for_interrupt) return 0;
    if (is_graphics_profile(instance->profile_id)) {
        terminal = instance->input_count == 0 && !instance->smpc_pending &&
                   !graphics_pending(instance) &&
                   !(is_audio_profile(instance->profile_id) && vs_scsp_busy(&instance->scsp));
    } else if (is_retail_profile(instance->profile_id)) {
        /* A busy SMPC command or a CD command due at the top of a later tick
         * completes before the CPU could wake, so a waiting CPU is not terminal
         * while either retail engine is busy. */
        terminal = instance->smpc.busy == 0U && instance->cd.pending == 0U;
    } else if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) {
        terminal = 1;
    } else {
        terminal = instance->cpus[1].waiting_for_interrupt &&
                   instance->input_count == 0 && !instance->transfer_pending;
    }
    return terminal && !vs_core_interrupt_request_eligible(instance, &instance->cpus[0],
                                                             injected_level);
}

/* [I] Production SCU delivery wrapper over the existing entry primitive. Selects
 * the highest-level pending unmasked source, takes its level and vector from the
 * source table, enters through the wake variant for a waiting CPU or the seam
 * entry otherwise, and calls vs_scu_accept ONLY on a successful entry so a
 * failed entry never clears the event. Returns 1 when the tick was consumed by
 * an accepted interrupt. */
static int deliver_scu_interrupt(vs_instance *instance)
{
    uint32_t source_index = 0U;
    const uint32_t sr_level = (instance->cpus[0].sr & VS_SH2_SR_I) >> 4U;
    vs_sh2_interrupt_result entered;

    if (!vs_scu_select_source(&instance->scu, sr_level, &source_index)) return 0;

    entered = instance->cpus[0].waiting_for_interrupt != 0U
                  ? vs_sh2_wake_interrupt(instance, &instance->cpus[0],
                                          vs_scu_source_level(source_index),
                                          vs_scu_source_vector(source_index))
                  : vs_sh2_enter_interrupt(instance, &instance->cpus[0],
                                           vs_scu_source_level(source_index),
                                           vs_scu_source_vector(source_index));
    switch (entered) {
    case VS_SH2_INTERRUPT_ENTERED:
        vs_scu_accept(&instance->scu, source_index);
        return 1;
    case VS_SH2_INTERRUPT_FAULT:
        return 0; /* fault recorded; do not clear IST; do not step the CPU */
    default:
        return 0; /* refused (e.g. inhibit); run the CPU step normally */
    }
}

vs_status vs_instance_advance(vs_instance *instance,
                              uint64_t tick_budget,
                              vs_advance_result *out_result)
{
    vs_advance_result result={0};
    int shared;
    int direct_load;
    int retail;
    uint32_t wakeable=0U;
    if (instance==NULL || out_result==NULL) return VS_INVALID_ARGUMENT;
    shared=instance->profile_id==VS_PROFILE_SHARED_DIAGNOSTIC;
    direct_load=is_direct_load_profile(instance->profile_id);
    retail=is_retail_profile(instance->profile_id);
    if (tick_budget>((direct_load||retail)?VS_DIRECT_LOAD_TICKS_PER_CALL:VS_DIAGNOSTIC_TICKS_PER_CALL))
        return VS_LIMIT_EXCEEDED;
    if (tick_budget>UINT64_MAX-instance->diagnostic_ticks ||
        (shared && 2*tick_budget>UINT64_MAX-instance->instructions) ||
        ((direct_load||retail) && tick_budget>UINT64_MAX-instance->instructions)) return VS_OVERFLOW;
    /* Full potential work preflight precedes every stop path; counts stay actual. */
    if (is_graphics_profile(instance->profile_id) &&
        (tick_budget > UINT64_MAX-instance->graphics_work.total_cpu_attempts ||
         tick_budget > UINT64_MAX-instance->graphics_work.total_device_units)) return VS_OVERFLOW;
    /* Profile 5 FIFO preflight: worst-case new frames must fit before any mutation. */
    if (is_audio_profile(instance->profile_id) && vs_scsp_would_overflow(&instance->scsp, tick_budget))
        return VS_NOT_READY;
    result.requested_ticks=tick_budget;
    result.stop_reason=VS_ADVANCE_STOP_BUDGET_EXHAUSTED;
    if (is_graphics_profile(instance->profile_id))
        instance->graphics_work.last_device_units=0;
    /* Profile 6 and retail ask the SCU which source could still wake a
     * sleeping CPU; profiles 1-5 pass the literal 0 and never read their SCU
     * state. */
    if (is_sh2_profile(instance->profile_id) || retail) {
        wakeable=vs_scu_wakeable_level(&instance->scu,
                                       (instance->cpus[0].sr & VS_SH2_SR_I) >> 4U);
    }
    if (tick_budget!=0) {
        if (!instance->image_loaded) result.stop_reason=VS_ADVANCE_STOP_NO_IMAGE;
        else if (instance->fault.kind!=VS_GUEST_FAULT_NONE)
            result.stop_reason=VS_ADVANCE_STOP_GUEST_FAULT;
        else if (terminal_waiting(instance, wakeable))
            result.stop_reason=VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT;
        else while (result.consumed_ticks<tick_budget) {
            int accepted_tick = 0;
            /* Captured before the delivery/CPU step: the SLEEP-executing tick
             * was not waiting, and an accepted wake entry tick is an entry tick,
             * not a sleep tick. */
            const int was_waiting = (is_sh2_profile(instance->profile_id) || retail) &&
                                    instance->cpus[0].waiting_for_interrupt != 0U;
            if (shared || direct_load) {
                for (size_t i=0;i<instance->input_count;++i) {
                    if (instance->inputs[i].timestamp==instance->diagnostic_ticks) {
                        if (shared) write_u32_be(instance->pad,instance->inputs[i].buttons);
                        else instance->logical_buttons=instance->inputs[i].buttons;
                        --instance->input_count;
                        (void)memmove(instance->inputs+i,instance->inputs+i+1,
                                      (instance->input_count-i)*sizeof(instance->inputs[0]));
                        break;
                    }
                }
                if (shared && instance->transfer_pending &&
                    instance->transfer.timestamp==instance->diagnostic_ticks) {
                    (void)memcpy(instance->vram+(instance->transfer.destination_address-UINT32_C(0x05c00000)),
                                 instance->workram+(instance->transfer.source_address-UINT32_C(0x06000000)),4);
                    instance->transfer_pending=0;
                    ++result.consumed_scu_transfers;
                }
            }
            if (direct_load) complete_smpc(instance);
            /* The retail SMPC completes an accepted command at the top of the
             * tick after issue, before the CPU step, so the guest observes the
             * result on the next iteration. An INTBACK completion raises SCU
             * internal source 7 (vector 0x47, level 8) before the raster step
             * and delivery, so an unmasked source enters on this tick and a
             * masked one stays pending. */
            if (retail && vs_smpc_tick(&instance->smpc, instance->diagnostic_ticks) == 1)
                vs_scu_raise(&instance->scu, VS_SCU_SOURCE_SMPC);
            /* The retail CD block completes an accepted command at the top of
             * the tick after issue and raises SCU external input 16 when any
             * unmasked HIRQ bit is pending, independent of the completion
             * return, before the raster step and delivery. A completion that
             * landed while HIRQMASK was 0 (or while IMS bit 15 masked the
             * source) stays pending and is delivered on the first tick after
             * the guest unmasks it. */
            if (retail) {
                const int cd_result =
                    vs_cd_tick(&instance->cd, instance->diagnostic_ticks);
                if (cd_result == 2) {
                    /* A completion refusal is a typed guest fault, never a
                     * masked acceptance: rewrite the discovery tuple with the
                     * completion's refusal code and stop the run at the CR4
                     * register, so the record names the refused command. The
                     * model has already restored CMOK and cleared pending, and
                     * CR1-CR4 keep the issued tuple for the log update. */
                    (void)vs_onchip_discovery_update_cd_command(
                        &instance->onchip, instance->cd.command, instance->cd.cr,
                        (uint16_t)instance->cd.status, instance->cd.last_refusal);
                    record_fault(instance, VS_GUEST_FAULT_DATA_RANGE, 0, 0, 0,
                                 VS_CD_REG_BASE + VS_CD_CR4, 1, 0);
                    instance->fault_device = 1;
                }
                if (vs_cd_irq_pending(&instance->cd))
                    (void)vs_scu_raise_external(instance, 16U);
            }
            /* Profile 6 advances the synthetic raster once per consumed tick,
             * before the CPU step, so the CPU sees this tick's IST/TVSTAT.
             * Retail runs the same raster on its PAL geometry and additionally
             * exposes HCNT/VCNT derived from the deterministic tick. */
            if (is_sh2_profile(instance->profile_id) || retail) {
                const uint32_t disp =
                    (read_u16_be(instance->vdp2_registers) & UINT16_C(0x8000)) != 0U ? 1U : 0U;
                const uint16_t tvstat = vs_scu_tick(&instance->scu, instance->diagnostic_ticks, disp);
                write_u16_be(instance->vdp2_registers + 0x004U, tvstat);
                if (retail) {
                    /* HCNT is the 10-bit 2-dot-unit line counter (model
                     * policy); VCNT is the current frame line. */
                    write_u16_be(instance->vdp2_registers + 0x008U,
                                 (uint16_t)((instance->scu.last_tick_in_line >> 1U) << 1U));
                    write_u16_be(instance->vdp2_registers + 0x00aU,
                                 (uint16_t)instance->scu.last_line);
                }
                /* Recompute for the end-of-tick check from the tick just
                 * processed; delivery is once per tick, before the CPU step. */
                wakeable=vs_scu_wakeable_level(&instance->scu,
                                               (instance->cpus[0].sr & VS_SH2_SR_I) >> 4U);
                /* Delivery is once per tick, after the raster step and before the
                 * CPU step; an accepted (or faulted) tick skips the CPU step. */
                accepted_tick = deliver_scu_interrupt(instance);
            }
            if (!accepted_tick && instance->fault.kind == VS_GUEST_FAULT_NONE) {
                for (uint32_t i=0;i<(shared?2U:1U);++i) {
                    if (instance->cpus[i].waiting_for_interrupt) continue;
                    if (shared || direct_load || retail) {
                        ++instance->instructions;
                        ++result.consumed_instructions;
                    }
                    vs_sh2_step(instance,&instance->cpus[i]);
                    if (instance->fault.kind!=VS_GUEST_FAULT_NONE) {
                        instance->fault_cpu=i;
                        break;
                    }
                }
            }
            if (is_graphics_profile(instance->profile_id) &&
                instance->fault.kind == VS_GUEST_FAULT_NONE) graphics_step(instance);
            ++instance->diagnostic_ticks;
            /* Pure waiting ticks only: consumed = instruction + accepted entry
             * + sleep, so wake adds zero sleep ticks. */
            if (was_waiting && !accepted_tick) ++instance->scu.sleep_ticks;
            /* After the tick's CPU, SMPC and graphics work; a faulting tick still counts. */
            if (is_audio_profile(instance->profile_id)) vs_scsp_tick(&instance->scsp);
            ++result.consumed_ticks;
            if (instance->profile_id == VS_PROFILE_DIRECT_LOAD &&
                instance->diagnostic_ticks % VIDEO_FRAME_QUANTUM == 0U) {
                publish_vdp2_frame(instance);
            }
            if (instance->fault.kind!=VS_GUEST_FAULT_NONE) {
                result.stop_reason=VS_ADVANCE_STOP_GUEST_FAULT;
                break;
            }
            if (terminal_waiting(instance, wakeable)) {
                result.stop_reason=VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT;
                break;
            }
        }
    }
    result.total_ticks=instance->diagnostic_ticks;
    result.total_instructions=(shared || direct_load || retail)?instance->instructions:0;
    if (result.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT) {
        copy_fault_to_result(&instance->fault,&result);
        if (instance->fault_device) result.fault_pc_valid=0;
        result.fault_cpu_valid=shared?1U:0U;
        result.fault_cpu=shared?instance->fault_cpu:0U;
    }
    if (is_graphics_profile(instance->profile_id)) {
        instance->graphics_work.last_cpu_attempts = result.consumed_instructions;
        instance->graphics_work.total_cpu_attempts += result.consumed_instructions;
    }
    *out_result=result;
    return VS_OK;
}

vs_status vs_instance_destroy(vs_instance **instance_slot)
{
    if (instance_slot == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (*instance_slot == NULL) {
        return VS_OK;
    }

    free((*instance_slot)->retail_bios);
    free((*instance_slot)->retail_workram_low);
    free((*instance_slot)->retail_workram_high);
    free((*instance_slot)->retail_sound_ram);
    free(*instance_slot);
    *instance_slot = NULL;
    return VS_OK;
}
