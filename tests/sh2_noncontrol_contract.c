/* Headless white-box contract for the Phase 21 instruction families. The
 * public profile contract remains separate; this file includes the production
 * translation units once so every checked word exercises the real core path. */
#include "../src/core.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"

#include "fixtures/sh2-noncontrol/vectors.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#define SH2NC_BASE UINT32_C(0x06004000)
#define SH2NC_MEMORY_BASE UINT32_C(0x06000000)

typedef struct {
    uint32_t registers[16];
    uint32_t pc;
    uint32_t sr;
    uint32_t gbr;
    uint32_t vbr;
    uint32_t mach;
    uint32_t macl;
    uint32_t pr;
    uint32_t delay_pending;
    uint32_t delay_target;
    uint32_t waiting_for_interrupt;
} sh2nc_architecture;

typedef struct {
    uint16_t word;
    vs_sh2_form form;
    uint8_t n;
    uint8_t m;
    int32_t imm;
} sh2nc_decode_expectation;

static const sh2nc_decode_expectation sh2nc_alu_decode_expectations[] = {
    {UINT16_C(0x0327), VS_SH2_FORM_MUL_L_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x232f), VS_SH2_FORM_MULS_W_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x232e), VS_SH2_FORM_MULU_W_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x332d), VS_SH2_FORM_DMULS_L_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x3325), VS_SH2_FORM_DMULU_L_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x3335), VS_SH2_FORM_DMULU_L_RM_RN, 3U, 3U, 0},
    {UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, 3U, 2U, 0},
    {UINT16_C(0x022f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, 2U, 2U, 0},
    {UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, 3U, 2U, 0},
    {UINT16_C(0x422f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, 2U, 2U, 0},
    {UINT16_C(0x332e), VS_SH2_FORM_ADDC_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x332f), VS_SH2_FORM_ADDV_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x3328), VS_SH2_FORM_SUB_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x332a), VS_SH2_FORM_SUBC_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x332b), VS_SH2_FORM_SUBV_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x632b), VS_SH2_FORM_NEG_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x632a), VS_SH2_FORM_NEGC_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x4310), VS_SH2_FORM_DT_RN, 3U, 1U, 0},
    {UINT16_C(0x88ff), VS_SH2_FORM_CMP_EQ_IMM_R0, 8U, 15U, -1},
    {UINT16_C(0x8801), VS_SH2_FORM_CMP_EQ_IMM_R0, 8U, 0U, 1},
    {UINT16_C(0x3322), VS_SH2_FORM_CMP_HS_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x3326), VS_SH2_FORM_CMP_HI_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x3327), VS_SH2_FORM_CMP_GT_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x4311), VS_SH2_FORM_CMP_PZ_RN, 3U, 1U, 0},
    {UINT16_C(0x4315), VS_SH2_FORM_CMP_PL_RN, 3U, 1U, 0},
    {UINT16_C(0x232c), VS_SH2_FORM_CMP_STR_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x632e), VS_SH2_FORM_EXTS_B_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x632f), VS_SH2_FORM_EXTS_W_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x632c), VS_SH2_FORM_EXTU_B_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x632d), VS_SH2_FORM_EXTU_W_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x2329), VS_SH2_FORM_AND_RM_RN, 3U, 2U, 0},
    {UINT16_C(0xc9ff), VS_SH2_FORM_AND_IMM_R0, 9U, 15U, 255},
    {UINT16_C(0x232b), VS_SH2_FORM_OR_RM_RN, 3U, 2U, 0},
    {UINT16_C(0xcbff), VS_SH2_FORM_OR_IMM_R0, 11U, 15U, 255},
    {UINT16_C(0x232a), VS_SH2_FORM_XOR_RM_RN, 3U, 2U, 0},
    {UINT16_C(0xcaff), VS_SH2_FORM_XOR_IMM_R0, 10U, 15U, 255},
    {UINT16_C(0x6327), VS_SH2_FORM_NOT_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x2328), VS_SH2_FORM_TST_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x4320), VS_SH2_FORM_SHAL_RN, 3U, 2U, 0},
    {UINT16_C(0x4300), VS_SH2_FORM_SHLL_RN, 3U, 0U, 0},
    {UINT16_C(0x4321), VS_SH2_FORM_SHAR_RN, 3U, 2U, 0},
    {UINT16_C(0x4301), VS_SH2_FORM_SHLR_RN, 3U, 0U, 0},
    {UINT16_C(0x4304), VS_SH2_FORM_ROTL_RN, 3U, 0U, 0},
    {UINT16_C(0x4305), VS_SH2_FORM_ROTR_RN, 3U, 0U, 0},
    {UINT16_C(0x4324), VS_SH2_FORM_ROTCL_RN, 3U, 2U, 0},
    {UINT16_C(0x4325), VS_SH2_FORM_ROTCR_RN, 3U, 2U, 0},
    {UINT16_C(0x4308), VS_SH2_FORM_SHLL2_RN, 3U, 0U, 0},
    {UINT16_C(0x4318), VS_SH2_FORM_SHLL8_RN, 3U, 1U, 0},
    {UINT16_C(0x4328), VS_SH2_FORM_SHLL16_RN, 3U, 2U, 0},
    {UINT16_C(0x4309), VS_SH2_FORM_SHLR2_RN, 3U, 0U, 0},
    {UINT16_C(0x4319), VS_SH2_FORM_SHLR8_RN, 3U, 1U, 0},
    {UINT16_C(0x4329), VS_SH2_FORM_SHLR16_RN, 3U, 2U, 0}
};

