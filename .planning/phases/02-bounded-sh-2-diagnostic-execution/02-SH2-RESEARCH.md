# Phase 2 ISA research

**Evidence:** Independent typed researcher inspected Renesas primary manual; compact terminal findings persisted by orchestrator after a bounded formatting handoff. No implementation-derived expected values.

Source: https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual
SH-1/SH-2/SH-DSP Software Manual, sections 6.1.2 p131 (ADD), 6.1.33 p196 (MOV), 6.1.34 p202 (MOV.L), 6.1.44 p221 (NOP), 6.1.61 p244 (SLEEP); section 3.2 big-endian memory layout.

| Instruction | Word |
|---|---|
| MOV #127,R1 | E17F |
| MOV R1,R5 | 6513 |
| ADD #1,R1 | 7101 |
| MOV #-1,R2 | E2FF |
| ADD #1,R2 | 7201 |
| MOV #64,R3 | E340 |
| MOV.L R1,@R3 | 2312 |
| MOV.L @R3,R4 | 6432 |
| NOP | 0009 |
| SLEEP | 001B |

Big-endian word bytes; zero initial state gives R1=0x80, R2=0, R3=0x40, R4=0x80, R5=0x7f and bytes 00 00 00 80 at 0x40. MOV and ADD immediate sign-extend their 8-bit operands; ADD wraps at 32 bits. MOV copies registers, MOV.L transfers a longword. NOP preserves data. SLEEP waits for an interrupt rather than halting. The no-interrupt Phase2 profile returns waiting-for-interrupt.

Recommendation: original tiny Python standard-library encoder; record source identity/recipe, tool versions, generated length/digest, profile and rights origin. Neither digest nor pending project license establishes public redistribution rights. Alternative cross assembler adds unneeded toolchain ownership. Alternative invented halt opcode or unknown-as-NOP would falsely report SH2 semantics.

Time recommendation: one synthetic instruction-dispatch tick per attempted instruction including SLEEP/fault. It bounds model work, not SH2 or Saturn cycles. Future same-time ordering is deterministic model policy, never hardware arbitration evidence. Hardware waits/cache/cycles and real dualCPU/SCU visibility are unqualified.

Adversarial findings: guest register results are invisible through memory-only public read unless fixture stores them. Extend original source to store sign-extension/wrap/copy/reload observations in distinct result words, with independent arithmetic expectations. Memory bounds/alignment/fault atomicity must be explicit; unsupported opcodes fail visibly. No hardware or fixture assets are needed.
