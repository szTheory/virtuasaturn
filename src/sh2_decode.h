/*
 * Pure SH-2 instruction decoder interface (Phase 20, CPU-02).
 *
 * The decoder maps one 16-bit instruction word to one of the 142 SH-2 forms or to
 * VS_SH2_FORM_INVALID, and extracts the register, immediate and displacement fields.
 * It holds no machine state and decides validity only: delay-slot legality is not
 * decided here (the manual's slot rules belong to the later exception work).
 *
 * Field semantics (SH-1/SH-2 Software Manual, instruction format summary; never a
 * disassembler's text):
 *   n     bits 11-8 of the word, for every word.
 *   m     bits 7-4 of the word, for every word.
 *   imm   the 8-bit immediate field (bits 7-0): sign-extended for MOV #imm,Rn,
 *         ADD #imm,Rn and CMP/EQ #imm,R0; zero-extended for the AND, OR, XOR and TST
 *         immediates, their GBR byte forms and TRAPA. Zero for forms without one.
 *   disp  the raw, unscaled displacement field: unsigned 4 bits (bits 3-0) for
 *         @(disp,Rn) and @(disp,Rm); unsigned 8 bits for @(disp,GBR), @(disp,PC) and
 *         MOVA; sign-extended 8 bits for BT, BF, BT/S and BF/S; sign-extended 12 bits
 *         for BRA and BSR. Zero for forms without one.
 * Scaling by the operand size and the PC-relative target arithmetic belong to the
 * consumer of the fields.
 *
 * Form names: the upper-case manual mnemonic with dots and slashes turned into
 * underscores, then the operand kinds in manual order (RM, RN, R0, IMM, DISP, GBR,
 * PC, AT_ for an indirect operand, INC and DEC for post-increment and pre-decrement).
 */
#ifndef VS_SH2_DECODE_H
#define VS_SH2_DECODE_H

#include <stdint.h>

