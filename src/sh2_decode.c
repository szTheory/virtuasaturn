#include "sh2_decode.h"

/*
 * Pure SH-2 decoder: a switch on the high nibble, then mask-and-compare inside each arm.
 * Every row is written from the SH-1/SH-2 Software Manual (chapter 6, instruction
 * descriptions, and the instruction-code columns of the summary tables), one row per
 * form, with the instruction named in the row comment. No array is indexed by any bit
 * of the word and no table is copied from tool output. Words matching no row are
 * invalid. Delay-slot legality is deliberately not decided here.
 */

static vs_sh2_insn sh2d_make(vs_sh2_form form, uint16_t w) {
    vs_sh2_insn insn;
    insn.form = form;
    insn.n = (uint8_t)((w >> 8) & 0xfu);
    insn.m = (uint8_t)((w >> 4) & 0xfu);
    insn.imm = 0;
    insn.disp = 0;
    return insn;
}

static int32_t sh2d_sext(uint32_t value, uint32_t sign_bit) {
    /* Callers pass an 8- or 12-bit field, so both casts and the subtraction are representable. */
    return (int32_t)value - (int32_t)((value & sign_bit) << 1);
}

static vs_sh2_insn sh2d_imm_s8(vs_sh2_form form, uint16_t w) {
    vs_sh2_insn insn = sh2d_make(form, w);
    insn.imm = sh2d_sext((uint32_t)(w & 0xffu), 0x80u);
    return insn;
}

static vs_sh2_insn sh2d_imm_u8(vs_sh2_form form, uint16_t w) {
    vs_sh2_insn insn = sh2d_make(form, w);
    insn.imm = (int32_t)(w & 0xffu);
    return insn;
}

static vs_sh2_insn sh2d_disp_u4(vs_sh2_form form, uint16_t w) {
    vs_sh2_insn insn = sh2d_make(form, w);
    insn.disp = (int32_t)(w & 0xfu);
    return insn;
}

static vs_sh2_insn sh2d_disp_u8(vs_sh2_form form, uint16_t w) {
    vs_sh2_insn insn = sh2d_make(form, w);
    insn.disp = (int32_t)(w & 0xffu);
    return insn;
}

static vs_sh2_insn sh2d_disp_s8(vs_sh2_form form, uint16_t w) {
    vs_sh2_insn insn = sh2d_make(form, w);
    insn.disp = sh2d_sext((uint32_t)(w & 0xffu), 0x80u);
    return insn;
}

static vs_sh2_insn sh2d_disp_s12(vs_sh2_form form, uint16_t w) {
    vs_sh2_insn insn = sh2d_make(form, w);
    insn.disp = sh2d_sext((uint32_t)(w & 0xfffu), 0x800u);
    return insn;
}

