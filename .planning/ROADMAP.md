# Roadmap: VirtuaSaturn

## Completed local engineering milestones

- **v1.4 SH-2 instruction set** — Phases 19–23, complete 2026-12-09 (headless-only qualification; the owner declined native authority). [Archive](milestones/v1.4-ROADMAP.md) · [Requirements](milestones/v1.4-REQUIREMENTS.md) · [Audit](milestones/v1.4-MILESTONE-AUDIT.md)
- **v1.3 Guest-driven SCSP audio** — Phases 15–18, complete 2026-11-25 (closed with recorded tech debt). [Archive](milestones/v1.3-ROADMAP.md) · [Audit](milestones/v1.3-MILESTONE-AUDIT.md)
- **v1.2 Guest-driven VDP1 graphics and play** — Phases 11–14, complete 2026-11-11. [Archive](milestones/v1.2-ROADMAP.md) · [Audit](milestones/v1.2-MILESTONE-AUDIT.md)
- **v1.1 Rights-cleared playable Saturn route** — Phases 6–10, complete 2026-11-10. [Archive](milestones/v1.1-ROADMAP.md)
- **v1.0 Diagnostic Proof** — Phases 1–5, complete 2026-11-10. [Archive](milestones/v1.0-ROADMAP.md)

Broader goals remain in [PROJECT.md](PROJECT.md); existing authority and qualification stops remain in [AUTONOMY.md](AUTONOMY.md). Local completion is not a software release or publication.

## Phases

<details>
<summary>✅ v1.4 SH-2 instruction set (Phases 19–23) — complete 2026-12-09</summary>

- [x] Phase 19: Safe verification floor (7/7 plans) — completed 2026-12-01
- [x] Phase 20: CPU seam and oracles (10/10 plans) — completed 2026-12-04
- [x] Phase 21: Non-control instructions (7/7 plans) — completed 2026-12-05
- [x] Phase 22: Branches and exceptions (5/5 plans) — completed 2026-12-05
- [x] Phase 23: Proof and qualification (5/5 plans) — completed 2026-12-09

Full phase detail: [archive](milestones/v1.4-ROADMAP.md). The 30 requirements are archived in [v1.4-REQUIREMENTS.md](milestones/v1.4-REQUIREMENTS.md); all were satisfied. The milestone audit records no critical gap and the accepted tech debt. Evidence is headless and non-canonical; native/AppKit behavior, Saturn hardware timing and production interrupts remain unobserved.

</details>

## 🚧 v1.5 Interrupts and synthetic raster (in progress)

**Milestone Goal:** Extend provisional profile 6 with a free-running synthetic raster, four SCU interrupt sources (VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0), SH-2 acceptance and SLEEP wake — proven headless and non-canonical with every policy constant labelled. Profiles 1-5 are preserved; profile 6 keeps its one-way name `direct-load-sh2-provisional` and resolves only the provisional feature condition (interrupts unavailable).

- [x] **Phase 24: Raster and SCU registers** - Synthetic raster timeline, TVSTAT shadow, IMS/IST window and Timer 0, with the public raster query and profile metadata; no guest acceptance yet (completed 2026-12-09)
- [x] **Phase 25: Acceptance and frame** - Acceptance, vector/level selection, stacked SR/PC, inhibit/slot rules, RTE resume and IST-clear-on-acceptance (completed 2026-12-09)
- [x] **Phase 26: Wake and terminal policy** - SLEEP wake predicate, terminal-waiting change, tick/instruction accounting and partition invariance (completed 2026-12-09)
- [x] **Phase 27: Proof and closure** - Original assembly and compiled-C guests, headless/installed qualification, provisional-condition resolution and throughput parity (completed 2026-12-09)

## Phase Details

### Phase 24: Raster and SCU registers
**Goal**: Profile 6 gains a free-running synthetic raster and a bounded, fault-checked SCU interrupt-source window (TVSTAT shadow, IMS/IST, Timer 0) with source ordering, before any guest CPU acceptance; the public raster query and profile metadata land, profiles 1-5 stay byte-identical, and headless-safe debt W5/W6/W7 is folded. Builds on the archived v1.4 Phase 23 interrupt seam and CPU.
**Depends on**: Nothing
**Requirements**: TIM-01, TIM-02, TIM-03, SCU-01, SCU-02, SCU-03
**Success Criteria** (what must be TRUE):
  1. A public query reports the named synthetic raster constants (263 lines, 224 effective, ticks per line and phase anchors), the synthetic-time policy and the not-modelled source mask, while `hardware_timing_qualified` stays 0; a build with a wrong raster constant fails its owning contract test.
  2. Over one driven frame a guest-visible counter observes exactly 263 HBlank-IN events, one VBlank-IN after the 224 effective lines and one VBlank-OUT at line 262 at literal tick numbers; with TVMD.DISP=1, TVSTAT bits 3 and 2 agree at sampled ticks, and with DISP=0, VBLANK reads 1.
  3. Timer 0 sets its IST bit at T0C values 0, 1, 2, 224, 225 and 263 at literal lines, never fires at 264 or 1023, is suppressed by TENB=0, and its counter clears at VBlank-OUT.
  4. IMS resets to `0x0000BFFF` (1 = masked) with the four modelled bit-to-source assignments stated, and IST resets to 0 and is read-only; only longword cache-through access is admitted; a wrong width, wrong address, an IST write, or clearing an unimplemented IMS bit is a typed fault with no partial commit, and the reset-unmasked unimplemented bit never fires.
  5. A masked event stays pending while masked and an IMS write also writes its value to IST (source-backed mask-change clear) so enabled sources' pending bits clear and masked bits maintain; only the accepted bit clears on an injected acceptance while a simultaneously pending source stays pending, and per-tick HBlank-IN is processed before Timer 0 with an IMS write applied at the next tick boundary.
