---
phase: 25-acceptance-and-frame
verified: 2026-12-09T08:50:30Z
status: passed
score: 10/10 must-haves verified
behavior_unverified: 0
overrides_applied: 0
covered_files:
  - ".planning/phases/25-acceptance-and-frame/25-01-PLAN.md"
  - ".planning/phases/25-acceptance-and-frame/25-01-SUMMARY.md"
  - ".planning/phases/25-acceptance-and-frame/25-02-PLAN.md"
  - ".planning/phases/25-acceptance-and-frame/25-02-SUMMARY.md"
  - ".planning/phases/25-acceptance-and-frame/25-03-PLAN.md"
  - ".planning/phases/25-acceptance-and-frame/25-03-SUMMARY.md"
  - "docs/api-contract.md"
  - "docs/qualification.md"
  - "src/core.c"
  - "src/scu.c"
  - "src/scu.h"
  - "tests/scu_raster_contract.c"
covered_digest: "v4:sha256:5c750afec873bf49580f34aacd46b2bdcf59eaf7ebaecbb3dc4134f975d06490"
---

# Phase 25: Acceptance and Frame Verification Report

**Phase Goal:** A guest interrupt is accepted under the SH-2 rules (level vs SR, vector/level, inhibit and slot), entered through a stacked, non-delayed frame, resumes cleanly through RTE, and is accounted one tick with the accepted IST bit cleared so handler re-entry is prevented on RTE.
**Verified:** 2026-12-09T08:50:30Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
| --- | ----- | ------ | -------- |
| 1 | Level-vs-SR gate and highest-level selection with fixed tie order (VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0 → level 15-i, vector 0x40+i) | ✓ VERIFIED | `scu_level_vector_case` (`tests/scu_raster_contract.c:631`) drives `vs_instance_advance`: at level == I the source is refused and the CPU steps (PC 0x06004002, IST still pending); at level > I each source enters its distinct `VBR+4n` handler; all-four-pending enters only VBlank-IN (vector 0x40). `vs_scu_select_source` at `src/scu.c:155` requires pending ∧ unmasked ∧ level > sr_level. |
| 2 | Accepted tick pushes SR then PC (PC at SP, SR at SP+4, SP -= 8), sets I3-I0 to level, jumps to `VBR+4n` with no delay slot, skips the CPU step | ✓ VERIFIED | `scu_accept_delivery_case` (`:552`): after one tick PC == 0x06005000, `delay_pending == 0`, SP == 0x06002FF8, `vs_core_read(SP+4)` == saved SR 0, `vs_core_read(SP)` == saved PC 0x06004000, `(sr & VS_SH2_SR_I)>>4 == 15`. Frame commit is `src/core.c:1696-1697` (SR then PC); `sh2_enter_exception` (`src/sh2.c:431-435`) decrements SP and clears the delay. |
| 3 | RTE reads PC then SR, restores SP + 8 and SR, latches the saved PC as a delay target, resumes the exact saved PC | ✓ VERIFIED | `scu_rte_resume_case` (`:692`): RTE sets `delay_pending == 1`, `delay_target == 0x06004000`, SP restored to 0x06003000, SR restored to 0; the slot NOP completes to PC == saved_pc with `delay_pending == 0`. Implementation `src/sh2.c:1030-1046` reads PC then SR, SP+8, latches the target. |
| 4 | No acceptance in a delayed-branch delay slot nor on the instruction after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L; the pending source stays pending and the CPU steps | ✓ VERIFIED | `scu_inhibit_slot_case` (`:938`): BRA slot row holds `interrupt_inhibit_next == 1`, `delay_pending == 1`, no acceptance; all eight special-register families show `delay_pending == 0` with `interrupt_inhibit_next == 1` and no acceptance. Gate `vs_core_interrupt_request_eligible` (`src/core.c:1725`) refuses on the flag. |
| 5 | A not-taken BT/S or BF/S has no architectural delay slot in this model but still inhibits the following instruction | ✓ VERIFIED | `scu_notaken_conditional_case` (`:1043`): BT/S (T=0, SR 0x32) and BF/S (T=1, SR 0x33) both show `delay_pending == 0` yet `interrupt_inhibit_next == 1` on the branch tick and no acceptance. |
| 6 | The next eligible instruction (inhibit flag clear) accepts the still-pending source | ✓ VERIFIED | Both inhibit cases: tick 2 clears the flag with still no acceptance; tick 3 enters the handler (`pc == 0x06005000`, `accepted[HBLANK] == 1`) with saved PC == the successor address (INH+6 / INH+4). |
| 7 | An accepted tick costs exactly one tick and zero instructions; instruction counters increment only on non-accepted ticks | ✓ VERIFIED | `scu_accounting_ist_case` (`:755`): accepted tick → `consumed_ticks == 1`, `consumed_instructions == 0`, `instructions == 0`; next (masked) tick → `consumed_instructions == 1`, `total_ticks == 2`, `instructions == 1`. Tick increments are unconditional at `src/core.c:1859,1862`; instruction counters live only inside the CPU-step loop (`:1843-1848`). |
| 8 | Acceptance clears exactly the taken IST bit; a simultaneously pending source remains pending and is not lost | ✓ VERIFIED | `scu_accounting_ist_case` HBlank+Timer0 row: `accepted[HBLANK] == 1`, `accepted[TIMER0] == 0`, HBlank IST bit cleared while the Timer0 bit remains set; `vs_instance_interrupt_work_get` reports the same accepted/IST state. `vs_scu_accept` clears only `1u << source_index` (`src/scu.c:146`). |
| 9 | Clearing the accepted IST bit prevents handler re-entry on RTE; the accepted count does not double | ✓ VERIFIED | `scu_accounting_ist_case` re-entry row: with HBlank left unmasked, the handler resumes at saved PC after RTE restores SR to 0; one further tick accepts no second time, so `accepted[HBLANK]` stays 1. Behavior-dependent truth exercised by this passing behavioral test. |
| 10 | Profiles 1-5 digests and profile-6 exception words stay byte-identical; headless count stays 44; `interrupts_available` 1, `hardware_timing_qualified` 0, one-way name `direct-load-sh2-provisional` unchanged | ✓ VERIFIED | `./scripts/check.sh --headless` exits 0 with 44 selected tests (`build/headless/headless-evidence.json` `test_count == 44`, includes `scu_raster_contract` and `qualification_evidence_contract`); metadata/name confirmed in `docs/api-contract.md:798-804` and `docs/qualification.md:1721-1725,1824-1825`. |

