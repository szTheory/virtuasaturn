#include "sh2.h"

/* SH-2 execution (Phase 20, CPU-01). Moved verbatim from core.c: the opcode mask chain,
 * the order of checks, every fault kind and operand are unchanged. Only the bus accesses
 * differ: each core.c static the old body used is now the matching vs_core_* call, and the
 * profile predicates are the rules value. All statics here are sh2_-prefixed so the tests
 * that include core.c, scsp.c and this file in one translation unit still compile. */

static uint32_t sh2_sign_extend_imm8(uint8_t immediate)
{
    uint32_t value = (uint32_t)immediate;

    if ((immediate & UINT8_C(0x80)) != 0U) {
        value |= UINT32_C(0xffffff00);
    }
    return value;
}

static uint32_t sh2_sign_extend_disp12(uint16_t opcode)
{
    uint32_t displacement = (uint32_t)(opcode & UINT16_C(0x0fff));
    if (displacement & UINT32_C(0x0800)) displacement |= UINT32_C(0xfffff000);
    return displacement;
}

static int sh2_signed_ge_u32(uint32_t left, uint32_t right)
{
    /* Flipping the sign bit maps two's-complement order onto unsigned order. */
    return (left ^ UINT32_C(0x80000000)) >= (right ^ UINT32_C(0x80000000));
}

static int sh2_direct_control_instruction(uint16_t opcode)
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

static int sh2_direct_unsupported_control_instruction(uint16_t opcode)
{
    const uint16_t high = (uint16_t)(opcode & UINT16_C(0xff00));
    return high == UINT16_C(0x8d00) || high == UINT16_C(0x8f00) ||
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x402b) ||
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x0023) ||
           (opcode & UINT16_C(0xf0ff)) == UINT16_C(0x0003) ||
           opcode == UINT16_C(0x002b);
}

/* One decoder is shared by all profiles and CPU contexts. New forms are gated
 * to the direct-load profile; every faulting operand is checked before commit. */
