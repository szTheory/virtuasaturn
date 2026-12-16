#include "sh2.h"
#include "sh2_decode.h"

/* SH-2 execution (Phase 20, CPU-01, CPU-02). Moved from core.c, then decoded through
 * vs_sh2_decode with a switch on the decoded form (D-06): the order of checks, every fault kind
 * and operand are unchanged. Only the bus accesses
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

static int64_t sh2_signed_bits16(uint32_t bits)
{
    const uint32_t value = bits & UINT32_C(0x0000ffff);
    int64_t widened = (int64_t)value;

    if ((value & UINT32_C(0x00008000)) != 0U) widened -= INT64_C(65536);
    return widened;
}

static int64_t sh2_signed_bits32(uint32_t bits)
{
    int64_t widened = (int64_t)bits;

    if ((bits & UINT32_C(0x80000000)) != 0U) widened -= INT64_C(4294967296);
    return widened;
}

static int64_t sh2_signed_bits48(uint64_t bits)
{
    const uint64_t value = bits & UINT64_C(0x0000ffffffffffff);
    int64_t widened = (int64_t)value;

    if ((value & UINT64_C(0x0000800000000000)) != 0U)
        widened -= INT64_C(281474976710656);
    return widened;
}

static uint32_t sh2_div1_step(uint32_t dividend, uint32_t divisor, uint32_t old_t,
                              uint32_t old_q, uint32_t status_m, uint32_t *new_q_out)
{
    uint32_t q = dividend >> 31U;
    const uint32_t shifted = (dividend << 1U) | old_t;
    uint32_t result;
    uint32_t carry_or_borrow;

    if (old_q == 0U) {
        if (status_m == 0U) {
            result = shifted - divisor;
            carry_or_borrow = result > shifted;
            q = q == 0U ? carry_or_borrow : (carry_or_borrow == 0U);
        } else {
            result = shifted + divisor;
            carry_or_borrow = result < shifted;
            q = q == 0U ? (carry_or_borrow == 0U) : carry_or_borrow;
        }
    } else if (status_m == 0U) {
        result = shifted + divisor;
        carry_or_borrow = result < shifted;
        q = q == 0U ? carry_or_borrow : (carry_or_borrow == 0U);
    } else {
        result = shifted - divisor;
        carry_or_borrow = result > shifted;
        q = q == 0U ? (carry_or_borrow == 0U) : carry_or_borrow;
    }

    *new_q_out = q;
    return result;
}

static int sh2_signed_ge_u32(uint32_t left, uint32_t right)
{
    /* Flipping the sign bit maps two's-complement order onto unsigned order. */
    return (left ^ UINT32_C(0x80000000)) >= (right ^ UINT32_C(0x80000000));
}

static uint32_t sh2_t(const vs_cpu *cpu)
{
    return (cpu->sr & VS_SH2_SR_T) != 0U ? UINT32_C(1) : UINT32_C(0);
}

static void sh2_set_t(vs_cpu *cpu, int value)
{
    const uint32_t preserved = cpu->sr & VS_SH2_SR_WRITABLE & ~VS_SH2_SR_T;
    cpu->sr = preserved | (value ? VS_SH2_SR_T : UINT32_C(0));
}

typedef enum {
    SH2_SPECIAL_SR,
    SH2_SPECIAL_GBR,
    SH2_SPECIAL_VBR,
    SH2_SPECIAL_MACH,
    SH2_SPECIAL_MACL,
    SH2_SPECIAL_PR
} sh2_special_id;

static sh2_special_id sh2_special_for_form(vs_sh2_form form)
{
    switch (form) {
    case VS_SH2_FORM_LDC_RM_SR:
    case VS_SH2_FORM_STC_SR_RN:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_SR:
    case VS_SH2_FORM_STC_L_SR_AT_DEC_RN:
        return SH2_SPECIAL_SR;
    case VS_SH2_FORM_LDC_RM_GBR:
    case VS_SH2_FORM_STC_GBR_RN:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_GBR:
    case VS_SH2_FORM_STC_L_GBR_AT_DEC_RN:
        return SH2_SPECIAL_GBR;
    case VS_SH2_FORM_LDC_RM_VBR:
    case VS_SH2_FORM_STC_VBR_RN:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_VBR:
    case VS_SH2_FORM_STC_L_VBR_AT_DEC_RN:
        return SH2_SPECIAL_VBR;
    case VS_SH2_FORM_LDS_RM_MACH:
    case VS_SH2_FORM_STS_MACH_RN:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_MACH:
    case VS_SH2_FORM_STS_L_MACH_AT_DEC_RN:
        return SH2_SPECIAL_MACH;
    case VS_SH2_FORM_LDS_RM_MACL:
    case VS_SH2_FORM_STS_MACL_RN:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_MACL:
    case VS_SH2_FORM_STS_L_MACL_AT_DEC_RN:
        return SH2_SPECIAL_MACL;
    default:
        return SH2_SPECIAL_PR;
    }
}

static uint32_t sh2_read_special(const vs_cpu *cpu, sh2_special_id id)
{
    switch (id) {
    case SH2_SPECIAL_SR: return cpu->sr & VS_SH2_SR_WRITABLE;
    case SH2_SPECIAL_GBR: return cpu->gbr;
    case SH2_SPECIAL_VBR: return cpu->vbr;
    case SH2_SPECIAL_MACH: return cpu->mach;
    case SH2_SPECIAL_MACL: return cpu->macl;
    case SH2_SPECIAL_PR: return cpu->pr;
    }
    return UINT32_C(0);
}

static void sh2_write_special(vs_cpu *cpu, sh2_special_id id, uint32_t value)
{
    switch (id) {
    case SH2_SPECIAL_SR: cpu->sr = value & VS_SH2_SR_WRITABLE; break;
    case SH2_SPECIAL_GBR: cpu->gbr = value; break;
    case SH2_SPECIAL_VBR: cpu->vbr = value; break;
    case SH2_SPECIAL_MACH: cpu->mach = value; break;
    case SH2_SPECIAL_MACL: cpu->macl = value; break;
    case SH2_SPECIAL_PR: cpu->pr = value; break;
    }
}

/* The Phase 20 baseline enabled 23 forms across profiles 1-5. Keep that admission
 * unchanged; profile 6 adds new forms through its explicit rule below. Every
 * other form, valid or invalid, remains an unknown opcode. */