**Score:** 10/10 truths verified (0 present-but-behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `src/scu.c:vs_scu_select_source` | highest-level pending unmasked source index | ✓ VERIFIED | Defined `src/scu.c:155`; declared `src/scu.h:65`; called from `src/core.c:1763`. |
| `src/core.c:deliver_profile6_interrupt` | select → enter → accept only on ENTERED | ✓ VERIFIED | Static wrapper `src/core.c:1756`; invoked once per tick at `src/core.c:1841`, gated by `is_sh2_profile`. |
| `tests/scu_raster_contract.c:scu_accept_delivery_case` | end-to-end tracer | ✓ VERIFIED | Defined `:552`, registered `main` `:1105`. |
| `tests/scu_raster_contract.c:scu_level_vector_case` | level gate + per-source vector | ✓ VERIFIED | Defined `:631`, registered `:1106`. |
| `tests/scu_raster_contract.c:scu_rte_resume_case` | RTE resume | ✓ VERIFIED | Defined `:692`, registered `:1107`. |
| `tests/scu_raster_contract.c:scu_accounting_ist_case` | accounting/IST/re-entry | ✓ VERIFIED | Defined `:755`, registered `:1108`. |
| `tests/scu_raster_contract.c:scu_inhibit_slot_case` | slot + 8 special forms | ✓ VERIFIED | Defined `:938`, registered `:1109`. |
| `tests/scu_raster_contract.c:scu_notaken_conditional_case` | BT/S, BF/S inhibit | ✓ VERIFIED | Defined `:1043`, registered `:1110`. |
| `docs/api-contract.md` Phase 25 subsection | documented acceptance model | ✓ VERIFIED | "### Profile 6 interrupt acceptance (Phase 25)" at `:946`, substantive prose with model-policy qualifier; `vs_instance_advance` row updated `:26`. |
| `docs/qualification.md` Phase 25 delta | delta + cost row + narrowed Unobserved | ✓ VERIFIED | "## Phase 25 acceptance and frame delta" at `:1819` with observed behavior, model policy, sensitivity controls and a filled cost row. |

### Key Link Verification

The `verify.key-links` verb reported false negatives ("Target not referenced in source") because the PLAN `via` fields are descriptive prose rather than literal code; links were verified manually.

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `src/core.c` | `src/scu.c` | `vs_scu_select_source` | ✓ WIRED | `src/core.c:1763` |
| `src/core.c` | `src/sh2.c` | `vs_sh2_enter_interrupt` → `vs_core_exception_frame` | ✓ WIRED | `src/core.c:1765` → `src/sh2.c:425` |
| `src/core.c` | `src/scu.c` | `vs_scu_accept` only on `VS_SH2_INTERRUPT_ENTERED` | ✓ WIRED | `src/core.c:1768-1769` |
| `src/core.c` | `src/sh2.c` | eligibility gate refuses when `interrupt_inhibit_next` set | ✓ WIRED | `src/core.c:1725` |
| `src/sh2.c` | `src/core.c` | `sh2_is_interrupt_inhibit_form` sets flag at end of step | ✓ WIRED | `src/sh2.c:1277` |
| `src/core.c` | `src/scu.c` | `vs_scu_accept` clears only `1u << source_index` | ✓ WIRED | `src/scu.c:146` |
| `src/core.c` | `src/sh2.c` | CPU step skipped on accepted tick → instructions not incremented | ✓ WIRED | `src/core.c:1843-1848` |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `deliver_profile6_interrupt` | `source_index`, `sr_level` | `instance->scu.ist`/`ims` via `vs_scu_select_source`; `cpus[0].sr` | Yes — selection reads live SCU/CPU state, not literals | ✓ FLOWING |
| `vs_scu_accept` | `scu.ist`, `scu.accepted[]` | tick-loop acceptance | Yes — test observes cleared IST bit and `accepted[]` growth | ✓ FLOWING |
| `vs_instance_interrupt_work_get` | `info.accepted[]`, `info.ist` | SCU state after acceptance | Yes — asserted equal to production state in `scu_accounting_ist_case` | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Production acceptance/frame/vector/RTE/inhibit/accounting contract | `ctest --test-dir build/headless -R '^scu_raster_contract$' --output-on-failure --no-tests=error` | 1/1 passed (0.03 s) | ✓ PASS |
| Full headless gate (44 tests, profiles 1-5 digests, profile-6 exception words, metadata) | `./scripts/check.sh --headless` | pass, exit 0; `test_count == 44` | ✓ PASS |

### Probe Execution

N/A — no probes declared in the phase PLAN/SUMMARY, and no `scripts/*/tests/probe-*.sh` exists. This is an emulator-core C phase, not a migration/CLI/tooling phase.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| INT-01 | 25-01 | Level > SR I3-I0; frame SR then PC (PC at SP, SR at SP+4, SP -= 8); I=level; `VBR+4n` no delay; RTE resumes exact saved PC | ✓ SATISFIED | Truths 1-3; `scu_accept_delivery_case`, `scu_level_vector_case`, `scu_rte_resume_case`. |
| INT-02 | 25-02 | No acceptance in a delayed-branch slot or after LDC/STC/LDS/STS forms; not-taken BT/S or BF/S inhibits the successor without a slot; next eligible instruction accepts | ✓ SATISFIED | Truths 4-6; `scu_inhibit_slot_case`, `scu_notaken_conditional_case`. |
| INT-04 | 25-03 | One tick / zero instructions on acceptance; clearing the accepted IST bit prevents handler re-entry on RTE | ✓ SATISFIED | Truths 7-9; `scu_accounting_ist_case`. |

No orphaned requirements: REQUIREMENTS.md maps exactly INT-01, INT-02, INT-04 to Phase 25, and all three are claimed by the plans. (Preservation is plan coverage D4, not a separate requirement ID.)

### Decision Coverage

Decision-coverage gate result: `skipped: true`, reason "no trackable decisions" (CONTEXT.md decisions carry no IDs). Non-blocking; no impact on status.

### Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
| --------- | ---------- | ------ | ------- | -------- | --------------- | ------- |
| `tests/scu_raster_contract.c` | INT-01, INT-02, INT-04 | 6 new cases registered in `main` | 0 | No (expected values are hand-computed architectural constants; the file includes the production `.c` units so it drives the real path) | Behavioral (multi-tick advance, frame-word reads, RTE resume, work-query state) | PASS |

**Disabled tests on requirements:** 0. **Circular patterns:** 0. **Insufficient assertions:** 0.

### Anti-Patterns Found

None. No `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/`PLACEHOLDER` markers in the phase-modified files; no empty-implementation stubs (`return null`/`return {}`/`=> {}`); no hardcoded-empty data flowing to output. The reused `waiting_for_interrupt` early return (`src/core.c:1762`) is an intentional Phase-26 boundary marker, already defended by `vs_sh2_enter_interrupt` (review IN-01, skipped with rationale).

### Human Verification Required

N/A — infrastructure/foundation phase (emulator core) with no user-facing elements. All ten must-have truths are verified programmatically by the headless C contract and the full headless gate.

### Gaps Summary

No gaps. All ten must-have truths, all required artifacts, and all key links are present, substantive, wired, and behaviorally proven by the passing `scu_raster_contract` and the full 44-test headless gate. The code review's WR-01 (stale Phase 24 "Unobserved" block and seam sentence) and IN-02 (stale `vs_scu_accept` comment) are confirmed fixed; IN-01 was deliberately skipped. INT-01, INT-02 and INT-04 are satisfied end to end through the production tick loop.

---

_Verified: 2026-12-09T08:50:30Z_
_Verifier: Claude (gsd-verifier)_