static void sh2nc_seed_special_registers(vs_cpu *cpu);

static int sh2nc_equal_u32(const char *case_name, const char *field, uint32_t actual,
                           uint32_t expected)
{
    if (actual == expected) return 1;
    (void)fprintf(stderr, "sh2_noncontrol_contract: %s %s expected=0x%08" PRIx32
                  " actual=0x%08" PRIx32 "\n", case_name, field, expected, actual);
    return 0;
}

static int sh2nc_equal_result_u64(const char *case_name, const char *field, uint64_t actual,
                                 uint64_t expected)
{
    if (actual == expected) return 1;
    (void)fprintf(stderr, "sh2_noncontrol_contract: %s %s expected=%" PRIu64
                  " actual=%" PRIu64 "\n", case_name, field, expected, actual);
    return 0;
}

static int sh2nc_check_alu_decode_expectations(void)
{
    for (size_t index = 0U;
         index < sizeof sh2nc_alu_decode_expectations / sizeof sh2nc_alu_decode_expectations[0];
         ++index) {
        const sh2nc_decode_expectation *expected = &sh2nc_alu_decode_expectations[index];
        const vs_sh2_insn actual = vs_sh2_decode(expected->word);
        char case_name[40];

        (void)snprintf(case_name, sizeof case_name, "opcode 0x%04x", (unsigned)expected->word);
        if (!sh2nc_equal_u32(case_name, "form", (uint32_t)actual.form,
                             (uint32_t)expected->form) ||
            !sh2nc_equal_u32(case_name, "n", (uint32_t)actual.n, (uint32_t)expected->n) ||
            !sh2nc_equal_u32(case_name, "m", (uint32_t)actual.m, (uint32_t)expected->m) ||
            !sh2nc_equal_u32(case_name, "imm", (uint32_t)actual.imm,
                             (uint32_t)expected->imm)) {
            return 0;
        }
    }
    return 1;
}

static void sh2nc_capture_architecture(const vs_cpu *cpu, sh2nc_architecture *out)
{
    for (size_t index = 0U; index < 16U; ++index) out->registers[index] = cpu->registers[index];
    out->pc = cpu->pc;
    out->sr = cpu->sr;
    out->gbr = cpu->gbr;
    out->vbr = cpu->vbr;
    out->mach = cpu->mach;
    out->macl = cpu->macl;
    out->pr = cpu->pr;
    out->delay_pending = cpu->delay_pending;
    out->delay_target = cpu->delay_target;
    out->waiting_for_interrupt = cpu->waiting_for_interrupt;
}

