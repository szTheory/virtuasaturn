# Narrow Guest Bit-test Source Gate

The original game may need only `TST #imm,R0` beyond the existing admitted
forms. Renesas *SH-1/SH-2/SH-DSP Software Manual*, Rev. 5.00,
[§6.1.70, printed pp.264–265](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual),
identifies encoding `0xC800 | imm8`: test R0 against the zero-extended 8-bit
immediate, set T when the intersection is zero and clear T otherwise; preserve
R0. [§4.2, printed p.31](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual)
independently states immediate zero extension. These are source facts, not
observed emulator behavior.

Admit this one generic form only if the actual original guest needs it. Check
literal encodings, zero/nonzero outcomes, high-bit masks and R0 preservation
through public guest stores/branches. Keep instruction time synthetic and
profiles 1/2 unchanged. No manual code/example or runtime is copied; no broader
ISA expansion follows from this gate.
