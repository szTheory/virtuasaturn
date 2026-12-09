---
phase: 28-boundary-research-gate-and-cram-seam
plan: "02"
subsystem: qualification-gate
tags: [debt, warning-2, warning-1, identity-lists, qualification, headless]

requires:
  - phase: 28-boundary-research-gate-and-cram-seam
    provides: plan 28-01 profile-7 identity, CRAM seam, tile_profile_cram_contract and the 47-test literal
provides:
  - Profile6InterruptState headless negative-control class closing WARNING-2
  - WARNING-1 recorded as mitigated-and-open (no UNIX/TARGET guard on the new test)
  - src/vdp2.c, src/vdp2.h and docs/tile-profile.md in the gate identity list
  - src/vdp2.c/.h in the installed source_identities (COPY_MANIFEST unchanged)
  - Phase 28 qualification delta with the pinned contract and the 46 -> 47 count
affects: [29-cell-plane-decode-and-composition, 31-proof-and-closure]

actuals:
  tokens: 2868
  tasks: 2
  commits: 2
  plan_head_before: afd448f64f0657ab8192d6f17b3ad12a1931c4aa
  plan_head_after: 78b3ccd0325190197b582174f79427243502edb7

tech-stack:
  added: []
  patterns:
    - independently authored literal negative-control record per validator
    - gate identity list naming every new source and doc seam

key-files:
  created: []
  modified:
    - tests/qualification_evidence_contract.py
    - scripts/check.py
    - tests/installed_consumer.py
    - docs/qualification.md

key-decisions:
  - "The interrupt validator's 11-key record satisfies DEBT-01's 'seven fields' wording; every one of the 11 keys is mutated, not just seven."
  - "WARNING-1 stays open (no-guard registration recorded with its trigger); WARNING-2 closes via the synthetic negative-control class."
  - "COPY_MANIFEST is unchanged; only source_identities grows so the installed evidence binds the new seam without altering the copy payload."

patterns-established:
  - "A negative-control class deep-copies an independently authored literal and mutates one key at a time so a validator-side change cannot pass silently."
  - "String keys are mutated to a wrong same-type value, never +1, so the mutation reaches the key-mismatch ValueError rather than a TypeError."

requirements-completed: [DEBT-01]

coverage:
  - id: D1
    description: "WARNING-2 close: every 11-key interrupt field mutated, shape/type/identity controls"
    requirement: "DEBT-01"
    verification:
      - kind: unit
        ref: "qualification_evidence_contract: Profile6InterruptState"
        status: pass
    human_judgment: false
  - id: D2
    description: "Identity lists name the new seam; Phase 28 qualification delta; headless gate at 47"
    requirement: "DEBT-01"
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless"
        status: pass
    human_judgment: false

metrics:
  duration: 18min
  completed: 2026-12-09
  status: complete
---

# Phase 28 Plan 02: Debt disposition and identity accounting Summary

WARNING-2 closes through a headless negative-control class over the full 11-key installed interrupt record, WARNING-1 is recorded as mitigated-and-open, and the gate's identity accounting now names the profile-7/CRAM seam with the Phase 28 qualification delta.

## Performance

- **Duration:** ~18 min
- **Completed:** 2026-12-09
- **Tasks:** 2
- **Files modified:** 4

## Accomplishments

- Added `class Profile6InterruptState(unittest.TestCase)` to `tests/qualification_evidence_contract.py`, driving `installed.validate_profile6_interrupt_state` with an independently authored literal 11-key record. It mutates all nine numeric keys (+1) and both string keys (`component`, `status`) to a wrong same-type value and requires `evidence_profile6_interrupt_state_<key>` in every one of the 11 cases, plus `_shape` for missing/extra keys, the key error for bool/float types, and `_identity` for bad identities. The DEBT-01 "seven fields" wording is satisfied by this superset record. No child, install, configure or native path is invoked.
- Added `docs/tile-profile.md` to the `scripts/check.py` `files` identity list; `src/vdp2.c`/`src/vdp2.h` were already present from Plan 28-01.
- Added `src/vdp2.c` and `src/vdp2.h` to `tests/installed_consumer.py` `source_identities` without touching `COPY_MANIFEST`, so the installed evidence binds the new seam and the copy payload stays unchanged.
- Appended `## Phase 28 boundary, research gate and CRAM seam delta` to `docs/qualification.md`: the cited-or-labelled cycle tuple (04EF/FFFF/FFFF, 44EF explicitly wrong), the one-word PNCN0 `0x8000` form, the CRAM window/mirror/decode, profile-7 identity, WARNING-2 closed, WARNING-1 mitigated-and-open with its trigger, and the headless count 46 -> 47 (the name/count literals and eight white-box includes landed in Plan 28-01).

## Task Commits

1. **Task 1: Close WARNING-2 with the interrupt-state negative controls** - `9511097` (test)
2. **Task 2: Fold the CRAM seam into identities and the qualification delta** - `78b3ccd` (docs)

## Files Created/Modified

- `tests/qualification_evidence_contract.py` - `Profile6InterruptState` negative-control class (4 tests).
- `scripts/check.py` - `docs/tile-profile.md` in the `files` identity list.
- `tests/installed_consumer.py` - `src/vdp2.c`/`src/vdp2.h` in `source_identities`.
- `docs/qualification.md` - Phase 28 delta section.

## Decisions Made

- The 11-key record satisfies the "seven fields" wording by covering a superset; every key is mutated.
- WARNING-1 is mitigated by no-guard registration and explicitly left open with its trigger (non-UNIX host or a changed registration guard).
- `COPY_MANIFEST` is untouched; only `source_identities` grows.

## Deviations from Plan

None - plan executed exactly as written. (`src/vdp2.c`/`src/vdp2.h` were already in the `scripts/check.py` `files` list from Plan 28-01, so Task 2's only additive `check.py` change was `docs/tile-profile.md`.)

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- WARNING-2 is closed and WARNING-1 is recorded open; the headless gate passes at 47 tests on both the plain and sanitizer modes.
- Profile 7 and the CRAM seam are now in the gate's identity accounting, ready for Phase 29 to admit the tile register tuple and render the cell plane.

## Self-Check: PASSED
