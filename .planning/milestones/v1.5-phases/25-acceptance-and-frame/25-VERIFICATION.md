---
phase: 25-acceptance-and-frame
verified: 2026-12-09T14:42:37Z
status: passed
score: 10/10 must-haves verified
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
covered_digest: "v4:sha256:87c1031761c2a4ce92738df0079b416d6a66c7f039d5acd7c4b6c58d0aaa5875"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: passed
  previous_score: 10/10
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 25: Acceptance and Frame Verification Report

**Phase Goal:** A guest interrupt is accepted under the SH-2 rules (level vs SR, vector/level, inhibit and slot), entered through a stacked, non-delayed frame, resumes cleanly through RTE, and is accounted one tick with the accepted IST bit cleared so handler re-entry is prevented on RTE.
**Verified:** 2026-12-09T14:42:37Z
**Status:** passed
**Re-verification:** Yes — initial report was stale because Phases 26-27 changed shared files; must-haves re-checked against the current tree.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
| --- | ----- | ------ | -------- |
| 1 | A pending unmasked profile-6 source whose level exceeds SR I3-I0 is selected once per tick after `vs_scu_tick` and before the CPU step, fixed tie order VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0 (index 0..3 → level 15-i, vector 0x40+i) | ✓ VERIFIED | `vs_scu_select_source` (`src/scu.c:155`) requires pending ∧ unmasked ∧ `level > sr_level`, scanning `i=0..3`. Called at `src/core.c:1763` from `deliver_profile6_interrupt`, invoked once per tick at `src/core.c:1862` after the raster step (`:1854`) and before the CPU step (`:1864`). `scu_level_vector_case` (`tests/scu_raster_contract.c:632`) proves the gate and tie order through `vs_instance_advance`. |
| 2 | The accepted tick pushes SR then PC (PC at SP, SR at SP+4, SP -= 8), sets SR I3-I0 to the accepted level, jumps to `VBR + 4n` with `delay_pending 0`, skips the CPU step, and clears exactly the taken IST bit | ✓ VERIFIED | `scu_accept_delivery_case` (`tests/scu_raster_contract.c:553`): PC == 0x06005000, `delay_pending == 0`, SP == 0x06002FF8, `vs_core_read(SP+4)` == saved SR 0, `vs_core_read(SP)` == saved PC 0x06004000, `(sr & VS_SH2_SR_I)>>4 == 15`, IST bit 0 cleared, `accepted[0] == 1`. Frame addresses at `src/core.c:1642-1643`; commit order SR then PC at `:1697-1698`; SP/PC/delay in `sh2_enter_exception` (`src/sh2.c:431-435`). CPU-step skip at `src/core.c:1864`. |
| 3 | RTE reads PC then SR, restores SP + 8 and SR, latches the saved PC as a delay target, and resumes the exact saved PC | ✓ VERIFIED | `scu_rte_resume_case` (`tests/scu_raster_contract.c:693`): RTE sets `delay_pending == 1`, `delay_target == saved_pc`, SP restored to 0x06003000, SR restored to 0; the slot NOP completes to `pc == saved_pc` with `delay_pending == 0`. Implementation reads PC then SR at `src/sh2.c:1060-1065`, SP + 8 at `:1067`, latches the target at `:1069`. |
| 4 | No interrupt is accepted in a delayed-branch delay slot nor on the instruction after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L; the pending source stays pending and the CPU steps | ✓ VERIFIED | `scu_inhibit_slot_case` (`tests/scu_raster_contract.c:939`): BRA slot row holds `interrupt_inhibit_next == 1`, `delay_pending == 1`, no acceptance; all eight special-register families show `delay_pending == 0` with `interrupt_inhibit_next == 1` and no acceptance. Gate `vs_core_interrupt_request_eligible` refuses on the flag (`src/core.c:1726`); inhibit forms enumerated at `src/sh2.c:366-399`; end-of-step update at `src/sh2.c:1302-1303`. |
| 5 | A not-taken BT/S or BF/S has no architectural delay slot in this model but still inhibits the following instruction | ✓ VERIFIED | `scu_notaken_conditional_case` (`tests/scu_raster_contract.c:1044`): BT/S (T=0, SR 0x32) and BF/S (T=1, SR 0x33) both show `delay_pending == 0` yet `interrupt_inhibit_next == 1` on the branch tick and no acceptance. Not-taken path falls through to the end-of-step inhibit update (`src/sh2.c:1015-1027`, `:1302`). |
| 6 | The next eligible instruction (inhibit flag clear) accepts the still-pending source | ✓ VERIFIED | Both inhibit cases: tick 2 clears the flag with still no acceptance; tick 3 enters the handler (`pc == 0x06005000`, `accepted[HBLANK] == 1`) with saved PC == the successor address (INH+6 / INH+4). |
| 7 | An accepted tick costs exactly one tick and zero instructions; instruction counters increment only on non-accepted ticks | ✓ VERIFIED | `scu_accounting_ist_case` (`tests/scu_raster_contract.c:756`): accepted tick → `consumed_ticks == 1`, `consumed_instructions == 0`, `instructions == 0`; next (masked) tick → `consumed_instructions == 1`, `total_ticks == 2`, `instructions == 1`. Tick increments are unconditional (`src/core.c:1880,1886`); instruction counters live only inside the CPU-step loop (`:1867-1870`). |
| 8 | Acceptance clears exactly the taken IST bit; a simultaneously pending source remains pending and is not lost | ✓ VERIFIED | `scu_accounting_ist_case` HBlank+Timer0 row (`tests/scu_raster_contract.c:807-841`): `accepted[HBLANK] == 1`, `accepted[TIMER0] == 0`, HBlank IST bit cleared while the Timer0 bit remains set; `vs_instance_interrupt_work_get` reports the same accepted/IST state. `vs_scu_accept` clears only `1u << source_index` (`src/scu.c:146`). |
| 9 | Clearing the accepted IST bit prevents handler re-entry on RTE; the accepted source does not re-assert and the accepted count does not double | ✓ VERIFIED | `scu_accounting_ist_case` re-entry row (`tests/scu_raster_contract.c:846-904`): with HBlank left unmasked, the handler resumes at saved PC after RTE restores SR to 0; one further tick accepts no second time, so `accepted[HBLANK]` stays 1. Behavior-dependent truth exercised by this passing behavioral test. |
| 10 | Profiles 1-5 digests and profile-6 exception words stay byte-identical; metadata stays (`interrupts_available` 1, `hardware_timing_qualified` 0, one-way name `direct-load-sh2-provisional`) | ✓ VERIFIED | Fresh `./scripts/check.sh --headless` exits 0: 46 selected tests, all pass, non-canonical (`build/headless/headless-evidence.json`, `status: pass`), including `cpu_classification_sweep` (profiles 1-5 digest agreement), `profile6_contract`, `profile6_mutant_contract` and `qualification_evidence_contract`. Phase 25 itself added no CTest and changed neither `CMakeLists.txt` nor `scripts/check.py`; the count later moved 44 → 46 in documented Phase 27 commits (`e99731a`, `e58d0df`, `2369f36`), so the "stays 44" phase-era clause is superseded, not a regression. Metadata confirmed at `docs/api-contract.md:803-804` and `docs/qualification.md:1972,2092`. |