vs_sh2_insn vs_sh2_decode(uint16_t w) {
    switch (w & 0xf000u) {
    case 0x0000u:
        switch (w & 0xf00fu) {
        case 0x0004u: /* MOV.B Rm,@(R0,Rn) */
            return sh2d_make(VS_SH2_FORM_MOV_B_RM_AT_R0_RN, w);
        case 0x0005u: /* MOV.W Rm,@(R0,Rn) */
            return sh2d_make(VS_SH2_FORM_MOV_W_RM_AT_R0_RN, w);
        case 0x0006u: /* MOV.L Rm,@(R0,Rn) */
            return sh2d_make(VS_SH2_FORM_MOV_L_RM_AT_R0_RN, w);
        case 0x0007u: /* MUL.L Rm,Rn */
            return sh2d_make(VS_SH2_FORM_MUL_L_RM_RN, w);
        case 0x000cu: /* MOV.B @(R0,Rm),Rn */
            return sh2d_make(VS_SH2_FORM_MOV_B_AT_R0_RM_RN, w);
        case 0x000du: /* MOV.W @(R0,Rm),Rn */
            return sh2d_make(VS_SH2_FORM_MOV_W_AT_R0_RM_RN, w);
        case 0x000eu: /* MOV.L @(R0,Rm),Rn */
            return sh2d_make(VS_SH2_FORM_MOV_L_AT_R0_RM_RN, w);
        case 0x000fu: /* MAC.L @Rm+,@Rn+ */
            return sh2d_make(VS_SH2_FORM_MAC_L_AT_RM_INC_AT_RN_INC, w);
        default:
            break;
        }
        switch (w & 0xf0ffu) {
        case 0x0002u: /* STC SR,Rn */
            return sh2d_make(VS_SH2_FORM_STC_SR_RN, w);
        case 0x0012u: /* STC GBR,Rn */
            return sh2d_make(VS_SH2_FORM_STC_GBR_RN, w);
        case 0x0022u: /* STC VBR,Rn */
            return sh2d_make(VS_SH2_FORM_STC_VBR_RN, w);
        case 0x0003u: /* BSRF Rm */
            return sh2d_make(VS_SH2_FORM_BSRF_RM, w);
        case 0x0023u: /* BRAF Rm */
            return sh2d_make(VS_SH2_FORM_BRAF_RM, w);
        case 0x0029u: /* MOVT Rn */
            return sh2d_make(VS_SH2_FORM_MOVT_RN, w);
        case 0x000au: /* STS MACH,Rn */
            return sh2d_make(VS_SH2_FORM_STS_MACH_RN, w);
        case 0x001au: /* STS MACL,Rn */
            return sh2d_make(VS_SH2_FORM_STS_MACL_RN, w);
        case 0x002au: /* STS PR,Rn */
            return sh2d_make(VS_SH2_FORM_STS_PR_RN, w);
        default:
            break;
        }
        switch (w & 0xffffu) {
        case 0x0008u: /* CLRT */
            return sh2d_make(VS_SH2_FORM_CLRT, w);
        case 0x0018u: /* SETT */
            return sh2d_make(VS_SH2_FORM_SETT, w);
        case 0x0028u: /* CLRMAC */
            return sh2d_make(VS_SH2_FORM_CLRMAC, w);
        case 0x0009u: /* NOP */
            return sh2d_make(VS_SH2_FORM_NOP, w);
        case 0x0019u: /* DIV0U */
            return sh2d_make(VS_SH2_FORM_DIV0U, w);
        case 0x000bu: /* RTS */
            return sh2d_make(VS_SH2_FORM_RTS, w);
        case 0x001bu: /* SLEEP */
            return sh2d_make(VS_SH2_FORM_SLEEP, w);
        case 0x002bu: /* RTE */
            return sh2d_make(VS_SH2_FORM_RTE, w);
        default:
            break;
        }
        break;
    case 0x1000u:
        switch (w & 0xf000u) {
        case 0x1000u: /* MOV.L Rm,@(disp,Rn) */
            return sh2d_disp_u4(VS_SH2_FORM_MOV_L_RM_AT_DISP_RN, w);
        default:
            break;
        }
        break;
    case 0x2000u:
        switch (w & 0xf00fu) {
        case 0x2000u: /* MOV.B Rm,@Rn */
            return sh2d_make(VS_SH2_FORM_MOV_B_RM_AT_RN, w);
        case 0x2001u: /* MOV.W Rm,@Rn */
            return sh2d_make(VS_SH2_FORM_MOV_W_RM_AT_RN, w);
        case 0x2002u: /* MOV.L Rm,@Rn */
            return sh2d_make(VS_SH2_FORM_MOV_L_RM_AT_RN, w);
        case 0x2004u: /* MOV.B Rm,@-Rn */
            return sh2d_make(VS_SH2_FORM_MOV_B_RM_AT_DEC_RN, w);
        case 0x2005u: /* MOV.W Rm,@-Rn */
            return sh2d_make(VS_SH2_FORM_MOV_W_RM_AT_DEC_RN, w);
        case 0x2006u: /* MOV.L Rm,@-Rn */
            return sh2d_make(VS_SH2_FORM_MOV_L_RM_AT_DEC_RN, w);
        case 0x2007u: /* DIV0S Rm,Rn */
            return sh2d_make(VS_SH2_FORM_DIV0S_RM_RN, w);
        case 0x2008u: /* TST Rm,Rn */
            return sh2d_make(VS_SH2_FORM_TST_RM_RN, w);
        case 0x2009u: /* AND Rm,Rn */
            return sh2d_make(VS_SH2_FORM_AND_RM_RN, w);
        case 0x200au: /* XOR Rm,Rn */
            return sh2d_make(VS_SH2_FORM_XOR_RM_RN, w);
        case 0x200bu: /* OR Rm,Rn */
            return sh2d_make(VS_SH2_FORM_OR_RM_RN, w);
        case 0x200cu: /* CMP/STR Rm,Rn */
            return sh2d_make(VS_SH2_FORM_CMP_STR_RM_RN, w);
        case 0x200du: /* XTRCT Rm,Rn */
            return sh2d_make(VS_SH2_FORM_XTRCT_RM_RN, w);
        case 0x200eu: /* MULU.W Rm,Rn */
            return sh2d_make(VS_SH2_FORM_MULU_W_RM_RN, w);
        case 0x200fu: /* MULS.W Rm,Rn */
            return sh2d_make(VS_SH2_FORM_MULS_W_RM_RN, w);
        default:
            break;
        }
        break;
    case 0x3000u:
        switch (w & 0xf00fu) {
        case 0x3000u: /* CMP/EQ Rm,Rn */
            return sh2d_make(VS_SH2_FORM_CMP_EQ_RM_RN, w);
        case 0x3002u: /* CMP/HS Rm,Rn */
            return sh2d_make(VS_SH2_FORM_CMP_HS_RM_RN, w);
        case 0x3003u: /* CMP/GE Rm,Rn */
            return sh2d_make(VS_SH2_FORM_CMP_GE_RM_RN, w);
        case 0x3004u: /* DIV1 Rm,Rn */
            return sh2d_make(VS_SH2_FORM_DIV1_RM_RN, w);
        case 0x3005u: /* DMULU.L Rm,Rn */
            return sh2d_make(VS_SH2_FORM_DMULU_L_RM_RN, w);
        case 0x3006u: /* CMP/HI Rm,Rn */
            return sh2d_make(VS_SH2_FORM_CMP_HI_RM_RN, w);
        case 0x3007u: /* CMP/GT Rm,Rn */
            return sh2d_make(VS_SH2_FORM_CMP_GT_RM_RN, w);
        case 0x3008u: /* SUB Rm,Rn */
            return sh2d_make(VS_SH2_FORM_SUB_RM_RN, w);
        case 0x300au: /* SUBC Rm,Rn */
            return sh2d_make(VS_SH2_FORM_SUBC_RM_RN, w);
        case 0x300bu: /* SUBV Rm,Rn */
            return sh2d_make(VS_SH2_FORM_SUBV_RM_RN, w);
        case 0x300cu: /* ADD Rm,Rn */
            return sh2d_make(VS_SH2_FORM_ADD_RM_RN, w);
        case 0x300du: /* DMULS.L Rm,Rn */
            return sh2d_make(VS_SH2_FORM_DMULS_L_RM_RN, w);
        case 0x300eu: /* ADDC Rm,Rn */
            return sh2d_make(VS_SH2_FORM_ADDC_RM_RN, w);
        case 0x300fu: /* ADDV Rm,Rn */
            return sh2d_make(VS_SH2_FORM_ADDV_RM_RN, w);
        default:
            break;
        }
        break;
    case 0x4000u:
        switch (w & 0xf0ffu) {
        case 0x4000u: /* SHLL Rn */
            return sh2d_make(VS_SH2_FORM_SHLL_RN, w);
        case 0x4010u: /* DT Rn */
            return sh2d_make(VS_SH2_FORM_DT_RN, w);
        case 0x4020u: /* SHAL Rn */
            return sh2d_make(VS_SH2_FORM_SHAL_RN, w);
        case 0x4001u: /* SHLR Rn */
            return sh2d_make(VS_SH2_FORM_SHLR_RN, w);
        case 0x4011u: /* CMP/PZ Rn */
            return sh2d_make(VS_SH2_FORM_CMP_PZ_RN, w);
        case 0x4021u: /* SHAR Rn */
            return sh2d_make(VS_SH2_FORM_SHAR_RN, w);
        case 0x4002u: /* STS.L MACH,@-Rn */
            return sh2d_make(VS_SH2_FORM_STS_L_MACH_AT_DEC_RN, w);
        case 0x4012u: /* STS.L MACL,@-Rn */
            return sh2d_make(VS_SH2_FORM_STS_L_MACL_AT_DEC_RN, w);
        case 0x4022u: /* STS.L PR,@-Rn */
            return sh2d_make(VS_SH2_FORM_STS_L_PR_AT_DEC_RN, w);
        case 0x4003u: /* STC.L SR,@-Rn */
            return sh2d_make(VS_SH2_FORM_STC_L_SR_AT_DEC_RN, w);
        case 0x4013u: /* STC.L GBR,@-Rn */
            return sh2d_make(VS_SH2_FORM_STC_L_GBR_AT_DEC_RN, w);
        case 0x4023u: /* STC.L VBR,@-Rn */
            return sh2d_make(VS_SH2_FORM_STC_L_VBR_AT_DEC_RN, w);
        case 0x4004u: /* ROTL Rn */
            return sh2d_make(VS_SH2_FORM_ROTL_RN, w);
        case 0x4024u: /* ROTCL Rn */
            return sh2d_make(VS_SH2_FORM_ROTCL_RN, w);
        case 0x4005u: /* ROTR Rn */
            return sh2d_make(VS_SH2_FORM_ROTR_RN, w);
        case 0x4015u: /* CMP/PL Rn */
            return sh2d_make(VS_SH2_FORM_CMP_PL_RN, w);
        case 0x4025u: /* ROTCR Rn */
            return sh2d_make(VS_SH2_FORM_ROTCR_RN, w);
        case 0x4006u: /* LDS.L @Rm+,MACH */
            return sh2d_make(VS_SH2_FORM_LDS_L_AT_RM_INC_MACH, w);
        case 0x4016u: /* LDS.L @Rm+,MACL */
            return sh2d_make(VS_SH2_FORM_LDS_L_AT_RM_INC_MACL, w);
        case 0x4026u: /* LDS.L @Rm+,PR */
            return sh2d_make(VS_SH2_FORM_LDS_L_AT_RM_INC_PR, w);
        case 0x4007u: /* LDC.L @Rm+,SR */
            return sh2d_make(VS_SH2_FORM_LDC_L_AT_RM_INC_SR, w);
        case 0x4017u: /* LDC.L @Rm+,GBR */
            return sh2d_make(VS_SH2_FORM_LDC_L_AT_RM_INC_GBR, w);
        case 0x4027u: /* LDC.L @Rm+,VBR */
            return sh2d_make(VS_SH2_FORM_LDC_L_AT_RM_INC_VBR, w);
        case 0x4008u: /* SHLL2 Rn */
            return sh2d_make(VS_SH2_FORM_SHLL2_RN, w);
        case 0x4018u: /* SHLL8 Rn */
            return sh2d_make(VS_SH2_FORM_SHLL8_RN, w);
        case 0x4028u: /* SHLL16 Rn */
            return sh2d_make(VS_SH2_FORM_SHLL16_RN, w);
        case 0x4009u: /* SHLR2 Rn */
            return sh2d_make(VS_SH2_FORM_SHLR2_RN, w);
        case 0x4019u: /* SHLR8 Rn */
            return sh2d_make(VS_SH2_FORM_SHLR8_RN, w);
        case 0x4029u: /* SHLR16 Rn */
            return sh2d_make(VS_SH2_FORM_SHLR16_RN, w);
        case 0x400au: /* LDS Rm,MACH */
            return sh2d_make(VS_SH2_FORM_LDS_RM_MACH, w);
        case 0x401au: /* LDS Rm,MACL */
            return sh2d_make(VS_SH2_FORM_LDS_RM_MACL, w);
        case 0x402au: /* LDS Rm,PR */
            return sh2d_make(VS_SH2_FORM_LDS_RM_PR, w);
        case 0x400bu: /* JSR @Rm */
            return sh2d_make(VS_SH2_FORM_JSR_AT_RM, w);
        case 0x401bu: /* TAS.B @Rn */
            return sh2d_make(VS_SH2_FORM_TAS_B_AT_RN, w);
        case 0x402bu: /* JMP @Rm */
            return sh2d_make(VS_SH2_FORM_JMP_AT_RM, w);
        case 0x400eu: /* LDC Rm,SR */
            return sh2d_make(VS_SH2_FORM_LDC_RM_SR, w);
        case 0x401eu: /* LDC Rm,GBR */
            return sh2d_make(VS_SH2_FORM_LDC_RM_GBR, w);
        case 0x402eu: /* LDC Rm,VBR */
            return sh2d_make(VS_SH2_FORM_LDC_RM_VBR, w);
        default:
            break;
        }
        switch (w & 0xf00fu) {
        case 0x400fu: /* MAC.W @Rm+,@Rn+ */
            return sh2d_make(VS_SH2_FORM_MAC_W_AT_RM_INC_AT_RN_INC, w);
        default:
            break;
        }
        break;
    case 0x5000u:
        switch (w & 0xf000u) {
        case 0x5000u: /* MOV.L @(disp,Rm),Rn */
            return sh2d_disp_u4(VS_SH2_FORM_MOV_L_AT_DISP_RM_RN, w);
        default:
            break;
        }
        break;
    case 0x6000u:
        switch (w & 0xf00fu) {
        case 0x6000u: /* MOV.B @Rm,Rn */
            return sh2d_make(VS_SH2_FORM_MOV_B_AT_RM_RN, w);
        case 0x6001u: /* MOV.W @Rm,Rn */
            return sh2d_make(VS_SH2_FORM_MOV_W_AT_RM_RN, w);
        case 0x6002u: /* MOV.L @Rm,Rn */
            return sh2d_make(VS_SH2_FORM_MOV_L_AT_RM_RN, w);
        case 0x6003u: /* MOV Rm,Rn */
            return sh2d_make(VS_SH2_FORM_MOV_RM_RN, w);
        case 0x6004u: /* MOV.B @Rm+,Rn */
            return sh2d_make(VS_SH2_FORM_MOV_B_AT_RM_INC_RN, w);
        case 0x6005u: /* MOV.W @Rm+,Rn */
            return sh2d_make(VS_SH2_FORM_MOV_W_AT_RM_INC_RN, w);
        case 0x6006u: /* MOV.L @Rm+,Rn */
            return sh2d_make(VS_SH2_FORM_MOV_L_AT_RM_INC_RN, w);
        case 0x6007u: /* NOT Rm,Rn */
            return sh2d_make(VS_SH2_FORM_NOT_RM_RN, w);
        case 0x6008u: /* SWAP.B Rm,Rn */
            return sh2d_make(VS_SH2_FORM_SWAP_B_RM_RN, w);
        case 0x6009u: /* SWAP.W Rm,Rn */
            return sh2d_make(VS_SH2_FORM_SWAP_W_RM_RN, w);
        case 0x600au: /* NEGC Rm,Rn */
            return sh2d_make(VS_SH2_FORM_NEGC_RM_RN, w);
        case 0x600bu: /* NEG Rm,Rn */
            return sh2d_make(VS_SH2_FORM_NEG_RM_RN, w);
        case 0x600cu: /* EXTU.B Rm,Rn */
            return sh2d_make(VS_SH2_FORM_EXTU_B_RM_RN, w);
        case 0x600du: /* EXTU.W Rm,Rn */
            return sh2d_make(VS_SH2_FORM_EXTU_W_RM_RN, w);
        case 0x600eu: /* EXTS.B Rm,Rn */
            return sh2d_make(VS_SH2_FORM_EXTS_B_RM_RN, w);
        case 0x600fu: /* EXTS.W Rm,Rn */
            return sh2d_make(VS_SH2_FORM_EXTS_W_RM_RN, w);
        default:
            break;
        }
        break;
    case 0x7000u:
        switch (w & 0xf000u) {
        case 0x7000u: /* ADD #imm,Rn */
            return sh2d_imm_s8(VS_SH2_FORM_ADD_IMM_RN, w);
        default:
            break;
        }
        break;
    case 0x8000u:
        switch (w & 0xff00u) {
        case 0x8000u: /* MOV.B R0,@(disp,Rn) */
            return sh2d_disp_u4(VS_SH2_FORM_MOV_B_R0_AT_DISP_RN, w);
        case 0x8100u: /* MOV.W R0,@(disp,Rn) */
            return sh2d_disp_u4(VS_SH2_FORM_MOV_W_R0_AT_DISP_RN, w);
        case 0x8400u: /* MOV.B @(disp,Rm),R0 */
            return sh2d_disp_u4(VS_SH2_FORM_MOV_B_AT_DISP_RM_R0, w);
        case 0x8500u: /* MOV.W @(disp,Rm),R0 */
            return sh2d_disp_u4(VS_SH2_FORM_MOV_W_AT_DISP_RM_R0, w);
        case 0x8800u: /* CMP/EQ #imm,R0 */
            return sh2d_imm_s8(VS_SH2_FORM_CMP_EQ_IMM_R0, w);
        case 0x8900u: /* BT label */
            return sh2d_disp_s8(VS_SH2_FORM_BT_DISP, w);
        case 0x8b00u: /* BF label */
            return sh2d_disp_s8(VS_SH2_FORM_BF_DISP, w);
        case 0x8d00u: /* BT/S label */
            return sh2d_disp_s8(VS_SH2_FORM_BT_S_DISP, w);
        case 0x8f00u: /* BF/S label */
            return sh2d_disp_s8(VS_SH2_FORM_BF_S_DISP, w);
        default:
            break;
        }
        break;
    case 0x9000u:
        switch (w & 0xf000u) {
        case 0x9000u: /* MOV.W @(disp,PC),Rn */
            return sh2d_disp_u8(VS_SH2_FORM_MOV_W_AT_DISP_PC_RN, w);
        default:
            break;
        }
        break;
    case 0xa000u:
        switch (w & 0xf000u) {
        case 0xa000u: /* BRA label */
            return sh2d_disp_s12(VS_SH2_FORM_BRA_DISP, w);
        default:
            break;
        }
        break;
    case 0xb000u:
        switch (w & 0xf000u) {
        case 0xb000u: /* BSR label */
            return sh2d_disp_s12(VS_SH2_FORM_BSR_DISP, w);
        default:
            break;
        }
        break;
    case 0xc000u:
        switch (w & 0xff00u) {
        case 0xc000u: /* MOV.B R0,@(disp,GBR) */
            return sh2d_disp_u8(VS_SH2_FORM_MOV_B_R0_AT_DISP_GBR, w);
        case 0xc100u: /* MOV.W R0,@(disp,GBR) */
            return sh2d_disp_u8(VS_SH2_FORM_MOV_W_R0_AT_DISP_GBR, w);
        case 0xc200u: /* MOV.L R0,@(disp,GBR) */
            return sh2d_disp_u8(VS_SH2_FORM_MOV_L_R0_AT_DISP_GBR, w);
        case 0xc300u: /* TRAPA #imm */
            return sh2d_imm_u8(VS_SH2_FORM_TRAPA_IMM, w);
        case 0xc400u: /* MOV.B @(disp,GBR),R0 */
            return sh2d_disp_u8(VS_SH2_FORM_MOV_B_AT_DISP_GBR_R0, w);
        case 0xc500u: /* MOV.W @(disp,GBR),R0 */
            return sh2d_disp_u8(VS_SH2_FORM_MOV_W_AT_DISP_GBR_R0, w);
        case 0xc600u: /* MOV.L @(disp,GBR),R0 */
            return sh2d_disp_u8(VS_SH2_FORM_MOV_L_AT_DISP_GBR_R0, w);
        case 0xc700u: /* MOVA @(disp,PC),R0 */
            return sh2d_disp_u8(VS_SH2_FORM_MOVA_AT_DISP_PC_R0, w);
        case 0xc800u: /* TST #imm,R0 */
            return sh2d_imm_u8(VS_SH2_FORM_TST_IMM_R0, w);
        case 0xc900u: /* AND #imm,R0 */
            return sh2d_imm_u8(VS_SH2_FORM_AND_IMM_R0, w);
        case 0xca00u: /* XOR #imm,R0 */
            return sh2d_imm_u8(VS_SH2_FORM_XOR_IMM_R0, w);
        case 0xcb00u: /* OR #imm,R0 */
            return sh2d_imm_u8(VS_SH2_FORM_OR_IMM_R0, w);
        case 0xcc00u: /* TST.B #imm,@(R0,GBR) */
            return sh2d_imm_u8(VS_SH2_FORM_TST_B_IMM_AT_R0_GBR, w);
        case 0xcd00u: /* AND.B #imm,@(R0,GBR) */
            return sh2d_imm_u8(VS_SH2_FORM_AND_B_IMM_AT_R0_GBR, w);
        case 0xce00u: /* XOR.B #imm,@(R0,GBR) */
            return sh2d_imm_u8(VS_SH2_FORM_XOR_B_IMM_AT_R0_GBR, w);
        case 0xcf00u: /* OR.B #imm,@(R0,GBR) */
            return sh2d_imm_u8(VS_SH2_FORM_OR_B_IMM_AT_R0_GBR, w);
        default:
            break;
        }
        break;
    case 0xd000u:
        switch (w & 0xf000u) {
        case 0xd000u: /* MOV.L @(disp,PC),Rn */
            return sh2d_disp_u8(VS_SH2_FORM_MOV_L_AT_DISP_PC_RN, w);
        default:
            break;
        }
        break;
    case 0xe000u:
        switch (w & 0xf000u) {
        case 0xe000u: /* MOV #imm,Rn */
            return sh2d_imm_s8(VS_SH2_FORM_MOV_IMM_RN, w);
        default:
            break;
        }
        break;
    default:
        break;
    }
    return sh2d_make(VS_SH2_FORM_INVALID, w);
}
