/* Headless white-box contract for the Phase 22 instruction families. The
 * public profile contract remains separate; this file includes the production
 * translation units once so every checked word exercises the real core path. */
#include "../src/core.c"
#include "../src/onchip.c"
#include "../src/vdp2.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"

#include "fixtures/sh2-noncontrol/vectors.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SH2NC_BASE UINT32_C(0x06004000)
#define SH2NC_MEMORY_BASE UINT32_C(0x06000000)
#define SH2NC_SWEEP_WORDS UINT32_C(65536)
#define SH2NC_SWEEP_DATA_BASE UINT32_C(0x06008000)
#define SH2NC_SWEEP_SCRATCH_START (SH2NC_SWEEP_DATA_BASE - UINT32_C(4))
#define SH2NC_SWEEP_SCRATCH_SIZE ((size_t)1028)
#define SH2NC_SWEEP_GUARD_BYTES ((size_t)16)
#define SH2NC_SWEEP_VECTOR_BASE UINT32_C(0x06002000)
#define SH2NC_SWEEP_EXCEPTION_SP UINT32_C(0x060fffe0)
#define SH2NC_SWEEP_RTE_SP UINT32_C(0x06009000)
#define SH2NC_SWEEP_HANDLER (SH2NC_BASE + UINT32_C(0x200))
#define SH2NC_SWEEP_RTE_PC (SH2NC_BASE + UINT32_C(0x240))
#define SH2NC_SWEEP_RTE_SR UINT32_C(0xfffffcf3)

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
    uint32_t interrupt_inhibit_next;
    uint32_t waiting_for_interrupt;
} sh2nc_architecture;

typedef struct {
    uint16_t word;
    vs_sh2_form form;
    uint8_t n;
    uint8_t m;
    int32_t imm;
} sh2nc_decode_expectation;

typedef struct {
    const char *name;
    uint32_t dividend;
    uint32_t divisor;
    uint32_t expected_quotient;
    uint8_t signed_division;
} sh2nc_division_case;

#define SH2NC_FORM_NAME(name) [VS_SH2_FORM_##name] = #name,
static const char *const sh2nc_form_names[VS_SH2_FORM_COUNT] = {
    VS_SH2_FORM_LIST(SH2NC_FORM_NAME)
};
#undef SH2NC_FORM_NAME

static const uint8_t sh2nc_excluded_forms[VS_SH2_FORM_COUNT] = {
    [VS_SH2_FORM_INVALID] = UINT8_C(1),
    [VS_SH2_FORM_BF_DISP] = UINT8_C(1),
    [VS_SH2_FORM_BF_S_DISP] = UINT8_C(1),
    [VS_SH2_FORM_BT_DISP] = UINT8_C(1),
    [VS_SH2_FORM_BT_S_DISP] = UINT8_C(1),
    [VS_SH2_FORM_BRA_DISP] = UINT8_C(1),
    [VS_SH2_FORM_BRAF_RM] = UINT8_C(1),
    [VS_SH2_FORM_BSR_DISP] = UINT8_C(1),
    [VS_SH2_FORM_BSRF_RM] = UINT8_C(1),
    [VS_SH2_FORM_JMP_AT_RM] = UINT8_C(1),
    [VS_SH2_FORM_JSR_AT_RM] = UINT8_C(1),
    [VS_SH2_FORM_RTS] = UINT8_C(1),
    [VS_SH2_FORM_RTE] = UINT8_C(1),
    [VS_SH2_FORM_TRAPA_IMM] = UINT8_C(1)
};

static uint8_t sh2nc_covered_forms[VS_SH2_FORM_COUNT];
static int sh2nc_report_forms_mode;

static const sh2nc_division_case sh2nc_division_cases[] = {
    {"unsigned zero dividend", UINT32_C(0), UINT32_C(1), UINT32_C(0), UINT8_C(0)},
    {"unsigned one over maximum", UINT32_C(1), UINT32_MAX, UINT32_C(0), UINT8_C(0)},
    {"unsigned maximum over one", UINT32_MAX, UINT32_C(1), UINT32_MAX, UINT8_C(0)},
    {"unsigned maximum over two", UINT32_MAX, UINT32_C(2), UINT32_C(0x7fffffff), UINT8_C(0)},
    {"unsigned adjacent high words", UINT32_C(0x80000000), UINT32_C(0x80000001),
     UINT32_C(0), UINT8_C(0)},
    {"unsigned maximum over high half", UINT32_MAX, UINT32_C(0x80000000), UINT32_C(1),
     UINT8_C(0)},
    {"signed 13 over 3", UINT32_C(13), UINT32_C(3), UINT32_C(4), UINT8_C(1)},
    {"signed 13 over negative 3", UINT32_C(13), UINT32_C(0xfffffffd), UINT32_C(0xfffffffc),
     UINT8_C(1)},
    {"signed negative 13 over 3", UINT32_C(0xfffffff3), UINT32_C(3), UINT32_C(0xfffffffc),
     UINT8_C(1)},
    {"signed negative 13 over negative 3", UINT32_C(0xfffffff3), UINT32_C(0xfffffffd),
     UINT32_C(4), UINT8_C(1)},
    {"signed maximum over one", UINT32_C(0x7fffffff), UINT32_C(1), UINT32_C(0x7fffffff),
     UINT8_C(1)},
    {"signed minimum over one", UINT32_C(0x80000000), UINT32_C(1), UINT32_C(0x80000000),
     UINT8_C(1)},
    {"signed maximum over negative one", UINT32_C(0x7fffffff), UINT32_MAX,
     UINT32_C(0x80000001), UINT8_C(1)},
    {"signed minimum over itself", UINT32_C(0x80000000), UINT32_C(0x80000000),
     UINT32_C(1), UINT8_C(1)},
    {"signed negative one over minimum", UINT32_MAX, UINT32_C(0x80000000), UINT32_C(0),
     UINT8_C(1)},
    {"signed zero over negative seven", UINT32_C(0), UINT32_C(0xfffffff9), UINT32_C(0),
     UINT8_C(1)}
};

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
    {UINT16_C(0x0019), VS_SH2_FORM_DIV0U, 0U, 1U, 0},
    {UINT16_C(0x2327), VS_SH2_FORM_DIV0S_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x2107), VS_SH2_FORM_DIV0S_RM_RN, 1U, 0U, 0},
    {UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x3334), VS_SH2_FORM_DIV1_RM_RN, 3U, 3U, 0},
    {UINT16_C(0x3104), VS_SH2_FORM_DIV1_RM_RN, 1U, 0U, 0},
    {UINT16_C(0x6323), VS_SH2_FORM_MOV_RM_RN, 3U, 2U, 0},
    {UINT16_C(0x4224), VS_SH2_FORM_ROTCL_RN, 2U, 2U, 0},
    {UINT16_C(0x4324), VS_SH2_FORM_ROTCL_RN, 3U, 2U, 0},
    {UINT16_C(0x311a), VS_SH2_FORM_SUBC_RM_RN, 1U, 1U, 0},
    {UINT16_C(0x233a), VS_SH2_FORM_XOR_RM_RN, 3U, 3U, 0},
    {UINT16_C(0x323a), VS_SH2_FORM_SUBC_RM_RN, 2U, 3U, 0},
    {UINT16_C(0x323e), VS_SH2_FORM_ADDC_RM_RN, 2U, 3U, 0},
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
static void sh2nc_store_u16(vs_instance *instance, uint32_t address, uint16_t value);
static void sh2nc_store_u32(vs_instance *instance, uint32_t address, uint32_t value);
static int sh2nc_equal_u64(const char *case_name, const char *field, uint64_t actual,
                           uint64_t expected);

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
    out->interrupt_inhibit_next = cpu->interrupt_inhibit_next;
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
           sh2nc_equal_u32(case_name, "interrupt_inhibit_next", actual.interrupt_inhibit_next,
                           expected->interrupt_inhibit_next) &&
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
    static const char manual_prefix[] = "Renesas Rev. 5 sec";
    static const uint8_t tail[] = {UINT8_C(0x00), UINT8_C(0x09), UINT8_C(0x00), UINT8_C(0x1b),
                                   UINT8_C(0x00), UINT8_C(0x09)};
    uint8_t image[sizeof tail + 4U];
    size_t image_size;
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    sh2nc_architecture before, expected;
    vs_status status;
    int passed = 0;

    if (vector->manual_section == NULL ||
        strncmp(vector->manual_section, manual_prefix, sizeof manual_prefix - 1U) != 0) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s missing manual-source metadata\n", vector->name);
        return 0;
    }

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
    expected.interrupt_inhibit_next = vector->expected_interrupt_inhibit_next;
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
    if (vector->expected_fault_kind == VS_GUEST_FAULT_NONE) {
        const vs_sh2_insn decoded = vs_sh2_decode(vector->guest_word);
        if (decoded.form != vector->expected_form) {
            (void)fprintf(stderr,
                          "sh2_noncontrol_contract: %s decoded form mismatch expected=%s actual=%s\n",
                          vector->name, sh2nc_form_names[vector->expected_form],
                          sh2nc_form_names[decoded.form]);
            goto done;
        }
        if (decoded.form == VS_SH2_FORM_INVALID) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: %s successful literal decoded as INVALID\n",
                          vector->name);
            goto done;
        }
        sh2nc_covered_forms[decoded.form] = UINT8_C(1);
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_check_noncontrol_form_coverage(void)
{
    size_t covered = 0U;
    int passed = 1;

    for (size_t form = 0U; form < VS_SH2_FORM_COUNT; ++form) {
        if (sh2nc_excluded_forms[form] != 0U) continue;
        if (sh2nc_covered_forms[form] == 0U) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: missing successful form %s\n",
                          sh2nc_form_names[form]);
            passed = 0;
        } else {
            covered += 1U;
        }
    }
    if (covered != 129U) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: expected 129 successful non-control forms; "
                      "observed %zu\n", covered);
        passed = 0;
    }
    if (passed) {
        if (!sh2nc_report_forms_mode) {
            (void)printf("sh2_noncontrol_contract: successful non-control forms: %zu/129\n",
                         covered);
        }
    }
    return passed;
}

static int sh2nc_record_manual_control_form(vs_sh2_form form, uint16_t executed_opcode,
                                           const char *case_name)
{
    static const char manual_prefix[] = "Renesas Rev. 5 sec.";
    const sh2nc_manual_control_form *match = NULL;

    if (form <= VS_SH2_FORM_INVALID || form >= VS_SH2_FORM_COUNT) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s attempted invalid form coverage\n",
                      case_name);
        return 0;
    }
    for (size_t index = 0U;
         index < sizeof sh2nc_manual_control_forms / sizeof sh2nc_manual_control_forms[0];
         ++index) {
        const sh2nc_manual_control_form *candidate = &sh2nc_manual_control_forms[index];
        if (candidate->expected_form != form) continue;
        if (match != NULL) {
            (void)fprintf(stderr,
                          "sh2_noncontrol_contract: duplicate manual source identity for %s\n",
                          sh2nc_form_names[form]);
            return 0;
        }
        match = candidate;
    }
    if (match == NULL || match->manual_section == NULL ||
        strncmp(match->manual_section, manual_prefix, sizeof manual_prefix - 1U) != 0 ||
        vs_sh2_decode(match->literal_opcode).form != form ||
        vs_sh2_decode(executed_opcode).form != form) {
        (void)fprintf(stderr,
                      "sh2_noncontrol_contract: %s lacks a manual-derived literal for %s\n",
                      case_name, sh2nc_form_names[form]);
        return 0;
    }
    sh2nc_covered_forms[form] = UINT8_C(1);
    return 1;
}

static int sh2nc_check_all_manual_form_coverage(void)
{
    size_t all_forms = 0U;
    size_t manual_forms = 0U;
    uint8_t listed_control_forms[VS_SH2_FORM_COUNT] = {0};
    int passed = 1;

    for (size_t index = 0U;
         index < sizeof sh2nc_manual_control_forms / sizeof sh2nc_manual_control_forms[0];
         ++index) {
        const sh2nc_manual_control_form *fixture = &sh2nc_manual_control_forms[index];
        const vs_sh2_form form = fixture->expected_form;

        if (form <= VS_SH2_FORM_INVALID || form >= VS_SH2_FORM_COUNT ||
            sh2nc_excluded_forms[form] == 0U || listed_control_forms[form] != 0U ||
            fixture->manual_section == NULL ||
            strncmp(fixture->manual_section, "Renesas Rev. 5 sec.",
                    sizeof "Renesas Rev. 5 sec." - 1U) != 0 ||
            vs_sh2_decode(fixture->literal_opcode).form != form) {
            (void)fprintf(stderr,
                          "sh2_noncontrol_contract: malformed or duplicate control form source row %s\n",
                          fixture->name == NULL ? "(unnamed)" : fixture->name);
            passed = 0;
            continue;
        }
        listed_control_forms[form] = UINT8_C(1);
        if (sh2nc_covered_forms[form] == 0U) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: missing successful manual form %s\n",
                          sh2nc_form_names[form]);
            passed = 0;
        }
    }
    if (sizeof sh2nc_manual_control_forms / sizeof sh2nc_manual_control_forms[0] != 13U) {
        (void)fprintf(stderr,
                      "sh2_noncontrol_contract: expected 13 manual control/trap identities, observed %zu\n",
                      sizeof sh2nc_manual_control_forms / sizeof sh2nc_manual_control_forms[0]);
        passed = 0;
    }
    for (size_t form = 1U; form < VS_SH2_FORM_COUNT; ++form) {
        all_forms += 1U;
        if (sh2nc_covered_forms[form] == 0U) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: missing manual semantic form %s\n",
                          sh2nc_form_names[form]);
            passed = 0;
        } else {
            manual_forms += 1U;
        }
    }
    if (sh2nc_covered_forms[VS_SH2_FORM_INVALID] != 0U || all_forms != 142U ||
        manual_forms != all_forms) {
        (void)fprintf(stderr,
                      "sh2_noncontrol_contract: manual form totals all=%zu covered=%zu (expected 142; INVALID excluded)\n",
                      all_forms, manual_forms);
        passed = 0;
    }
    if (passed && !sh2nc_report_forms_mode) {
        (void)printf("sh2_noncontrol_contract: successful manual semantic forms: %zu/142 "
                     "(129 non-control + 13 control/trap)\n", manual_forms);
    }
    return passed;
}

static int sh2nc_print_form_report(void)
{
    size_t all_count = 0U;
    size_t manual_count = 0U;

    (void)fputs("{\"all_forms\":[", stdout);
    for (size_t form = 1U; form < VS_SH2_FORM_COUNT; ++form) {
        if (all_count != 0U) (void)fputc(',', stdout);
        (void)printf("\"%s\"", sh2nc_form_names[form]);
        all_count += 1U;
    }
    (void)fputs("],\"manual_vector_forms\":[", stdout);
    for (size_t form = 1U; form < VS_SH2_FORM_COUNT; ++form) {
        if (sh2nc_covered_forms[form] == 0U) continue;
        if (manual_count != 0U) (void)fputc(',', stdout);
        (void)printf("\"%s\"", sh2nc_form_names[form]);
        manual_count += 1U;
    }
    (void)fputs("]}\n", stdout);
    return all_count == 142U && manual_count == 142U && ferror(stdout) == 0 ? 1 : 0;
}

static uint8_t *sh2nc_mapped_byte_pointer(vs_instance *instance, uint32_t address)
{
    if (address >= UINT32_C(0x06000000) &&
        address < UINT32_C(0x06000000) + VS_DIRECT_LOAD_RAM_CAPACITY) {
        return instance->direct_load_ram + (address - UINT32_C(0x06000000));
    }
    if (address >= UINT32_C(0x26000000) &&
        address < UINT32_C(0x26000000) + VS_DIRECT_LOAD_RAM_CAPACITY) {
        return instance->direct_load_ram + (address - UINT32_C(0x26000000));
    }
    if (address >= UINT32_C(0x05c00000) && address < UINT32_C(0x05c80000)) {
        return instance->vdp1_vram + (address - UINT32_C(0x05c00000));
    }
    if (address >= UINT32_C(0x05c80000) && address < UINT32_C(0x05cc0000)) {
        const uint32_t surface = instance->graphics_work.drawing_surface;
        if (surface >= 2U) return NULL;
        return instance->vdp1_surfaces[surface] + (address - UINT32_C(0x05c80000));
    }
    if (address == UINT32_C(0x20100061)) return &instance->smpc_sr;
    if (address == UINT32_C(0x20100063)) return &instance->smpc_sf;
    if (address >= UINT32_C(0x20100021) && address <= UINT32_C(0x20100027) &&
        (address & UINT32_C(1)) != 0U) {
        return &instance->smpc_oreg[(address - UINT32_C(0x20100021)) / UINT32_C(2)];
    }
    return NULL;
}