**Score:** 10/10 truths verified (0 present-but-behavior-unverified)

### Deferred Items

None — every must-have is met on the current tree. (SLEEP wake and installed qualification were Phase 26-27 work and are now separately complete; they were never Phase 25 must-haves.)

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `src/scu.c:vs_scu_select_source` | highest-level pending unmasked source index | ✓ VERIFIED | Defined `src/scu.c:155`; declared `src/scu.h:65`; called `src/core.c:1763`. |
| `src/core.c:deliver_profile6_interrupt` | select → enter → accept only on ENTERED | ✓ VERIFIED | Static wrapper `src/core.c:1757`; invoked once per tick at `src/core.c:1862`, gated by `is_sh2_profile`. Accept remains only on `VS_SH2_INTERRUPT_ENTERED` (`:1772-1775`); the Phase 26 wake branch (`:1765-1771`) still funnels through the same switch. |
| `tests/scu_raster_contract.c:scu_accept_delivery_case` | end-to-end tracer | ✓ VERIFIED | Defined `:553`, registered from `main` `:1664`. |
| `tests/scu_raster_contract.c:scu_level_vector_case` | level gate + per-source vector | ✓ VERIFIED | Defined `:632`, registered `:1665`. |
| `tests/scu_raster_contract.c:scu_rte_resume_case` | RTE resume | ✓ VERIFIED | Defined `:693`, registered `:1666`. |
| `tests/scu_raster_contract.c:scu_accounting_ist_case` | accounting/IST/re-entry | ✓ VERIFIED | Defined `:756`, registered `:1667`. |
| `tests/scu_raster_contract.c:scu_inhibit_slot_case` | slot + 8 special forms | ✓ VERIFIED | Defined `:939`, registered `:1668`. |
| `tests/scu_raster_contract.c:scu_notaken_conditional_case` | BT/S, BF/S inhibit | ✓ VERIFIED | Defined `:1044`, registered `:1669`. |
| `docs/api-contract.md` Phase 25 subsection | documented acceptance model | ✓ VERIFIED | "### Profile 6 interrupt acceptance (Phase 25)" at `:949`, substantive prose with source table, level gate, inhibit/slot rules, frame, RTE, clear-one and the model-policy qualifier; `vs_instance_advance` row updated `:26`. |
| `docs/qualification.md` Phase 25 delta | delta + cost row + narrowed Unobserved | ✓ VERIFIED | "## Phase 25 acceptance and frame delta" at `:1822` with observed behavior, model policy, sensitivity controls and a filled cost row; Phase 24 Unobserved block narrowed at `:1805-1820` (WR-01 fixed). |

