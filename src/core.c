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

struct vs_instance {
    vs_profile_id profile_id;
    uint64_t reset_generation;
    uint8_t memory[VS_DIAGNOSTIC_MEMORY_CAPACITY];
    uint32_t registers[16];
    uint32_t pc;
    uint64_t diagnostic_ticks;
    vs_guest_fault fault;
    uint32_t image_loaded;
    uint32_t waiting_for_interrupt;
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
    return profile_id == VS_PROFILE_DIRECT_DIAGNOSTIC;
}

static int memory_range_valid(uint32_t address, size_t size)
{
    if ((uint64_t)address > (uint64_t)DIAGNOSTIC_MEMORY_CAPACITY) {
        return 0;
    }
    return size <= DIAGNOSTIC_MEMORY_CAPACITY - (size_t)address;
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

static uint32_t sign_extend_imm8(uint8_t immediate)
{
    uint32_t value = (uint32_t)immediate;

    if ((immediate & UINT8_C(0x80)) != 0U) {
        value |= UINT32_C(0xffffff00);
    }
    return value;
}

static void charge_dispatch(vs_instance *instance, uint64_t *consumed)
{
    instance->diagnostic_ticks += UINT64_C(1);
    *consumed += UINT64_C(1);
}

static void write_u32_be(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value >> 24);
    bytes[1] = (uint8_t)(value >> 16);
    bytes[2] = (uint8_t)(value >> 8);
    bytes[3] = (uint8_t)value;
}

static void clear_execution_state(vs_instance *instance)
{
    (void)memset(instance->memory, 0, sizeof(instance->memory));
    (void)memset(instance->registers, 0, sizeof(instance->registers));
    instance->pc = UINT32_C(0);
    instance->diagnostic_ticks = UINT64_C(0);
    instance->fault = (vs_guest_fault){0};
    instance->image_loaded = UINT32_C(0);
    instance->waiting_for_interrupt = UINT32_C(0);
}

static void charge_fault(vs_instance *instance,
                         uint64_t *consumed,
                         vs_guest_fault_kind kind,
                         uint32_t pc,
                         uint32_t opcode,
                         uint32_t opcode_valid,
                         uint32_t address,
                         uint32_t address_valid)
{
    instance->diagnostic_ticks += UINT64_C(1);
    *consumed += UINT64_C(1);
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
    instance->pc = entry_address;
    instance->image_loaded = UINT32_C(1);
    return VS_OK;
}

vs_status vs_instance_read_memory(const vs_instance *instance,
                                  uint32_t address,
                                  uint8_t *destination,
                                  size_t size)
{
    if (instance == NULL || (destination == NULL && size != 0U) ||
        !memory_range_valid(address, size)) {
        return VS_INVALID_ARGUMENT;
    }
    if (size != 0U) {
        (void)memcpy(destination, &instance->memory[address], size);
    }
    return VS_OK;
}