static int sh2nc_run_mapped_byte_case(const char *name, uint16_t word, uint32_t address,
                                     uint8_t before_byte, uint8_t after_byte,
                                     uint32_t before_sr, uint32_t after_sr,
                                     vs_guest_fault_kind fault_kind)
{
    uint8_t image[] = {(uint8_t)(word >> 8U), (uint8_t)word, UINT8_C(0), UINT8_C(0x09)};
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    sh2nc_architecture before, expected;
    uint8_t *mapped;
    uint8_t *neighbor;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s create failed\n", name);
        goto done;
    }
    if (vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s load failed\n", name);
        goto done;
    }
    mapped = sh2nc_mapped_byte_pointer(instance, address);
    if (mapped == NULL) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s has no backing byte\n", name);
        goto done;
    }
    *mapped = before_byte;
    neighbor = sh2nc_mapped_byte_pointer(instance, address + UINT32_C(1));
    if (neighbor != NULL) *neighbor = UINT8_C(0x5a);
    for (size_t index = 0U; index < 16U; ++index) {
        instance->cpus[0].registers[index] = UINT32_C(0x11000000) +
                                            (uint32_t)index * UINT32_C(0x101);
    }
    instance->cpus[0].registers[0] = UINT32_C(0);
    instance->cpus[0].registers[1] = address;
    instance->cpus[0].pc = SH2NC_BASE;
    instance->cpus[0].sr = before_sr;
    instance->cpus[0].gbr = address;
    instance->cpus[0].vbr = UINT32_C(0x06002000);
    instance->cpus[0].mach = UINT32_C(0x13579bdf);
    instance->cpus[0].macl = UINT32_C(0x2468ace0);
    instance->cpus[0].pr = UINT32_C(0x06003002);
    instance->cpus[0].delay_pending = UINT32_C(0);
    instance->cpus[0].delay_target = UINT32_C(0);
    instance->cpus[0].waiting_for_interrupt = UINT32_C(0);
    sh2nc_capture_architecture(&instance->cpus[0], &before);
    expected = before;
    if (fault_kind == VS_GUEST_FAULT_NONE) {
        expected.sr = after_sr;
        expected.pc = SH2NC_BASE + UINT32_C(2);
    }

    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(name, "stop_reason", (uint32_t)result.stop_reason,
                         (uint32_t)(fault_kind == VS_GUEST_FAULT_NONE ?
                             VS_ADVANCE_STOP_BUDGET_EXHAUSTED : VS_ADVANCE_STOP_GUEST_FAULT)) ||
        !sh2nc_equal_u32(name, "fault_kind", (uint32_t)result.fault_kind,
                         (uint32_t)fault_kind) ||
        !sh2nc_equal_u32(name, "fault_pc_valid", result.fault_pc_valid,
                         (uint32_t)(fault_kind != VS_GUEST_FAULT_NONE)) ||
        !sh2nc_equal_u32(name, "fault_opcode", result.fault_opcode,
                         fault_kind == VS_GUEST_FAULT_NONE ? UINT32_C(0) : (uint32_t)word) ||
        !sh2nc_equal_u32(name, "fault_address_valid", result.fault_address_valid,
                         (uint32_t)(fault_kind != VS_GUEST_FAULT_NONE)) ||
        !sh2nc_equal_u32(name, "fault_address", result.fault_address,
                         fault_kind == VS_GUEST_FAULT_NONE ? UINT32_C(0) : address) ||
        !sh2nc_check_architecture(name, &instance->cpus[0], &expected)) {
        goto done;
    }
    mapped = sh2nc_mapped_byte_pointer(instance, address);
    if (mapped == NULL || *mapped != after_byte) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s mapped byte expected=0x%02x actual=%s\n",
                      name, (unsigned)after_byte, mapped == NULL ? "missing" : "different");
        goto done;
    }
    neighbor = sh2nc_mapped_byte_pointer(instance, address + UINT32_C(1));
    if (neighbor != NULL && *neighbor != UINT8_C(0x5a)) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s changed the adjacent byte\n", name);
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_smpc_state_unchanged(const char *name, const vs_instance *instance,
                                      uint8_t sr, uint8_t sf, const uint8_t ireg[3],
                                      const uint8_t oreg[4], uint32_t pending,
                                      uint32_t snapshot, uint64_t due)
{
    return sh2nc_equal_u32(name, "SMPC SR", instance->smpc_sr, sr) &&
           sh2nc_equal_u32(name, "SMPC SF", instance->smpc_sf, sf) &&
           memcmp(instance->smpc_ireg, ireg, sizeof instance->smpc_ireg) == 0 &&
           memcmp(instance->smpc_oreg, oreg, sizeof instance->smpc_oreg) == 0 &&
           sh2nc_equal_u32(name, "SMPC pending", instance->smpc_pending, pending) &&
           sh2nc_equal_u32(name, "SMPC snapshot", instance->smpc_snapshot, snapshot) &&
           sh2nc_equal_result_u64(name, "SMPC due", instance->smpc_due, due);
}

static int sh2nc_run_smpc_sf_rmw(void)
{
    static const uint8_t image[] = {UINT8_C(0xcf), UINT8_C(0x01), UINT8_C(0x41), UINT8_C(0x1b)};
    static const uint8_t control_image[] = {UINT8_C(0xcc), UINT8_C(0x01)};
    vs_instance *instance = NULL;
    vs_instance *control = NULL;
    vs_advance_result result = {0};
    sh2nc_architecture before, expected;
    uint8_t ireg[3], oreg[4];
    uint8_t smpc_sr, smpc_sf;
    uint32_t pending, snapshot;
    uint64_t due;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: SMPC SF setup failed\n", stderr);
        goto done;
    }
    instance->cpus[0].registers[0] = UINT32_C(3);
    instance->cpus[0].registers[1] = UINT32_C(0x20100063);
    instance->cpus[0].pc = SH2NC_BASE;
    instance->cpus[0].sr = UINT32_C(0x000003f2);
    instance->cpus[0].gbr = UINT32_C(0x20100060);
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("OR.B to clear idle SF", "fault_kind", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32("OR.B to clear idle SF", "stop_reason", (uint32_t)result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_BUDGET_EXHAUSTED) ||
        !sh2nc_equal_u32("OR.B to clear idle SF", "SF", instance->smpc_sf, UINT32_C(1)) ||
        !sh2nc_equal_u32("OR.B to clear idle SF", "PC", instance->cpus[0].pc,
                         SH2NC_BASE + UINT32_C(2)) ||
        !sh2nc_equal_u32("OR.B to clear idle SF", "SR", instance->cpus[0].sr,
                         UINT32_C(0x000003f2))) {
        goto done;
    }

    instance->cpus[0].sr = UINT32_C(0x000003f3);
    sh2nc_capture_architecture(&instance->cpus[0], &before);
    (void)memcpy(ireg, instance->smpc_ireg, sizeof ireg);
    (void)memcpy(oreg, instance->smpc_oreg, sizeof oreg);
    smpc_sr = instance->smpc_sr;
    smpc_sf = instance->smpc_sf;
    pending = instance->smpc_pending;
    snapshot = instance->smpc_snapshot;
    due = instance->smpc_due;
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    if (!sh2nc_equal_u32("TAS.B refuses 0x81 to an already-set SF", "fault_kind",
                         (uint32_t)result.fault_kind, (uint32_t)VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_equal_u32("TAS.B refuses 0x81 to an already-set SF", "fault_pc",
                         result.fault_pc, SH2NC_BASE + UINT32_C(2)) ||
        !sh2nc_equal_u32("TAS.B refuses 0x81 to an already-set SF", "fault_address",
                         result.fault_address, UINT32_C(0x20100063))) {
        goto done;
    }
    expected = before;
    if (!sh2nc_check_architecture("TAS.B refused SF write preserves CPU state",
                                  &instance->cpus[0], &expected) ||
        !sh2nc_smpc_state_unchanged("TAS.B refused SF write preserves SMPC state", instance,
                                   smpc_sr, smpc_sf, ireg, oreg, pending, snapshot, due)) {
        goto done;
    }

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &control) != VS_OK || control == NULL ||
        vs_instance_load_direct(control, control_image, sizeof control_image,
                                SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: SMPC SF TST control setup failed\n", stderr);
        goto done;
    }
    control->smpc_sf = UINT8_C(1);
    control->cpus[0].registers[0] = UINT32_C(3);
    control->cpus[0].pc = SH2NC_BASE;
    control->cpus[0].sr = UINT32_C(0x000003f3);
    control->cpus[0].gbr = UINT32_C(0x20100060);
    sh2nc_capture_architecture(&control->cpus[0], &before);
    expected = before;
    expected.sr = UINT32_C(0x000003f2);
    expected.pc = SH2NC_BASE + UINT32_C(2);
    if (vs_instance_advance(control, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("TST.B reads the SF value before the refused TAS write", "fault_kind",
                         (uint32_t)result.fault_kind, (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_check_architecture("TST.B SF read control", &control->cpus[0], &expected) ||
        !sh2nc_equal_u32("TST.B SF read control", "SF", control->smpc_sf, UINT32_C(1))) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    if (control != NULL && vs_instance_destroy(&control) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_clone_profile6_guest(const vs_instance *source, vs_instance **out)
{
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, out) != VS_OK || *out == NULL) return 0;
    (void)memcpy((*out)->direct_load_ram, source->direct_load_ram,
                 sizeof source->direct_load_ram);
    (void)memcpy((*out)->cpus, source->cpus, sizeof source->cpus);
    (*out)->image_loaded = source->image_loaded;
    return 1;
}

static int sh2nc_check_partition_equivalence(const char *name, const vs_instance *combined,
                                             const vs_advance_result *combined_result,
                                             const vs_instance *split,
                                             const vs_advance_result *split_result,
                                             uint64_t split_ticks,
                                             uint64_t split_instructions)
{
    sh2nc_architecture expected;

    sh2nc_capture_architecture(&combined->cpus[0], &expected);
    if (!sh2nc_check_architecture(name, &split->cpus[0], &expected) ||
        memcmp(combined->direct_load_ram, split->direct_load_ram,
               sizeof combined->direct_load_ram) != 0 ||
        !sh2nc_equal_u32(name, "terminal reason", (uint32_t)split_result->stop_reason,
                         (uint32_t)combined_result->stop_reason) ||
        !sh2nc_equal_u32(name, "terminal fault", (uint32_t)split_result->fault_kind,
                         (uint32_t)combined_result->fault_kind) ||
        !sh2nc_equal_u32(name, "fault PC valid", split_result->fault_pc_valid,
                         combined_result->fault_pc_valid) ||
        !sh2nc_equal_u32(name, "fault PC", split_result->fault_pc,
                         combined_result->fault_pc) ||
        !sh2nc_equal_u32(name, "fault opcode valid", split_result->fault_opcode_valid,
                         combined_result->fault_opcode_valid) ||
        !sh2nc_equal_u32(name, "fault opcode", split_result->fault_opcode,
                         combined_result->fault_opcode) ||
        !sh2nc_equal_u32(name, "fault address valid", split_result->fault_address_valid,
                         combined_result->fault_address_valid) ||
        !sh2nc_equal_u32(name, "fault address", split_result->fault_address,
                         combined_result->fault_address) ||
        !sh2nc_equal_result_u64(name, "summed consumed ticks", split_ticks,
                                combined_result->consumed_ticks) ||
        !sh2nc_equal_result_u64(name, "summed consumed instructions", split_instructions,
                                combined_result->consumed_instructions) ||
        !sh2nc_equal_result_u64(name, "total ticks", split_result->total_ticks,
                                combined_result->total_ticks) ||
        !sh2nc_equal_result_u64(name, "total instructions", split_result->total_instructions,
                                combined_result->total_instructions)) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s combined/split semantic state differs\n",
                      name);
        return 0;
    }
    return 1;
}

static int sh2nc_run_zero_budget(vs_instance *instance, const char *name)
{
    vs_advance_result result = {0};
    if (vs_instance_advance(instance, UINT64_C(0), &result) != VS_OK ||
        !sh2nc_equal_result_u64(name, "zero-budget consumed ticks", result.consumed_ticks,
                                UINT64_C(0)) ||
        !sh2nc_equal_result_u64(name, "zero-budget consumed instructions",
                                result.consumed_instructions, UINT64_C(0)) ||
        !sh2nc_equal_result_u64(name, "zero-budget total ticks", result.total_ticks,
                                instance->diagnostic_ticks) ||
        !sh2nc_equal_result_u64(name, "zero-budget total instructions",
                                result.total_instructions, instance->instructions)) {
        return 0;
    }
    return 1;
}

