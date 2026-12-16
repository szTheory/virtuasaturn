/* Public-API and private-seam contract for the profile-7 tile plane (Phase 29).
 * Guest programs are hand-encoded opcode streams (encoding copied from
 * tests/tile_profile_cram_contract.c, not the file); they drive the register
 * window, colour RAM, VDP2 VRAM and the VDP1 graphics pipeline through the
 * public bus. The pure 4bpp cell / one-word PNT decode and the 320x224 render
 * sit behind the private src/vdp2.h seam. Links the public library. */
#include "virtuasaturn/core.h"
#include "../src/vdp2.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"tile_plane_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
#define BASE UINT32_C(0x06004000)
#define TILE VS_PROFILE_DIRECT_LOAD_SH2_TILE
#define REG UINT32_C(0x05f80000)
#define VRAM UINT32_C(0x05e00000)
#define CRAM UINT32_C(0x25f00000)
#define RESULT UINT32_C(0x06008000)
#define FRAME_BYTES ((size_t)320U * (size_t)224U * 2U)

/* MOV.x width codes: the low nibble of 0x2nm0..2 stores and 0x6nm0..2 loads. */
enum { W_BYTE = 0, W_WORD = 1, W_LONG = 2 };

static uint16_t words[2048];
static size_t cursor, loads[512], literal_count;
static uint32_t literals[512];
static uint8_t image[8192];
static int encode_bad;

static void begin(void) { cursor = 0; literal_count = 0; encode_bad = 0; }
static void emit(uint16_t word)
{
    if (cursor < sizeof words / sizeof words[0]) words[cursor++] = word;
    else encode_bad = 1;
}
/* MOV.L @(disp,PC),Rn; the displacement is fixed up when the pool is appended. */
static void literal(unsigned reg, uint32_t value)
{
    if (literal_count >= sizeof literals / sizeof literals[0]) { encode_bad = 1; return; }
    loads[literal_count] = cursor;
    literals[literal_count++] = value;
    emit((uint16_t)(0xd000U | (reg << 8)));
}
static size_t store(uint32_t address, uint32_t value, unsigned width)
{
    size_t at;
    literal(1, address);
    literal(0, value);
    at = cursor;
    emit((uint16_t)(0x2100U | width));
    return at;
}
static void nops(unsigned count) { while (count-- != 0U) emit(0x0009); }
/* MOV.x @R1,R0 (sign-extending), then MOV.L R0 to RESULT. Returns the word
 * index of the load. */
static size_t fetch(uint32_t address, unsigned width)
{
    size_t at;
    literal(1, address);
    at = cursor;
    emit((uint16_t)(0x6010U | width));
    literal(1, RESULT);
    emit(0x2102);
    return at;
}
/* BRA self plus its delay slot, then the 4-byte aligned literal pool. */
static size_t finish(void)
{
    emit(0xaffe);
    emit(0x0009);
    if (cursor & 1U) emit(0x0009);
    for (size_t i = 0; i < literal_count; ++i) {
        const uint32_t target = BASE + (uint32_t)(cursor * 2U);
        const uint32_t origin = (BASE + (uint32_t)(loads[i] * 2U) + 4U) & ~UINT32_C(3);
        const uint32_t disp = (target - origin) / 4U;
        if (disp > 0xffU) return 0;
        words[loads[i]] |= (uint16_t)disp;
        emit((uint16_t)(literals[i] >> 16));
        emit((uint16_t)literals[i]);
    }
    if (encode_bad || cursor >= sizeof words / sizeof words[0] || cursor * 2U > sizeof image) return 0;
    for (size_t i = 0; i < cursor; ++i) {
        image[2 * i] = (uint8_t)(words[i] >> 8);
        image[2 * i + 1] = (uint8_t)words[i];
    }
    literal_count = 0;
    return cursor * 2U;
}

static int frame_word(const uint8_t *pixels, size_t x, size_t y, uint16_t expected)
{
    const size_t offset = y * 640U + x * 2U;
    return pixels[offset] == (uint8_t)(expected >> 8U) && pixels[offset + 1U] == (uint8_t)expected;
}

/* The pinned tile tuple plus the three VDP1-triple registers the composition
 * admission checks (SPCTL/PRISA/CCCTL). SCXIN0=128, SCYIN0=0 put output pixel
 * (1,0) on PNT cell 16 (byte 0x20), the non-aliasing test layout. */
static void write_tile_tuple(void)
{
    store(REG + 0x000, 0x8000, W_WORD); /* TVMD: display on */
    store(REG + 0x00e, 0x0000, W_WORD); /* RAMCTL: mode 0 */
    store(REG + 0x010, 0x04ef, W_WORD); /* CYCA0L: cell-mode cycle tuple */
    store(REG + 0x012, 0xffff, W_WORD); /* CYCA0U */
    store(REG + 0x018, 0xffff, W_WORD); /* CYCB0L */
    store(REG + 0x01a, 0xffff, W_WORD); /* CYCB0U */
    store(REG + 0x020, 0x0001, W_WORD); /* BGON: N0ON, N0TPON clear */
    store(REG + 0x028, 0x0000, W_WORD); /* CHCTLA: 16-colour cell, 1x1 */
    store(REG + 0x030, 0x8000, W_WORD); /* PNCN0: one word */
    store(REG + 0x03a, 0x0000, W_WORD); /* PLSZ: 1x1 page */
    store(REG + 0x03c, 0x0000, W_WORD); /* MPOFN */
    store(REG + 0x040, 0x0000, W_WORD); /* MPABN0 */
    store(REG + 0x042, 0x0000, W_WORD); /* MPCDN0 */
    store(REG + 0x070, 128, W_WORD);    /* SCXIN0 */
    store(REG + 0x074, 0, W_WORD);      /* SCYIN0 */
    store(REG + 0x078, 0x0001, W_WORD); /* ZMXIN0 */
    store(REG + 0x07a, 0x0000, W_WORD); /* ZMXDN0 */
    store(REG + 0x07c, 0x0001, W_WORD); /* ZMYIN0 */
    store(REG + 0x07e, 0x0000, W_WORD); /* ZMYDN0 */
    store(REG + 0x0e4, 0x0000, W_WORD); /* CRAOFA */
    store(REG + 0x0f8, 0x0001, W_WORD); /* PRINA */
    store(REG + 0x0e0, 0x0020, W_WORD); /* SPCTL */
    store(REG + 0x0f0, 0x0002, W_WORD); /* PRISA */
    store(REG + 0x0ec, 0x0000, W_WORD); /* CCCTL */
}

/* Drive the VDP1 graphics pipeline to composition with an empty sprite command
 * list (record 0 word 0 = 0x8000 ends the list before any sprite is drawn). */
