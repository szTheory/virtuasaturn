#include "sh2_decode.h"

/* Tracer decoder: only NOP, MOV #imm,Rn, ADD #imm,Rn, BRA and MOV.L @(disp,PC),Rn. */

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
    return (int32_t)((value ^ sign_bit) - sign_bit);
}

static vs_sh2_insn sh2d_imm_s8(vs_sh2_form form, uint16_t w) {
    vs_sh2_insn insn = sh2d_make(form, w);
    insn.imm = sh2d_sext((uint32_t)(w & 0xffu), 0x80u);
    return insn;
}

static vs_sh2_insn sh2d_disp_u8(vs_sh2_form form, uint16_t w) {
    vs_sh2_insn insn = sh2d_make(form, w);
    insn.disp = (int32_t)(w & 0xffu);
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
        if (w == 0x0009u) {
            return sh2d_make(VS_SH2_FORM_NOP, w);
        }
        break;
    case 0x7000u:
        return sh2d_imm_s8(VS_SH2_FORM_ADD_IMM_RN, w);
    case 0xa000u:
        return sh2d_disp_s12(VS_SH2_FORM_BRA_DISP, w);
    case 0xd000u:
        return sh2d_disp_u8(VS_SH2_FORM_MOV_L_AT_DISP_PC_RN, w);
    case 0xe000u:
        return sh2d_imm_s8(VS_SH2_FORM_MOV_IMM_RN, w);
    default:
        break;
    }
    return sh2d_make(VS_SH2_FORM_INVALID, w);
}