**Plans**: 3/3 plans complete
Plans:
**Wave 1**
- [x] 24-01-PLAN.md — Synthetic raster and Timer 0 device core (src/scu.c/h, tick wiring, white-box contract)

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 24-02-PLAN.md — SCU register window admission, typed faults and public raster/work queries

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 24-03-PLAN.md — SCU-02/SCU-03 semantics, profile-6 metadata, 44-test gate and W5/W6/W7 debt folds
**Security audit**: ASVS L1 review of the new public raster query, the register-window width/address admission and the typed-fault refusals; no open high finding.

### Phase 25: Acceptance and frame
**Goal**: A guest interrupt is accepted under the SH-2 rules (level vs SR, vector/level, inhibit and slot), entered through a stacked, non-delayed frame, resumes cleanly through RTE, and is accounted one tick with the accepted IST bit cleared so handler re-entry is prevented on RTE.
**Depends on**: Phase 24
**Requirements**: INT-01, INT-02, INT-04
**Success Criteria** (what must be TRUE):
  1. An interrupt is accepted only when its level exceeds SR I3-I0; the frame pushes SR then PC (PC at SP, SR at SP+4, SP -= 8), sets I3-I0 to the accepted level, jumps to `VBR + 4n` with no delay slot, and RTE resumes the exact saved PC.
  2. No interrupt is accepted in the delay slot of a delayed branch nor immediately after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L; a not-taken BT/S or BF/S has no delay slot in this model but still inhibits acceptance for the following instruction, and the next eligible instruction accepts.
  3. Acceptance costs exactly one tick and zero instructions, and clearing the accepted IST bit prevents handler re-entry on RTE.
**Plans**: 3/3 plans complete
Plans:
**Wave 1**
- [x] 25-01-PLAN.md — Production source selection and acceptance delivery (INT-01): `vs_scu_select_source`, `deliver_profile6_interrupt`, tick-loop skip, and acceptance/frame/vector/RTE tracer

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 25-02-PLAN.md — Inhibit/slot suppression (INT-02): delay-slot, special-register forms and not-taken BT/S-BF/S on the production path

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 25-03-PLAN.md — Accounting, IST clear-one, re-entry prevention, preservation and docs (INT-04)
**Security audit**: ASVS L1 review of the acceptance/vector/VBR path and the stacked-frame bounds; no open high finding.

### Phase 26: Wake and terminal policy
**Goal**: SLEEP becomes a defined terminal-or-waking wait: a guest that cannot see any future source above the mask sleeps terminally, one that can wakes at the next source with the correct saved PC, and the whole tick loop is partition-invariant across chunked schedules.
**Depends on**: Phase 25
**Requirements**: INT-03, PART-01
**Success Criteria** (what must be TRUE):
  1. The wake predicate returns the highest level of a source pending now or able to occur later this frame above the mask; with mask 15 it returns 0 and sleep is terminal, with mask 0 the raster advances and the CPU wakes at the next source, the saved PC is the instruction after SLEEP, and a masked source does not wake.
  2. The `terminal_waiting` change lands behind a mid-phase gate: profiles 1-5 digests byte-match v1.4 and the existing profile-6 sleep tests pass before any wake path is enabled.
  3. Schedules of 1, 17, 211, 997 and 4096 ticks with cuts at event ticks, branch/slot, post-LDC, entry, sleep and RTE produce identical CPU, RAM, IST, IMS, T0C, counter, count and stop state.
**Plans**: 3/3 plans complete
Plans:
**Wave 1**
- [x] 26-01-PLAN.md — Frame-scoped wake predicate (`vs_scu_wakeable_level`) and the terminal-policy call-site change behind the mid-phase gate (INT-03)

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 26-02-PLAN.md — Wake-capable entry (`vs_sh2_wake_interrupt`) and disjoint `sleep_ticks` accounting (INT-03)

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 26-03-PLAN.md — Partition-invariance case, API/qualification docs and the preservation invariant (PART-01)
**Security audit**: ASVS L1 review of the SLEEP/wake predicate and the `terminal_waiting` change (its cross-profile reach into profiles 1-6); no open high finding.