Note: `gsd-tools query verify.artifacts` returned `total: 0` because the PLAN `must_haves.artifacts` entries are `path:symbol` strings rather than `{path, provides}` objects; artifacts were verified manually as above.

### Key Link Verification

`gsd-tools query verify.key-links` reports false negatives ("Target not referenced in source") because the PLAN `via` fields are descriptive prose rather than literal code. Links were verified manually.

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `src/core.c` | `src/scu.c` | `vs_scu_select_source` | ✓ WIRED | `src/core.c:1763` |
| `src/core.c` | `src/sh2.c` | `vs_sh2_enter_interrupt` / `vs_sh2_wake_interrupt` → `vs_core_exception_frame` | ✓ WIRED | `src/core.c:1765-1771` → `src/sh2.c:442-463` |
| `src/core.c` | `src/scu.c` | `vs_scu_accept` only on `VS_SH2_INTERRUPT_ENTERED` | ✓ WIRED | `src/core.c:1772-1775` |
| `src/core.c` | `src/sh2.c` | eligibility gate refuses when `interrupt_inhibit_next` set | ✓ WIRED | `src/core.c:1726` |
| `src/sh2.c` | `src/core.c` | `sh2_is_interrupt_inhibit_form` sets flag at end of step | ✓ WIRED | `src/sh2.c:1302-1303` |
| `src/core.c` | `src/scu.c` | `vs_scu_accept` clears only `1u << source_index` | ✓ WIRED | `src/scu.c:146` |
| `src/core.c` | `src/sh2.c` | CPU step skipped on accepted tick → instructions not incremented | ✓ WIRED | `src/core.c:1864-1877` |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `deliver_profile6_interrupt` | `source_index`, `sr_level` | `instance->scu.ist`/`ims` via `vs_scu_select_source`; `cpus[0].sr` | Yes — selection reads live SCU/CPU state, not literals | ✓ FLOWING |
| `vs_scu_accept` | `scu.ist`, `scu.accepted[]` | tick-loop acceptance | Yes — test observes cleared IST bit and `accepted[]` growth | ✓ FLOWING |
| `vs_instance_interrupt_work_get` | `info.accepted[]`, `info.ist` | SCU state after acceptance | Yes — asserted equal to production state in `scu_accounting_ist_case` | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Production acceptance/frame/vector/RTE/inhibit/accounting contract | `ctest --test-dir build/headless -R '^scu_raster_contract$' --output-on-failure --no-tests=error` | 1/1 passed (0.05 s) | ✓ PASS |
| Full headless gate (46 tests, profiles 1-5 digests, profile-6 exception words, metadata) | `./scripts/check.sh --headless` | pass, non-canonical; `status: pass`, 46 tests, 0 failed; source identities match current tree | ✓ PASS |