static int sh2nc_run_delayed_conditional_branch(
    const sh2nc_conditional_branch_fixture *fixture)
{
    uint8_t image[UINT8_C(0x80)] = {0};
    const uint32_t handler = SH2NC_BASE + UINT32_C(0x40);
    const uint32_t vector_base = SH2NC_BASE + UINT32_C(0x100);
    const uint32_t stack = SH2NC_BASE + UINT32_C(0x300);
    vs_instance *instance = NULL;
    vs_instance *combined = NULL;
    vs_advance_result result = {0};
    vs_advance_result combined_result = {0};
    uint64_t split_ticks = 0U;
    uint64_t split_instructions = 0U;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", fixture->name);
        goto done;
    }
    if ((uint32_t)vs_sh2_decode(fixture->opcode).form != (uint32_t)fixture->form) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s fixture decode mismatch\n", fixture->name);
        goto done;
    }
    sh2nc_store_u16(instance, SH2NC_BASE, fixture->opcode);
    sh2nc_store_u16(instance, SH2NC_BASE + UINT32_C(2), fixture->following_word);
    if (fixture->taken != UINT32_C(0)) {
        sh2nc_store_u16(instance, SH2NC_BASE + fixture->target_offset, UINT16_C(0xe05a));
    } else {
        sh2nc_store_u16(instance, handler, UINT16_C(0xe05a));
        sh2nc_store_u32(instance, vector_base + UINT32_C(0x14), handler);
    }
    instance->cpus[0].pc = SH2NC_BASE;
    instance->cpus[0].sr = fixture->initial_sr;
    instance->cpus[0].vbr = vector_base;
    instance->cpus[0].registers[15] = stack;

    if (!sh2nc_clone_profile6_guest(instance, &combined) ||
        vs_instance_advance(combined, UINT64_C(3), &combined_result) != VS_OK ||
        !sh2nc_run_zero_budget(instance, fixture->name)) {
        goto done;
    }

    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (
        !sh2nc_equal_result_u64(fixture->name, "first consumed tick", result.consumed_ticks,
                                UINT64_C(1)) ||
        !sh2nc_equal_result_u64(fixture->name, "first consumed instruction",
                                result.consumed_instructions, UINT64_C(1)) ||
        !sh2nc_equal_u32(fixture->name, "first PC", instance->cpus[0].pc,
                         SH2NC_BASE + fixture->first_pc_offset) ||
        !sh2nc_equal_u32(fixture->name, "first pending", instance->cpus[0].delay_pending,
                         fixture->taken) ||
        !sh2nc_equal_u32(fixture->name, "first target", instance->cpus[0].delay_target,
                         fixture->taken != UINT32_C(0) ?
                             SH2NC_BASE + fixture->target_offset : UINT32_C(0)) ||
        !sh2nc_equal_u32(fixture->name, "pre-slot SR", instance->cpus[0].sr,
                         fixture->initial_sr)) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (!sh2nc_run_zero_budget(instance, fixture->name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (
        !sh2nc_equal_u32(fixture->name, "second fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE)) {
        goto done;
    }
    if (fixture->taken != UINT32_C(0)) {
        if (!sh2nc_equal_u32(fixture->name, "slot PC", instance->cpus[0].pc,
                             SH2NC_BASE + fixture->target_offset) ||
            !sh2nc_equal_u32(fixture->name, "slot SR", instance->cpus[0].sr,
                             fixture->expected_slot_sr) ||
            !sh2nc_equal_u32(fixture->name, "slot pending", instance->cpus[0].delay_pending,
                             UINT32_C(0))) {
            goto done;
        }
    } else if (!sh2nc_equal_u32(fixture->name, "ordinary successor vector PC",
                                instance->cpus[0].pc, handler) ||
               !sh2nc_equal_u32(fixture->name, "ordinary successor saved PC",
                                read_u32_be(instance->direct_load_ram +
                                    (stack - SH2NC_MEMORY_BASE - UINT32_C(8))),
                                SH2NC_BASE + UINT32_C(4)) ||
               !sh2nc_equal_u32(fixture->name, "ordinary successor has no slot",
                                instance->cpus[0].delay_pending, UINT32_C(0))) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (
        !sh2nc_equal_u32(fixture->name, "next effect", instance->cpus[0].registers[0],
                         UINT32_C(0x5a))) {
        goto done;
    }
    if (!sh2nc_check_partition_equivalence(fixture->name, combined, &combined_result, instance,
                                           &result, split_ticks, split_instructions)) {
        goto done;
    }
    passed = sh2nc_record_manual_control_form(fixture->form, fixture->opcode, fixture->name);
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    if (combined != NULL && vs_instance_destroy(&combined) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_ordinary_conditional_branch(
    const sh2nc_conditional_branch_fixture *fixture)
{
    uint8_t image[UINT8_C(0x20)] = {0};
    vs_instance *instance = NULL;
    vs_instance *combined = NULL;
    vs_advance_result result = {0};
    vs_advance_result combined_result = {0};
    uint64_t split_ticks = 0U;
    uint64_t split_instructions = 0U;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", fixture->name);
        goto done;
    }
    if ((uint32_t)vs_sh2_decode(fixture->opcode).form != (uint32_t)fixture->form) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s fixture decode mismatch\n", fixture->name);
        goto done;
    }
    sh2nc_store_u16(instance, SH2NC_BASE, fixture->opcode);
    sh2nc_store_u16(instance, SH2NC_BASE + UINT32_C(2), fixture->following_word);
    sh2nc_store_u16(instance, SH2NC_BASE + fixture->target_offset, UINT16_C(0xe05a));
    instance->cpus[0].pc = SH2NC_BASE;
    instance->cpus[0].sr = fixture->initial_sr;
    if (!sh2nc_clone_profile6_guest(instance, &combined) ||
        vs_instance_advance(combined, UINT64_C(2), &combined_result) != VS_OK ||
        !sh2nc_run_zero_budget(instance, fixture->name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) {
        goto done;
    }
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (
        !sh2nc_equal_u32(fixture->name, "first PC", instance->cpus[0].pc,
                         SH2NC_BASE + fixture->first_pc_offset) ||
        !sh2nc_equal_u32(fixture->name, "no delayed slot", instance->cpus[0].delay_pending,
                         UINT32_C(0)) ||
        !sh2nc_equal_u32(fixture->name, "conditional SR", instance->cpus[0].sr,
                         fixture->expected_slot_sr)) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (!sh2nc_run_zero_budget(instance, fixture->name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (fixture->taken != UINT32_C(0)) {
        if (!sh2nc_equal_u32(fixture->name, "target marker", instance->cpus[0].registers[0],
                             UINT32_C(0x5a))) goto done;
    } else if (!sh2nc_equal_u32(fixture->name, "sequential marker", instance->cpus[0].registers[1],
                                UINT32_C(0x11)) ||
               !sh2nc_equal_u32(fixture->name, "sequential PC",
                                instance->cpus[0].pc, SH2NC_BASE + UINT32_C(4))) {
        goto done;
    }
    if (!sh2nc_check_partition_equivalence(fixture->name, combined, &combined_result, instance,
                                           &result, split_ticks, split_instructions)) {
        goto done;
    }
    passed = sh2nc_record_manual_control_form(fixture->form, fixture->opcode, fixture->name);
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    if (combined != NULL && vs_instance_destroy(&combined) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_legacy_conditional_refusal(void)
{
    uint8_t image[4] = {UINT8_C(0x8d), UINT8_C(0x00), UINT8_C(0x00), UINT8_C(0x09)};
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    sh2nc_architecture before;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: legacy BT/S setup failed\n", stderr);
        goto done;
    }
    instance->cpus[0].sr = UINT32_C(0x000003f3);
    sh2nc_capture_architecture(&instance->cpus[0], &before);
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("legacy BT/S", "fault_pc", result.fault_pc, SH2NC_BASE) ||
        !sh2nc_equal_u32("legacy BT/S", "fault_opcode", result.fault_opcode, UINT32_C(0x8d00)) ||
        !sh2nc_equal_u32("legacy BT/S", "stop_reason", (uint32_t)result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_GUEST_FAULT) ||
        !sh2nc_check_architecture("legacy BT/S preserves CPU", &instance->cpus[0], &before)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_conditional_branches(void)
{
    for (size_t index = 0U;
         index < sizeof sh2nc_conditional_branch_fixtures /
                     sizeof sh2nc_conditional_branch_fixtures[0];
         ++index) {
        if (!sh2nc_run_delayed_conditional_branch(&sh2nc_conditional_branch_fixtures[index])) {
            return 0;
        }
    }
    for (size_t index = 0U;
         index < sizeof sh2nc_ordinary_branch_fixtures / sizeof sh2nc_ordinary_branch_fixtures[0];
         ++index) {
        if (!sh2nc_run_ordinary_conditional_branch(&sh2nc_ordinary_branch_fixtures[index])) {
            return 0;
        }
    }
    return sh2nc_run_legacy_conditional_refusal();
}

static int sh2nc_run_branch_fixture(const sh2nc_branch_fixture *fixture)
{
    uint8_t image[UINT8_C(0x80)] = {0};
    const uint32_t issue_pc = SH2NC_BASE + fixture->issue_offset;
    vs_instance *instance = NULL;
    vs_instance *combined = NULL;
    vs_advance_result result = {0};
    vs_advance_result combined_result = {0};
    uint64_t split_ticks = 0U;
    uint64_t split_instructions = 0U;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", fixture->name);
        goto done;
    }
    if ((uint32_t)vs_sh2_decode(fixture->opcode).form != (uint32_t)fixture->form) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s fixture decode mismatch\n", fixture->name);
        goto done;
    }
    sh2nc_store_u16(instance, issue_pc, fixture->opcode);
    sh2nc_store_u16(instance, issue_pc + UINT32_C(2), fixture->slot_word);
    sh2nc_store_u16(instance, SH2NC_BASE + fixture->target_offset, UINT16_C(0xe05a));
    instance->cpus[0].pc = issue_pc;
    instance->cpus[0].sr = UINT32_C(0x000003f2);
    instance->cpus[0].pr = fixture->initial_pr;
    instance->cpus[0].registers[0] = fixture->slot_r0_value;
    if (fixture->source_register != SH2NC_NO_REGISTER) {
        instance->cpus[0].registers[fixture->source_register] = fixture->initial_source;
    }

    if (!sh2nc_clone_profile6_guest(instance, &combined) ||
        vs_instance_advance(combined, UINT64_C(3), &combined_result) != VS_OK ||
        !sh2nc_run_zero_budget(instance, fixture->name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) {
        goto done;
    }
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (
        !sh2nc_equal_u32(fixture->name, "first fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_result_u64(fixture->name, "first instruction", result.consumed_instructions,
                                UINT64_C(1)) ||
        !sh2nc_equal_u32(fixture->name, "issue PC plus slot", instance->cpus[0].pc,
                         issue_pc + UINT32_C(2)) ||
        !sh2nc_equal_u32(fixture->name, "latched pending", instance->cpus[0].delay_pending,
                         UINT32_C(1)) ||
        !sh2nc_equal_u32(fixture->name, "latched target", instance->cpus[0].delay_target,
                         SH2NC_BASE + fixture->target_offset) ||
        !sh2nc_equal_u32(fixture->name, "PR visible before slot", instance->cpus[0].pr,
                         fixture->expected_pr_after_branch)) {
        goto done;
    }
    if (fixture->source_register != SH2NC_NO_REGISTER &&
        !sh2nc_equal_u32(fixture->name, "source remains original before slot",
                         instance->cpus[0].registers[fixture->source_register],
                         fixture->initial_source)) {
        goto done;
    }

    result = (vs_advance_result){0};
    if (!sh2nc_run_zero_budget(instance, fixture->name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (
        !sh2nc_equal_u32(fixture->name, "slot fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(fixture->name, "target after slot", instance->cpus[0].pc,
                         SH2NC_BASE + fixture->target_offset) ||
        !sh2nc_equal_u32(fixture->name, "pending after slot", instance->cpus[0].delay_pending,
                         UINT32_C(0)) ||
        !sh2nc_equal_u32(fixture->name, "target cleared after slot",
                         instance->cpus[0].delay_target, UINT32_C(0)) ||
        !sh2nc_equal_u32(fixture->name, "PR after slot", instance->cpus[0].pr,
                         fixture->expected_pr_after_slot)) {
        goto done;
    }
    if (fixture->source_register != SH2NC_NO_REGISTER &&
        !sh2nc_equal_u32(fixture->name, "slot-written source",
                         instance->cpus[0].registers[fixture->source_register],
                         fixture->expected_source_after_slot)) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (!sh2nc_run_zero_budget(instance, fixture->name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (
        !sh2nc_equal_u32(fixture->name, "target effect R0", instance->cpus[0].registers[0],
                         UINT32_C(0x5a)) ||
        !sh2nc_equal_u32(fixture->name, "target effect PC", instance->cpus[0].pc,
                         SH2NC_BASE + fixture->target_offset + UINT32_C(2))) {
        goto done;
    }
    if (!sh2nc_check_partition_equivalence(fixture->name, combined, &combined_result, instance,
                                           &result, split_ticks, split_instructions)) {
        goto done;
    }
    passed = sh2nc_record_manual_control_form(fixture->form, fixture->opcode, fixture->name);
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    if (combined != NULL && vs_instance_destroy(&combined) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_branch_latch_fixture(const sh2nc_branch_latch_fixture *fixture)
{
    uint8_t image[UINT8_C(0x40)] = {0};
    const uint32_t issue_pc = SH2NC_BASE + fixture->issue_offset;
    vs_instance *instance = NULL;
    vs_instance *combined = NULL;
    vs_advance_result result = {0};
    vs_advance_result combined_result = {0};
    uint64_t split_ticks = 0U;
    uint64_t split_instructions = 0U;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", fixture->name);
        goto done;
    }
    if ((uint32_t)vs_sh2_decode(fixture->opcode).form != (uint32_t)fixture->form) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s fixture decode mismatch\n", fixture->name);
        goto done;
    }
    sh2nc_store_u16(instance, issue_pc, fixture->opcode);
    instance->cpus[0].pc = issue_pc;
    instance->cpus[0].sr = UINT32_C(0x000003f2);
    instance->cpus[0].pr = UINT32_C(0x06003010);
    if (fixture->source_register != SH2NC_NO_REGISTER) {
        instance->cpus[0].registers[fixture->source_register] = fixture->source_value;
    }
    if (!sh2nc_clone_profile6_guest(instance, &combined) ||
        vs_instance_advance(combined, UINT64_C(1), &combined_result) != VS_OK ||
        !sh2nc_run_zero_budget(instance, fixture->name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) {
        goto done;
    }
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (
        !sh2nc_equal_u32(fixture->name, "fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(fixture->name, "slot PC", instance->cpus[0].pc,
                         issue_pc + UINT32_C(2)) ||
        !sh2nc_equal_u32(fixture->name, "pending", instance->cpus[0].delay_pending,
                         UINT32_C(1)) ||
        !sh2nc_equal_u32(fixture->name, "wrapped target", instance->cpus[0].delay_target,
                         fixture->expected_target) ||
        !sh2nc_equal_u32(fixture->name, "PR", instance->cpus[0].pr,
                         fixture->expected_pr)) {
        goto done;
    }
    if (!sh2nc_check_partition_equivalence(fixture->name, combined, &combined_result, instance,
                                           &result, split_ticks, split_instructions)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    if (combined != NULL && vs_instance_destroy(&combined) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_branch_fetch_refusal(uint32_t target, vs_guest_fault_kind expected,
                                          const char *name)
{
    uint8_t image[UINT8_C(0x10)] = {0};
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", name);
        goto done;
    }
    sh2nc_store_u16(instance, SH2NC_BASE, UINT16_C(0x432b)); /* JMP @R3 */
    sh2nc_store_u16(instance, SH2NC_BASE + UINT32_C(2), UINT16_C(0xe400));
    instance->cpus[0].registers[3] = target;
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(name, "branch fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(name, "first target", instance->cpus[0].delay_target, target)) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(name, "slot commit PC", instance->cpus[0].pc, target)) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(name, "fetch refusal", (uint32_t)result.fault_kind,
                         (uint32_t)expected) ||
        !sh2nc_equal_u32(name, "fault PC", result.fault_pc, target) ||
        !sh2nc_equal_u32(name, "stopped PC", instance->cpus[0].pc, target)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_register_branches(void)
{
    for (size_t index = 0U; index < sizeof sh2nc_branch_fixtures / sizeof sh2nc_branch_fixtures[0];
         ++index) {
        if (!sh2nc_run_branch_fixture(&sh2nc_branch_fixtures[index])) return 0;
    }
    for (size_t index = 0U;
         index < sizeof sh2nc_branch_latch_fixtures / sizeof sh2nc_branch_latch_fixtures[0];
         ++index) {
        if (!sh2nc_run_branch_latch_fixture(&sh2nc_branch_latch_fixtures[index])) return 0;
    }
    return sh2nc_run_branch_fetch_refusal(UINT32_C(0x06004021),
                                          VS_GUEST_FAULT_FETCH_ALIGNMENT,
                                          "JMP misaligned target") &&
           sh2nc_run_branch_fetch_refusal(UINT32_C(0x08000000), VS_GUEST_FAULT_FETCH_RANGE,
                                          "JMP unmapped target");
}

static void sh2nc_store_fixture_value(vs_instance *instance, uint32_t address, uint32_t width,
                                      uint32_t value)
{
    if (width == UINT32_C(2)) sh2nc_store_u16(instance, address, (uint16_t)value);
    else sh2nc_store_u32(instance, address, value);
}

static int sh2nc_run_pc_relative_slot_fixture(const sh2nc_pc_slot_fixture *fixture)
{
    uint8_t image[UINT8_C(0x80)] = {0};
    const uint32_t target = SH2NC_BASE + fixture->target_offset;
    const uint32_t slot_pc = SH2NC_BASE + UINT32_C(2);
    vs_instance *instance = NULL;
    vs_instance *combined = NULL;
    vs_advance_result result = {0};
    vs_advance_result combined_result = {0};
    uint64_t split_ticks = 0U;
    uint64_t split_instructions = 0U;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", fixture->name);
        goto done;
    }
    if ((uint32_t)vs_sh2_decode(fixture->opcode).form != (uint32_t)fixture->form) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s fixture decode mismatch\n", fixture->name);
        goto done;
    }
    sh2nc_store_u16(instance, SH2NC_BASE, UINT16_C(0x432b)); /* JMP @R3 */
    sh2nc_store_fixture_value(instance, SH2NC_BASE + fixture->ordinary_base_decoy_offset,
                              fixture->data_width, fixture->ordinary_base_decoy_value);
    sh2nc_store_fixture_value(instance, SH2NC_BASE + fixture->data_address_offset,
                              fixture->data_width, fixture->data_value);
    sh2nc_store_u16(instance, slot_pc, fixture->opcode);
    instance->cpus[0].pc = SH2NC_BASE;
    instance->cpus[0].sr = UINT32_C(0x000003f2);
    instance->cpus[0].registers[3] = target;
    instance->cpus[0].registers[fixture->destination_register] = UINT32_C(0xdeadbeef);

    if (!sh2nc_clone_profile6_guest(instance, &combined) ||
        vs_instance_advance(combined, UINT64_C(2), &combined_result) != VS_OK ||
        !sh2nc_run_zero_budget(instance, fixture->name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) {
        goto done;
    }
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (!sh2nc_equal_u32(fixture->name, "branch PC", instance->cpus[0].pc,
                         SH2NC_BASE + UINT32_C(2)) ||
        !sh2nc_equal_u32(fixture->name, "branch target", instance->cpus[0].delay_target, target) ||
        !sh2nc_equal_u32(fixture->name, "branch pending", instance->cpus[0].delay_pending,
                         UINT32_C(1))) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (!sh2nc_run_zero_budget(instance, fixture->name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (!sh2nc_equal_u32(fixture->name, "slot fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(fixture->name, "target-derived value",
                         instance->cpus[0].registers[fixture->destination_register],
                         fixture->expected_value) ||
        !sh2nc_equal_u32(fixture->name, "committed target", instance->cpus[0].pc, target) ||
        !sh2nc_equal_u32(fixture->name, "cleared pending", instance->cpus[0].delay_pending,
                         UINT32_C(0))) {
        goto done;
    }
    if (!sh2nc_check_partition_equivalence(fixture->name, combined, &combined_result, instance,
                                           &result, split_ticks, split_instructions)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    if (combined != NULL && vs_instance_destroy(&combined) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_pc_relative_slot_refusal(uint32_t target, uint16_t opcode,
                                              uint32_t destination_register,
                                              uint32_t fault_address, const char *name)
{
    uint8_t image[UINT8_C(0x10)] = {0};
    const uint32_t slot_pc = SH2NC_BASE + UINT32_C(2);
    vs_instance *instance = NULL;
    vs_instance *combined = NULL;
    vs_advance_result result = {0};
    vs_advance_result combined_result = {0};
    sh2nc_architecture before_slot;
    uint64_t split_ticks = 0U;
    uint64_t split_instructions = 0U;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", name);
        goto done;
    }
    sh2nc_store_u16(instance, SH2NC_BASE, UINT16_C(0x432b)); /* JMP @R3 */
    sh2nc_store_u16(instance, slot_pc, opcode);
    instance->cpus[0].registers[3] = target;
    instance->cpus[0].registers[destination_register] = UINT32_C(0xdeadbeef);
    if (!sh2nc_clone_profile6_guest(instance, &combined) ||
        vs_instance_advance(combined, UINT64_C(2), &combined_result) != VS_OK ||
        !sh2nc_run_zero_budget(instance, name) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) {
        goto done;
    }
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (!sh2nc_equal_u32(name, "branch latches refusal slot", instance->cpus[0].delay_pending,
                         UINT32_C(1)) ||
        !sh2nc_equal_u32(name, "slot PC", instance->cpus[0].pc, slot_pc)) {
        goto done;
    }
    sh2nc_capture_architecture(&instance->cpus[0], &before_slot);
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (!sh2nc_equal_u32(name, "target-derived refusal", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_equal_u32(name, "fault PC", result.fault_pc, slot_pc) ||
        !sh2nc_equal_u32(name, "fault address", result.fault_address, fault_address) ||
        !sh2nc_equal_u32(name, "refused load preserves CPU", instance->cpus[0].pc, before_slot.pc) ||
        !sh2nc_equal_u32(name, "refused load preserves destination",
                         instance->cpus[0].registers[destination_register], UINT32_C(0xdeadbeef)) ||
        !sh2nc_check_architecture(name, &instance->cpus[0], &before_slot)) {
        goto done;
    }
    if (!sh2nc_check_partition_equivalence(name, combined, &combined_result, instance, &result,
                                           split_ticks, split_instructions)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    if (combined != NULL && vs_instance_destroy(&combined) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_slot_sleep(void)
{
    uint8_t image[UINT8_C(0x60)] = {0};
    const uint32_t target = SH2NC_BASE + UINT32_C(0x40);
    vs_instance *instance = NULL;
    vs_instance *combined = NULL;
    vs_advance_result result = {0};
    vs_advance_result combined_result = {0};
    uint64_t split_ticks = 0U;
    uint64_t split_instructions = 0U;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: SLEEP slot setup failed\n", stderr);
        goto done;
    }
    sh2nc_store_u16(instance, SH2NC_BASE, UINT16_C(0x432b)); /* JMP @R3 */
    sh2nc_store_u16(instance, SH2NC_BASE + UINT32_C(2), UINT16_C(0x001b)); /* SLEEP */
    instance->cpus[0].registers[3] = target;
    if (!sh2nc_clone_profile6_guest(instance, &combined) ||
        vs_instance_advance(combined, UINT64_C(3), &combined_result) != VS_OK ||
        !sh2nc_run_zero_budget(instance, "SLEEP in a branch slot") ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) {
        goto done;
    }
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    result = (vs_advance_result){0};
    if (!sh2nc_run_zero_budget(instance, "SLEEP in a branch slot") ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK) goto done;
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (!sh2nc_equal_u32("SLEEP in a branch slot", "committed target PC",
                         instance->cpus[0].pc, target) ||
        !sh2nc_equal_u32("SLEEP in a branch slot", "sticky wait",
                         instance->cpus[0].waiting_for_interrupt, UINT32_C(1)) ||
        !sh2nc_equal_u32("SLEEP in a branch slot", "cleared branch state",
                         instance->cpus[0].delay_pending, UINT32_C(0))) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("SLEEP remains waiting", "terminal reason",
                         (uint32_t)result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) ||
        !sh2nc_equal_result_u64("SLEEP remains waiting", "no consumed tick",
                                result.consumed_ticks, UINT64_C(0)) ||
        !sh2nc_equal_u32("SLEEP remains waiting", "PC unchanged", instance->cpus[0].pc,
                         target)) {
        goto done;
    }
    if (!sh2nc_check_partition_equivalence("SLEEP in a branch slot", combined,
                                           &combined_result, instance, &result, split_ticks,
                                           split_instructions)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    if (combined != NULL && vs_instance_destroy(&combined) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_pc_relative_slots(void)
{
    for (size_t index = 0U;
         index < sizeof sh2nc_pc_slot_fixtures / sizeof sh2nc_pc_slot_fixtures[0]; ++index) {
        if (!sh2nc_run_pc_relative_slot_fixture(&sh2nc_pc_slot_fixtures[index])) return 0;
    }
    if (!sh2nc_run_pc_relative_slot_refusal(UINT32_C(0x060ffe04), UINT16_C(0x91ff),
                                             UINT32_C(1), UINT32_C(0x06100004),
                                             "slot MOV.W target read range")) return 0;
    if (!sh2nc_run_pc_relative_slot_refusal(UINT32_C(0x060ffc04), UINT16_C(0xd2ff),
                                             UINT32_C(2), UINT32_C(0x06100000),
                                             "slot MOV.L target read range")) return 0;
    return sh2nc_run_slot_sleep();
}

static int sh2nc_append_instruction(uint16_t *words, size_t capacity, size_t *count,
                                   uint16_t word)
{
    if (*count >= capacity) return 0;
    words[*count] = word;
    *count += 1U;
    return 1;
}

static int64_t sh2nc_signed_bits32(uint32_t bits)
{
    int64_t value = (int64_t)bits;

    if ((bits & UINT32_C(0x80000000)) != 0U) value -= INT64_C(4294967296);
    return value;
}

static int sh2nc_run_division_sequence(const sh2nc_division_case *vector)
{
    static const uint16_t signed_prefix[] = {
        UINT16_C(0x6323), /* MOV R2,R3 */
        UINT16_C(0x4324), /* ROTCL R3 */
        UINT16_C(0x311a), /* SUBC R1,R1 */
        UINT16_C(0x233a), /* XOR R3,R3 */
        UINT16_C(0x323a), /* SUBC R3,R2 */
        UINT16_C(0x2107)  /* DIV0S R0,R1 */
    };
    const size_t instruction_capacity = 72U;
    uint16_t words[72];
    uint8_t image[72U * 2U];
    size_t word_count = 0U;
    uint32_t expected_quotient;
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    int passed = 0;

    if (vector->signed_division != 0U) {
        const int64_t dividend = sh2nc_signed_bits32(vector->dividend);
        const int64_t divisor = sh2nc_signed_bits32(vector->divisor);

        if (vector->divisor == UINT32_C(0) ||
            (vector->dividend == UINT32_C(0x80000000) && vector->divisor == UINT32_MAX)) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: %s violates the host quotient domain\n",
                          vector->name);
            return 0;
        }
        expected_quotient = (uint32_t)(dividend / divisor);
        if (word_count + sizeof signed_prefix / sizeof signed_prefix[0] > instruction_capacity) {
            return 0;
        }
        for (size_t index = 0U; index < sizeof signed_prefix / sizeof signed_prefix[0]; ++index) {
            if (!sh2nc_append_instruction(words, instruction_capacity, &word_count,
                                          signed_prefix[index])) return 0;
        }
    } else {
        if (vector->divisor == UINT32_C(0)) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: %s has a zero unsigned divisor\n",
                          vector->name);
            return 0;
        }
        expected_quotient = vector->dividend / vector->divisor;
        if (!sh2nc_append_instruction(words, instruction_capacity, &word_count, UINT16_C(0x0019))) {
            return 0;
        }
    }

    if (expected_quotient != vector->expected_quotient) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s host quotient table mismatch\n",
                      vector->name);
        return 0;
    }
    for (uint32_t step = 0U; step < UINT32_C(32); ++step) {
        if (!sh2nc_append_instruction(words, instruction_capacity, &word_count, UINT16_C(0x4224)) ||
            !sh2nc_append_instruction(words, instruction_capacity, &word_count, UINT16_C(0x3104))) {
            return 0;
        }
    }
    if (!sh2nc_append_instruction(words, instruction_capacity, &word_count, UINT16_C(0x4224))) {
        return 0;
    }
    if (vector->signed_division != 0U &&
        !sh2nc_append_instruction(words, instruction_capacity, &word_count, UINT16_C(0x323e))) {
        return 0;
    }
    for (size_t index = 0U; index < word_count; ++index) {
        image[index * 2U] = (uint8_t)(words[index] >> 8U);
        image[index * 2U + 1U] = (uint8_t)words[index];
    }

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s create failed\n", vector->name);
        goto done;
    }
    if (vs_instance_load_direct(instance, image, word_count * 2U, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s load failed\n", vector->name);
        goto done;
    }
    instance->cpus[0].registers[0] = vector->divisor;
    instance->cpus[0].registers[1] = UINT32_C(0);
    instance->cpus[0].registers[2] = vector->dividend;
    instance->cpus[0].registers[3] = UINT32_C(0);
    instance->cpus[0].sr = UINT32_C(0x000003f2);

    if (vs_instance_advance(instance, (uint64_t)word_count, &result) != VS_OK ||
        !sh2nc_equal_result_u64(vector->name, "requested_ticks", result.requested_ticks,
                                (uint64_t)word_count) ||
        !sh2nc_equal_result_u64(vector->name, "consumed_ticks", result.consumed_ticks,
                                (uint64_t)word_count) ||
        !sh2nc_equal_result_u64(vector->name, "consumed_instructions",
                                result.consumed_instructions, (uint64_t)word_count) ||
        !sh2nc_equal_u32(vector->name, "stop_reason", (uint32_t)result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_BUDGET_EXHAUSTED) ||
        !sh2nc_equal_u32(vector->name, "fault_kind", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(vector->name, "PC", instance->cpus[0].pc,
                         SH2NC_BASE + (uint32_t)(word_count * 2U)) ||
        !sh2nc_equal_u32(vector->name, "R0 divisor", instance->cpus[0].registers[0],
                         vector->divisor) ||
        !sh2nc_equal_u32(vector->name, "R2 quotient", instance->cpus[0].registers[2],
                         expected_quotient)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_division_sequences(void)
{
    for (size_t index = 0U;
         index < sizeof sh2nc_division_cases / sizeof sh2nc_division_cases[0]; ++index) {
        if (!sh2nc_run_division_sequence(&sh2nc_division_cases[index])) return 0;
    }
    return 1;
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
    const uint32_t sr = expect_zero ? UINT32_C(0x000000f0) : UINT32_C(0x000003f3);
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
    cpu->interrupt_inhibit_next = UINT32_C(1);
    if (!sh2nc_check_special_registers("reset prestate", cpu, 0)) goto done;
    if (vs_instance_reset(instance) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: reset failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    if (!sh2nc_check_special_registers("reset poststate", cpu, 1) ||
        !sh2nc_equal_u32("reset poststate", "PC", cpu->pc, UINT32_C(0)) ||
        !sh2nc_equal_u32("reset poststate", "R15", cpu->registers[15], UINT32_C(0)) ||
        !sh2nc_equal_u32("reset poststate", "interrupt inhibit", cpu->interrupt_inhibit_next,
                         UINT32_C(0))) {
        goto done;
    }
    for (size_t index = 0U; index < 15U; ++index) {
        if (!sh2nc_equal_u32("reset poststate", "R0-R14", cpu->registers[index], UINT32_C(0))) goto done;
    }

    sh2nc_seed_special_registers(cpu);
    cpu->interrupt_inhibit_next = UINT32_C(1);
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
    if (!sh2nc_equal_u32("direct-load poststate", "interrupt inhibit",
                         cpu->interrupt_inhibit_next, UINT32_C(0))) goto done;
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

static void sh2nc_store_u32(vs_instance *instance, uint32_t address, uint32_t value)
{
    write_u32_be(instance->direct_load_ram + (address - SH2NC_MEMORY_BASE), value);
}

static uint8_t *sh2nc_sweep_ram(vs_instance *instance, uint32_t address)
{
    if (address < SH2NC_MEMORY_BASE ||
        (uint64_t)(address - SH2NC_MEMORY_BASE) >= VS_DIRECT_LOAD_RAM_CAPACITY) return NULL;
    return instance->direct_load_ram + (address - SH2NC_MEMORY_BASE);
}

static int sh2nc_sweep_guard(const vs_instance *instance, uint32_t address, size_t size,
                             uint8_t expected, uint32_t word, vs_sh2_form form,
                             const char *name)
{
    const uint8_t *bytes;

    if (address < SH2NC_MEMORY_BASE ||
        (uint64_t)(address - SH2NC_MEMORY_BASE) + size > VS_DIRECT_LOAD_RAM_CAPACITY) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: sweep word=0x%04x form=%s invalid %s guard\n",
                      (unsigned)word, sh2nc_form_names[form], name);
        return 0;
    }
    bytes = instance->direct_load_ram + (address - SH2NC_MEMORY_BASE);
    for (size_t index = 0U; index < size; ++index) {
        if (bytes[index] != expected) {
            (void)fprintf(stderr,
                          "sh2_noncontrol_contract: sweep word=0x%04x form=%s changed %s guard at +%zu\n",
                          (unsigned)word, sh2nc_form_names[form], name, index);
            return 0;
        }
    }
    return 1;
}

static void sh2nc_sweep_seed_memory(vs_instance *instance, uint16_t word)
{
    const uint32_t scratch_end = SH2NC_SWEEP_SCRATCH_START +
                                 (uint32_t)SH2NC_SWEEP_SCRATCH_SIZE;
    const uint32_t exception_frame = SH2NC_SWEEP_EXCEPTION_SP - UINT32_C(8);
    uint8_t *const opcode = sh2nc_sweep_ram(instance, SH2NC_BASE);
    uint8_t *const scratch = sh2nc_sweep_ram(instance, SH2NC_SWEEP_SCRATCH_START);
    uint8_t *const exception_bytes = sh2nc_sweep_ram(instance, exception_frame);
    uint8_t *const rte_bytes = sh2nc_sweep_ram(instance, SH2NC_SWEEP_RTE_SP);

    (void)memset(sh2nc_sweep_ram(instance, SH2NC_SWEEP_SCRATCH_START -
                                 (uint32_t)SH2NC_SWEEP_GUARD_BYTES), 0xc7,
                 SH2NC_SWEEP_GUARD_BYTES);
    (void)memset(scratch, 0xa5, SH2NC_SWEEP_SCRATCH_SIZE);
    (void)memset(sh2nc_sweep_ram(instance, scratch_end), 0xc7, SH2NC_SWEEP_GUARD_BYTES);
    (void)memset(sh2nc_sweep_ram(instance, exception_frame -
                                 (uint32_t)SH2NC_SWEEP_GUARD_BYTES), 0xc7,
                 SH2NC_SWEEP_GUARD_BYTES);
    (void)memset(exception_bytes, 0x5a, 8U);
    (void)memset(sh2nc_sweep_ram(instance, SH2NC_SWEEP_EXCEPTION_SP), 0xc7,
                 SH2NC_SWEEP_GUARD_BYTES);
    (void)memset(sh2nc_sweep_ram(instance, SH2NC_SWEEP_RTE_SP -
                                 (uint32_t)SH2NC_SWEEP_GUARD_BYTES), 0xc7,
                 SH2NC_SWEEP_GUARD_BYTES);
    (void)memset(rte_bytes, 0x6b, 8U);
    (void)memset(sh2nc_sweep_ram(instance, SH2NC_SWEEP_RTE_SP + UINT32_C(8)), 0xc7,
                 SH2NC_SWEEP_GUARD_BYTES);
    sh2nc_store_u32(instance, SH2NC_SWEEP_RTE_SP, SH2NC_SWEEP_RTE_PC);
    sh2nc_store_u32(instance, SH2NC_SWEEP_RTE_SP + UINT32_C(4), SH2NC_SWEEP_RTE_SR);
    opcode[0] = (uint8_t)(word >> 8U);
    opcode[1] = (uint8_t)word;
}

static void sh2nc_sweep_seed_index_pair(vs_cpu *cpu, uint8_t index_register,
                                        uint8_t base_register)
{
    if (index_register == base_register) {
        /* Both encoded operands name R0: twice a half-address reaches RAM. */
        cpu->registers[index_register] = SH2NC_SWEEP_DATA_BASE / UINT32_C(2);
    } else {
        cpu->registers[index_register] = UINT32_C(0);
        cpu->registers[base_register] = SH2NC_SWEEP_DATA_BASE;
    }
}

static void sh2nc_sweep_seed_cpu(vs_cpu *cpu, uint16_t word, vs_sh2_insn insn)
{
    (void)memset(cpu, 0, sizeof *cpu);
    for (size_t index = 0U; index < 16U; ++index)
        cpu->registers[index] = SH2NC_SWEEP_DATA_BASE;
    cpu->pc = SH2NC_BASE;
    cpu->sr = UINT32_C(0x000003f3);
    cpu->gbr = SH2NC_SWEEP_DATA_BASE;
    cpu->vbr = SH2NC_SWEEP_VECTOR_BASE;
    cpu->mach = UINT32_C(0x13579bdf);
    cpu->macl = UINT32_C(0x2468ace0);
    cpu->pr = SH2NC_BASE + UINT32_C(0x280);

    switch (insn.form) {
    case VS_SH2_FORM_MOV_B_RM_AT_R0_RN:
    case VS_SH2_FORM_MOV_W_RM_AT_R0_RN:
    case VS_SH2_FORM_MOV_L_RM_AT_R0_RN:
        sh2nc_sweep_seed_index_pair(cpu, 0U, insn.n);
        break;
    case VS_SH2_FORM_MOV_B_AT_R0_RM_RN:
    case VS_SH2_FORM_MOV_W_AT_R0_RM_RN:
    case VS_SH2_FORM_MOV_L_AT_R0_RM_RN:
        sh2nc_sweep_seed_index_pair(cpu, 0U, insn.m);
        break;
    case VS_SH2_FORM_AND_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_OR_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_XOR_B_IMM_AT_R0_GBR:
    case VS_SH2_FORM_TST_B_IMM_AT_R0_GBR:
        cpu->registers[0] = UINT32_C(0);
        break;
    case VS_SH2_FORM_MOV_B_R0_AT_DISP_GBR:
    case VS_SH2_FORM_MOV_W_R0_AT_DISP_GBR:
    case VS_SH2_FORM_MOV_L_R0_AT_DISP_GBR:
        cpu->registers[0] = UINT32_C(0x5a);
        break;
    default:
        break;
    }

    if (insn.form == VS_SH2_FORM_TRAPA_IMM || insn.form == VS_SH2_FORM_INVALID) {
        cpu->registers[15] = SH2NC_SWEEP_EXCEPTION_SP;
    } else if (insn.form == VS_SH2_FORM_RTE) {
        cpu->registers[15] = SH2NC_SWEEP_RTE_SP;
    }
    (void)word;
}

static int sh2nc_sweep_check_word(vs_instance *instance, uint32_t word,
                                  vs_sh2_insn decoded, const vs_advance_result *result)
{
    const int invalid = decoded.form == VS_SH2_FORM_INVALID;
    const vs_cpu *const cpu = &instance->cpus[0];
    const uint32_t exception_frame = SH2NC_SWEEP_EXCEPTION_SP - UINT32_C(8);
    char case_name[64];
    const vs_advance_stop_reason expected_stop = decoded.form == VS_SH2_FORM_SLEEP ?
        VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT : VS_ADVANCE_STOP_BUDGET_EXHAUSTED;

    (void)snprintf(case_name, sizeof case_name, "sweep word=0x%04x form=%s",
                   (unsigned)word, sh2nc_form_names[decoded.form]);
    if (!sh2nc_equal_result_u64(case_name, "requested ticks", result->requested_ticks,
                                UINT64_C(1)) ||
        !sh2nc_equal_result_u64(case_name, "ticks", result->consumed_ticks, UINT64_C(1)) ||
        !sh2nc_equal_result_u64(case_name, "instructions", result->consumed_instructions,
                                UINT64_C(1)) ||
        !sh2nc_equal_result_u64(case_name, "total ticks", result->total_ticks, UINT64_C(1)) ||
        !sh2nc_equal_result_u64(case_name, "total instructions", result->total_instructions,
                                UINT64_C(1)) ||
        !sh2nc_equal_u32(case_name, "stop reason", (uint32_t)result->stop_reason,
                         (uint32_t)expected_stop) ||
        !sh2nc_equal_u32(case_name, "result fault", (uint32_t)result->fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(case_name, "instance fault", (uint32_t)instance->fault.kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u64(case_name, "diagnostic tick", instance->diagnostic_ticks, UINT64_C(1)) ||
        !sh2nc_equal_u64(case_name, "instruction counter", instance->instructions, UINT64_C(1))) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: all-word dispatch failed for 0x%04x (%s)\n",
                      (unsigned)word, sh2nc_form_names[decoded.form]);
        return 0;
    }

    if (invalid || decoded.form == VS_SH2_FORM_TRAPA_IMM) {
        const uint32_t expected_pc = invalid ? SH2NC_BASE : SH2NC_BASE + UINT32_C(2);
        const uint32_t expected_vector = invalid ? SH2NC_SWEEP_VECTOR_BASE + UINT32_C(0x10) :
            SH2NC_SWEEP_VECTOR_BASE + (uint32_t)decoded.imm * UINT32_C(4);

        if (!sh2nc_equal_u32(case_name, "exception handler", cpu->pc, SH2NC_SWEEP_HANDLER) ||
            !sh2nc_equal_u32(case_name, "exception SP", cpu->registers[15], exception_frame) ||
            !sh2nc_equal_u32(case_name, "exception SR", cpu->sr, UINT32_C(0x000003f3)) ||
            !sh2nc_equal_u32(case_name, "exception delay state", cpu->delay_pending,
                             UINT32_C(0)) ||
            !sh2nc_equal_u32(case_name, "exception interrupt inhibit",
                             cpu->interrupt_inhibit_next, UINT32_C(0)) ||
            !sh2nc_equal_u32(case_name, "saved exception PC",
                             read_u32_be(instance->direct_load_ram +
                                 (exception_frame - SH2NC_MEMORY_BASE)), expected_pc) ||
            !sh2nc_equal_u32(case_name, "saved exception SR",
                             read_u32_be(instance->direct_load_ram +
                                 (exception_frame + UINT32_C(4) - SH2NC_MEMORY_BASE)),
                             UINT32_C(0x000003f3)) ||
            !sh2nc_equal_u32(case_name, "exception vector source", cpu->vbr,
                             SH2NC_SWEEP_VECTOR_BASE) || expected_vector < SH2NC_MEMORY_BASE ||
            (uint64_t)(expected_vector - SH2NC_MEMORY_BASE) + UINT64_C(4) >
                VS_DIRECT_LOAD_RAM_CAPACITY ||
            read_u32_be(instance->direct_load_ram + (expected_vector - SH2NC_MEMORY_BASE)) !=
                SH2NC_SWEEP_HANDLER) {
            (void)fprintf(stderr,
                          "sh2_noncontrol_contract: all-word exception entry failed for 0x%04x (%s)\n",
                          (unsigned)word, sh2nc_form_names[decoded.form]);
            return 0;
        }
    }
    if (!invalid && decoded.form != VS_SH2_FORM_TRAPA_IMM &&
        (!sh2nc_equal_u32(case_name, "untouched exception frame PC",
                          read_u32_be(instance->direct_load_ram +
                              (exception_frame - SH2NC_MEMORY_BASE)), UINT32_C(0x5a5a5a5a)) ||
         !sh2nc_equal_u32(case_name, "untouched exception frame SR",
                          read_u32_be(instance->direct_load_ram +
                              (exception_frame + UINT32_C(4) - SH2NC_MEMORY_BASE)),
                          UINT32_C(0x5a5a5a5a)))) {
        return 0;
    }
    if (decoded.form == VS_SH2_FORM_RTE) {
        if (!sh2nc_equal_u32(case_name, "RTE physical PC", cpu->pc, SH2NC_BASE + UINT32_C(2)) ||
            !sh2nc_equal_u32(case_name, "RTE pending slot", cpu->delay_pending, UINT32_C(1)) ||
            !sh2nc_equal_u32(case_name, "RTE target", cpu->delay_target, SH2NC_SWEEP_RTE_PC) ||
            !sh2nc_equal_u32(case_name, "RTE SP", cpu->registers[15],
                             SH2NC_SWEEP_RTE_SP + UINT32_C(8)) ||
            !sh2nc_equal_u32(case_name, "RTE restored SR", cpu->sr,
                             SH2NC_SWEEP_RTE_SR & VS_SH2_SR_WRITABLE) ||
            !sh2nc_equal_u32(case_name, "RTE interrupt inhibit",
                             cpu->interrupt_inhibit_next, UINT32_C(1)) ||
            !sh2nc_equal_u32(case_name, "RTE PC operand",
                             read_u32_be(instance->direct_load_ram +
                                 (SH2NC_SWEEP_RTE_SP - SH2NC_MEMORY_BASE)), SH2NC_SWEEP_RTE_PC) ||
            !sh2nc_equal_u32(case_name, "RTE SR operand",
                             read_u32_be(instance->direct_load_ram +
                                 (SH2NC_SWEEP_RTE_SP + UINT32_C(4) - SH2NC_MEMORY_BASE)),
                             SH2NC_SWEEP_RTE_SR)) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: all-word RTE state failed for 0x%04x\n",
                          (unsigned)word);
            return 0;
        }
    }
    if (!sh2nc_equal_u32(case_name, "RTE PC operand remains distinct",
                         read_u32_be(instance->direct_load_ram +
                             (SH2NC_SWEEP_RTE_SP - SH2NC_MEMORY_BASE)), SH2NC_SWEEP_RTE_PC) ||
        !sh2nc_equal_u32(case_name, "RTE SR operand remains distinct",
                         read_u32_be(instance->direct_load_ram +
                             (SH2NC_SWEEP_RTE_SP + UINT32_C(4) - SH2NC_MEMORY_BASE)),
                         SH2NC_SWEEP_RTE_SR)) {
        return 0;
    }

    if (!sh2nc_sweep_guard(instance, SH2NC_SWEEP_SCRATCH_START -
                           (uint32_t)SH2NC_SWEEP_GUARD_BYTES, SH2NC_SWEEP_GUARD_BYTES,
                           0xc7U, word, decoded.form, "scratch before") ||
        !sh2nc_sweep_guard(instance, SH2NC_SWEEP_SCRATCH_START +
                           (uint32_t)SH2NC_SWEEP_SCRATCH_SIZE, SH2NC_SWEEP_GUARD_BYTES,
                           0xc7U, word, decoded.form, "scratch after") ||
        !sh2nc_sweep_guard(instance, exception_frame - (uint32_t)SH2NC_SWEEP_GUARD_BYTES,
                           SH2NC_SWEEP_GUARD_BYTES, 0xc7U, word, decoded.form,
                           "exception frame before") ||
        !sh2nc_sweep_guard(instance, SH2NC_SWEEP_EXCEPTION_SP, SH2NC_SWEEP_GUARD_BYTES,
                           0xc7U, word, decoded.form, "exception frame after") ||
        !sh2nc_sweep_guard(instance, SH2NC_SWEEP_RTE_SP - (uint32_t)SH2NC_SWEEP_GUARD_BYTES,
                           SH2NC_SWEEP_GUARD_BYTES, 0xc7U, word, decoded.form, "RTE before") ||
        !sh2nc_sweep_guard(instance, SH2NC_SWEEP_RTE_SP + UINT32_C(8),
                           SH2NC_SWEEP_GUARD_BYTES, 0xc7U, word, decoded.form, "RTE after")) {
        return 0;
    }
    return 1;
}

static int sh2nc_equal_u64(const char *case_name, const char *field, uint64_t actual,
                           uint64_t expected)
{
    if (actual == expected) return 1;
    (void)fprintf(stderr, "sh2_noncontrol_contract: %s %s expected=%" PRIu64
                  " actual=%" PRIu64 "\n", case_name, field, expected, actual);
    return 0;
}

static int sh2nc_run_word_sweep(void)
{
    static const uint8_t image[] = {UINT8_C(0x00), UINT8_C(0x09)};
    uint8_t seen[SH2NC_SWEEP_WORDS / UINT32_C(8)] = {0};
    vs_instance *instance = NULL;
    size_t valid = 0U;
    size_t invalid = 0U;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: all-word sweep setup failed\n", stderr);
        goto done;
    }
    if (instance->graphics_work.job != VS_GRAPHICS_JOB_IDLE) {
        (void)fputs("sh2_noncontrol_contract: all-word sweep requires an idle graphics profile\n",
                    stderr);
        goto done;
    }
    for (uint32_t vector = 0U; vector < UINT32_C(256); ++vector) {
        sh2nc_store_u32(instance, SH2NC_SWEEP_VECTOR_BASE + vector * UINT32_C(4),
                        SH2NC_SWEEP_HANDLER);
    }

    for (uint32_t word = 0U; word < SH2NC_SWEEP_WORDS; ++word) {
        const uint8_t mask = (uint8_t)(UINT8_C(1) << (word & UINT32_C(7)));
        const size_t byte_index = (size_t)(word >> 3U);
        const vs_sh2_insn decoded = vs_sh2_decode((uint16_t)word);
        vs_advance_result result = {0};

        if ((seen[byte_index] & mask) != 0U || decoded.form >= VS_SH2_FORM_COUNT) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: duplicate or unknown word 0x%04x\n",
                          (unsigned)word);
            goto done;
        }
        seen[byte_index] = (uint8_t)(seen[byte_index] | mask);
        if (decoded.form == VS_SH2_FORM_INVALID) invalid += 1U;
        else valid += 1U;

        sh2nc_sweep_seed_memory(instance, (uint16_t)word);
        sh2nc_sweep_seed_cpu(&instance->cpus[0], (uint16_t)word, decoded);
        (void)memset(&instance->cpus[1], 0, sizeof instance->cpus[1]);
        instance->diagnostic_ticks = UINT64_C(0);
        instance->instructions = UINT64_C(0);
        instance->fault = (vs_guest_fault){0};
        instance->fault_cpu = UINT32_C(0);
        instance->data_access_fault = VS_GUEST_FAULT_NONE;
        instance->data_fault_address = UINT32_C(0);
        instance->graphics_work.last_device_units = UINT64_C(0);
        if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
            !sh2nc_sweep_check_word(instance, word, decoded, &result)) {
            if (result.fault_kind != VS_GUEST_FAULT_NONE) {
                (void)fprintf(stderr,
                              "sh2_noncontrol_contract: all-word sweep refused valid/invalid word=0x%04x form=%s fault=%u address=0x%08x\n",
                              (unsigned)word, sh2nc_form_names[decoded.form],
                              (unsigned)result.fault_kind, result.fault_address);
            }
            goto done;
        }
    }

    for (size_t index = 0U; index < sizeof seen; ++index) {
        if (seen[index] != UINT8_MAX) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: sweep word bitmap incomplete at byte %zu\n",
                          index);
            goto done;
        }
    }
    if (valid != 53752U || invalid != 11784U || valid + invalid != SH2NC_SWEEP_WORDS) {
        (void)fprintf(stderr,
                      "sh2_noncontrol_contract: sweep totals valid=%zu invalid=%zu total=%zu\n",
                      valid, invalid, valid + invalid);
        goto done;
    }
    (void)printf("sh2_noncontrol_contract: dispatched words valid=%zu invalid=%zu total=%zu\n",
                  valid, invalid, valid + invalid);
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static void sh2nc_store_u16(vs_instance *instance, uint32_t address, uint16_t value)
{
    uint8_t *const bytes = instance->direct_load_ram + (address - SH2NC_MEMORY_BASE);
    bytes[0] = (uint8_t)(value >> 8U);
    bytes[1] = (uint8_t)value;
}

typedef struct {
    const char *name;
    uint16_t opcode;
    vs_sh2_form form;
} sh2nc_slot_illegal_case;

/* Encodings are literal SH-2 instruction words from the SH-2 software manual
 * instruction formats; keeping each form here prevents the decoder from
 * generating the very opcode whose dispatch behavior is under test. */
static const sh2nc_slot_illegal_case sh2nc_slot_illegal_cases[] = {
    {"INVALID", UINT16_C(0x0000), VS_SH2_FORM_INVALID},
    {"BT", UINT16_C(0x8900), VS_SH2_FORM_BT_DISP},
    {"BF", UINT16_C(0x8b00), VS_SH2_FORM_BF_DISP},
    {"BT/S", UINT16_C(0x8d00), VS_SH2_FORM_BT_S_DISP},
    {"BF/S", UINT16_C(0x8f00), VS_SH2_FORM_BF_S_DISP},
    {"BRA", UINT16_C(0xa000), VS_SH2_FORM_BRA_DISP},
    {"BRAF", UINT16_C(0x0323), VS_SH2_FORM_BRAF_RM},
    {"BSR", UINT16_C(0xb000), VS_SH2_FORM_BSR_DISP},
    {"BSRF", UINT16_C(0x0303), VS_SH2_FORM_BSRF_RM},
    {"JMP", UINT16_C(0x432b), VS_SH2_FORM_JMP_AT_RM},
    {"JSR", UINT16_C(0x430b), VS_SH2_FORM_JSR_AT_RM},
    {"RTS", UINT16_C(0x000b), VS_SH2_FORM_RTS},
    {"RTE", UINT16_C(0x002b), VS_SH2_FORM_RTE},
    {"TRAPA", UINT16_C(0xc305), VS_SH2_FORM_TRAPA_IMM}
};

static int sh2nc_run_slot_illegal_case(const sh2nc_slot_illegal_case *test_case)
{
    const uint32_t target = SH2NC_BASE + UINT32_C(0x20);
    const uint32_t handler = SH2NC_BASE + UINT32_C(0x40);
    const uint32_t vbr = SH2NC_BASE + UINT32_C(0x100);
    const uint32_t stack = SH2NC_BASE + UINT32_C(0x400);
    const uint32_t saved_sr = UINT32_C(0x000003f2); /* BT is false: T=0. */
    uint8_t image[UINT32_C(0x42)] = {0};
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    sh2nc_architecture expected;
    vs_cpu *cpu;
    int passed = 0;

    if (vs_sh2_decode(test_case->opcode).form != test_case->form) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s literal opcode form differs\n",
                      test_case->name);
        return 0;
    }
    image[0] = UINT8_C(0xa0); /* BRA to SH2NC_BASE+0x20 establishes a real slot. */
    image[1] = UINT8_C(0x0e);
    image[2] = (uint8_t)(test_case->opcode >> 8U);
    image[3] = (uint8_t)test_case->opcode;
    image[UINT32_C(0x40)] = UINT8_C(0xe0); /* Handler marker: MOV #0x5a,R0. */
    image[UINT32_C(0x41)] = UINT8_C(0x5a);
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", test_case->name);
        goto done;
    }
    cpu = &instance->cpus[0];
    for (size_t index = 0U; index < 16U; ++index) {
        cpu->registers[index] = UINT32_C(0x11000000) + (uint32_t)index * UINT32_C(0x101);
    }
    cpu->registers[3] = SH2NC_BASE + UINT32_C(0x80);
    cpu->registers[15] = stack;
    cpu->pc = SH2NC_BASE;
    cpu->sr = saved_sr;
    cpu->gbr = SH2NC_BASE + UINT32_C(0x90);
    cpu->vbr = vbr;
    cpu->mach = UINT32_C(0x13579bdf);
    cpu->macl = UINT32_C(0x2468ace0);
    cpu->pr = SH2NC_BASE + UINT32_C(0x60);
    cpu->delay_pending = UINT32_C(0);
    cpu->delay_target = UINT32_C(0);
    cpu->waiting_for_interrupt = UINT32_C(0);
    sh2nc_store_u32(instance, vbr + UINT32_C(0x18), handler);

    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(test_case->name, "branch setup pending", cpu->delay_pending,
                         UINT32_C(1)) ||
        !sh2nc_equal_u32(test_case->name, "branch setup target", cpu->delay_target, target)) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s failed to establish a branch slot\n",
                      test_case->name);
        goto done;
    }
    (void)memset(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U), 0x6d, 8U);
    expected = (sh2nc_architecture){0};
    sh2nc_capture_architecture(cpu, &expected);
    expected.pc = handler;
    expected.registers[15] = stack - UINT32_C(8);
    expected.delay_pending = UINT32_C(0);
    expected.delay_target = UINT32_C(0);
    expected.interrupt_inhibit_next = UINT32_C(0);
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_result_u64(test_case->name, "slot exception ticks", result.consumed_ticks,
                                UINT64_C(1)) ||
        !sh2nc_equal_u32(test_case->name, "slot exception fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_check_architecture(test_case->name, cpu, &expected) ||
        !sh2nc_equal_u32(test_case->name, "saved slot target",
                         read_u32_be(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U)),
                         target) ||
        !sh2nc_equal_u32(test_case->name, "saved slot SR",
                         read_u32_be(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 4U)),
                         saved_sr)) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s did not enter the slot vector cleanly\n",
                      test_case->name);
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(test_case->name, "handler marker", cpu->registers[0], UINT32_C(0x5a)) ||
        !sh2nc_equal_u32(test_case->name, "handler next PC", cpu->pc, handler + UINT32_C(2))) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s handler did not execute\n",
                      test_case->name);
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_general_illegal(void)
{
    uint8_t image[UINT32_C(0x42)] = {0};
    const uint32_t vbr = SH2NC_BASE + UINT32_C(0x100);
    const uint32_t handler = SH2NC_BASE + UINT32_C(0x40);
    const uint32_t stack = SH2NC_BASE + UINT32_C(0x400);
    const uint32_t saved_sr = UINT32_C(0x000003f2);
    vs_instance *instance = NULL;
    vs_advance_result result = {0};
    vs_cpu *cpu;
    int passed = 0;

    image[0] = UINT8_C(0x00); /* Undefined instruction word. */
    image[1] = UINT8_C(0x00);
    image[UINT32_C(0x40)] = UINT8_C(0xe0); /* Handler marker: MOV #0x5a,R0. */
    image[UINT32_C(0x41)] = UINT8_C(0x5a);
    if (vs_sh2_decode(UINT16_C(0x0000)).form != VS_SH2_FORM_INVALID ||
        vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: general illegal setup failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->registers[15] = stack;
    cpu->pc = SH2NC_BASE;
    cpu->sr = saved_sr;
    cpu->vbr = vbr;
    cpu->interrupt_inhibit_next = UINT32_C(1);
    sh2nc_store_u32(instance, vbr + UINT32_C(0x10), handler);
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_result_u64("general illegal", "ticks", result.consumed_ticks,
                                UINT64_C(1)) ||
        !sh2nc_equal_u32("general illegal", "fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32("general illegal", "PC", cpu->pc, handler) ||
        !sh2nc_equal_u32("general illegal", "successful exception clears inhibit",
                         cpu->interrupt_inhibit_next, UINT32_C(0)) ||
        !sh2nc_equal_u32("general illegal", "R15", cpu->registers[15], stack - UINT32_C(8)) ||
        !sh2nc_equal_u32("general illegal", "saved faulting PC",
                         read_u32_be(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U)),
                         SH2NC_BASE) ||
        !sh2nc_equal_u32("general illegal", "saved SR",
                         read_u32_be(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 4U)),
                         saved_sr)) {
        (void)fputs("sh2_noncontrol_contract: general illegal did not enter vector 4\n", stderr);
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("general illegal handler", "R0", cpu->registers[0], UINT32_C(0x5a))) {
        (void)fputs("sh2_noncontrol_contract: general illegal handler did not execute\n", stderr);
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_illegal_exceptions(void)
{
    if (!sh2nc_run_general_illegal()) return 0;
    for (size_t index = 0U;
         index < sizeof sh2nc_slot_illegal_cases / sizeof sh2nc_slot_illegal_cases[0]; ++index) {
        if (!sh2nc_run_slot_illegal_case(&sh2nc_slot_illegal_cases[index])) return 0;
    }
    return 1;
}

typedef struct {
    const char *name;
    uint32_t stack_pointer;
    uint32_t vbr;
    uint32_t expected_fault_kind;
    uint32_t expected_fault_address;
    uint32_t watch_address;
    size_t watch_size;
    uint32_t slot_illegal;
} sh2nc_exception_refusal_case;

static uint8_t *sh2nc_exception_watch_pointer(vs_instance *instance, uint32_t address, size_t size)
{
    if (window_valid(address, size, UINT32_C(0x06000000), VS_DIRECT_LOAD_RAM_CAPACITY))
        return instance->direct_load_ram + (address - UINT32_C(0x06000000));
    if (window_valid(address, size, UINT32_C(0x05d00000), sizeof instance->vdp1_registers))
        return instance->vdp1_registers + (address - UINT32_C(0x05d00000));
    if (window_valid(address, size, UINT32_C(0x05f80000), VDP2_REGISTER_CAPACITY))
        return instance->vdp2_registers + (address - UINT32_C(0x05f80000));
    return NULL;
}

static int sh2nc_run_exception_refusal_case(const sh2nc_exception_refusal_case *test_case)
{
    const uint32_t target = SH2NC_BASE + UINT32_C(0x20);
    const uint32_t handler = SH2NC_BASE + UINT32_C(0x40);
    const uint32_t vector_address = test_case->vbr +
                                   (test_case->slot_illegal != 0U ? UINT32_C(0x18) :
                                                                      UINT32_C(0x14));
    const uint16_t opcode = test_case->slot_illegal != 0U ? UINT16_C(0x0000) : UINT16_C(0xc305);
    uint8_t image[UINT32_C(0x42)] = {0};
    uint8_t before_bytes[16] = {0};
    uint8_t *watch = NULL;
    vs_instance *instance = NULL;
    vs_advance_result result = {0}, first_fault;
    sh2nc_architecture before;
    vs_cpu *cpu;
    int passed = 0;

    if (test_case->slot_illegal != 0U) {
        image[0] = UINT8_C(0xa0);
        image[1] = UINT8_C(0x0e);
        image[2] = (uint8_t)(opcode >> 8U);
        image[3] = (uint8_t)opcode;
    } else {
        image[0] = UINT8_C(0xc3);
        image[1] = UINT8_C(0x05);
    }
    image[UINT32_C(0x40)] = UINT8_C(0xe0);
    image[UINT32_C(0x41)] = UINT8_C(0x5a);
    if (test_case->watch_size > sizeof before_bytes ||
        vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", test_case->name);
        goto done;
    }
    cpu = &instance->cpus[0];
    for (size_t index = 0U; index < 16U; ++index) {
        cpu->registers[index] = UINT32_C(0x11000000) + (uint32_t)index * UINT32_C(0x101);
    }
    cpu->registers[15] = test_case->stack_pointer;
    cpu->pc = SH2NC_BASE;
    cpu->sr = UINT32_C(0x000003f2);
    cpu->gbr = SH2NC_BASE + UINT32_C(0x90);
    cpu->vbr = test_case->vbr;
    cpu->mach = UINT32_C(0x13579bdf);
    cpu->macl = UINT32_C(0x2468ace0);
    cpu->pr = SH2NC_BASE + UINT32_C(0x60);
    cpu->delay_pending = UINT32_C(0);
    cpu->delay_target = UINT32_C(0);
    cpu->interrupt_inhibit_next = UINT32_C(1);
    cpu->waiting_for_interrupt = UINT32_C(0);
    if (test_case->watch_size != 0U) {
        watch = sh2nc_exception_watch_pointer(instance, test_case->watch_address,
                                              test_case->watch_size);
        if (watch == NULL) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: %s watch range is not mapped\n",
                          test_case->name);
            goto done;
        }
        (void)memset(watch, 0x6d, test_case->watch_size);
        (void)memcpy(before_bytes, watch, test_case->watch_size);
    }
    if (vector_address >= SH2NC_MEMORY_BASE &&
        (uint64_t)vector_address + UINT64_C(4) <=
            (uint64_t)SH2NC_MEMORY_BASE + VS_DIRECT_LOAD_RAM_CAPACITY) {
        sh2nc_store_u32(instance, vector_address, handler);
    }
    if (test_case->slot_illegal != 0U) {
        if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
            !sh2nc_equal_u32(test_case->name, "pending slot before refusal",
                             cpu->delay_pending, UINT32_C(1)) ||
            !sh2nc_equal_u32(test_case->name, "latched target before refusal",
                             cpu->delay_target, target)) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: %s branch setup failed\n",
                          test_case->name);
            goto done;
        }
    }
    sh2nc_capture_architecture(cpu, &before);
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(test_case->name, "stop reason", (uint32_t)result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_GUEST_FAULT) ||
        !sh2nc_equal_result_u64(test_case->name, "consumed ticks", result.consumed_ticks,
                                UINT64_C(1)) ||
        !sh2nc_equal_result_u64(test_case->name, "consumed instructions",
                                result.consumed_instructions, UINT64_C(1)) ||
        !sh2nc_equal_u32(test_case->name, "fault kind", (uint32_t)result.fault_kind,
                         test_case->expected_fault_kind) ||
        !sh2nc_equal_u32(test_case->name, "fault PC valid", result.fault_pc_valid, UINT32_C(1)) ||
        !sh2nc_equal_u32(test_case->name, "fault opcode valid", result.fault_opcode_valid,
                         UINT32_C(1)) ||
        !sh2nc_equal_u32(test_case->name, "fault address valid", result.fault_address_valid,
                         UINT32_C(1)) ||
        !sh2nc_equal_u32(test_case->name, "fault address", result.fault_address,
                         test_case->expected_fault_address) ||
        !sh2nc_equal_u32(test_case->name, "fault PC", result.fault_pc,
                         before.pc) ||
        !sh2nc_equal_u32(test_case->name, "fault opcode", result.fault_opcode,
                         (uint32_t)opcode) ||
        !sh2nc_check_architecture(test_case->name, cpu, &before) ||
        (watch != NULL && memcmp(watch, before_bytes, test_case->watch_size) != 0)) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s changed state on exception refusal\n",
                      test_case->name);
        goto done;
    }
    first_fault = result;
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(test_case->name, "repeat stop reason", (uint32_t)result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_GUEST_FAULT) ||
        !sh2nc_equal_result_u64(test_case->name, "repeat consumed ticks", result.consumed_ticks,
                                UINT64_C(0)) ||
        !sh2nc_equal_u32(test_case->name, "repeat fault kind", (uint32_t)result.fault_kind,
                         (uint32_t)first_fault.fault_kind) ||
        !sh2nc_equal_u32(test_case->name, "repeat fault address", result.fault_address,
                         first_fault.fault_address) ||
        !sh2nc_equal_u32(test_case->name, "repeat fault PC", result.fault_pc,
                         first_fault.fault_pc) ||
        !sh2nc_equal_u32(test_case->name, "repeat fault opcode", result.fault_opcode,
                         first_fault.fault_opcode) ||
        !sh2nc_check_architecture(test_case->name, cpu, &before) ||
        (watch != NULL && memcmp(watch, before_bytes, test_case->watch_size) != 0)) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s terminal fault was not stable\n",
                      test_case->name);
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_exception_refusals(void)
{
    static const sh2nc_exception_refusal_case cases[] = {
        {"exception stack alignment", UINT32_C(0x06001002), SH2NC_BASE + UINT32_C(0x100),
         VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06000ffe), UINT32_C(0x06000ff8), 8U, 0U},
        {"exception high RAM edge", UINT32_C(0x06100004), SH2NC_BASE + UINT32_C(0x100),
         VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), UINT32_C(0x060ffffc), 4U, 0U},
        {"slot exception low RAM PC edge", UINT32_C(0x06000004), SH2NC_BASE + UINT32_C(0x100),
         VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x05fffffc), UINT32_C(0x06000000), 4U, 1U},
        {"VDP1 register longword refusal", UINT32_C(0x05d00004), SH2NC_BASE + UINT32_C(0x100),
         VS_GUEST_FAULT_GRAPHICS_CONFIGURATION, UINT32_C(0x05d00000), UINT32_C(0x05d00000),
         8U, 0U},
        {"CYCB0 preflight then PC refusal", UINT32_C(0x05f8001c), SH2NC_BASE + UINT32_C(0x100),
         VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x05f80014), UINT32_C(0x05f80018), 4U, 0U},
        {"exception vector alignment", UINT32_C(0x06001000), SH2NC_BASE + UINT32_C(0x101),
         VS_GUEST_FAULT_DATA_ALIGNMENT, SH2NC_BASE + UINT32_C(0x115), UINT32_C(0x06000ff8),
         8U, 0U},
        {"exception stack subtraction wraps", UINT32_C(0), SH2NC_BASE + UINT32_C(0x100),
         VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0xfffffffc), 0U, 0U, 0U},
        {"TRAPA vector addition wraps", UINT32_C(0x06001000), UINT32_C(0xfffffff0),
         VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x00000004), UINT32_C(0x06000ff8), 8U, 0U}
    };

    for (size_t index = 0U; index < sizeof cases / sizeof cases[0]; ++index) {
        if (!sh2nc_run_exception_refusal_case(&cases[index])) return 0;
    }
    return 1;
}