vs_status vs_instance_advance(vs_instance *instance,
                              uint64_t tick_budget,
                              vs_advance_result *out_result)
{
    vs_advance_result result = {0};
    uint64_t consumed = UINT64_C(0);

    if (instance == NULL || out_result == NULL) {
        return VS_INVALID_ARGUMENT;
    }
    if (tick_budget > VS_DIAGNOSTIC_TICKS_PER_CALL) {
        return VS_LIMIT_EXCEEDED;
    }
    if (tick_budget > UINT64_MAX - instance->diagnostic_ticks) {
        return VS_OVERFLOW;
    }

    result.requested_ticks = tick_budget;
    result.stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED;
    if (tick_budget == UINT64_C(0)) {
        result.total_ticks = instance->diagnostic_ticks;
        *out_result = result;
        return VS_OK;
    }
    if (!instance->image_loaded) {
        result.stop_reason = VS_ADVANCE_STOP_NO_IMAGE;
        result.total_ticks = instance->diagnostic_ticks;
        *out_result = result;
        return VS_OK;
    }
    if (instance->fault.kind != VS_GUEST_FAULT_NONE) {
        result.stop_reason = VS_ADVANCE_STOP_GUEST_FAULT;
        result.total_ticks = instance->diagnostic_ticks;
        copy_fault_to_result(&instance->fault, &result);
        *out_result = result;
        return VS_OK;
    }
    if (instance->waiting_for_interrupt) {
        result.stop_reason = VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT;
        result.total_ticks = instance->diagnostic_ticks;
        *out_result = result;
        return VS_OK;
    }

    while (consumed < tick_budget) {
        uint32_t fault_pc = instance->pc;
        uint16_t opcode;
        uint32_t n;
        uint32_t m;

        if ((instance->pc & UINT32_C(1)) != 0U) {
            charge_fault(instance, &consumed, VS_GUEST_FAULT_FETCH_ALIGNMENT,
                         fault_pc, UINT32_C(0), UINT32_C(0), UINT32_C(0), UINT32_C(0));
            break;
        }
        if (!memory_range_valid(instance->pc, 2U)) {
            charge_fault(instance, &consumed, VS_GUEST_FAULT_FETCH_RANGE,
                         fault_pc, UINT32_C(0), UINT32_C(0), instance->pc, UINT32_C(1));
            break;
        }
        opcode = read_u16_be(&instance->memory[instance->pc]);
        n = (uint32_t)((opcode >> 8) & UINT16_C(0x000f));
        m = (uint32_t)((opcode >> 4) & UINT16_C(0x000f));

        if ((opcode & UINT16_C(0xf000)) == UINT16_C(0xe000)) {
            uint8_t immediate = (uint8_t)(opcode & UINT16_C(0x00ff));
            uint32_t value = sign_extend_imm8(immediate);
            charge_dispatch(instance, &consumed);
            instance->registers[n] = value;
            instance->pc += UINT32_C(2);
        } else if ((opcode & UINT16_C(0xf00f)) == UINT16_C(0x2002)) {
            uint32_t address = instance->registers[n];
            if ((address & UINT32_C(3)) != 0U) {
                charge_fault(instance, &consumed, VS_GUEST_FAULT_DATA_ALIGNMENT,
                             fault_pc, opcode, UINT32_C(1), address, UINT32_C(1));
                break;
            }
            if (!memory_range_valid(address, 4U)) {
                charge_fault(instance, &consumed, VS_GUEST_FAULT_DATA_RANGE,
                             fault_pc, opcode, UINT32_C(1), address, UINT32_C(1));
                break;
            }
            charge_dispatch(instance, &consumed);
            write_u32_be(&instance->memory[address], instance->registers[m]);
            instance->pc += UINT32_C(2);
        } else if ((opcode & UINT16_C(0xf00f)) == UINT16_C(0x6003)) {
            charge_dispatch(instance, &consumed);
            instance->registers[n] = instance->registers[m];
            instance->pc += UINT32_C(2);
        } else if ((opcode & UINT16_C(0xf000)) == UINT16_C(0x7000)) {
            uint8_t immediate = (uint8_t)(opcode & UINT16_C(0x00ff));
            charge_dispatch(instance, &consumed);
            instance->registers[n] += sign_extend_imm8(immediate);
            instance->pc += UINT32_C(2);
        } else if ((opcode & UINT16_C(0xf00f)) == UINT16_C(0x6002)) {
            uint32_t address = instance->registers[m];
            uint32_t value;
            if ((address & UINT32_C(3)) != 0U) {
                charge_fault(instance, &consumed, VS_GUEST_FAULT_DATA_ALIGNMENT,
                             fault_pc, opcode, UINT32_C(1), address, UINT32_C(1));
                break;
            }
            if (!memory_range_valid(address, 4U)) {
                charge_fault(instance, &consumed, VS_GUEST_FAULT_DATA_RANGE,
                             fault_pc, opcode, UINT32_C(1), address, UINT32_C(1));
                break;
            }
            value = read_u32_be(&instance->memory[address]);
            charge_dispatch(instance, &consumed);
            instance->registers[n] = value;
            instance->pc += UINT32_C(2);
        } else if (opcode == UINT16_C(0x0009)) {
            charge_dispatch(instance, &consumed);
            instance->pc += UINT32_C(2);
        } else if (opcode == UINT16_C(0x001b)) {
            charge_dispatch(instance, &consumed);
            instance->pc += UINT32_C(2);
            instance->waiting_for_interrupt = UINT32_C(1);
            break;
        } else {
            charge_fault(instance, &consumed, VS_GUEST_FAULT_UNKNOWN_OPCODE,
                         fault_pc, opcode, UINT32_C(1), UINT32_C(0), UINT32_C(0));
            break;
        }
    }

    result.consumed_ticks = consumed;
    result.total_ticks = instance->diagnostic_ticks;
    if (instance->fault.kind != VS_GUEST_FAULT_NONE) {
        result.stop_reason = VS_ADVANCE_STOP_GUEST_FAULT;
        copy_fault_to_result(&instance->fault, &result);
    } else if (instance->waiting_for_interrupt) {
        result.stop_reason = VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT;
    }
    *out_result = result;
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
