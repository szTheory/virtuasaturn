---
phase: 25-acceptance-and-frame
plan: "03"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, interrupts, accounting, ist, rte, re-entry, docs, c17, cmake]

requires:
  - phase: 25-acceptance-and-frame
    provides: production delivery, selection, frame, vector and RTE resume from Plan 25-01; inhibit/slot suppression from Plan 25-02
provides:
  - tests/scu_raster_contract.c:scu_accounting_ist_case
  - docs/api-contract.md:Profile 6 interrupt acceptance (Phase 25)
  - docs/qualification.md:Phase 25 acceptance and frame delta and cost row
affects: [26 sleep wake, 27 compiled mutant harness and qualification]

actuals:
  tokens: 6144
  tasks: 2
  commits: 2
  plan_head_before: 7dbd5a175088c3a4fb0e2dc980b31ec9c72c7205
  plan_head_after: 182fe74d9cf1c755e117d21cc6a4b9813a7e403f

tech-stack:
  added: []
  patterns:
    - Accepted tick skips the CPU step; instruction counters stay inside the step loop
    - Direct IST setup with the production tick loop for white-box determinism
    - Cleared accepted IST bit observed after RTE restores SR to 0, so a no-IST-clear mutant re-enters

key-files:
  created: []
  modified:
    - tests/scu_raster_contract.c
    - docs/api-contract.md
    - docs/qualification.md

key-decisions:
  - "The accounting row asserts the per-call consumed_ticks is 1 on both calls while total_ticks is 2, and that instructions advances only on the non-accepted handler tick."
  - "The simultaneous-source row unmasks HBlank-IN and Timer 0 (ims 0x0000BFF3) with VBlank-IN/OUT masked, so the level-13 HBlank wins and its bit alone clears while Timer 0 survives."
  - "The re-entry row leaves HBlank unmasked; the no-IST-clear mutant is observable only after RTE restores SR to 0, because I=13 blocks the same level until then."
  - "The docs state production acceptance is modeled in Phase 25 and keep SLEEP wake/installed qualification deferred to Phases 26-27, preserving the model-policy qualifier and the required Phase 21 hardware-boundary text."

requirements-completed: [INT-04]

coverage:
  - id: D1
    description: "An accepted tick costs one tick and zero instructions; instruction counters increment only on non-accepted ticks"
    requirement: "INT-04"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_accounting_ist_case"
        status: pass
    human_judgment: false
  - id: D2
    description: "Acceptance clears only the taken IST bit and counts only that source; a simultaneously pending source survives and the work query reports it"
    requirement: "INT-04"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_accounting_ist_case"
        status: pass
    human_judgment: false
  - id: D3
    description: "With the accepted source left unmasked, RTE resumes the exact saved PC and no second acceptance occurs"
    requirement: "INT-04"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_accounting_ist_case"
        status: pass
    human_judgment: false
  - id: D4
    description: "Profiles 1-5 digests and profile-6 exception words stay byte-identical; headless count stays 44; metadata unchanged"
    requirement: "Preservation"
    verification:
      - kind: regression
        ref: "scripts/check.sh --headless (44 tests; qualification_evidence_contract)"
        status: pass
    human_judgment: false

duration: 3min
completed: 2026-12-09
status: complete
---

# Phase 25 Plan 03: Acceptance Accounting, IST Clear-One and Documentation Summary

**The production tick loop now proves one-tick/zero-instruction acceptance, IST clear-one with a surviving simultaneous source, and RTE re-entry prevention, and the API and qualification docs state modeled acceptance instead of claiming production delivery is unavailable.**

## Performance

- **Duration:** ~3 min
- **Started:** 2026-12-09T08:29:15Z
- **Completed:** 2026-12-09T08:31:55Z
- **Tasks:** 2
- **Files modified:** 3

## Accomplishments

