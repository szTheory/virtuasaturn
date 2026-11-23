# Candidate route: Machine fidelity (SH-2 depth, interrupts, SCU, timing model)

**Researched:** 2026-11-23 | **Confidence:** MEDIUM (scope/oracles/sequence); LOW on cost and on SH7604-specific interrupt details (manual located, not read).
**Labels:** **[S]** primary-source fact (cited, not reproduced) | **[O]** project observation (files read; nothing built/run) | **[I]** inference/recommendation | **[U]** unknown.
Method note: web/PDF reads only; the provider-cache seam was skipped to honour the one-file write limit.

## 0. Baseline this route starts from
- **[O]** `step_cpu` (src/core.c) decodes ~25 opcode forms: MOV imm/reg, MOV.B/W/L via `@Rn` only, `MOV.W/L @(disp,PC)`, ADD, CMP/EQ, CMP/GE, `TST #imm,R0`, BT/BF, BRA, BSR, JSR, RTS, SLEEP, NOP. BT/S, BF/S, JMP, BRAF, BSRF, RTE are explicitly refused. No SR beyond T, no GBR/VBR/MAC, no `@-Rn/@Rm+`, no logic/shift/mul/div, no exceptions. One if/else chain, gated by profile flags, in a 1606-line file.
- **[S]** SH7600 adds nine instructions to the SH7000 base (BF/S, BRAF, BSRF, BT/S, DMULS.L, DMULU.L, DT, MAC.L, MUL.L) and MAC.W "works differently on different LSIs" (Hitachi SH7000/7600 Programming Manual, Table 3). Total mnemonic count **[U]**; ~25 of roughly 70-80 forms is a rough fraction **[I]**.
- **[O]** Time is `diagnostic_ticks`, +1 per attempted dispatch. Profile 3 frames every 1024 attempts; profile 4 frames per charged composition; SMPC completes next tick. SLEEP is terminal (`VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT`, no wake). `interrupts_available` and `hardware_timing_qualified` already ship as 0. docs/qualification.md says SLEEP PC semantics "must be revisited" before any interrupt-resume claim.
- **[O]** SCU exists only as a host-scheduled 4-byte WorkRAM-H to VDP1 VRAM copy in profile 2 (`vs_instance_schedule_scu_transfer`); no guest-visible SCU registers, IMS/IST or DMA. The host (appkit_host.m ~266-282) runs up to 65536 ticks per 1/60 s callback in 4096-tick chunks and treats any non-budget stop as a failure.

## 1. Smallest credible slice (ranked)
| Rank | Sub-area | Why |
|---|---|---|
| 1 | Instruction-set completeness (user-mode integer ISA first) | Cheapest strong oracle (below), no cross-device ambiguity, prerequisite for everything else. Interrupt handlers already need `@-Rn/@Rm+`, LDC/STC SR/VBR, RTE, AND/OR. **[I]** |
| 2 | Interrupts/exceptions: SH-2 entry/RTE/SR.I mask plus a minimal SCU controller (IMS/IST) with VBlank-IN/OUT, HBlank-IN, Timer 0 | Biggest functional unlock (VBlank-paced software, SLEEP wake). Vectors/levels are literal source tables. Needs a minimal timeline, so it drags in the thin part of rank 3. **[I]** |
| 3 | Timing model | Only the part rank 2 needs: SH-2 clock states, a line/frame event timeline. It has no hardware oracle, so claim "documented model", never accuracy. **[I]** |
| 4 | SCU DMA | Last: guest-programmed DMA brings bus ownership/arbitration, which the sources describe qualitatively only. Droppable. **[I]** |

**Slice = ranks 1+2 plus the minimal timeline, in a NEW additive profile 5.** Profiles 1-4 and the v1.1/v1.2 fixtures stay byte-identical (the v1.2 rule: profile identity is a capability boundary). Not recommended first: the timing model (unfalsifiable, no observable guest effect without interrupts) or DMA (arbitration unknowns). **[I]**
Deferred with typed refusal (not exceptions): MAC.W/MAC.L/DMUL* (LSI-dependent accumulator edge cases), DIV0S/DIV0U/DIV1, TAS.B, on-chip DIVU/FRT/WDT/SCI/DMAC/BSC registers, cache control. An emulator-unsupported opcode must stay a typed refusal, never a guest-visible illegal-instruction exception. **[I]**

