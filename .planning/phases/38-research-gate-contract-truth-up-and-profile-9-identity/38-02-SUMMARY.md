---
phase: 38-research-gate-contract-truth-up-and-profile-9-identity
plan: 02
subsystem: build-test-harness-and-qualification-docs
tags: [sanitizer, ctest, run-serial, same-cycle-ordering, model-policy, qualification, process-brakes]

requires:
  - phase: 38
    plan: 01
    provides: the frozen BND-01 gate record and the headless qualification harness this wave extends
  - phase: 37
    provides: the 61-test sanitizer baseline and the WR-02 load-sensitivity residual this plan measures

provides:
  - Measured isolated and loaded elapsed for original_graphics_game_contract with an explicit no-bound-raise record
  - Docs-only same-cycle ordering contract quoting src/core.c:2337-2393 as model policy
  - Restored green full sanitizer gate (stale Phase 32 path fixed; STATE short-digest restored)

affects: [39-command-list-control, 40-per-sprite-priority, 42-proof-and-closure]

actuals:
  tokens: 2057
  tasks: 2
  commits: 2
  plan_head_before: 058c913d4a6f10f85188b8f6097a189517797071
  plan_head_after: 3aa6d1a73ba31ec62497ddc506be44d922f82180

tech-stack:
  added: []
  patterns:
    - Measured CTest load disposition: record isolated and loaded elapsed, leave scheduling unchanged when contention does not reproduce
    - Docs-only model-policy section that quotes the existing loop order and labels cross-device questions [U]
    - Archived-phase path fallback for tests whose phase directory moved to .planning/milestones

key-files:
  created: []
  modified:
    - docs/qualification.md
    - tests/process_brakes_contract.py
    - .planning/STATE.md

key-decisions:
  - "The sanitizer contention did not reproduce: original_graphics_game_contract passed isolated (11.39 s) and under the full gate (11.69 s), so RUN_SERIAL was not applied and CMakeLists.txt is unchanged."
  - "The CTest stage stayed at 51.66 s of the 58 s canonical deadline with 61 tests; no time, size or tick bound was raised."
  - "process_brakes_contract.py referenced the pre-archive .planning/phases/32-... path; a fallback to .planning/milestones/v1.7-phases/32-... restores the gate without touching any bound."
  - "STATE.md was 81 lines at HEAD (limit <80); it was condensed to 75 lines to restore the enforced short-digest invariant."
  - "The same-cycle loop order is recorded as model policy, not hardware timing, with the three cross-device questions left [U]."

patterns-established:
  - "Load sensitivity is dispositioned by measurement, not a bound edit: record isolated and loaded values and name the trigger when it does not reproduce."
  - "Archived phase directories are resolved with an is_dir() fallback, matching qualification_evidence_contract.py."

requirements-completed: [BND-03, BND-04]

coverage:
  - id: D1
    description: "original_graphics_game_contract elapsed is recorded isolated and under the full sanitizer gate; the ctest stage stays under 58 s and no bound changes."
    requirement: "BND-03"
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (invocation 589c19d2496f4121aa7d9c82dc4357f2)"
        status: pass
    human_judgment: false
  - id: D2
    description: "docs/qualification.md records the fixed loop order as model policy and the three cross-device same-cycle questions as [U]; src/core.c is unchanged."
    requirement: "BND-04"
    verification:
      - kind: static
        ref: "python3 -I -c ordering token assertion over docs/qualification.md"
        status: pass
    human_judgment: false

duration: 27min
completed: 2026-12-10
status: complete
---

# Phase 38 Plan 02: Measured Sanitizer Load and Same-Cycle Ordering Contract Summary

**Measured `original_graphics_game_contract` isolated (11.39 s) and loaded (11.69 s) with the CTest stage at 51.66 s of 58 s, left scheduling unchanged because contention did not reproduce, and froze the fixed loop order as a docs-only model-policy contract.**

## Performance

- **Duration:** ~27 min
- **Started:** 2026-12-10T17:50:16Z
- **Completed:** 2026-12-10T18:17:00Z (approx.)
- **Tasks:** 2
- **Files modified:** 3 (0 created, 3 modified)

## Accomplishments

