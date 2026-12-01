# v1.4 scope: interrupts and a guest-observable timing model

**Researched:** 2026-12-01 | **Confidence:** MEDIUM-HIGH (source rules), LOW (cost, run time). Nothing built, run or committed; parallel v1.4 reports not read.
**Labels:** [S] source fact (S-numbers below) | [O] repo observation | [I] inference/recommendation | [U] unknown. Not hardware-verified.

## Verdict
- [I] **Yes, and cycle timing is not needed first.** Add a free-running synthetic raster timeline in the existing tick unit, four SCU sources (VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0), SH-2 acceptance and SLEEP wake, in additive **profile 6**.
- [I] It can **share one milestone** with instruction completion, strictly after it (phases 19-22). Split into two if completion alone needs more than two phases.
- [I] Claim "source-ordered interrupt model on synthetic time". Never claim durations, latency, frame rate or hardware accuracy.

| Rating (1-5) | Score | Why [I] |
|---|---|---|
| User value | 2 | Foundation; 3 only if the demo is playable in the host |
| Verifiability | 4 | Acceptance, vectors, levels, Timer 0 positions have literal sources; durations would be 1 and are not claimed |
| Risk (5 highest) | 3 (4 bundled with ISA) | One central SCU rule is inferred; core, host and budget changes |
| Project fit | 4 | Additive profile, typed refusals; the tick loop already advances while the CPU sleeps |

## Why no cycle model first
- [S] Instruction state counts are minimums (S1 §2). IRL response is 10 + three memory-access terms, minimum 13 states (S1 §5.5). [U] No source reached gives a checkable Saturn-wide wait/contention model, and no hardware is allowed.
- [I] Acceptance points, mask, vector, priority and wake do not depend on durations. A state-count model would change how much code fits per line, add budget-straddling cases to partitioning, and have no falsifier. Keep one CPU "step cost" point (always 1) as the later seam; build nothing more.

## Source rules to implement
- [S] Accept only if level > SR I3-I0; detected at the next instruction decode; push SR, then PC (PC at SP, SR at SP+4); I3-I0 := level; vector at VBR + 4*n; entry jump is not delayed (S1 §4.4, §5.4).
- [S] No interrupt between a delayed branch (JMP, JSR, BRA, BSR, RTS, RTE, BF/S, BT/S, BSRF, BRAF) and its slot, nor right after LDC, LDC.L, STC, STC.L, LDS, LDS.L, STS, STS.L (S1 §4.6). [U] Not-taken BT/S and BF/S: read literally as protected; confirm at phase research.
- [S] Sleep ends on an interrupt only if it is acceptable (S1 §14.3.2); saved PC is the instruction after the one executed (S1 Table 4.11). [I] So the core's PC advance on SLEEP [O core.c:1592, 1605] is usable, closing the caveat at docs/qualification.md:227-228.
- [S] Reset sets SR mask 15 and VBR 0 (S1 §4.1.2); IRL vectors default to auto (ICR.VECMD=0), external mode supplies them off-chip (S1 §5.2.3, §5.3.8).
- [S] SCU vector/level: VBlank-IN 40h/15, VBlank-OUT 41h/14, HBlank-IN 42h/13, Timer 0 43h/12 (S3 §2.2 p.27). IMS 25FE00A0h write-only, reset 0000BFFFh, 1 = masked (p.57). IST 25FE00A4h, reset 0, 1 = occurred (p.58-60).
- [S] Timer 0: cleared at VBlank-OUT, counts HBlank-IN, fires on equality with T0C, 25FE0090h (S3 p.30, p.55); enable is T1MD bit 0, 25FE0098h (p.56).
- [S] Final precautions: SCU registers via cache-through addresses (No.05); **IST writes prohibited** (No.07), superseding the manual's write-0-clear; NTSC 263/224-line Timer 0 table: 0 = VBlank-OUT timing, 1 and 2 = HBlank before effective line 1 and 2, 224 = before the last, 225 = just after the screen, 263 = HBlank before the line preceding the screen, 264+ never (S4 No.30).
- [S] TVSTAT (VDP2 offset 004h): VBLANK bit 3, HBLANK bit 2, ODD bit 1 (1 when non-interlaced), PAL bit 0 (S5 p.21-22). Not readable today [O core.c:943-947].
- [S] SMPC commands are prohibited for 300 us after VBlank-IN; INTBACK peripheral collection begins at VBlank-OUT (S6 p.16-17). Slave-CPU blank interrupts bypass the SCU and are level signals (S7).
- **[U] Central gap:** no source reached says the SCU clears an IST bit or drops its request when the CPU takes the interrupt. S1 §5.6 only permits an external source to clear on vector fetch. With IST writes prohibited, [I] model "clear that bit on acceptance"; otherwise a handler re-enters forever. Policy, not fact.