static void configure_composition(void)
{
    store(UINT32_C(0x05c00000), 0x8000, W_WORD); /* empty command list */
    store(UINT32_C(0x05d00006), 0x83e0, W_WORD); /* erase fill (front surface) */
    store(UINT32_C(0x05d00008), 0x0000, W_WORD); /* erase left/top */
    store(UINT32_C(0x05d0000a), 0x0200, W_WORD); /* erase right */
}
/* FETCH needs the full 16-word command record (one word per device tick), then
 * ERASE is 8 pixels; the trigger requires the ERASED job. */
static void arm_to_erased(void)
{
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH */
    nops(20U);
    store(UINT32_C(0x05d00002), 0x0002, W_WORD); /* ERASE */
    nops(10U);
}
static void trigger_composition(void)
{
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* COMPOSING */
}
static void drive_composition(void)
{
    configure_composition();
    arm_to_erased();
    trigger_composition();
}
/* Busy-wait roughly 96000 ticks (each loop iteration is about three ticks, not
 * one) so a completed composition reaches CHANGED before the next guest stage.
 * The composition charges 71680 ticks; the margin leaves roughly a third spare
 * so a small tick-accounting change cannot make the next stage see COMPOSING. */
static void composition_wait(void)
{
    literal(2, 32000);
    literal(3, 0);
    emit(0x72ff); /* ADD #-1,R2 */
    emit(0x3230); /* CMP/GE R3,R2 */
    emit(0x8bfc); /* BF back to the ADD */
}

/* The tested CRAM entry, character 0x100 cell word and PNT cell 16. */
static void write_tile_scene(void)
{
    store(CRAM + 2U, UINT32_C(0x841f), W_WORD); /* CRAM[1]: CC set, dot 1 colour */
    store(VRAM + 0x2000U, 0x0100, W_WORD);      /* char 0x100 cell word +00H: dot 1 = 1 */
    store(VRAM + 0x20U, 0x0100, W_WORD);        /* PNT cell 16: palette 0, char 0x100 */
}

/* The inherited profile-6 bitmap tuple still admits on profile 7 (CHCTLA 0x0032). */
static void write_bitmap_tuple(void)
{
    store(REG + 0x000, 0x8000, W_WORD); /* TVMD */
    store(REG + 0x00e, 0x0000, W_WORD); /* RAMCTL */
    store(REG + 0x010, 0x4444, W_WORD); /* CYCA0L: profile-6 bitmap tuple */
    store(REG + 0x012, 0xffff, W_WORD); /* CYCA0U */
    store(REG + 0x018, 0xffff, W_WORD); /* CYCB0L */
    store(REG + 0x01a, 0xffff, W_WORD); /* CYCB0U */
    store(REG + 0x020, 0x0101, W_WORD); /* BGON: NBG0 + opaque RGB */
    store(REG + 0x028, 0x0032, W_WORD); /* CHCTLA: 512x256 RGB555 bitmap */
    store(REG + 0x03c, 0x0000, W_WORD); /* MPOFN */
    store(REG + 0x070, 0x0000, W_WORD); /* SCXIN0 */
    store(REG + 0x074, 0x0000, W_WORD); /* SCYIN0 */
    store(REG + 0x078, 0x0001, W_WORD); /* ZMXIN0 */
    store(REG + 0x07c, 0x0001, W_WORD); /* ZMYIN0 */
    store(REG + 0x0f8, 0x0001, W_WORD); /* PRINA */
    store(REG + 0x0e0, 0x0020, W_WORD); /* SPCTL */
    store(REG + 0x0f0, 0x0002, W_WORD); /* PRISA */
    store(REG + 0x0ec, 0x0000, W_WORD); /* CCCTL */
}

/* Run the loaded guest in bounded chunks until a published frame exists. */
static int run_to_frame(vs_instance *m, uint8_t *pixels, vs_video_frame_info *info)
{
    vs_advance_result r;
    for (unsigned call = 0; call < 64U; ++call) {
        if (vs_instance_advance(m, 4096, &r) != VS_OK) return 0;
        if (r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) {
            fprintf(stderr, "tile_plane_contract: fault kind %d pc %08x opcode %04x address %08x\n",
                    (int)r.fault_kind, (unsigned)r.fault_pc, (unsigned)r.fault_opcode,
                    (unsigned)r.fault_address);
            return 0;
        }
        if (vs_instance_copy_video_frame(m, pixels, FRAME_BYTES, info) == VS_OK) return 1;
    }
    fprintf(stderr, "tile_plane_contract: no frame after %llu ticks\n",
            (unsigned long long)r.total_ticks);
    return 0;
}

/* One literal pixel end to end: a PNT-zero cell decodes to character 0 (the
 * all-zero PNT table at VRAM 0..31) and is transparent; the tested PNT word at
 * cell 16 points at character 0x100 whose cell word +00H has dot 1 set, so only
 * output pixel (1,0) is the CRAM colour and everything else is transparent. */
static int check_literal_pixel(void)
{
    const uint32_t cram_stored = UINT32_C(0x841f); /* CC set; render masks 0x7fff */
    vs_instance *m = NULL;
    uint8_t *pixels = malloc(FRAME_BYTES);
    vs_video_frame_info info;
    int ok = 0;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_tile_tuple();
    write_tile_scene();
    store(CRAM, UINT32_C(0x8421), W_WORD); /* CRAM[0] nonzero: dot-0 control is observable */
    drive_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(run_to_frame(m, pixels, &info));
    CHECK(info.width == 320U && info.height == 224U && info.row_stride_bytes == 640U);
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 1U, 0U, (uint16_t)(cram_stored & 0x7fffU)));
    CHECK(frame_word(pixels, 0U, 0U, 0x0000)); /* dot 0 transparent */
    CHECK(frame_word(pixels, 2U, 0U, 0x0000));
    CHECK(frame_word(pixels, 0U, 1U, 0x0000));
    ok = 1;
    (void)vs_instance_destroy(&m);
    free(pixels);
    return ok;
}

/* Palette index palette*16+dot: PNT cell 16 selects palette 1 (word 0x1100) and
 * character 0x100, whose cell word +00H sets dot 1, so output pixel (1,0) reads
 * CRAM[17] (1*16+1), not CRAM[1]. Dot 0 stays transparent. */
