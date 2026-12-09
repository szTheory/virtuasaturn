---
phase: 21-non-control-instructions
plan: 01
subsystem: cpu-core
tags: [sh2, profile-6, headless-tests, instruction-vectors]
requires: []
provides:
  - Profile 6 MOVT execution from the canonical SR.T bit, with profiles 1-5 classification preserved
  - Explicit zero initialization for SR, GBR, VBR, MACH, MACL and PR on reset and direct load
  - Registered manual-derived one-step SH-2 contract vectors and headless source identities
affects: [21-02, 21-03, 21-04, 21-05, 21-06, 21-07]
tech-stack:
  added: []
  patterns: [textual white-box translation unit, named architecture snapshots, bounded public guest execution]
key-files:
  created:
    - tests/sh2_noncontrol_contract.c
    - tests/fixtures/sh2-noncontrol/vectors.h
    - .planning/phases/21-non-control-instructions/21-01-LAUNCH-REVIEW.md
  modified:
    - src/sh2.h
    - src/core.c
    - src/sh2.c
    - tests/profile6_contract.c
    - .planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json
    - CMakeLists.txt
    - scripts/check.py
    - docs/api-contract.md
    - tests/qualification_evidence_contract.py
key-decisions:
  - "Represent T only as bit 0 of SR; writes use the documented writable mask and MOVT is enabled only by the profile 6 rules."
  - "Treat the six special-register zero values as provisional software-model defaults, not measured Saturn reset values."
  - "Keep the reusable vector runner headless and fixture-free, with source and vector-header SHA identities required in its evidence."
patterns-established:
  - "Manual-derived rows execute one guest instruction through create, direct load, bounded advance and public memory read."
  - "White-box CPU checks compare named fields explicitly and never compare structure padding."
requirements-completed: []
coverage:
  - id: D1
    description: "Profile 6 MOVT reads canonical SR.T, while the existing profile classification regression remains covered."
    requirement: ISA-01
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless (profile6_contract and cpu_classification_sweep)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The manual-vector harness observes SR-preserving MOVT and the reset/direct-load special-register defaults."
    requirement: ISA-03
    verification:
      - kind: unit
        ref: "./scripts/check.sh --headless (sh2_noncontrol_contract)"
        status: pass
    human_judgment: false
commits: 2
plan_head_before: ec4034a5585255a68c4dc53b2ee6e706c7bba69f
plan_head_after: 0eb913f33b7238e777758dd36cdc61655deedc9f
actuals:
  tokens: 11649
  tasks: 2
  commits: 2
duration: 35min
completed: 2026-12-04
metrics:
  duration: 35min
  completed: 2026-12-04
status: complete
---

# Phase 21 Plan 01: Profile 6 MOVT and non-control vectors Summary

Profile 6 now executes MOVT from a canonical SR.T bit, and a registered headless harness checks manual-derived one-step vectors and explicit CPU model defaults.

## Performance

- **Duration:** 35 min
- **Started:** 2026-12-04T22:38:07Z
- **Completed:** 2026-12-04T23:12:53Z
- **Tasks:** 2
- **Files modified:** 11

## Accomplishments

- Replaced the separate T field with SR-backed flag helpers, kept the writable SR mask, added a distinct profile 6 rule, and executed MOVT only under that rule. The profile 6 guest writes T=1 and T=0 to WorkRAM-H; profile 4 still refuses MOVT, and the profiles 1-5 classification sweep remains unchanged.
- Explicitly cleared SR, GBR, VBR, MACH, MACL and PR during reset and successful direct load. Added tests that begin from nonzero sentinels and verify PC and stack setup after each lifecycle operation.
- Added a reusable manual-derived vector table and a white-box contract that exercises MOVT, comparisons, legacy NOP/SLEEP and existing MOV/ADD forms through bounded guest execution. CMake and the headless check require the test and both source identities.
- Updated the API contract to describe the six software defaults and mark Phase 20's 23-form classification equality as historical evidence.

## Verification