## 2. Requirement-sized outcomes, independent oracles, phases
| ID | Outcome | Independent oracle (no hardware, no protected assets) |
|---|---|---|
| FISA-01 | For all 65,536 words the core's class (implemented / refused-deferred / illegal) matches the pinned GNU `objdump -m sh2` valid/invalid decision and mnemonic; the deferred set is listed and shrinks. | Pinned offline binutils 2.47 already in the repo toolchain **[O]**; independent of the core. Caveat: arch-flag leakage must be checked **[U]**. |
| FISA-02 | Each implemented mnemonic has literal vectors (sign extension, T/carry/overflow, PC-relative alignment, delay slots) run through public load/advance/read from original GNU-assembled guests. | Expected values hand-derived from the software manual's operation sections (Renesas Rev 5.00, already cited **[O]**). Optional weaker cross-checks: a second-reading Python model; GDB `sim/sh` for arithmetic/logic only. Its RTE uses SSR/SPC (SH-3-style) and it models no async interrupts, so it is unusable for exceptions **[S: gencode.c]**. |
| FINT-01 | Guest-set VBR/SR; TRAPA/illegal/address-error entry stacks PC/SR on R15; RTE resumes the exact PC; SR.I blocks or admits by level; no acceptance between a delayed branch and its slot. | SH7604 hardware manual (ADE-602-085C) **[U: not read; must be read first]**; handler guest writes literal markers. |
| FINT-02 | SCU IMS/IST: per-source vector/level, priority between simultaneous sources, masked sources stay pending, guest clear/ack. | **[S]** SCU Manual ST-97-R5-072694 §2.2 Table 2.1 p.27 (V-Blank-IN vector 0x40 level F ... Timer 0 0x43 level C ... Level-0 DMA End 0x4B level 5, DMA-illegal 0x4C level 3) and Timer-0 rule p.30 (cleared at V-Blank-OUT, counted at H-Blank-IN, fires on compare match). |
| FINT-03 | SLEEP waits and wakes on an admitted interrupt; the stop reason becomes resumable; host/API contract updated. | Guest-visible ordering markers; negative control with the interrupt masked. |
| FTIME-01 | Time unit = SH-2 clock state; per-instruction contention-free states and one flat declared wait policy; VBlank/HBlank/Timer events at constant cycle positions; chunk-partition invariance; documented tie-order table. | **[S]** clocks 26.8741/28.6364 MHz (NTSC 320/352), 26.6877/28.4377 (PAL) in the Overview Manual §3.1; instruction states in the Programming Manual §8.3 (not read in detail **[U]**); fixture traces summed by hand. TVSTAT V/H-blank bits 3/2 and H/V counters per the VDP2 manual **[S]**. |
| FTIME-02 | Profile info reports an SH-2-state time policy, `hardware_timing_qualified=0` and a not-modelled list (cache, bus contention, multiplier interlocks, refresh, dual-CPU contention). | Header/doc contract test; wrong-claim negative control. |
| FSCU-01 (optional) | Guest-programmed direct-mode level-0 DMA (software start, VBlank-IN start factor), bounded per-unit stepping, DMA-End IRQ, DMA-illegal on bad setup. | **[S]** SCU Manual Table 3.4 p.46 (start factors), D0MD at 0x25FE0014; destination bytes + IST bits are the observable. Register chapter 3 **[U: read fully in phase research]**. |
| FQUAL-01/02 | Profiles 1-4 digests/vectors unchanged; profile 5 passes through the installed consumer; negative controls fail sensitively (wrong vector, inverted mask, RTE to wrong PC, off-by-one state count, missing wake). | Existing relocated-consumer machinery and 21 required checks **[O]**. |

**Phases (plausible):** 15 Profile-5 seam + ISA closure (table-driven decoder; decode sweep; regression of profiles 1-4) | 16 Exceptions, RTE, SCU interrupt controller, state timeline, SLEEP wake | 17 SCU direct DMA (droppable) | 18 Original interrupt-driven VBlank-paced guest, host stop-reason adaptation, installed/background qualification. Three-phase variant: drop 17. **[I]**

