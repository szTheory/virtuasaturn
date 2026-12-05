#ifndef VIRTUASATURN_SH2_NONCONTROL_VECTORS_H
#define VIRTUASATURN_SH2_NONCONTROL_VECTORS_H

#include <stddef.h>
#include <stdint.h>

#define SH2NC_NO_REGISTER UINT8_MAX
#define SH2NC_MEMORY_SPAN_CAPACITY 8U

typedef struct {
    uint32_t address;
    size_t size;
    uint8_t before[SH2NC_MEMORY_SPAN_CAPACITY];
    uint8_t after[SH2NC_MEMORY_SPAN_CAPACITY];
} sh2nc_memory_span;

typedef struct {
    uint32_t sr;
    uint32_t gbr;
    uint32_t vbr;
    uint32_t mach;
    uint32_t macl;
    uint32_t pr;
} sh2nc_special_state;

typedef struct {
    const char *name;
    uint16_t guest_word;
    vs_sh2_form expected_form;
    const char *manual_section;
    uint8_t destination_register;
    uint8_t source_register;
    uint32_t destination_before;
    uint32_t source_before;
    uint8_t auxiliary_register;
    uint32_t auxiliary_before;
    uint32_t expected_auxiliary;
    uint32_t initial_sr;
    uint32_t expected_destination;
    uint32_t expected_sr;
    uint32_t expected_pc_offset;
    uint32_t initial_delay_pending;
    uint32_t initial_delay_target_offset;
    uint32_t expected_delay_pending;
    uint32_t expected_delay_target_offset;
    uint32_t expected_interrupt_inhibit_next;
    uint32_t expected_waiting_for_interrupt;
    uint64_t expected_consumed_ticks;
    uint64_t expected_consumed_instructions;
    vs_advance_stop_reason expected_stop_reason;
    vs_guest_fault_kind expected_fault_kind;
    uint32_t expected_fault_pc_valid;
    uint32_t expected_fault_pc_offset;
    uint32_t expected_fault_opcode_valid;
    uint32_t expected_fault_opcode;
    uint32_t expected_fault_address_valid;
    uint32_t expected_fault_address;
    const sh2nc_memory_span *memory_spans;
    size_t memory_span_count;
    const sh2nc_special_state *special_before;
    const sh2nc_special_state *special_after;
    uint16_t following_word;
    uint8_t following_word_valid;
    uint64_t requested_ticks;
} sh2nc_vector;

#define SH2NC_EXPECT_INTERRUPT_INHIBIT(form) \
    (((form) == VS_SH2_FORM_BT_S_DISP || (form) == VS_SH2_FORM_BF_S_DISP || \
      (form) == VS_SH2_FORM_LDC_RM_SR || (form) == VS_SH2_FORM_LDC_RM_GBR || \
      (form) == VS_SH2_FORM_LDC_RM_VBR || (form) == VS_SH2_FORM_LDC_L_AT_RM_INC_SR || \
      (form) == VS_SH2_FORM_LDC_L_AT_RM_INC_GBR || \
      (form) == VS_SH2_FORM_LDC_L_AT_RM_INC_VBR || (form) == VS_SH2_FORM_STC_SR_RN || \
      (form) == VS_SH2_FORM_STC_GBR_RN || (form) == VS_SH2_FORM_STC_VBR_RN || \
      (form) == VS_SH2_FORM_STC_L_SR_AT_DEC_RN || \
      (form) == VS_SH2_FORM_STC_L_GBR_AT_DEC_RN || \
      (form) == VS_SH2_FORM_STC_L_VBR_AT_DEC_RN || (form) == VS_SH2_FORM_LDS_RM_MACH || \
      (form) == VS_SH2_FORM_LDS_RM_MACL || (form) == VS_SH2_FORM_LDS_RM_PR || \
      (form) == VS_SH2_FORM_LDS_L_AT_RM_INC_MACH || \
      (form) == VS_SH2_FORM_LDS_L_AT_RM_INC_MACL || \
      (form) == VS_SH2_FORM_LDS_L_AT_RM_INC_PR || (form) == VS_SH2_FORM_STS_MACH_RN || \
      (form) == VS_SH2_FORM_STS_MACL_RN || (form) == VS_SH2_FORM_STS_PR_RN || \
      (form) == VS_SH2_FORM_STS_L_MACH_AT_DEC_RN || \
      (form) == VS_SH2_FORM_STS_L_MACL_AT_DEC_RN || \
      (form) == VS_SH2_FORM_STS_L_PR_AT_DEC_RN) ? UINT32_C(1) : UINT32_C(0))

typedef struct {
    const char *name;
    uint16_t opcode;
    vs_sh2_form form;
    uint32_t initial_sr;
    uint32_t taken;
    uint16_t following_word;
    uint32_t first_pc_offset;
    uint32_t target_offset;
    uint32_t expected_slot_sr;
} sh2nc_conditional_branch_fixture;

typedef struct {
    const char *name;
    uint32_t frame_sr;
    uint32_t expected_sr;
    uint16_t slot_opcode;
    uint8_t slot_destination;
    uint32_t expected_slot_value;
    uint32_t expected_slot_inhibit;
} sh2nc_rte_fixture;

/* RTE returns through the restored-PC delay slot. The second case deliberately
 * puts reserved bits in the saved frame word to check the profile's SR mask. */
static const sh2nc_rte_fixture sh2nc_rte_fixtures[] = {
    { "TRAPA/RTE restores saved SR through STC in the slot", UINT32_C(0x000003f2),
      UINT32_C(0x000003f2), UINT16_C(0x0202), 2U, UINT32_C(0x000003f2), UINT32_C(1) },
    { "RTE masks reserved bits in saved SR through MOVT in the slot",
      UINT32_C(0xfffffcf3), UINT32_C(0x000000f3), UINT16_C(0x0329), 3U,
      UINT32_C(1), UINT32_C(0) }
};

/* Literal, manual-sourced BT/BF and BT/S/BF/S observations. The taken/false
 * policy for the delayed forms is the owner-selected Phase 22 profile model. */
static const sh2nc_conditional_branch_fixture sh2nc_conditional_branch_fixtures[] = {
    { "BT/S taken latches before CLRT", UINT16_C(0x8d01), VS_SH2_FORM_BT_S_DISP,
      UINT32_C(0x000003f3), UINT32_C(1), UINT16_C(0x0008), UINT32_C(2), UINT32_C(6),
      UINT32_C(0x000003f2) },
    { "BF/S taken latches before SETT", UINT16_C(0x8f01), VS_SH2_FORM_BF_S_DISP,
      UINT32_C(0x000003f2), UINT32_C(1), UINT16_C(0x0018), UINT32_C(2), UINT32_C(6),
      UINT32_C(0x000003f3) },
    { "BT/S false has no slot before TRAPA", UINT16_C(0x8d01), VS_SH2_FORM_BT_S_DISP,
      UINT32_C(0x000003f2), UINT32_C(0), UINT16_C(0xc305), UINT32_C(2), UINT32_C(6),
      UINT32_C(0x000003f2) },
    { "BF/S false has no slot before TRAPA", UINT16_C(0x8f01), VS_SH2_FORM_BF_S_DISP,
      UINT32_C(0x000003f3), UINT32_C(0), UINT16_C(0xc305), UINT32_C(2), UINT32_C(6),
      UINT32_C(0x000003f3) }
};

static const sh2nc_conditional_branch_fixture sh2nc_ordinary_branch_fixtures[] = {
    { "BT taken branches without a slot", UINT16_C(0x8902), VS_SH2_FORM_BT_DISP,
      UINT32_C(0x000003f3), UINT32_C(1), UINT16_C(0xe111), UINT32_C(8), UINT32_C(8),
      UINT32_C(0x000003f3) },
    { "BT false executes its successor", UINT16_C(0x8902), VS_SH2_FORM_BT_DISP,
      UINT32_C(0x000003f2), UINT32_C(0), UINT16_C(0xe111), UINT32_C(2), UINT32_C(8),
      UINT32_C(0x000003f2) },
    { "BF taken branches without a slot", UINT16_C(0x8b02), VS_SH2_FORM_BF_DISP,
      UINT32_C(0x000003f2), UINT32_C(1), UINT16_C(0xe111), UINT32_C(8), UINT32_C(8),
      UINT32_C(0x000003f2) },
    { "BF false executes its successor", UINT16_C(0x8b02), VS_SH2_FORM_BF_DISP,
      UINT32_C(0x000003f3), UINT32_C(0), UINT16_C(0xe111), UINT32_C(2), UINT32_C(8),
      UINT32_C(0x000003f3) }
};

typedef struct {
    const char *name;
    uint16_t opcode;
    vs_sh2_form form;
    uint32_t initial_sr;
    uint32_t expected_delay_pending;
} sh2nc_interrupt_branch_fixture;

/* D-09: the no-accept boundary is independent of whether BT/S or BF/S
 * creates an architectural delay slot. */
static const sh2nc_interrupt_branch_fixture sh2nc_interrupt_branch_fixtures[] = {
    { "JMP @R3 inhibits acceptance", UINT16_C(0x432b), VS_SH2_FORM_JMP_AT_RM,
      UINT32_C(0x00000032), UINT32_C(1) },
    { "JSR @R3 inhibits acceptance", UINT16_C(0x430b), VS_SH2_FORM_JSR_AT_RM,
      UINT32_C(0x00000032), UINT32_C(1) },
    { "BRA inhibits acceptance", UINT16_C(0xa01e), VS_SH2_FORM_BRA_DISP,
      UINT32_C(0x00000032), UINT32_C(1) },
    { "BSR inhibits acceptance", UINT16_C(0xb01e), VS_SH2_FORM_BSR_DISP,
      UINT32_C(0x00000032), UINT32_C(1) },
    { "RTS inhibits acceptance", UINT16_C(0x000b), VS_SH2_FORM_RTS,
      UINT32_C(0x00000032), UINT32_C(1) },
    { "RTE inhibits acceptance", UINT16_C(0x002b), VS_SH2_FORM_RTE,
      UINT32_C(0x00000032), UINT32_C(1) },
    { "BF/S taken inhibits acceptance", UINT16_C(0x8f1e), VS_SH2_FORM_BF_S_DISP,
      UINT32_C(0x00000032), UINT32_C(1) },
    { "BT/S taken inhibits acceptance", UINT16_C(0x8d1e), VS_SH2_FORM_BT_S_DISP,
      UINT32_C(0x00000033), UINT32_C(1) },
    { "BSRF @R3 inhibits acceptance", UINT16_C(0x0303), VS_SH2_FORM_BSRF_RM,
      UINT32_C(0x00000032), UINT32_C(1) },
    { "BRAF @R3 inhibits acceptance", UINT16_C(0x0323), VS_SH2_FORM_BRAF_RM,
      UINT32_C(0x00000032), UINT32_C(1) },
    { "BT/S false has no slot but inhibits", UINT16_C(0x8d1e), VS_SH2_FORM_BT_S_DISP,
      UINT32_C(0x00000032), UINT32_C(0) },
    { "BF/S false has no slot but inhibits", UINT16_C(0x8f1e), VS_SH2_FORM_BF_S_DISP,
      UINT32_C(0x00000033), UINT32_C(0) }
};

typedef struct {
    const char *name;
    uint16_t opcode;
    vs_sh2_form form;
} sh2nc_interrupt_special_fixture;

static const sh2nc_interrupt_special_fixture sh2nc_interrupt_special_fixtures[] = {
    { "LDC R1,SR", UINT16_C(0x410e), VS_SH2_FORM_LDC_RM_SR },
    { "LDC R1,GBR", UINT16_C(0x411e), VS_SH2_FORM_LDC_RM_GBR },
    { "LDC R1,VBR", UINT16_C(0x412e), VS_SH2_FORM_LDC_RM_VBR },
    { "LDC.L @R1+,SR", UINT16_C(0x4107), VS_SH2_FORM_LDC_L_AT_RM_INC_SR },
    { "LDC.L @R1+,GBR", UINT16_C(0x4117), VS_SH2_FORM_LDC_L_AT_RM_INC_GBR },
    { "LDC.L @R1+,VBR", UINT16_C(0x4127), VS_SH2_FORM_LDC_L_AT_RM_INC_VBR },
    { "STC SR,R1", UINT16_C(0x0102), VS_SH2_FORM_STC_SR_RN },
    { "STC GBR,R1", UINT16_C(0x0112), VS_SH2_FORM_STC_GBR_RN },
    { "STC VBR,R1", UINT16_C(0x0122), VS_SH2_FORM_STC_VBR_RN },
    { "STC.L SR,@-R1", UINT16_C(0x4103), VS_SH2_FORM_STC_L_SR_AT_DEC_RN },
    { "STC.L GBR,@-R1", UINT16_C(0x4113), VS_SH2_FORM_STC_L_GBR_AT_DEC_RN },
    { "STC.L VBR,@-R1", UINT16_C(0x4123), VS_SH2_FORM_STC_L_VBR_AT_DEC_RN },
    { "LDS R1,MACH", UINT16_C(0x410a), VS_SH2_FORM_LDS_RM_MACH },
    { "LDS R1,MACL", UINT16_C(0x411a), VS_SH2_FORM_LDS_RM_MACL },
    { "LDS R1,PR", UINT16_C(0x412a), VS_SH2_FORM_LDS_RM_PR },
    { "LDS.L @R1+,MACH", UINT16_C(0x4106), VS_SH2_FORM_LDS_L_AT_RM_INC_MACH },
    { "LDS.L @R1+,MACL", UINT16_C(0x4116), VS_SH2_FORM_LDS_L_AT_RM_INC_MACL },
    { "LDS.L @R1+,PR", UINT16_C(0x4126), VS_SH2_FORM_LDS_L_AT_RM_INC_PR },
    { "STS MACH,R1", UINT16_C(0x010a), VS_SH2_FORM_STS_MACH_RN },
    { "STS MACL,R1", UINT16_C(0x011a), VS_SH2_FORM_STS_MACL_RN },
    { "STS PR,R1", UINT16_C(0x012a), VS_SH2_FORM_STS_PR_RN },
    { "STS.L MACH,@-R1", UINT16_C(0x4102), VS_SH2_FORM_STS_L_MACH_AT_DEC_RN },
    { "STS.L MACL,@-R1", UINT16_C(0x4112), VS_SH2_FORM_STS_L_MACL_AT_DEC_RN },
    { "STS.L PR,@-R1", UINT16_C(0x4122), VS_SH2_FORM_STS_L_PR_AT_DEC_RN }
};

typedef struct {
    const char *name;
    uint16_t opcode;
    vs_sh2_form form;
    uint32_t issue_offset;
    uint8_t source_register;
    uint32_t initial_source;
    uint16_t slot_word;
    uint32_t slot_r0_value;
    uint32_t target_offset;
    uint32_t initial_pr;
    uint32_t expected_pr_after_branch;
    uint32_t expected_pr_after_slot;
    uint32_t expected_source_after_slot;
} sh2nc_branch_fixture;

/* Literal branch words and operand states exercise the value captured before
 * each real slot, including link and PR writes in the slot itself. */
static const sh2nc_branch_fixture sh2nc_branch_fixtures[] = {
    { "BRA positive displacement", UINT16_C(0xa00e), VS_SH2_FORM_BRA_DISP,
      UINT32_C(0), SH2NC_NO_REGISTER, UINT32_C(0), UINT16_C(0xe400),
      UINT32_C(0x13579bdf), UINT32_C(0x20), UINT32_C(0x06003010),
      UINT32_C(0x06003010), UINT32_C(0x06003010), UINT32_C(0) },
    { "BSR negative displacement links before LDS PR slot", UINT16_C(0xbfea),
      VS_SH2_FORM_BSR_DISP, UINT32_C(0x30), SH2NC_NO_REGISTER, UINT32_C(0),
      UINT16_C(0x402a), UINT32_C(0x0600abcd), UINT32_C(0x08), UINT32_C(0x06003010),
      UINT32_C(0x06004034), UINT32_C(0x0600abcd), UINT32_C(0) },
    { "BRAF target survives source register slot write", UINT16_C(0x0323),
      VS_SH2_FORM_BRAF_RM, UINT32_C(0), UINT8_C(3), UINT32_C(0x1c), UINT16_C(0xe37f),
      UINT32_C(0x13579bdf), UINT32_C(0x20), UINT32_C(0x06003010),
      UINT32_C(0x06003010), UINT32_C(0x06003010), UINT32_C(0x7f) },
    { "BSRF link and target survive source register slot write", UINT16_C(0x0303),
      VS_SH2_FORM_BSRF_RM, UINT32_C(0), UINT8_C(3), UINT32_C(0x24), UINT16_C(0xe37f),
      UINT32_C(0x13579bdf), UINT32_C(0x28), UINT32_C(0x06003010),
      UINT32_C(0x06004004), UINT32_C(0x06004004), UINT32_C(0x7f) },
    { "JMP absolute target survives source register slot write", UINT16_C(0x432b),
      VS_SH2_FORM_JMP_AT_RM, UINT32_C(0), UINT8_C(3), UINT32_C(0x06004030),
      UINT16_C(0xe37f), UINT32_C(0x13579bdf), UINT32_C(0x30), UINT32_C(0x06003010),
      UINT32_C(0x06003010), UINT32_C(0x06003010), UINT32_C(0x7f) },
    { "JSR link and target survive source register slot write", UINT16_C(0x430b),
      VS_SH2_FORM_JSR_AT_RM, UINT32_C(0), UINT8_C(3), UINT32_C(0x06004034),
      UINT16_C(0xe37f), UINT32_C(0x13579bdf), UINT32_C(0x34), UINT32_C(0x06003010),
      UINT32_C(0x06004004), UINT32_C(0x06004004), UINT32_C(0x7f) },
    { "RTS target survives a PR-writing slot", UINT16_C(0x000b), VS_SH2_FORM_RTS,
      UINT32_C(0), SH2NC_NO_REGISTER, UINT32_C(0), UINT16_C(0x402a),
      UINT32_C(0x0600abcd), UINT32_C(0x38), UINT32_C(0x06004038),
      UINT32_C(0x06004038), UINT32_C(0x0600abcd), UINT32_C(0) }
};

