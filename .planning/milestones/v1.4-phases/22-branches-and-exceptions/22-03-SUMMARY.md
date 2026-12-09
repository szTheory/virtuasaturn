---
phase: 22-branches-and-exceptions
plan: "03"
subsystem: sh2
tags: [sh2, rte, exceptions, interrupts, delay-slots, headless]

# Dependency graph
requires:
  - phase: 22-01
    provides: "Profile-6 synchronous exception entry and the shared atomic exception-frame path"
  - phase: 22-02
    provides: "Profile-6 delayed branch execution and target latching for RTE's return slot"
provides:
  - "Profile-6 RTE restores PC and masked SR transactionally, then executes the restored-PC slot"
  - "Private injected maskable-interrupt entry and pure waiting eligibility observation"
  - "Independent interrupt-inhibit state for delayed branches and special-register transfers"
affects: [22-04, 22-05, phase-23]

# Actuals (#2632), measured as chars/4 over the realized source diff.
actuals:
  tokens: 17333
  tasks: 3
  commits: 6
commits: 6
plan_head_before: 48f41a90edc9cec2c0fcd2c3586ee724a887f443
plan_head_after: 694a0241c4a47edc62b8e75d8f4fb4f2b6a98f8a

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Stage ordered exception-return reads before committing architectural state"
    - "Keep interrupt eligibility separate from architectural delay-slot state"

key-files:
  created: []
  modified:
    - src/sh2.c
    - src/sh2.h
    - src/core.c
    - tests/sh2_noncontrol_contract.c
    - tests/fixtures/sh2-noncontrol/vectors.h

key-decisions:
  - "RTE reads saved PC then SR and commits neither unless both reads succeed; restored SR is masked and visible in the delay slot."
  - "Interrupt requests are test-injected only; profile 6 remains publicly unavailable and production waiting never delivers or wakes an interrupt."
  - "The no-accept latch is independent of delay_pending and covers delayed branches, including not-taken BT/S and BF/S, plus the listed special-register transfers."
  - "A successful ordinary instruction releases the no-accept latch; another inhibit point rearms it, and successful synchronous exception entry clears it."

patterns-established:
  - "RTE failure paths preserve the complete CPU and branch-delay snapshot while recording one typed fault at the refused address."
  - "Private test seams can observe eligibility without creating a production interrupt source or wake path."

requirements-completed: [ISA-06, EXC-02, EXC-03, EXC-04]

coverage:
  - id: D1
    description: "Guest TRAPA handler returns through RTE, exposes restored SR in its slot, and reaches the restored target; failed reads preserve state."
    requirement: EXC-02
    verification:
      - kind: unit
        ref: "tests/sh2_noncontrol_contract.c#RTE restore and refusal cases; ./scripts/check.sh --headless"
        status: pass
    human_judgment: false
  - id: D2
    description: "Injected maskable entry and waiting eligibility obey range, mask, health, terminal and public-availability boundaries."
    requirement: EXC-04
    verification:
      - kind: unit
        ref: "tests/sh2_noncontrol_contract.c#injected interrupt entry and waiting cases; sanitized isolated CTest"
        status: pass
    human_judgment: false
  - id: D3
    description: "Every documented branch and special-register no-accept point is independently tracked and released."
    requirement: ISA-06
    verification:
      - kind: unit
        ref: "tests/sh2_noncontrol_contract.c#interrupt inhibit point cases; ./scripts/check.sh --headless"
        status: pass
    human_judgment: false

# Metrics
duration: "~35min (first plan commit through final headless verification; earlier setup is not included)"
completed: 2026-12-05
status: complete
---

# Phase 22 Plan 03: RTE and Internal Interrupt Boundary Summary

Profile-6 exception return, a test-only maskable-entry seam, and independent interrupt-inhibit boundaries are implemented and covered by synthetic SH-2 fixtures.

## Performance

- **Duration:** ~35 minutes, measured from the first plan commit through the final headless check; earlier setup is not included.
- **Measured start:** 2026-12-05T17:58:52Z (first plan commit; setup began earlier)
- **Completed:** 2026-12-05T18:33:26Z
- **Tasks:** 3
- **Files modified:** 5