## 3. Prerequisites, unknowns, unlocks
- **Prerequisites [I]:** new profile id plus a time/interrupt info struct; per-call tick cap raised for profile 5 (at one state per tick, 4096 is about 2.4 scanlines; a frame needs ~110 calls); host must treat WAITING as normal; decoder refactor/split of core.c under profile 1-4 regression; GNU `as` only (no C compiler needed; GCC-compiled guests are a later option).
- **Unknowns [U]:** SH7604 vector table, exception stacking, external-vector fetch from the SCU, interrupt-vs-delay-slot rule; NTSC-320 line/field totals (26.8741 MHz / 59.82 Hz / 263 lines is about 1708 clocks per line, my arithmetic **[I]**, verify against the VDP2 timing tables); SCU DMA arbitration cycle rules; SMPC interrupt timing (vector 0x47 level 8 **[S]**); whether `sim/sh` is buildable offline (binutils tarballs likely omit sim **[I]**).
- **Unlocks [I]:** *Audio*: an integer SH-2 clock timeline is what SCSP sample cadence and the Sound-Request IRQ (0x46 level 9 **[S]**) need. *Normal boot*: no change to the firmware/rights wall; it does make an original IPL-like init guest (interrupts, DMA, VBlank wait) possible, and the real IPL would still need CD Block, full SMPC and on-chip peripherals. *Retail compat*: necessary, nowhere near sufficient.

## 4. Rights, dependency, cost risks
- **Rights:** SCU PDF carries a "SEGA Confidential" notice **[O]**; this is the known notice under AUTONOMY.md, so no new acknowledgement. Cite sections and use facts (vector numbers, register names); reproduce no tables or text. Hitachi/Renesas manuals are cited only. Guests stay original and GNU-assembled. No open SH-2 conformance suite found: SingleStepTests has only `sh4` (MIT, generated from an emulator interpreter, wrong CPU) **[S]**; any third-party test binary is rights-bearing and needs audit. GDB sim is GPLv3: tool use only, never copied; MAME/Mednafen: cross-check only, no code.
- **Dependencies:** no new runtime dependency. Optional dev-time sim build is a second pinned toolchain artifact; default skip unless it builds offline cheaply.
- **Cost/risk [I] (relative):** ISA Medium, interrupts Medium-high, timeline Medium, DMA Medium-high. Largest costs are the decoder/core.c refactor, API/host contract change, and qualification-doc churn (AUTONOMY efficiency lesson: batch settled edits). Main hazards are overclaiming timing from a model, regressing profiles 1-4, and SH-1/SH-2 semantic divergence (MAC.W above). No hardware use is needed or allowed.

## 5. Strongest argument against choosing this now
User-visible value is near zero: every guest is project-authored and behaves as it does today, and the owner would see no new picture, sound or input. ROUTES.md already named this risk ("infrastructure without new playable workload") **[O]**. Accuracy cannot be checked without hardware, which is out of bounds, so the credibility ceiling is "documented model". The rights wall blocks the real payoff (firmware/retail software). Audio is the glaring user-visible gap and is testable with a rights-cleared guest. The project's own research said to deepen timing "where a test or title exposes a mismatch", not speculatively **[O]**. Mitigation: take a thin slice (ranks 1-2 only, ending in an interrupt-driven original game) so fidelity lands with a visible workload, and note that audio will need interrupts anyway **[I]**.

## 6. Confidence and ratings (1-5)
| Dimension | Rating | Note |
|---|---|---|
| User value | 2 | Foundational; no new visible behavior. 3 if it ends in an interrupt-driven playable guest. |
| Verifiability | 3 | ISA 5 (exhaustive decode sweep plus manual literals); interrupts 3 (source tables, same-team handlers); timing 2 (no oracle); DMA 2. |
| Risk (5 = highest) | 4 | Core refactor, API/host contract change, regression surface, timing overclaim. |
| Fit with architecture | 3 | Matches the evidence-first, profile-additive model and the existing stop-reason/flag hooks; decoder and tick-equals-dispatch coupling are poor fits. |

Overall: viable as a foundation milestone; rank below audio on user value unless the owner values interrupt-driven homebrew-class guests.

## Sources
- SCU User's Manual ST-97-R5-072694, Table 2.1 p.27, p.29-30, Table 3.4 p.46: https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf
- Sega Saturn Overview Manual §3.1/§3.2: https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_10.htm, https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_20.htm
- Hitachi SH7000/SH7600 Programming Manual (1994; Table 3, §4.1.2, §8.3): https://ftp.mirrorservice.org/sites/www.bitsavers.org/components/hitachi/superH/SH7000_7600_Series_Super_H_RISC_Engine_Programming_Manual_1994.pdf
- SH7604 Hardware Manual ADE-602-085C (located, unread): https://chipfind.net/datasheet/html/hitachi/sh7604.html
- VDP2 manual TVSTAT: https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p15_30.htm
- GDB sim/sh generator: https://gnu.googlesource.com/binutils-gdb/+/refs/heads/master/sim/sh/gencode.c
- SingleStepTests org: https://github.com/SingleStepTests
