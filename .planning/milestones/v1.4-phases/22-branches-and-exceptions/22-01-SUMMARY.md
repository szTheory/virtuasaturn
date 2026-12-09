---
phase: 22-branches-and-exceptions
plan: "01"
subsystem: cpu
tags: [SH-2, profile-6, exceptions, headless-tests]

requires:
  - phase: 21-non-control-instructions
    provides: Canonical decode forms and profile-6 typed-fault/atomic-access patterns.
provides:
  - Profile-6 TRAPA exception entry through the bounded guest bus.
  - General-illegal and slot-illegal vector dispatch for profile 6.
  - Atomic exception-frame failure contracts and a bounded SCSP preflight guard.
affects: [22-02, 22-03, 22-04, 22-05, SH-2 exceptions, profile-6 verification]

actuals:
  tokens: 11650
  tasks: 3
  commits: 5
plan_head_before: 88e150436b4f94cb2ec5f850394e323edf307f36
plan_head_after: 91ce5ffe4e8a574d6be11ee523296f504ae63570

tech-stack:
  added: []
  patterns:
    - Side-effect-free preflight followed by ordered exception-frame commit.
    - Literal instruction words exercise the canonical decoder and dispatch path.

key-files:
  created: []
  modified:
    - src/core.c
    - src/scsp.c
    - src/sh2.c
    - src/sh2.h
    - tests/profile6_contract.c
    - tests/sh2_noncontrol_contract.c

key-decisions:
  - "D-02: Failed exception stack/vector access preserves the pre-entry CPU and mapped frame bytes, then records one typed terminal fault."
  - "D-03: An exception attempt consumes the existing instruction dispatch tick."
  - "D-07: Invalid instructions use vector 4 outside a slot and vector 6 in a real pending slot; slot-illegal entry saves the latched target."

patterns-established:
  - Exception entry stages SR at R15-4, PC at R15-8, then resolves the vector before committing SR followed by PC.
  - Slot-illegal classification precedes instruction effects and profile-6 unsupported-control gates.
  - Failed-entry tests compare full CPU snapshots, mapped bytes, typed faults, and repeated terminal results.

requirements-completed: [EXC-01, EXC-03]
coverage:
  - id: D1
    description: TRAPA writes the defined frame, selects its vector, and runs the handler on the next tick.
    requirement: EXC-01
    verification:
      - kind: unit
        ref: tests/sh2_noncontrol_contract.c#sh2nc_run_trapa_exceptions
        status: pass
      - kind: integration
        ref: ./scripts/check.sh --headless
        status: pass
    human_judgment: false
  - id: D2
    description: General-illegal and slot-illegal words enter vectors 4 and 6 with the defined saved PC and no forbidden slot effects.
    requirement: EXC-01
    verification:
      - kind: unit
        ref: tests/sh2_noncontrol_contract.c#sh2nc_run_illegal_exceptions
        status: pass
      - kind: integration
        ref: ./scripts/check.sh --headless
        status: pass
    human_judgment: false
  - id: D3
    description: Refused exception accesses preserve CPU/frame state, report stable typed faults, and profile-5 preflight rejects out-of-cap budgets safely.
    requirement: EXC-03
    verification:
      - kind: integration
        ref: ./scripts/check.sh --headless --sanitize
        status: pass
    human_judgment: false

duration: 29min
completed: 2026-12-05
status: complete
---

# Phase 22 Plan 01: Profile-6 Exception Dispatch Summary

**Profile 6 now dispatches TRAPA, general-illegal, and slot-illegal exceptions through an atomic bounded frame path.**

## Performance

- **Duration:** 29 minutes
- **Started:** 2026-12-05T16:13:47Z
- **Completed:** 2026-12-05T16:42:29Z
- **Tasks:** 3
- **Files modified:** 6

## Accomplishments

- Implemented TRAPA entry with SR/PC frame ordering, bounded vector lookup, frame/vector alias handling, and next-tick handler execution.
- Added profile-6 vector 4 general-illegal dispatch and vector 6 slot-illegal dispatch for INVALID and all 13 PC-rewriting branch/control/trap forms.
- Pinned failure atomicity across alignment, RAM-edge, VDP1/VDP2 register, and wrapped-address cases; added the profile-5 SCSP tick-budget guard.