## Accomplishments

- Implemented transactional RTE restore with ordered PC/SR reads, writable-bit masking, restored status visible in the slot, and exact-state preservation on either read refusal.
- Added a private injected interrupt-entry seam and a pure waiting eligibility check while preserving profile 6's public `interrupts_available == 0` boundary and sticky waits.
- Added `interrupt_inhibit_next` independently of architectural delay slots, with coverage for delayed branch forms, transfer families, false delayed conditionals, chaining, and release.

## Task Commits

Each task's test and implementation changes were committed separately:

1. **Task 1: RTE return and failure behavior** - `d5eed1d` (test), `a006da1` (feat)
2. **Task 2: Private interrupt entry and waiting check** - `6289ccd` (test), `43d6819` (feat)
3. **Task 3: Independent interrupt-inhibit points** - `e6718c6` (test), `694a024` (feat)

## Files Created/Modified

- `src/sh2.c` - staged RTE restoration, private injected interrupt entry, and inhibit transitions.
- `src/sh2.h` - private acceptance state and seam declarations.
- `src/core.c` - injected eligibility observation while production calls supply no pending request.
- `tests/sh2_noncontrol_contract.c` - RTE rollback, interrupt boundary, waiting, and inhibit tests.
- `tests/fixtures/sh2-noncontrol/vectors.h` - independent fixture expectations for inhibit state.

## Decisions Made

- Follow D-08: RTE reads PC then SR and commits only when both bounded reads succeed. Failed reads preserve architectural and delay state and produce one typed fault.
- Keep test-injected level/vector inputs confined to the internal seam. Production has no source, delivery, wake, or guest-visible availability change.
- Follow D-09: interrupt no-accept state is distinct from `delay_pending`; a not-taken BT/S or BF/S has no architectural slot but still inhibits acceptance at the following boundary.
- Keep waiting non-resumable. The test input observes eligibility only and does not wake or dispatch a waiting CPU.

## Deviations from Plan

### Verification limitation

The required full headless sanitizer wrapper ran, but its unrelated `original_graphics_game_contract` child exceeded the existing 10-second runner deadline under parallel CTest load. The same registered headless test passed when run alone after inspecting the exact fixture-free selection and confirming the tree was AppKit OFF with native tests OFF. The wrapper has no supported job-count override, so it was not rerun serially and the unrelated deadline was left unchanged. The sanitized `sh2_noncontrol_contract` target passed.

**Total deviations:** 1 verification limitation; no implementation scope changes.

## Verification

- `./scripts/check.sh --headless` - passed after the final code changes.
- Sanitized `sh2_noncontrol_contract` CTest target - passed 1/1.
- Isolated `original_graphics_game_contract` headless rerun - passed 1/1.
- `./scripts/check.sh --headless --sanitize` - one unrelated graphics child hit its existing 10-second timeout under parallel load; all other selected tests passed.
- Sanitizer selection and the isolated graphics rerun used the AppKit-OFF tree, native tests OFF, and automatic fixture setup excluded. No native test was run.

## Issues Encountered

The load-sensitive graphics runner timeout is outside this plan's source scope. Its 10-second bound and verification behavior remain unchanged; the isolated pass and full-wrapper failure are both recorded above.

## User Setup Required

None - no external service configuration is required.

## Next Phase Readiness

The plan's RTE and internal interrupt-boundary work is ready for downstream Phase 22 plans. The interrupt seam remains test-only, and no hardware timing or address-error delivery is claimed.

---
*Phase: 22-branches-and-exceptions*
*Completed: 2026-12-05*

## Self-Check: PASSED

- Summary file exists at the planned output path.
- All six task commits are ancestors of HEAD.
- Measured task commit count is six; plan head after execution is `694a0241c4a47edc62b8e75d8f4fb4f2b6a98f8a`.
- Stub-pattern scan of the five modified source and test files found no matches.
