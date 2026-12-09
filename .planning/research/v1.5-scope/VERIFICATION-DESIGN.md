# v1.5 verification design — interrupts route

**Researched:** 2026-12-08 | **Scope:** what would actually prove a synthetic-raster / SCU-source / SH-2 acceptance model in the profile-6 lineage. Read-only; nothing built, run or committed.
**Labels:** [S] source fact (manual) | [O] repo observation | [I] inference/recommendation | [U] unknown.
**Authority:** native declined 2026-12-09 [O audit], so every item below is headless and non-canonical.

**Bottom line [I]:** the acceptance mechanics already exist behind a private test seam — `vs_sh2_enter_interrupt` and `vs_core_interrupt_request_eligible` implement level>I, the frame, the I update and the inhibit latch, and `sh2_noncontrol_contract` exercises them [O `src/sh2.h:33-65`, `src/sh2.c:439-460`, `src/core.c:1634-1648`, `tests/sh2_noncontrol_contract.c:3051-3200`]. The milestone's real work is the source side (raster, SCU registers), tick-loop integration, sleep wake and observability. A green gate can prove internal consistency and manual fidelity of the frame/inhibit rules; it cannot prove event timing, IST clearing, or hardware behaviour.

## 1. Requirement candidates — 15, six groups

| ID | Atomic, testable statement | Oracle | Evidence |
|---|---|---|---|
| TIM-01 | A public query reports the raster constants (263 lines, 224 effective, ticks/line, phase anchors), the synthetic policy and the not-modelled mask; `hardware_timing_qualified` stays 0; a wrong-constant build fails. | Contract + literal constants | Headless |
| TIM-02 | Over one frame a guest-visible counter sees exactly 263 HBlank-IN, one VBlank-IN after line 224 and one VBlank-OUT at line 262, at literal tick numbers; TVSTAT bits 3/2 agree at sampled ticks. | Literal tick/line table (S4 No.30, S5 p.21-22) + policy | Headless |
| TIM-03 | Timer 0 sets its IST bit at T0C = 0,1,2,224,225,263 at literal lines; 264 and 1023 never; TENB=0 suppresses; the counter clears at VBlank-OUT. | S4 No.30 table + policy for mid-frame changes | Headless |
| SCU-01 | IMS resets to 0000BFFFh with 1=masked; IST resets 0 and is read-only; only cache-through longword access is admitted; an IST write, wrong address/width, or unmasking an unimplemented source is a typed fault with no partial commit. | S3 p.57-58, S4 No.05/No.07; width = policy | Headless |
| SCU-02 | A masked pending event stays set and delivers exactly once when unmasked; only the accepted bit clears; an event that occurs while masked is not lost. | Policy (clear = [U] hardware) | Headless |
| SCU-03 | Same-tick order is HBlank-IN before Timer 0, and an IMS write takes effect at the next tick boundary. | Policy | Headless |
| INT-01 | Acceptance iff level > SR I3-I0; frame is SR at SP+4, PC at SP (SP-=8); I3-I0:=level; handler = VBR+4n; entry is not delayed; RTE resumes the exact saved PC. | S1 §4.4/§5.4; manual-derived literal vectors | Headless |
| INT-02 | No acceptance in the slot of a delayed branch, nor immediately after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L; the next instruction accepts. | S1 §4.6; hand-derived listing table | Headless |
| INT-03 | A mask-lowering LDC then SLEEP wakes on the next eligible source; saved PC is the instruction after SLEEP; a masked source does not wake; unwakeable sleep still reports waiting. | S1 §14.3.2, Table 4.11 + policy | Headless |
| INT-04 | Acceptance costs one tick and zero instructions, wake adds zero ticks, and IST clear-on-acceptance prevents handler re-entry on RTE. | Contract + policy | Headless |
| PART-01 | Schedules 1/17/211/997/4096 with cuts at event ticks, branch/slot, post-LDC, entry, sleep and RTE give identical CPU/RAM/IST/IMS/T0C/counter/count/stop state. | Contract | Headless |
| QUAL-01 | Profiles 1-5 digests, the profile-6 exception guest words and the installed `profile6_public` record are byte-identical to v1.4. | Existing records | Headless |
| GAME-01 | An original GNU-assembled guest sleeps, wakes per frame, counts HBlanks, marks one line with Timer 0 and completes with literal counters; one deliberate overrun frame is deterministic. | Rules + literal counters + compiled-C oracle | Headless |
| QUAL-02 | Each of the seven mutants in §3 fails its owning test. | Mutants | Headless |
| API-01 | The interrupt profile reports `interrupts_available=1`, `hardware_timing_qualified=0`, a named raster/source policy and a not-modelled mask; a work query publishes raised/accepted per source, sleep ticks and last line; no new status or stop reason. | Contract | Headless |

