---
phase: 24-raster-and-scu-registers
plan: "03"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, raster, interrupts, ims, ist, capability-metadata, qualification, cmake]

requires:
  - phase: 24-raster-and-scu-registers
    provides: profile-6 SCU device core, register window, public queries and TVSTAT read from 24-01/24-02
  - phase: 23-proof-and-qualification
    provides: profile-6 CPU route, test-injected interrupt seam and headless gate
provides:
  - vs_scu_accept clear-one-bit body with accepted counters
  - SCU-02 mask-change clear and acceptance-clear-one contract cases
  - SCU-03 same-tick HBlank-before-Timer0 order and IMS next-tick boundary cases
  - Profile-6 interrupts_available 1 / hardware_timing_qualified 0 metadata and reset SR 0xF0
  - 44-test headless gate literals and prose, W5/W6/W7 debt folds and API-contract documentation
affects: [25 interrupt acceptance, 26 sleep wake, 27 installed qualification and W4 binding]

actuals:
  tokens: 7141
  tasks: 3
  commits: 3
  plan_head_before: 36259ae24c0003f48a5635916f39873829319203
  plan_head_after: 1f3e3c1ee993d651b66b4840e5eb7d02ebd896d1

tech-stack:
  added: []
  patterns:
    - Clear-one-bit acceptance that never touches another source's pending bit
    - Staged IMS write committed as ims = pending_ims; ist &= ims at the next tick boundary
    - Capability metadata gated on is_sh2_profile while profiles 1-5 stay unchanged

key-files:
  created: []
  modified:
    - src/scu.c
    - tests/scu_raster_contract.c
    - src/core.c
    - tests/profile6_contract.c
    - tests/sh2_noncontrol_contract.c
    - tests/installed/consumer.c
    - README.md
    - docs/qualification.md
    - docs/api-contract.md
    - .planning/milestones/v1.4-phases/23-proof-and-qualification/23-02-SUMMARY.md

key-decisions:
  - "vs_scu_accept guards source_index < 4 and clears only that IST bit plus accepted[index]; it is never called by the tick loop."
  - "The mask-change clear is pinned through the guest write path in both directions: an enabled bit clears at the next tick, a masked bit is maintained."
  - "Profile 6 reports interrupts_available 1 for the modeled synthetic sources while hardware_timing_qualified stays 0; production delivery remains Phase 25-26."
  - "Reset and successful direct load set profile-6 SR to 0xF0 (I=15), leaving profiles 1-5 at zero."
  - "W6 removed the stale Phase 22 aggregate by renaming it in the ignored build tree; no tracked file was deleted."

requirements-completed: [SCU-02, SCU-03]

coverage:
  - id: D1
    description: "A masked source stays pending, an IMS write clears enabled sources' pending bits and maintains masked ones at the next tick, and acceptance clears exactly the taken bit while a simultaneous source survives"
    requirement: "SCU-02"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_accept_case"
        status: pass
    human_judgment: false
  - id: D2
    description: "HBlank-IN is processed before the Timer 0 compare at literal tick 768, and an IMS guest write is applied only at the next tick boundary"
    requirement: "SCU-03"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_ordering_case"
        status: pass
    human_judgment: false

duration: 4min
completed: 2026-12-09
status: complete
---

# Phase 24 Plan 03: SCU-02/SCU-03 Acceptance Semantics, Profile-6 Metadata and Debt Folds Summary

**Clear-one-bit acceptance and next-tick IMS semantics pinned in the contract, profile 6 flipped to interrupts-available with SR 0xF0, and the 44-test gate and W5/W6/W7 bookkeeping closed.**

## Performance

- **Duration:** ~4 min
- **Started:** 2026-12-09T06:22:40Z
- **Completed:** 2026-12-09T06:26:43Z
- **Tasks:** 3
- **Files modified:** 10

## Accomplishments

