#include "virtuasaturn/core.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define DIAGNOSTIC_MEMORY_CAPACITY ((size_t)VS_DIAGNOSTIC_MEMORY_CAPACITY)

typedef struct {
    vs_guest_fault_kind kind;
    uint32_t pc;
    uint32_t opcode;
    uint32_t address;
    uint32_t opcode_valid;
    uint32_t address_valid;
} vs_guest_fault;

typedef struct {
    uint32_t registers[16];
    uint32_t pc;
    uint32_t pr;
    uint32_t t;
    uint32_t delay_pending;
    uint32_t delay_target;
    uint32_t waiting_for_interrupt;
} vs_cpu;

struct vs_instance {
    vs_profile_id profile_id;
    uint64_t reset_generation;
    uint8_t memory[VS_DIAGNOSTIC_MEMORY_CAPACITY];
    uint8_t direct_load_ram[VS_DIRECT_LOAD_RAM_CAPACITY];
    uint8_t workram[256];
    uint8_t vram[256];
    uint8_t pad[4];
    vs_cpu cpus[2];
    uint64_t diagnostic_ticks;
    uint64_t instructions;
    vs_guest_fault fault;
    uint32_t fault_cpu;
    uint32_t image_loaded;
    vs_input_event inputs[VS_SHARED_INPUT_CAPACITY];
    size_t input_count;
    vs_scu_transfer transfer;
    uint32_t transfer_pending;
    vs_media_info media;
    uint64_t last_request_id;
    vs_media_ticket pending_ticket;
    vs_media_ticket ready_ticket;
    uint32_t media_pending;
    uint32_t media_ready;
    uint8_t media_bytes[VS_MEDIA_SECTOR_BYTES * VS_MEDIA_REQUEST_SECTORS];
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

static int profile_exists(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_DIAGNOSTIC ||
           profile_id == VS_PROFILE_SHARED_DIAGNOSTIC ||
           profile_id == VS_PROFILE_DIRECT_LOAD;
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

static uint32_t sign_extend_imm8(uint8_t immediate)
{
    uint32_t value = (uint32_t)immediate;

    if ((immediate & UINT8_C(0x80)) != 0U) {
        value |= UINT32_C(0xffffff00);
    }
    return value;
}

static void write_u32_be(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value >> 24);
    bytes[1] = (uint8_t)(value >> 16);
    bytes[2] = (uint8_t)(value >> 8);
    bytes[3] = (uint8_t)value;
}

static uint32_t sign_extend_disp12(uint16_t opcode)
{
    uint32_t displacement = (uint32_t)(opcode & UINT16_C(0x0fff));
    if (displacement & UINT32_C(0x0800)) displacement |= UINT32_C(0xfffff000);
    return displacement;
}

static int signed_ge_u32(uint32_t left, uint32_t right)
{
    /* Flipping the sign bit maps two's-complement order onto unsigned order. */
    return (left ^ UINT32_C(0x80000000)) >= (right ^ UINT32_C(0x80000000));
}

static int direct_control_instruction(uint16_t opcode)
{
    const uint16_t high = (uint16_t)(opcode & UINT16_C(0xff00));
    return (opcode & UINT16_C(0xf000)) == UINT16_C(0xa000) ||
           (opcode & UINT16_C(0xf000)) == UINT16_C(0xb000) ||
           high == UINT16_C(0x8900) || high == UINT16_C(0x8b00) ||
           high == UINT16_C(0x8d00) || high == UINT16_C(0x8f00) ||
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x400b) || /* JSR @Rn */
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x402b) || /* JMP @Rn */
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x0023) || /* BRAF Rn */
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x0003) || /* BSRF Rn */
           opcode == UINT16_C(0x000b) || /* RTS */
           opcode == UINT16_C(0x002b);   /* RTE */
}

static int direct_unsupported_control_instruction(uint16_t opcode)
{
    const uint16_t high = (uint16_t)(opcode & UINT16_C(0xff00));
    return high == UINT16_C(0x8d00) || high == UINT16_C(0x8f00) ||
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x402b) ||
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x0023) ||
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x0003) ||
           opcode == UINT16_C(0x002b);
}