static int sh2nc_run_scsp_tick_cap(void)
{
    static const uint8_t loop[] = {UINT8_C(0xaf), UINT8_C(0xfe),
                                   UINT8_C(0x00), UINT8_C(0x09)};
    vs_instance *instance = NULL;
    vs_instance *before = NULL;
    vs_advance_result result, sentinel;
    int passed = 0;

    before = malloc(sizeof *before);
    if (before == NULL || vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &instance) != VS_OK ||
        vs_instance_load_direct(instance, loop, sizeof loop, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: SCSP tick-cap setup failed\n", stderr);
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, VS_DIRECT_LOAD_TICKS_PER_CALL, &result) != VS_OK ||
        !sh2nc_equal_result_u64("profile-5 tick cap", "maximum requested ticks",
                                result.requested_ticks, VS_DIRECT_LOAD_TICKS_PER_CALL) ||
        !sh2nc_equal_result_u64("profile-5 tick cap", "maximum consumed ticks",
                                result.consumed_ticks, VS_DIRECT_LOAD_TICKS_PER_CALL) ||
        !sh2nc_equal_result_u64("profile-5 tick cap", "maximum total ticks",
                                result.total_ticks, VS_DIRECT_LOAD_TICKS_PER_CALL)) {
        (void)fputs("sh2_noncontrol_contract: profile-5 exact tick cap was not accepted\n", stderr);
        goto done;
    }
    (void)memcpy(before, instance, sizeof *before);
    (void)memset(&result, 0xa5, sizeof result);
    (void)memcpy(&sentinel, &result, sizeof sentinel);
    if (vs_instance_advance(instance, VS_DIRECT_LOAD_TICKS_PER_CALL + UINT64_C(1), &result) !=
            VS_LIMIT_EXCEEDED ||
        memcmp(&result, &sentinel, sizeof result) != 0 ||
        memcmp(before, instance, sizeof *before) != 0) {
        (void)fputs("sh2_noncontrol_contract: profile-5 over-cap refusal changed state/output\n",
                    stderr);
        goto done;
    }
    instance->scsp.carry = VS_AUDIO_TICKS_PER_FRAME - UINT32_C(1);
    (void)memcpy(before, instance, sizeof *before);
    if (!vs_scsp_would_overflow(&instance->scsp, UINT64_MAX) ||
        memcmp(before, instance, sizeof *before) != 0) {
        (void)fputs("sh2_noncontrol_contract: private SCSP over-cap guard missed UINT64_MAX\n",
                    stderr);
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    free(before);
    return passed;
}