static int check_palette_index(void)
{
    vs_instance *m = NULL;
    uint8_t *pixels = malloc(FRAME_BYTES);
    vs_video_frame_info info;
    int ok = 0;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_tile_tuple();
    store(CRAM + 34U, UINT32_C(0x841f), W_WORD); /* CRAM[17]: CC set, dot 1 colour */
    store(VRAM + 0x2000U, 0x0100, W_WORD);       /* char 0x100 cell word +00H: dot 1 = 1 */
    store(VRAM + 0x20U, 0x1100, W_WORD);         /* PNT cell 16: palette 1, char 0x100 */
    drive_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(run_to_frame(m, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 1U, 0U, 0x041f)); /* palette 1 dot 1 -> CRAM[17] */
    CHECK(frame_word(pixels, 0U, 0U, 0x0000)); /* dot 0 transparent */
    ok = 1;
    (void)vs_instance_destroy(&m);
    free(pixels);
    return ok;
}

/* Advance in bounded chunks until the run stops for any reason other than a
 * full budget; returns 1 when it stopped. */
static int run_to_stop(vs_instance *m, vs_advance_result *r, unsigned max_calls)
{
    for (unsigned call = 0; call < max_calls; ++call) {
        if (vs_instance_advance(m, 4096, r) != VS_OK) return 0;
        if (r->stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) return 1;
    }
    return 0;
}

/* Capture the deterministic frame A produced by the tile tuple and scene. */
static int capture_tile_reference(uint8_t *out)
{
    vs_instance *m = NULL;
    vs_video_frame_info info;
    int ok = 0;

    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_tile_tuple();
    write_tile_scene();
    drive_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, out, &info)) {
        ok = info.frame_id == 1U && frame_word(out, 1U, 0U, 0x041f) &&
             frame_word(out, 0U, 0U, 0x0000);
    }
    (void)vs_instance_destroy(&m);
    return ok;
}

/* CHCTLA 0x0032 keeps the inherited bitmap path; the bitmap tuple still admits
 * and the published pixel is the raw VRAM word (offset 0 for pixel 0,0). */
static int check_bitmap_path(void)
{
    vs_instance *m = NULL;
    uint8_t *pixels = malloc(FRAME_BYTES);
    vs_video_frame_info info;
    int ok = 0;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_bitmap_tuple();
    store(VRAM, 0x001f, W_WORD);
    drive_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(run_to_frame(m, pixels, &info));
    CHECK(info.frame_id == 1U);
    CHECK(frame_word(pixels, 0U, 0U, 0x001f));
    CHECK(frame_word(pixels, 1U, 0U, 0x0000));
    ok = 1;
    (void)vs_instance_destroy(&m);
    free(pixels);
    return ok;
}

/* Any active CHCTLA other than 0x0000 (tile) or 0x0032 (bitmap) faults
 * GRAPHICS_CONFIGURATION at the FBCR composition trigger before a pixel is
 * published; no frame is ever exposed. */
static int check_chctla_refusals(void)
{
    static const uint16_t bad[] = {0x0001U, 0x0002U};
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; ++i) {
        vs_instance *m = NULL;
        vs_advance_result r;
        uint8_t *pixels = malloc(FRAME_BYTES);
        vs_video_frame_info info;
        int ok = 0;

        CHECK(pixels != NULL);
        CHECK(vs_instance_create(TILE, &m) == VS_OK);
        begin();
        write_tile_tuple();
        write_tile_scene();
        store(REG + 0x028, bad[i], W_WORD); /* CHCTLA overwritten to an unadmitted value */
        drive_composition();
        CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
        if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
            r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION &&
            r.fault_address == UINT32_C(0x05d00002)) {
            ok = vs_instance_copy_video_frame(m, pixels, FRAME_BYTES, &info) == VS_NOT_READY;
        }
        (void)vs_instance_destroy(&m);
        free(pixels);
        if (!ok) return 0;
    }
    return 1;
}

/* After a good frame A, one off-pinned tuple value is committed (mask 0xffff)
 * and the next FBCR trigger refuses GRAPHICS_CONFIGURATION: composition never
 * starts, no register beyond the stored offset changes, and the published frame
 * is frame A byte-for-byte. */
static int check_tuple_refusals(void)
{
    static const struct {
        uint16_t offset;
        uint16_t value;
        int readable;
    } cases[] = {
        {0x030U, 0x0000U, 1}, /* PNCN0: one-word bit clear */
        {0x03aU, 0x0010U, 1}, /* PLSZ: not 1x1 */
        {0x03cU, 0x0001U, 0}, /* MPOFN: nonzero map base */
        {0x040U, 0x0001U, 1}, /* MPABN0 */
        {0x042U, 0x0001U, 1}, /* MPCDN0 */
        {0x0e4U, 0x0001U, 1}, /* CRAOFA */
        {0x0f8U, 0x0000U, 1}, /* PRINA */
        {0x010U, 0x44efU, 0}  /* CYCA0L: 44EF is never a tile fallback */
    };
    uint8_t *reference = malloc(FRAME_BYTES);
    CHECK(reference != NULL);
    CHECK(capture_tile_reference(reference));
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        vs_instance *m = NULL;
        vs_advance_result r;
        vs_graphics_work_info work;
        uint8_t *pixels = malloc(FRAME_BYTES);
        uint8_t observed[4] = {0xa5, 0xa5, 0xa5, 0xa5};
        vs_video_frame_info info;
        int ok = 0;

        CHECK(pixels != NULL);
        CHECK(vs_instance_create(TILE, &m) == VS_OK);
        begin();
        write_tile_tuple();
        write_tile_scene();
        drive_composition();
        composition_wait(); /* let frame A publish and the job reach CHANGED */
        store(REG + cases[i].offset, cases[i].value, W_WORD); /* off-pinned value commits */
        if (cases[i].readable) fetch(REG + cases[i].offset, W_WORD); /* read back into RESULT */
        arm_to_erased();
        trigger_composition(); /* refused at admission */
        CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
        if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
            r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION &&
            r.fault_address == UINT32_C(0x05d00002) &&
            vs_instance_graphics_work_get(m, &work) == VS_OK &&
            work.job == VS_GRAPHICS_JOB_ERASED) {
            if (vs_instance_copy_video_frame(m, pixels, FRAME_BYTES, &info) == VS_OK &&
                info.frame_id == 1U && memcmp(pixels, reference, FRAME_BYTES) == 0) {
                ok = 1;
                if (cases[i].readable) {
                    ok = vs_instance_read_memory(m, RESULT, observed, 4U) == VS_OK &&
                         observed[2] == (uint8_t)(cases[i].value >> 8U) &&
                         observed[3] == (uint8_t)cases[i].value;
                }
            }
        }
        (void)vs_instance_destroy(&m);
        free(pixels);
        if (!ok) {
            fprintf(stderr, "tile_plane_contract: tuple case %zu off %03x stop %d kind %d addr %08x job %u obs %02x%02x\n",
                    i, (unsigned)cases[i].offset, (int)r.stop_reason, (int)r.fault_kind,
                    (unsigned)r.fault_address, (unsigned)work.job, observed[2], observed[3]);
            free(reference);
            return 0;
        }
    }
    free(reference);
    return 1;
}