## 2. Oracle strategy

- **Manual-derived literal vectors** — strongest for INT-01/INT-02: a hand-transcribed table of (event, level, SR before, saved PC, saved SR, handler) per case, each row citing S1/S3/S4, independent of core code and sharing no helper.
- **Literal tick/line tables** — for TIM-02/03: 263 lines × 1024 ticks, HBlank at tick 768, VBlank-IN at line 224 tick 0, VBlank-OUT at line 262 tick 0, frame 269,312; T0C rows 0,1,2,224,225,263,264,1023. The counts are [S]; the tick mapping is policy [I].
- **Compiled-C / assembly guests** — GAME-01 and PART-01 reuse the v1.4 kernel toolchain so guest arithmetic and memory results are host-computed, not core-computed. The guest records handler-entry counts, saved frames and per-line counters; expected values come from the literal table.
- **Independent second model** — a small Python raster/SCU state machine written from the manual by a different author, predicting event ticks and IST transitions for a schedule and compared to a core trace. Closest to independent, still same team [I].
- **Cross-check only** — another emulator's *behaviour* for IST clearing and not-taken BT/S (facts, no code) is a cross-check, never an oracle.
- **Same-team readings that remain:** IST clear-on-acceptance, ticks/line and phase, IMS write timing, mid-frame T0C/TENB changes, not-taken BT/S protection, same-tick order, wake latency. All must be labelled policy.
- **Strongest single oracle:** the manual-derived frame/vector table exercised by a guest that records SP, SP+4 and the handler PC for every source. **Weakest claim:** IST clear-on-acceptance.

## 3. Negative controls

| # | Control | Mutation | Must fail |
|---|---|---|---|
| 1 | Wrong vector | VBR+4n or n changed by one | Guest handler marker absent; entry PC mismatch |
| 2 | Inverted mask | IMS 1=unmasked, or deliver a masked source | Handler fires when it must not; accept count > literal |
| 3 | Accept in a delay slot | Force acceptance in the slot after BRA/JSR | Saved PC/target mismatch; post-slot marker wrong |
| 4 | Missing inhibit | Drop `interrupt_inhibit_next` after LDC R0,SR / STC SR,Rn | Entry one instruction early; saved SR/PC differ |
| 5 | T0C off by one | Fire at 223 or 225 | Literal line/tick of the Timer-0 IST bit mismatches |
| 6 | No wake | SLEEP with unmasked VBlank never wakes | Stop stays waiting; ticks/instructions short; frame counter static |
| 7 | No IST clear | Handler re-enters after RTE | Completion marker absent; accept count >1 for one event |
| 8 | Wrong HBlank count | Emit 262 per frame | Per-frame counter mismatch |
| 9 | Raster gated on TVMD | Stop events when display off | Events cease contrary to policy |
| 10 | Masked event dropped | Clear IST while masked | No delivery on unmask |

## 4. Partition invariance and state preservation

- **State vector:** R0-R15, PC, PR, SR, VBR, GBR, MACH, MACL, delay/inhibit/waiting, IMS, IST, T0C, Timer-0 counter, tick and instruction totals, stop reason, plus RAM/VRAM digests.
- **Schedules and cuts:** 1/17/211/997/4096, cut at HBlank tick, VBlank-IN, VBlank-OUT, T0C equality, branch/slot, post-LDC, entry, sleep and RTE.
- **Profiles 1-5:** re-run the existing baseline digests; any change is a failure, not a rebaseline [O `tests/fixtures/cpu-baseline/`].
- **Profile-6 exception guests:** the 17 literal words and final CPU in `tests/fixtures/profile6-exception/expected.json` must be unchanged.
- **Installed consumer:** `profile6_public` identical; if a new profile is added, add one branch without touching the profile-6 record.