static int sh2nc_check_architecture(const char *case_name, const vs_cpu *cpu,
                                    const sh2nc_architecture *expected)
{
    sh2nc_architecture actual;

    sh2nc_capture_architecture(cpu, &actual);
    for (size_t index = 0U; index < 16U; ++index) {
        char field[8];
        (void)snprintf(field, sizeof field, "R%u", (unsigned)index);
        if (!sh2nc_equal_u32(case_name, field, actual.registers[index], expected->registers[index])) {
            return 0;
        }
    }
    return sh2nc_equal_u32(case_name, "PC", actual.pc, expected->pc) &&
           sh2nc_equal_u32(case_name, "SR", actual.sr, expected->sr) &&
           sh2nc_equal_u32(case_name, "GBR", actual.gbr, expected->gbr) &&
           sh2nc_equal_u32(case_name, "VBR", actual.vbr, expected->vbr) &&
           sh2nc_equal_u32(case_name, "MACH", actual.mach, expected->mach) &&
           sh2nc_equal_u32(case_name, "MACL", actual.macl, expected->macl) &&
           sh2nc_equal_u32(case_name, "PR", actual.pr, expected->pr) &&
           sh2nc_equal_u32(case_name, "delay_pending", actual.delay_pending, expected->delay_pending) &&
           sh2nc_equal_u32(case_name, "delay_target", actual.delay_target, expected->delay_target) &&
           sh2nc_equal_u32(case_name, "waiting_for_interrupt", actual.waiting_for_interrupt,
                           expected->waiting_for_interrupt);
}

static int sh2nc_seed_memory(vs_instance *instance, const sh2nc_vector *vector)
{
    for (size_t span_index = 0U; span_index < vector->memory_span_count; ++span_index) {
        const sh2nc_memory_span *span = &vector->memory_spans[span_index];
        uint8_t observed[SH2NC_MEMORY_SPAN_CAPACITY] = {0};

        if (span->size == 0U || span->size > sizeof observed || span->address < SH2NC_MEMORY_BASE ||
            (uint64_t)(span->address - SH2NC_MEMORY_BASE) + span->size >
                sizeof instance->direct_load_ram) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: %s invalid memory span\n", vector->name);
            return 0;
        }
        (void)memcpy(instance->direct_load_ram + (span->address - SH2NC_MEMORY_BASE),
                     span->before, span->size);
        if (vs_instance_read_memory(instance, span->address, observed, span->size) != VS_OK ||
            memcmp(observed, span->before, span->size) != 0) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: %s memory prestate differs\n", vector->name);
            return 0;
        }
    }
    return 1;
}

static int sh2nc_check_memory(const vs_instance *instance, const sh2nc_vector *vector)
{
    for (size_t span_index = 0U; span_index < vector->memory_span_count; ++span_index) {
        const sh2nc_memory_span *span = &vector->memory_spans[span_index];
        uint8_t observed[SH2NC_MEMORY_SPAN_CAPACITY] = {0};

        if (vs_instance_read_memory(instance, span->address, observed, span->size) != VS_OK ||
            memcmp(observed, span->after, span->size) != 0) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: %s memory poststate differs at 0x%08" PRIx32
                          "\n", vector->name, span->address);
            return 0;
        }
    }
    return 1;
}

static void sh2nc_seed_cpu(vs_cpu *cpu, const sh2nc_vector *vector)
{
    for (size_t index = 0U; index < 15U; ++index) {
        cpu->registers[index] = UINT32_C(0x11000000) + (uint32_t)index * UINT32_C(0x101);
    }
    cpu->registers[15] = VS_DIRECT_LOAD_STACK_TOP;
    if (vector->destination_register != SH2NC_NO_REGISTER) {
        cpu->registers[vector->destination_register] = vector->destination_before;
    }
    if (vector->source_register != SH2NC_NO_REGISTER) {
        cpu->registers[vector->source_register] = vector->source_before;
    }
    if (vector->auxiliary_register != SH2NC_NO_REGISTER) {
        cpu->registers[vector->auxiliary_register] = vector->auxiliary_before;
    }
    cpu->pc = SH2NC_BASE;
    cpu->sr = vector->initial_sr;
    cpu->gbr = UINT32_C(0x06001000);
    cpu->vbr = UINT32_C(0x06002000);
    cpu->mach = UINT32_C(0x13579bdf);
    cpu->macl = UINT32_C(0x2468ace0);
    cpu->pr = UINT32_C(0x06003002);
    if (vector->special_before != NULL) {
        cpu->sr = vector->special_before->sr;
        cpu->gbr = vector->special_before->gbr;
        cpu->vbr = vector->special_before->vbr;
        cpu->mach = vector->special_before->mach;
        cpu->macl = vector->special_before->macl;
        cpu->pr = vector->special_before->pr;
    }
    cpu->delay_pending = vector->initial_delay_pending;
    cpu->delay_target = vector->initial_delay_pending != 0U ?
                        SH2NC_BASE + vector->initial_delay_target_offset : UINT32_C(0);
    cpu->waiting_for_interrupt = UINT32_C(0);
}