static void clear_execution_state(vs_instance *instance)
{
    clear_media_work(instance);
    (void)memset(instance->memory, 0, sizeof(instance->memory));
    (void)memset(instance->workram, 0, sizeof(instance->workram));
    if (instance->profile_id == VS_PROFILE_DIRECT_LOAD) {
        (void)memset(instance->direct_load_ram, 0, sizeof(instance->direct_load_ram));
    }
    (void)memset(instance->vram, 0, sizeof(instance->vram));
    (void)memset(instance->pad, 0, sizeof(instance->pad));
    (void)memset(instance->cpus, 0, sizeof(instance->cpus));
    instance->diagnostic_ticks = UINT64_C(0);
    instance->fault = (vs_guest_fault){0};
    instance->image_loaded = UINT32_C(0);
    instance->instructions = 0;
    instance->fault_cpu = 0;
    (void)memset(instance->inputs, 0, sizeof(instance->inputs));
    instance->input_count = 0;
    instance->transfer = (vs_scu_transfer){0};
    instance->transfer_pending = 0;
}

static void record_fault(vs_instance *instance,
                         vs_guest_fault_kind kind,
                         uint32_t pc,
                         uint32_t opcode,
                         uint32_t opcode_valid,
                         uint32_t address,
                         uint32_t address_valid)
{
    instance->fault.kind = kind;
    instance->fault.pc = pc;
    instance->fault.opcode = opcode;
    instance->fault.address = address;
    instance->fault.opcode_valid = opcode_valid;
    instance->fault.address_valid = address_valid;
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
    } else if (profile_id == VS_PROFILE_DIRECT_LOAD) {
        out_info->name = "direct-load-sh2-tracer";
        out_info->machine = "Sega Saturn target; master SH-2 instruction subset; hardware unqualified";
        out_info->revision = "board revision unqualified";
        out_info->area = "area code unqualified";
        out_info->video_timing = "NTSC/PAL timing unqualified";
        out_info->boot_route = "direct WorkRAM-H image injection; retail IPL and firmware boot unavailable";
        out_info->media = "no CD device or disc boot implemented";
        out_info->peripherals = "no peripherals implemented";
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
    if (instance->profile_id != VS_PROFILE_DIRECT_LOAD) return VS_UNSUPPORTED;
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

/* A full access must fit one window. Writes exclude the latch and VRAM. */
static const uint8_t *data_pointer(const vs_instance *instance, uint32_t address,
                                  size_t size, int write)
{
    if (instance->profile_id == VS_PROFILE_DIRECT_LOAD) {
        if (window_valid(address,size,UINT32_C(0x06000000),VS_DIRECT_LOAD_RAM_CAPACITY))
            return instance->direct_load_ram + (address-UINT32_C(0x06000000));
        if (window_valid(address,size,UINT32_C(0x26000000),VS_DIRECT_LOAD_RAM_CAPACITY))
            return instance->direct_load_ram + (address-UINT32_C(0x26000000));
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
    if (instance->profile_id == VS_PROFILE_DIRECT_LOAD) {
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
    if (instance->profile_id != VS_PROFILE_SHARED_DIAGNOSTIC) return VS_UNSUPPORTED;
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
    source=data_pointer(instance,address,size,0);
    if (source == NULL) return VS_INVALID_ARGUMENT;
    if (size != 0U) {
        (void)memcpy(destination, source, size);
    }
    return VS_OK;
}

/* One decoder is shared by all profiles and CPU contexts. New forms are gated
 * to the direct-load profile; every faulting operand is checked before commit. */
static void step_cpu(vs_instance *instance, vs_cpu *cpu)
{
    uint32_t pc = cpu->pc;
    uint32_t n;
    uint32_t m;
    uint32_t address = 0;
    uint32_t value = 0;
    uint32_t next_pc = pc + UINT32_C(2);
    uint32_t latched_target = cpu->delay_target;
    uint16_t opcode;
    const uint8_t *source;
    uint8_t *destination;
    size_t width;
    int shared = instance->profile_id == VS_PROFILE_SHARED_DIAGNOSTIC;
    int direct_load = instance->profile_id == VS_PROFILE_DIRECT_LOAD;
    int in_delay_slot = direct_load && cpu->delay_pending != 0U;

    if (pc & UINT32_C(1)) {
        record_fault(instance, VS_GUEST_FAULT_FETCH_ALIGNMENT, pc, 0, 0, 0, 0);
        return;
    }
    /* Only the direct-load profile fetches through the admitted WorkRAM-H bus.
     * The diagnostic profiles retain their original low-image fetch window. */
    source = direct_load ? data_pointer(instance, pc, 2U, 0) :
             (memory_range_valid(pc, 2U) ? instance->memory + pc : NULL);
    if (source == NULL) {
        record_fault(instance, VS_GUEST_FAULT_FETCH_RANGE, pc, 0, 0, pc, 1);
        return;
    }
    opcode = read_u16_be(source);
    n = (opcode >> 8) & 15U;
    m = (opcode >> 4) & 15U;

    if (in_delay_slot && direct_control_instruction(opcode)) {
        record_fault(instance, VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT, pc, opcode, 1, 0, 0);
        return;
    }
    if (direct_load &&
        ((in_delay_slot && (((opcode & UINT16_C(0xf000)) == UINT16_C(0x9000)) ||
                            ((opcode & UINT16_C(0xf000)) == UINT16_C(0xd000)) ||
                            opcode == UINT16_C(0x001b))) ||
         direct_unsupported_control_instruction(opcode))) {
        record_fault(instance, VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION, pc, opcode, 1, 0, 0);
        return;
    }

    if ((opcode & UINT16_C(0xf000)) == UINT16_C(0xe000)) {
        cpu->registers[n] = sign_extend_imm8((uint8_t)opcode);
    } else if ((opcode & UINT16_C(0xf00f)) == UINT16_C(0x6003)) {
        cpu->registers[n] = cpu->registers[m];
    } else if ((opcode & UINT16_C(0xf000)) == UINT16_C(0x7000)) {
        cpu->registers[n] += sign_extend_imm8((uint8_t)opcode);
    } else if (direct_load && (opcode & UINT16_C(0xf00f)) == UINT16_C(0x300c)) {
        cpu->registers[n] += cpu->registers[m];
    } else if (direct_load && (opcode & UINT16_C(0xf00f)) == UINT16_C(0x3000)) {
        cpu->t = cpu->registers[n] == cpu->registers[m] ? UINT32_C(1) : UINT32_C(0);
    } else if (direct_load && (opcode & UINT16_C(0xf00f)) == UINT16_C(0x3003)) {
        cpu->t = signed_ge_u32(cpu->registers[n], cpu->registers[m]) ?
                 UINT32_C(1) : UINT32_C(0);
    } else if (direct_load &&
               (((opcode & UINT16_C(0xff00)) == UINT16_C(0x8900)) ||
                ((opcode & UINT16_C(0xff00)) == UINT16_C(0x8b00)))) {
        const int take = (opcode & UINT16_C(0x0200)) != 0U ? cpu->t == 0U : cpu->t != 0U;
        if (take) next_pc = pc + UINT32_C(4) + sign_extend_imm8((uint8_t)opcode) * UINT32_C(2);
    } else if (direct_load &&
               (((opcode & UINT16_C(0xf000)) == UINT16_C(0xa000)) ||
                ((opcode & UINT16_C(0xf000)) == UINT16_C(0xb000)))) {
        const uint32_t target = pc + UINT32_C(4) + sign_extend_disp12(opcode) * UINT32_C(2);
        if ((opcode & UINT16_C(0xf000)) == UINT16_C(0xb000)) cpu->pr = pc + UINT32_C(4);
        cpu->delay_target = target;
        cpu->delay_pending = UINT32_C(1);
        cpu->pc = next_pc;
        return;
    } else if (direct_load && (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x400b)) {
        latched_target = cpu->registers[n];
        cpu->pr = pc + UINT32_C(4);
        cpu->delay_target = latched_target;
        cpu->delay_pending = UINT32_C(1);
        cpu->pc = next_pc;
        return;
    } else if (direct_load && opcode == UINT16_C(0x000b)) {
        cpu->delay_target = cpu->pr;
        cpu->delay_pending = UINT32_C(1);
        cpu->pc = next_pc;
        return;
    } else if ((opcode & UINT16_C(0xf00f)) == UINT16_C(0x2002) ||
               (direct_load && ((opcode & UINT16_C(0xf00f)) == UINT16_C(0x2000) ||
                                (opcode & UINT16_C(0xf00f)) == UINT16_C(0x2001)))) {
        const uint16_t form = (uint16_t)(opcode & UINT16_C(0x000f));
        width = form == UINT16_C(0x0000) ? 1U : (form == UINT16_C(0x0001) ? 2U : 4U);
        address = cpu->registers[n];
        if (address & (uint32_t)(width - 1U)) goto alignment_fault;
        if (data_pointer(instance, address, width, 1) == NULL) goto range_fault;
        destination = write_data_pointer(instance, address, width);
        if (width == 1U) destination[0] = (uint8_t)cpu->registers[m];
        else if (width == 2U) write_u16_be(destination, (uint16_t)cpu->registers[m]);
        else write_u32_be(destination, cpu->registers[m]);
    } else if ((opcode & UINT16_C(0xf00f)) == UINT16_C(0x6002) ||
               ((shared || direct_load) &&
                (opcode & UINT16_C(0xf00f)) == UINT16_C(0x6001)) ||
               (direct_load && (opcode & UINT16_C(0xf00f)) == UINT16_C(0x6000)) ||
               ((shared || direct_load) &&
                (opcode & UINT16_C(0xf000)) == UINT16_C(0xd000)) ||
               (direct_load && (opcode & UINT16_C(0xf000)) == UINT16_C(0x9000))) {
        const int pc_relative_long = (opcode & UINT16_C(0xf000)) == UINT16_C(0xd000);
        const int pc_relative_word = (opcode & UINT16_C(0xf000)) == UINT16_C(0x9000);
        if (pc_relative_long) {
            width = 4U;
            address = ((pc + UINT32_C(4)) & ~UINT32_C(3)) +
                      UINT32_C(4) * (uint32_t)(opcode & UINT16_C(0x00ff));
        } else if (pc_relative_word) {
            width = 2U;
            address = pc + UINT32_C(4) +
                      UINT32_C(2) * (uint32_t)(opcode & UINT16_C(0x00ff));
        } else {
            address = cpu->registers[m];
            width = (opcode & UINT16_C(0x000f)) == UINT16_C(0x0000) ? 1U :
                    ((opcode & UINT16_C(0x000f)) == UINT16_C(0x0001) ? 2U : 4U);
        }
        if (address & (uint32_t)(width - 1U)) goto alignment_fault;
        source = data_pointer(instance, address, width, 0);
        if (source == NULL) goto range_fault;
        if (width == 1U) value = sign_extend_imm8(source[0]);
        else if (width == 2U) {
            value = read_u16_be(source);
            if (value & UINT32_C(0x8000)) value |= UINT32_C(0xffff0000);
        } else value = read_u32_be(source);
        cpu->registers[n] = value;
    } else if (opcode == UINT16_C(0x001b)) {
        cpu->waiting_for_interrupt = UINT32_C(1);
    } else if (opcode != UINT16_C(0x0009)) {
        record_fault(instance, VS_GUEST_FAULT_UNKNOWN_OPCODE, pc, opcode, 1, 0, 0);
        return;
    }

    if (in_delay_slot) {
        cpu->pc = latched_target;
        cpu->delay_pending = UINT32_C(0);
        cpu->delay_target = UINT32_C(0);
    } else {
        cpu->pc = next_pc;
    }
    return;

alignment_fault:
    record_fault(instance, VS_GUEST_FAULT_DATA_ALIGNMENT, pc, opcode, 1, address, 1);
    return;
range_fault:
    record_fault(instance, VS_GUEST_FAULT_DATA_RANGE, pc, opcode, 1, address, 1);
}

static int terminal_waiting(const vs_instance *instance)
{
    if (!instance->cpus[0].waiting_for_interrupt) return 0;
    if (instance->profile_id!=VS_PROFILE_SHARED_DIAGNOSTIC) return 1;
    return instance->cpus[1].waiting_for_interrupt &&
           instance->input_count==0 && !instance->transfer_pending;
}

vs_status vs_instance_advance(vs_instance *instance,
                              uint64_t tick_budget,
                              vs_advance_result *out_result)
{
    vs_advance_result result={0};
    int shared;
    int direct_load;
    if (instance==NULL || out_result==NULL) return VS_INVALID_ARGUMENT;
    shared=instance->profile_id==VS_PROFILE_SHARED_DIAGNOSTIC;
    direct_load=instance->profile_id==VS_PROFILE_DIRECT_LOAD;
    if (tick_budget>(direct_load?VS_DIRECT_LOAD_TICKS_PER_CALL:VS_DIAGNOSTIC_TICKS_PER_CALL))
        return VS_LIMIT_EXCEEDED;
    if (tick_budget>UINT64_MAX-instance->diagnostic_ticks ||
        (shared && 2*tick_budget>UINT64_MAX-instance->instructions) ||
        (direct_load && tick_budget>UINT64_MAX-instance->instructions)) return VS_OVERFLOW;
    result.requested_ticks=tick_budget;
    result.stop_reason=VS_ADVANCE_STOP_BUDGET_EXHAUSTED;
    if (tick_budget!=0) {
        if (!instance->image_loaded) result.stop_reason=VS_ADVANCE_STOP_NO_IMAGE;
        else if (instance->fault.kind!=VS_GUEST_FAULT_NONE)
            result.stop_reason=VS_ADVANCE_STOP_GUEST_FAULT;
        else if (terminal_waiting(instance))
            result.stop_reason=VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT;
        else while (result.consumed_ticks<tick_budget) {
            if (shared) {
                for (size_t i=0;i<instance->input_count;++i) {
                    if (instance->inputs[i].timestamp==instance->diagnostic_ticks) {
                        write_u32_be(instance->pad,instance->inputs[i].buttons);
                        --instance->input_count;
                        (void)memmove(instance->inputs+i,instance->inputs+i+1,
                                      (instance->input_count-i)*sizeof(instance->inputs[0]));
                        break;
                    }
                }
                if (instance->transfer_pending &&
                    instance->transfer.timestamp==instance->diagnostic_ticks) {
                    (void)memcpy(instance->vram+(instance->transfer.destination_address-UINT32_C(0x05c00000)),
                                 instance->workram+(instance->transfer.source_address-UINT32_C(0x06000000)),4);
                    instance->transfer_pending=0;
                    ++result.consumed_scu_transfers;
                }
            }
            for (uint32_t i=0;i<(shared?2U:1U);++i) {
                if (instance->cpus[i].waiting_for_interrupt) continue;
                if (shared || direct_load) {
                    ++instance->instructions;
                    ++result.consumed_instructions;
                }
                step_cpu(instance,&instance->cpus[i]);
                if (instance->fault.kind!=VS_GUEST_FAULT_NONE) {
                    instance->fault_cpu=i;
                    break;
                }
            }
            ++instance->diagnostic_ticks;
            ++result.consumed_ticks;
            if (instance->fault.kind!=VS_GUEST_FAULT_NONE) {
                result.stop_reason=VS_ADVANCE_STOP_GUEST_FAULT;
                break;
            }
            if (terminal_waiting(instance)) {
                result.stop_reason=VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT;
                break;
            }
        }
    }
    result.total_ticks=instance->diagnostic_ticks;
    result.total_instructions=(shared || direct_load)?instance->instructions:0;
    if (result.stop_reason==VS_ADVANCE_STOP_GUEST_FAULT) {
        copy_fault_to_result(&instance->fault,&result);
        result.fault_cpu_valid=shared?1U:0U;
        result.fault_cpu=shared?instance->fault_cpu:0U;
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

    free(*instance_slot);
    *instance_slot = NULL;
    return VS_OK;
}
