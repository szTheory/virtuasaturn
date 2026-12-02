"""SH-2 form table for the decoder oracle, written from the SH-1/SH-2 Software Manual.

FORMS maps a decoder form name to (mnemonic, operand template). The table is data
only: this module has no imports and is never derived from tool output.

Placeholders in a template, filled by the oracle from the decoder's fields:
  {n} {m}      register numbers (n is bits 11-8, m is bits 7-4)
  {imm}        the immediate, signed or unsigned as the decoder defines it
  {d1} {d2} {d4}  the raw displacement scaled by 1, 2 or 4 (operand size)
  {tb}         branch target: address + 4 + 2 * disp (BRA, BSR, BT, BF, BT/S, BF/S)
  {tw}         MOV.W @(disp,PC) source: address + 4 + 2 * disp
  {tl}         MOV.L @(disp,PC) and MOVA source: ((address + 4) & ~3) + 4 * disp
An empty template means the form has no operands.
"""

FORMS = {
    "NOP": ("nop", ""),
    "MOV_IMM_RN": ("mov", "#{imm},r{n}"),
    "ADD_IMM_RN": ("add", "#{imm},r{n}"),
    "BRA_DISP": ("bra", "{tb}"),
    "MOV_L_AT_DISP_PC_RN": ("mov.l", "{tl},r{n}"),
}