## Task Commits

Each task was committed atomically:

1. **Task 1: Dispatch TRAPA through the bounded bus and execute its handler** - `f477341` (RED contract), `50d1901` (implementation).
2. **Task 2: Deliver general-illegal and slot-illegal exceptions** - `cb147a1` (RED contract), `31fc99e` (implementation).
3. **Task 3: Verify failed accesses and the dispatch-budget boundary** - `91ce5ff` (fix and verification contract).

## Files Created/Modified

- `src/core.c` - Shared passive-write preflight and atomic exception-frame access; preserves VDP1 longword refusal classification.
- `src/scsp.c` - Rejects an over-cap private tick budget before addition can wrap.
- `src/sh2.c` - Dispatches TRAPA, general-illegal, and slot-illegal exceptions from canonical decode results.
- `src/sh2.h` - Declares the private bounded exception-frame operation.
- `tests/profile6_contract.c` - Keeps the profile-4/profile-6 comparison limited to admitted instructions now that INVALID words intentionally diverge.
- `tests/sh2_noncontrol_contract.c` - Adds literal exception, refusal, snapshot, and SCSP boundary contracts.

## Decisions Made

- Followed D-07's vector and saved-PC rules: TRAPA saves the next PC, general illegal saves the faulting PC, and a slot-illegal exception saves the latched branch target.
- Followed D-02 by preserving architectural CPU and mapped frame state when any required write or vector read refuses.
- Kept the one-dispatch synthetic tick policy from D-03; this does not claim SH-2 or Saturn cycle timing.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Updated profile-6 compatibility fixtures for the new INVALID-vector behavior**
- **Found during:** Task 2
- **Issue:** The existing profile-4/profile-6 equivalence test included INVALID words, which must now dispatch an exception only on profile 6. The TRAPA refusal fixture also carried fabricated pending-slot state, so it reached vector 6 instead of testing TRAPA's own vector.
- **Fix:** Restricted the equivalence set to admitted non-control words and made the TRAPA refusal fixture an ordinary-flow instruction.
- **Files modified:** `tests/profile6_contract.c`, `tests/sh2_noncontrol_contract.c`
- **Verification:** The focused profile-6 and SH-2 contracts and the full headless check passed.
- **Committed in:** `31fc99e`.

**2. [Rule 1 - Bug] Preserved the VDP1 longword refusal fault class during exception-frame preflight**
- **Found during:** Task 3
- **Issue:** Frame preflight initially classified every passive-write refusal as `DATA_RANGE`, while an ordinary longword write to the VDP1 register window reports `GRAPHICS_CONFIGURATION`.
- **Fix:** Kept exception-frame preparation side-effect-free while mapping that VDP1 width refusal to the existing typed fault class.
- **Files modified:** `src/core.c`, `tests/sh2_noncontrol_contract.c`
- **Verification:** The refusal contract asserted the exact fault class/address and unchanged register bytes; the sanitizer headless suite passed.
- **Committed in:** `91ce5ff`.

**Total deviations:** 2 auto-fixed (1 Rule 1, 1 Rule 3)
**Impact on plan:** Both changes were needed to preserve existing profile behavior and satisfy the selected exception semantics. No production interrupt source, wake path, native test, or hardware claim was added.

## Issues Encountered

- The first full headless run exposed the now-invalid cross-profile comparison; after updating its fixture, the full check passed. A focused exception refusal test also caught the VDP1 fault-class mismatch, which was corrected before sanitizer verification.

## P17 IN-05 Consumer Review

- Reviewed `tests/original_audio_game_consumer.c::run_to` against the actual diff. Its `last_result.consumed_ticks != budget` short-stop check returns before `ticks += budget`; this plan leaves public advance accounting unchanged, so no consumer correction was needed.

## User Setup Required

None - no external service configuration is required.

## Next Phase Readiness

Plan 22-01 is ready for the sequential branch work in 22-02. The headless and sanitizer headless checks passed; the internal interrupt seam remains out of this plan, and no hardware or native qualification is claimed.

## Self-Check: PASSED

- Summary output path exists and all five plan task commits are ancestors of the current plan head.
- No task-added TODO/FIXME/placeholder stubs were found.

---
*Phase: 22-branches-and-exceptions*
*Completed: 2026-12-05*