- Task 1's first headless check failed only `direct_load_contract`: its source-slice assertion depended on a comment anchor changed during the SR edit. The comment phrase was restored, then the single allowed retest passed all 40 selected tests with no skips. The post-commit tracer feedback check also passed all 40 selected tests.
- Task 2's first headless check built and selected the expected set, but `qualification_evidence_contract` still asserted that the headless set contained 40 tests. After updating that exact count to 41, the one bounded retest passed all 41 selected tests with no failures or skips. The evidence report contains SHA-256 identities for both `tests/sh2_noncontrol_contract.c` and `tests/fixtures/sh2-noncontrol/vectors.h`.
- The independent [headless selection review](21-01-LAUNCH-REVIEW.md) found no launch, selection or identity issues. No native or installed-route test was run.

### Wave-level verification

- `./scripts/check.sh --headless` passed after the plan commits. Its non-canonical evidence record is `build/headless/headless-evidence.json`; native and installed-route tests were not run.
- `./scripts/check.sh --headless --sanitize` passed after the plan commits. Its non-canonical evidence record is `build/headless-sanitize/headless-evidence.json`; native and installed-route tests were not run.
- Post-wave gates found no schema drift, skipped codebase drift because the project has no `STRUCTURE.md`, and found no UI files requiring a safety review.
- These are wave-level results and remain separate from the per-task results above.

## Task Commits

1. **Task 1: Observe MOVT in a profile 6 guest with one canonical SR** — `20cb261` (`feat`)
2. **Task 2: Register the manual vector harness and pin reset and load behavior** — `0eb913f` (`test`)

The measured plan ledger contains two task commits, from `ec4034a5585255a68c4dc53b2ee6e706c7bba69f` through `0eb913f`. The plan metadata commit is recorded in the final closeout.

## Files Created/Modified

- `src/sh2.h`, `src/core.c`, `src/sh2.c` — canonical status state, profile rules and MOVT execution.
- `tests/profile6_contract.c` — public profile 6 guest result and profile 4 refusal coverage.
- `tests/sh2_noncontrol_contract.c`, `tests/fixtures/sh2-noncontrol/vectors.h` — bounded instruction rows and explicit architectural/memory observations.
- `CMakeLists.txt`, `scripts/check.py`, `tests/qualification_evidence_contract.py` — fixture-free headless registration, source identities and the updated exact test count.
- `docs/api-contract.md` — historical qualification wording and software model defaults.
- `.planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json` — only the planned `outcome_pinned` value changed.
- `.planning/phases/21-non-control-instructions/21-01-LAUNCH-REVIEW.md` — independent clean review of the launch and selection paths.

## Decisions Made

- Profile 6 has a distinct CPU rule for future admitted forms while retaining the direct-load fetch, admission and delay behavior shared with profiles 3-5.
- SR.T is the sole T-bit storage. Flag updates preserve other writable SR bits and clear reserved bits through the writable mask.
- Zero values for SR, GBR, VBR, MACH, MACL and PR are explicit software-model policy; the contract makes no claim about hardware reset values.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Preserved the source marker used by the direct-load mutation contract**

- **Found during:** Task 1
- **Issue:** The first headless check's `direct_load_contract` mutation assertion could not find its expected source comment anchor after the SR edit.
- **Fix:** Restored the anchor phrase without changing the code behavior.
- **Files modified:** `src/sh2.c`
- **Verification:** The bounded Task 1 retest and post-commit tracer feedback check both passed.
- **Committed in:** `20cb261`

**2. [Rule 1 - Bug] Updated the headless-count invariant for the newly registered test**

- **Found during:** Task 2
- **Issue:** `qualification_evidence_contract` hard-coded 40 tests after the plan correctly added a 41st required headless test.
- **Fix:** Changed only the expected count from 40 to 41.
- **Files modified:** `tests/qualification_evidence_contract.py`
- **Verification:** The bounded Task 2 retest passed all 41 tests with no failures or skips.
- **Committed in:** `0eb913f`

**Total deviations:** 2 auto-fixed issues. Both were directly required to keep the existing checks aligned with this plan's source and test registration. No architectural scope changed.

## Issues Encountered

Both first-run failures were limited to stale test anchors and invariants, were preserved in the task logs until the summaries were written, and were resolved with the bounded retests recorded above.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model. The independent launch review confirmed the new test is fixture-free, classified as headless, absent from the native set and included with both source identities.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Plan 21-02 can add its instruction-family implementation and targeted vectors to the registered harness. No user action is needed.

---
*Phase: 21-non-control-instructions*
*Completed: 2026-12-04*

## Self-Check: PASSED

- Summary, contract, vector header and launch review files exist.
- Task commits `20cb261` and `0eb913f` are ancestors of HEAD.