static int sh2nc_run_vector(const sh2nc_vector *vector)
{
    static const uint8_t tail[] = {UINT8_C(0x00), UINT8_C(0x09), UINT8_C(0x00), UINT8_C(0x1b),
                                   UINT8_C(0x00), UINT8_C(0x09)};
    uint8_t image[sizeof tail + 4U];
    size_t image_size;
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    sh2nc_architecture before, expected;
    vs_status status;
    int passed = 0;

    image[0] = (uint8_t)(vector->guest_word >> 8);
    image[1] = (uint8_t)vector->guest_word;
    if (vector->following_word_valid != 0U) {
        image[2] = (uint8_t)(vector->following_word >> 8);
        image[3] = (uint8_t)vector->following_word;
        (void)memcpy(image + 4U, tail, sizeof tail);
        image_size = sizeof tail + 4U;
    } else {
        (void)memcpy(image + 2U, tail, sizeof tail);
        image_size = sizeof tail + 2U;
    }
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s create failed\n", vector->name);
        goto done;
    }
    if (vs_instance_load_direct(instance, image, image_size, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s load failed\n", vector->name);
        goto done;
    }
    sh2nc_seed_cpu(&instance->cpus[0], vector);
    if (!sh2nc_seed_memory(instance, vector)) goto done;
    sh2nc_capture_architecture(&instance->cpus[0], &before);
    expected = before;
    if (vector->destination_register != SH2NC_NO_REGISTER) {
        expected.registers[vector->destination_register] = vector->expected_destination;
    }
    if (vector->auxiliary_register != SH2NC_NO_REGISTER) {
        expected.registers[vector->auxiliary_register] = vector->expected_auxiliary;
    }
    expected.sr = vector->expected_sr;
    if (vector->special_after != NULL) {
        expected.sr = vector->special_after->sr;
        expected.gbr = vector->special_after->gbr;
        expected.vbr = vector->special_after->vbr;
        expected.mach = vector->special_after->mach;
        expected.macl = vector->special_after->macl;
        expected.pr = vector->special_after->pr;
    }
    expected.pc = SH2NC_BASE + vector->expected_pc_offset;
    expected.delay_pending = vector->expected_delay_pending;
    expected.delay_target = vector->expected_delay_pending != 0U ?
                            SH2NC_BASE + vector->expected_delay_target_offset : UINT32_C(0);
    expected.waiting_for_interrupt = vector->expected_waiting_for_interrupt;

    status = vs_instance_advance(instance, vector->requested_ticks, &result);
    if (status != VS_OK ||
        !sh2nc_equal_result_u64(vector->name, "requested_ticks", result.requested_ticks,
                                vector->requested_ticks) ||
        !sh2nc_equal_result_u64(vector->name, "consumed_ticks", result.consumed_ticks,
                                vector->expected_consumed_ticks) ||
        !sh2nc_equal_result_u64(vector->name, "consumed_instructions", result.consumed_instructions,
                                vector->expected_consumed_instructions) ||
        !sh2nc_equal_result_u64(vector->name, "total_ticks", result.total_ticks,
                                vector->expected_consumed_ticks) ||
        !sh2nc_equal_result_u64(vector->name, "total_instructions", result.total_instructions,
                                vector->expected_consumed_instructions) ||
        !sh2nc_equal_u32(vector->name, "stop_reason", (uint32_t)result.stop_reason,
                         (uint32_t)vector->expected_stop_reason) ||
        !sh2nc_equal_u32(vector->name, "fault_kind", (uint32_t)result.fault_kind,
                         (uint32_t)vector->expected_fault_kind) ||
        !sh2nc_equal_u32(vector->name, "fault_pc_valid", result.fault_pc_valid,
                         vector->expected_fault_pc_valid) ||
        !sh2nc_equal_u32(vector->name, "fault_pc", result.fault_pc,
                         vector->expected_fault_pc_valid != 0U ?
                             SH2NC_BASE + vector->expected_fault_pc_offset : UINT32_C(0)) ||
        !sh2nc_equal_u32(vector->name, "fault_opcode_valid", result.fault_opcode_valid,
                         vector->expected_fault_opcode_valid) ||
        !sh2nc_equal_u32(vector->name, "fault_opcode", result.fault_opcode,
                         vector->expected_fault_opcode) ||
        !sh2nc_equal_u32(vector->name, "fault_address_valid", result.fault_address_valid,
                         vector->expected_fault_address_valid) ||
        !sh2nc_equal_u32(vector->name, "fault_address", result.fault_address,
                         vector->expected_fault_address)) {
        if (status != VS_OK) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: %s advance status=%d\n",
                          vector->name, (int)status);
        }
        goto done;
    }
    if (!sh2nc_check_architecture(vector->name, &instance->cpus[0], &expected) ||
        !sh2nc_check_memory(instance, vector)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_sr_readback_sequences(void)
{
    static const struct {
        const char *name;
        uint32_t input;
    } cases[] = {
        {"zero input", UINT32_C(0)},
        {"all-ones input", UINT32_MAX},
        {"reserved-only input", UINT32_C(0xfffffc0c)}
    };
    static const uint8_t image[] = {
        UINT8_C(0x41), UINT8_C(0x0e), /* LDC R1,SR */
        UINT8_C(0x02), UINT8_C(0x02), /* STC SR,R2 */
        UINT8_C(0x03), UINT8_C(0x29), /* MOVT R3 */
        UINT8_C(0x00), UINT8_C(0x09)  /* NOP */
    };

    for (size_t index = 0U; index < sizeof cases / sizeof cases[0]; ++index) {
        vs_instance *instance = NULL;
        vs_advance_result result = {0};
        sh2nc_architecture before, expected;
        const uint32_t masked_sr = cases[index].input & UINT32_C(0x000003f3);

        if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: SR readback %s create failed\n",
                          cases[index].name);
            return 0;
        }
        if (vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: SR readback %s load failed\n",
                          cases[index].name);
            (void)vs_instance_destroy(&instance);
            return 0;
        }
        sh2nc_seed_special_registers(&instance->cpus[0]);
        instance->cpus[0].registers[1] = cases[index].input;
        instance->cpus[0].registers[2] = UINT32_C(0xa5a5a5a5);
        instance->cpus[0].registers[3] = UINT32_C(0x5a5a5a5a);
        sh2nc_capture_architecture(&instance->cpus[0], &before);
        expected = before;
        expected.sr = masked_sr;
        expected.registers[2] = masked_sr;
        expected.registers[3] = masked_sr & UINT32_C(1);
        expected.pc = SH2NC_BASE + UINT32_C(6);

        if (vs_instance_advance(instance, UINT64_C(3), &result) != VS_OK ||
            !sh2nc_equal_result_u64(cases[index].name, "requested_ticks", result.requested_ticks,
                                    UINT64_C(3)) ||
            !sh2nc_equal_result_u64(cases[index].name, "consumed_ticks", result.consumed_ticks,
                                    UINT64_C(3)) ||
            !sh2nc_equal_result_u64(cases[index].name, "consumed_instructions",
                                    result.consumed_instructions, UINT64_C(3)) ||
            !sh2nc_equal_result_u64(cases[index].name, "total_ticks", result.total_ticks,
                                    UINT64_C(3)) ||
            !sh2nc_equal_result_u64(cases[index].name, "total_instructions",
                                    result.total_instructions, UINT64_C(3)) ||
            !sh2nc_equal_u32(cases[index].name, "stop_reason", (uint32_t)result.stop_reason,
                             (uint32_t)VS_ADVANCE_STOP_BUDGET_EXHAUSTED) ||
            !sh2nc_equal_u32(cases[index].name, "fault_kind", (uint32_t)result.fault_kind,
                             (uint32_t)VS_GUEST_FAULT_NONE) ||
            !sh2nc_check_architecture(cases[index].name, &instance->cpus[0], &expected)) {
            (void)vs_instance_destroy(&instance);
            return 0;
        }
        if (vs_instance_destroy(&instance) != VS_OK) return 0;
    }
    return 1;
}