## 5. Closing profile 6's "provisional" status

[I] Two separate questions. (a) Headless evidence cannot remove "provisional": the label means hardware-unqualified and changeable, and only a native/hardware oracle closes that; authority is declined. (b) The id should change: add **profile 7** (`direct-load-sh2-irq`), built on 6, leaving id 6 byte-identical so its v1.4 evidence, `profile6_contract` and the installed record stand. Profile 7 is the first to report `interrupts_available=1`.

Why not redefine 6: it would force re-baselining `profile6_contract` (asserts `interrupts_available==0` [O `tests/profile6_contract.c:49`]), the installed record and every retained digest, for no gain. If the owner rejects a seventh profile, the fallback is to keep id 6, change its name and field, and record the re-baseline as an owner decision.

The public contract must state: the exact source/vector/level table; raster constants and phase; acceptance and inhibit rules; IST clear = policy; IMS/IST/T0C/TENB/TVSTAT addresses, widths and reset values; tick accounting; and that "synthetic, hardware-unqualified" is permanent, not provisional. Do not rename 6 to imply promotion.

## 6. Headless limits — what cannot be observed

1. Whether HBlank/VBlank/Timer 0 occur at these ticks on hardware.
2. IST clear/drop on acceptance (the central [U]).
3. Acceptance latency in states, instruction restart, pipeline effects.
4. IMS write buffering and mid-frame T0C/TENB effect.
5. Priority among simultaneous sources beyond the chosen order.
6. TVSTAT latch/read timing and bits other than 3/2/1/0.
7. Wake latency and saved-PC semantics on hardware.
8. Slave CPU, NMI, user break, on-chip interrupts, SMPC interrupt, SCU DMA and sprite-end.
9. Audio cadence under VBlank (profile 6/7 has no audio).
10. Native/AppKit/host integration and canonical evidence.
11. Retail/firmware behaviour and any real software.
12. Whether any real game would run.

## 7. Budget and gate impact

| Item | Now | Planned delta | Bound |
|---|---|---|---|
| Headless tests | 43 | +6..8 → 49..51 | literal `len(HEADLESS)` at `qualification_evidence_contract.py:853` must be edited; registry listing 56,300/60,000 B, ~70 B/test fits |
| Plain headless wall | 6.039 s (CTest 4.852) | +2..4 s | 300 s headless deadline |
| Canonical sanitizer wall | 43.38 s historical | +5..8 s → 48..51 s | 58 s (owner trigger at 58); margin erodes |
| Copied payload | 219,609/262,144 (42,535 free) | one small guest (≤4 KB) + consumer branch | 262,144 aggregate, 65,536/file |
| Builder | 51,459/65,536 (14,077 free) | vectors as data files, not code | 65,536 |
| Runner tick cap | 200,000 | do not raise; one frame is 269,312 ticks [O], so per-frame tests use a C contract and the runner only for fragments | 200,000 unchanged |
| New native tests | 0 | 0 | native authority declined |

**Avoiding a bound raise:** one consolidated raster/SCU/acceptance C contract instead of three; one guest reused by GAME-01 and QUAL-02; literal tables as `vectors.h` data; no second install; no new fixture builder; write new tests cache-agnostic so WR-01 does not deepen; keep each TIMEOUT at 10 s.

## 8. Strongest case against this verification plan

[I] Every expected value is transcribed by the team that wrote the core, so a match proves agreement with a policy, not with the Saturn. The rule that makes handlers terminate — IST clear on acceptance — has no source; if it is wrong, every guest still passes because the guest encodes the same assumption. Invented 1024 ticks/line means timing-sensitive software stays wrong, so the tests can only prove self-consistency. Mutants show sensitivity to the mutations we imagined, not the absence of a plausible wrong model. All evidence is headless and non-canonical, so the milestone adds another passed-but-non-canonical record on top of v1.4's stale digests and WR-01. The visible payoff is near zero: the owner sees the same frames, while the tile plane has literal-pixel oracles and higher value.

Counter [I]: the frame layout, vector table, inhibit list and mask rule are strong manual facts; sources are a prerequisite for audio, boot and any real software; and the private seam already exists, so the incremental risk is concentrated in a handful of named policy constants that can be bounded and labelled.