typedef struct {
    const char *name;
    uint16_t opcode;
    vs_sh2_form form;
    uint32_t issue_offset;
    uint8_t source_register;
    uint32_t source_value;
    uint32_t expected_target;
    uint32_t expected_pr;
} sh2nc_branch_latch_fixture;

/* Extremal signed branch displacements and uint32_t register-target wrapping
 * are observed after issue only, so no host access is derived from the target. */
static const sh2nc_branch_latch_fixture sh2nc_branch_latch_fixtures[] = {
    { "BRA signed minimum displacement", UINT16_C(0xa800), VS_SH2_FORM_BRA_DISP,
      UINT32_C(0x20), SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0x06003024),
      UINT32_C(0x06003010) },
    { "BRA signed maximum displacement", UINT16_C(0xa7ff), VS_SH2_FORM_BRA_DISP,
      UINT32_C(0x20), SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0x06005022),
      UINT32_C(0x06003010) },
    { "BRAF negative register offset wraps to issue PC", UINT16_C(0x0323),
      VS_SH2_FORM_BRAF_RM, UINT32_C(0), UINT8_C(3), UINT32_C(0xfffffffc),
      UINT32_C(0x06004000), UINT32_C(0x06003010) },
    { "BSRF positive register offset wraps modulo 32 bits", UINT16_C(0x0303),
      VS_SH2_FORM_BSRF_RM, UINT32_C(0), UINT8_C(3), UINT32_C(0x7ffffffc),
      UINT32_C(0x86004000), UINT32_C(0x06004004) }
};

typedef struct {
    const char *name;
    uint16_t opcode;
    vs_sh2_form form;
    uint32_t target_offset;
    uint32_t data_address_offset;
    uint32_t data_width;
    uint32_t data_value;
    uint32_t ordinary_base_decoy_offset;
    uint32_t ordinary_base_decoy_value;
    uint8_t destination_register;
    uint32_t expected_value;
} sh2nc_pc_slot_fixture;

/* MOV.W/MOV.L slots derive their data address from the pending branch target;
 * decoys at the ordinary instruction PC base make the two models observable. */
static const sh2nc_pc_slot_fixture sh2nc_pc_slot_fixtures[] = {
    { "slot MOV.W disp 0 reads target-derived slot word", UINT16_C(0x9100),
      VS_SH2_FORM_MOV_W_AT_DISP_PC_RN, UINT32_C(0x20), UINT32_C(0x22), UINT32_C(2),
      UINT32_C(0x9100), UINT32_C(6), UINT32_C(0x8123), UINT8_C(1), UINT32_C(0xffff9100) },
    { "slot MOV.W disp 255 sign extends target data", UINT16_C(0x91ff),
      VS_SH2_FORM_MOV_W_AT_DISP_PC_RN, UINT32_C(0x20), UINT32_C(0x220), UINT32_C(2),
      UINT32_C(0x80ff), UINT32_C(0x204), UINT32_C(0x2468), UINT8_C(1), UINT32_C(0xffff80ff) },
    { "slot MOV.W half-aligned target keeps T plus 2 base", UINT16_C(0x9101),
      VS_SH2_FORM_MOV_W_AT_DISP_PC_RN, UINT32_C(0x22), UINT32_C(0x26), UINT32_C(2),
      UINT32_C(0x8123), UINT32_C(8), UINT32_C(0x1234), UINT8_C(1), UINT32_C(0xffff8123) },
    { "slot MOV.L aligned target uses aligned T plus 2", UINT16_C(0xd200),
      VS_SH2_FORM_MOV_L_AT_DISP_PC_RN, UINT32_C(0x20), UINT32_C(0x20), UINT32_C(4),
      UINT32_C(0x89abd200), UINT32_C(4), UINT32_C(0x01234567), UINT8_C(2),
      UINT32_C(0x89abd200) },
    { "slot MOV.L half-aligned target aligns T plus 2 down", UINT16_C(0xd200),
      VS_SH2_FORM_MOV_L_AT_DISP_PC_RN, UINT32_C(0x22), UINT32_C(0x24), UINT32_C(4),
      UINT32_C(0xd2005a5a), UINT32_C(4), UINT32_C(0x3456789a), UINT8_C(2),
      UINT32_C(0xd2005a5a) },
    { "slot MOV.L disp 255 reads target data", UINT16_C(0xd2ff),
      VS_SH2_FORM_MOV_L_AT_DISP_PC_RN, UINT32_C(0x22), UINT32_C(0x420), UINT32_C(4),
      UINT32_C(0xfedcba98), UINT32_C(0x400), UINT32_C(0x12345678), UINT8_C(2),
      UINT32_C(0xfedcba98) }
};

static const sh2nc_memory_span sh2nc_sentinel_span[] = {
    {
        .address = UINT32_C(0x06020020),
        .size = 4U,
        .before = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
        .after = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)}
    }
};

static const sh2nc_memory_span sh2nc_gbr_and_byte_span[] = {
    { .address = UINT32_C(0x06001020), .size = 4U,
      .before = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0xa1), UINT8_C(0x02), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_gbr_or_byte_span[] = {
    { .address = UINT32_C(0x06001020), .size = 4U,
      .before = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0xa1), UINT8_C(0xf2), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_gbr_xor_byte_span[] = {
    { .address = UINT32_C(0x06001020), .size = 4U,
      .before = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0xa1), UINT8_C(0x4d), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_gbr_tst_byte_span[] = {
    { .address = UINT32_C(0x06001020), .size = 4U,
      .before = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_mov_w_store_span[] = {
    { .address = UINT32_C(0x06020020), .size = 4U,
      .before = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0xab), UINT8_C(0xcd), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_mov_l_store_span[] = {
    { .address = UINT32_C(0x06020020), .size = 4U,
      .before = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0x12), UINT8_C(0x34), UINT8_C(0x56), UINT8_C(0x78)} }
};
static const sh2nc_memory_span sh2nc_tas_zero_span[] = {
    { .address = UINT32_C(0x06001020), .size = 4U,
      .before = {UINT8_C(0), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0x80), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_tas_nonzero_span[] = {
    { .address = UINT32_C(0x06001020), .size = 4U,
      .before = {UINT8_C(0x22), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0xa2), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_tas_repeat_span[] = {
    { .address = UINT32_C(0x06001020), .size = 4U,
      .before = {UINT8_C(0), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0x80), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)} }
};

static const sh2nc_memory_span sh2nc_special_read_span[] = {
    {
        .address = UINT32_C(0x06020020),
        .size = 4U,
        .before = {UINT8_C(0x12), UINT8_C(0x34), UINT8_C(0x56), UINT8_C(0x78)},
        .after = {UINT8_C(0x12), UINT8_C(0x34), UINT8_C(0x56), UINT8_C(0x78)}
    }
};

static const sh2nc_memory_span sh2nc_special_ones_span[] = {
    {
        .address = UINT32_C(0x06020020),
        .size = 4U,
        .before = {UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff)},
        .after = {UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff)}
    }
};

static const sh2nc_memory_span sh2nc_special_reserved_span[] = {
    {
        .address = UINT32_C(0x06020020),
        .size = 4U,
        .before = {UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xfc), UINT8_C(0x0c)},
        .after = {UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xfc), UINT8_C(0x0c)}
    }
};

static const sh2nc_memory_span sh2nc_special_store_span[] = {
    {
        .address = UINT32_C(0x06020020),
        .size = 4U,
        .before = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
        .after = {UINT8_C(0x12), UINT8_C(0x34), UINT8_C(0x56), UINT8_C(0x78)}
    }
};

static const sh2nc_memory_span sh2nc_special_edge_span[] = {
    {
        .address = UINT32_C(0x060ffffc),
        .size = 4U,
        .before = {UINT8_C(0x91), UINT8_C(0x82), UINT8_C(0x73), UINT8_C(0x64)},
        .after = {UINT8_C(0x91), UINT8_C(0x82), UINT8_C(0x73), UINT8_C(0x64)}
    }
};

static const sh2nc_special_state sh2nc_special_default = {
    UINT32_C(0x000003f3), UINT32_C(0x06001000), UINT32_C(0x06002000),
    UINT32_C(0x13579bdf), UINT32_C(0x2468ace0), UINT32_C(0x06003002)
};

#define SH2NC_DECLARE_SPECIAL_STATE(symbol, sr_value, gbr_value, vbr_value, mach_value, macl_value, \
                                    pr_value) \
    static const sh2nc_special_state symbol = { \
        (sr_value), (gbr_value), (vbr_value), (mach_value), (macl_value), (pr_value) \
    }

SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_asymmetric, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
#define SH2NC_DECLARE_MULTIPLY_STATE(symbol, mach_value, macl_value) \
    SH2NC_DECLARE_SPECIAL_STATE((symbol), UINT32_C(0x000003f3), UINT32_C(0x11223344), \
        UINT32_C(0x55667788), (mach_value), (macl_value), UINT32_C(0x01234567))
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_mul_l_ones, UINT32_C(0x99aabbcc), UINT32_C(0x00000001));
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_mul_l_sign, UINT32_C(0x99aabbcc), UINT32_C(0x80000000));
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_muls_positive, UINT32_C(0x99aabbcc), UINT32_C(0x3fff0001));
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_muls_negative, UINT32_C(0x99aabbcc), UINT32_C(0x00008000));
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_mulu_max, UINT32_C(0x99aabbcc), UINT32_C(0xfffe0001));
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_dmuls_negative, UINT32_C(0xffffffff), UINT32_C(0xfffffffa));
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_dmuls_minimum, UINT32_C(0x40000000), UINT32_C(0x00000000));
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_dmuls_sign, UINT32_C(0xffffffff), UINT32_C(0x80000000));
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_dmulu_max, UINT32_C(0xfffffffe), UINT32_C(0x00000001));
SH2NC_DECLARE_MULTIPLY_STATE(sh2nc_dmulu_alias, UINT32_C(0x40000001), UINT32_C(0x00000001));
#undef SH2NC_DECLARE_MULTIPLY_STATE
#define SH2NC_DECLARE_MAC_STATE(symbol, sr_value, mach_value, macl_value) \
    SH2NC_DECLARE_SPECIAL_STATE((symbol), (sr_value), UINT32_C(0x11223344), \
        UINT32_C(0x55667788), (mach_value), (macl_value), UINT32_C(0x01234567))
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_carry_before, UINT32_C(0x000003f1), UINT32_C(1),
    UINT32_C(0xfffffffc));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_carry_after, UINT32_C(0x000003f1), UINT32_C(2),
    UINT32_C(2));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_wrap_before, UINT32_C(0x000003f1), UINT32_MAX,
    UINT32_MAX);
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_wrap_after, UINT32_C(0x000003f1), UINT32_C(0),
    UINT32_C(0));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_zero_before, UINT32_C(0x000003f1), UINT32_C(0), UINT32_C(0));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_alias_after, UINT32_C(0x000003f1), UINT32_MAX,
    UINT32_C(0xfffffff4));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_sat_pos_before, UINT32_C(0x000003f3),
    UINT32_C(0x13579bde), UINT32_C(0x7fffffff));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_sat_pos_after, UINT32_C(0x000003f3),
    UINT32_C(0x13579bde), UINT32_C(0x7fffffff));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_sat_neg_before, UINT32_C(0x000003f2),
    UINT32_C(0x13579bdf), UINT32_C(0x80000000));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_sat_neg_after, UINT32_C(0x000003f2),
    UINT32_C(0x13579bdf), UINT32_C(0x80000000));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_endpoint_pos_before, UINT32_C(0x000003f3),
    UINT32_C(0x2468ace0), UINT32_C(0x4000fffe));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_endpoint_pos_after, UINT32_C(0x000003f3),
    UINT32_C(0x2468ace0), UINT32_C(0x7fffffff));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_endpoint_neg_before, UINT32_C(0x000003f2),
    UINT32_C(0x2468ace1), UINT32_C(0x80000001));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_word_endpoint_neg_after, UINT32_C(0x000003f2),
    UINT32_C(0x2468ace1), UINT32_C(0x80000000));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_carry_before, UINT32_C(0x000003f1), UINT32_C(1),
    UINT32_C(0xfffffffc));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_carry_after, UINT32_C(0x000003f1), UINT32_C(2),
    UINT32_C(2));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_wrap_before, UINT32_C(0x000003f1), UINT32_MAX,
    UINT32_MAX);
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_wrap_after, UINT32_C(0x000003f1), UINT32_C(0),
    UINT32_C(0));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_alias_after, UINT32_C(0x000003f1), UINT32_MAX,
    UINT32_C(0xfffffff4));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_sat_pos_endpoint_before, UINT32_C(0x000003f3),
    UINT32_C(0x12347fff), UINT32_C(0xfffffff0));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_sat_pos_endpoint_after, UINT32_C(0x000003f3),
    UINT32_C(0x00007fff), UINT32_MAX);
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_sat_pos_over_before, UINT32_C(0x000003f2),
    UINT32_C(0xa5a57fff), UINT32_MAX);
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_sat_pos_over_after, UINT32_C(0x000003f2),
    UINT32_C(0x00007fff), UINT32_MAX);
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_sat_neg_endpoint_before, UINT32_C(0x000003f3),
    UINT32_C(0xabcd8000), UINT32_C(0x00000010));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_sat_neg_endpoint_after, UINT32_C(0x000003f3),
    UINT32_C(0xffff8000), UINT32_C(0));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_sat_neg_over_before, UINT32_C(0x000003f2),
    UINT32_C(0x13578000), UINT32_C(0));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_long_sat_neg_over_after, UINT32_C(0x000003f2),
    UINT32_C(0xffff8000), UINT32_C(0));
SH2NC_DECLARE_MAC_STATE(sh2nc_mac_fault_before, UINT32_C(0x000003f3),
    UINT32_C(0x76543210), UINT32_C(0x89abcdef));
#undef SH2NC_DECLARE_MAC_STATE
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_mask_sr, UINT32_C(0xdeadbeef), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_sr_zero, UINT32_C(0), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_sr_t0, UINT32_C(0x000003f2), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_sr_reserved, UINT32_C(0), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_ldc_gbr, UINT32_C(0x000003f3), UINT32_C(0x89abcdef),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_ldc_vbr, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x76543210), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_lds_mach, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x13572468), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_lds_macl, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0x24681357), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_lds_pr, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0xfedcba98));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_lmac_zero, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0), UINT32_C(0), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_loaded_gbr, UINT32_C(0x000003f3), UINT32_C(0x12345678),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_loaded_vbr, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x12345678), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_loaded_mach, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x12345678), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_loaded_macl, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0x12345678), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_loaded_pr, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x12345678));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_loaded_sr, UINT32_C(0x000003f3), UINT32_C(0x11223344),
    UINT32_C(0x55667788), UINT32_C(0x99aabbcc), UINT32_C(0xddeeff00), UINT32_C(0x01234567));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_transfer_gbr_byte, UINT32_C(0x000003f2), UINT32_C(0x0601ff21),
    UINT32_C(0x06002000), UINT32_C(0x13579bdf), UINT32_C(0x2468ace0), UINT32_C(0x06003002));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_transfer_gbr_word, UINT32_C(0x000003f2), UINT32_C(0x0601fe22),
    UINT32_C(0x06002000), UINT32_C(0x13579bdf), UINT32_C(0x2468ace0), UINT32_C(0x06003002));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_transfer_gbr_long, UINT32_C(0x000003f2), UINT32_C(0x0601fc24),
    UINT32_C(0x06002000), UINT32_C(0x13579bdf), UINT32_C(0x2468ace0), UINT32_C(0x06003002));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_vdp2_byte, UINT32_C(0x000003f2), UINT32_C(0x05e00000),
    UINT32_C(0x06002000), UINT32_C(0x13579bdf), UINT32_C(0x2468ace0), UINT32_C(0x06003002));
SH2NC_DECLARE_SPECIAL_STATE(sh2nc_special_unmapped_byte, UINT32_C(0x000003f2), UINT32_C(0x06100000),
    UINT32_C(0x06002000), UINT32_C(0x13579bdf), UINT32_C(0x2468ace0), UINT32_C(0x06003002));

#define SH2NC_DECLARE_STORE_SPAN(symbol, b0, b1, b2, b3, a0, a1, a2, a3) \
    static const sh2nc_memory_span symbol[] = { \
        { .address = UINT32_C(0x06020020), .size = 4U, \
          .before = {(b0), (b1), (b2), (b3)}, .after = {(a0), (a1), (a2), (a3)} } \
    }

SH2NC_DECLARE_STORE_SPAN(sh2nc_store_sr_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0), UINT8_C(0), UINT8_C(0x03), UINT8_C(0xf3));
SH2NC_DECLARE_STORE_SPAN(sh2nc_store_gbr_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x11), UINT8_C(0x22), UINT8_C(0x33), UINT8_C(0x44));
SH2NC_DECLARE_STORE_SPAN(sh2nc_store_vbr_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x55), UINT8_C(0x66), UINT8_C(0x77), UINT8_C(0x88));
SH2NC_DECLARE_STORE_SPAN(sh2nc_store_mach_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x99), UINT8_C(0xaa), UINT8_C(0xbb), UINT8_C(0xcc));
SH2NC_DECLARE_STORE_SPAN(sh2nc_store_macl_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0xdd), UINT8_C(0xee), UINT8_C(0xff), UINT8_C(0));
SH2NC_DECLARE_STORE_SPAN(sh2nc_store_pr_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x01), UINT8_C(0x23), UINT8_C(0x45), UINT8_C(0x67));

