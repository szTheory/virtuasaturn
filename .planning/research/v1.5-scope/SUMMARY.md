# v1.5 scope synthesis (post-adversarial, for owner approval)

**Date:** 2026-12-08. **Status:** revised after [ADVERSARIAL](ADVERSARIAL.md); not yet owner-approved.
**Inputs:** [INTERRUPT-INTEGRATION](INTERRUPT-INTEGRATION.md), [SOURCE-RECHECK](SOURCE-RECHECK.md), [ROUTE-COMPARISON](ROUTE-COMPARISON.md), [VERIFICATION-DESIGN](VERIFICATION-DESIGN.md), [v1.4 scope](../v1.4-scope/SUMMARY.md).
**Labels:** [S] source fact, [O] repo observation, [I] inference/recommendation, [U] unknown, [D] owner decision.

## Recommendation [I]

**v1.5 "Interrupts and synthetic raster"**: extend provisional profile 6 with a free-running synthetic raster timeline, four SCU sources (VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0), SH-2 acceptance and SLEEP wake, additive public queries, and a headless proof. Four phases:

| Phase | Content |
|---|---|
| 24 Raster and SCU registers | Raster timeline, TVSTAT shadow, IMS/IST window, Timer 0, public raster query, profile metadata; no acceptance yet. Fold headless-safe debt. |
| 25 Acceptance and frame | Acceptance, vector/level selection, stacked SR/PC, inhibit and slot rules, RTE resume, IST clear policy and mutant, interrupt work query. |
| 26 Wake and terminal policy | SLEEP wake predicate, `terminal_waiting` change, tick/instruction accounting, partition tests; mid-phase gate reruns profiles 1-5 and existing sleep tests before wake. |
| 27 Proof and closure | Original assembly guest, additive compiled-C guest, headless/installed qualification, resolve the provisional feature condition, throughput parity. |

Claim boundary: **"source-ordered interrupt model on synthetic time"**; never durations, latency, frame rate, hardware timing or hardware accuracy. Native/AppKit remains unobserved.

## Why this route [I]

- [O] v1.4 delivered the dependencies: full ISA, delayed branches, exceptions, RTE, SR/VBR, inhibit flag, eligibility gate and a test-injected entry primitive. The next layer is the source side and tick-loop integration, not CPU work.
- [S] 24 of 26 rechecked facts hold literally: acceptance threshold, decode-time detection, SR-then-PC frame, `VBR+4n`, no-delay entry, the inhibit list, SLEEP wake, reset values, SCU vectors/levels, IMS/IST reset values, Timer 0 mechanics and the NTSC T0C table.
- [I] Risk is concentrated in one named policy (IST clear on acceptance), which is isolated behind mutants and labelled.
- [O] The v1.4 approval was conditioned on interrupts following as v1.5 ([v1.4 SUMMARY](../v1.4-scope/SUMMARY.md):15). Changing route reopens that condition.
- [O/I] The tile plane remains **more visible headless (4 vs 3)**: it yields new frame content with literal-pixel oracles, while interrupts produce no new picture. Interrupts win on dependency order and unblocking (audio cadence, VBlank pacing, boot, real software), not on visibility. The tile plane's cell-mode cycle tuple needs fresh primary-source work after the v1.4 bitmap-tuple correction, and it would likely be repaced once interrupts arrive.

## Profile decision [I]

**Extend profile 6; keep its one-way name `direct-load-sh2-provisional`.** [O] v1.4 records "profile 6, provisional until the planned interrupt milestone closes" (PROJECT.md, v1.4 summary), and `docs/api-contract.md:798` records the enum value and name as one-way Phase 20 D-01 owner decisions. Phase 27 **resolves the provisional feature condition** (interrupts unavailable); it does not rename the profile. The hardware-unqualified caveat is permanent.

[I] Deliberate edits: `profile6_contract` machine string and `interrupts_available`, `sh2_noncontrol_contract` availability and reset SR, the installed consumer capability assertion, `docs/api-contract.md`, and the qualification record. The archived v1.4 evidence is bound to frozen source `89aca68`/`cc87471`, so changing the current tree does not rewrite the archive.