/* Profiles 3-6 (the direct-load family) refuse the PNCN0 offset exactly as
 * today: a PNCN0 store falls through to DATA_RANGE, never a tile kind (the
 * register window is unchanged). Profiles 1-2 cannot load this image and are
 * covered by the query/loader refusal tests. */
static int check_profiles_refuse_tile_offsets(void)
{
    static const vs_profile_id profiles[] = {VS_PROFILE_DIRECT_LOAD,
                                             VS_PROFILE_DIRECT_LOAD_GRAPHICS,
                                             VS_PROFILE_DIRECT_LOAD_AUDIO,
                                             VS_PROFILE_DIRECT_LOAD_SH2};
    static const uint32_t offsets[] = {0x030U, 0x03aU, 0x040U, 0x042U, 0x0e4U};
    for (size_t i = 0; i < sizeof profiles / sizeof profiles[0]; ++i) {
        for (size_t j = 0; j < sizeof offsets / sizeof offsets[0]; ++j) {
            vs_instance *m = NULL;
            vs_advance_result r;
            int ok = 0;

            CHECK(vs_instance_create(profiles[i], &m) == VS_OK);
            begin();
            store(REG + offsets[j], 0x8000, W_WORD); /* PNCN0/PLSZ/MPABN0/MPCDN0/CRAOFA */
            CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
            ok = run_to_stop(m, &r, 8U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
                 r.fault_kind == VS_GUEST_FAULT_DATA_RANGE &&
                 r.fault_address == REG + offsets[j];
            (void)vs_instance_destroy(&m);
            if (!ok) return 0;
        }
    }
    return 1;
}

/* Profiles 7-10 must keep refusing the NBG1 offsets. The exact-11 admission is
 * not gated on is_tile_profile: a blanket tile gate would admit 0x032/0x044/
 * 0x046/0x080-0x08E for profiles 7-10 and change their terminal-fault and read
 * behavior. Profiles 7/8/9 store-refuse with DATA_RANGE at the store address;
 * profiles 7-10 read-refuse through the public API (profile 10's vector-9
 * routing turns a non-writable register store into a handler entry, so its
 * register scope is asserted through the read path). Profile 11 admits the same
 * offsets in both directions: each store reads back through the register window
 * into RESULT. */
static int check_profiles_refuse_nbg1_offsets(void)
{
    static const vs_profile_id store_profiles[] = {
        VS_PROFILE_DIRECT_LOAD_SH2_TILE,
        VS_PROFILE_DIRECT_LOAD_SH2_INDEXED,
        VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY
    };
    static const vs_profile_id read_profiles[] = {
        VS_PROFILE_DIRECT_LOAD_SH2_TILE,
        VS_PROFILE_DIRECT_LOAD_SH2_INDEXED,
        VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY,
        VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR
    };
    static const uint32_t offsets[] = {0x032U, 0x044U, 0x046U, 0x080U, 0x08eU};

    for (size_t i = 0; i < sizeof store_profiles / sizeof store_profiles[0]; ++i) {
        for (size_t j = 0; j < sizeof offsets / sizeof offsets[0]; ++j) {
            vs_instance *m = NULL;
            vs_advance_result r;
            int ok = 0;

            CHECK(vs_instance_create(store_profiles[i], &m) == VS_OK);
            begin();
            store(REG + offsets[j], 0x8000, W_WORD); /* NBG1 register, not admitted */
            CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
            ok = run_to_stop(m, &r, 8U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
                 r.fault_kind == VS_GUEST_FAULT_DATA_RANGE &&
                 r.fault_address == REG + offsets[j];
            (void)vs_instance_destroy(&m);
            if (!ok) return 0;
        }
    }
    for (size_t i = 0; i < sizeof read_profiles / sizeof read_profiles[0]; ++i) {
        for (size_t j = 0; j < sizeof offsets / sizeof offsets[0]; ++j) {
            vs_instance *m = NULL;
            uint8_t word[2];
            int ok = 0;

            CHECK(vs_instance_create(read_profiles[i], &m) == VS_OK);
            ok = vs_instance_read_memory(m, REG + offsets[j], word, 2U) == VS_INVALID_ARGUMENT;
            (void)vs_instance_destroy(&m);
            if (!ok) return 0;
        }
    }
    for (size_t j = 0; j < sizeof offsets / sizeof offsets[0]; ++j) {
        vs_instance *m = NULL;
        vs_advance_result r;
        uint8_t observed[4] = {0xa5, 0xa5, 0xa5, 0xa5};
        int ok = 1;

        CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_NBG1, &m) == VS_OK);
        begin();
        store(REG + offsets[j], 0x1234, W_WORD);
        fetch(REG + offsets[j], W_WORD); /* read back into RESULT */
        CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
        for (unsigned call = 0; call < 8U && ok; ++call) {
            if (vs_instance_advance(m, 4096, &r) != VS_OK ||
                r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) ok = 0;
        }
        ok = ok && vs_instance_read_memory(m, RESULT, observed, 4U) == VS_OK &&
             observed[2] == 0x12U && observed[3] == 0x34U;
        (void)vs_instance_destroy(&m);
        if (!ok) return 0;
    }
    return 1;
}

/* Pure 4bpp cell nibble order: high nibble leftmost, dot (0,0) at bits 15-12 of
 * +00H, dot (3,0) at bits 3-0, row 1 at +04H; character n reads at n*0x20. */
static int check_cell_decode(void)
{
    uint8_t cell[32];
    const uint16_t pattern[8] = {0x1234U, 0x5678U, 0x9abcU, 0xdef0U, 0U, 0U, 0U, 0U};

    memset(cell, 0, sizeof cell);
    for (size_t i = 0; i < 8U; ++i) {
        cell[i * 2U] = (uint8_t)(pattern[i] >> 8U);
        cell[i * 2U + 1U] = (uint8_t)pattern[i];
    }
    /* word 15 (row 7, columns 4-7) has only its low nibble set. */
    cell[30] = 0x00; cell[31] = 0x07;
    CHECK(vs_vdp2_cell_nibble(cell, 0U, 0U) == 0x1U);
    CHECK(vs_vdp2_cell_nibble(cell, 1U, 0U) == 0x2U);
    CHECK(vs_vdp2_cell_nibble(cell, 2U, 0U) == 0x3U);
    CHECK(vs_vdp2_cell_nibble(cell, 3U, 0U) == 0x4U); /* dot (3,0) bits 3-0 */
    CHECK(vs_vdp2_cell_nibble(cell, 4U, 0U) == 0x5U);
    CHECK(vs_vdp2_cell_nibble(cell, 7U, 0U) == 0x8U);
    CHECK(vs_vdp2_cell_nibble(cell, 0U, 1U) == 0x9U); /* row 1 at +04H */
    CHECK(vs_vdp2_cell_nibble(cell, 6U, 1U) == 0xfU);
    CHECK(vs_vdp2_cell_nibble(cell, 7U, 1U) == 0x0U);
    CHECK(vs_vdp2_cell_nibble(cell, 7U, 7U) == 0x7U);
    CHECK(vs_vdp2_cell_nibble(cell, 6U, 7U) == 0x0U);
    return 1;
}