SH2NC_DECLARE_STORE_SPAN(sh2nc_predec_byte_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0xab), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4));
SH2NC_DECLARE_STORE_SPAN(sh2nc_predec_word_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0xab), UINT8_C(0xcd), UINT8_C(0xc3), UINT8_C(0xd4));
SH2NC_DECLARE_STORE_SPAN(sh2nc_predec_long_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x89), UINT8_C(0xab), UINT8_C(0xcd), UINT8_C(0xef));
SH2NC_DECLARE_STORE_SPAN(sh2nc_predec_alias_byte_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x21), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4));
SH2NC_DECLARE_STORE_SPAN(sh2nc_predec_alias_word_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0), UINT8_C(0x22), UINT8_C(0xc3), UINT8_C(0xd4));
SH2NC_DECLARE_STORE_SPAN(sh2nc_predec_alias_long_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x06), UINT8_C(0x02), UINT8_C(0x00), UINT8_C(0x24));
SH2NC_DECLARE_STORE_SPAN(sh2nc_transfer_load_byte_span, UINT8_C(0x80), UINT8_C(0x12), UINT8_C(0x34),
    UINT8_C(0x56), UINT8_C(0x80), UINT8_C(0x12), UINT8_C(0x34), UINT8_C(0x56));
SH2NC_DECLARE_STORE_SPAN(sh2nc_transfer_load_word_span, UINT8_C(0x80), UINT8_C(0x01), UINT8_C(0x34),
    UINT8_C(0x56), UINT8_C(0x80), UINT8_C(0x01), UINT8_C(0x34), UINT8_C(0x56));
SH2NC_DECLARE_STORE_SPAN(sh2nc_transfer_load_long_span, UINT8_C(0x89), UINT8_C(0xab), UINT8_C(0xcd),
    UINT8_C(0xef), UINT8_C(0x89), UINT8_C(0xab), UINT8_C(0xcd), UINT8_C(0xef));
SH2NC_DECLARE_STORE_SPAN(sh2nc_disp_store_byte_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0xab), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4));
SH2NC_DECLARE_STORE_SPAN(sh2nc_disp_alias_byte_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x11), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4));
SH2NC_DECLARE_STORE_SPAN(sh2nc_disp_store_word_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0xab), UINT8_C(0xcd), UINT8_C(0xc3), UINT8_C(0xd4));
SH2NC_DECLARE_STORE_SPAN(sh2nc_disp_store_long_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x89), UINT8_C(0xab), UINT8_C(0xcd), UINT8_C(0xef));
SH2NC_DECLARE_STORE_SPAN(sh2nc_index_alias_store_long_span, UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3),
    UINT8_C(0xd4), UINT8_C(0x06), UINT8_C(0x02), UINT8_C(0x00), UINT8_C(0x20));
static const sh2nc_memory_span sh2nc_transfer_edge_span[] = {
    { .address = UINT32_C(0x060ffffc), .size = 4U,
      .before = {UINT8_C(0x91), UINT8_C(0x82), UINT8_C(0x73), UINT8_C(0x64)},
      .after = {UINT8_C(0x91), UINT8_C(0x82), UINT8_C(0x73), UINT8_C(0x64)} }
};

static const sh2nc_memory_span sh2nc_mac_word_2_3_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0x00), UINT8_C(0x02), UINT8_C(0xa1), UINT8_C(0xb2),
                 UINT8_C(0x00), UINT8_C(0x03), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0x00), UINT8_C(0x02), UINT8_C(0xa1), UINT8_C(0xb2),
                UINT8_C(0x00), UINT8_C(0x03), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_mac_word_alias_span[] = {
    { .address = UINT32_C(0x06020020), .size = 4U,
      .before = {UINT8_C(0xff), UINT8_C(0xfd), UINT8_C(0x00), UINT8_C(0x04)},
      .after = {UINT8_C(0xff), UINT8_C(0xfd), UINT8_C(0x00), UINT8_C(0x04)} }
};
static const sh2nc_memory_span sh2nc_mac_word_ones_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0x00), UINT8_C(0x01), UINT8_C(0xa1), UINT8_C(0xb2),
                 UINT8_C(0x00), UINT8_C(0x01), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0x00), UINT8_C(0x01), UINT8_C(0xa1), UINT8_C(0xb2),
                UINT8_C(0x00), UINT8_C(0x01), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_mac_word_max_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0x7f), UINT8_C(0xff), UINT8_C(0xa1), UINT8_C(0xb2),
                 UINT8_C(0x7f), UINT8_C(0xff), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0x7f), UINT8_C(0xff), UINT8_C(0xa1), UINT8_C(0xb2),
                UINT8_C(0x7f), UINT8_C(0xff), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_mac_word_min_max_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0x80), UINT8_C(0x00), UINT8_C(0xa1), UINT8_C(0xb2),
                 UINT8_C(0x7f), UINT8_C(0xff), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0x80), UINT8_C(0x00), UINT8_C(0xa1), UINT8_C(0xb2),
                UINT8_C(0x7f), UINT8_C(0xff), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_mac_word_one_neg_one_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0x00), UINT8_C(0x01), UINT8_C(0xa1), UINT8_C(0xb2),
                 UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xc3), UINT8_C(0xd4)},
      .after = {UINT8_C(0x00), UINT8_C(0x01), UINT8_C(0xa1), UINT8_C(0xb2),
                UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xc3), UINT8_C(0xd4)} }
};
static const sh2nc_memory_span sh2nc_mac_long_2_3_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(2),
                 UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(3)},
      .after = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(2),
                UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(3)} }
};
static const sh2nc_memory_span sh2nc_mac_long_alias_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xfd),
                 UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(4)},
      .after = {UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xfd),
                UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(4)} }
};
static const sh2nc_memory_span sh2nc_mac_long_ones_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(1),
                 UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(1)},
      .after = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(1),
                UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(1)} }
};
static const sh2nc_memory_span sh2nc_mac_long_four_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(4),
                 UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(4)},
      .after = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(4),
                UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(4)} }
};
static const sh2nc_memory_span sh2nc_mac_long_one_neg16_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(1),
                 UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xf0)},
      .after = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(1),
                UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xf0)} }
};
static const sh2nc_memory_span sh2nc_mac_long_one_neg1_span[] = {
    { .address = UINT32_C(0x06020020), .size = 8U,
      .before = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(1),
                 UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff)},
      .after = {UINT8_C(0), UINT8_C(0), UINT8_C(0), UINT8_C(1),
                UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff), UINT8_C(0xff)} }
};

#undef SH2NC_DECLARE_STORE_SPAN

#define SH2NC_TRANSFER_VECTOR(case_name, word, form, section, destination, source, dest_before, src_before, \
                              dest_after, auxiliary, aux_before, aux_after, spans, count) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (destination), .source_register = (source), \
        .destination_before = (dest_before), .source_before = (src_before), \
        .auxiliary_register = (auxiliary), .auxiliary_before = (aux_before), \
        .expected_auxiliary = (aux_after), .initial_sr = UINT32_C(0x000003f2), \
        .expected_destination = (dest_after), .expected_sr = UINT32_C(0x000003f2), \
        .expected_pc_offset = UINT32_C(2), .initial_delay_pending = UINT32_C(0), \
        .initial_delay_target_offset = UINT32_C(0), .expected_delay_pending = UINT32_C(0), \
        .expected_delay_target_offset = UINT32_C(0), .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED, \
        .expected_fault_kind = VS_GUEST_FAULT_NONE, .expected_fault_pc_valid = UINT32_C(0), \
        .expected_fault_pc_offset = UINT32_C(0), .expected_fault_opcode_valid = UINT32_C(0), \
        .expected_fault_opcode = UINT32_C(0), .expected_fault_address_valid = UINT32_C(0), \
        .expected_fault_address = UINT32_C(0), .memory_spans = (spans), \
        .memory_span_count = (count), .special_before = NULL, .special_after = NULL, \
        .following_word = UINT16_C(0), .following_word_valid = UINT8_C(0), \
        .requested_ticks = UINT64_C(1) \
    }

#define SH2NC_TRANSFER_FAULT(case_name, word, form, section, destination, source, dest_before, src_before, \
                             auxiliary, aux_before, fault_kind_value, fault_address_value, spans, count) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (destination), .source_register = (source), \
        .destination_before = (dest_before), .source_before = (src_before), \
        .auxiliary_register = (auxiliary), .auxiliary_before = (aux_before), \
        .expected_auxiliary = (aux_before), .initial_sr = UINT32_C(0x000003f2), \
        .expected_destination = (dest_before), .expected_sr = UINT32_C(0x000003f2), \
        .expected_pc_offset = UINT32_C(0), .initial_delay_pending = UINT32_C(0), \
        .initial_delay_target_offset = UINT32_C(0), .expected_delay_pending = UINT32_C(0), \
        .expected_delay_target_offset = UINT32_C(0), .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_GUEST_FAULT, \
        .expected_fault_kind = (fault_kind_value), .expected_fault_pc_valid = UINT32_C(1), \
        .expected_fault_pc_offset = UINT32_C(0), .expected_fault_opcode_valid = UINT32_C(1), \
        .expected_fault_opcode = (word), .expected_fault_address_valid = UINT32_C(1), \
        .expected_fault_address = (fault_address_value), .memory_spans = (spans), \
        .memory_span_count = (count), .special_before = NULL, .special_after = NULL, \
        .following_word = UINT16_C(0), .following_word_valid = UINT8_C(0), \
        .requested_ticks = UINT64_C(1) \
    }

#define SH2NC_TRANSFER_GBR_VECTOR(case_name, word, form, section, state, destination, source, \
                                  dest_before, src_before, dest_after, spans, count) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (destination), .source_register = (source), \
        .destination_before = (dest_before), .source_before = (src_before), \
        .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0), \
        .expected_auxiliary = UINT32_C(0), .initial_sr = (state).sr, \
        .expected_destination = (dest_after), .expected_sr = (state).sr, \
        .expected_pc_offset = UINT32_C(2), .initial_delay_pending = UINT32_C(0), \
        .initial_delay_target_offset = UINT32_C(0), .expected_delay_pending = UINT32_C(0), \
        .expected_delay_target_offset = UINT32_C(0), .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED, \
        .expected_fault_kind = VS_GUEST_FAULT_NONE, .expected_fault_pc_valid = UINT32_C(0), \
        .expected_fault_pc_offset = UINT32_C(0), .expected_fault_opcode_valid = UINT32_C(0), \
        .expected_fault_opcode = UINT32_C(0), .expected_fault_address_valid = UINT32_C(0), \
        .expected_fault_address = UINT32_C(0), .memory_spans = (spans), \
        .memory_span_count = (count), .special_before = &(state), .special_after = &(state), \
        .following_word = UINT16_C(0), .following_word_valid = UINT8_C(0), \
        .requested_ticks = UINT64_C(1) \
    }

#define SH2NC_SUCCESS_VECTOR(case_name, word, form, section, destination, source, dest_before, src_before, \
                             sr_before, dest_after, sr_after, pc_offset, delay_pending, delay_target, \
                             delay_pending_after, delay_target_after, waiting_after, stop) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (destination), .source_register = (source), \
        .destination_before = (dest_before), .source_before = (src_before), \
        .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0), \
        .expected_auxiliary = UINT32_C(0), \
        .initial_sr = (sr_before), .expected_destination = (dest_after), .expected_sr = (sr_after), \
        .expected_pc_offset = (pc_offset), .initial_delay_pending = (delay_pending), \
        .initial_delay_target_offset = (delay_target), \
        .expected_delay_pending = (delay_pending_after), \
        .expected_delay_target_offset = (delay_target_after), \
        .expected_waiting_for_interrupt = (waiting_after), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = (stop), .expected_fault_kind = VS_GUEST_FAULT_NONE, \
        .expected_fault_pc_valid = UINT32_C(0), .expected_fault_pc_offset = UINT32_C(0), \
        .expected_fault_opcode_valid = UINT32_C(0), .expected_fault_opcode = UINT32_C(0), \
        .expected_fault_address_valid = UINT32_C(0), .expected_fault_address = UINT32_C(0), \
        .memory_spans = sh2nc_sentinel_span, .memory_span_count = 1U, \
        .special_before = NULL, .special_after = NULL, .following_word = UINT16_C(0), \
        .following_word_valid = UINT8_C(0), .requested_ticks = UINT64_C(1) \
    }

#define SH2NC_ALU_VECTOR(case_name, word, form, section, destination, source, dest_before, src_before, \
                         sr_before, dest_after, sr_after) \
    SH2NC_SUCCESS_VECTOR((case_name), (word), (form), (section), (destination), (source), (dest_before), \
        (src_before), (sr_before), (dest_after), (sr_after), 2U, 0U, 0U, 0U, 0U, 0U, \
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED)

#define SH2NC_GBR_BYTE_VECTOR(case_name, word, form, section, sr_after, spans) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = 0U, .source_register = SH2NC_NO_REGISTER, \
        .destination_before = UINT32_C(0x21), .source_before = UINT32_C(0), \
        .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0), \
        .expected_auxiliary = UINT32_C(0), .initial_sr = UINT32_C(0x000003f2), \
        .expected_destination = UINT32_C(0x21), .expected_sr = (sr_after), \
        .expected_pc_offset = UINT32_C(2), .initial_delay_pending = UINT32_C(0), \
        .initial_delay_target_offset = UINT32_C(0), .expected_delay_pending = UINT32_C(0), \
        .expected_delay_target_offset = UINT32_C(0), .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED, \
        .expected_fault_kind = VS_GUEST_FAULT_NONE, .expected_fault_pc_valid = UINT32_C(0), \
        .expected_fault_pc_offset = UINT32_C(0), .expected_fault_opcode_valid = UINT32_C(0), \
        .expected_fault_opcode = UINT32_C(0), .expected_fault_address_valid = UINT32_C(0), \
        .expected_fault_address = UINT32_C(0), .memory_spans = (spans), .memory_span_count = 1U, \
        .special_before = NULL, .special_after = NULL, .following_word = UINT16_C(0), \
        .following_word_valid = UINT8_C(0), .requested_ticks = UINT64_C(1) \
    }

#define SH2NC_TAS_VECTOR(case_name, word, form, dest_before, sr_before, sr_after, pc_offset, ticks, \
                         following, spans) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = "Renesas Rev. 5 sec. 6.1.68", \
        .destination_register = 1U, .source_register = SH2NC_NO_REGISTER, \
        .destination_before = (dest_before), .source_before = UINT32_C(0), \
        .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0), \
        .expected_auxiliary = UINT32_C(0), .initial_sr = (sr_before), \
        .expected_destination = (dest_before), .expected_sr = (sr_after), \
        .expected_pc_offset = (pc_offset), .initial_delay_pending = UINT32_C(0), \
        .initial_delay_target_offset = UINT32_C(0), .expected_delay_pending = UINT32_C(0), \
        .expected_delay_target_offset = UINT32_C(0), .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = (ticks), .expected_consumed_instructions = (ticks), \
        .expected_stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED, \
        .expected_fault_kind = VS_GUEST_FAULT_NONE, .expected_fault_pc_valid = UINT32_C(0), \
        .expected_fault_pc_offset = UINT32_C(0), .expected_fault_opcode_valid = UINT32_C(0), \
        .expected_fault_opcode = UINT32_C(0), .expected_fault_address_valid = UINT32_C(0), \
        .expected_fault_address = UINT32_C(0), .memory_spans = (spans), .memory_span_count = 1U, \
        .special_before = NULL, .special_after = NULL, .following_word = (following), \
        .following_word_valid = (ticks) == UINT64_C(2) ? UINT8_C(1) : UINT8_C(0), \
        .requested_ticks = (ticks) \
    }

#define SH2NC_FAULT_VECTOR(case_name, word, form, section, destination, source, dest_before, src_before, \
                           sr_before, pc_offset, delay_pending, delay_target, fault_kind, \
                           fault_pc_offset, fault_opcode, fault_address_valid, fault_address) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (destination), .source_register = (source), \
        .destination_before = (dest_before), .source_before = (src_before), \
        .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0), \
        .expected_auxiliary = UINT32_C(0), \
        .initial_sr = (sr_before), .expected_destination = (dest_before), \
        .expected_sr = (sr_before), .expected_pc_offset = (pc_offset), \
        .initial_delay_pending = (delay_pending), \
        .initial_delay_target_offset = (delay_target), \
        .expected_delay_pending = (delay_pending), \
        .expected_delay_target_offset = (delay_target), \
        .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_GUEST_FAULT, \
        .expected_fault_kind = (fault_kind), \
        .expected_fault_pc_valid = UINT32_C(1), .expected_fault_pc_offset = (fault_pc_offset), \
        .expected_fault_opcode_valid = UINT32_C(1), .expected_fault_opcode = (fault_opcode), \
        .expected_fault_address_valid = (fault_address_valid), \
        .expected_fault_address = (fault_address), \
        .memory_spans = sh2nc_sentinel_span, .memory_span_count = 1U, \
        .special_before = NULL, .special_after = NULL, .following_word = UINT16_C(0), \
        .following_word_valid = UINT8_C(0), .requested_ticks = UINT64_C(1) \
    }

#define SH2NC_SPECIAL_SUCCESS_VECTOR(case_name, word, form, section, destination, source, dest_before, \
                                     dest_after, src_before, before_state, after_state, pc_offset, \
                                     spans, count) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (destination), .source_register = (source), \
        .destination_before = (dest_before), .source_before = (src_before), \
        .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0), \
        .expected_auxiliary = UINT32_C(0), \
        .initial_sr = (before_state).sr, .expected_destination = (dest_after), \
        .expected_sr = (after_state).sr, .expected_pc_offset = (pc_offset), \
        .initial_delay_pending = UINT32_C(0), .initial_delay_target_offset = UINT32_C(0), \
        .expected_delay_pending = UINT32_C(0), .expected_delay_target_offset = UINT32_C(0), \
        .expected_interrupt_inhibit_next = SH2NC_EXPECT_INTERRUPT_INHIBIT(form), \
        .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED, \
        .expected_fault_kind = VS_GUEST_FAULT_NONE, \
        .expected_fault_pc_valid = UINT32_C(0), .expected_fault_pc_offset = UINT32_C(0), \
        .expected_fault_opcode_valid = UINT32_C(0), .expected_fault_opcode = UINT32_C(0), \
        .expected_fault_address_valid = UINT32_C(0), .expected_fault_address = UINT32_C(0), \
        .memory_spans = (spans), .memory_span_count = (count), \
        .special_before = &(before_state), .special_after = &(after_state), \
        .following_word = UINT16_C(0), .following_word_valid = UINT8_C(0), \
        .requested_ticks = UINT64_C(1) \
    }