- Added `scu_accounting_ist_case` to `tests/scu_raster_contract.c` and registered it from `main` (headless count stays 44):
  - **Accounting (INT-04).** A VBlank-IN accepted tick reports `consumed_ticks == 1`, `consumed_instructions == 0` and `instance->instructions == 0`. After masking every source, the handler's first instruction (`MOV #0x11,R0`) dispatches with `consumed_instructions == 1`, `consumed_ticks == 1`, `total_ticks == 2` and `instructions == 1`.
  - **IST clear-one and simultaneous survival.** With `ims = 0x0000BFF3` (HBlank-IN bit 2 and Timer 0 bit 3 enabled) and `ist = HBLANK | TIMER0`, the level-13 HBlank is accepted, `accepted[HBLANK] == 1`, `accepted[TIMER0] == 0`, the HBlank IST bit clears and the Timer 0 bit remains set. `vs_instance_interrupt_work_get` reports the same accepted count and IST.
  - **Re-entry prevention.** With HBlank left unmasked (`ims = 0x0000BFFB`), the handler `MOV`/`RTE`/slot `NOP` sequence resumes at the saved PC `0x06004000`; one further tick with SR restored to 0 accepts no second time, so `accepted[HBLANK]` stays 1.
- Updated `docs/api-contract.md`: the `vs_instance_advance` row notes the profile-6 accepted tick's zero-instruction cost; the no-accept-window and seam paragraphs now describe production delivery; the Phase 24 subsection defers only SLEEP wake and installed qualification; and a new "Profile 6 interrupt acceptance (Phase 25)" subsection documents the source table, level gate, inhibit/slot rules, stacked frame, `VBR + 4n` entry, RTE resume and clear-one accounting with the model-policy qualifier.
- Updated `docs/qualification.md`: narrowed the top-level Unobserved bullet to "guest SLEEP wake and installed qualification (Phases 26-27)", rewrote the Acceptance-clear-one row to state the tick loop calls `vs_scu_accept`, and appended the "Phase 25 acceptance and frame delta" with observed behaviors, model policy, the five in-contract sensitivity controls and a measured Phase 25 cost row.
- Confirmed the preservation invariants with `./scripts/check.sh --headless`: 44 tests pass, profiles 1-5 digests and profile-6 exception words are byte-identical, `interrupts_available` is 1, `hardware_timing_qualified` is 0 and the one-way name `direct-load-sh2-provisional` is unchanged.

## Task Commits

Each task was committed atomically:

1. **Task 1: Pin one-tick accounting, IST clear-one and re-entry prevention** - `de8fd86` (test)
2. **Task 2: Document modeled acceptance and the Phase 25 delta** - `182fe74` (docs)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `tests/scu_raster_contract.c` - `scu_accounting_ist_case` and its registration from `main`
- `docs/api-contract.md` - the new Phase 25 acceptance subsection and the updated production-delivery prose
- `docs/qualification.md` - the Phase 25 delta, narrowed Unobserved bullet, updated acceptance-clear-one row and cost row

## Decisions Made

- The accounting row checks both the per-call `consumed_ticks` (1 on each call) and the cumulative `total_ticks` (2), because `vs_instance_advance` re-zeroes the per-call result while `total_ticks` reads the instance counter.
- The simultaneous-source row masks VBlank-IN/VBlank-OUT so no higher-level source can win, making HBlank the deterministic winner over Timer 0 and isolating the clear-one assertion.
- The re-entry row must wait for RTE to restore SR to 0 before the no-IST-clear mutant becomes observable; while SR still holds I=13 the level gate alone suppresses the same-level source.
- The docs keep the required Phase 21 hardware-boundary sentence and the model-policy qualifier so the qualification evidence contract's policy scan stays green.

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

None. No hardcoded placeholders or unwired data paths were introduced.

## Threat Flags

None. No new network, auth or file-access surface was added; the rows read and write only in-range WorkRAM and exercise the existing SCU/CPU state (T-25-04 mitigated by the clear-one and simultaneous-source assertions).

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- INT-04 (one-tick/zero-instruction accounting, IST clear-one, simultaneous-source survival and RTE re-entry prevention) is observable end to end through the production tick loop.
- The five Phase-27 mutant targets are covered now as in-contract sensitivity assertions; the compiled source-mutation harness remains Phase 27 QUAL-02.
- SLEEP wake, `terminal_waiting` and partition invariance remain Phase 26; `./scripts/check.sh --headless` passes at 44 with all digest/metadata invariants intact.

---
*Phase: 25-acceptance-and-frame*
*Completed: 2026-12-09*

## Self-Check: PASSED

- FOUND: tests/scu_raster_contract.c
- FOUND: docs/api-contract.md
- FOUND: docs/qualification.md
- FOUND: de8fd86 (Task 1)
- FOUND: 182fe74 (Task 2)
- FOUND: .planning/phases/25-acceptance-and-frame/25-03-SUMMARY.md