/* Pure one-word PNT decode: P[3:0] from the word plus P[6:4] from PNCN0, H flip
 * bit 10, V flip bit 11, C[9:0] plus C[14:10] from PNCN0. */
static int check_pnt_decode(void)
{
    uint32_t palette, hflip, vflip, character;

    vs_vdp2_pnt_decode((uint16_t)(0xfc00U | 0x0800U | 0x0400U | 0x0201U), 0x55U,
                       &palette, &hflip, &vflip, &character);
    CHECK(palette == (0xfU | ((0x40U >> 5U) << 4U)) && palette == 0x2fU);
    CHECK(hflip == 1U && vflip == 1U);
    CHECK(character == (0x201U | (0x15U << 10U)) && character == 0x5601U);

    vs_vdp2_pnt_decode(0x0100U, 0x0000U, &palette, &hflip, &vflip, &character);
    CHECK(palette == 0U && hflip == 0U && vflip == 0U && character == 0x100U);
    return 1;
}

/* Character n reads at n*0x20 on the non-aliasing layout: the PNT word at cell
 * 16 selects character 0x102 (not 0x100, whose dot 1 is a different colour) and
 * cell 17 selects character 0x103, whose dot (0,0) is a second non-zero colour.
 * The PNT-zero cells still decode to character 0 (the all-zero table) and are
 * transparent, and dot 0 stays transparent. */
static int check_character_base(void)
{
    vs_instance *m = NULL;
    uint8_t *pixels = malloc(FRAME_BYTES);
    vs_video_frame_info info;
    int ok = 0;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_tile_tuple();
    store(CRAM + 2U, UINT32_C(0x841f), W_WORD); /* index 1 -> 0x041f */
    store(CRAM + 4U, UINT32_C(0x8420), W_WORD); /* index 2 -> 0x0420 */
    store(VRAM + 0x2000U, 0x2000, W_WORD);      /* char 0x100 dot 1 = 2 (must not be read) */
    store(VRAM + 0x2040U, 0x0100, W_WORD);      /* char 0x102 dot 1 = 1 */
    store(VRAM + 0x2060U, 0x2000, W_WORD);      /* char 0x103 dot (0,0) = 2 */
    store(VRAM + 0x20U, 0x0102, W_WORD);        /* PNT cell 16: char 0x102 */
    store(VRAM + 0x22U, 0x0103, W_WORD);        /* PNT cell 17: char 0x103 */
    drive_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    CHECK(run_to_frame(m, pixels, &info));
    CHECK(frame_word(pixels, 1U, 0U, 0x041f)); /* char 0x102, not char 0x100 */
    CHECK(frame_word(pixels, 8U, 0U, 0x0420)); /* char 0x103 dot (0,0) = 2 */
    CHECK(frame_word(pixels, 0U, 0U, 0x0000)); /* dot 0 transparent */
    CHECK(frame_word(pixels, 9U, 0U, 0x0000));
    ok = 1;
    (void)vs_instance_destroy(&m);
    free(pixels);
    return ok;
}

/* N0ON clear makes the plane transparent. The public loop skips the pre-render
 * when BGON bit 0 is clear, so exercise the sampler's own branch directly. */

static int check_render_transparent(void)
{
    static vs_vdp2 state;
    static uint8_t vram[0x40000];
    static uint8_t scratch[320U * 224U * 2U];

    vs_vdp2_reset(&state);
    memset(vram, 0, sizeof vram);
    memset(scratch, 0xa5, sizeof scratch);
    vram[0x20] = 0x01; /* PNT cell 16 -> char 0x100, palette 0 */
    vram[0x2000] = 0x01; /* char 0x100 cell: dot 1 = 1 */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 128, 0, 0x0000, scratch) ==
          VS_GUEST_FAULT_NONE);
    for (size_t i = 0; i < sizeof scratch; ++i) CHECK(scratch[i] == 0U);
    return 1;
}

/* Big-endian word into a byte buffer. */
static void put_be16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8U);
    p[1] = (uint8_t)value;
}

/* Fill one 32-byte cell with 16 identical words, so every dot in every row has
 * the same nibble value. */
static void fill_cell(uint8_t *vram, size_t base, uint16_t word)
{
    for (size_t i = 0; i < 16U; ++i) put_be16(vram + base + i * 2U, word);
}

/* PNT H/V flip proven against a hand-computed asymmetric cell at PNT cell 16
 * (byte 0x20, SCX=128): row 0 is 0x1234/0x5678 and row 7 is 0x9abc/0xdef0, so
 * every probed dot has the distinct literal colour CRAM[k]=0x0400+k. */
static int check_render_flip(void)
{
    static vs_vdp2 state;
    static uint8_t vram[0x40000];
    static uint8_t out[320U * 224U * 2U];

    vs_vdp2_reset(&state);
    memset(vram, 0, sizeof vram);
    for (uint32_t k = 1U; k < 16U; ++k) state.cram[k] = (uint16_t)(0x0400U + k);
    put_be16(vram + 0x2000U, 0x1234U); /* char 0x100 row 0, x0..3 */
    put_be16(vram + 0x2002U, 0x5678U); /* row 0, x4..7 */
    put_be16(vram + 0x201cU, 0x9abcU); /* row 7, x0..3 */
    put_be16(vram + 0x201eU, 0xdef0U); /* row 7, x4..7 */

    put_be16(vram + 0x20U, 0x0100U); /* PNT cell 16: char 0x100, no flip */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 128, 0, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0401U));
    CHECK(frame_word(out, 7U, 0U, 0x0408U));
    CHECK(frame_word(out, 0U, 7U, 0x0409U));
    CHECK(frame_word(out, 3U, 7U, 0x040cU));

    put_be16(vram + 0x20U, 0x0900U); /* V flip (bit 11) */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 128, 0, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0409U)); /* dot (0,7) */
    CHECK(frame_word(out, 3U, 0U, 0x040cU)); /* dot (3,7) */
    CHECK(frame_word(out, 0U, 7U, 0x0401U)); /* dot (0,0) */
    CHECK(frame_word(out, 7U, 7U, 0x0408U)); /* dot (7,0) */

    put_be16(vram + 0x20U, 0x0500U); /* H flip (bit 10) */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 128, 0, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0408U)); /* dot (7,0) */
    CHECK(frame_word(out, 7U, 0U, 0x0401U)); /* dot (0,0) */
    CHECK(frame_word(out, 1U, 7U, 0x040fU)); /* dot (6,7) */
    CHECK(frame_word(out, 0U, 7U, 0x0000U)); /* dot (7,7) is transparent */
    return 1;
}