## Interaction with today's time
- [O] One tick per attempted dispatch; sleeping CPUs consume ticks only while devices or input are pending (core.c:1618-1712). Profile 3 publishes every 1024 (core.c:15, 1700); profile 4/5 composition costs 71,680 ticks (core.h:34); audio is one frame per 512 (scsp.c:214-219); SMPC completes next tick (core.c:1021).
- [O] The graphics game's action-to-publication bound is 151,552 ticks (docs/original-graphics-game.md:64-70).
- [I] Recommended constants: 263 lines, 224 effective [S S4]; **1024 ticks per line** (policy, deliberately not a clock count); HBlank-IN at line tick 768; VBlank-IN at start of line 224; VBlank-OUT at start of line 262; load = tick 0 at that VBlank-OUT. Frame = 269,312 ticks. This makes the S4 counts 1..263 fit exactly. A short frame (e.g. 1024 ticks) cannot hold the 71,680-tick composition.
- [I] **No audio in profile 6** (profile 4 lineage). At 512 ticks/frame this raster yields 526 samples per video frame, versus about 737 at nominal 44.1 kHz and 59.8 Hz. Coherent cadence needs its own decision.
- [I] Per-tick order: input; SMPC completion; raster events set IST and Timer 0; CPU slot (accept one interrupt, else dispatch, else sleep); graphics unit; tick++. Graphics stays guest-triggered and is not VBlank-synchronous.

## Behaviours to label model policy [I]
1. Tick is a step, not a state; acceptance costs one tick and zero instructions; wake latency is zero further ticks.
2. All raster constants and phase; raster runs regardless of TVMD display bit ([U] hardware behaviour).
3. IST clear on acceptance; masked events stay set and deliver on unmask; IMS writes act at the next boundary (no write buffer).
4. Boot state: SR mask 15, VBR 0, external-vector mode preset (stands in for firmware setup); ICR itself not modelled.
5. TENB=0 stops Timer 0; behaviour on mid-frame T0C/TENB changes is chosen, not sourced.
6. Unimplemented sources never set IST, and unmasking them is a typed fault. SMPC issue windows are not enforced; no SMPC interrupt.
7. Failed entry or RTE access (VBR 0 unmapped, bad R15) is a typed sticky fault with no partial commit, not a guest address error.
8. Sleep is terminal (`WAITING_FOR_INTERRUPT`) only when no source that can occur is both unmasked and above SR's mask.

## Determinism, partitions, public API, host
- [I] Raster phase is a pure function of ticks since load. Persist IST, IMS, T0C, counter, SR, VBR, delay and inhibit flags in the instance; decide everything inside the tick loop. Compare schedules 1/17/211/997/4096 with cuts at event ticks, branch/slot, post-LDC, entry, sleep and RTE. Defer idle fast-forward.
- [I] Additive only: profile id 6; new `vs_raster_profile_get` (constants, policy, not-modelled mask) and an interrupt work query (raised and accepted per source, sleep ticks, line); existing `interrupts_available`=1, `hardware_timing_qualified`=0 [O core.h:171]. No new status or stop reason; 4096 cap stays; consumed_instructions excludes sleep and entry ticks.
- [O] The host runs 65,536 ticks per 1/60 s and fails on any non-budget stop (appkit_host.m:538, 553). [I] A wakeable sleep returns budget-exhausted, so the stop check holds. Unchanged pacing gives about 14.6 guest fps; profile 6 needs one frame of ticks per callback, a profile name, frame-check admission (appkit_host.m:575-577) and its own labels. [U] Interpreter throughput at that rate.
- [I] Preserve profiles 1-5: gate every new opcode, SCU window, TVSTAT read and wake path on profile 6; old profiles keep fault kinds, sticky SLEEP, fixtures and digests. Put SCU/raster in a new translation unit.

## Dependencies on the instruction-set / synchronous-exception work
Required: (D1) full SR and VBR with reset values; (D2) LDC/STC and LDC.L/STC.L for SR and VBR, LDS.L/STS.L PR (MACH/MACL if handlers touch them); (D3) `MOV.L Rm,@-Rn`, `MOV.L @Rm+,Rn`, AND/OR; (D4) RTE with slot; (D5) BT/S, BF/S, JMP, BRAF, BSRF; (D6) one shared entry primitive (push SR, push PC, fetch VBR+4n), owner named; (D7) a decoder attribute marking interrupt-inhibiting instructions.
Not required: TRAPA, illegal-instruction, illegal-slot or address-error exceptions (typed faults suffice), MAC/DIV, on-chip registers.

## Slice, phases, candidate requirements
**19 ISA closure** (other researcher; D1-D7) -> **20 raster + SCU registers** (needs no new opcode: first set of an IST bit by polling, repeats via TVSTAT and counters) -> **21 acceptance + sleep wake** -> **22 original guest, installed and host qualification**.