static int sh2nc_run_trapa_exceptions(void)
{
    static const uint8_t image[] = {
        UINT8_C(0xc3), UINT8_C(0x05), /* TRAPA #5 */
        UINT8_C(0x00), UINT8_C(0x09), /* NOP */
        UINT8_C(0xe0), UINT8_C(0x5a), /* MOV #0x5a,R0 handler marker */
        UINT8_C(0x00), UINT8_C(0x09)
    };
    static const uint8_t alias_image[] = {
        UINT8_C(0xc3), UINT8_C(0x00), /* TRAPA #0 */
        UINT8_C(0xe0), UINT8_C(0x5a), /* MOV #0x5a,R0 handler marker */
        UINT8_C(0x00), UINT8_C(0x09)
    };
    const uint32_t stack = UINT32_C(0x06001000);
    const uint32_t saved_sr = UINT32_C(0x000003f2);
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result = {0};
    sh2nc_architecture before;
    uint8_t stack_before[8];
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: TRAPA setup failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->registers[15] = stack;
    cpu->sr = saved_sr;
    cpu->vbr = UINT32_C(0x06002000);
    cpu->pr = UINT32_C(0x06003000);
    cpu->interrupt_inhibit_next = UINT32_C(1);
    (void)memset(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U), 0xa5,
                 sizeof stack_before);
    sh2nc_store_u32(instance, cpu->vbr + UINT32_C(0x14), SH2NC_BASE + UINT32_C(4));

    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_result_u64("TRAPA entry", "consumed_ticks", result.consumed_ticks,
                                UINT64_C(1)) ||
        !sh2nc_equal_result_u64("TRAPA entry", "consumed_instructions",
                                result.consumed_instructions, UINT64_C(1)) ||
        !sh2nc_equal_u32("TRAPA entry", "fault_kind", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32("TRAPA entry", "stop_reason", (uint32_t)result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_BUDGET_EXHAUSTED) ||
        !sh2nc_equal_u32("TRAPA entry", "PC", cpu->pc, SH2NC_BASE + UINT32_C(4)) ||
        !sh2nc_equal_u32("TRAPA entry", "R15", cpu->registers[15], stack - UINT32_C(8)) ||
        !sh2nc_equal_u32("TRAPA entry", "SR", cpu->sr, saved_sr) ||
        !sh2nc_equal_u32("TRAPA entry", "successful exception clears inhibit",
                         cpu->interrupt_inhibit_next, UINT32_C(0)) ||
        !sh2nc_equal_u32("TRAPA entry", "PR", cpu->pr, UINT32_C(0x06003000)) ||
        !sh2nc_equal_u32("TRAPA entry", "saved PC", read_u32_be(instance->direct_load_ram +
                             (stack - SH2NC_MEMORY_BASE - 8U)), SH2NC_BASE + UINT32_C(2)) ||
        !sh2nc_equal_u32("TRAPA entry", "saved SR", read_u32_be(instance->direct_load_ram +
                             (stack - SH2NC_MEMORY_BASE - 4U)), saved_sr)) {
        (void)fputs("sh2_noncontrol_contract: TRAPA did not write its frame and select the vector\n",
                    stderr);
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("TRAPA handler", "R0", cpu->registers[0], UINT32_C(0x5a)) ||
        !sh2nc_equal_u32("TRAPA handler", "PC", cpu->pc, SH2NC_BASE + UINT32_C(6))) {
        (void)fputs("sh2_noncontrol_contract: TRAPA handler did not execute on the next tick\n",
                    stderr);
        goto done;
    }
    (void)vs_instance_destroy(&instance);

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, alias_image, sizeof alias_image, SH2NC_BASE, SH2NC_BASE) !=
            VS_OK) {
        (void)fputs("sh2_noncontrol_contract: TRAPA alias setup failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->registers[15] = stack;
    cpu->sr = saved_sr;
    cpu->vbr = stack - UINT32_C(8); /* TRAPA #0 vector aliases the staged PC word. */
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("TRAPA frame/vector alias", "PC", cpu->pc,
                         SH2NC_BASE + UINT32_C(2)) ||
        !sh2nc_equal_u32("TRAPA frame/vector alias", "saved vector word",
                         read_u32_be(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U)),
                         SH2NC_BASE + UINT32_C(2))) {
        (void)fputs("sh2_noncontrol_contract: aliased vector did not observe staged frame PC\n", stderr);
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("TRAPA frame/vector alias handler", "R0", cpu->registers[0],
                         UINT32_C(0x5a))) {
        (void)fputs("sh2_noncontrol_contract: aliased vector handler did not execute\n", stderr);
        goto done;
    }
    (void)vs_instance_destroy(&instance);

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, alias_image, sizeof alias_image, SH2NC_BASE, SH2NC_BASE) !=
            VS_OK) {
        (void)fputs("sh2_noncontrol_contract: TRAPA cache-alias setup failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->registers[15] = stack;
    cpu->sr = saved_sr;
    cpu->vbr = UINT32_C(0x26000ff8); /* Cache-through vector aliases canonical frame PC storage. */
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("TRAPA cache-alias vector", "PC", cpu->pc,
                         SH2NC_BASE + UINT32_C(2)) ||
        !sh2nc_equal_u32("TRAPA cache-alias vector", "saved PC word",
                         read_u32_be(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U)),
                         SH2NC_BASE + UINT32_C(2))) {
        (void)fputs("sh2_noncontrol_contract: cache-alias vector missed the staged frame PC\n", stderr);
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("TRAPA cache-alias handler", "R0", cpu->registers[0],
                         UINT32_C(0x5a))) {
        (void)fputs("sh2_noncontrol_contract: cache-alias vector handler did not execute\n", stderr);
        goto done;
    }
    (void)vs_instance_destroy(&instance);

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: refused vector setup failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->registers[15] = stack;
    cpu->sr = saved_sr;
    cpu->vbr = UINT32_C(0x08000000);
    cpu->delay_pending = UINT32_C(0);
    cpu->delay_target = UINT32_C(0);
    (void)memset(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U), 0x6d,
                 sizeof stack_before);
    (void)memcpy(stack_before,
                 instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U),
                 sizeof stack_before);
    sh2nc_capture_architecture(cpu, &before);
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("TRAPA refused vector", "fault_kind", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_equal_u32("TRAPA refused vector", "fault_address", result.fault_address,
                         cpu->vbr + UINT32_C(0x14)) ||
        !sh2nc_equal_u32("TRAPA refused vector", "fault_pc", result.fault_pc, SH2NC_BASE) ||
        !sh2nc_equal_u32("TRAPA refused vector", "fault_opcode", result.fault_opcode,
                         UINT32_C(0xc305)) ||
        !sh2nc_equal_u32("TRAPA refused vector", "consumed_ticks",
                         (uint32_t)result.consumed_ticks, UINT32_C(1)) ||
        !sh2nc_check_architecture("TRAPA refused vector preserves CPU", cpu, &before) ||
        memcmp(stack_before,
               instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U),
               sizeof stack_before) != 0) {
        (void)fputs("sh2_noncontrol_contract: refused vector partially changed exception state\n", stderr);
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("TRAPA repeated refusal", "fault_kind", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_equal_u32("TRAPA repeated refusal", "fault_address", result.fault_address,
                         cpu->vbr + UINT32_C(0x14)) ||
        !sh2nc_equal_result_u64("TRAPA repeated refusal", "consumed_ticks",
                                result.consumed_ticks, UINT64_C(0))) {
        (void)fputs("sh2_noncontrol_contract: terminal vector refusal was not sticky\n", stderr);
        goto done;
    }
    passed = sh2nc_record_manual_control_form(VS_SH2_FORM_TRAPA_IMM, UINT16_C(0xc305),
                                             "TRAPA #5 vector and frame cases");
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_rte_fixture(const sh2nc_rte_fixture *fixture)
{
    const uint32_t stack = UINT32_C(0x06001000);
    const uint32_t handler = SH2NC_BASE + UINT32_C(0x40);
    const uint32_t target = SH2NC_BASE + UINT32_C(2);
    uint8_t image[UINT8_C(0x60)] = {0};
    uint8_t frame_before[8];
    vs_instance *split = NULL;
    vs_instance *combined = NULL;
    vs_cpu *cpu;
    vs_advance_result result = {0}, combined_result = {0};
    uint64_t split_ticks = 0U;
    uint64_t split_instructions = 0U;
    int passed = 0;

    image[0] = UINT8_C(0xc3); image[1] = UINT8_C(0x05); /* TRAPA #5 */
    image[2] = UINT8_C(0xe4); image[3] = UINT8_C(0x5a); /* restored target marker */
    image[UINT8_C(0x40)] = UINT8_C(0x41); image[UINT8_C(0x41)] = UINT8_C(0x0e);
    image[UINT8_C(0x42)] = UINT8_C(0x00); image[UINT8_C(0x43)] = UINT8_C(0x2b);
    image[UINT8_C(0x44)] = (uint8_t)(fixture->slot_opcode >> 8U);
    image[UINT8_C(0x45)] = (uint8_t)fixture->slot_opcode;
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &split) != VS_OK || split == NULL ||
        vs_instance_load_direct(split, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", fixture->name);
        goto done;
    }
    cpu = &split->cpus[0];
    cpu->registers[1] = UINT32_C(0x000003f3); /* Handler changes T before RTE. */
    cpu->registers[fixture->slot_destination] = UINT32_C(0xdeadbeef);
    cpu->registers[4] = UINT32_C(0xdeadbeef);
    cpu->registers[15] = stack;
    cpu->sr = UINT32_C(0x000003f2);
    cpu->vbr = SH2NC_BASE + UINT32_C(0x100);
    sh2nc_store_u32(split, cpu->vbr + UINT32_C(0x14), handler);

    if (vs_instance_advance(split, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(fixture->name, "TRAPA handler PC", cpu->pc, handler) ||
        !sh2nc_equal_u32(fixture->name, "TRAPA frame SP", cpu->registers[15],
                         stack - UINT32_C(8))) {
        goto done;
    }
    split_ticks += result.consumed_ticks;
    split_instructions += result.consumed_instructions;
    if (fixture->frame_sr != UINT32_C(0x000003f2)) {
        sh2nc_store_u32(split, stack - UINT32_C(4), fixture->frame_sr);
    }
    (void)memcpy(frame_before,
                 split->direct_load_ram + (stack - SH2NC_MEMORY_BASE - UINT32_C(8)),
                 sizeof frame_before);
    if (!sh2nc_clone_profile6_guest(split, &combined)) goto done;
    combined->diagnostic_ticks = split->diagnostic_ticks;
    combined->instructions = split->instructions;

    if (vs_instance_advance(combined, UINT64_C(4), &combined_result) != VS_OK ||
        !sh2nc_equal_u32(fixture->name, "combined RTE fault", (uint32_t)combined_result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_result_u64(fixture->name, "combined RTE ticks",
                                combined_result.consumed_ticks, UINT64_C(4))) {
        goto done;
    }
    for (size_t stage = 0U; stage < 4U; ++stage) {
        result = (vs_advance_result){0};
        if (vs_instance_advance(split, UINT64_C(1), &result) != VS_OK ||
            !sh2nc_equal_u32(fixture->name, "split instruction fault",
                             (uint32_t)result.fault_kind, (uint32_t)VS_GUEST_FAULT_NONE) ||
            !sh2nc_equal_result_u64(fixture->name, "split instruction ticks",
                                    result.consumed_ticks, UINT64_C(1))) {
            goto done;
        }
        split_ticks += result.consumed_ticks;
        split_instructions += result.consumed_instructions;
        if (stage == 0U &&
            !sh2nc_equal_u32(fixture->name, "handler SR changed before RTE", cpu->sr,
                             UINT32_C(0x000003f3))) {
            goto done;
        }
        if (stage == 1U &&
            (!sh2nc_equal_u32(fixture->name, "RTE restores masked SR", cpu->sr,
                              fixture->expected_sr) ||
             !sh2nc_equal_u32(fixture->name, "RTE restores R15", cpu->registers[15], stack) ||
             !sh2nc_equal_u32(fixture->name, "RTE sets independent inhibit latch",
                              cpu->interrupt_inhibit_next, UINT32_C(1)) ||
             !sh2nc_equal_u32(fixture->name, "RTE leaves physical slot PC", cpu->pc,
                              handler + UINT32_C(4)) ||
             !sh2nc_equal_u32(fixture->name, "RTE latches return target", cpu->delay_target,
                              target) ||
             !sh2nc_equal_u32(fixture->name, "RTE latches return slot", cpu->delay_pending,
                              UINT32_C(1)))) {
            goto done;
        }
        if (stage == 2U &&
            (!sh2nc_equal_u32(fixture->name, "return slot observes restored state",
                              cpu->registers[fixture->slot_destination],
                              fixture->expected_slot_value) ||
             !sh2nc_equal_u32(fixture->name, "return target commits after slot", cpu->pc,
                              target) ||
             !sh2nc_equal_u32(fixture->name, "return slot clears pending state",
                              cpu->delay_pending, UINT32_C(0)) ||
             !sh2nc_equal_u32(fixture->name, "slot sets or releases inhibit",
                              cpu->interrupt_inhibit_next,
                              fixture->expected_slot_inhibit))) {
            goto done;
        }
        if (stage == 3U &&
            (!sh2nc_equal_u32(fixture->name, "restored target instruction marker",
                              cpu->registers[4], UINT32_C(0x5a)) ||
             !sh2nc_equal_u32(fixture->name, "restored target successor PC", cpu->pc,
                              target + UINT32_C(2)) ||
             !sh2nc_equal_u32(fixture->name, "ordinary target releases inhibit",
                              cpu->interrupt_inhibit_next, UINT32_C(0)))) {
            goto done;
        }
    }
    if (memcmp(frame_before,
               split->direct_load_ram + (stack - SH2NC_MEMORY_BASE - UINT32_C(8)),
               sizeof frame_before) != 0 ||
        !sh2nc_check_partition_equivalence(fixture->name, combined, &combined_result, split,
                                           &result, split_ticks - UINT64_C(1),
                                           split_instructions - UINT64_C(1))) {
        goto done;
    }
    passed = 1;
done:
    if (split != NULL && vs_instance_destroy(&split) != VS_OK) passed = 0;
    if (combined != NULL && vs_instance_destroy(&combined) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_rte_refusal(const char *name, uint32_t stack_pointer,
                                 uint32_t expected_fault_address)
{
    const uint8_t image[] = {UINT8_C(0x00), UINT8_C(0x2b), UINT8_C(0x00), UINT8_C(0x09)};
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result = {0}, repeated = {0};
    sh2nc_architecture before;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", name);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->registers[15] = stack_pointer;
    cpu->pc = SH2NC_BASE;
    cpu->sr = UINT32_C(0x000003f2);
    cpu->delay_target = UINT32_C(0x06001234);
    cpu->interrupt_inhibit_next = UINT32_C(1);
    if (stack_pointer == UINT32_C(0x060ffffc)) {
        sh2nc_store_u32(instance, stack_pointer, SH2NC_BASE + UINT32_C(0x40));
    }
    sh2nc_capture_architecture(cpu, &before);
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(name, "RTE refusal stop", (uint32_t)result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_GUEST_FAULT) ||
        !sh2nc_equal_u32(name, "RTE refusal kind", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_equal_u32(name, "RTE refusal PC", result.fault_pc, SH2NC_BASE) ||
        !sh2nc_equal_u32(name, "RTE refusal opcode", result.fault_opcode,
                         UINT32_C(0x002b)) ||
        !sh2nc_equal_u32(name, "RTE refusal address", result.fault_address,
                         expected_fault_address) ||
        !sh2nc_equal_result_u64(name, "RTE refusal dispatch tick", result.consumed_ticks,
                                UINT64_C(1)) ||
        !sh2nc_check_architecture(name, cpu, &before)) {
        goto done;
    }
    if (vs_instance_advance(instance, UINT64_C(1), &repeated) != VS_OK ||
        !sh2nc_equal_u32(name, "RTE refusal remains terminal", (uint32_t)repeated.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_GUEST_FAULT) ||
        !sh2nc_equal_result_u64(name, "RTE refusal repeat tick", repeated.consumed_ticks,
                                UINT64_C(0)) ||
        !sh2nc_equal_u32(name, "RTE refusal repeat address", repeated.fault_address,
                         expected_fault_address) ||
        !sh2nc_check_architecture(name, cpu, &before)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_rte_cases(void)
{
    for (size_t index = 0U; index < sizeof sh2nc_rte_fixtures / sizeof sh2nc_rte_fixtures[0];
         ++index) {
        if (!sh2nc_run_rte_fixture(&sh2nc_rte_fixtures[index])) return 0;
    }
    if (!sh2nc_record_manual_control_form(VS_SH2_FORM_RTE, UINT16_C(0x002b),
                                          "RTE restore and delay-slot cases")) return 0;
    return sh2nc_run_rte_refusal("RTE first stack read refusal", UINT32_C(0x06100000),
                                 UINT32_C(0x06100000)) &&
           sh2nc_run_rte_refusal("RTE second stack read refusal", UINT32_C(0x060ffffc),
                                 UINT32_C(0x06100000));
}

static int sh2nc_run_interrupt_entry(void)
{
    static const uint8_t image[] = {
        UINT8_C(0x00), UINT8_C(0x09), /* Interrupted instruction remains unexecuted. */
        UINT8_C(0x00), UINT8_C(0x09),
        UINT8_C(0x00), UINT8_C(0x09),
        UINT8_C(0x00), UINT8_C(0x09),
        UINT8_C(0xe0), UINT8_C(0x6d)  /* Handler marker: MOV #0x6d,R0. */
    };
    const uint32_t stack = UINT32_C(0x06001000);
    const uint32_t old_sr = UINT32_C(0x00000032); /* I=3, S=1, T=0. */
    const uint32_t level = UINT32_C(7);
    const uint32_t vector = UINT32_C(12);
    const uint32_t handler = SH2NC_BASE + UINT32_C(8);
    vs_instance *instance = NULL;
    vs_graphics_profile_info profile;
    vs_cpu *cpu;
    vs_advance_result result = {0};
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: interrupt entry setup failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->registers[0] = UINT32_C(0xdeadbeef);
    cpu->registers[15] = stack;
    cpu->pc = SH2NC_BASE;
    cpu->sr = old_sr;
    cpu->vbr = SH2NC_BASE + UINT32_C(0x100);
    sh2nc_store_u32(instance, cpu->vbr + vector * UINT32_C(4), handler);

    if (vs_sh2_enter_interrupt(instance, cpu, level, vector) != VS_SH2_INTERRUPT_ENTERED) {
        (void)fputs("sh2_noncontrol_contract: eligible injected interrupt was refused\n", stderr);
        goto done;
    }
    if (!sh2nc_equal_u32("injected interrupt entry", "handler PC", cpu->pc, handler) ||
        !sh2nc_equal_u32("injected interrupt entry", "stack pointer", cpu->registers[15],
                         stack - UINT32_C(8)) ||
        !sh2nc_equal_u32("injected interrupt entry", "updated mask only", cpu->sr,
                         UINT32_C(0x00000072)) ||
        !sh2nc_equal_u32("injected interrupt entry", "saved next PC",
                         read_u32_be(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 8U)),
                         SH2NC_BASE) ||
        !sh2nc_equal_u32("injected interrupt entry", "saved original SR",
                         read_u32_be(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - 4U)),
                         old_sr) ||
        !sh2nc_equal_u32("injected interrupt entry", "no dispatch during entry",
                         cpu->registers[0], UINT32_C(0xdeadbeef)) ||
        vs_graphics_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &profile) != VS_OK ||
        !sh2nc_equal_u32("injected interrupt entry", "public availability now one",
                         profile.interrupts_available, UINT32_C(1))) {
        goto done;
    }
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("injected interrupt handler", "marker", cpu->registers[0],
                         UINT32_C(0x6d))) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_expect_interrupt_refused(const char *name, vs_instance *instance, vs_cpu *cpu,
                                          uint32_t level, uint32_t vector)
{
    sh2nc_architecture before;
    uint8_t frame_before[8];
    uint8_t *frame = sh2nc_mapped_byte_pointer(instance, cpu->registers[15] - UINT32_C(8));
    const vs_guest_fault_kind fault_before = instance->fault.kind;
    const vs_guest_fault_kind data_fault_before = instance->data_access_fault;

    if (frame == NULL) return 0;
    sh2nc_capture_architecture(cpu, &before);
    (void)memcpy(frame_before, frame, sizeof frame_before);
    if (vs_sh2_enter_interrupt(instance, cpu, level, vector) != VS_SH2_INTERRUPT_REFUSED ||
        !sh2nc_check_architecture(name, cpu, &before) ||
        memcmp(frame_before, frame, sizeof frame_before) != 0 ||
        instance->fault.kind != fault_before || instance->data_access_fault != data_fault_before) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s was not a pure refusal\n", name);
        return 0;
    }
    return 1;
}

static int sh2nc_run_interrupt_refusals(void)
{
    static const uint8_t image[] = {UINT8_C(0x00), UINT8_C(0x09)};
    const uint32_t stack = UINT32_C(0x06001000);
    vs_instance *instance = NULL;
    vs_instance *other_profile = NULL;
    vs_cpu *cpu;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: interrupt refusal setup failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->registers[15] = stack;
    cpu->pc = SH2NC_BASE;
    cpu->sr = UINT32_C(0x00000032);
    cpu->vbr = SH2NC_BASE + UINT32_C(0x100);
    (void)memset(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - UINT32_C(8)),
                 0x6d, 8U);
    if (!vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(7)) ||
        vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(0)) ||
        vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(16)) ||
        !sh2nc_expect_interrupt_refused("absent interrupt level", instance, cpu, UINT32_C(0),
                                        UINT32_C(12)) ||
        !sh2nc_expect_interrupt_refused("malformed interrupt level", instance, cpu, UINT32_C(16),
                                        UINT32_C(12)) ||
        !sh2nc_expect_interrupt_refused("malformed interrupt vector", instance, cpu, UINT32_C(7),
                                        UINT32_C(256)) ||
        !sh2nc_expect_interrupt_refused("at-mask interrupt level", instance, cpu, UINT32_C(3),
                                        UINT32_C(12)) ||
        !sh2nc_expect_interrupt_refused("below-mask interrupt level", instance, cpu, UINT32_C(2),
                                        UINT32_C(12))) {
        goto done;
    }
    cpu->interrupt_inhibit_next = UINT32_C(1);
    if (!sh2nc_expect_interrupt_refused("independent no-accept latch", instance, cpu,
                                        UINT32_C(7), UINT32_C(12))) {
        goto done;
    }
    cpu->interrupt_inhibit_next = UINT32_C(0);
    cpu->waiting_for_interrupt = UINT32_C(1);
    if (!sh2nc_expect_interrupt_refused("waiting CPU cannot accept", instance, cpu,
                                        UINT32_C(7), UINT32_C(12))) {
        goto done;
    }
    cpu->waiting_for_interrupt = UINT32_C(0);
    instance->fault.kind = VS_GUEST_FAULT_DATA_RANGE;
    if (!sh2nc_expect_interrupt_refused("terminal CPU cannot accept", instance, cpu,
                                        UINT32_C(7), UINT32_C(12))) {
        goto done;
    }
    instance->fault.kind = VS_GUEST_FAULT_NONE;
    instance->image_loaded = UINT32_C(0);
    if (!sh2nc_expect_interrupt_refused("unloaded instance cannot accept", instance, cpu,
                                        UINT32_C(7), UINT32_C(12))) {
        goto done;
    }
    instance->image_loaded = UINT32_C(1);

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS, &other_profile) != VS_OK ||
        other_profile == NULL ||
        vs_instance_load_direct(other_profile, image, sizeof image, SH2NC_BASE, SH2NC_BASE) !=
            VS_OK) {
        (void)fputs("sh2_noncontrol_contract: other-profile interrupt setup failed\n", stderr);
        goto done;
    }
    other_profile->cpus[0] = *cpu;
    if (!sh2nc_expect_interrupt_refused("other profile cannot accept", other_profile,
                                        &other_profile->cpus[0], UINT32_C(7), UINT32_C(12))) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    if (other_profile != NULL && vs_instance_destroy(&other_profile) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_interrupt_refusal_fault(void)
{
    static const uint8_t image[] = {UINT8_C(0x00), UINT8_C(0x09)};
    const uint32_t stack = UINT32_C(0x06001000);
    const uint32_t bad_vector = UINT32_C(0x08000030);
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    sh2nc_architecture before;
    uint8_t frame_before[8];
    vs_sh2_interrupt_result interrupt_result;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: interrupt vector fault setup failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->registers[15] = stack;
    cpu->pc = SH2NC_BASE;
    cpu->sr = UINT32_C(0x00000032);
    cpu->vbr = UINT32_C(0x08000000);
    (void)memset(instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - UINT32_C(8)),
                 0x6d, 8U);
    (void)memcpy(frame_before,
                 instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - UINT32_C(8)),
                 sizeof frame_before);
    sh2nc_capture_architecture(cpu, &before);
    interrupt_result = vs_sh2_enter_interrupt(instance, cpu, UINT32_C(7), UINT32_C(12));
    if (interrupt_result != VS_SH2_INTERRUPT_FAULT ||
        !sh2nc_check_architecture("interrupt vector refusal preserves CPU", cpu, &before) ||
        memcmp(frame_before,
               instance->direct_load_ram + (stack - SH2NC_MEMORY_BASE - UINT32_C(8)),
               sizeof frame_before) != 0 ||
        instance->fault.kind != VS_GUEST_FAULT_DATA_RANGE ||
        instance->fault.address != bad_vector) {
        (void)fputs("sh2_noncontrol_contract: failed interrupt entry was not transactional\n",
                    stderr);
        goto done;
    }
    if (!sh2nc_expect_interrupt_refused("terminal fault blocks repeat request", instance, cpu,
                                        UINT32_C(7), UINT32_C(12))) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_waiting_interrupt_observation(void)
{
    static const uint8_t image[] = {UINT8_C(0x00), UINT8_C(0x1b), UINT8_C(0x00), UINT8_C(0x09)};
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    sh2nc_architecture before;
    vs_advance_result sleep_result = {0}, advance_result = {0};
    uint64_t ticks_before;
    uint64_t instructions_before;
    int passed = 0;

    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &instance) != VS_OK || instance == NULL ||
        vs_instance_load_direct(instance, image, sizeof image, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        (void)fputs("sh2_noncontrol_contract: waiting observation setup failed\n", stderr);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->sr = UINT32_C(0x000000e2); /* I=14: level 1 is blocked; level 15 is eligible. */
    if (vs_instance_advance(instance, UINT64_C(1), &sleep_result) != VS_OK ||
        !sh2nc_equal_u32("waiting observation setup", "wait stop reason",
                         (uint32_t)sleep_result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) ||
        !sh2nc_equal_u32("waiting observation setup", "waiting flag",
                         cpu->waiting_for_interrupt, UINT32_C(1))) {
        goto done;
    }
    sh2nc_capture_architecture(cpu, &before);
    ticks_before = instance->diagnostic_ticks;
    instructions_before = instance->instructions;
    if (!vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(15)) ||
        vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(1)) ||
        !terminal_waiting(instance, UINT32_C(1)) ||
        terminal_waiting(instance, UINT32_C(15)) ||
        !sh2nc_check_architecture("injected waiting observation is pure", cpu, &before) ||
        !sh2nc_equal_u32("injected waiting observation is pure", "waiting remains set",
                         cpu->waiting_for_interrupt, UINT32_C(1)) ||
        !sh2nc_equal_result_u64("injected waiting observation is pure", "ticks unchanged",
                                instance->diagnostic_ticks, ticks_before) ||
        !sh2nc_equal_result_u64("injected waiting observation is pure", "instructions unchanged",
                                instance->instructions, instructions_before)) {
        goto done;
    }
    if (vs_instance_advance(instance, UINT64_C(1), &advance_result) != VS_OK ||
        !sh2nc_equal_u32("production waiting remains sticky", "stop reason",
                         (uint32_t)advance_result.stop_reason,
                         (uint32_t)VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT) ||
        !sh2nc_equal_result_u64("production waiting remains sticky", "no new tick",
                                advance_result.consumed_ticks, UINT64_C(0)) ||
        !sh2nc_check_architecture("production waiting remains sticky", cpu, &before) ||
        !sh2nc_equal_result_u64("production waiting remains sticky", "tick counter unchanged",
                                instance->diagnostic_ticks, ticks_before)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static void sh2nc_fill_nops(uint8_t *image, size_t size)
{
    for (size_t offset = 0U; offset + 1U < size; offset += 2U) {
        image[offset] = UINT8_C(0x00);
        image[offset + 1U] = UINT8_C(0x09);
    }
}

static int sh2nc_create_inhibit_guest(const uint8_t *image, size_t image_size,
                                      vs_instance **out_instance)
{
    const uint32_t stack = UINT32_C(0x06001000);
    const uint32_t vector_base = SH2NC_BASE + UINT32_C(0x100);

    *out_instance = NULL;
    if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, out_instance) != VS_OK ||
        *out_instance == NULL ||
        vs_instance_load_direct(*out_instance, image, image_size, SH2NC_BASE, SH2NC_BASE) != VS_OK) {
        if (*out_instance != NULL) (void)vs_instance_destroy(out_instance);
        return 0;
    }
    for (size_t index = 0U; index < 16U; ++index) {
        (*out_instance)->cpus[0].registers[index] = UINT32_C(0x11000000) +
                                                    (uint32_t)index * UINT32_C(0x101);
    }
    (*out_instance)->cpus[0].registers[1] = UINT32_C(0x06000200);
    (*out_instance)->cpus[0].registers[3] = SH2NC_BASE + UINT32_C(0x40);
    (*out_instance)->cpus[0].registers[15] = stack;
    (*out_instance)->cpus[0].pc = SH2NC_BASE;
    (*out_instance)->cpus[0].sr = UINT32_C(0x00000032);
    (*out_instance)->cpus[0].gbr = UINT32_C(0x06001000);
    (*out_instance)->cpus[0].vbr = vector_base;
    (*out_instance)->cpus[0].mach = UINT32_C(0x13579bdf);
    (*out_instance)->cpus[0].macl = UINT32_C(0x2468ace0);
    (*out_instance)->cpus[0].pr = SH2NC_BASE + UINT32_C(0x40);
    sh2nc_store_u32(*out_instance, vector_base + UINT32_C(48), SH2NC_BASE + UINT32_C(0x80));
    (void)memset((*out_instance)->direct_load_ram +
                     (stack - SH2NC_MEMORY_BASE - UINT32_C(8)),
                 0x6d, 8U);
    return 1;
}