[I] Fallback only if the owner prefers byte-identical profile-6 behavior: add profile 7 (`direct-load-sh2-irq`), leave profile 6 untouched, and keep its provisional label permanently. More preservation surface for no new capability.

## Raster policy [I]

263 lines, 224 effective, 1024 ticks per line, HBlank-IN at line tick 768, VBlank-IN at the start of line 224, VBlank-OUT at the start of line 262, frame 269,312 ticks, load at tick 0 at VBlank-OUT. No audio in profile 6 (the 512-tick audio cadence does not fit). All constants and the per-tick order are model policy; only the line counts and source positions are source-backed.

## Corrections folded into requirements [S/I]

1. TVSTAT.VBLANK is valid only when TVMD.DISP=1; when DISP=0 it always reads 1 (Technical Bulletin #13). TIM-02 needs a DISP=0 case.
2. T0C=263 means HBlank one line before the effective screen, not before the preceding line (ST-210 No.30).
3. Derive the inhibit list from SH7604 Table 4.10 / §4.5.1, not Table 2.16 p.38 (erratum).
4. ST-162-R1 §2.1-2.2 documents an IST clear on mask change. It is source-backed and **will be modeled**; phase research confirms the exact library semantics. This supersedes the simpler "masked events deliver on unmask" policy, which the source contradicts.
5. AIACK is A-Bus-only; the circulating "Bulletin #7 auto-clear/IACK" claim is false and must not enter requirements.
6. Not-taken BT/S and BF/S are protected by a literal reading of Table 4.10 note 1; label it policy until hardware evidence exists.

## Requirements (16) [I]

- **TIM-01**: public query reports raster constants, synthetic policy and not-modelled mask; `hardware_timing_qualified` stays 0; a wrong-constant build fails.
- **TIM-02**: over one frame a guest counter sees exactly 263 HBlank-IN, one VBlank-IN after line 224 and one VBlank-OUT at line 262 at literal ticks; with TVMD.DISP=1, TVSTAT bits 3/2 agree; with DISP=0, VBLANK reads 1; tick/line mapping is policy.
- **TIM-03**: Timer 0 fires at T0C = 0,1,2,224,225,263 at literal lines; 264+ never; TENB=0 suppresses; the counter clears at VBlank-OUT.
- **SCU-01**: IMS resets 0000BFFFh with 1=masked and the four modeled bit assignments stated; IST resets 0 and is read-only to the guest; longword-only cache-through; wrong width/address and clearing an unimplemented IMS bit are typed faults with no partial commit. Bit 14's unmasked-but-unimplemented reset state never fires.
- **SCU-02**: a masked event remains set while masked; an IMS write also writes its value to IST (source-backed ST-162-R1): enabled sources' pending bits clear, masked bits maintain; only the accepted bit clears on acceptance (model policy, no primary source); a simultaneously pending source remains pending.
- **SCU-03**: same-tick order is HBlank-IN before Timer 0; an IMS write takes effect at the next tick boundary.
- **INT-01**: acceptance iff level > SR I3-I0; frame is SR at SP+4, PC at SP (SP-=8); I3-I0:=level; handler = VBR+4n; entry is not delayed; RTE resumes the exact saved PC.
- **INT-02**: no acceptance in the slot of a delayed branch, nor immediately after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L; a not-taken BT/S or BF/S has no delay slot in this model but still inhibits the following instruction; the next eligible instruction accepts.
- **INT-03**: the wake predicate returns the highest level of a source pending now **or able to occur later this frame above the mask**; mask 15 returns 0 (sleep terminal); mask 0 advances the raster and wakes at the next source; saved PC is the instruction after SLEEP; a masked source does not wake.
- **INT-04**: acceptance costs one tick and zero instructions, wake adds zero ticks, and IST clear-on-acceptance prevents handler re-entry on RTE.
- **PART-01**: schedules 1/17/211/997/4096 with cuts at event ticks, branch/slot, post-LDC, entry, sleep and RTE give identical CPU/RAM/IST/IMS/T0C/counter/count/stop state.
- **QUAL-01**: profiles 1-5 digests and the profile-6 exception words are byte-identical; the installed profile-6 public observation is unchanged; its bound header/archive identities are re-recorded because the public header and archive change.
- **QUAL-02**: each required mutant fails its owning test: wrong vector, inverted mask, accept in slot, missing inhibit, T0C off by one, no wake, no IST clear, wrong HBlank count, clear-all-IST-bits, masked event dropped, same-tick order reversed, clear-only-on-mask-change; plus a simultaneous-source test (HBlank + Timer 0 pending; accept HBlank; Timer 0 remains pending).
- **QUAL-03**: five-guest throughput is measured before and after with identical output digests; no speed claim.
- **GAME-01**: an original GNU-assembled guest sleeps, wakes, counts HBlanks, marks one line with Timer 0 and completes with literal counters; executed through a C contract calling `vs_instance_advance` in <=4096-tick chunks; the public runner is used only for fragments because its 200,000-tick cap is below one frame (269,312).
- **API-01**: the interrupt profile reports `interrupts_available=1`, `hardware_timing_qualified=0`, a named raster/source policy and a not-modelled mask including slave CPU, NMI, SMPC, SCU DMA and sprite-end; a work query publishes raised/accepted per source, sleep ticks and last line; no new status or stop reason.

## Verification [I]

Manual-derived literal frame/vector/inhibit table; original assembly guest; compiled-C guest additive only; twelve mutants; partition state vector including IMS/IST/T0C/counter; profiles 1-5 digests unchanged; profile-6 exception words unchanged; installed capability assertion and identity re-record; five-guest throughput before/after. All evidence headless and non-canonical. The focused sanitizer selection is reported; the canonical aggregate is not claimed.

## Debt folded [I]

Phase 24 folds W5 (qualification doc misattribution) and W6/W7 notes; Phase 27 folds W4 (bind oracle-coverage) with the evidence closure; IN-02 and IN-04 keep their triggers; **WR-01 is explicitly deferred again** with its existing trigger because native authority is not granted. No time, size or tick-cap bound is raised; the headless test-count literal is deliberately updated.

## Budgets [O/I]

43 -> 49..51 headless tests; both `len(HEADLESS)==43` literals (`tests/qualification_evidence_contract.py:620,853`), `scripts/check.py` `REQUIRED`/`HEADLESS` sets, CMake and the qualification record updated; plain headless +2..4 s of 300 s; focused sanitizer +5..8 s (48..51 of 58 s); copied payload 42,535 B free; tracer builder 3,541 B effective free, so any new fixture goes in the kernels builder or a new script; the three 200,000-tick caps (`src/sh2_run.c:39`, `tests/kernel_runner.c:42`, `scripts/build_sh2_kernels.py:287`) stay unchanged; installed time 32.26/40 s with the 36 s owner trigger, and the installed route adds only the capability assertion and identity re-record, not a new copied guest.

## Defaults (reversible) [I]

- Profile-6 reset SR becomes `0xF0` (source mask 15), preserving sleep terminality; this edits `docs/api-contract.md` and two reset assertions.
- Model the source-backed mask-change IST clear; do not model "masked events deliver on unmask" unless phase research finds the library semantics differ.
- Keep the one-way profile name; resolve only the feature condition.
- No new copied guest; GAME-01 runs in-tree through a C contract.

## Owner decisions [D pending]

1. Route: interrupts (recommended) or tile background plane.
2. Tick caps: keep 200,000 and prove GAME-01 through a C contract (recommended) or raise the three caps and run it through the public runner.
3. Scope and phase cut approval.

## What would change this [I]

- A primary source contradicting clear-on-acceptance -> rescope SCU-02 before planning.
- Owner wants app-visible progress and grants native authority -> the tile plane may precede; decide profile 6 extension vs profile 7.
- Focused sanitizer exceeds 58 s or installed exceeds the 36 s trigger -> consolidate or cut the demo to tens of frames.
- The compiled-C guest path proves unreliable -> keep it additive; the assembly guest is the required deliverable.
- A licensed, hardware-referenced interrupt suite appears -> use it; verifiability rises.