void vs_sh2_step(vs_instance *instance, vs_cpu *cpu)
{
    uint32_t pc = cpu->pc;
    uint32_t n;
    uint32_t m;
    uint32_t address = 0;
    uint32_t value = 0;
    uint32_t next_pc = pc + UINT32_C(2);
    uint32_t latched_target = cpu->delay_target;
    uint16_t opcode;
    size_t width;
    const vs_sh2_rules rules = vs_core_rules(instance);
    int shared = rules == VS_SH2_RULES_SHARED;
    int direct_load = rules == VS_SH2_RULES_DIRECT;
    int in_delay_slot = direct_load && cpu->delay_pending != 0U;

    if (pc & UINT32_C(1)) {
        vs_core_record_fault(instance, VS_GUEST_FAULT_FETCH_ALIGNMENT, pc, 0, 0, 0, 0);
        return;
    }
    /* Only the direct-load profile fetches through the admitted WorkRAM-H bus.
     * The diagnostic profiles retain their original low-image fetch window. */
    if (!vs_core_fetch16(instance, pc, &opcode)) {
        vs_core_record_fault(instance, VS_GUEST_FAULT_FETCH_RANGE, pc, 0, 0, pc, 1);
        return;
    }
    n = (opcode >> 8) & 15U;
    m = (opcode >> 4) & 15U;

    if (in_delay_slot && sh2_direct_control_instruction(opcode)) {
        vs_core_record_fault(instance, VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT, pc, opcode, 1, 0, 0);
        return;
    }
    if (direct_load &&
        ((in_delay_slot && (((opcode & UINT16_C(0xf000)) == UINT16_C(0x9000)) ||
                            ((opcode & UINT16_C(0xf000)) == UINT16_C(0xd000)) ||
                            opcode == UINT16_C(0x001b))) ||
         sh2_direct_unsupported_control_instruction(opcode))) {
        vs_core_record_fault(instance, VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION, pc, opcode, 1, 0, 0);
        return;
    }

    if ((opcode & UINT16_C(0xf000)) == UINT16_C(0xe000)) {
        cpu->registers[n] = sh2_sign_extend_imm8((uint8_t)opcode);
    } else if ((opcode & UINT16_C(0xf00f)) == UINT16_C(0x6003)) {
        cpu->registers[n] = cpu->registers[m];
    } else if ((opcode & UINT16_C(0xf000)) == UINT16_C(0x7000)) {
        cpu->registers[n] += sh2_sign_extend_imm8((uint8_t)opcode);
    } else if (direct_load && (opcode & UINT16_C(0xf00f)) == UINT16_C(0x300c)) {
        cpu->registers[n] += cpu->registers[m];
    } else if (direct_load && (opcode & UINT16_C(0xf00f)) == UINT16_C(0x3000)) {
        cpu->t = cpu->registers[n] == cpu->registers[m] ? UINT32_C(1) : UINT32_C(0);
    } else if (direct_load && (opcode & UINT16_C(0xf00f)) == UINT16_C(0x3003)) {
        cpu->t = sh2_signed_ge_u32(cpu->registers[n], cpu->registers[m]) ?
                 UINT32_C(1) : UINT32_C(0);
    } else if (direct_load && (opcode & UINT16_C(0xff00)) == UINT16_C(0xc800)) {
        /* Renesas SH-2 6.1.70: zero-extended imm8; R0 is preserved. */
        cpu->t = (cpu->registers[0] & (uint32_t)(opcode & UINT16_C(0x00ff))) == 0U ?
                 UINT32_C(1) : UINT32_C(0);
    } else if (direct_load &&
               (((opcode & UINT16_C(0xff00)) == UINT16_C(0x8900)) ||
                ((opcode & UINT16_C(0xff00)) == UINT16_C(0x8b00)))) {
        const int take = (opcode & UINT16_C(0x0200)) != 0U ? cpu->t == 0U : cpu->t != 0U;
        if (take) next_pc = pc + UINT32_C(4) + sh2_sign_extend_imm8((uint8_t)opcode) * UINT32_C(2);
    } else if (direct_load &&
               (((opcode & UINT16_C(0xf000)) == UINT16_C(0xa000)) ||
                ((opcode & UINT16_C(0xf000)) == UINT16_C(0xb000)))) {
        const uint32_t target = pc + UINT32_C(4) + sh2_sign_extend_disp12(opcode) * UINT32_C(2);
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
        if (!vs_core_write(instance, address, width, cpu->registers[m])) goto range_fault;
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
        /* The core covers the SCSP window special case (a refusal leaves the
         * destination register unwritten) and the ordinary guest data bus. */
        if (!vs_core_read(instance, address, width, &value)) goto range_fault;
        if (width == 1U) value = sh2_sign_extend_imm8((uint8_t)value);
        else if (width == 2U) {
            if (value & UINT32_C(0x8000)) value |= UINT32_C(0xffff0000);
        }
        cpu->registers[n] = value;
    } else if (opcode == UINT16_C(0x001b)) {
        cpu->waiting_for_interrupt = UINT32_C(1);
    } else if (opcode != UINT16_C(0x0009)) {
        vs_core_record_fault(instance, VS_GUEST_FAULT_UNKNOWN_OPCODE, pc, opcode, 1, 0, 0);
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
    vs_core_record_fault(instance, VS_GUEST_FAULT_DATA_ALIGNMENT, pc, opcode, 1, address, 1);
    return;
range_fault:
    {
        uint32_t fault_address = 0;
        const vs_guest_fault_kind kind = vs_core_data_fault(instance, &fault_address);
        if (kind != VS_GUEST_FAULT_NONE)
            vs_core_record_fault(instance, kind, pc, opcode, 1, fault_address, 1);
        else
            vs_core_record_fault(instance, VS_GUEST_FAULT_DATA_RANGE, pc, opcode, 1, address, 1);
    }
}