static int sh2nc_run_interrupt_branch_fixture(
    const sh2nc_interrupt_branch_fixture *fixture)
{
    uint8_t image[UINT8_C(0x100)];
    const uint32_t stack = UINT32_C(0x06001000);
    const uint32_t target = SH2NC_BASE + UINT32_C(0x40);
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result = {0};
    int passed = 0;

    sh2nc_fill_nops(image, sizeof image);
    image[0] = (uint8_t)(fixture->opcode >> 8U);
    image[1] = (uint8_t)fixture->opcode;
    if (vs_sh2_decode(fixture->opcode).form != fixture->form ||
        !sh2nc_create_inhibit_guest(image, sizeof image, &instance)) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", fixture->name);
        goto done;
    }
    cpu = &instance->cpus[0];
    cpu->sr = fixture->initial_sr;
    if (fixture->form == VS_SH2_FORM_BRAF_RM || fixture->form == VS_SH2_FORM_BSRF_RM) {
        cpu->registers[3] = UINT32_C(0x3c);
    } else {
        cpu->registers[3] = target;
    }
    cpu->pr = target;
    if (fixture->form == VS_SH2_FORM_RTE) {
        sh2nc_store_u32(instance, stack, target);
        sh2nc_store_u32(instance, stack + UINT32_C(4), fixture->initial_sr);
    }
    if (!vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(7)) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(fixture->name, "issuer fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(fixture->name, "issuer delay state", cpu->delay_pending,
                         fixture->expected_delay_pending) ||
        !sh2nc_equal_u32(fixture->name, "issuer no-accept latch",
                         cpu->interrupt_inhibit_next, UINT32_C(1)) ||
        vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(7)) ||
        !sh2nc_expect_interrupt_refused(fixture->name, instance, cpu, UINT32_C(7),
                                        UINT32_C(12))) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(fixture->name, "following instruction fault",
                         (uint32_t)result.fault_kind, (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(fixture->name, "following instruction releases latch",
                         cpu->interrupt_inhibit_next, UINT32_C(0)) ||
        !sh2nc_equal_u32(fixture->name, "following instruction slot state", cpu->delay_pending,
                         UINT32_C(0)) ||
        !vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(7)) ||
        vs_sh2_enter_interrupt(instance, cpu, UINT32_C(7), UINT32_C(12)) !=
            VS_SH2_INTERRUPT_ENTERED) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_interrupt_special_uses_memory(vs_sh2_form form)
{
    return form == VS_SH2_FORM_LDC_L_AT_RM_INC_SR ||
           form == VS_SH2_FORM_LDC_L_AT_RM_INC_GBR ||
           form == VS_SH2_FORM_LDC_L_AT_RM_INC_VBR ||
           form == VS_SH2_FORM_LDS_L_AT_RM_INC_MACH ||
           form == VS_SH2_FORM_LDS_L_AT_RM_INC_MACL ||
           form == VS_SH2_FORM_LDS_L_AT_RM_INC_PR ||
           form == VS_SH2_FORM_STC_L_SR_AT_DEC_RN ||
           form == VS_SH2_FORM_STC_L_GBR_AT_DEC_RN ||
           form == VS_SH2_FORM_STC_L_VBR_AT_DEC_RN ||
           form == VS_SH2_FORM_STS_L_MACH_AT_DEC_RN ||
           form == VS_SH2_FORM_STS_L_MACL_AT_DEC_RN ||
           form == VS_SH2_FORM_STS_L_PR_AT_DEC_RN;
}