#define SH2NC_MULTIPLY_VECTOR(case_name, word, form, section, destination, source, dest_before, \
                              src_before, before_state, after_state) \
    SH2NC_SPECIAL_SUCCESS_VECTOR((case_name), (word), (form), (section), (destination), (source), \
        (dest_before), (dest_before), (src_before), (before_state), (after_state), 2U, \
        sh2nc_sentinel_span, 1U)

#define SH2NC_MAC_SUCCESS_VECTOR(case_name, word, form, section, rn, rm, rn_before, rm_before, \
                                 rn_after, rm_after, before_state, after_state, spans, count) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (rn), .source_register = (rm), \
        .destination_before = (rn_before), .source_before = (rm_before), \
        .auxiliary_register = (rm), .auxiliary_before = (rm_before), \
        .expected_auxiliary = (rm_after), \
        .initial_sr = (before_state).sr, .expected_destination = (rn_after), \
        .expected_sr = (after_state).sr, .expected_pc_offset = UINT32_C(2), \
        .initial_delay_pending = UINT32_C(0), .initial_delay_target_offset = UINT32_C(0), \
        .expected_delay_pending = UINT32_C(0), .expected_delay_target_offset = UINT32_C(0), \
        .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED, \
        .expected_fault_kind = VS_GUEST_FAULT_NONE, .expected_fault_pc_valid = UINT32_C(0), \
        .expected_fault_pc_offset = UINT32_C(0), .expected_fault_opcode_valid = UINT32_C(0), \
        .expected_fault_opcode = UINT32_C(0), .expected_fault_address_valid = UINT32_C(0), \
        .expected_fault_address = UINT32_C(0), .memory_spans = (spans), \
        .memory_span_count = (count), .special_before = &(before_state), \
        .special_after = &(after_state), .following_word = UINT16_C(0), \
        .following_word_valid = UINT8_C(0), .requested_ticks = UINT64_C(1) \
    }

#define SH2NC_MAC_FAULT_VECTOR(case_name, word, form, section, rn, rm, rn_value, rm_value, state, \
                               fault_kind_value, fault_address_value, spans, count) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (rn), .source_register = (rm), \
        .destination_before = (rn_value), .source_before = (rm_value), \
        .auxiliary_register = (rm), .auxiliary_before = (rm_value), \
        .expected_auxiliary = (rm_value), .initial_sr = (state).sr, \
        .expected_destination = (rn_value), .expected_sr = (state).sr, \
        .expected_pc_offset = UINT32_C(0), .initial_delay_pending = UINT32_C(0), \
        .initial_delay_target_offset = UINT32_C(0), .expected_delay_pending = UINT32_C(0), \
        .expected_delay_target_offset = UINT32_C(0), .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_GUEST_FAULT, \
        .expected_fault_kind = (fault_kind_value), .expected_fault_pc_valid = UINT32_C(1), \
        .expected_fault_pc_offset = UINT32_C(0), .expected_fault_opcode_valid = UINT32_C(1), \
        .expected_fault_opcode = (word), .expected_fault_address_valid = UINT32_C(1), \
        .expected_fault_address = (fault_address_value), .memory_spans = (spans), \
        .memory_span_count = (count), .special_before = &(state), .special_after = &(state), \
        .following_word = UINT16_C(0), .following_word_valid = UINT8_C(0), \
        .requested_ticks = UINT64_C(1) \
    }

#define SH2NC_SPECIAL_SEQUENCE_VECTOR(case_name, word, form, next_word, section, destination, source, \
                                     dest_before, src_before, before_state, after_state, pc_offset) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (destination), .source_register = (source), \
        .destination_before = (dest_before), .source_before = (src_before), \
        .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0), \
        .expected_auxiliary = UINT32_C(0), \
        .initial_sr = (before_state).sr, .expected_destination = (dest_before), \
        .expected_sr = (after_state).sr, .expected_pc_offset = (pc_offset), \
        .initial_delay_pending = UINT32_C(0), .initial_delay_target_offset = UINT32_C(0), \
        .expected_delay_pending = UINT32_C(0), .expected_delay_target_offset = UINT32_C(0), \
        .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(2), .expected_consumed_instructions = UINT64_C(2), \
        .expected_stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED, \
        .expected_fault_kind = VS_GUEST_FAULT_NONE, \
        .expected_fault_pc_valid = UINT32_C(0), .expected_fault_pc_offset = UINT32_C(0), \
        .expected_fault_opcode_valid = UINT32_C(0), .expected_fault_opcode = UINT32_C(0), \
        .expected_fault_address_valid = UINT32_C(0), .expected_fault_address = UINT32_C(0), \
        .memory_spans = sh2nc_sentinel_span, .memory_span_count = 1U, \
        .special_before = &(before_state), .special_after = &(after_state), \
        .following_word = (next_word), .following_word_valid = UINT8_C(1), \
        .requested_ticks = UINT64_C(2) \
    }

#define SH2NC_SPECIAL_FAULT_VECTOR(case_name, word, form, section, destination, dest_before, before_state, \
                                  fault_kind, fault_address, spans, count) \
    { \
        .name = (case_name), .guest_word = (word), .expected_form = (form), .manual_section = (section), \
        .destination_register = (destination), .source_register = SH2NC_NO_REGISTER, \
        .destination_before = (dest_before), .source_before = UINT32_C(0), \
        .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0), \
        .expected_auxiliary = UINT32_C(0), \
        .initial_sr = (before_state).sr, .expected_destination = (dest_before), \
        .expected_sr = (before_state).sr, .expected_pc_offset = UINT32_C(0), \
        .initial_delay_pending = UINT32_C(0), .initial_delay_target_offset = UINT32_C(0), \
        .expected_delay_pending = UINT32_C(0), .expected_delay_target_offset = UINT32_C(0), \
        .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_GUEST_FAULT, \
        .expected_fault_kind = (fault_kind), \
        .expected_fault_pc_valid = UINT32_C(1), .expected_fault_pc_offset = UINT32_C(0), \
        .expected_fault_opcode_valid = UINT32_C(1), .expected_fault_opcode = (word), \
        .expected_fault_address_valid = UINT32_C(1), .expected_fault_address = (fault_address), \
        .memory_spans = (spans), .memory_span_count = (count), \
        .special_before = &(before_state), .special_after = &(before_state), \
        .following_word = UINT16_C(0), .following_word_valid = UINT8_C(0), \
        .requested_ticks = UINT64_C(1) \
    }

/* Rev. 5 manual section references describe base SH-2 semantics, not hardware
 * measurements. Later instruction-family plans add their vectors beside the
 * implementation that makes each form executable. */