static int sh2_form_enabled(vs_sh2_form form, vs_sh2_rules rules)
{
    const int direct = rules == VS_SH2_RULES_DIRECT || rules == VS_SH2_RULES_PROFILE6;
    const int shared_or_direct = rules == VS_SH2_RULES_SHARED || direct;

    switch (form) {
    case VS_SH2_FORM_MOV_IMM_RN:
    case VS_SH2_FORM_MOV_RM_RN:
    case VS_SH2_FORM_ADD_IMM_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_RN:
    case VS_SH2_FORM_MOV_L_AT_RM_RN:
    case VS_SH2_FORM_NOP:
    case VS_SH2_FORM_SLEEP:
        return 1;
    case VS_SH2_FORM_MOV_W_AT_RM_RN:
    case VS_SH2_FORM_MOV_L_AT_DISP_PC_RN:
        return shared_or_direct;
    case VS_SH2_FORM_ADD_RM_RN:
    case VS_SH2_FORM_CMP_EQ_RM_RN:
    case VS_SH2_FORM_CMP_GE_RM_RN:
    case VS_SH2_FORM_TST_IMM_R0:
    case VS_SH2_FORM_BT_DISP:
    case VS_SH2_FORM_BF_DISP:
    case VS_SH2_FORM_BRA_DISP:
    case VS_SH2_FORM_BSR_DISP:
    case VS_SH2_FORM_JSR_AT_RM:
    case VS_SH2_FORM_RTS:
    case VS_SH2_FORM_MOV_B_RM_AT_RN:
    case VS_SH2_FORM_MOV_W_RM_AT_RN:
    case VS_SH2_FORM_MOV_B_AT_RM_RN:
    case VS_SH2_FORM_MOV_W_AT_DISP_PC_RN:
        return direct;
    /* Add later profile-6 instruction forms here; keep the legacy predicates above. */
    case VS_SH2_FORM_BT_S_DISP:
    case VS_SH2_FORM_BF_S_DISP:
    case VS_SH2_FORM_BRAF_RM:
    case VS_SH2_FORM_BSRF_RM:
    case VS_SH2_FORM_JMP_AT_RM:
    case VS_SH2_FORM_RTE:
    case VS_SH2_FORM_MOV_B_RM_AT_DEC_RN:
    case VS_SH2_FORM_MOV_W_RM_AT_DEC_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_DEC_RN:
    case VS_SH2_FORM_MOV_B_AT_RM_INC_RN:
    case VS_SH2_FORM_MOV_W_AT_RM_INC_RN:
    case VS_SH2_FORM_MOV_L_AT_RM_INC_RN:
    case VS_SH2_FORM_MOVT_RN:
        return rules == VS_SH2_RULES_PROFILE6;
    case VS_SH2_FORM_MOV_B_R0_AT_DISP_RN:
    case VS_SH2_FORM_MOV_W_R0_AT_DISP_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_DISP_RN:
    case VS_SH2_FORM_MOV_B_AT_DISP_RM_R0:
    case VS_SH2_FORM_MOV_W_AT_DISP_RM_R0:
    case VS_SH2_FORM_MOV_L_AT_DISP_RM_RN:
    case VS_SH2_FORM_MOV_B_RM_AT_R0_RN:
    case VS_SH2_FORM_MOV_W_RM_AT_R0_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_R0_RN:
    case VS_SH2_FORM_MOV_B_AT_R0_RM_RN:
    case VS_SH2_FORM_MOV_W_AT_R0_RM_RN:
    case VS_SH2_FORM_MOV_L_AT_R0_RM_RN:
    case VS_SH2_FORM_MOV_B_R0_AT_DISP_GBR:
    case VS_SH2_FORM_MOV_W_R0_AT_DISP_GBR:
    case VS_SH2_FORM_MOV_L_R0_AT_DISP_GBR:
    case VS_SH2_FORM_MOV_B_AT_DISP_GBR_R0:
    case VS_SH2_FORM_MOV_W_AT_DISP_GBR_R0:
    case VS_SH2_FORM_MOV_L_AT_DISP_GBR_R0:
    case VS_SH2_FORM_MOVA_AT_DISP_PC_R0:
    case VS_SH2_FORM_SWAP_B_RM_RN:
    case VS_SH2_FORM_SWAP_W_RM_RN:
    case VS_SH2_FORM_XTRCT_RM_RN:
    case VS_SH2_FORM_ADDC_RM_RN:
    case VS_SH2_FORM_ADDV_RM_RN:
    case VS_SH2_FORM_SUB_RM_RN:
    case VS_SH2_FORM_SUBC_RM_RN:
    case VS_SH2_FORM_SUBV_RM_RN:
    case VS_SH2_FORM_NEG_RM_RN:
    case VS_SH2_FORM_NEGC_RM_RN:
    case VS_SH2_FORM_DT_RN:
    case VS_SH2_FORM_CMP_EQ_IMM_R0:
    case VS_SH2_FORM_CMP_HS_RM_RN:
    case VS_SH2_FORM_CMP_HI_RM_RN:
    case VS_SH2_FORM_CMP_GT_RM_RN:
    case VS_SH2_FORM_CMP_PZ_RN:
    case VS_SH2_FORM_CMP_PL_RN:
    case VS_SH2_FORM_CMP_STR_RM_RN:
    case VS_SH2_FORM_EXTS_B_RM_RN:
    case VS_SH2_FORM_EXTS_W_RM_RN:
    case VS_SH2_FORM_EXTU_B_RM_RN:
    case VS_SH2_FORM_EXTU_W_RM_RN:
    case VS_SH2_FORM_AND_RM_RN:
    case VS_SH2_FORM_AND_IMM_R0:
    case VS_SH2_FORM_NOT_RM_RN:
    case VS_SH2_FORM_OR_RM_RN:
    case VS_SH2_FORM_OR_IMM_R0:
    case VS_SH2_FORM_TST_RM_RN:
    case VS_SH2_FORM_XOR_RM_RN:
    case VS_SH2_FORM_XOR_IMM_R0:
    case VS_SH2_FORM_ROTL_RN:
    case VS_SH2_FORM_ROTR_RN:
    case VS_SH2_FORM_ROTCL_RN:
    case VS_SH2_FORM_ROTCR_RN:
    case VS_SH2_FORM_SHAL_RN:
    case VS_SH2_FORM_SHAR_RN:
    case VS_SH2_FORM_SHLL_RN:
    case VS_SH2_FORM_SHLR_RN:
    case VS_SH2_FORM_SHLL2_RN:
    case VS_SH2_FORM_SHLR2_RN:
    case VS_SH2_FORM_SHLL8_RN:
    case VS_SH2_FORM_SHLR8_RN:
    case VS_SH2_FORM_SHLL16_RN:
    case VS_SH2_FORM_SHLR16_RN:
    case VS_SH2_FORM_DIV0S_RM_RN:
    case VS_SH2_FORM_DIV0U:
    case VS_SH2_FORM_DIV1_RM_RN:
    case VS_SH2_FORM_DMULS_L_RM_RN:
    case VS_SH2_FORM_DMULU_L_RM_RN:
    case VS_SH2_FORM_MUL_L_RM_RN:
    case VS_SH2_FORM_MULS_W_RM_RN:
    case VS_SH2_FORM_MULU_W_RM_RN:
    case VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC:
    case VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC:
    case VS_SH2_FORM_AND_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_OR_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_XOR_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_TST_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_TAS_B_AT_RN:
        return rules == VS_SH2_RULES_PROFILE6;
    case VS_SH2_FORM_CLRMAC:
    case VS_SH2_FORM_CLRT:
    case VS_SH2_FORM_LDC_RM_SR:
    case VS_SH2_FORM_LDC_RM_GBR:
    case VS_SH2_FORM_LDC_RM_VBR:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_SR:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_GBR:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_VBR:
    case VS_SH2_FORM_LDS_RM_MACH:
    case VS_SH2_FORM_LDS_RM_MACL:
    case VS_SH2_FORM_LDS_RM_PR:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_MACH:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_MACL:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_PR:
    case VS_SH2_FORM_SETT:
    case VS_SH2_FORM_STC_SR_RN:
    case VS_SH2_FORM_STC_GBR_RN:
    case VS_SH2_FORM_STC_VBR_RN:
    case VS_SH2_FORM_STC_L_SR_AT_DEC_RN:
    case VS_SH2_FORM_STC_L_GBR_AT_DEC_RN:
    case VS_SH2_FORM_STC_L_VBR_AT_DEC_RN:
    case VS_SH2_FORM_STS_MACH_RN:
    case VS_SH2_FORM_STS_MACL_RN:
    case VS_SH2_FORM_STS_PR_RN:
    case VS_SH2_FORM_STS_L_MACH_AT_DEC_RN:
    case VS_SH2_FORM_STS_L_MACL_AT_DEC_RN:
    case VS_SH2_FORM_STS_L_PR_AT_DEC_RN:
    case VS_SH2_FORM_TRAPA_IMM:
        return rules == VS_SH2_RULES_PROFILE6;
    default:
        return 0;
    }
}

/* Forms that change the program counter: illegal in a delay slot on the direct-load profiles. */
static int sh2_is_direct_control(vs_sh2_form form)
{
    switch (form) {
    case VS_SH2_FORM_BRA_DISP:
    case VS_SH2_FORM_BSR_DISP:
    case VS_SH2_FORM_BT_DISP:
    case VS_SH2_FORM_BF_DISP:
    case VS_SH2_FORM_BT_S_DISP:
    case VS_SH2_FORM_BF_S_DISP:
    case VS_SH2_FORM_JSR_AT_RM:
    case VS_SH2_FORM_JMP_AT_RM:
    case VS_SH2_FORM_BRAF_RM:
    case VS_SH2_FORM_BSRF_RM:
    case VS_SH2_FORM_RTS:
    case VS_SH2_FORM_RTE:
        return 1;
    default:
        return 0;
    }
}

