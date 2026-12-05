---
phase: 21-non-control-instructions
plan: "06"
subsystem: cpu
tags: [sh-2, profile-6, byte-rmw, tas, headless]

# Dependency graph
requires:
  - phase: 21-05
    provides: Profile 6 arithmetic, comparisons, shifts, and test harness patterns
provides:
  - Profile 6 GBR byte read-modify-write, TST.B, and TAS.B execution/refusal coverage
  - Successful execution coverage for all 129 non-control SH-2 decoded forms
  - Updated Profile 6 API scope and observation limits
affects: [21-07, phase-22-branches-and-exceptions]

# Actuals (#2632), measured as chars/4 over the realized code and documentation diff.
actuals:
  tokens: 9717
  tasks: 2
  commits: 2
commits: 2
plan_head_before: b6c6c15262425343660ae6fe293b651df0f990ad
plan_head_after: f4e84ae6d94af96c4149a94810a4ca8fd33eaaf3

# Tech tracking
tech-stack:
  added: []
  patterns:
    - Count ISA coverage only after a literal opcode's successful result is checked
    - Perform byte RMW through bounded core bus reads and writes with staged state commit

key-files:
  created: []
  modified:
    - src/sh2.c
    - tests/sh2_noncontrol_contract.c
    - tests/fixtures/sh2-noncontrol/vectors.h
    - docs/api-contract.md

key-decisions:
  - "Keep byte RMW within the existing serialized core read/write boundary; commit TAS T only after its byte write succeeds."
  - "Define the profile coverage boundary as the 129 non-control decoded forms and keep unsupported control forms explicit."

patterns-established:
  - "Runtime form accounting is tied to completed literal-vector observations and reports any missing form by name."
  - "Headless check results describe only the selected software observations and do not establish hardware fidelity."

requirements-completed: [ISA-01, ISA-02, ISA-03, ISA-04, ISA-05]

coverage:
  - id: D1
    description: "Profile 6 byte RMW, TST.B, and TAS.B preserve staged state on refused accesses."
    requirement: ISA-01
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize; sh2_noncontrol_contract"
        status: pass
    human_judgment: false
  - id: D2
    description: "The contract harness observes successful results for all 129 non-control forms and rejects an unsupported branch control."
    requirement: ISA-02
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless; sh2_noncontrol_contract"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize; sh2_noncontrol_contract"
        status: pass
    human_judgment: false
  - id: D3
    description: "The Profile 6 API section records current behavior, refusal scope, and headless evidence limits."
    requirement: ISA-05
    verification:
      - kind: other
        ref: "Manual review against the implementation and fresh plain/sanitized headless reports"
        status: pass
    human_judgment: false

# Metrics
duration: 25min
completed: 2026-12-05
status: complete
---

# Phase 21 Plan 06: Non-control instructions Summary

**Profile 6 byte RMW and TAS with successful, checked execution coverage for all 129 non-control forms.**

## Performance

- **Duration:** 25 min
- **Started:** 2026-12-05T02:42:15Z
- **Completed:** 2026-12-05T03:06:43Z
- **Tasks:** 2
- **Files modified:** 4

## Accomplishments

- Implemented GBR byte RMW and TST.B through the bounded core bus API. TAS.B updates T only after the byte write succeeds; refusal checks verify staged state remains unchanged.
- Added successful literal cases for missing decoded forms and a runtime assertion requiring exactly 129 non-control forms, with the missing form named on failure. An unsupported BT/S case confirms the control-flow boundary.
- Updated the existing Profile 6 API section to match observed byte maps, refusal behavior, special-register policy, branch limits, and the limits of headless evidence.

## Verification

- `./scripts/check.sh --headless` passed: 41 selected, zero failures, zero skips. The SH-2 contract reported 129/129 forms; the profiles 1–5 classification sweep and incomplete-control checks passed.
- `./scripts/check.sh --headless --sanitize` passed after one transient timeout in the graphics test's bounded negative control. The isolated graphics contract then passed, and one full retry passed with the existing deadlines and exact selection unchanged: 41 selected, zero failures, zero skips, no sanitizer report.
- Task 1's tracer sanitizer run passed before Task 2 expansion: 41 selected, zero failures or skips. The verification route remained headless; installed and native routes were not run.
- These are software test observations. They do not establish hardware timing, hardware fidelity, or native-host behavior.

## Task Commits

1. **Task 1: Observe read-modify-write success and the separate write-refusal path** — `e996d0c` (`feat`)
2. **Task 2: Close the 129-form coverage assertion and current docs** — `f4e84ae` (`feat`)

The plan-head measurement covers two task commits, from `b6c6c15262425343660ae6fe293b651df0f990ad` through `f4e84ae6d94af96c4149a94810a4ca8fd33eaaf3`.

## Files Modified

- `src/sh2.c` — GBR byte RMW, TST.B, and TAS.B execution.
- `tests/sh2_noncontrol_contract.c` — successful-form accounting and refusal assertions.
- `tests/fixtures/sh2-noncontrol/vectors.h` — literal vectors that exercise the complete non-control set.
- `docs/api-contract.md` — Profile 6 scope and evidence limits.

## Decisions Made

- Byte RMW uses the existing serialized `vs_core_read`/`vs_core_write` boundary, and TAS commits T only after a successful write.
- Coverage records a form only after its literal case has passed the expected result checks; unsupported control forms remain explicit.

## Deviations from Plan

None — plan executed as written.

## Issues Encountered

- One full sanitizer run hit the graphics negative-control subprocess's existing 10-second limit. The selected graphics contract passed in isolation, and a full retry passed within the unchanged 300-second check deadline. No deadline or test selection was altered.
- The managed workspace initially blocked repository index-lock writes. The exact plan files were staged and committed through the authorized elevated path; owner-modified planning files and `.DS_Store` files were left unstaged.

## User Setup Required

None — no external service configuration required.

## Next Phase Readiness

Plan 21-06 is complete. Phase 21 Plan 21-07 remains before Phase 22; this plan does not produce the Phase 22 oracle inventory or qualify native hardware behavior.

## Self-Check: PASSED

- This summary exists at the planned path.
- Task commits `e996d0c` and `f4e84ae` are ancestors of the recorded plan head.

---
*Phase: 21-non-control-instructions*
*Completed: 2026-12-05*