/* Integer SCX/SCY over the 512x512 plane with modulo wrap, proven against
 * literal pixels. Two constant cells sit at plane cells 16 and 17 (characters
 * 0x102 dot 1 and 0x103 dot 2) with a third at plane cell (16,1). SCX/SCY are
 * absolute plane coordinates: the baseline is SCX=128 (cell 16 at output 0). */
static int check_render_scroll(void)
{
    static vs_vdp2 state;
    static uint8_t vram[0x40000];
    static uint8_t out[320U * 224U * 2U];

    vs_vdp2_reset(&state);
    memset(vram, 0, sizeof vram);
    state.cram[1] = 0x0401U;
    state.cram[2] = 0x0402U;
    fill_cell(vram, 0x2040U, 0x1111U); /* char 0x102: dot 1 everywhere */
    fill_cell(vram, 0x2060U, 0x2222U); /* char 0x103: dot 2 everywhere */
    put_be16(vram + 0x20U, 0x0102U);   /* PNT cell 16 */
    put_be16(vram + 0x22U, 0x0103U);   /* PNT cell 17 */
    put_be16(vram + 0xa0U, 0x0103U);   /* PNT cell (16,1) */

    /* Baseline: cell 16 at x0..7, cell 17 at x8..15, cell 18 transparent. */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 128, 0, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0401U));
    CHECK(frame_word(out, 7U, 0U, 0x0401U));
    CHECK(frame_word(out, 8U, 0U, 0x0402U));
    CHECK(frame_word(out, 16U, 0U, 0x0000U));

    /* SCX=129 shifts one dot left: the cell boundary moves from x8 to x7. */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 129, 0, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 6U, 0U, 0x0401U)); /* plane dot 135, cell 16 */
    CHECK(frame_word(out, 7U, 0U, 0x0402U)); /* plane dot 136, cell 17 */

    /* SCX=136 (one whole cell) starts output on plane cell 17. */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 136, 0, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0402U));
    CHECK(frame_word(out, 7U, 0U, 0x0402U));
    CHECK(frame_word(out, 8U, 0U, 0x0000U));

    /* SCX=511 wraps: output x129 reads plane dot 128 after the 511->0 edge. */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 511, 0, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0000U));   /* plane dot 511, cell 63 */
    CHECK(frame_word(out, 1U, 0U, 0x0000U));   /* plane dot 0, cell 0 */
    CHECK(frame_word(out, 129U, 0U, 0x0401U)); /* (511+129)&511 = 128 */

    /* SCY=8 shifts one whole cell vertically. */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 128, 8, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0402U)); /* plane row 8, cell (16,1) */

    /* SCY=511 wraps: output y1 reads plane row 0 after the 511->0 edge. */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 128, 511, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0000U)); /* plane row 511, cell (16,63) */
    CHECK(frame_word(out, 0U, 1U, 0x0401U)); /* (511+1)&511 = 0, cell (16,0) */

    /* SCX=1 literal on a plane-origin scene: output x shows plane dot x+1, and
     * the wrap of the tested cell reads dot 0 of cell 1 (transparent because
     * character 0's data is the all-zero PNT table). */
    memset(vram, 0, sizeof vram);
    fill_cell(vram, 0x2000U, 0x1111U); /* char 0x100: dot 1 everywhere */
    put_be16(vram + 0x00U, 0x0100U);   /* PNT cell 0: char 0x100 */
    CHECK(vs_vdp2_tile_render(&state, vram, sizeof vram, 1, 0, 1, out) ==
          VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0401U)); /* plane dot 1, cell 0 */
    CHECK(frame_word(out, 6U, 0U, 0x0401U)); /* plane dot 7, cell 0 */
    CHECK(frame_word(out, 7U, 0U, 0x0000U)); /* plane dot 8, cell 1 dot 0 */
    return 1;
}

/* NBG1 instantiation of the shared decode: the PNT base is added to the cell
 * offset, so map 1 (0x2000) reads its own pattern-name table; the plane's own
 * enable bit (BGON bit 1) is the opacity gate; scroll wraps modulo 512 and a
 * value past the plane repeats it. The NBG0 PNT at map 0 deliberately selects a
 * different character, so a render that ignored pnt_base would publish 0x8401
 * instead of 0x8402. */
static int check_nbg1_render(void)
{
    static vs_vdp2 state;
    static uint8_t vram[0x40000];
    static uint8_t out[320U * 224U * 2U];

    vs_vdp2_reset(&state);
    memset(vram, 0, sizeof vram);
    state.cram[1] = 0x0401U;
    state.cram[2] = 0x0402U;
    fill_cell(vram, 0x4000U, 0x1111U); /* char 0x200: dot 1 everywhere */
    fill_cell(vram, 0x4020U, 0x2222U); /* char 0x201: dot 2 everywhere */
    /* NBG0 PNT (map 0) selects char 0x200 at cells 16 and 17. */
    put_be16(vram + 0x20U, 0x0200U);
    put_be16(vram + 0x22U, 0x0200U);
    /* NBG1 PNT (map 1, 0x2000) selects char 0x201 at cell 16 and nothing at 17. */
    put_be16(vram + 0x2020U, 0x0201U);
    put_be16(vram + 0x20a0U, 0x0201U); /* cell (16,1) */

    /* pnt_base 0x2000 reads the NBG1 PNT: cell 16 dot 2, cell 17 transparent. */
    CHECK(vs_vdp2_nbg1_render_marked(&state, vram, sizeof vram, UINT32_C(0x2000), 128, 0,
                                     UINT16_C(0x0002), out) == VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x8402U));  /* marked char 0x201 dot 2 */
    CHECK(frame_word(out, 7U, 0U, 0x8402U));
    CHECK(frame_word(out, 8U, 0U, 0x0000U));  /* NBG1 cell 17 is transparent */
    CHECK(!frame_word(out, 0U, 0U, 0x8401U)); /* not the NBG0 cell at map 0 */

    /* SCX 511 wraps: the 511->0 edge lands at output x=1 (plane dot 0, cell 0,
     * transparent), and cell 16's content reappears at output x=129. */
    CHECK(vs_vdp2_nbg1_render_marked(&state, vram, sizeof vram, UINT32_C(0x2000), 511, 0,
                                     UINT16_C(0x0002), out) == VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0000U));   /* plane dot 511, cell 63 */
    CHECK(frame_word(out, 1U, 0U, 0x0000U));   /* plane dot 0, cell 0 */
    CHECK(frame_word(out, 129U, 0U, 0x8402U)); /* (511+129)&511 = 128, cell 16 */

    /* SCX 512 and 1024 both reduce to plane dot 0: past-plane values repeat. */
    CHECK(vs_vdp2_nbg1_render_marked(&state, vram, sizeof vram, UINT32_C(0x2000), 512, 0,
                                     UINT16_C(0x0002), out) == VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 128U, 0U, 0x8402U)); /* cell 16 at plane dot 128 */
    CHECK(vs_vdp2_nbg1_render_marked(&state, vram, sizeof vram, UINT32_C(0x2000), 1024, 0,
                                     UINT16_C(0x0002), out) == VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 128U, 0U, 0x8402U));

    /* SCY 8 shifts one whole cell: output row 0 reads plane row 8, cell (16,1). */
    CHECK(vs_vdp2_nbg1_render_marked(&state, vram, sizeof vram, UINT32_C(0x2000), 128, 8,
                                     UINT16_C(0x0002), out) == VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x8402U));

    /* N1ON clear (bit 1) makes the NBG1 plane transparent even with dot != 0. */
    CHECK(vs_vdp2_nbg1_render_marked(&state, vram, sizeof vram, UINT32_C(0x2000), 128, 0,
                                     UINT16_C(0x0001), out) == VS_GUEST_FAULT_NONE);
    CHECK(frame_word(out, 0U, 0U, 0x0000U));
    return 1;
}