### Probe Execution

N/A — no probes declared in the phase PLAN/SUMMARY, and no `scripts/*/tests/probe-*.sh` exists. This is an emulator-core C phase, not a migration/CLI/tooling phase.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| INT-01 | 25-01 | Level > SR I3-I0; frame SR then PC (PC at SP, SR at SP+4, SP -= 8); I=level; `VBR+4n` no delay; RTE resumes exact saved PC | ✓ SATISFIED | Truths 1-3; `scu_accept_delivery_case`, `scu_level_vector_case`, `scu_rte_resume_case`. |
| INT-02 | 25-02 | No acceptance in a delayed-branch slot or after LDC/STC/LDS/STS forms; not-taken BT/S or BF/S inhibits the successor without a slot; next eligible instruction accepts | ✓ SATISFIED | Truths 4-6; `scu_inhibit_slot_case`, `scu_notaken_conditional_case`. |
| INT-04 | 25-03 | One tick / zero instructions on acceptance; clearing the accepted IST bit prevents handler re-entry on RTE | ✓ SATISFIED | Truths 7-9; `scu_accounting_ist_case`. |

No orphaned requirements: REQUIREMENTS.md maps exactly INT-01, INT-02, INT-04 to Phase 25 (`REQUIREMENTS.md:70-73`), and all three are claimed by the plans (`25-01:13`, `25-02:10`, `25-03:12`).

### Anti-Patterns Found

None. No `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/`PLACEHOLDER` markers in the phase-modified files; no empty-implementation stubs (`return null`/`return {}`/`=> {}`); no hardcoded-empty data flowing to output. Code-review findings: WR-01 (stale Phase 24 Unobserved block) fixed at `docs/qualification.md:1805-1820`; IN-02 (`vs_scu_accept` comment) fixed at `src/scu.h:58-59`; IN-01 (redundant waiting-CPU early return) was intentionally skipped and is now moot — Phase 26 replaced that return with the wake-capable entry.

### Human Verification Required

N/A — infrastructure/foundation phase (emulator core) with no user-facing elements. All ten must-have truths are verified programmatically by the headless C contract and the full headless gate. Hardware acceptance timing/priority and IST clear-on-acceptance remain explicitly out-of-scope model policy, not phase behaviors requiring human UAT.

### Gaps Summary

No gaps. All ten must-have truths, all required artifacts, and all key links are present, substantive, wired, and behaviorally proven by the passing `scu_raster_contract` and the fresh 46-test headless gate. The earlier report's line references shifted because Phases 26-27 edited `src/core.c`, `src/scu.c`/`src/scu.h`, the test file and the docs, but re-checking confirms no regression to the Phase 25 contract: the Phase 26 wake branch still accepts only on `VS_SH2_INTERRUPT_ENTERED`, the CPU-step skip and tick/instruction accounting are unchanged, and the profile-6 exception path is byte-identical under the full gate. INT-01, INT-02 and INT-04 are satisfied end to end through the production tick loop.

---

_Verified: 2026-12-09T14:42:37Z_
_Verifier: Claude (gsd-verifier)_