### Phase 27: Proof and closure
**Goal**: The interrupt milestone is proven headlessly through an original assembly guest and an additive compiled-C guest, qualified through the installed consumer and the full mutant/partition/throughput ladder, and published through the interrupt profile contract that resolves profile 6's provisional feature condition while keeping its one-way name.
**Depends on**: Phase 26
**Requirements**: API-01, GAME-01, QUAL-01, QUAL-02, QUAL-03
**Success Criteria** (what must be TRUE):
  1. An original GNU-assembled guest sleeps, wakes per frame, counts HBlanks, marks one line with Timer 0 and completes with literal counters by calling `vs_instance_advance` through a C contract in chunks of at most 4096 ticks (the public runner is used only for fragments below its 200,000-tick cap).
  2. Profiles 1-5 digests and the profile-6 exception words are byte-identical to v1.4; the installed profile-6 public observation is unchanged and its bound header/archive identities are re-recorded because the public header and archive change.
  3. Each of the twelve required mutants fails its owning test (wrong vector, inverted mask, accept-in-slot, missing inhibit, T0C off-by-one, no wake, no IST clear, wrong HBlank count, clear-all-IST-bits, masked event dropped, same-tick order reversed, clear-only-on-mask-change), and a simultaneous-source test shows HBlank accepted while Timer 0 remains pending.
  4. Five-guest throughput is measured before and after on the final source with identical output digests and no speed claim.
  5. The interrupt profile reports `interrupts_available=1`, `hardware_timing_qualified=0`, a named raster and source policy, and a not-modelled mask covering slave CPU, NMI, SMPC, SCU DMA and sprite-end; a work query publishes raised/accepted counts per source, sleep ticks and last line; no new stop reason or status is added, and the one-way name `direct-load-sh2-provisional` is unchanged while the provisional feature condition is resolved.
**Plans**: 4/4 plans complete
Plans:
**Wave 1**
- [x] 27-01-PLAN.md — Original assembly guest, builder mode and public C contract (GAME-01)

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 27-02-PLAN.md — Compiled-C guest, installed interrupt observation and the named source policy (API-01, QUAL-01)

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 27-03-PLAN.md — Twelve-mutant sensitivity harness (QUAL-02)

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 27-04-PLAN.md — Five-guest throughput, W4 binding, docs/closure and preservation (QUAL-03)
**Security audit**: ASVS L1 review closed on the frozen source; binds W4 (oracle-coverage) with the evidence closure.

## Execution and Verification Constraints

- No plan runs `scripts/check.sh` without its headless mode, or `ctest` on an AppKit-ON build tree. Inspect any new selection with `ctest -N` first.
- Ladder: targeted headless per task, headless check per wave, headless sanitizer check also at each phase end. A headless pass is never reported as canonical evidence.
- Each phase has an explicit security audit step; autonomous execution does not run one by itself.
- Preserve profiles 1–5. Profile 6 keeps its one-way name and resolves only the provisional feature condition (interrupts unavailable).
- All v1.5 evidence is headless and non-canonical; no native/AppKit authority, audio in profile 6, cycle/state timing, or retail/firmware boot.
- No time, size or tick-cap bound is raised. GAME-01 runs through a C contract in ≤4096-tick chunks; the three 200,000-tick caps stay unchanged; the headless test-count literal may be updated deliberately.
- The compiler is test-only, uncommitted and built in ignored trees. No new runtime dependency or third-party test program.
- Existing rights, hardware, paid-service, license/visibility/publication/release and exhausted-budget stops remain in [AUTONOMY.md](AUTONOMY.md).

## Rolling priorities

Researched recommendations, not commitments; each milestone is rescoped per the [scoping protocol](wiki/milestone-scoping-protocol.md) and needs owner approval. Earlier horizon detail, predating this scope: [wiki/rolling-priorities.md](wiki/rolling-priorities.md).

- **Last:** v1.4 SH-2 instruction set (Phases 19–23) — complete 2026-12-09, headless-only.
- **Active:** v1.5 interrupts and synthetic raster (Phases 24–27) — approved 2026-12-08.
- **Next:** tile background plane (colour RAM and 16-colour cell NBG0), then indexed-color sprites.
- **Mid:** 68000 sound CPU and driver-style audio; VDP2 second plane/rotation, SCU DMA, timing model; boot/media Tier 0 (authored disc, area code, open HLE boot); address-error delivery, on-chip peripherals, cache and cycle timing.
- **Long / owner-gated:** guest-visible CD block and backup memory; retail boot, compatibility, other hosts, hardware timing, LibFuturo adoption, license/publication/release.
- **Accepted debt:** items not taken into v1.4 stay open with the triggers listed in [DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md) section 3 (including the untested profile-5 reload path, which needs native observation).

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 24. Raster and SCU registers | 3/3 | Complete    | 2026-12-09 |
| 25. Acceptance and frame | 3/3 | Complete    | 2026-12-09 |
| 26. Wake and terminal policy | 3/3 | Complete    | 2026-12-09 |
| 27. Proof and closure | 4/4 | Complete    | 2026-12-09 |

**Coverage:** 16/16 v1.5 requirements mapped across Phases 24–27.