/* The private seam independently reaches the character bounds check: a vram
 * buffer too small for the PNT character field returns GRAPHICS_RANGE. */
static int check_render_out_of_range(void)
{
    static vs_vdp2 state;
    static uint8_t vram[0x40];
    static uint8_t out[16];

    vs_vdp2_reset(&state);
    memset(vram, 0, sizeof vram);
    put_be16(vram + 0x20U, 0x0100U); /* PNT cell 16: char 0x100 */
    CHECK(vs_vdp2_tile_render(&state, vram, 0x30U, 128, 0, 1, out) ==
          VS_GUEST_FAULT_GRAPHICS_RANGE);
    return 1;
}

#define VDP1 UINT32_C(0x05c00000)

static void write_sprite_command(uint16_t source, uint16_t size, uint16_t x, uint16_t y)
{
    store(VDP1 + 0x04U, 0x0028, W_WORD); /* command type: polygon */
    store(VDP1 + 0x08U, source, W_WORD); /* source address / 8 */
    store(VDP1 + 0x0aU, size, W_WORD);   /* 8 x 1 */
    store(VDP1 + 0x0cU, x, W_WORD);
    store(VDP1 + 0x0eU, y, W_WORD);
    store(VDP1 + 0x20U, 0x8000, W_WORD); /* end of list */
}

static void write_sprite_source(uint16_t color)
{
    for (uint16_t i = 0U; i < 8U; ++i) store(VDP1 + 0x800U + i * 2U, color, W_WORD);
}

/* FETCH draws the one sprite into the drawing surface and ERASE clears the
 * front surface; the trigger swaps them so composition reads the sprite. */
static void drive_sprite_composition(void)
{
    store(UINT32_C(0x05d00006), 0x83e0, W_WORD); /* erase fill */
    store(UINT32_C(0x05d00008), 0x0000, W_WORD); /* erase left/top */
    store(UINT32_C(0x05d0000a), 0x0200, W_WORD); /* erase right */
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH */
    nops(60U); /* 16-word record + 8 read/write pixels + 16-word end record */
    store(UINT32_C(0x05d00002), 0x0002, W_WORD); /* ERASE */
    nops(10U);
}

/* TVMD=0 composes an all-zero (black) frame after the plane pre-render. */
static int check_composition_tvmd_black(void)
{
    vs_instance *m = NULL;
    uint8_t *pixels = malloc(FRAME_BYTES);
    vs_video_frame_info info;
    int ok = 0;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_tile_tuple();
    write_tile_scene();
    store(REG + 0x000, 0x0000, W_WORD); /* TVMD: display off / black */
    drive_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U;
        for (size_t i = 0; i < FRAME_BYTES / 2U && ok; ++i)
            ok = pixels[i * 2U] == 0U && pixels[i * 2U + 1U] == 0U;
    }
    (void)vs_instance_destroy(&m);
    free(pixels);
    return ok;
}

/* BGON bit 0 clear is a transparent plane: a no-sprite pixel is 0 and an
 * opaque sprite pixel still shows the sprite colour. */
static int check_composition_bgon_transparent(void)
{
    vs_instance *m = NULL;
    uint8_t *pixels = malloc(FRAME_BYTES);
    vs_video_frame_info info;
    int ok = 0;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_tile_tuple();
    write_tile_scene();
    store(REG + 0x020, 0x0000, W_WORD); /* BGON: N0ON clear */
    write_sprite_command(0x100, 0x0101, 0, 0);
    write_sprite_source(0x801f);
    drive_sprite_composition();
    trigger_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x001fU) && /* sprite */
             frame_word(pixels, 8U, 0U, 0x0000U);   /* transparent plane */
    }
    (void)vs_instance_destroy(&m);
    free(pixels);
    return ok;
}

/* The tile plane composes beneath the sprite: the sprite pixel is the sprite
 * colour, a no-sprite pixel is the tile background colour from CRAM. */
static int check_composition_sprite_over_tile(void)
{
    vs_instance *m = NULL;
    uint8_t *pixels = malloc(FRAME_BYTES);
    vs_video_frame_info info;
    int ok = 0;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_tile_tuple();
    store(CRAM + 2U, UINT32_C(0x841f), W_WORD); /* CRAM[1] -> 0x041f */
    store(VRAM + 0x2000U, 0x0100, W_WORD);      /* char 0x100 dot 1 */
    store(VRAM + 0x2020U, 0x1000, W_WORD);      /* char 0x101 dot 0 */
    store(VRAM + 0x20U, 0x0100, W_WORD);        /* PNT cell 16: char 0x100 */
    store(VRAM + 0x22U, 0x0101, W_WORD);        /* PNT cell 17: char 0x101 */
    write_sprite_command(0x100, 0x0101, 0, 0);
    write_sprite_source(0x801f);
    drive_sprite_composition();
    trigger_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    if (run_to_frame(m, pixels, &info)) {
        ok = info.frame_id == 1U &&
             frame_word(pixels, 0U, 0U, 0x001fU) && /* sprite over tile */
             frame_word(pixels, 1U, 0U, 0x001fU) && /* sprite pixel */
             frame_word(pixels, 8U, 0U, 0x041fU);   /* tile, no sprite */
    }
    (void)vs_instance_destroy(&m);
    free(pixels);
    return ok;
}