static const sh2nc_vector sh2nc_vectors[] = {
    SH2NC_ALU_VECTOR("CMP/GE compares signed Rn against signed Rm", UINT16_C(0x3323), VS_SH2_FORM_CMP_GE_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0xfffffff0), UINT32_C(0xffffffef),
        UINT32_C(0x000003f2), UINT32_C(0xfffffff0), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("TST immediate clears T for a nonzero R0 intersection", UINT16_C(0xc80f), VS_SH2_FORM_TST_IMM_R0,
        "Renesas Rev. 5 sec. 6.1.70", 0U, SH2NC_NO_REGISTER, UINT32_C(0xa5), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0xa5), UINT32_C(0x000003f2)),
    SH2NC_GBR_BYTE_VECTOR("AND.B applies the unsigned immediate to one GBR byte",
        UINT16_C(0xcd0f), VS_SH2_FORM_AND_B_IMM_AT_R0_GBR, "Renesas Rev. 5 sec. 6.1.5", UINT32_C(0x000003f2),
        sh2nc_gbr_and_byte_span),
    SH2NC_GBR_BYTE_VECTOR("OR.B applies the unsigned immediate to one GBR byte",
        UINT16_C(0xcf40), VS_SH2_FORM_OR_B_IMM_AT_R0_GBR, "Renesas Rev. 5 sec. 6.1.46", UINT32_C(0x000003f2),
        sh2nc_gbr_or_byte_span),
    SH2NC_GBR_BYTE_VECTOR("XOR.B applies the unsigned immediate to one GBR byte",
        UINT16_C(0xceff), VS_SH2_FORM_XOR_B_IMM_AT_R0_GBR, "Renesas Rev. 5 sec. 6.1.71", UINT32_C(0x000003f2),
        sh2nc_gbr_xor_byte_span),
    SH2NC_GBR_BYTE_VECTOR("TST.B reads one GBR byte and changes only T",
        UINT16_C(0xcc40), VS_SH2_FORM_TST_B_IMM_AT_R0_GBR, "Renesas Rev. 5 sec. 6.1.70", UINT32_C(0x000003f3),
        sh2nc_gbr_tst_byte_span),
    SH2NC_TRANSFER_VECTOR("MOV.B @R3,R2 sign-extends a byte", UINT16_C(0x6230), VS_SH2_FORM_MOV_B_AT_RM_RN,
        "Renesas Rev. 5 sec. 6.1.33", 2U, 3U, UINT32_C(0xdeadbeef), UINT32_C(0x06020020),
        UINT32_C(0xffffff80), SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        sh2nc_transfer_load_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.W R3,@R2 stores one big-endian word", UINT16_C(0x2231), VS_SH2_FORM_MOV_W_RM_AT_RN,
        "Renesas Rev. 5 sec. 6.1.33", 2U, 3U, UINT32_C(0x06020020), UINT32_C(0x0000abcd),
        UINT32_C(0x06020020), SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        sh2nc_mov_w_store_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L R3,@R2 stores one big-endian longword", UINT16_C(0x2232), VS_SH2_FORM_MOV_L_RM_AT_RN,
        "Renesas Rev. 5 sec. 6.1.33", 2U, 3U, UINT32_C(0x06020020), UINT32_C(0x12345678),
        UINT32_C(0x06020020), SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        sh2nc_mov_l_store_span, 1U),
    SH2NC_TAS_VECTOR("TAS.B sets the high bit and T for a zero byte", UINT16_C(0x411b), VS_SH2_FORM_TAS_B_AT_RN,
        UINT32_C(0x06001020), UINT32_C(0x000003f2), UINT32_C(0x000003f3), 2U, UINT64_C(1),
        UINT16_C(0), sh2nc_tas_zero_span),
    SH2NC_TAS_VECTOR("TAS.B sets the high bit and clears T for a nonzero byte", UINT16_C(0x411b), VS_SH2_FORM_TAS_B_AT_RN,
        UINT32_C(0x06001020), UINT32_C(0x000003f3), UINT32_C(0x000003f2), 2U, UINT64_C(1),
        UINT16_C(0), sh2nc_tas_nonzero_span),
    SH2NC_TAS_VECTOR("repeated TAS.B observes the first high-bit write", UINT16_C(0x411b), VS_SH2_FORM_TAS_B_AT_RN,
        UINT32_C(0x06001020), UINT32_C(0x000003f2), UINT32_C(0x000003f2), 4U, UINT64_C(2),
        UINT16_C(0x411b), sh2nc_tas_repeat_span),
    SH2NC_SPECIAL_FAULT_VECTOR("TST.B refuses an unmapped byte read", UINT16_C(0xcc01), VS_SH2_FORM_TST_B_IMM_AT_R0_GBR,
        "Renesas Rev. 5 sec. 6.1.70", 0U, UINT32_C(0), sh2nc_special_unmapped_byte,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_FAULT_VECTOR("TST.B refuses a VDP2 byte read", UINT16_C(0xcc01), VS_SH2_FORM_TST_B_IMM_AT_R0_GBR,
        "Renesas Rev. 5 sec. 6.1.70", 0U, UINT32_C(0), sh2nc_special_vdp2_byte,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x05e00000), sh2nc_sentinel_span, 1U),
    SH2NC_MULTIPLY_VECTOR("MUL.L low product of maximum operands", UINT16_C(0x0327), VS_SH2_FORM_MUL_L_RM_RN,
        "Renesas Rev. 5 sec. 6.1.39", 3U, 2U, UINT32_MAX, UINT32_MAX,
        sh2nc_special_asymmetric, sh2nc_mul_l_ones),
    SH2NC_MULTIPLY_VECTOR("MUL.L preserves the low sign bit and MACH sentinel", UINT16_C(0x0327), VS_SH2_FORM_MUL_L_RM_RN,
        "Renesas Rev. 5 sec. 6.1.39", 3U, 2U, UINT32_C(0x80000000), UINT32_C(3),
        sh2nc_special_asymmetric, sh2nc_mul_l_sign),
    SH2NC_MULTIPLY_VECTOR("MULS.W positive maximum product", UINT16_C(0x232f), VS_SH2_FORM_MULS_W_RM_RN,
        "Renesas Rev. 5 sec. 6.1.40", 3U, 2U, UINT32_C(0x00007fff), UINT32_C(0x00007fff),
        sh2nc_special_asymmetric, sh2nc_muls_positive),
    SH2NC_MULTIPLY_VECTOR("MULS.W widens the signed word minimum", UINT16_C(0x232f), VS_SH2_FORM_MULS_W_RM_RN,
        "Renesas Rev. 5 sec. 6.1.40", 3U, 2U, UINT32_C(0xffff8000), UINT32_C(0x1234ffff),
        sh2nc_special_asymmetric, sh2nc_muls_negative),
    SH2NC_MULTIPLY_VECTOR("MULU.W multiplies maximum unsigned words", UINT16_C(0x232e), VS_SH2_FORM_MULU_W_RM_RN,
        "Renesas Rev. 5 sec. 6.1.41", 3U, 2U, UINT32_C(0xabcdffff), UINT32_C(0x7654ffff),
        sh2nc_special_asymmetric, sh2nc_mulu_max),
    SH2NC_MULTIPLY_VECTOR("DMULS.L multiplies negative distinct operands", UINT16_C(0x332d), VS_SH2_FORM_DMULS_L_RM_RN,
        "Renesas Rev. 5 sec. 6.1.20", 3U, 2U, UINT32_C(0xfffffffe), UINT32_C(3),
        sh2nc_special_asymmetric, sh2nc_dmuls_negative),
    SH2NC_MULTIPLY_VECTOR("DMULS.L minimum times minimum sets only the high product", UINT16_C(0x332d), VS_SH2_FORM_DMULS_L_RM_RN,
        "Renesas Rev. 5 sec. 6.1.20", 3U, 2U, UINT32_C(0x80000000), UINT32_C(0x80000000),
        sh2nc_special_asymmetric, sh2nc_dmuls_minimum),
    SH2NC_MULTIPLY_VECTOR("DMULS.L preserves the sign bit through both result words",
        UINT16_C(0x332d), VS_SH2_FORM_DMULS_L_RM_RN, "Renesas Rev. 5 sec. 6.1.20", 3U, 2U, UINT32_C(0x80000000),
        UINT32_C(1), sh2nc_special_asymmetric, sh2nc_dmuls_sign),
    SH2NC_MULTIPLY_VECTOR("DMULU.L maximum product splits high and low words", UINT16_C(0x3325), VS_SH2_FORM_DMULU_L_RM_RN,
        "Renesas Rev. 5 sec. 6.1.21", 3U, 2U, UINT32_MAX, UINT32_MAX,
        sh2nc_special_asymmetric, sh2nc_dmulu_max),
    SH2NC_MULTIPLY_VECTOR("DMULU.L snapshots equal register operands", UINT16_C(0x3335), VS_SH2_FORM_DMULU_L_RM_RN,
        "Renesas Rev. 5 sec. 6.1.21", 3U, 3U, UINT32_C(0x80000001), UINT32_C(0x80000001),
        sh2nc_special_asymmetric, sh2nc_dmulu_alias),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.W S=0 carries from MACL into MACH after the first read of Rn",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020022), UINT32_C(0x06020026),
        sh2nc_mac_word_carry_before, sh2nc_mac_word_carry_after, sh2nc_mac_word_2_3_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.W S=0 alias reads adjacent words and advances once by four",
        UINT16_C(0x422f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 2U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020024),
        sh2nc_mac_zero_before, sh2nc_mac_word_alias_after, sh2nc_mac_word_alias_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.W S=0 wraps the full 64-bit accumulator",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020022), UINT32_C(0x06020026),
        sh2nc_mac_word_wrap_before, sh2nc_mac_word_wrap_after, sh2nc_mac_word_ones_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.W S=1 clamps positive overflow and preserves MACH bit zero",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020022), UINT32_C(0x06020026),
        sh2nc_mac_word_sat_pos_before, sh2nc_mac_word_sat_pos_after, sh2nc_mac_word_max_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.W S=1 clamps negative overflow and preserves MACH bit zero set",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020022), UINT32_C(0x06020026),
        sh2nc_mac_word_sat_neg_before, sh2nc_mac_word_sat_neg_after,
        sh2nc_mac_word_min_max_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.W S=1 reaches the signed positive endpoint exactly",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020022), UINT32_C(0x06020026),
        sh2nc_mac_word_endpoint_pos_before, sh2nc_mac_word_endpoint_pos_after,
        sh2nc_mac_word_max_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.W S=1 reaches the signed negative endpoint exactly",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020022), UINT32_C(0x06020026),
        sh2nc_mac_word_endpoint_neg_before, sh2nc_mac_word_endpoint_neg_after,
        sh2nc_mac_word_one_neg_one_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.L S=0 carries from MACL into MACH",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020024), UINT32_C(0x06020028),
        sh2nc_mac_long_carry_before, sh2nc_mac_long_carry_after, sh2nc_mac_long_2_3_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.L S=0 wraps the full 64-bit accumulator",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020024), UINT32_C(0x06020028),
        sh2nc_mac_long_wrap_before, sh2nc_mac_long_wrap_after, sh2nc_mac_long_ones_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.L S=0 alias reads adjacent longs and advances once by eight",
        UINT16_C(0x022f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 2U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020020), UINT32_C(0x06020028), UINT32_C(0x06020028),
        sh2nc_mac_zero_before, sh2nc_mac_long_alias_after, sh2nc_mac_long_alias_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.L S=1 reaches the signed 48-bit maximum exactly",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020024), UINT32_C(0x06020028),
        sh2nc_mac_long_sat_pos_endpoint_before, sh2nc_mac_long_sat_pos_endpoint_after,
        sh2nc_mac_long_four_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.L S=1 clamps above the signed 48-bit maximum",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020024), UINT32_C(0x06020028),
        sh2nc_mac_long_sat_pos_over_before, sh2nc_mac_long_sat_pos_over_after,
        sh2nc_mac_long_ones_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.L S=1 reaches the signed 48-bit minimum exactly",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020024), UINT32_C(0x06020028),
        sh2nc_mac_long_sat_neg_endpoint_before, sh2nc_mac_long_sat_neg_endpoint_after,
        sh2nc_mac_long_one_neg16_span, 1U),
    SH2NC_MAC_SUCCESS_VECTOR("MAC.L S=1 clamps below the signed 48-bit minimum",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020024), UINT32_C(0x06020024), UINT32_C(0x06020028),
        sh2nc_mac_long_sat_neg_over_before, sh2nc_mac_long_sat_neg_over_after,
        sh2nc_mac_long_one_neg1_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.W reads Rn first when both operands are out of range",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06100004), UINT32_C(0x06200008), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100004), sh2nc_sentinel_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.W second range refusal discards the first read",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06100000), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_special_read_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.W alias at RAM end refuses its second adjacent word",
        UINT16_C(0x422f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 2U, 2U,
        UINT32_C(0x060ffffe), UINT32_C(0x060ffffe), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_special_edge_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.W first misaligned read preserves both bases",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06020021), UINT32_C(0x06020024), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06020021), sh2nc_sentinel_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.W second misaligned read preserves the first base",
        UINT16_C(0x432f), VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.32", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020021), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06020021), sh2nc_special_read_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.L reads Rn first when both operands are out of range",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06100004), UINT32_C(0x06200008), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100004), sh2nc_sentinel_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.L second range refusal discards the first read",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06100000), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_special_read_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.L alias at RAM end refuses its second adjacent long",
        UINT16_C(0x022f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 2U, 2U,
        UINT32_C(0x060ffffc), UINT32_C(0x060ffffc), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_special_edge_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.L first misaligned read preserves both bases",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06020021), UINT32_C(0x06020024), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06020021), sh2nc_sentinel_span, 1U),
    SH2NC_MAC_FAULT_VECTOR("MAC.L second misaligned read preserves the first base",
        UINT16_C(0x032f), VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, "Renesas Rev. 5 sec. 6.1.31", 3U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020021), sh2nc_mac_fault_before,
        VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06020021), sh2nc_special_read_span, 1U),
    SH2NC_ALU_VECTOR("DIV0U clears M, Q, and T and preserves the other SR bits",
        UINT16_C(0x0019), VS_SH2_FORM_DIV0U, "Renesas Rev. 5 sec. 6.1.18", SH2NC_NO_REGISTER, SH2NC_NO_REGISTER,
        UINT32_C(0), UINT32_C(0), UINT32_C(0x000003f3), UINT32_C(0), UINT32_C(0x000000f2)),
    SH2NC_ALU_VECTOR("DIV0S sets Q, M, and T from positive operand signs",
        UINT16_C(0x2327), VS_SH2_FORM_DIV0S_RM_RN, "Renesas Rev. 5 sec. 6.1.17", 3U, 2U,
        UINT32_C(0x7fffffff), UINT32_C(0x7fffffff), UINT32_C(0x000003f3),
        UINT32_C(0x7fffffff), UINT32_C(0x000000f2)),
    SH2NC_ALU_VECTOR("DIV0S derives Q/M and T for positive dividend and negative divisor",
        UINT16_C(0x2327), VS_SH2_FORM_DIV0S_RM_RN, "Renesas Rev. 5 sec. 6.1.17", 3U, 2U,
        UINT32_C(0x7fffffff), UINT32_C(0x80000000), UINT32_C(0x000003f3),
        UINT32_C(0x7fffffff), UINT32_C(0x000002f3)),
    SH2NC_ALU_VECTOR("DIV0S derives Q/M and T for negative dividend and positive divisor",
        UINT16_C(0x2327), VS_SH2_FORM_DIV0S_RM_RN, "Renesas Rev. 5 sec. 6.1.17", 3U, 2U,
        UINT32_C(0x80000000), UINT32_C(0x7fffffff), UINT32_C(0x000003f3),
        UINT32_C(0x80000000), UINT32_C(0x000001f3)),
    SH2NC_ALU_VECTOR("DIV0S sets Q/M and clears T for two negative operands",
        UINT16_C(0x2327), VS_SH2_FORM_DIV0S_RM_RN, "Renesas Rev. 5 sec. 6.1.17", 3U, 2U,
        UINT32_C(0x80000000), UINT32_C(0x80000000), UINT32_C(0x000003f3),
        UINT32_C(0x80000000), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=0/0 borrows with zero high bit and clear T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_C(0), UINT32_C(2), UINT32_C(0x000000f2), UINT32_C(0xfffffffe),
        UINT32_C(0x000001f2)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=0/0 borrows with zero high bit and set T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_C(0), UINT32_C(2), UINT32_C(0x000000f3), UINT32_C(0xffffffff),
        UINT32_C(0x000001f2)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=0/0 avoids borrow with set high bit and clear T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_MAX, UINT32_C(2), UINT32_C(0x000000f2), UINT32_C(0xfffffffc),
        UINT32_C(0x000001f2)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=0/0 avoids borrow with set high bit and set T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_MAX, UINT32_C(2), UINT32_C(0x000000f3), UINT32_C(0xfffffffd),
        UINT32_C(0x000001f2)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=0/1 adds without carry with zero high bit and clear T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_C(0), UINT32_C(2), UINT32_C(0x000002f2), UINT32_C(2), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=0/1 adds without carry with zero high bit and set T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_C(0), UINT32_C(2), UINT32_C(0x000002f3), UINT32_C(3), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=0/1 carries with set high bit and clear T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_MAX, UINT32_C(2), UINT32_C(0x000002f2), UINT32_C(0), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=0/1 carries with set high bit and set T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_MAX, UINT32_C(2), UINT32_C(0x000002f3), UINT32_C(1), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=1/0 adds without carry with zero high bit and clear T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_C(0), UINT32_C(2), UINT32_C(0x000001f2), UINT32_C(2), UINT32_C(0x000000f3)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=1/0 adds without carry with zero high bit and set T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_C(0), UINT32_C(2), UINT32_C(0x000001f3), UINT32_C(3), UINT32_C(0x000000f3)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=1/0 carries with set high bit and clear T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_MAX, UINT32_C(2), UINT32_C(0x000001f2), UINT32_C(0), UINT32_C(0x000000f3)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=1/0 carries with set high bit and set T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_MAX, UINT32_C(2), UINT32_C(0x000001f3), UINT32_C(1), UINT32_C(0x000000f3)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=1/1 borrows with zero high bit and clear T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_C(0), UINT32_C(2), UINT32_C(0x000003f2), UINT32_C(0xfffffffe),
        UINT32_C(0x000002f2)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=1/1 borrows with zero high bit and set T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_C(0), UINT32_C(2), UINT32_C(0x000003f3), UINT32_C(0xffffffff),
        UINT32_C(0x000002f2)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=1/1 avoids borrow with set high bit and clear T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_MAX, UINT32_C(2), UINT32_C(0x000003f2), UINT32_C(0xfffffffc),
        UINT32_C(0x000002f2)),
    SH2NC_ALU_VECTOR("DIV1 old Q/M=1/1 avoids borrow with set high bit and set T",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_MAX, UINT32_C(2), UINT32_C(0x000003f3), UINT32_C(0xfffffffd),
        UINT32_C(0x000002f2)),
    SH2NC_ALU_VECTOR("DIV1 aliases R3 as dividend and divisor from snapshots",
        UINT16_C(0x3334), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 3U,
        UINT32_C(0x80000001), UINT32_C(0x80000001), UINT32_C(0x000001f3),
        UINT32_C(0x80000004), UINT32_C(0x000001f2)),
    SH2NC_ALU_VECTOR("DIV1 applies the recurrence with a zero divisor without special detection",
        UINT16_C(0x3324), VS_SH2_FORM_DIV1_RM_RN, "Renesas Rev. 5 sec. 6.1.19", 3U, 2U,
        UINT32_C(0x80000000), UINT32_C(0), UINT32_C(0x000000f3), UINT32_C(1),
        UINT32_C(0x000001f2)),
    SH2NC_SUCCESS_VECTOR("MOVT T=0 with other writable SR bits", UINT16_C(0x0229), VS_SH2_FORM_MOVT_RN,
        "Renesas Rev. 5 sec. 6.1.38", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("MOVT T=1 with other writable SR bits", UINT16_C(0x0229), VS_SH2_FORM_MOVT_RN,
        "Renesas Rev. 5 sec. 6.1.38", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(1), UINT32_C(0x000003f3), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("CMP/EQ sets T and masks reserved SR bits", UINT16_C(0x3010), VS_SH2_FORM_CMP_EQ_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 0U, 1U, UINT32_C(5), UINT32_C(5),
        UINT32_MAX, UINT32_C(5), UINT32_C(0x000003f3), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("CMP/EQ clears T and masks reserved SR bits", UINT16_C(0x3010), VS_SH2_FORM_CMP_EQ_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 0U, 1U, UINT32_C(6), UINT32_C(5),
        UINT32_MAX, UINT32_C(6), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("legacy NOP", UINT16_C(0x0009), VS_SH2_FORM_NOP, "Renesas Rev. 5 sec. 6.1.44",
        SH2NC_NO_REGISTER, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), UINT32_C(0x000003f2),
        UINT32_C(0), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("legacy NOP resolves a pending delay slot", UINT16_C(0x0009), VS_SH2_FORM_NOP,
        "Renesas Rev. 5 sec. 6.1.44", SH2NC_NO_REGISTER, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0), UINT32_C(0x000003f2), 6U, 1U, 6U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("legacy SLEEP waits after one bounded step", UINT16_C(0x001b), VS_SH2_FORM_SLEEP,
        "Renesas Rev. 5 sec. 6.1.61", SH2NC_NO_REGISTER, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 1U,
        VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT),
    SH2NC_SUCCESS_VECTOR("MOV immediate sign-extends into R1", UINT16_C(0xe105), VS_SH2_FORM_MOV_IMM_RN,
        "Renesas Rev. 5 sec. 6.1.34", 1U, SH2NC_NO_REGISTER, UINT32_C(0x11110001), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(5), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("MOV register copies R2 to R3", UINT16_C(0x6323), VS_SH2_FORM_MOV_RM_RN,
        "Renesas Rev. 5 sec. 6.1.33", 3U, 2U, UINT32_C(0xdeadbeef), UINT32_C(0x87654321),
        UINT32_C(0x000003f2), UINT32_C(0x87654321), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("ADD immediate wraps as unsigned 32-bit state", UINT16_C(0x7401), VS_SH2_FORM_ADD_IMM_RN,
        "Renesas Rev. 5 sec. 6.1.2", 4U, SH2NC_NO_REGISTER, UINT32_MAX, UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0), UINT32_C(0x000003f3), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("ADD register adds R2 into R3", UINT16_C(0x332c), VS_SH2_FORM_ADD_RM_RN,
        "Renesas Rev. 5 sec. 6.1.2", 3U, 2U, UINT32_C(7), UINT32_C(9),
        UINT32_C(0x000003f2), UINT32_C(16), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_ALU_VECTOR("ADDC R2,R3 propagates no carry with T clear", UINT16_C(0x332e), VS_SH2_FORM_ADDC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.3", 3U, 2U, UINT32_C(0x7fffffff), UINT32_C(0x80000000),
        UINT32_C(0x000003f2), UINT32_C(0xffffffff), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("ADDC R2,R3 incoming T completes a 32-bit carry", UINT16_C(0x332e), VS_SH2_FORM_ADDC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.3", 3U, 2U, UINT32_C(0x7fffffff), UINT32_C(0x80000000),
        UINT32_MAX, UINT32_C(0), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ADDC R2,R3 operands carry without carry-in", UINT16_C(0x332e), VS_SH2_FORM_ADDC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.3", 3U, 2U, UINT32_MAX, UINT32_C(1), UINT32_C(0x000003f2),
        UINT32_C(0), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ADDV R2,R3 overflows positive maximum", UINT16_C(0x332f), VS_SH2_FORM_ADDV_RM_RN,
        "Renesas Rev. 5 sec. 6.1.4", 3U, 2U, UINT32_C(0x7fffffff), UINT32_C(1), UINT32_MAX,
        UINT32_C(0x80000000), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ADDV R2,R3 overflows negative minimum", UINT16_C(0x332f), VS_SH2_FORM_ADDV_RM_RN,
        "Renesas Rev. 5 sec. 6.1.4", 3U, 2U, UINT32_C(0x80000000), UINT32_MAX, UINT32_C(0x000003f2),
        UINT32_C(0x7fffffff), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ADDV R2,R3 leaves T clear without overflow", UINT16_C(0x332f), VS_SH2_FORM_ADDV_RM_RN,
        "Renesas Rev. 5 sec. 6.1.4", 3U, 2U, UINT32_C(0x7fffffff), UINT32_C(0), UINT32_MAX,
        UINT32_C(0x7fffffff), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SUB R2,R3 wraps and preserves incoming T", UINT16_C(0x3328), VS_SH2_FORM_SUB_RM_RN,
        "Renesas Rev. 5 sec. 6.1.64", 3U, 2U, UINT32_C(0), UINT32_C(1), UINT32_C(0x000003f3),
        UINT32_MAX, UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SUBC R2,R3 subtracts without borrow with T clear", UINT16_C(0x332a), VS_SH2_FORM_SUBC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.65", 3U, 2U, UINT32_C(0x80000000), UINT32_C(0x7fffffff),
        UINT32_C(0x000003f2), UINT32_C(1), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SUBC R2,R3 incoming T creates borrow at equality", UINT16_C(0x332a), VS_SH2_FORM_SUBC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.65", 3U, 2U, UINT32_C(0x80000000), UINT32_C(0x80000000),
        UINT32_MAX, UINT32_MAX, UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SUBC R2,R3 includes a widened maximum subtrahend", UINT16_C(0x332a), VS_SH2_FORM_SUBC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.65", 3U, 2U, UINT32_C(0), UINT32_MAX, UINT32_MAX,
        UINT32_C(0), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SUBC R2,R3 consumes T without borrowing", UINT16_C(0x332a), VS_SH2_FORM_SUBC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.65", 3U, 2U, UINT32_C(2), UINT32_C(0), UINT32_MAX,
        UINT32_C(1), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SUBV R2,R3 overflows minimum minus one", UINT16_C(0x332b), VS_SH2_FORM_SUBV_RM_RN,
        "Renesas Rev. 5 sec. 6.1.66", 3U, 2U, UINT32_C(0x80000000), UINT32_C(1), UINT32_C(0x000003f2),
        UINT32_C(0x7fffffff), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SUBV R2,R3 overflows maximum minus negative one", UINT16_C(0x332b), VS_SH2_FORM_SUBV_RM_RN,
        "Renesas Rev. 5 sec. 6.1.66", 3U, 2U, UINT32_C(0x7fffffff), UINT32_MAX, UINT32_MAX,
        UINT32_C(0x80000000), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SUBV R2,R3 leaves T clear without overflow", UINT16_C(0x332b), VS_SH2_FORM_SUBV_RM_RN,
        "Renesas Rev. 5 sec. 6.1.66", 3U, 2U, UINT32_C(7), UINT32_C(2), UINT32_MAX,
        UINT32_C(5), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("NEG R2,R3 preserves T while negating minimum", UINT16_C(0x632b), VS_SH2_FORM_NEG_RM_RN,
        "Renesas Rev. 5 sec. 6.1.42", 3U, 2U, UINT32_C(0x12345678), UINT32_C(0x80000000),
        UINT32_C(0x000003f3), UINT32_C(0x80000000), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("NEGC R2,R3 zero with T clear", UINT16_C(0x632a), VS_SH2_FORM_NEGC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.43", 3U, 2U, UINT32_C(0x12345678), UINT32_C(0), UINT32_C(0x000003f2),
        UINT32_C(0), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("NEGC R2,R3 zero with incoming T set", UINT16_C(0x632a), VS_SH2_FORM_NEGC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.43", 3U, 2U, UINT32_C(0x12345678), UINT32_C(0), UINT32_MAX,
        UINT32_MAX, UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("NEGC R2,R3 catches widened borrow from maximum source", UINT16_C(0x632a), VS_SH2_FORM_NEGC_RM_RN,
        "Renesas Rev. 5 sec. 6.1.43", 3U, 2U, UINT32_C(0x12345678), UINT32_MAX, UINT32_MAX,
        UINT32_C(0), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("DT R3 sets T when decrement reaches zero", UINT16_C(0x4310), VS_SH2_FORM_DT_RN,
        "Renesas Rev. 5 sec. 6.1.22", 3U, SH2NC_NO_REGISTER, UINT32_C(1), UINT32_C(0), UINT32_MAX,
        UINT32_C(0), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("DT R3 wraps zero and clears T", UINT16_C(0x4310), VS_SH2_FORM_DT_RN,
        "Renesas Rev. 5 sec. 6.1.22", 3U, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), UINT32_MAX,
        UINT32_MAX, UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("CMP/EQ #-1,R0 sign-extends the immediate", UINT16_C(0x88ff), VS_SH2_FORM_CMP_EQ_IMM_R0,
        "Renesas Rev. 5 sec. 6.1.16", 0U, SH2NC_NO_REGISTER, UINT32_MAX, UINT32_C(0), UINT32_MAX,
        UINT32_MAX, UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/EQ #1,R0 compares the positive immediate", UINT16_C(0x8801), VS_SH2_FORM_CMP_EQ_IMM_R0,
        "Renesas Rev. 5 sec. 6.1.16", 0U, SH2NC_NO_REGISTER, UINT32_MAX, UINT32_C(0), UINT32_MAX,
        UINT32_MAX, UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("CMP/HS compares unsigned values across the sign bit", UINT16_C(0x3322), VS_SH2_FORM_CMP_HS_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x7fffffff), UINT32_C(0x80000000), UINT32_MAX,
        UINT32_C(0x7fffffff), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("CMP/HS compares adjacent unsigned values", UINT16_C(0x3322), VS_SH2_FORM_CMP_HS_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x80000000), UINT32_C(0x7fffffff), UINT32_MAX,
        UINT32_C(0x80000000), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/HS includes equality", UINT16_C(0x3322), VS_SH2_FORM_CMP_HS_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(9), UINT32_C(9), UINT32_MAX,
        UINT32_C(9), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/HI compares adjacent unsigned values", UINT16_C(0x3326), VS_SH2_FORM_CMP_HI_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x80000001), UINT32_C(0x80000000), UINT32_MAX,
        UINT32_C(0x80000001), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/HI clears T on equality", UINT16_C(0x3326), VS_SH2_FORM_CMP_HI_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(9), UINT32_C(9), UINT32_MAX,
        UINT32_C(9), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("CMP/GT orders signed values across the sign bit", UINT16_C(0x3327), VS_SH2_FORM_CMP_GT_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x80000000), UINT32_C(0x7fffffff), UINT32_MAX,
        UINT32_C(0x80000000), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("CMP/GT recognizes maximum greater than minimum", UINT16_C(0x3327), VS_SH2_FORM_CMP_GT_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x7fffffff), UINT32_C(0x80000000), UINT32_MAX,
        UINT32_C(0x7fffffff), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/PZ accepts zero", UINT16_C(0x4311), VS_SH2_FORM_CMP_PZ_RN, "Renesas Rev. 5 sec. 6.1.16",
        3U, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), UINT32_MAX, UINT32_C(0),
        UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/PZ rejects negative minimum", UINT16_C(0x4311), VS_SH2_FORM_CMP_PZ_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, SH2NC_NO_REGISTER, UINT32_C(0x80000000), UINT32_C(0),
        UINT32_MAX, UINT32_C(0x80000000), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("CMP/PL accepts positive one", UINT16_C(0x4315), VS_SH2_FORM_CMP_PL_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, SH2NC_NO_REGISTER, UINT32_C(1), UINT32_C(0), UINT32_MAX,
        UINT32_C(1), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/PL rejects zero", UINT16_C(0x4315), VS_SH2_FORM_CMP_PL_RN, "Renesas Rev. 5 sec. 6.1.16",
        3U, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), UINT32_MAX, UINT32_C(0),
        UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("CMP/PL rejects negative one", UINT16_C(0x4315), VS_SH2_FORM_CMP_PL_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, SH2NC_NO_REGISTER, UINT32_MAX, UINT32_C(0), UINT32_MAX,
        UINT32_MAX, UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("CMP/STR matches only corresponding most-significant bytes", UINT16_C(0x232c), VS_SH2_FORM_CMP_STR_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x12345670), UINT32_C(0x12987654), UINT32_MAX,
        UINT32_C(0x12345670), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/STR matches only corresponding second bytes", UINT16_C(0x232c), VS_SH2_FORM_CMP_STR_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x12345670), UINT32_C(0x98347654), UINT32_MAX,
        UINT32_C(0x12345670), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/STR matches only corresponding third bytes", UINT16_C(0x232c), VS_SH2_FORM_CMP_STR_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x12345670), UINT32_C(0x98765654), UINT32_MAX,
        UINT32_C(0x12345670), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/STR matches only corresponding least-significant bytes", UINT16_C(0x232c), VS_SH2_FORM_CMP_STR_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x12345670), UINT32_C(0x98765470), UINT32_MAX,
        UINT32_C(0x12345670), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("CMP/STR clears T when no corresponding bytes match", UINT16_C(0x232c), VS_SH2_FORM_CMP_STR_RM_RN,
        "Renesas Rev. 5 sec. 6.1.16", 3U, 2U, UINT32_C(0x12345670), UINT32_C(0x98765432), UINT32_MAX,
        UINT32_C(0x12345670), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("EXTS.B R2,R3 sign-extends the low byte", UINT16_C(0x632e), VS_SH2_FORM_EXTS_B_RM_RN,
        "Renesas Rev. 5 sec. 6.1.23", 3U, 2U, UINT32_C(0xdeadbeef), UINT32_C(0x12345680),
        UINT32_C(0x000003f3), UINT32_C(0xffffff80), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("EXTS.W R2,R3 sign-extends the low word", UINT16_C(0x632f), VS_SH2_FORM_EXTS_W_RM_RN,
        "Renesas Rev. 5 sec. 6.1.23", 3U, 2U, UINT32_C(0xdeadbeef), UINT32_C(0xdead8001),
        UINT32_C(0x000003f2), UINT32_C(0xffff8001), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("EXTU.B R2,R3 clears all but the low byte", UINT16_C(0x632c), VS_SH2_FORM_EXTU_B_RM_RN,
        "Renesas Rev. 5 sec. 6.1.24", 3U, 2U, UINT32_C(0xdeadbeef), UINT32_C(0xdead80fe),
        UINT32_C(0x000003f3), UINT32_C(0xfe), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("EXTU.W R2,R3 clears all but the low word", UINT16_C(0x632d), VS_SH2_FORM_EXTU_W_RM_RN,
        "Renesas Rev. 5 sec. 6.1.24", 3U, 2U, UINT32_C(0xdeadbeef), UINT32_C(0xdead8001),
        UINT32_C(0x000003f2), UINT32_C(0x8001), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("AND R2,R3 combines asymmetric register bits", UINT16_C(0x2329), VS_SH2_FORM_AND_RM_RN,
        "Renesas Rev. 5 sec. 6.1.5", 3U, 2U, UINT32_C(0xf0f00f0f), UINT32_C(0x12345678),
        UINT32_C(0x000003f3), UINT32_C(0x10300608), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("OR R2,R3 combines asymmetric register bits", UINT16_C(0x232b), VS_SH2_FORM_OR_RM_RN,
        "Renesas Rev. 5 sec. 6.1.46", 3U, 2U, UINT32_C(0xf0f00f0f), UINT32_C(0x12345678),
        UINT32_C(0x000003f2), UINT32_C(0xf2f45f7f), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("XOR R2,R3 combines asymmetric register bits", UINT16_C(0x232a), VS_SH2_FORM_XOR_RM_RN,
        "Renesas Rev. 5 sec. 6.1.71", 3U, 2U, UINT32_C(0xf0f00f0f), UINT32_C(0x12345678),
        UINT32_C(0x000003f3), UINT32_C(0xe2c45977), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("AND #255,R0 zero-extends the immediate", UINT16_C(0xc9ff), VS_SH2_FORM_AND_IMM_R0,
        "Renesas Rev. 5 sec. 6.1.5", 0U, SH2NC_NO_REGISTER, UINT32_C(0x12345678), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x78), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("OR #255,R0 zero-extends the immediate", UINT16_C(0xcbff), VS_SH2_FORM_OR_IMM_R0,
        "Renesas Rev. 5 sec. 6.1.46", 0U, SH2NC_NO_REGISTER, UINT32_C(0x12345678), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x123456ff), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("XOR #255,R0 zero-extends the immediate", UINT16_C(0xcaff), VS_SH2_FORM_XOR_IMM_R0,
        "Renesas Rev. 5 sec. 6.1.71", 0U, SH2NC_NO_REGISTER, UINT32_C(0x12345678), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x12345687), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("NOT R2,R3 complements all 32 bits", UINT16_C(0x6327), VS_SH2_FORM_NOT_RM_RN,
        "Renesas Rev. 5 sec. 6.1.45", 3U, 2U, UINT32_C(0xdeadbeef), UINT32_C(0x12345678),
        UINT32_C(0x000003f2), UINT32_C(0xedcba987), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("TST R2,R3 preserves operands and sets T on overlap", UINT16_C(0x2328), VS_SH2_FORM_TST_RM_RN,
        "Renesas Rev. 5 sec. 6.1.70", 3U, 2U, UINT32_C(0xf0f00000), UINT32_C(0x00f00000),
        UINT32_C(0x000003f3), UINT32_C(0xf0f00000), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("TST R2,R3 preserves operands and sets T on no overlap", UINT16_C(0x2328), VS_SH2_FORM_TST_RM_RN,
        "Renesas Rev. 5 sec. 6.1.70", 3U, 2U, UINT32_C(0x00ff0000), UINT32_C(0x000000ff),
        UINT32_C(0x000003f2), UINT32_C(0x00ff0000), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHAL R3 shifts in zero and clears T from a clear MSB", UINT16_C(0x4320), VS_SH2_FORM_SHAL_RN,
        "Renesas Rev. 5 sec. 6.1.55", 3U, SH2NC_NO_REGISTER, UINT32_C(0x40000001), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x80000002), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHAL R3 reports a set outgoing MSB", UINT16_C(0x4320), VS_SH2_FORM_SHAL_RN,
        "Renesas Rev. 5 sec. 6.1.55", 3U, SH2NC_NO_REGISTER, UINT32_C(0x80000001), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(2), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHLL R3 shifts in zero and clears T from a clear MSB", UINT16_C(0x4300), VS_SH2_FORM_SHLL_RN,
        "Renesas Rev. 5 sec. 6.1.57", 3U, SH2NC_NO_REGISTER, UINT32_C(0x40000001), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x80000002), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHLL R3 reports a set outgoing MSB", UINT16_C(0x4300), VS_SH2_FORM_SHLL_RN,
        "Renesas Rev. 5 sec. 6.1.57", 3U, SH2NC_NO_REGISTER, UINT32_C(0x80000001), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(2), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHAR R3 preserves a set sign bit and reports bit zero", UINT16_C(0x4321), VS_SH2_FORM_SHAR_RN,
        "Renesas Rev. 5 sec. 6.1.56", 3U, SH2NC_NO_REGISTER, UINT32_C(0x80000001), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0xc0000000), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHAR R3 preserves a clear sign bit and reports zero", UINT16_C(0x4321), VS_SH2_FORM_SHAR_RN,
        "Renesas Rev. 5 sec. 6.1.56", 3U, SH2NC_NO_REGISTER, UINT32_C(0x7ffffffe), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x3fffffff), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHLR R3 shifts a high bit logically and reports bit zero", UINT16_C(0x4301), VS_SH2_FORM_SHLR_RN,
        "Renesas Rev. 5 sec. 6.1.59", 3U, SH2NC_NO_REGISTER, UINT32_C(0x80000001), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x40000000), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHLR R3 shifts a high bit logically and clears T", UINT16_C(0x4301), VS_SH2_FORM_SHLR_RN,
        "Renesas Rev. 5 sec. 6.1.59", 3U, SH2NC_NO_REGISTER, UINT32_C(0x80000000), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x40000000), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("ROTL R3 rotates a set MSB into bit zero", UINT16_C(0x4304), VS_SH2_FORM_ROTL_RN,
        "Renesas Rev. 5 sec. 6.1.49", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x02468acf), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ROTL R3 reports a clear outgoing MSB", UINT16_C(0x4304), VS_SH2_FORM_ROTL_RN,
        "Renesas Rev. 5 sec. 6.1.49", 3U, SH2NC_NO_REGISTER, UINT32_C(0x01234566), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x02468acc), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("ROTR R3 rotates bit zero into the MSB", UINT16_C(0x4305), VS_SH2_FORM_ROTR_RN,
        "Renesas Rev. 5 sec. 6.1.50", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0xc091a2b3), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ROTR R3 reports a clear outgoing bit zero", UINT16_C(0x4305), VS_SH2_FORM_ROTR_RN,
        "Renesas Rev. 5 sec. 6.1.50", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234566), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x4091a2b3), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("ROTCL R3 shifts in clear T and reports the old MSB", UINT16_C(0x4324), VS_SH2_FORM_ROTCL_RN,
        "Renesas Rev. 5 sec. 6.1.47", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234566), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x02468acc), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ROTCL R3 shifts in set T and reports the old MSB", UINT16_C(0x4324), VS_SH2_FORM_ROTCL_RN,
        "Renesas Rev. 5 sec. 6.1.47", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234566), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x02468acd), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ROTCL R3 shifts clear T through a clear MSB", UINT16_C(0x4324), VS_SH2_FORM_ROTCL_RN,
        "Renesas Rev. 5 sec. 6.1.47", 3U, SH2NC_NO_REGISTER, UINT32_C(0x01234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x02468ace), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("ROTCL R3 shifts set T through a clear MSB", UINT16_C(0x4324), VS_SH2_FORM_ROTCL_RN,
        "Renesas Rev. 5 sec. 6.1.47", 3U, SH2NC_NO_REGISTER, UINT32_C(0x01234567), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x02468acf), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("ROTCR R3 shifts in clear T and reports bit zero", UINT16_C(0x4325), VS_SH2_FORM_ROTCR_RN,
        "Renesas Rev. 5 sec. 6.1.48", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x4091a2b3), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ROTCR R3 shifts in set T and reports bit zero", UINT16_C(0x4325), VS_SH2_FORM_ROTCR_RN,
        "Renesas Rev. 5 sec. 6.1.48", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0xc091a2b3), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("ROTCR R3 clears T after a clear outgoing bit zero", UINT16_C(0x4325), VS_SH2_FORM_ROTCR_RN,
        "Renesas Rev. 5 sec. 6.1.48", 3U, SH2NC_NO_REGISTER, UINT32_C(0x01234566), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x0091a2b3), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("ROTCR R3 inserts old T at the MSB", UINT16_C(0x4325), VS_SH2_FORM_ROTCR_RN,
        "Renesas Rev. 5 sec. 6.1.48", 3U, SH2NC_NO_REGISTER, UINT32_C(0x01234566), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x8091a2b3), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHLL2 R3 preserves clear T", UINT16_C(0x4308), VS_SH2_FORM_SHLL2_RN,
        "Renesas Rev. 5 sec. 6.1.58", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x048d159c), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHLL2 R3 preserves set T", UINT16_C(0x4308), VS_SH2_FORM_SHLL2_RN,
        "Renesas Rev. 5 sec. 6.1.58", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x048d159c), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHLL8 R3 preserves clear T", UINT16_C(0x4318), VS_SH2_FORM_SHLL8_RN,
        "Renesas Rev. 5 sec. 6.1.58", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x23456700), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHLL8 R3 preserves set T", UINT16_C(0x4318), VS_SH2_FORM_SHLL8_RN,
        "Renesas Rev. 5 sec. 6.1.58", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x23456700), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHLL16 R3 preserves clear T", UINT16_C(0x4328), VS_SH2_FORM_SHLL16_RN,
        "Renesas Rev. 5 sec. 6.1.58", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x45670000), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHLL16 R3 preserves set T", UINT16_C(0x4328), VS_SH2_FORM_SHLL16_RN,
        "Renesas Rev. 5 sec. 6.1.58", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x45670000), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHLR2 R3 preserves clear T", UINT16_C(0x4309), VS_SH2_FORM_SHLR2_RN,
        "Renesas Rev. 5 sec. 6.1.60", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x2048d159), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHLR2 R3 preserves set T", UINT16_C(0x4309), VS_SH2_FORM_SHLR2_RN,
        "Renesas Rev. 5 sec. 6.1.60", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x2048d159), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHLR8 R3 preserves clear T", UINT16_C(0x4319), VS_SH2_FORM_SHLR8_RN,
        "Renesas Rev. 5 sec. 6.1.60", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x00812345), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHLR8 R3 preserves set T", UINT16_C(0x4319), VS_SH2_FORM_SHLR8_RN,
        "Renesas Rev. 5 sec. 6.1.60", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x00812345), UINT32_C(0x000003f3)),
    SH2NC_ALU_VECTOR("SHLR16 R3 preserves clear T", UINT16_C(0x4329), VS_SH2_FORM_SHLR16_RN,
        "Renesas Rev. 5 sec. 6.1.60", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x00008123), UINT32_C(0x000003f2)),
    SH2NC_ALU_VECTOR("SHLR16 R3 preserves set T", UINT16_C(0x4329), VS_SH2_FORM_SHLR16_RN,
        "Renesas Rev. 5 sec. 6.1.60", 3U, SH2NC_NO_REGISTER, UINT32_C(0x81234567), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0x00008123), UINT32_C(0x000003f3)),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDC R1,SR accepts zero", UINT16_C(0x410e), VS_SH2_FORM_LDC_RM_SR,
        "Renesas Rev. 5 sec. 6.1.27", SH2NC_NO_REGISTER, 1U, UINT32_C(0), UINT32_C(0),
        UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_sr_zero, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDC R1,SR masks all ones", UINT16_C(0x410e), VS_SH2_FORM_LDC_RM_SR,
        "Renesas Rev. 5 sec. 6.1.27", SH2NC_NO_REGISTER, 1U, UINT32_C(0), UINT32_C(0),
        UINT32_MAX, sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDC R1,SR masks reserved-only bits", UINT16_C(0x410e), VS_SH2_FORM_LDC_RM_SR,
        "Renesas Rev. 5 sec. 6.1.27", SH2NC_NO_REGISTER, 1U, UINT32_C(0), UINT32_C(0),
        UINT32_C(0xfffffc0c), sh2nc_special_asymmetric, sh2nc_special_sr_reserved, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDC R1,GBR copies the full word", UINT16_C(0x411e), VS_SH2_FORM_LDC_RM_GBR,
        "Renesas Rev. 5 sec. 6.1.27", SH2NC_NO_REGISTER, 1U, UINT32_C(0), UINT32_C(0),
        UINT32_C(0x89abcdef), sh2nc_special_asymmetric, sh2nc_special_ldc_gbr, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDC R1,VBR copies the full word", UINT16_C(0x412e), VS_SH2_FORM_LDC_RM_VBR,
        "Renesas Rev. 5 sec. 6.1.27", SH2NC_NO_REGISTER, 1U, UINT32_C(0), UINT32_C(0),
        UINT32_C(0x76543210), sh2nc_special_asymmetric, sh2nc_special_ldc_vbr, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDS R1,MACH copies the full word", UINT16_C(0x410a), VS_SH2_FORM_LDS_RM_MACH,
        "Renesas Rev. 5 sec. 6.1.30", SH2NC_NO_REGISTER, 1U, UINT32_C(0), UINT32_C(0),
        UINT32_C(0x13572468), sh2nc_special_asymmetric, sh2nc_special_lds_mach, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDS R1,MACL copies the full word", UINT16_C(0x411a), VS_SH2_FORM_LDS_RM_MACL,
        "Renesas Rev. 5 sec. 6.1.30", SH2NC_NO_REGISTER, 1U, UINT32_C(0), UINT32_C(0),
        UINT32_C(0x24681357), sh2nc_special_asymmetric, sh2nc_special_lds_macl, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDS R1,PR copies the full word", UINT16_C(0x412a), VS_SH2_FORM_LDS_RM_PR,
        "Renesas Rev. 5 sec. 6.1.30", SH2NC_NO_REGISTER, 1U, UINT32_C(0), UINT32_C(0),
        UINT32_C(0xfedcba98), sh2nc_special_asymmetric, sh2nc_special_lds_pr, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STC SR,R2 returns only writable bits", UINT16_C(0x0202), VS_SH2_FORM_STC_SR_RN,
        "Renesas Rev. 5 sec. 6.1.62", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef),
        UINT32_C(0x000002e3), UINT32_C(0), sh2nc_special_mask_sr, sh2nc_special_mask_sr, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STC GBR,R2 preserves full width", UINT16_C(0x0212), VS_SH2_FORM_STC_GBR_RN,
        "Renesas Rev. 5 sec. 6.1.62", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef),
        UINT32_C(0x11223344), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STC VBR,R2 preserves full width", UINT16_C(0x0222), VS_SH2_FORM_STC_VBR_RN,
        "Renesas Rev. 5 sec. 6.1.62", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef),
        UINT32_C(0x55667788), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STS MACH,R2 preserves full width", UINT16_C(0x020a), VS_SH2_FORM_STS_MACH_RN,
        "Renesas Rev. 5 sec. 6.1.63", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef),
        UINT32_C(0x99aabbcc), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STS MACL,R2 preserves full width", UINT16_C(0x021a), VS_SH2_FORM_STS_MACL_RN,
        "Renesas Rev. 5 sec. 6.1.63", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef),
        UINT32_C(0xddeeff00), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STS PR,R2 preserves full width", UINT16_C(0x022a), VS_SH2_FORM_STS_PR_RN,
        "Renesas Rev. 5 sec. 6.1.63", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef),
        UINT32_C(0x01234567), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("CLRT changes only SR.T", UINT16_C(0x0008), VS_SH2_FORM_CLRT,
        "Renesas Rev. 5 sec. 6.1.28", SH2NC_NO_REGISTER, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_sr_t0, 2U, sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("SETT changes only SR.T", UINT16_C(0x0018), VS_SH2_FORM_SETT,
        "Renesas Rev. 5 sec. 6.1.56", SH2NC_NO_REGISTER, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        UINT32_C(0), sh2nc_special_sr_t0, sh2nc_special_asymmetric, 2U, sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("CLRMAC clears both accumulators and preserves SR", UINT16_C(0x0028), VS_SH2_FORM_CLRMAC,
        "Renesas Rev. 5 sec. 6.1.12", SH2NC_NO_REGISTER, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_lmac_zero, 2U,
        sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_SEQUENCE_VECTOR("BT sees T=0 loaded by LDC", UINT16_C(0x410e), VS_SH2_FORM_LDC_RM_SR, UINT16_C(0x8901),
        "Renesas Rev. 5 secs. 6.1.27, 6.1.7", SH2NC_NO_REGISTER, 1U, UINT32_C(0),
        UINT32_C(0x000003f2), sh2nc_special_asymmetric, sh2nc_special_sr_t0, 4U),
    SH2NC_SPECIAL_SEQUENCE_VECTOR("BF sees T=0 loaded by LDC", UINT16_C(0x410e), VS_SH2_FORM_LDC_RM_SR, UINT16_C(0x8b01),
        "Renesas Rev. 5 secs. 6.1.27, 6.1.8", SH2NC_NO_REGISTER, 1U, UINT32_C(0),
        UINT32_C(0x000003f2), sh2nc_special_asymmetric, sh2nc_special_sr_t0, 8U),
    SH2NC_SPECIAL_SEQUENCE_VECTOR("BT sees T=1 loaded by LDC", UINT16_C(0x410e), VS_SH2_FORM_LDC_RM_SR, UINT16_C(0x8901),
        "Renesas Rev. 5 secs. 6.1.27, 6.1.7", SH2NC_NO_REGISTER, 1U, UINT32_C(0),
        UINT32_C(0x000003f3), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 8U),
    SH2NC_SPECIAL_SEQUENCE_VECTOR("BF sees T=1 loaded by LDC", UINT16_C(0x410e), VS_SH2_FORM_LDC_RM_SR, UINT16_C(0x8b01),
        "Renesas Rev. 5 secs. 6.1.27, 6.1.8", SH2NC_NO_REGISTER, 1U, UINT32_C(0),
        UINT32_C(0x000003f3), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 4U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDC.L @R2+,SR masks all memory bits", UINT16_C(0x4207), VS_SH2_FORM_LDC_L_AT_RM_INC_SR,
        "Renesas Rev. 5 sec. 6.1.27", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020020),
        UINT32_C(0x06020024), UINT32_C(0), sh2nc_special_mask_sr, sh2nc_special_asymmetric, 2U,
        sh2nc_special_ones_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDC.L @R2+,GBR reads four bytes", UINT16_C(0x4217), VS_SH2_FORM_LDC_L_AT_RM_INC_GBR,
        "Renesas Rev. 5 sec. 6.1.27", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020020),
        UINT32_C(0x06020024), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_loaded_gbr, 2U,
        sh2nc_special_read_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDC.L @R2+,VBR reads four bytes", UINT16_C(0x4227), VS_SH2_FORM_LDC_L_AT_RM_INC_VBR,
        "Renesas Rev. 5 sec. 6.1.27", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020020),
        UINT32_C(0x06020024), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_loaded_vbr, 2U,
        sh2nc_special_read_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDS.L @R2+,MACH reads four bytes", UINT16_C(0x4206), VS_SH2_FORM_LDS_L_AT_RM_INC_MACH,
        "Renesas Rev. 5 sec. 6.1.30", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020020),
        UINT32_C(0x06020024), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_loaded_mach, 2U,
        sh2nc_special_read_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDS.L @R2+,MACL reads four bytes", UINT16_C(0x4216), VS_SH2_FORM_LDS_L_AT_RM_INC_MACL,
        "Renesas Rev. 5 sec. 6.1.30", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020020),
        UINT32_C(0x06020024), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_loaded_macl, 2U,
        sh2nc_special_read_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("LDS.L @R2+,PR reads four bytes", UINT16_C(0x4226), VS_SH2_FORM_LDS_L_AT_RM_INC_PR,
        "Renesas Rev. 5 sec. 6.1.30", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020020),
        UINT32_C(0x06020024), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_loaded_pr, 2U,
        sh2nc_special_read_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STC.L SR,@-R2 writes masked SR big-endian", UINT16_C(0x4203), VS_SH2_FORM_STC_L_SR_AT_DEC_RN,
        "Renesas Rev. 5 sec. 6.1.62", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020024),
        UINT32_C(0x06020020), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_store_sr_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STC.L GBR,@-R2 writes four bytes", UINT16_C(0x4213), VS_SH2_FORM_STC_L_GBR_AT_DEC_RN,
        "Renesas Rev. 5 sec. 6.1.62", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020024),
        UINT32_C(0x06020020), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_store_gbr_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STC.L VBR,@-R2 writes four bytes", UINT16_C(0x4223), VS_SH2_FORM_STC_L_VBR_AT_DEC_RN,
        "Renesas Rev. 5 sec. 6.1.62", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020024),
        UINT32_C(0x06020020), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_store_vbr_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STS.L MACH,@-R2 writes four bytes", UINT16_C(0x4202), VS_SH2_FORM_STS_L_MACH_AT_DEC_RN,
        "Renesas Rev. 5 sec. 6.1.63", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020024),
        UINT32_C(0x06020020), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_store_mach_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STS.L MACL,@-R2 writes four bytes", UINT16_C(0x4212), VS_SH2_FORM_STS_L_MACL_AT_DEC_RN,
        "Renesas Rev. 5 sec. 6.1.63", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020024),
        UINT32_C(0x06020020), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_store_macl_span, 1U),
    SH2NC_SPECIAL_SUCCESS_VECTOR("STS.L PR,@-R2 writes four bytes", UINT16_C(0x4222), VS_SH2_FORM_STS_L_PR_AT_DEC_RN,
        "Renesas Rev. 5 sec. 6.1.63", 2U, SH2NC_NO_REGISTER, UINT32_C(0x06020024),
        UINT32_C(0x06020020), UINT32_C(0), sh2nc_special_asymmetric, sh2nc_special_asymmetric, 2U,
        sh2nc_store_pr_span, 1U),
    SH2NC_SPECIAL_FAULT_VECTOR("LDC.L @R2+,SR alignment refusal keeps T=0", UINT16_C(0x4207), VS_SH2_FORM_LDC_L_AT_RM_INC_SR,
        "Renesas Rev. 5 sec. 6.1.27", 2U, UINT32_C(0x06020021), sh2nc_special_sr_t0,
        VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06020021), sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_FAULT_VECTOR("LDC.L @R2+,SR range refusal keeps T=1", UINT16_C(0x4207), VS_SH2_FORM_LDC_L_AT_RM_INC_SR,
        "Renesas Rev. 5 sec. 6.1.27", 2U, UINT32_C(0x06100000), sh2nc_special_asymmetric,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_special_edge_span, 1U),
    SH2NC_SPECIAL_FAULT_VECTOR("STC.L SR,@-R2 alignment refusal preserves memory", UINT16_C(0x4203), VS_SH2_FORM_STC_L_SR_AT_DEC_RN,
        "Renesas Rev. 5 sec. 6.1.62", 2U, UINT32_C(0x06020025), sh2nc_special_asymmetric,
        VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06020021), sh2nc_sentinel_span, 1U),
    SH2NC_SPECIAL_FAULT_VECTOR("STS.L MACH,@-R2 range refusal preserves edge sentinel", UINT16_C(0x4202), VS_SH2_FORM_STS_L_MACH_AT_DEC_RN,
        "Renesas Rev. 5 sec. 6.1.63", 2U, UINT32_C(0x06100004), sh2nc_special_asymmetric,
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_special_edge_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.B R3,@-R2 snapshots source and decrements after write",
        UINT16_C(0x2234), VS_SH2_FORM_MOV_B_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x06020021), UINT32_C(0x123456ab), UINT32_C(0x06020020),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_predec_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.B R2,@-R2 stores old aliased source bits",
        UINT16_C(0x2224), VS_SH2_FORM_MOV_B_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 2U,
        UINT32_C(0x06020021), UINT32_C(0x06020021), UINT32_C(0x06020020),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_predec_alias_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.W R3,@-R2 snapshots source and decrements after write",
        UINT16_C(0x2235), VS_SH2_FORM_MOV_W_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x06020022), UINT32_C(0x1234abcd), UINT32_C(0x06020020),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_predec_word_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.W R2,@-R2 stores old aliased source bits",
        UINT16_C(0x2225), VS_SH2_FORM_MOV_W_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 2U,
        UINT32_C(0x06020022), UINT32_C(0x06020022), UINT32_C(0x06020020),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_predec_alias_word_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L R3,@-R2 snapshots source and decrements after write",
        UINT16_C(0x2236), VS_SH2_FORM_MOV_L_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x06020024), UINT32_C(0x89abcdef), UINT32_C(0x06020020),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_predec_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L R2,@-R2 stores old aliased source bits",
        UINT16_C(0x2226), VS_SH2_FORM_MOV_L_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 2U,
        UINT32_C(0x06020024), UINT32_C(0x06020024), UINT32_C(0x06020020),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_predec_alias_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L R3,@-R15 includes the encoded stack register",
        UINT16_C(0x2f36), VS_SH2_FORM_MOV_L_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 15U, 3U,
        UINT32_C(0x06020024), UINT32_C(0x89abcdef), UINT32_C(0x06020020),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_predec_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.B @R3+,R2 sign-extends and commits base after read",
        UINT16_C(0x6234), VS_SH2_FORM_MOV_B_AT_RM_INC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020020), UINT32_C(0xffffff80),
        3U, UINT32_C(0x06020020), UINT32_C(0x06020021), sh2nc_transfer_load_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.B @R2+,R2 alias keeps loaded result",
        UINT16_C(0x6224), VS_SH2_FORM_MOV_B_AT_RM_INC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020020), UINT32_C(0xffffff80),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.W @R3+,R2 sign-extends and commits base after read",
        UINT16_C(0x6235), VS_SH2_FORM_MOV_W_AT_RM_INC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020020), UINT32_C(0xffff8001),
        3U, UINT32_C(0x06020020), UINT32_C(0x06020022), sh2nc_transfer_load_word_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.W @R2+,R2 alias keeps loaded result",
        UINT16_C(0x6225), VS_SH2_FORM_MOV_W_AT_RM_INC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020020), UINT32_C(0xffff8001),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_word_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L @R3+,R2 commits full loaded word and base",
        UINT16_C(0x6236), VS_SH2_FORM_MOV_L_AT_RM_INC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020020), UINT32_C(0x89abcdef),
        3U, UINT32_C(0x06020020), UINT32_C(0x06020024), sh2nc_transfer_load_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L @R2+,R2 alias keeps loaded result",
        UINT16_C(0x6226), VS_SH2_FORM_MOV_L_AT_RM_INC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 2U,
        UINT32_C(0x06020020), UINT32_C(0x06020020), UINT32_C(0x89abcdef),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_long_span, 1U),
    SH2NC_TRANSFER_FAULT("MOV.W @-R2 alignment refusal keeps base and sentinel",
        UINT16_C(0x2225), VS_SH2_FORM_MOV_W_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x06020023), UINT32_C(0x12345678), SH2NC_NO_REGISTER, UINT32_C(0),
        VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06020021), sh2nc_sentinel_span, 1U),
    SH2NC_TRANSFER_FAULT("MOV.L R3,@-R2 aligned map refusal keeps base and memory",
        UINT16_C(0x2236), VS_SH2_FORM_MOV_L_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x06100004), UINT32_C(0x89abcdef), SH2NC_NO_REGISTER, UINT32_C(0),
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_special_edge_span, 1U),
    SH2NC_TRANSFER_FAULT("MOV.W @R3+,R2 alignment refusal suppresses base update",
        UINT16_C(0x6235), VS_SH2_FORM_MOV_W_AT_RM_INC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020021), SH2NC_NO_REGISTER, UINT32_C(0),
        VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06020021), sh2nc_sentinel_span, 1U),
    SH2NC_TRANSFER_FAULT("MOV.L @R3+,R2 aligned map refusal suppresses base update",
        UINT16_C(0x6236), VS_SH2_FORM_MOV_L_AT_RM_INC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06100000), SH2NC_NO_REGISTER, UINT32_C(0),
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_special_edge_span, 1U),
    SH2NC_TRANSFER_FAULT("MOV.L @-R2 unsigned address wrap faults without host overflow",
        UINT16_C(0x2226), VS_SH2_FORM_MOV_L_RM_AT_DEC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 2U,
        UINT32_C(0), UINT32_C(0), SH2NC_NO_REGISTER, UINT32_C(0),
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0xfffffffc), sh2nc_sentinel_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.B R0,@(15,R2) scales displacement and preserves trailing bytes",
        UINT16_C(0x802f), VS_SH2_FORM_MOV_B_R0_AT_DISP_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 0U,
        UINT32_C(0x06020011), UINT32_C(0x123456ab), UINT32_C(0x06020011),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_disp_store_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.W R0,@(15,R2) scales maximum displacement by two",
        UINT16_C(0x812f), VS_SH2_FORM_MOV_W_R0_AT_DISP_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 0U,
        UINT32_C(0x06020002), UINT32_C(0x1234abcd), UINT32_C(0x06020002),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_disp_store_word_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L R3,@(15,R2) scales maximum displacement by four",
        UINT16_C(0x123f), VS_SH2_FORM_MOV_L_RM_AT_DISP_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x0601ffe4), UINT32_C(0x89abcdef), UINT32_C(0x0601ffe4),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_disp_store_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.B @(15,R2),R0 scales displacement and sign-extends",
        UINT16_C(0x842f), VS_SH2_FORM_MOV_B_AT_DISP_RM_R0, "Renesas Rev. 5 sec. 6.1.33", 0U, 2U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020011), UINT32_C(0xffffff80),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.W @(15,R2),R0 scales maximum displacement and sign-extends",
        UINT16_C(0x852f), VS_SH2_FORM_MOV_W_AT_DISP_RM_R0, "Renesas Rev. 5 sec. 6.1.33", 0U, 2U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020002), UINT32_C(0xffff8001),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_word_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L @(15,R3),R2 uses decoded m as its base",
        UINT16_C(0x523f), VS_SH2_FORM_MOV_L_AT_DISP_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x0601ffe4), UINT32_C(0x89abcdef),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L @(15,R2),R2 alias snapshots displacement base",
        UINT16_C(0x522f), VS_SH2_FORM_MOV_L_AT_DISP_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 2U,
        UINT32_C(0x0601ffe4), UINT32_C(0x0601ffe4), UINT32_C(0x89abcdef),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.B R0,@(15,R0) snapshots aliased data and base",
        UINT16_C(0x800f), VS_SH2_FORM_MOV_B_R0_AT_DISP_RN, "Renesas Rev. 5 sec. 6.1.33", SH2NC_NO_REGISTER, 0U,
        UINT32_C(0), UINT32_C(0x06020011), UINT32_C(0),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_disp_alias_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.B R3,@(R0,R2) uses the unscaled R0 index",
        UINT16_C(0x0234), VS_SH2_FORM_MOV_B_RM_AT_R0_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x06020010), UINT32_C(0x123456ab), UINT32_C(0x06020010),
        0U, UINT32_C(0x10), UINT32_C(0x10), sh2nc_disp_store_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.W R3,@(R0,R2) uses the unscaled R0 index",
        UINT16_C(0x0235), VS_SH2_FORM_MOV_W_RM_AT_R0_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x06020010), UINT32_C(0x1234abcd), UINT32_C(0x06020010),
        0U, UINT32_C(0x10), UINT32_C(0x10), sh2nc_disp_store_word_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L R3,@(R0,R2) uses the unscaled R0 index",
        UINT16_C(0x0236), VS_SH2_FORM_MOV_L_RM_AT_R0_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x06020010), UINT32_C(0x89abcdef), UINT32_C(0x06020010),
        0U, UINT32_C(0x10), UINT32_C(0x10), sh2nc_disp_store_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.B @(R0,R3),R2 sign-extends indexed byte",
        UINT16_C(0x023c), VS_SH2_FORM_MOV_B_AT_R0_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020010), UINT32_C(0xffffff80),
        0U, UINT32_C(0x10), UINT32_C(0x10), sh2nc_transfer_load_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.W @(R0,R3),R2 sign-extends indexed word",
        UINT16_C(0x023d), VS_SH2_FORM_MOV_W_AT_R0_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020010), UINT32_C(0xffff8001),
        0U, UINT32_C(0x10), UINT32_C(0x10), sh2nc_transfer_load_word_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L @(R0,R3),R2 reads indexed longword",
        UINT16_C(0x023e), VS_SH2_FORM_MOV_L_AT_R0_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020010), UINT32_C(0x89abcdef),
        0U, UINT32_C(0x10), UINT32_C(0x10), sh2nc_transfer_load_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L R0,@(R0,R2) snapshots R0 as both source and index",
        UINT16_C(0x0206), VS_SH2_FORM_MOV_L_RM_AT_R0_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 0U,
        UINT32_C(0), UINT32_C(0x06020020), UINT32_C(0),
        0U, UINT32_C(0x06020020), UINT32_C(0x06020020), sh2nc_index_alias_store_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L @(R0,R3),R0 snapshots index before destination write",
        UINT16_C(0x003e), VS_SH2_FORM_MOV_L_AT_R0_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 0U, 3U,
        UINT32_C(0x10), UINT32_C(0x06020010), UINT32_C(0x89abcdef),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_long_span, 1U),
    SH2NC_TRANSFER_VECTOR("MOV.L @(R0,R2),R2 snapshots aliased indexed base",
        UINT16_C(0x022e), VS_SH2_FORM_MOV_L_AT_R0_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 2U,
        UINT32_C(0x06020010), UINT32_C(0x06020010), UINT32_C(0x89abcdef),
        0U, UINT32_C(0x10), UINT32_C(0x10), sh2nc_transfer_load_long_span, 1U),
    SH2NC_TRANSFER_GBR_VECTOR("MOV.B R0,@(255,GBR) scales maximum byte displacement",
        UINT16_C(0xc0ff), VS_SH2_FORM_MOV_B_R0_AT_DISP_GBR, "Renesas Rev. 5 sec. 6.1.33", sh2nc_transfer_gbr_byte,
        SH2NC_NO_REGISTER, 0U, UINT32_C(0), UINT32_C(0x123456ab), UINT32_C(0),
        sh2nc_disp_store_byte_span, 1U),
    SH2NC_TRANSFER_GBR_VECTOR("MOV.W R0,@(255,GBR) scales maximum word displacement",
        UINT16_C(0xc1ff), VS_SH2_FORM_MOV_W_R0_AT_DISP_GBR, "Renesas Rev. 5 sec. 6.1.33", sh2nc_transfer_gbr_word,
        SH2NC_NO_REGISTER, 0U, UINT32_C(0), UINT32_C(0x1234abcd), UINT32_C(0),
        sh2nc_disp_store_word_span, 1U),
    SH2NC_TRANSFER_GBR_VECTOR("MOV.L R0,@(255,GBR) scales maximum long displacement",
        UINT16_C(0xc2ff), VS_SH2_FORM_MOV_L_R0_AT_DISP_GBR, "Renesas Rev. 5 sec. 6.1.33", sh2nc_transfer_gbr_long,
        SH2NC_NO_REGISTER, 0U, UINT32_C(0), UINT32_C(0x89abcdef), UINT32_C(0),
        sh2nc_disp_store_long_span, 1U),
    SH2NC_TRANSFER_GBR_VECTOR("MOV.B @(255,GBR),R0 sign-extends the maximum-displacement load",
        UINT16_C(0xc4ff), VS_SH2_FORM_MOV_B_AT_DISP_GBR_R0, "Renesas Rev. 5 sec. 6.1.33", sh2nc_transfer_gbr_byte,
        0U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef), UINT32_C(0), UINT32_C(0xffffff80),
        sh2nc_transfer_load_byte_span, 1U),
    SH2NC_TRANSFER_GBR_VECTOR("MOV.W @(255,GBR),R0 sign-extends the maximum-displacement load",
        UINT16_C(0xc5ff), VS_SH2_FORM_MOV_W_AT_DISP_GBR_R0, "Renesas Rev. 5 sec. 6.1.33", sh2nc_transfer_gbr_word,
        0U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef), UINT32_C(0), UINT32_C(0xffff8001),
        sh2nc_transfer_load_word_span, 1U),
    SH2NC_TRANSFER_GBR_VECTOR("MOV.L @(255,GBR),R0 reads the maximum-displacement word",
        UINT16_C(0xc6ff), VS_SH2_FORM_MOV_L_AT_DISP_GBR_R0, "Renesas Rev. 5 sec. 6.1.33", sh2nc_transfer_gbr_long,
        0U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef), UINT32_C(0), UINT32_C(0x89abcdef),
        sh2nc_transfer_load_long_span, 1U),
    SH2NC_TRANSFER_FAULT("MOV.L R3,@(R0,R2) refuses an unmapped boundary atomically",
        UINT16_C(0x0236), VS_SH2_FORM_MOV_L_RM_AT_R0_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x060ffffc), UINT32_C(0x89abcdef), 0U, UINT32_C(4),
        VS_GUEST_FAULT_DATA_RANGE, UINT32_C(0x06100000), sh2nc_transfer_edge_span, 1U),
    SH2NC_TRANSFER_FAULT("MOV.W @(R0,R3),R2 rejects misalignment before the read",
        UINT16_C(0x023d), VS_SH2_FORM_MOV_W_AT_R0_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020020), 0U, UINT32_C(1),
        VS_GUEST_FAULT_DATA_ALIGNMENT, UINT32_C(0x06020021), sh2nc_sentinel_span, 1U),
    SH2NC_TRANSFER_VECTOR("legacy MOV.B R3,@R2 stores one byte", UINT16_C(0x2230), VS_SH2_FORM_MOV_B_RM_AT_RN,
        "Renesas Rev. 5 sec. 6.1.33", 2U, 3U,
        UINT32_C(0x06020020), UINT32_C(0x123456ab), UINT32_C(0x06020020),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_disp_store_byte_span, 1U),
    SH2NC_TRANSFER_VECTOR("legacy MOV.W @R2,R3 sign-extends the loaded word",
        UINT16_C(0x6321), VS_SH2_FORM_MOV_W_AT_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 3U, 2U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020020), UINT32_C(0xffff8001),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_word_span, 1U),
    SH2NC_TRANSFER_VECTOR("legacy MOV.L @R2,R3 reads a full word",
        UINT16_C(0x6322), VS_SH2_FORM_MOV_L_AT_RM_RN, "Renesas Rev. 5 sec. 6.1.33", 3U, 2U,
        UINT32_C(0xdeadbeef), UINT32_C(0x06020020), UINT32_C(0x89abcdef),
        SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), sh2nc_transfer_load_long_span, 1U),
    SH2NC_SUCCESS_VECTOR("legacy MOV.W @(0,PC),R2 rechecks software PC-relative load",
        UINT16_C(0x9200), VS_SH2_FORM_MOV_W_AT_DISP_PC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, SH2NC_NO_REGISTER,
        UINT32_C(0xdeadbeef), UINT32_C(0), UINT32_C(0x000003f2), UINT32_C(0x1b),
        UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("legacy MOV.L @(0,PC),R2 rechecks aligned software PC-relative load",
        UINT16_C(0xd200), VS_SH2_FORM_MOV_L_AT_DISP_PC_RN, "Renesas Rev. 5 sec. 6.1.33", 2U, SH2NC_NO_REGISTER,
        UINT32_C(0xdeadbeef), UINT32_C(0), UINT32_C(0x000003f2), UINT32_C(0x001b0009),
        UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("MOVA aligns normal software PC with bit 1 clear", UINT16_C(0xc703), VS_SH2_FORM_MOVA_AT_DISP_PC_R0,
        "Renesas Rev. 5 sec. 6.1.37", 0U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0x06004010), UINT32_C(0x000003f2), 2U,
        0U, 0U, 0U, 0U, 0U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    { .name = "MOVA aligns normal software PC with bit 1 set",
      .guest_word = UINT16_C(0x0009), .expected_form = VS_SH2_FORM_NOP, .manual_section = "Renesas Rev. 5 sec. 6.1.37",
      .destination_register = 0U, .source_register = SH2NC_NO_REGISTER,
      .destination_before = UINT32_C(0xdeadbeef), .source_before = UINT32_C(0),
      .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0),
      .expected_auxiliary = UINT32_C(0), .initial_sr = UINT32_C(0x000003f2),
      .expected_destination = UINT32_C(0x06004018), .expected_sr = UINT32_C(0x000003f2),
      .expected_pc_offset = UINT32_C(4), .initial_delay_pending = UINT32_C(0),
      .initial_delay_target_offset = UINT32_C(0), .expected_delay_pending = UINT32_C(0),
      .expected_delay_target_offset = UINT32_C(0), .expected_waiting_for_interrupt = UINT32_C(0),
      .expected_consumed_ticks = UINT64_C(2), .expected_consumed_instructions = UINT64_C(2),
      .expected_stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED,
      .expected_fault_kind = VS_GUEST_FAULT_NONE, .expected_fault_pc_valid = UINT32_C(0),
      .expected_fault_pc_offset = UINT32_C(0), .expected_fault_opcode_valid = UINT32_C(0),
      .expected_fault_opcode = UINT32_C(0), .expected_fault_address_valid = UINT32_C(0),
      .expected_fault_address = UINT32_C(0), .memory_spans = sh2nc_sentinel_span,
      .memory_span_count = 1U, .special_before = NULL, .special_after = NULL,
      .following_word = UINT16_C(0xc705), .following_word_valid = UINT8_C(1),
      .requested_ticks = UINT64_C(2) },
    { .name = "MOVA uses the latched branch target in a delay slot",
      .guest_word = UINT16_C(0xa001), .expected_form = VS_SH2_FORM_BRA_DISP, .manual_section = "Renesas Rev. 5 sec. 6.1.37",
      .destination_register = 0U, .source_register = SH2NC_NO_REGISTER,
      .destination_before = UINT32_C(0xdeadbeef), .source_before = UINT32_C(0),
      .auxiliary_register = SH2NC_NO_REGISTER, .auxiliary_before = UINT32_C(0),
      .expected_auxiliary = UINT32_C(0), .initial_sr = UINT32_C(0x000003f2),
      .expected_destination = UINT32_C(0x06004010), .expected_sr = UINT32_C(0x000003f2),
      .expected_pc_offset = UINT32_C(6), .initial_delay_pending = UINT32_C(0),
      .initial_delay_target_offset = UINT32_C(0), .expected_delay_pending = UINT32_C(0),
      .expected_delay_target_offset = UINT32_C(0), .expected_waiting_for_interrupt = UINT32_C(0),
      .expected_consumed_ticks = UINT64_C(2), .expected_consumed_instructions = UINT64_C(2),
      .expected_stop_reason = VS_ADVANCE_STOP_BUDGET_EXHAUSTED,
      .expected_fault_kind = VS_GUEST_FAULT_NONE, .expected_fault_pc_valid = UINT32_C(0),
      .expected_fault_pc_offset = UINT32_C(0), .expected_fault_opcode_valid = UINT32_C(0),
      .expected_fault_opcode = UINT32_C(0), .expected_fault_address_valid = UINT32_C(0),
      .expected_fault_address = UINT32_C(0), .memory_spans = sh2nc_sentinel_span,
      .memory_span_count = 1U, .special_before = NULL, .special_after = NULL,
      .following_word = UINT16_C(0xc702), .following_word_valid = UINT8_C(1),
      .requested_ticks = UINT64_C(2) },
    SH2NC_SUCCESS_VECTOR("SWAP.B exchanges the low two bytes and preserves the high half",
        UINT16_C(0x6238), VS_SH2_FORM_SWAP_B_RM_RN, "Renesas Rev. 5 sec. 6.1.67", 2U, 3U,
        UINT32_C(0xdeadbeef), UINT32_C(0x12345678), UINT32_C(0x000003f2), UINT32_C(0x12347856),
        UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("SWAP.W swaps source halves with aliased operands",
        UINT16_C(0x6229), VS_SH2_FORM_SWAP_W_RM_RN, "Renesas Rev. 5 sec. 6.1.67", 2U, 2U,
        UINT32_C(0x89abcdef), UINT32_C(0x89abcdef), UINT32_C(0x000003f2), UINT32_C(0xcdef89ab),
        UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("XTRCT combines source low half and destination high half",
        UINT16_C(0x223d), VS_SH2_FORM_XTRCT_RM_RN, "Renesas Rev. 5 sec. 6.1.72", 2U, 3U,
        UINT32_C(0x12345678), UINT32_C(0x89abcdef), UINT32_C(0x000003f2), UINT32_C(0xcdef1234),
        UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("XTRCT snapshots aliased source and destination",
        UINT16_C(0x222d), VS_SH2_FORM_XTRCT_RM_RN, "Renesas Rev. 5 sec. 6.1.72", 2U, 2U,
        UINT32_C(0x12345678), UINT32_C(0x12345678), UINT32_C(0x000003f2), UINT32_C(0x56781234),
        UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U, VS_ADVANCE_STOP_BUDGET_EXHAUSTED)
};

#undef SH2NC_SUCCESS_VECTOR
#undef SH2NC_ALU_VECTOR
#undef SH2NC_MULTIPLY_VECTOR
#undef SH2NC_MAC_SUCCESS_VECTOR
#undef SH2NC_MAC_FAULT_VECTOR
#undef SH2NC_FAULT_VECTOR
#undef SH2NC_SPECIAL_SUCCESS_VECTOR
#undef SH2NC_SPECIAL_SEQUENCE_VECTOR
#undef SH2NC_SPECIAL_FAULT_VECTOR
#undef SH2NC_TRANSFER_VECTOR
#undef SH2NC_TRANSFER_FAULT
#undef SH2NC_DECLARE_SPECIAL_STATE

typedef struct {
    const char *name;
    uint16_t literal_opcode;
    vs_sh2_form expected_form;
    const char *manual_section;
} sh2nc_manual_control_form;

/* D-05's control-form identities and manual sources are literal fixture data.
 * Semantic coverage is credited only by the checked execution cases in the
 * contract runner; this table supplies the independent form/source identity. */
static const sh2nc_manual_control_form sh2nc_manual_control_forms[] = {
    { "BF", UINT16_C(0x8b02), VS_SH2_FORM_BF_DISP, "Renesas Rev. 5 sec. 6.1.6" },
    { "BF/S", UINT16_C(0x8f01), VS_SH2_FORM_BF_S_DISP, "Renesas Rev. 5 sec. 6.1.7" },
    { "BRA", UINT16_C(0xa00e), VS_SH2_FORM_BRA_DISP, "Renesas Rev. 5 sec. 6.1.8" },
    { "BRAF", UINT16_C(0x0323), VS_SH2_FORM_BRAF_RM, "Renesas Rev. 5 sec. 6.1.9" },
    { "BSR", UINT16_C(0xbfea), VS_SH2_FORM_BSR_DISP, "Renesas Rev. 5 sec. 6.1.10" },
    { "BSRF", UINT16_C(0x0303), VS_SH2_FORM_BSRF_RM, "Renesas Rev. 5 sec. 6.1.11" },
    { "BT", UINT16_C(0x8902), VS_SH2_FORM_BT_DISP, "Renesas Rev. 5 sec. 6.1.12" },
    { "BT/S", UINT16_C(0x8d01), VS_SH2_FORM_BT_S_DISP, "Renesas Rev. 5 sec. 6.1.13" },
    { "JMP", UINT16_C(0x432b), VS_SH2_FORM_JMP_AT_RM, "Renesas Rev. 5 sec. 6.1.25" },
    { "JSR", UINT16_C(0x430b), VS_SH2_FORM_JSR_AT_RM, "Renesas Rev. 5 sec. 6.1.26" },
    { "RTE", UINT16_C(0x002b), VS_SH2_FORM_RTE, "Renesas Rev. 5 sec. 6.1.51" },
    { "RTS", UINT16_C(0x000b), VS_SH2_FORM_RTS, "Renesas Rev. 5 sec. 6.1.52" },
    { "TRAPA", UINT16_C(0xc305), VS_SH2_FORM_TRAPA_IMM, "Renesas Rev. 5 sec. 6.1.69" }
};

#endif
