# Phase 3 SCU / ISA primary-source research

Independent typed researcher findings were returned as compact text after a bounded handoff; orchestrator persisted them and checked the new PC-relative semantics directly against the official Renesas manual.

## Legal narrow route
- Sega SCU User's Manual ST-97-R5-072694 §2.1 pp17–18 describes direct transfer from programmed source to destination for a byte count: https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf
- Sega Developer FAQ explicitly includes WORKRAM-H to VDP1 as an SCU-DMA route: https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/prog/p07_10.htm
- Sega Technical Bulletins prohibit SCU-DMA writes to A-bus, reads from VDP2 and WorkRAM-L use; choose WorkRAM-H to VDP1 VRAM instead of generalizing arbitrary bus copies: https://forum.jo-engine.org/upload/files/SEGA/ST-TECH-1-41.pdf (latest-specification bulletin pp582–597 in collected PDF).
- VDP1 manual §2.1 p18 gives VRAM relative0–0x7ffff, base0x05c00000, and CPU byte/word access: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p02_10.htm
- SCU manual p16 describes longword-normal transfer shape and byte handling at unaligned starts/ends. Select a stricter diagnostic subset: aligned source/destination/count, one four-byte transfer (or another explicitly bounded aligned count). Refuse unsupported shapes; do not adopt the earlier provisional two-byte suggestion as the chosen profile.

## Applied recommendation / independent expectation
Stage a typed host configuration containing only source/destination/count/timestamp. At the chosen scheduler boundary read the actual guest-produced WorkRAM-H bytes and copy them into a bounded VDP1-VRAM window. Guest word reads then store the sign-extended observations in shared result RAM. Independent expectation follows from actual original producer bytes, documented copying and SH2 word-load sign extension; never stage an expected output as transfer data. Producer store must precede transfer and consumer readback must follow it; static same-time priority alone is not that proof.

## New ISA: important PC convention
Official Renesas SH-1/SH-2/SH-DSP Software Manual Rev5 (REJ09B0171-0500O): https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696
- §6.1.33 pp196–201 covers register-indirect MOV.W; encoding `0110 nnnn mmmm 0001` (0x6nm1), aligned16-bit load sign-extended to32 bits.
- §6.1.34 pp202–204 covers PC-relative MOV.L; encoding `1101 nnnn dddddddd` (0xDndd). The description explicitly defines its PC as the second instruction after the current instruction, then aligns low2 bits down. In this interpreter, where stored PC is the current instruction address A, effective address is `((A + 4) & ~3) + 4*disp8` with checked memory validation. Do not copy the manual pseudocode's bare PC expression without its architectural PC convention.
- The independent researcher's compact return omitted this pipeline-PC convention and used inconsistent subsection numbers. The orchestrator's official-manual check corrects those details here before planning. No branch-delay-slot behavior is admitted by this straight-line subset.

## Alternatives / adversarial pass
Actual SCU MMIO would require additional register/start-mode and bus access semantics without adding necessary acceptance coverage. Interrupt approach additionally needs source-correct SLEEP PC/exception/wake handling; Phase2 explicitly leaves that unqualified. Prefer the narrower real transfer behavior. Synthetic timestamp ordering, CPU fairness and atomic diagnostic DMA completion are model rules, never measured Saturn arbitration/cache/bus timing. A small VRAM memory window is not rendering; unsupported dimensions remain explicit. No copyrighted fixture/binary or SDK code was copied.