/* The composition trigger refuses GRAPHICS_CONFIGURATION when PRISA is not 2
 * or PRINA is not 0x0001: the job stays ERASED and no frame is exposed. */
static int check_priority_refusals(void)
{
    static const struct { uint16_t offset; uint16_t value; } cases[] = {
        {0x0f0U, 0x0003U}, /* PRISA != 2 */
        {0x0f8U, 0x0000U}  /* PRINA != 0x0001 */
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        vs_instance *m = NULL;
        vs_advance_result r;
        vs_graphics_work_info work;
        uint8_t *pixels = malloc(FRAME_BYTES);
        vs_video_frame_info info;
        int ok = 0;

        CHECK(pixels != NULL);
        CHECK(vs_instance_create(TILE, &m) == VS_OK);
        begin();
        write_tile_tuple();
        write_tile_scene();
        store(REG + cases[i].offset, cases[i].value, W_WORD);
        drive_composition();
        CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
        if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
            r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION &&
            r.fault_address == UINT32_C(0x05d00002) &&
            vs_instance_graphics_work_get(m, &work) == VS_OK &&
            work.job == VS_GRAPHICS_JOB_ERASED) {
            ok = vs_instance_copy_video_frame(m, pixels, FRAME_BYTES, &info) == VS_NOT_READY;
        }
        (void)vs_instance_destroy(&m);
        free(pixels);
        if (!ok) return 0;
    }
    return 1;
}

/* After frame A publishes, an unsupported tuple refuses at the trigger and the
 * public copy still returns frame A byte-for-byte. */
static int check_atomic_last_good(void)
{
    static const struct { uint16_t offset; uint16_t value; } cases[] = {
        {0x028U, 0x0001U}, /* CHCTLA: not tile or bitmap */
        {0x030U, 0x0000U}  /* PNCN0: two-word form */
    };
    uint8_t *reference = malloc(FRAME_BYTES);

    CHECK(reference != NULL);
    CHECK(capture_tile_reference(reference));
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        vs_instance *m = NULL;
        vs_advance_result r;
        vs_graphics_work_info work;
        uint8_t *pixels = malloc(FRAME_BYTES);
        vs_video_frame_info info;
        int ok = 0;

        CHECK(pixels != NULL);
        CHECK(vs_instance_create(TILE, &m) == VS_OK);
        begin();
        write_tile_tuple();
        write_tile_scene();
        drive_composition();
        composition_wait(); /* frame A publishes, job reaches CHANGED */
        store(REG + cases[i].offset, cases[i].value, W_WORD); /* off-pinned commit */
        arm_to_erased();
        trigger_composition(); /* refused at admission */
        CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
        if (run_to_stop(m, &r, 64U) && r.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT &&
            r.fault_kind == VS_GUEST_FAULT_GRAPHICS_CONFIGURATION &&
            r.fault_address == UINT32_C(0x05d00002) &&
            vs_instance_graphics_work_get(m, &work) == VS_OK &&
            work.job == VS_GRAPHICS_JOB_ERASED) {
            ok = vs_instance_copy_video_frame(m, pixels, FRAME_BYTES, &info) == VS_OK &&
                 info.frame_id == 1U && memcmp(pixels, reference, FRAME_BYTES) == 0;
        }
        (void)vs_instance_destroy(&m);
        free(pixels);
        if (!ok) {
            free(reference);
            return 0;
        }
    }
    free(reference);
    return 1;
}

/* The back buffer flips only on the last of the 71680 composition pixels: the
 * public copy is NOT_READY at 71679 and OK at completion. */
static int check_publication_atomic(void)
{
    vs_instance *m = NULL;
    uint8_t *pixels = malloc(FRAME_BYTES);
    vs_advance_result r;
    vs_graphics_work_info work;
    vs_video_frame_info info;
    unsigned guard = 0U;
    int ok = 0;

    CHECK(pixels != NULL);
    CHECK(vs_instance_create(TILE, &m) == VS_OK);
    begin();
    write_tile_tuple();
    write_tile_scene();
    drive_composition();
    CHECK(vs_instance_load_direct(m, image, finish(), BASE, BASE) == VS_OK);
    for (;;) {
        CHECK(vs_instance_advance(m, 1, &r) == VS_OK);
        CHECK(r.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT);
        CHECK(vs_instance_graphics_work_get(m, &work) == VS_OK);
        if (work.composition_pixels == 71679U) break;
        if (++guard >= 200000U) break;
    }
    if (work.composition_pixels == 71679U &&
        vs_instance_copy_video_frame(m, pixels, FRAME_BYTES, &info) == VS_NOT_READY) {
        for (;;) {
            CHECK(vs_instance_advance(m, 1, &r) == VS_OK);
            CHECK(r.stop_reason != VS_ADVANCE_STOP_GUEST_FAULT);
            CHECK(vs_instance_graphics_work_get(m, &work) == VS_OK);
            if (work.job == VS_GRAPHICS_JOB_CHANGED) break;
            if (++guard >= 400000U) break;
        }
        ok = work.job == VS_GRAPHICS_JOB_CHANGED &&
             vs_instance_copy_video_frame(m, pixels, FRAME_BYTES, &info) == VS_OK &&
             info.frame_id == 1U;
    }
    (void)vs_instance_destroy(&m);
    free(pixels);
    return ok;
}

typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"literal_pixel", check_literal_pixel},
        {"palette_index", check_palette_index},
        {"render_transparent", check_render_transparent},
        {"bitmap_path", check_bitmap_path},
        {"chctla_refusals", check_chctla_refusals},
        {"tuple_refusals", check_tuple_refusals},
        {"profiles_refuse_tile_offsets", check_profiles_refuse_tile_offsets},
        {"profiles_refuse_nbg1_offsets", check_profiles_refuse_nbg1_offsets},
        {"cell_decode", check_cell_decode},
        {"pnt_decode", check_pnt_decode},
        {"character_base", check_character_base},
        {"render_flip", check_render_flip},
        {"render_scroll", check_render_scroll},
        {"nbg1_render", check_nbg1_render},
        {"render_out_of_range", check_render_out_of_range},
        {"composition_tvmd_black", check_composition_tvmd_black},
        {"composition_bgon_transparent", check_composition_bgon_transparent},
        {"composition_sprite_over_tile", check_composition_sprite_over_tile},
        {"priority_refusals", check_priority_refusals},
        {"atomic_last_good", check_atomic_last_good},
        {"publication_atomic", check_publication_atomic},
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;
    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    if (passed) puts("tile_plane_contract: PASS");
    return passed ? 0 : 1;
}