- Measured the pre-existing `original_graphics_game_contract` sanitizer test both in isolation (`ctest -R`, 11.39 s) and under the full `./scripts/check.sh --headless --sanitize` gate (11.69 s), reading the per-test row from `headless-ctest.xml` and the CTest stage from `headless-evidence.json` (51.66 s of 58 s, 61 tests, invocation `589c19d2496f4121aa7d9c82dc4357f2`).
- The contention did not reproduce on the idle host: the test passed both isolated and loaded, so the minimum scheduling isolation (`RUN_SERIAL TRUE`) was not applied and `CMakeLists.txt` is unchanged.
- Added a "Phase 38 sanitizer load record" subsection to `docs/qualification.md` recording both elapsed values, the parallel-`CTEST_PARALLEL=4` trigger, the aggregate against 58 s and an explicit no-bound-raise statement.
- Added a "Phase 38 same-cycle ordering contract (model policy)" subsection quoting the fixed order from `src/core.c:2337-2393` and listing the three cross-device same-cycle questions as `[U]`; `src/core.c` is untouched.
- Restored the full sanitizer gate to green by fixing two pre-existing blockers (see Deviations).

## Task Commits

Each task was committed atomically:

1. **Task 1: Measure and record the sanitizer load sensitivity** - `898d7d1` (docs)
2. **Task 2: Record the same-cycle ordering contract** - `3aa6d1a` (docs)

**Plan metadata:** committed after this SUMMARY (docs: complete plan).

## Files Created/Modified

- `docs/qualification.md` - new Phase 38 delta section with the sanitizer load record and the same-cycle ordering contract.
- `tests/process_brakes_contract.py` - archived-phase path fallback for the Phase 32 evidence files.
- `.planning/STATE.md` - condensed to 75 lines to restore the enforced `<80` short-digest bound.

## Decisions Made

- The contention did not reproduce, so scheduling is unchanged; the exact trigger (parallel CTest load at `CTEST_PARALLEL=4` overlapping the mutant ladder) is recorded instead of applying `RUN_SERIAL`.
- The CTest stage at 51.66 s of 58 s leaves the canonical deadline intact; no time, size or tick bound was raised.
- The loop order is model policy, not hardware timing; the three cross-device same-cycle questions remain `[U]` and are not observed by the current gate.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Fixed stale Phase 32 path in `process_brakes_contract.py`**
- **Found during:** Task 1 (first full sanitizer gate run failed `required_tests_not_passed`)
- **Issue:** The v1.7 archive commit (`26c1aeb`, 18 commits before the plan base) moved `.planning/phases/32-...` to `.planning/milestones/v1.7-phases/32-...` without updating `tests/process_brakes_contract.py`, so the test raised `FileNotFoundError` and the full sanitizer gate could not pass at HEAD.
- **Fix:** Added the established `is_dir()` fallback to the archived path, matching `tests/qualification_evidence_contract.py`.
- **Files modified:** `tests/process_brakes_contract.py`
- **Commit:** `898d7d1`

**2. [Rule 3 - Blocking] Restored STATE.md under the 80-line short-digest bound**
- **Found during:** Task 1 (same gate run failed `process_brakes_contract` with "FAIL: STATE is under 80 lines")
- **Issue:** The 38-01 completion commit left `.planning/STATE.md` at 81 lines, violating the enforced `<80` process brake.
- **Fix:** Condensed STATE.md to 75 lines while preserving the frontmatter, position, boundaries, accumulated context, metrics and decisions.
- **Files modified:** `.planning/STATE.md`
- **Commit:** `898d7d1`

No other deviations. The plan's `<files>` named `CMakeLists.txt`, but the conditional isolation was correctly not applied because the contention did not reproduce.

## Issues Encountered

- The first full sanitizer run failed on the unrelated `process_brakes_contract` blockers above; after the two fixes a fresh invocation (`589c19d2496f4121aa7d9c82dc4357f2`) passed with the ctest stage under 58 s. This was a diagnosis-bounded retest, not a bound change.

## User Setup Required

None - no external service configuration required.

## Threat Flags

None. No new network endpoint, auth path, file-access pattern or schema change at a trust boundary; the plan only measured scheduling and edited docs and two planning/test files.

## Known Stubs

None.

## Next Phase Readiness

- BND-03 is satisfied: the load sensitivity is measured and the exact trigger recorded with scheduling unchanged and no bound raised.
- BND-04 is satisfied: the same-cycle ordering contract is documentation only and quotes the existing loop order.
- The full sanitizer gate and the headless gate are both green at this wave (CTest 51.66 s and 25.84 s respectively); `src/core.c`, `scripts/check.py`, `CMakeLists.txt` and `tests/original_graphics_game_runner.py` are unchanged.

---

*Phase: 38-research-gate-contract-truth-up-and-profile-9-identity*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: `.planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-02-SUMMARY.md`
- FOUND: commit `898d7d1`
- FOUND: commit `3aa6d1a`
- FOUND: `docs/qualification.md` contains the sanitizer load record and the ordering contract
- FOUND: `CMakeLists.txt`, `scripts/check.py`, `src/core.c` and `tests/original_graphics_game_runner.py` unchanged since the plan base