static void sh2nc_seed_special_registers(vs_cpu *cpu)
{
    cpu->sr = UINT32_C(0x000003f3);
    cpu->gbr = UINT32_C(0x06001000);
    cpu->vbr = UINT32_C(0x06002000);
    cpu->mach = UINT32_C(0x13579bdf);
    cpu->macl = UINT32_C(0x2468ace0);
    cpu->pr = UINT32_C(0x06003002);
}

static int sh2nc_check_special_registers(const char *label, const vs_cpu *cpu, int expect_zero)
{
    const uint32_t sr = expect_zero ? UINT32_C(0) : UINT32_C(0x000003f3);
    const uint32_t gbr = expect_zero ? UINT32_C(0) : UINT32_C(0x06001000);
    const uint32_t vbr = expect_zero ? UINT32_C(0) : UINT32_C(0x06002000);
    const uint32_t mach = expect_zero ? UINT32_C(0) : UINT32_C(0x13579bdf);
    const uint32_t macl = expect_zero ? UINT32_C(0) : UINT32_C(0x2468ace0);
    const uint32_t pr = expect_zero ? UINT32_C(0) : UINT32_C(0x06003002);

    return sh2nc_equal_u32(label, "SR", cpu->sr, sr) &&
           sh2nc_equal_u32(label, "GBR", cpu->gbr, gbr) &&
           sh2nc_equal_u32(label, "VBR", cpu->vbr, vbr) &&
           sh2nc_equal_u32(label, "MACH", cpu->mach, mach) &&
           sh2nc_equal_u32(label, "MACL", cpu->macl, macl) &&
           sh2nc_equal_u32(label, "PR", cpu->pr, pr);
}