/* Control forms the direct-load profiles refuse outright (not implemented). */
static int sh2_is_unsupported_control(vs_sh2_form form, vs_sh2_rules rules)
{
    switch (form) {
    case VS_SH2_FORM_BT_S_DISP:
    case VS_SH2_FORM_BF_S_DISP:
    case VS_SH2_FORM_BRAF_RM:
    case VS_SH2_FORM_BSRF_RM:
    case VS_SH2_FORM_JMP_AT_RM:
        return rules != VS_SH2_RULES_PROFILE6;
    case VS_SH2_FORM_RTE:
        return rules != VS_SH2_RULES_PROFILE6;
    default:
        return 0;
    }
}

static int sh2_is_interrupt_inhibit_form(vs_sh2_form form)
{
    switch (form) {
    case VS_SH2_FORM_BT_S_DISP:
    case VS_SH2_FORM_BF_S_DISP:
    case VS_SH2_FORM_LDC_RM_SR:
    case VS_SH2_FORM_LDC_RM_GBR:
    case VS_SH2_FORM_LDC_RM_VBR:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_SR:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_GBR:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_VBR:
    case VS_SH2_FORM_STC_SR_RN:
    case VS_SH2_FORM_STC_GBR_RN:
    case VS_SH2_FORM_STC_VBR_RN:
    case VS_SH2_FORM_STC_L_SR_AT_DEC_RN:
    case VS_SH2_FORM_STC_L_GBR_AT_DEC_RN:
    case VS_SH2_FORM_STC_L_VBR_AT_DEC_RN:
    case VS_SH2_FORM_LDS_RM_MACH:
    case VS_SH2_FORM_LDS_RM_MACL:
    case VS_SH2_FORM_LDS_RM_PR:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_MACH:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_MACL:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_PR:
    case VS_SH2_FORM_STS_MACH_RN:
    case VS_SH2_FORM_STS_MACL_RN:
    case VS_SH2_FORM_STS_PR_RN:
    case VS_SH2_FORM_STS_L_MACH_AT_DEC_RN:
    case VS_SH2_FORM_STS_L_MACL_AT_DEC_RN:
    case VS_SH2_FORM_STS_L_PR_AT_DEC_RN:
        return 1;
    default:
        return 0;
    }
}

static void sh2_latch_delayed_branch(vs_cpu *cpu, uint32_t next_pc, uint32_t target,
                                     int inhibit_interrupts)
{
    cpu->delay_target = target;
    cpu->delay_pending = UINT32_C(1);
    cpu->interrupt_inhibit_next = inhibit_interrupts ? UINT32_C(1) : UINT32_C(0);
    cpu->pc = next_pc;
}

static uint32_t sh2_pc_relative_base(uint32_t pc, uint32_t latched_target,
                                    int in_delay_slot)
{
    return in_delay_slot ? latched_target + UINT32_C(2) : pc + UINT32_C(4);
}

static int sh2_enter_exception(vs_instance *instance, vs_cpu *cpu,
                               uint32_t saved_pc, uint32_t source_pc,
                               uint16_t source_opcode, uint32_t source_opcode_valid,
                               uint32_t vector_address)
{
    uint32_t handler = 0U;
    uint32_t fault_address = 0U;
    vs_guest_fault_kind fault_kind = VS_GUEST_FAULT_NONE;

    if (!vs_core_exception_frame(instance, cpu->registers[15], saved_pc, cpu->sr,
                                 vector_address, &handler, &fault_kind, &fault_address)) {
        vs_core_record_fault(instance, fault_kind, source_pc, source_opcode,
                             source_opcode_valid, fault_address, 1U);
        return 0;
    }
    cpu->registers[15] -= UINT32_C(8);
    cpu->pc = handler;
    cpu->delay_pending = UINT32_C(0);
    cpu->delay_target = UINT32_C(0);
    cpu->interrupt_inhibit_next = UINT32_C(0);
    return 1;
}

/* Route one of the four data/fetch alignment/range faults to the vector-9
 * address-error handler on profiles 10 and 11 (D-01). Returns 0 when the profile
 * gate is closed, so the caller records its typed terminal fault. Returns 1 when
 * the fault is handled: either the entry succeeded and the address-error S=1/T=0
 * transform was applied, or the entry was refused and sh2_enter_exception has
 * already recorded exactly one typed fault, so the caller must not record a
 * second (D-02). This helper is the only new S=1/T=0 writer and leaves IMASK
 * untouched (D-03). */
static int sh2_try_address_error(vs_instance *instance, vs_cpu *cpu, uint32_t saved_pc,
                                 uint32_t source_pc, uint16_t source_opcode,
                                 uint32_t source_opcode_valid)
{
    if (!vs_core_address_error_routing(instance)) return 0;
    if (!sh2_enter_exception(instance, cpu, saved_pc, source_pc, source_opcode,
                             source_opcode_valid, cpu->vbr + UINT32_C(0x24))) {
        return 1;
    }
    cpu->sr = (cpu->sr | VS_SH2_SR_S) & ~VS_SH2_SR_T;
    return 1;
}

/* Shared entry body. allow_waiting = 0 keeps the test-injected seam's refusal
 * of a waiting CPU; allow_waiting = 1 is the profile-6 SLEEP wake path. All
 * other checks, the stacked frame and the SR write are identical. */
static vs_sh2_interrupt_result sh2_enter_interrupt_common(vs_instance *instance, vs_cpu *cpu,
                                                          uint32_t source_level,
                                                          uint32_t vector_number,
                                                          int allow_waiting)
{
    const uint32_t vector_address = cpu == NULL ? UINT32_C(0) :
        cpu->vbr + vector_number * UINT32_C(4);

    if (instance == NULL || cpu == NULL || vector_number > UINT32_C(255) ||
        (!allow_waiting && cpu->waiting_for_interrupt != 0U) ||
        !vs_core_interrupt_request_eligible(instance, cpu, source_level)) {
        return VS_SH2_INTERRUPT_REFUSED;
    }
    if (!sh2_enter_exception(instance, cpu, cpu->pc, cpu->pc, UINT16_C(0), UINT32_C(0),
                             vector_address)) {
        return VS_SH2_INTERRUPT_FAULT;
    }
    cpu->sr = (cpu->sr & VS_SH2_SR_WRITABLE & ~VS_SH2_SR_I) |
              ((source_level << 4U) & VS_SH2_SR_I);
    cpu->interrupt_inhibit_next = UINT32_C(0);
    return VS_SH2_INTERRUPT_ENTERED;
}

vs_sh2_interrupt_result vs_sh2_enter_interrupt(vs_instance *instance, vs_cpu *cpu,
                                               uint32_t source_level, uint32_t vector_number)
{
    return sh2_enter_interrupt_common(instance, cpu, source_level, vector_number, 0);
}

/* Profile-6 SLEEP wake: the same entry, but a waiting CPU may accept. The sleep
 * state is cleared only on a successful entry, so a faulted or refused wake
 * keeps both the waiting flag and the pending event. */
vs_sh2_interrupt_result vs_sh2_wake_interrupt(vs_instance *instance, vs_cpu *cpu,
                                              uint32_t source_level, uint32_t vector_number)
{
    const vs_sh2_interrupt_result result =
        sh2_enter_interrupt_common(instance, cpu, source_level, vector_number, 1);
    if (result == VS_SH2_INTERRUPT_ENTERED && cpu != NULL) {
        cpu->waiting_for_interrupt = UINT32_C(0);
    }
    return result;
}

/* One decoder is shared by all profiles and CPU contexts. New non-control forms
 * are gated to the explicit profile-6 rule; every faulting operand is checked
 * before commit. */