| ID (phase) | Testable outcome | Oracle |
|---|---|---|
| TIM-01 (20) | Query reports constants, synthetic policy, qualified=0; wrong-claim control fails | contract |
| TIM-02 (20) | Per frame: 263 HBlank-IN, one VBlank-IN after 224 effective lines, one VBlank-OUT; TVSTAT agrees at literal ticks | S4, S5 + policy table |
| TIM-03 (20) | T0C 0,1,2,224,225,263 set IST at literal lines; 264, 1023 and TENB=0 never | S4 No.30 |
| SCU-01 (20) | IMS reset mask; IST read-only; longword cache-through only; IST write, other addresses and unimplemented unmask fault atomically | S3, S4; width = policy |
| SCU-02 (21) | Four vectors/levels; same-tick HBlank-IN before Timer 0; masked pending delivers once; only the taken bit clears | S3 table; clear = policy |
| INT-01 (21) | Level/mask matrix, stack words, new I3-I0, handler entry, RTE resumes exact PC | S1 |
| INT-02 (21) | Stacked PC literals for every delayed branch, every inhibit family, and an inhibit instruction in a slot | S1 §4.6, hand-derived from listings |
| INT-03 (21) | Mask-lower then SLEEP wakes with no lost event; masked source does not wake; unwakeable sleep reports waiting | S1 §4.6.2, §14.3.2 |
| INT-04 (21) | Partition invariance; entry/RTE fault atomicity | contract |
| QUAL-01 (22) | Profiles 1-5 unchanged | existing digests |
| GAME-01 (22) | Original GNU-assembled guest sleeps between frames, samples pad and draws on VBlank, marks a line with Timer 0, counts HBlanks; N frames and counters literal; one deliberate overrun frame deterministic | rules above |
| QUAL-02 (22) | Installed consumer plus mutants fail: wrong vector, inverted mask, accept in slot, no inhibit, T0C off by one, no wake, no clear | negative controls |

[I] Limit: guest and expected values share one team's reading; mutants show sensitivity, not truth. No emulator code.

## Exclusions
Cycle/state timing, cache, bus contention; Timer 1 (needs sub-line dot time); SMPC, PAD, sound-request, sprite-end, DSP, DMA-end/illegal, A-bus/AIACK; SCU DMA; NMI, user break, on-chip interrupts and registers; slave CPU; PAL, interlace, 352 mode, H/V counters; display-synchronous buffer swap; audio; retail/firmware behaviour.

## Strongest argument against doing this next
[I] The owner sees essentially the same game. Only project-authored guests benefit, expected values are same-team, and the rule that makes handlers terminate (IST clearing) is an inference no allowed evidence can confirm. Invented ticks per line mean timing-sensitive software would still be wrong. [O] Indexed-colour graphics is rated higher value, lower risk, stronger oracles (wiki/rolling-priorities.md). Counter [I]: audio, boot and any real software need interrupts, and the instruction oracle is strong.

## Owner decisions needed (recommendation)
1. Route: fidelity as v1.4, or indexed colour first (fidelity, if foundation is accepted as the visible cost).
2. May other emulators' *behaviour* be consulted, non-authoritatively, for IST clearing and not-taken delayed branches (yes, facts only; pending since v1.3).
3. Profile 6 without audio (yes).
4. [O] Installed copy cap has 1,866 B headroom (v1.3 audit:46); raising it is owner-only (approve a bounded raise).
5. [O] Native allowances are spent (audit:127). New background-only authority for phase 22, or headless-only close (one bounded background run).
6. [O] Sanitizer canonical used 43.38 of 58 s (audit:48). [I] Cap the demo at tens of frames and consolidate before raising the bound.

## What would change the recommendation
Instruction work above two phases: ship it alone, interrupts next. A primary source contradicting acceptance-clear (for example SCU blocking until IMS is rewritten): revise SCU-02 before planning. A needed guest that depends on durations: scope a state-count model first. Owner wants audio now: add a cadence phase. Owner wants visible progress: indexed colour first.

## Sources (read 2026-12-01; facts only, archived manuals carry confidentiality notices)
- S1 SH7604 Hardware Manual: https://antime.kapsi.fi/sega/files/sh7604.pdf
- S3 SCU User's Manual ST-097-R5: https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf
- S4 SCU Final Specifications: Precautions ST-210: https://www.segaretro.org/images/9/94/ST-210-110194.pdf
- S5 VDP2 manual ST-058-R2: https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf | S6 SMPC manual ST-169-R1: https://antime.kapsi.fi/sega/files/ST-169-R1-072694.pdf
- S7 Technical bulletins, "Using Dual CPUs" §2.3: https://antime.kapsi.fi/sega/files/Sattechs.pdf
- S8 System Program guide (mask routines write IST, unlike S4; acceptance clearing not described): https://www.infochunk.com/saturn/segahtml_en/prgg/sysg/prog/hon/p02_11.htm