- Replaced the `vs_scu_accept` stub with a body that guards `source_index < 4`, clears exactly that IST bit and increments `accepted[source_index]`.
- Added `scu_accept_case`: VBlank-IN is raised at the line-224 boundary; an enabled IMS write (`0xBFFE`) clears the pending bit at the next tick while a masked write (`0xBFFF`) maintains it; acceptance clears only the taken bit and leaves a simultaneously pending source; a seam-injected entry after lowering SR is accepted.
- Added `scu_ordering_case`: at literal tick 768 both HBlank and Timer 0 are set with `timer0_counter == 1` and neither is set at 767; an IMS guest write leaves `ims` unchanged with `ims_pending == 1` until the next tick applies it.
- Flipped profile-6 metadata in `src/core.c`: reset/load SR `0xF0`, `interrupts_available` 1 for profile 6 only, and the machine string now reads "interrupts available; hardware timing unavailable"; the one-way name `direct-load-sh2-provisional` is unchanged.
- Updated `profile6_contract`, `sh2_noncontrol_contract` and the installed consumer for the new metadata, and confirmed the headless gate passes at 44 tests.
- Folded W5 (corrected the Phase 23 ownership sentence), W6 (renamed the stale Phase 22 aggregate), and W7 (dated correction note on the archived 23-02 summary); W4 and WR-01 stay deferred with their existing triggers.

## Task Commits

Each task was committed atomically:

1. **Task 1: Implement vs_scu_accept and pin SCU-02 mask-change and acceptance-clear** - `ff8ae3d` (feat)
2. **Task 2: Pin SCU-03 ordering and the IMS next-tick boundary** - `a1b02f3` (test)
3. **Task 3: Flip profile-6 metadata, re-pin the 44 gate and fold W5/W6/W7** - `1f3e3c1` (feat)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `src/scu.c` - `vs_scu_accept` body (single-bit clear plus accepted count)
- `tests/scu_raster_contract.c` - `scu_accept_case` (SCU-02) and `scu_ordering_case` (SCU-03)
- `src/core.c` - profile-6 reset/load SR `0xF0`, `interrupts_available` 1, machine-string update
- `tests/profile6_contract.c` - machine string, availability 1, loaded/reset SR `0xF0`
- `tests/sh2_noncontrol_contract.c` - reset/direct-load SR `0xF0`, availability now one
- `tests/installed/consumer.c` - profile-6 `interrupts_available` true (source-level; compiled by the Phase 27 installed route)
- `README.md` - 44-test gate count
- `docs/qualification.md` - W5 correction, 44 counts, Phase 24 delta and cost row, W6/W7 notes, historical 43/43 annotation
- `docs/api-contract.md` - profile-6 capability wording, SR `0xF0`, SCU register window, TVSTAT word read and the two public queries
- `.planning/milestones/v1.4-phases/23-proof-and-qualification/23-02-SUMMARY.md` - dated W7 correction note

## Decisions Made

- Kept acceptance in `src/scu.c` as a test-seam-reachable internal function; the tick loop never calls it, so production delivery remains Phase 25.
- Pinned the mask-change clear through `vs_core_write` (the guest path) in both directions rather than by setting internal state, so the staged-IMS commit is exercised end to end.
- Used the guest SCU write path for the SCU-03 IMS boundary check, preserving the validate-before-commit semantics already pinned in 24-02.
- Reported the retained headless record exactly in the Phase 24 cost row; the run was load-dominated (load 33.27, parallel 1) but inside the unchanged 300 s headless bound.

## Deviations from Plan

None - plan executed exactly as written.

The 43-to-44 gate/count updates (`scripts/check.py` REQUIRED/HEADLESS/files and `tests/qualification_evidence_contract.py` `len(HEADLESS)==44` plus the subset) were already present from 24-01, so Task 3 applied them idempotently with no double count.

## W6 Note

`build/headless-sanitize/headless-evidence.json` was a stale Phase 22 failing aggregate record (12,214 bytes, dated 2026-12-05), not current evidence. It was renamed to `build/headless-sanitize/headless-evidence.phase22-stale.json`. `build/` is gitignored, so the rename is a workspace cleanup and is not a tracked commit; the fresh focused sanitizer observation remains the `LastTest.log` 8/8 result.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- SCU-02 and SCU-03 are observable and passing; profile 6 publicly reports interrupts available with hardware timing unqualified.
- The headless gate passes at 44 tests. `tests/installed/consumer.c` is source-updated but not compiled by the headless gate; it is verified when Phase 27 runs the installed qualification.
- Phase 25 can build production acceptance on `vs_scu_accept` and the IMS/IST semantics; vector selection, stacked frames, inhibit/slot rules, RTE resume and SLEEP wake remain Phases 25-26.

---
*Phase: 24-raster-and-scu-registers*
*Completed: 2026-12-09*

## Self-Check: PASSED