static int sh2nc_interrupt_special_reads_memory(vs_sh2_form form)
{
    return form == VS_SH2_FORM_LDC_L_AT_RM_INC_SR ||
           form == VS_SH2_FORM_LDC_L_AT_RM_INC_GBR ||
           form == VS_SH2_FORM_LDC_L_AT_RM_INC_VBR ||
           form == VS_SH2_FORM_LDS_L_AT_RM_INC_MACH ||
           form == VS_SH2_FORM_LDS_L_AT_RM_INC_MACL ||
           form == VS_SH2_FORM_LDS_L_AT_RM_INC_PR;
}

static int sh2nc_run_interrupt_special_fixture(
    const sh2nc_interrupt_special_fixture *fixture)
{
    uint8_t image[UINT8_C(0x100)];
    const uint32_t memory = UINT32_C(0x06000200);
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result = {0};
    int passed = 0;

    sh2nc_fill_nops(image, sizeof image);
    image[0] = (uint8_t)(fixture->opcode >> 8U);
    image[1] = (uint8_t)fixture->opcode;
    if (vs_sh2_decode(fixture->opcode).form != fixture->form ||
        !sh2nc_create_inhibit_guest(image, sizeof image, &instance)) {
        (void)fprintf(stderr, "sh2_noncontrol_contract: %s setup failed\n", fixture->name);
        goto done;
    }
    cpu = &instance->cpus[0];
    if (sh2nc_interrupt_special_uses_memory(fixture->form)) {
        cpu->registers[1] = sh2nc_interrupt_special_reads_memory(fixture->form) ?
            memory : memory + UINT32_C(4);
        if (sh2nc_interrupt_special_reads_memory(fixture->form)) {
            const uint32_t loaded = fixture->form == VS_SH2_FORM_LDC_L_AT_RM_INC_VBR ?
                SH2NC_BASE + UINT32_C(0x100) : UINT32_C(0x00000032);
            sh2nc_store_u32(instance, memory, loaded);
        }
    } else if (fixture->form == VS_SH2_FORM_LDC_RM_VBR) {
        cpu->registers[1] = SH2NC_BASE + UINT32_C(0x100);
    }
    if (!vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(7)) ||
        vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(fixture->name, "transfer fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(fixture->name, "transfer no-accept latch",
                         cpu->interrupt_inhibit_next, UINT32_C(1)) ||
        vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(7)) ||
        !sh2nc_expect_interrupt_refused(fixture->name, instance, cpu, UINT32_C(7),
                                        UINT32_C(12))) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(fixture->name, "ordinary successor fault", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(fixture->name, "ordinary successor releases latch",
                         cpu->interrupt_inhibit_next, UINT32_C(0)) ||
        !vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(7)) ||
        vs_sh2_enter_interrupt(instance, cpu, UINT32_C(7), UINT32_C(12)) !=
            VS_SH2_INTERRUPT_ENTERED) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_interrupt_special_slot(vs_sh2_form form, uint16_t opcode)
{
    uint8_t image[UINT8_C(0x100)];
    const uint32_t target = SH2NC_BASE + UINT32_C(0x40);
    const uint32_t memory = UINT32_C(0x06000200);
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result = {0};
    const char *name = "special transfer in a branch slot";
    int passed = 0;

    sh2nc_fill_nops(image, sizeof image);
    image[0] = UINT8_C(0x43); image[1] = UINT8_C(0x2b); /* JMP @R3 */
    image[2] = (uint8_t)(opcode >> 8U); image[3] = (uint8_t)opcode;
    if (!sh2nc_create_inhibit_guest(image, sizeof image, &instance)) goto done;
    cpu = &instance->cpus[0];
    cpu->registers[3] = target;
    if (sh2nc_interrupt_special_uses_memory(form)) {
        cpu->registers[1] = sh2nc_interrupt_special_reads_memory(form) ?
            memory : memory + UINT32_C(4);
        if (sh2nc_interrupt_special_reads_memory(form))
            sh2nc_store_u32(instance, memory, UINT32_C(0x00000032));
    }
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(name, "branch issues latch", cpu->interrupt_inhibit_next,
                         UINT32_C(1)) ||
        !sh2nc_equal_u32(name, "branch creates slot", cpu->delay_pending, UINT32_C(1))) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(name, "slot transfer succeeds", (uint32_t)result.fault_kind,
                         (uint32_t)VS_GUEST_FAULT_NONE) ||
        !sh2nc_equal_u32(name, "slot transfer extends latch", cpu->interrupt_inhibit_next,
                         UINT32_C(1)) ||
        !sh2nc_equal_u32(name, "slot commits target", cpu->pc, target) ||
        !sh2nc_equal_u32(name, "slot clears architectural pending", cpu->delay_pending,
                         UINT32_C(0)) ||
        !sh2nc_expect_interrupt_refused(name, instance, cpu, UINT32_C(7), UINT32_C(12))) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32(name, "ordinary target releases latch", cpu->interrupt_inhibit_next,
                         UINT32_C(0)) ||
        vs_sh2_enter_interrupt(instance, cpu, UINT32_C(7), UINT32_C(12)) !=
            VS_SH2_INTERRUPT_ENTERED) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_ordinary_branch_release(void)
{
    for (size_t index = 0U;
         index < sizeof sh2nc_ordinary_branch_fixtures / sizeof sh2nc_ordinary_branch_fixtures[0];
         ++index) {
        uint8_t image[UINT8_C(0x100)];
        const sh2nc_conditional_branch_fixture *fixture = &sh2nc_ordinary_branch_fixtures[index];
        vs_instance *instance = NULL;
        vs_cpu *cpu;
        vs_advance_result result = {0};
        int passed = 0;

        sh2nc_fill_nops(image, sizeof image);
        image[0] = (uint8_t)(fixture->opcode >> 8U);
        image[1] = (uint8_t)fixture->opcode;
        if (!sh2nc_create_inhibit_guest(image, sizeof image, &instance)) return 0;
        cpu = &instance->cpus[0];
        cpu->sr = (fixture->initial_sr & ~VS_SH2_SR_I) | UINT32_C(0x00000030);
        cpu->interrupt_inhibit_next = UINT32_C(1);
        if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
            !sh2nc_equal_u32(fixture->name, "ordinary BT/BF creates no delay slot",
                             cpu->delay_pending, UINT32_C(0)) ||
            !sh2nc_equal_u32(fixture->name, "ordinary BT/BF releases old inhibit",
                             cpu->interrupt_inhibit_next, UINT32_C(0)) ||
            !vs_core_interrupt_request_eligible(instance, cpu, UINT32_C(7)) ||
            vs_sh2_enter_interrupt(instance, cpu, UINT32_C(7), UINT32_C(12)) !=
                VS_SH2_INTERRUPT_ENTERED) {
            (void)vs_instance_destroy(&instance);
            return 0;
        }
        passed = 1;
        if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
        if (!passed) return 0;
    }
    return 1;
}