#define VS_SH2_FORM_LIST(X) \
    X(INVALID) \
    X(MOV_IMM_RN) X(MOV_W_AT_DISP_PC_RN) X(MOV_L_AT_DISP_PC_RN) X(MOV_RM_RN) \
    X(MOV_B_RM_AT_RN) X(MOV_W_RM_AT_RN) X(MOV_L_RM_AT_RN) \
    X(MOV_B_AT_RM_RN) X(MOV_W_AT_RM_RN) X(MOV_L_AT_RM_RN) \
    X(MOV_B_RM_AT_DEC_RN) X(MOV_W_RM_AT_DEC_RN) X(MOV_L_RM_AT_DEC_RN) \
    X(MOV_B_AT_RM_INC_RN) X(MOV_W_AT_RM_INC_RN) X(MOV_L_AT_RM_INC_RN) \
    X(MOV_B_R0_AT_DISP_RN) X(MOV_W_R0_AT_DISP_RN) X(MOV_L_RM_AT_DISP_RN) \
    X(MOV_B_AT_DISP_RM_R0) X(MOV_W_AT_DISP_RM_R0) X(MOV_L_AT_DISP_RM_RN) \
    X(MOV_B_RM_AT_R0_RN) X(MOV_W_RM_AT_R0_RN) X(MOV_L_RM_AT_R0_RN) \
    X(MOV_B_AT_R0_RM_RN) X(MOV_W_AT_R0_RM_RN) X(MOV_L_AT_R0_RM_RN) \
    X(MOV_B_R0_AT_DISP_GBR) X(MOV_W_R0_AT_DISP_GBR) X(MOV_L_R0_AT_DISP_GBR) \
    X(MOV_B_AT_DISP_GBR_R0) X(MOV_W_AT_DISP_GBR_R0) X(MOV_L_AT_DISP_GBR_R0) \
    X(MOVA_AT_DISP_PC_R0) X(MOVT_RN) X(SWAP_B_RM_RN) X(SWAP_W_RM_RN) X(XTRCT_RM_RN) \
    X(ADD_RM_RN) X(ADD_IMM_RN) X(ADDC_RM_RN) X(ADDV_RM_RN) \
    X(CMP_EQ_IMM_R0) X(CMP_EQ_RM_RN) X(CMP_HS_RM_RN) X(CMP_GE_RM_RN) \
    X(CMP_HI_RM_RN) X(CMP_GT_RM_RN) X(CMP_PL_RN) X(CMP_PZ_RN) X(CMP_STR_RM_RN) \
    X(DIV1_RM_RN) X(DIV0S_RM_RN) X(DIV0U) X(DMULS_L_RM_RN) X(DMULU_L_RM_RN) X(DT_RN) \
    X(EXTS_B_RM_RN) X(EXTS_W_RM_RN) X(EXTU_B_RM_RN) X(EXTU_W_RM_RN) \
    X(MAC_L_AT_RM_INC_AT_RN_INC) X(MAC_W_AT_RM_INC_AT_RN_INC) \
    X(MUL_L_RM_RN) X(MULS_W_RM_RN) X(MULU_W_RM_RN) X(NEG_RM_RN) X(NEGC_RM_RN) \
    X(SUB_RM_RN) X(SUBC_RM_RN) X(SUBV_RM_RN) \
    X(AND_RM_RN) X(AND_IMM_R0) X(AND_B_IMM_AT_R0_GBR) X(NOT_RM_RN) \
    X(OR_RM_RN) X(OR_IMM_R0) X(OR_B_IMM_AT_R0_GBR) X(TAS_B_AT_RN) \
    X(TST_RM_RN) X(TST_IMM_R0) X(TST_B_IMM_AT_R0_GBR) \
    X(XOR_RM_RN) X(XOR_IMM_R0) X(XOR_B_IMM_AT_R0_GBR) \
    X(ROTL_RN) X(ROTR_RN) X(ROTCL_RN) X(ROTCR_RN) X(SHAL_RN) X(SHAR_RN) \
    X(SHLL_RN) X(SHLR_RN) X(SHLL2_RN) X(SHLR2_RN) X(SHLL8_RN) X(SHLR8_RN) \
    X(SHLL16_RN) X(SHLR16_RN) \
    X(BF_DISP) X(BF_S_DISP) X(BT_DISP) X(BT_S_DISP) X(BRA_DISP) X(BRAF_RM) \
    X(BSR_DISP) X(BSRF_RM) X(JMP_AT_RM) X(JSR_AT_RM) X(RTS) X(RTE) \
    X(CLRMAC) X(CLRT) X(LDC_RM_SR) X(LDC_RM_GBR) X(LDC_RM_VBR) \
    X(LDC_L_AT_RM_INC_SR) X(LDC_L_AT_RM_INC_GBR) X(LDC_L_AT_RM_INC_VBR) \
    X(LDS_RM_MACH) X(LDS_RM_MACL) X(LDS_RM_PR) \
    X(LDS_L_AT_RM_INC_MACH) X(LDS_L_AT_RM_INC_MACL) X(LDS_L_AT_RM_INC_PR) \
    X(NOP) X(SETT) X(SLEEP) X(STC_SR_RN) X(STC_GBR_RN) X(STC_VBR_RN) \
    X(STC_L_SR_AT_DEC_RN) X(STC_L_GBR_AT_DEC_RN) X(STC_L_VBR_AT_DEC_RN) \
    X(STS_MACH_RN) X(STS_MACL_RN) X(STS_PR_RN) \
    X(STS_L_MACH_AT_DEC_RN) X(STS_L_MACL_AT_DEC_RN) X(STS_L_PR_AT_DEC_RN) \
    X(TRAPA_IMM)

#define VS_SH2_FORM_ENUM_ITEM(name) VS_SH2_FORM_##name,

typedef enum {
    VS_SH2_FORM_LIST(VS_SH2_FORM_ENUM_ITEM)
    VS_SH2_FORM_COUNT
} vs_sh2_form;

/* 142 forms plus VS_SH2_FORM_INVALID. */
_Static_assert(VS_SH2_FORM_COUNT == 143, "the SH-2 has 142 instruction forms");

typedef struct {
    vs_sh2_form form;
    uint8_t n;
    uint8_t m;
    int32_t imm;
    int32_t disp;
} vs_sh2_insn;

vs_sh2_insn vs_sh2_decode(uint16_t word);

#endif