void vs_sh2_step(vs_instance *instance, vs_cpu *cpu)
{
    uint32_t pc = cpu->pc;
    uint32_t n;
    uint32_t m;
    uint32_t base = 0;
    uint32_t address = 0;
    uint32_t value = 0;
    uint32_t next_pc = pc + UINT32_C(2);
    uint32_t latched_target = cpu->delay_target;
    uint16_t opcode;
    vs_sh2_insn insn;
    size_t width;
    const vs_sh2_rules rules = vs_core_rules(instance);
    int direct_load = rules == VS_SH2_RULES_DIRECT || rules == VS_SH2_RULES_PROFILE6;
    int in_delay_slot = direct_load && cpu->delay_pending != 0U;

    if (pc & UINT32_C(1)) {
        /* A delay-slot PC is always even: sh2_latch_delayed_branch adds 2 to an
         * even PC, so this site is unreachable in a delay slot today. The ternary
         * mirrors the other three divert sites and keeps the saved-PC rule uniform
         * if a future latching form ever allowed an odd delay-slot PC. */
        if (sh2_try_address_error(instance, cpu, in_delay_slot ? latched_target : pc, pc,
                                  UINT16_C(0), UINT32_C(0))) return;
        vs_core_record_fault(instance, VS_GUEST_FAULT_FETCH_ALIGNMENT, pc, 0, 0, 0, 0);
        return;
    }
    /* Only the direct-load profile fetches through the admitted WorkRAM-H bus.
     * The diagnostic profiles retain their original low-image fetch window. */
    if (!vs_core_fetch16(instance, pc, &opcode)) {
        if (sh2_try_address_error(instance, cpu, in_delay_slot ? latched_target : pc, pc,
                                  UINT16_C(0), UINT32_C(0))) return;
        vs_core_record_fault(instance, VS_GUEST_FAULT_FETCH_RANGE, pc, 0, 0, pc, 1);
        return;
    }
    insn = vs_sh2_decode(opcode);
    n = insn.n;
    m = insn.m;

    if (rules == VS_SH2_RULES_PROFILE6 && in_delay_slot &&
        (insn.form == VS_SH2_FORM_INVALID || sh2_is_direct_control(insn.form) ||
         insn.form == VS_SH2_FORM_TRAPA_IMM)) {
        const uint32_t vector = cpu->vbr + UINT32_C(0x18);
        (void)sh2_enter_exception(instance, cpu, latched_target, pc, opcode, 1U, vector);
        return;
    }
    if (rules == VS_SH2_RULES_PROFILE6 && !in_delay_slot &&
        insn.form == VS_SH2_FORM_INVALID) {
        const uint32_t vector = cpu->vbr + UINT32_C(0x10);
        (void)sh2_enter_exception(instance, cpu, pc, pc, opcode, 1U, vector);
        return;
    }
    if (in_delay_slot && sh2_is_direct_control(insn.form)) {
        vs_core_record_fault(instance, VS_GUEST_FAULT_ILLEGAL_DELAY_SLOT, pc, opcode, 1, 0, 0);
        return;
    }
    if ((direct_load && sh2_is_unsupported_control(insn.form, rules)) ||
        (in_delay_slot && rules != VS_SH2_RULES_PROFILE6 &&
         (insn.form == VS_SH2_FORM_MOV_W_AT_DISP_PC_RN ||
          insn.form == VS_SH2_FORM_MOV_L_AT_DISP_PC_RN ||
          insn.form == VS_SH2_FORM_SLEEP))) {
        vs_core_record_fault(instance, VS_GUEST_FAULT_UNSUPPORTED_INSTRUCTION, pc, opcode, 1, 0, 0);
        return;
    }
    if (!sh2_form_enabled(insn.form, rules)) {
        vs_core_record_fault(instance, VS_GUEST_FAULT_UNKNOWN_OPCODE, pc, opcode, 1, 0, 0);
        return;
    }

    switch (insn.form) {
    case VS_SH2_FORM_TRAPA_IMM:
        if (rules == VS_SH2_RULES_PROFILE6) {
            const uint32_t vector = cpu->vbr + (uint32_t)insn.imm * UINT32_C(4);
            (void)sh2_enter_exception(instance, cpu, next_pc, pc, opcode, 1U, vector);
            return;
        }
        break;
    case VS_SH2_FORM_MOV_IMM_RN:
        cpu->registers[n] = (uint32_t)insn.imm;
        break;
    case VS_SH2_FORM_MOV_RM_RN:
        cpu->registers[n] = cpu->registers[m];
        break;
    case VS_SH2_FORM_ADD_IMM_RN:
        cpu->registers[n] += (uint32_t)insn.imm;
        break;
    case VS_SH2_FORM_ADD_RM_RN:
        cpu->registers[n] += cpu->registers[m];
        break;
    case VS_SH2_FORM_MOVT_RN:
        cpu->registers[n] = sh2_t(cpu);
        break;
    case VS_SH2_FORM_SWAP_B_RM_RN: {
        const uint32_t source = cpu->registers[m];
        cpu->registers[n] = (source & UINT32_C(0xffff0000)) |
                            ((source & UINT32_C(0x000000ff)) << 8) |
                            ((source & UINT32_C(0x0000ff00)) >> 8);
        break;
    }
    case VS_SH2_FORM_SWAP_W_RM_RN: {
        const uint32_t source = cpu->registers[m];
        cpu->registers[n] = (source << 16) | (source >> 16);
        break;
    }
    case VS_SH2_FORM_XTRCT_RM_RN: {
        const uint32_t source = cpu->registers[m];
        const uint32_t destination = cpu->registers[n];
        cpu->registers[n] = (source << 16) | (destination >> 16);
        break;
    }
    case VS_SH2_FORM_LDC_RM_SR:
    case VS_SH2_FORM_LDC_RM_GBR:
    case VS_SH2_FORM_LDC_RM_VBR:
    case VS_SH2_FORM_LDS_RM_MACH:
    case VS_SH2_FORM_LDS_RM_MACL:
    case VS_SH2_FORM_LDS_RM_PR:
        sh2_write_special(cpu, sh2_special_for_form(insn.form), cpu->registers[n]);
        break;
    case VS_SH2_FORM_STC_SR_RN:
    case VS_SH2_FORM_STC_GBR_RN:
    case VS_SH2_FORM_STC_VBR_RN:
    case VS_SH2_FORM_STS_MACH_RN:
    case VS_SH2_FORM_STS_MACL_RN:
    case VS_SH2_FORM_STS_PR_RN:
        cpu->registers[n] = sh2_read_special(cpu, sh2_special_for_form(insn.form));
        break;
    case VS_SH2_FORM_CLRT:
        sh2_set_t(cpu, 0);
        break;
    case VS_SH2_FORM_SETT:
        sh2_set_t(cpu, 1);
        break;
    case VS_SH2_FORM_CLRMAC:
        cpu->mach = UINT32_C(0);
        cpu->macl = UINT32_C(0);
        break;
    case VS_SH2_FORM_MUL_L_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        cpu->macl = left * right;
        break;
    }
    case VS_SH2_FORM_MULS_W_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        const int64_t product = sh2_signed_bits16(left) * sh2_signed_bits16(right);
        cpu->macl = (uint32_t)product;
        break;
    }
    case VS_SH2_FORM_MULU_W_RM_RN: {
        const uint32_t left = cpu->registers[n] & UINT32_C(0x0000ffff);
        const uint32_t right = cpu->registers[m] & UINT32_C(0x0000ffff);
        cpu->macl = left * right;
        break;
    }
    case VS_SH2_FORM_DMULS_L_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        const int64_t product = sh2_signed_bits32(left) * sh2_signed_bits32(right);
        const uint64_t product_bits = (uint64_t)product;
        cpu->mach = (uint32_t)(product_bits >> 32);
        cpu->macl = (uint32_t)product_bits;
        break;
    }
    case VS_SH2_FORM_DMULU_L_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        const uint64_t product = (uint64_t)left * (uint64_t)right;
        cpu->mach = (uint32_t)(product >> 32);
        cpu->macl = (uint32_t)product;
        break;
    }
    case VS_SH2_FORM_DIV0U: {
        const uint32_t preserved = cpu->sr & VS_SH2_SR_WRITABLE &
                                   ~(VS_SH2_SR_M | VS_SH2_SR_Q | VS_SH2_SR_T);
        cpu->sr = preserved;
        break;
    }
    case VS_SH2_FORM_DIV0S_RM_RN: {
        const uint32_t old_rn = cpu->registers[n];
        const uint32_t old_rm = cpu->registers[m];
        const uint32_t q = old_rn >> 31U;
        const uint32_t status_m = old_rm >> 31U;
        const uint32_t t = q ^ status_m;
        const uint32_t preserved = cpu->sr & VS_SH2_SR_WRITABLE &
                                   ~(VS_SH2_SR_M | VS_SH2_SR_Q | VS_SH2_SR_T);

        cpu->sr = preserved | (status_m != 0U ? VS_SH2_SR_M : UINT32_C(0)) |
                  (q != 0U ? VS_SH2_SR_Q : UINT32_C(0)) |
                  (t != 0U ? VS_SH2_SR_T : UINT32_C(0));
        break;
    }
    case VS_SH2_FORM_DIV1_RM_RN: {
        const uint32_t old_rn = cpu->registers[n];
        const uint32_t old_rm = cpu->registers[m];
        const uint32_t old_sr = cpu->sr;
        const uint32_t old_t = (old_sr & VS_SH2_SR_T) != 0U ? UINT32_C(1) : UINT32_C(0);
        const uint32_t old_q = (old_sr & VS_SH2_SR_Q) != 0U ? UINT32_C(1) : UINT32_C(0);
        const uint32_t status_m = (old_sr & VS_SH2_SR_M) != 0U ? UINT32_C(1) : UINT32_C(0);
        uint32_t q;
        const uint32_t result = sh2_div1_step(old_rn, old_rm, old_t, old_q, status_m, &q);
        const uint32_t t = q == status_m ? UINT32_C(1) : UINT32_C(0);
        const uint32_t preserved = old_sr & VS_SH2_SR_WRITABLE &
                                   ~(VS_SH2_SR_M | VS_SH2_SR_Q | VS_SH2_SR_T);

        cpu->registers[n] = result;
        cpu->sr = preserved | (status_m != 0U ? VS_SH2_SR_M : UINT32_C(0)) |
                  (q != 0U ? VS_SH2_SR_Q : UINT32_C(0)) |
                  (t != 0U ? VS_SH2_SR_T : UINT32_C(0));
        break;
    }
    case VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC:
    case VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC: {
        const uint32_t old_rn = cpu->registers[n];
        const uint32_t old_rm = cpu->registers[m];
        const uint32_t old_sr = cpu->sr;
        const uint32_t old_mach = cpu->mach;
        const uint32_t old_macl = cpu->macl;
        const int is_word = insn.form == VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC;
        const uint32_t access_width = is_word ? UINT32_C(2) : UINT32_C(4);
        const uint32_t first_address = old_rn;
        const uint32_t second_address = n == m ? old_rn + access_width : old_rm;
        uint32_t first_value;
        uint32_t second_value;
        uint32_t new_mach = old_mach;
        uint32_t new_macl = old_macl;
        int64_t product;

        address = first_address;
        width = (size_t)access_width;
        if (address & (access_width - UINT32_C(1))) goto alignment_fault;
        if (!vs_core_read(instance, address, width, &value)) goto range_fault;
        first_value = value;

        address = second_address;
        if (address & (access_width - UINT32_C(1))) goto alignment_fault;
        if (!vs_core_read(instance, address, width, &value)) goto range_fault;
        second_value = value;

        product = is_word ?
                  sh2_signed_bits16(first_value) * sh2_signed_bits16(second_value) :
                  sh2_signed_bits32(first_value) * sh2_signed_bits32(second_value);

        if ((old_sr & VS_SH2_SR_S) == 0U) {
            const uint64_t accumulator = ((uint64_t)old_mach << 32) | (uint64_t)old_macl;
            const uint64_t result = accumulator + (uint64_t)product;
            new_mach = (uint32_t)(result >> 32);
            new_macl = (uint32_t)result;
        } else if (is_word) {
            int64_t result = sh2_signed_bits32(old_macl) + product;
            if (result > INT64_C(2147483647)) result = INT64_C(2147483647);
            if (result < -INT64_C(2147483648)) result = -INT64_C(2147483648);
            new_macl = (uint32_t)result;
        } else {
            const uint64_t accumulator_bits = ((uint64_t)old_mach << 32) | (uint64_t)old_macl;
            int64_t result = sh2_signed_bits48(accumulator_bits) + product;
            if (result > INT64_C(140737488355327)) result = INT64_C(140737488355327);
            if (result < -INT64_C(140737488355328)) result = -INT64_C(140737488355328);
            new_mach = (uint32_t)((uint64_t)result >> 32);
            new_macl = (uint32_t)result;
        }

        cpu->mach = new_mach;
        cpu->macl = new_macl;
        if (n == m) {
            cpu->registers[n] = old_rn + access_width * UINT32_C(2);
        } else {
            cpu->registers[n] = old_rn + access_width;
            cpu->registers[m] = old_rm + access_width;
        }
        break;
    }
    case VS_SH2_FORM_CMP_EQ_RM_RN:
        sh2_set_t(cpu, cpu->registers[n] == cpu->registers[m]);
        break;
    case VS_SH2_FORM_CMP_GE_RM_RN:
        sh2_set_t(cpu, sh2_signed_ge_u32(cpu->registers[n], cpu->registers[m]));
        break;
    case VS_SH2_FORM_ADDC_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        const uint32_t carry_in = sh2_t(cpu);
        const uint64_t sum = (uint64_t)left + (uint64_t)right + (uint64_t)carry_in;
        cpu->registers[n] = (uint32_t)sum;
        sh2_set_t(cpu, (sum >> 32) != 0U);
        break;
    }
    case VS_SH2_FORM_ADDV_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        const uint32_t result = left + right;
        const int overflow = ((left ^ right) & UINT32_C(0x80000000)) == 0U &&
                             ((left ^ result) & UINT32_C(0x80000000)) != 0U;
        cpu->registers[n] = result;
        sh2_set_t(cpu, overflow);
        break;
    }
    case VS_SH2_FORM_SUB_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        cpu->registers[n] = left - right;
        break;
    }
    case VS_SH2_FORM_SUBC_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        const uint32_t borrow_in = sh2_t(cpu);
        const uint64_t subtrahend = (uint64_t)right + (uint64_t)borrow_in;
        cpu->registers[n] = left - right - borrow_in;
        sh2_set_t(cpu, (uint64_t)left < subtrahend);
        break;
    }
    case VS_SH2_FORM_SUBV_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        const uint32_t result = left - right;
        const int overflow = ((left ^ right) & UINT32_C(0x80000000)) != 0U &&
                             ((left ^ result) & UINT32_C(0x80000000)) != 0U;
        cpu->registers[n] = result;
        sh2_set_t(cpu, overflow);
        break;
    }
    case VS_SH2_FORM_NEG_RM_RN: {
        const uint32_t source = cpu->registers[m];
        cpu->registers[n] = UINT32_C(0) - source;
        break;
    }
    case VS_SH2_FORM_NEGC_RM_RN: {
        const uint32_t source = cpu->registers[m];
        const uint32_t borrow_in = sh2_t(cpu);
        const uint64_t subtrahend = (uint64_t)source + (uint64_t)borrow_in;
        cpu->registers[n] = UINT32_C(0) - source - borrow_in;
        sh2_set_t(cpu, subtrahend != 0U);
        break;
    }
    case VS_SH2_FORM_DT_RN: {
        const uint32_t result = cpu->registers[n] - UINT32_C(1);
        cpu->registers[n] = result;
        sh2_set_t(cpu, result == 0U);
        break;
    }
    case VS_SH2_FORM_CMP_EQ_IMM_R0:
        sh2_set_t(cpu, cpu->registers[0] == (uint32_t)insn.imm);
        break;
    case VS_SH2_FORM_CMP_HS_RM_RN:
        sh2_set_t(cpu, cpu->registers[n] >= cpu->registers[m]);
        break;
    case VS_SH2_FORM_CMP_HI_RM_RN:
        sh2_set_t(cpu, cpu->registers[n] > cpu->registers[m]);
        break;
    case VS_SH2_FORM_CMP_GT_RM_RN:
        sh2_set_t(cpu, (cpu->registers[n] ^ UINT32_C(0x80000000)) >
                       (cpu->registers[m] ^ UINT32_C(0x80000000)));
        break;
    case VS_SH2_FORM_CMP_PZ_RN:
        sh2_set_t(cpu, (cpu->registers[n] & UINT32_C(0x80000000)) == 0U);
        break;
    case VS_SH2_FORM_CMP_PL_RN:
        sh2_set_t(cpu, cpu->registers[n] != 0U &&
                       (cpu->registers[n] & UINT32_C(0x80000000)) == 0U);
        break;
    case VS_SH2_FORM_CMP_STR_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        int matched = 0;
        for (uint32_t shift = 24U;; shift -= 8U) {
            if (((left >> shift) & UINT32_C(0xff)) ==
                ((right >> shift) & UINT32_C(0xff))) {
                matched = 1;
                break;
            }
            if (shift == 0U) break;
        }
        sh2_set_t(cpu, matched);
        break;
    }
    case VS_SH2_FORM_TST_IMM_R0:
        /* Renesas SH-2 6.1.70: zero-extended imm8; R0 is preserved. */
        sh2_set_t(cpu, (cpu->registers[0] & (uint32_t)insn.imm) == 0U);
        break;
    case VS_SH2_FORM_EXTS_B_RM_RN: {
        uint32_t result = cpu->registers[m] & UINT32_C(0xff);
        if ((result & UINT32_C(0x80)) != 0U) result |= UINT32_C(0xffffff00);
        cpu->registers[n] = result;
        break;
    }
    case VS_SH2_FORM_EXTS_W_RM_RN: {
        uint32_t result = cpu->registers[m] & UINT32_C(0xffff);
        if ((result & UINT32_C(0x8000)) != 0U) result |= UINT32_C(0xffff0000);
        cpu->registers[n] = result;
        break;
    }
    case VS_SH2_FORM_EXTU_B_RM_RN:
        cpu->registers[n] = cpu->registers[m] & UINT32_C(0xff);
        break;
    case VS_SH2_FORM_EXTU_W_RM_RN:
        cpu->registers[n] = cpu->registers[m] & UINT32_C(0xffff);
        break;
    case VS_SH2_FORM_AND_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        cpu->registers[n] = left & right;
        break;
    }
    case VS_SH2_FORM_AND_IMM_R0:
        cpu->registers[0] &= (uint32_t)insn.imm;
        break;
    case VS_SH2_FORM_OR_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        cpu->registers[n] = left | right;
        break;
    }
    case VS_SH2_FORM_OR_IMM_R0:
        cpu->registers[0] |= (uint32_t)insn.imm;
        break;
    case VS_SH2_FORM_XOR_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        cpu->registers[n] = left ^ right;
        break;
    }
    case VS_SH2_FORM_XOR_IMM_R0:
        cpu->registers[0] ^= (uint32_t)insn.imm;
        break;
    case VS_SH2_FORM_NOT_RM_RN:
        cpu->registers[n] = ~cpu->registers[m];
        break;
    case VS_SH2_FORM_TST_RM_RN: {
        const uint32_t left = cpu->registers[n];
        const uint32_t right = cpu->registers[m];
        sh2_set_t(cpu, (left & right) == 0U);
        break;
    }
    case VS_SH2_FORM_AND_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_OR_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_XOR_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_TST_B_IMM_AT_R0_GBR: {
        const uint32_t old_gbr = cpu->gbr;
        const uint32_t old_r0 = cpu->registers[0];
        const uint32_t immediate = (uint32_t)insn.imm & UINT32_C(0xff);
        uint32_t updated;

        address = old_gbr + old_r0;
        width = 1U;
        if (!vs_core_read(instance, address, width, &value)) goto range_fault;
        if (insn.form == VS_SH2_FORM_TST_B_IMM_AT_R0_GBR) {
            sh2_set_t(cpu, (value & immediate) == 0U);
            break;
        }
        if (insn.form == VS_SH2_FORM_AND_B_IMM_AT_R0_GBR) updated = value & immediate;
        else if (insn.form == VS_SH2_FORM_OR_B_IMM_AT_R0_GBR) updated = value | immediate;
        else updated = value ^ immediate;
        if (!vs_core_write(instance, address, width, updated)) goto range_fault;
        break;
    }
    case VS_SH2_FORM_TAS_B_AT_RN: {
        const uint32_t old_base = cpu->registers[n];
        uint32_t new_t;

        address = old_base;
        width = 1U;
        if (!vs_core_read(instance, address, width, &value)) goto range_fault;
        new_t = value == 0U ? UINT32_C(1) : UINT32_C(0);
        if (!vs_core_write(instance, address, width, value | UINT32_C(0x80))) goto range_fault;
        sh2_set_t(cpu, new_t != 0U);
        break;
    }
    case VS_SH2_FORM_SHAL_RN:
    case VS_SH2_FORM_SHLL_RN: {
        const uint32_t value = cpu->registers[n];
        cpu->registers[n] = value << 1U;
        sh2_set_t(cpu, (value & UINT32_C(0x80000000)) != 0U);
        break;
    }
    case VS_SH2_FORM_SHAR_RN: {
        const uint32_t value = cpu->registers[n];
        cpu->registers[n] = (value >> 1U) | (value & UINT32_C(0x80000000));
        sh2_set_t(cpu, (value & UINT32_C(1)) != 0U);
        break;
    }
    case VS_SH2_FORM_SHLR_RN: {
        const uint32_t value = cpu->registers[n];
        cpu->registers[n] = value >> 1U;
        sh2_set_t(cpu, (value & UINT32_C(1)) != 0U);
        break;
    }
    case VS_SH2_FORM_ROTL_RN: {
        const uint32_t value = cpu->registers[n];
        cpu->registers[n] = (value << 1U) | (value >> 31U);
        sh2_set_t(cpu, (value & UINT32_C(0x80000000)) != 0U);
        break;
    }
    case VS_SH2_FORM_ROTR_RN: {
        const uint32_t value = cpu->registers[n];
        cpu->registers[n] = (value >> 1U) | (value << 31U);
        sh2_set_t(cpu, (value & UINT32_C(1)) != 0U);
        break;
    }
    case VS_SH2_FORM_ROTCL_RN: {
        const uint32_t value = cpu->registers[n];
        const uint32_t carry_in = sh2_t(cpu);
        cpu->registers[n] = (value << 1U) | carry_in;
        sh2_set_t(cpu, (value & UINT32_C(0x80000000)) != 0U);
        break;
    }
    case VS_SH2_FORM_ROTCR_RN: {
        const uint32_t value = cpu->registers[n];
        const uint32_t carry_in = sh2_t(cpu);
        cpu->registers[n] = (value >> 1U) | (carry_in << 31U);
        sh2_set_t(cpu, (value & UINT32_C(1)) != 0U);
        break;
    }
    case VS_SH2_FORM_SHLL2_RN:
    case VS_SH2_FORM_SHLL8_RN:
    case VS_SH2_FORM_SHLL16_RN: {
        const uint32_t shift = insn.form == VS_SH2_FORM_SHLL2_RN ? 2U :
                               (insn.form == VS_SH2_FORM_SHLL8_RN ? 8U : 16U);
        cpu->registers[n] <<= shift;
        break;
    }
    case VS_SH2_FORM_SHLR2_RN:
    case VS_SH2_FORM_SHLR8_RN:
    case VS_SH2_FORM_SHLR16_RN: {
        const uint32_t shift = insn.form == VS_SH2_FORM_SHLR2_RN ? 2U :
                               (insn.form == VS_SH2_FORM_SHLR8_RN ? 8U : 16U);
        cpu->registers[n] >>= shift;
        break;
    }
    case VS_SH2_FORM_BT_DISP:
    case VS_SH2_FORM_BF_DISP: {
        const int take = insn.form == VS_SH2_FORM_BF_DISP ? sh2_t(cpu) == 0U : sh2_t(cpu) != 0U;
        if (take) next_pc = pc + UINT32_C(4) + (uint32_t)insn.disp * UINT32_C(2);
        break;
    }
    case VS_SH2_FORM_BT_S_DISP:
    case VS_SH2_FORM_BF_S_DISP: {
        const int take = insn.form == VS_SH2_FORM_BF_S_DISP ?
                             sh2_t(cpu) == 0U : sh2_t(cpu) != 0U;
        if (take) {
            const uint32_t target = pc + UINT32_C(4) +
                                    (uint32_t)insn.disp * UINT32_C(2);
            sh2_latch_delayed_branch(cpu, next_pc, target,
                                     rules == VS_SH2_RULES_PROFILE6);
            return;
        }
        break;
    }
    case VS_SH2_FORM_BRA_DISP:
    case VS_SH2_FORM_BSR_DISP: {
        const uint32_t target = pc + UINT32_C(4) + (uint32_t)insn.disp * UINT32_C(2);
        if (insn.form == VS_SH2_FORM_BSR_DISP) cpu->pr = pc + UINT32_C(4);
        sh2_latch_delayed_branch(cpu, next_pc, target, rules == VS_SH2_RULES_PROFILE6);
        return;
    }
    case VS_SH2_FORM_JSR_AT_RM:
        latched_target = cpu->registers[n];
        cpu->pr = pc + UINT32_C(4);
        sh2_latch_delayed_branch(cpu, next_pc, latched_target,
                                 rules == VS_SH2_RULES_PROFILE6);
        return;
    case VS_SH2_FORM_BRAF_RM:
    case VS_SH2_FORM_BSRF_RM: {
        const uint32_t target = pc + UINT32_C(4) + cpu->registers[n];
        if (insn.form == VS_SH2_FORM_BSRF_RM) cpu->pr = pc + UINT32_C(4);
        sh2_latch_delayed_branch(cpu, next_pc, target, rules == VS_SH2_RULES_PROFILE6);
        return;
    }
    case VS_SH2_FORM_JMP_AT_RM:
        sh2_latch_delayed_branch(cpu, next_pc, cpu->registers[n],
                                 rules == VS_SH2_RULES_PROFILE6);
        return;
    case VS_SH2_FORM_RTS:
        sh2_latch_delayed_branch(cpu, next_pc, cpu->pr, rules == VS_SH2_RULES_PROFILE6);
        return;
    case VS_SH2_FORM_RTE: {
        const uint32_t old_stack = cpu->registers[15];
        uint32_t restored_pc;
        uint32_t restored_sr;

        address = old_stack;
        if (address & UINT32_C(3)) goto alignment_fault;
        if (!vs_core_read(instance, address, 4U, &restored_pc)) goto range_fault;
        address = old_stack + UINT32_C(4);
        if (address & UINT32_C(3)) goto alignment_fault;
        if (!vs_core_read(instance, address, 4U, &restored_sr)) goto range_fault;

        cpu->registers[15] = old_stack + UINT32_C(8);
        cpu->sr = restored_sr & VS_SH2_SR_WRITABLE;
        sh2_latch_delayed_branch(cpu, next_pc, restored_pc,
                                 rules == VS_SH2_RULES_PROFILE6);
        return;
    }
    case VS_SH2_FORM_MOV_B_RM_AT_RN:
    case VS_SH2_FORM_MOV_W_RM_AT_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_RN:
        width = insn.form == VS_SH2_FORM_MOV_B_RM_AT_RN ? 1U :
                (insn.form == VS_SH2_FORM_MOV_W_RM_AT_RN ? 2U : 4U);
        address = cpu->registers[n];
        if (address & (uint32_t)(width - 1U)) goto alignment_fault;
        if (!vs_core_write(instance, address, width, cpu->registers[m])) goto range_fault;
        break;
    case VS_SH2_FORM_MOV_B_RM_AT_DEC_RN:
    case VS_SH2_FORM_MOV_W_RM_AT_DEC_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_DEC_RN: {
        const uint32_t old_base = cpu->registers[n];
        const uint32_t old_source = cpu->registers[m];
        width = insn.form == VS_SH2_FORM_MOV_B_RM_AT_DEC_RN ? 1U :
                (insn.form == VS_SH2_FORM_MOV_W_RM_AT_DEC_RN ? 2U : 4U);
        address = old_base - (uint32_t)width;
        if (address & (uint32_t)(width - 1U)) goto alignment_fault;
        if (!vs_core_write(instance, address, width, old_source)) goto range_fault;
        cpu->registers[n] = address;
        break;
    }
    case VS_SH2_FORM_MOV_B_AT_RM_INC_RN:
    case VS_SH2_FORM_MOV_W_AT_RM_INC_RN:
    case VS_SH2_FORM_MOV_L_AT_RM_INC_RN: {
        const uint32_t old_base = cpu->registers[m];
        address = old_base;
        width = insn.form == VS_SH2_FORM_MOV_B_AT_RM_INC_RN ? 1U :
                (insn.form == VS_SH2_FORM_MOV_W_AT_RM_INC_RN ? 2U : 4U);
        if (address & (uint32_t)(width - 1U)) goto alignment_fault;
        if (!vs_core_read(instance, address, width, &value)) goto range_fault;
        if (width == 1U) value = sh2_sign_extend_imm8((uint8_t)value);
        else if (width == 2U && (value & UINT32_C(0x8000)) != 0U)
            value |= UINT32_C(0xffff0000);
        if (n != m) cpu->registers[m] = old_base + (uint32_t)width;
        cpu->registers[n] = value;
        break;
    }
    case VS_SH2_FORM_LDC_L_AT_RM_INC_SR:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_GBR:
    case VS_SH2_FORM_LDC_L_AT_RM_INC_VBR:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_MACH:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_MACL:
    case VS_SH2_FORM_LDS_L_AT_RM_INC_PR:
        base = cpu->registers[n];
        address = base;
        width = 4U;
        if (address & UINT32_C(3)) goto alignment_fault;
        if (!vs_core_read(instance, address, width, &value)) goto range_fault;
        cpu->registers[n] = base + UINT32_C(4);
        sh2_write_special(cpu, sh2_special_for_form(insn.form), value);
        break;
    case VS_SH2_FORM_STC_L_SR_AT_DEC_RN:
    case VS_SH2_FORM_STC_L_GBR_AT_DEC_RN:
    case VS_SH2_FORM_STC_L_VBR_AT_DEC_RN:
    case VS_SH2_FORM_STS_L_MACH_AT_DEC_RN:
    case VS_SH2_FORM_STS_L_MACL_AT_DEC_RN:
    case VS_SH2_FORM_STS_L_PR_AT_DEC_RN:
        base = cpu->registers[n];
        address = base - UINT32_C(4);
        width = 4U;
        if (address & UINT32_C(3)) goto alignment_fault;
        value = sh2_read_special(cpu, sh2_special_for_form(insn.form));
        if (!vs_core_write(instance, address, width, value)) goto range_fault;
        cpu->registers[n] = base - UINT32_C(4);
        break;
    case VS_SH2_FORM_MOV_B_AT_RM_RN:
    case VS_SH2_FORM_MOV_W_AT_RM_RN:
    case VS_SH2_FORM_MOV_L_AT_RM_RN:
    case VS_SH2_FORM_MOV_W_AT_DISP_PC_RN:
    case VS_SH2_FORM_MOV_L_AT_DISP_PC_RN:
        if (insn.form == VS_SH2_FORM_MOV_L_AT_DISP_PC_RN) {
            width = 4U;
            address = (sh2_pc_relative_base(pc, latched_target, in_delay_slot) &
                       ~UINT32_C(3)) + UINT32_C(4) * (uint32_t)insn.disp;
        } else if (insn.form == VS_SH2_FORM_MOV_W_AT_DISP_PC_RN) {
            width = 2U;
            address = sh2_pc_relative_base(pc, latched_target, in_delay_slot) +
                      UINT32_C(2) * (uint32_t)insn.disp;
        } else {
            address = cpu->registers[m];
            width = insn.form == VS_SH2_FORM_MOV_B_AT_RM_RN ? 1U :
                    (insn.form == VS_SH2_FORM_MOV_W_AT_RM_RN ? 2U : 4U);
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
        break;
    case VS_SH2_FORM_MOV_B_R0_AT_DISP_RN:
    case VS_SH2_FORM_MOV_W_R0_AT_DISP_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_DISP_RN:
    case VS_SH2_FORM_MOV_B_AT_DISP_RM_R0:
    case VS_SH2_FORM_MOV_W_AT_DISP_RM_R0:
    case VS_SH2_FORM_MOV_L_AT_DISP_RM_RN:
    case VS_SH2_FORM_MOV_B_RM_AT_R0_RN:
    case VS_SH2_FORM_MOV_W_RM_AT_R0_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_R0_RN:
    case VS_SH2_FORM_MOV_B_AT_R0_RM_RN:
    case VS_SH2_FORM_MOV_W_AT_R0_RM_RN:
    case VS_SH2_FORM_MOV_L_AT_R0_RM_RN:
    case VS_SH2_FORM_MOV_B_R0_AT_DISP_GBR:
    case VS_SH2_FORM_MOV_W_R0_AT_DISP_GBR:
    case VS_SH2_FORM_MOV_L_R0_AT_DISP_GBR:
    case VS_SH2_FORM_MOV_B_AT_DISP_GBR_R0:
    case VS_SH2_FORM_MOV_W_AT_DISP_GBR_R0:
    case VS_SH2_FORM_MOV_L_AT_DISP_GBR_R0: {
        uint32_t base_value = 0;
        uint32_t source_value = 0;
        uint32_t index_value = 0;
        int store = 0;
        int destination = -1;
        int use_gbr = 0;
        int use_index = 0;

        switch (insn.form) {
        case VS_SH2_FORM_MOV_B_R0_AT_DISP_RN:
        case VS_SH2_FORM_MOV_W_R0_AT_DISP_RN:
            width = insn.form == VS_SH2_FORM_MOV_B_R0_AT_DISP_RN ? 1U : 2U;
            base_value = cpu->registers[m];
            source_value = cpu->registers[0];
            store = 1;
            break;
        case VS_SH2_FORM_MOV_L_RM_AT_DISP_RN:
            width = 4U;
            base_value = cpu->registers[n];
            source_value = cpu->registers[m];
            store = 1;
            break;
        case VS_SH2_FORM_MOV_B_AT_DISP_RM_R0:
        case VS_SH2_FORM_MOV_W_AT_DISP_RM_R0:
            width = insn.form == VS_SH2_FORM_MOV_B_AT_DISP_RM_R0 ? 1U : 2U;
            base_value = cpu->registers[m];
            destination = 0;
            break;
        case VS_SH2_FORM_MOV_L_AT_DISP_RM_RN:
            width = 4U;
            base_value = cpu->registers[m];
            destination = (int)n;
            break;
        case VS_SH2_FORM_MOV_B_RM_AT_R0_RN:
        case VS_SH2_FORM_MOV_W_RM_AT_R0_RN:
        case VS_SH2_FORM_MOV_L_RM_AT_R0_RN:
            width = insn.form == VS_SH2_FORM_MOV_B_RM_AT_R0_RN ? 1U :
                    (insn.form == VS_SH2_FORM_MOV_W_RM_AT_R0_RN ? 2U : 4U);
            base_value = cpu->registers[n];
            source_value = cpu->registers[m];
            index_value = cpu->registers[0];
            use_index = 1;
            store = 1;
            break;
        case VS_SH2_FORM_MOV_B_AT_R0_RM_RN:
        case VS_SH2_FORM_MOV_W_AT_R0_RM_RN:
        case VS_SH2_FORM_MOV_L_AT_R0_RM_RN:
            width = insn.form == VS_SH2_FORM_MOV_B_AT_R0_RM_RN ? 1U :
                    (insn.form == VS_SH2_FORM_MOV_W_AT_R0_RM_RN ? 2U : 4U);
            base_value = cpu->registers[m];
            index_value = cpu->registers[0];
            destination = (int)n;
            use_index = 1;
            break;
        case VS_SH2_FORM_MOV_B_R0_AT_DISP_GBR:
        case VS_SH2_FORM_MOV_W_R0_AT_DISP_GBR:
        case VS_SH2_FORM_MOV_L_R0_AT_DISP_GBR:
            width = insn.form == VS_SH2_FORM_MOV_B_R0_AT_DISP_GBR ? 1U :
                    (insn.form == VS_SH2_FORM_MOV_W_R0_AT_DISP_GBR ? 2U : 4U);
            base_value = cpu->gbr;
            source_value = cpu->registers[0];
            use_gbr = 1;
            store = 1;
            break;
        case VS_SH2_FORM_MOV_B_AT_DISP_GBR_R0:
        case VS_SH2_FORM_MOV_W_AT_DISP_GBR_R0:
        case VS_SH2_FORM_MOV_L_AT_DISP_GBR_R0:
            width = insn.form == VS_SH2_FORM_MOV_B_AT_DISP_GBR_R0 ? 1U :
                    (insn.form == VS_SH2_FORM_MOV_W_AT_DISP_GBR_R0 ? 2U : 4U);
            base_value = cpu->gbr;
            destination = 0;
            use_gbr = 1;
            break;
        default:
            width = 1U;
            break;
        }

        if (use_index) base_value += index_value;
        if (use_gbr) address = base_value + (uint32_t)insn.disp * (uint32_t)width;
        else if (use_index) address = base_value;
        else address = base_value + (uint32_t)insn.disp * (uint32_t)width;
        if (address & (uint32_t)(width - 1U)) goto alignment_fault;
        if (store) {
            if (!vs_core_write(instance, address, width, source_value)) goto range_fault;
        } else {
            if (!vs_core_read(instance, address, width, &value)) goto range_fault;
            if (width == 1U) value = sh2_sign_extend_imm8((uint8_t)value);
            else if (width == 2U && (value & UINT32_C(0x8000)) != 0U)
                value |= UINT32_C(0xffff0000);
            if (destination >= 0) cpu->registers[(uint32_t)destination] = value;
        }
        break;
    }
    case VS_SH2_FORM_MOVA_AT_DISP_PC_R0: {
        const uint32_t pc_base = sh2_pc_relative_base(pc, latched_target, in_delay_slot);
        cpu->registers[0] = (pc_base & ~UINT32_C(3)) +
                            (uint32_t)insn.disp * UINT32_C(4);
        break;
    }
    case VS_SH2_FORM_SLEEP:
        cpu->waiting_for_interrupt = UINT32_C(1);
        break;
    case VS_SH2_FORM_NOP:
        break;
    default:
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
    cpu->interrupt_inhibit_next = sh2_is_interrupt_inhibit_form(insn.form) ?
                                  UINT32_C(1) : UINT32_C(0);
    return;

alignment_fault:
    if (sh2_try_address_error(instance, cpu, in_delay_slot ? latched_target : pc, pc, opcode, 1U))
        return;
    vs_core_record_fault(instance, VS_GUEST_FAULT_DATA_ALIGNMENT, pc, opcode, 1, address, 1);
    return;
range_fault:
    {
        uint32_t fault_address = 0;
        const vs_guest_fault_kind kind = vs_core_data_fault(instance, &fault_address);
        if (kind != VS_GUEST_FAULT_NONE)
            vs_core_record_fault(instance, kind, pc, opcode, 1, fault_address, 1);
        else if (sh2_try_address_error(instance, cpu, in_delay_slot ? latched_target : pc, pc, opcode, 1U))
            return;
        else
            vs_core_record_fault(instance, VS_GUEST_FAULT_DATA_RANGE, pc, opcode, 1, address, 1);
    }
}