static int sh2nc_run_chained_interrupt_inhibit(void)
{
    static const uint8_t image[] = {
        UINT8_C(0x41), UINT8_C(0x1e), /* LDC R1,GBR */
        UINT8_C(0x01), UINT8_C(0x2a), /* STS PR,R2 */
        UINT8_C(0x00), UINT8_C(0x09)
    };
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    vs_advance_result result = {0};
    int passed = 0;

    if (!sh2nc_create_inhibit_guest(image, sizeof image, &instance)) return 0;
    cpu = &instance->cpus[0];
    cpu->registers[1] = UINT32_C(0x06002200);
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("chained inhibit first issue", "latch",
                         cpu->interrupt_inhibit_next, UINT32_C(1)) ||
        !sh2nc_expect_interrupt_refused("chained inhibit first issue", instance, cpu,
                                        UINT32_C(7), UINT32_C(12))) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("chained inhibit second issue", "latch re-armed",
                         cpu->interrupt_inhibit_next, UINT32_C(1)) ||
        !sh2nc_expect_interrupt_refused("chained inhibit second issue", instance, cpu,
                                        UINT32_C(7), UINT32_C(12))) {
        goto done;
    }
    result = (vs_advance_result){0};
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("chained inhibit release", "latch cleared",
                         cpu->interrupt_inhibit_next, UINT32_C(0)) ||
        vs_sh2_enter_interrupt(instance, cpu, UINT32_C(7), UINT32_C(12)) !=
            VS_SH2_INTERRUPT_ENTERED) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_refused_inhibit_transaction(void)
{
    static const uint8_t image[] = {UINT8_C(0x41), UINT8_C(0x07), UINT8_C(0x00), UINT8_C(0x09)};
    vs_instance *instance = NULL;
    vs_cpu *cpu;
    sh2nc_architecture before;
    vs_advance_result result = {0};
    int passed = 0;

    if (!sh2nc_create_inhibit_guest(image, sizeof image, &instance)) return 0;
    cpu = &instance->cpus[0];
    cpu->registers[1] = UINT32_C(0x06100000);
    cpu->interrupt_inhibit_next = UINT32_C(1);
    sh2nc_capture_architecture(cpu, &before);
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        !sh2nc_equal_u32("refused compound transfer", "fault",
                         (uint32_t)result.fault_kind, (uint32_t)VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_check_architecture("refused compound transfer preserves latch", cpu, &before)) {
        goto done;
    }
    passed = 1;
done:
    if (instance != NULL && vs_instance_destroy(&instance) != VS_OK) passed = 0;
    return passed;
}

static int sh2nc_run_interrupt_inhibit_cases(void)
{
    static const size_t slot_special_fixture_indexes[] = {0U, 3U, 6U, 9U, 12U, 15U, 18U, 21U};

    for (size_t index = 0U;
         index < sizeof sh2nc_interrupt_branch_fixtures /
                     sizeof sh2nc_interrupt_branch_fixtures[0]; ++index) {
        if (!sh2nc_run_interrupt_branch_fixture(&sh2nc_interrupt_branch_fixtures[index])) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: interrupt branch fixture failed: %s\n",
                          sh2nc_interrupt_branch_fixtures[index].name);
            return 0;
        }
    }
    for (size_t index = 0U;
         index < sizeof sh2nc_interrupt_special_fixtures /
                     sizeof sh2nc_interrupt_special_fixtures[0]; ++index) {
        if (!sh2nc_run_interrupt_special_fixture(&sh2nc_interrupt_special_fixtures[index])) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: interrupt special fixture failed: %s\n",
                          sh2nc_interrupt_special_fixtures[index].name);
            return 0;
        }
    }
    for (size_t index = 0U;
         index < sizeof slot_special_fixture_indexes / sizeof slot_special_fixture_indexes[0];
         ++index) {
        const sh2nc_interrupt_special_fixture *fixture =
            &sh2nc_interrupt_special_fixtures[slot_special_fixture_indexes[index]];
        if (!sh2nc_run_interrupt_special_slot(fixture->form, fixture->opcode)) {
            (void)fprintf(stderr, "sh2_noncontrol_contract: interrupt slot fixture failed: %s\n",
                          fixture->name);
            return 0;
        }
    }
    if (!sh2nc_run_ordinary_branch_release()) {
        (void)fputs("sh2_noncontrol_contract: ordinary branch release failed\n", stderr);
        return 0;
    }
    if (!sh2nc_run_chained_interrupt_inhibit()) {
        (void)fputs("sh2_noncontrol_contract: chained interrupt inhibit failed\n", stderr);
        return 0;
    }
    if (!sh2nc_run_refused_inhibit_transaction()) {
        (void)fputs("sh2_noncontrol_contract: refused inhibit transaction failed\n", stderr);
        return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--report-forms") == 0) {
        sh2nc_report_forms_mode = 1;
    } else if (argc != 1) {
        (void)fputs("usage: sh2_noncontrol_contract [--report-forms]\n", stderr);
        return 2;
    }
    if (!sh2nc_report_forms_mode && !sh2nc_run_word_sweep()) return 1;
    if (!sh2nc_check_alu_decode_expectations()) return 1;
    for (size_t index = 0U; index < sizeof sh2nc_vectors / sizeof sh2nc_vectors[0]; ++index) {
        if (!sh2nc_run_vector(&sh2nc_vectors[index])) return 1;
    }
    if (!sh2nc_check_noncontrol_form_coverage()) return 1;
    if (!sh2nc_run_mapped_byte_case("XOR.B through the cache-through RAM alias", UINT16_C(0xceff),
                                    UINT32_C(0x26001020), UINT8_C(0x12), UINT8_C(0xed),
                                    UINT32_C(0x000003f2), UINT32_C(0x000003f2),
                                    VS_GUEST_FAULT_NONE) ||
        !sh2nc_run_mapped_byte_case("XOR.B writes one VDP1 VRAM byte", UINT16_C(0xceff),
                                    UINT32_C(0x05c00000), UINT8_C(0x12), UINT8_C(0xed),
                                    UINT32_C(0x000003f2), UINT32_C(0x000003f2),
                                    VS_GUEST_FAULT_NONE) ||
        !sh2nc_run_mapped_byte_case("TST.B reads a VDP1 drawing-surface byte", UINT16_C(0xcc01),
                                    UINT32_C(0x05c80000), UINT8_C(0x80), UINT8_C(0x80),
                                    UINT32_C(0x000003f2), UINT32_C(0x000003f3),
                                    VS_GUEST_FAULT_NONE) ||
        !sh2nc_run_mapped_byte_case("AND.B final write refuses on the drawing surface",
                                    UINT16_C(0xcd00), UINT32_C(0x05c80000), UINT8_C(0x12),
                                    UINT8_C(0x12), UINT32_C(0x000003f2), UINT32_C(0x000003f2),
                                    VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_run_mapped_byte_case("TAS.B refusal preserves the opposite incoming T",
                                    UINT16_C(0x411b), UINT32_C(0x05c80000), UINT8_C(0), UINT8_C(0),
                                    UINT32_C(0x000003f2), UINT32_C(0x000003f2),
                                    VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_run_mapped_byte_case("AND.B reads read-only SMPC SR before write refusal",
                                    UINT16_C(0xcd00), UINT32_C(0x20100061), UINT8_C(0x80),
                                    UINT8_C(0x80), UINT32_C(0x000003f2), UINT32_C(0x000003f2),
                                    VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_run_mapped_byte_case("TST.B reads read-only SMPC SR", UINT16_C(0xcc01),
                                    UINT32_C(0x20100061), UINT8_C(0x80), UINT8_C(0x80),
                                    UINT32_C(0x000003f2), UINT32_C(0x000003f3),
                                    VS_GUEST_FAULT_NONE) ||
        !sh2nc_run_mapped_byte_case("AND.B reads read-only SMPC OREG before write refusal",
                                    UINT16_C(0xcd00), UINT32_C(0x20100021), UINT8_C(0x35),
                                    UINT8_C(0x35), UINT32_C(0x000003f2), UINT32_C(0x000003f2),
                                    VS_GUEST_FAULT_DATA_RANGE) ||
        !sh2nc_run_mapped_byte_case("TST.B reads read-only SMPC OREG", UINT16_C(0xcc01),
                                    UINT32_C(0x20100021), UINT8_C(0x01), UINT8_C(0x01),
                                    UINT32_C(0x000003f2), UINT32_C(0x000003f2),
                                    VS_GUEST_FAULT_NONE) ||
        !sh2nc_run_smpc_sf_rmw() || !sh2nc_run_conditional_branches() ||
        !sh2nc_run_register_branches() || !sh2nc_run_pc_relative_slots()) {
        return 1;
    }
    if (!sh2nc_run_division_sequences()) return 1;
    if (!sh2nc_run_sr_readback_sequences()) return 1;
    if (!sh2nc_lifecycle_defaults()) return 1;
    if (!sh2nc_run_interrupt_entry()) return 1;
    if (!sh2nc_run_interrupt_refusals() || !sh2nc_run_interrupt_refusal_fault() ||
        !sh2nc_run_waiting_interrupt_observation()) return 1;
    if (!sh2nc_run_interrupt_inhibit_cases()) return 1;
    if (!sh2nc_run_trapa_exceptions()) return 1;
    if (!sh2nc_run_rte_cases()) return 1;
    if (!sh2nc_run_illegal_exceptions()) return 1;
    if (!sh2nc_run_exception_refusals()) return 1;
    if (!sh2nc_run_scsp_tick_cap()) return 1;
    if (!sh2nc_check_all_manual_form_coverage()) return 1;
    if (sh2nc_report_forms_mode) return sh2nc_print_form_report() ? 0 : 1;
    (void)puts("sh2_noncontrol_contract: PASS");
    return 0;
}