static int sh2nc_lifecycle_defaults(void)
{
    static const uint8_t image[] = {UINT8_C(0x00), UINT8_C(0x09), UINT8_C(0x00), UINT8_C(0x1b)};
    static const uint8_t reload_image[] = {UINT8_C(0x00), UINT8_C(0x09), UINT8_C(0x00), UINT8_C(0x1b)};
    const uint32_t entry = SH2NC_BASE + UINT32_C(0x100);
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL) {
        (void)fputs("sh2_noncontrol_contract: lifecycle create failed\n", stderr);
        goto done;
    }
    if (vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: lifecycle initial load failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    sh2nc_seed_special_registers(cpu);
    if (!sh2nc_check_special_registers("reset prestate", cpu, 0)) goto done;
    if (vs_instance_reset(instance) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: reset failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    if (!sh2nc_check_special_registers("reset poststate", cpu, 1) ||
        !sh2nc_equal_u32("reset poststate", "PC", cpu->pc, UINT32_C(0)) ||
        !sh2nc_equal_u32("reset poststate", "R15", cpu->registers[15], UINT32_C(0))) {
        goto done;
    }
    for (size_t index = 0U; index < 15U; ++index) {
        if (!sh2nc_equal_u32("reset poststate", "R0-R14", cpu->registers[index], UINT32_C(0))) goto done;
    }

    sh2nc_seed_special_registers(cpu);
    if (!sh2nc_check_special_registers("direct-load prestate", cpu, 0)) goto done;
    if (vs_instance_load_direct(instance, reload_image, sizeof reload_image, entry, entry) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: lifecycle reload failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    if (!sh2nc_check_special_registers("direct-load poststate", cpu, 1) ||
        !sh2nc_equal_u32("direct-load poststate", "PC", cpu->pc, entry) ||
        !sh2nc_equal_u32("direct-load poststate", "R15", cpu->registers[15],
                         VS_DIRECT_LOAD_STACK_TOP) ||
        !sh2nc_equal_u32("direct-load poststate", "delay_pending", cpu->delay_pending, UINT32_C(0)) ||
        !sh2nc_equal_u32("direct-load poststate", "delay_target", cpu->delay_target, UINT32_C(0)) ||
        !sh2nc_equal_u32("direct-load poststate", "waiting_for_interrupt",
                         cpu->waiting_for_interrupt, UINT32_C(0))) {
        goto done;
    }
    for (size_t index = 0U; index < 15U; ++index) {
        if (!sh2nc_equal_u32("direct-load poststate", "R0-R14", cpu->registers[index], UINT32_C(0))) {
            goto done;
        }
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

int main(void)
{
    if (!sh2nc_check_alu_decode_expectations()) return 1;
    for (size_t index = 0U; index < sizeof sh2nc_vectors / sizeof sh2nc_vectors[0]; ++index) {
        if (!sh2nc_run_vector(&sh2nc_vectors[index])) return 1;
    }
    if (!sh2nc_run_sr_readback_sequences()) return 1;
    if (!sh2nc_lifecycle_defaults()) return 1;
    (void)puts("sh2_noncontrol_contract: PASS");
    return 0;
}
