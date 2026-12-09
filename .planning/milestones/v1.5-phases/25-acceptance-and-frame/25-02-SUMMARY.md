---
phase: 25-acceptance-and-frame
plan: "02"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, interrupts, inhibit, delay-slot, acceptance, c17, cmake]

requires:
  - phase: 25-acceptance-and-frame
    provides: production profile-6 delivery wrapper, selection and the one-tick/zero-instruction accepted tick from Plan 25-01
  - phase: 22-branches-and-exceptions
    provides: existing interrupt_inhibit_next flag, sh2_is_interrupt_inhibit_form and the seam-side inhibit fixtures
provides:
  - tests/scu_raster_contract.c:scu_make_inhibit_instance
  - tests/scu_raster_contract.c:scu_inhibit_slot_case
  - tests/scu_raster_contract.c:scu_notaken_conditional_case
affects: [25-03 accounting/IST-clear rows, 26 sleep wake, 27 qualification]

actuals:
  tokens: 2556
  tasks: 2
  commits: 2
  plan_head_before: 79f871871577fe3e5c6264dee2975f59d0f77fc6
  plan_head_after: dc6813e0886d659b196a5fc196d2532c4977e15a

tech-stack:
  added: []
  patterns:
    - Pre-set interrupt_inhibit_next before the first advance so the pending source is refused on the form-execution tick
    - Three-tick row shape (form/slot tick, successor tick, next eligible tick) asserts suppression then acceptance
    - Direct-IST HBlank-IN setup with VBR 0x06002000 and vector 0x42

key-files:
  created: []
  modified:
    - tests/scu_raster_contract.c

key-decisions:
  - "The inhibit rows pre-set cpu->interrupt_inhibit_next = 1 before the first advance; without it the pending HBlank-IN source is accepted on tick 0 before the form executes and the slot/form asserts are unreachable."
  - "Each row drives the real production tick loop (vs_instance_advance) with direct IST setup, matching scu_accept_case rather than a real-event HBlank walk, for white-box determinism."
  - "The eight special-register families are exercised through the production path with the same three-tick pattern; the memory forms use the worked WorkRAM slot 0x06000200 and R1=0 for the register forms."

requirements-completed: [INT-02]

coverage:
  - id: D1
    description: "No acceptance in a delayed-branch delay slot; the slot completes and the next eligible instruction accepts the still-pending source"
    requirement: "INT-02"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_inhibit_slot_case"
        status: pass
    human_judgment: false
  - id: D2
    description: "No acceptance on the instruction after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L; the successor clears the inhibit and the next eligible instruction accepts"
    requirement: "INT-02"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_inhibit_slot_case"
        status: pass
    human_judgment: false
  - id: D3
    description: "A not-taken BT/S or BF/S latches no delay slot but inhibits the following instruction; the next eligible instruction accepts"
    requirement: "INT-02"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_notaken_conditional_case"
        status: pass
    human_judgment: false

duration: 2min
completed: 2026-12-09
status: complete
---

# Phase 25 Plan 02: Inhibit and Slot Suppression on the Production Path Summary

**Production profile-6 acceptance now honors the existing interrupt_inhibit_next flag: no entry in a delayed-branch slot or after any LDC/STC/LDS/STS form, a not-taken BT/S/BF/S inhibits its successor without a slot, and the next eligible tick accepts the still-pending source.**

## Performance

- **Duration:** ~2 min
- **Started:** 2026-12-09T08:24:28Z
- **Completed:** 2026-12-09T08:26:03Z
- **Tasks:** 2
- **Files modified:** 1

## Accomplishments

- Added `scu_make_inhibit_instance`, a shared inhibit-row setup: a profile-6 guest with the inhibit form at `0x06006000` and a NOP at `+2`, HBlank-IN (level 13, vector `0x42`) pending and unmasked (`ims = 0x0000BFFB`), a handler at `VBR + 4*0x42` (`0x06005000`), SP `0x06003000`, and `interrupt_inhibit_next` pre-set so the source is refused on the form-execution tick.
- Added `scu_inhibit_slot_case` (Task 1): a `BRA 0xA001` delayed branch latches its slot (`pc == INH+2`, `delay_pending == 1`, `interrupt_inhibit_next == 1`) with no acceptance, the slot NOP completes to `INH+6` and clears the flag with still no acceptance, and the next eligible tick enters the handler with saved PC `INH+6`.
- The same three-tick pattern covers one representative of each of the eight families — `LDC R1,SR`, `LDC.L @R1+,SR`, `STC SR,R1`, `STC.L SR,@-R1`, `LDS R1,MACH`, `LDS.L @R1+,MACH`, `STS MACH,R1`, `STS.L MACH,@-R1` — asserting `delay_pending == 0` (no slot), `interrupt_inhibit_next == 1` on the form tick, `== 0` on the NOP successor, and acceptance on the next eligible tick.
- Added `scu_notaken_conditional_case` (Task 2): not-taken `BT/S` (T=0, SR `0x32`) and `BF/S` (T=1, SR `0x33`) latch no slot (`delay_pending == 0`) yet set `interrupt_inhibit_next`; the NOP at `INH+2` clears it and the next eligible tick accepts with saved PC `INH+4`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Delayed-branch slot and the eight special-register form families** - `8edf248` (test)
2. **Task 2: Not-taken BT/S and BF/S inhibit-the-following-instruction** - `dc6813e` (test)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `tests/scu_raster_contract.c` - `scu_make_inhibit_instance`, `scu_inhibit_slot_case`, `scu_notaken_conditional_case`, the `SCU_INH`/`SCU_INH_HANDLER`/`SCU_INH_MEMORY` layout constants and their registration from `main`

## Decisions Made

- The inhibit rows pre-set `cpu->interrupt_inhibit_next = 1` before the first advance. Without that, the pending HBlank-IN source is selected and entered on tick 0 before the form executes, and every `pc == INH+2` / `interrupt_inhibit_next == 1` assert is unreachable.
- Each row drives the production `vs_instance_advance` tick loop with direct IST setup (the established white-box style), not a real-event HBlank walk; no production code changed because the eligibility gate already refuses when the flag is set.
- The delayed-branch slot uses `BRA 0xA001` (target `INH+6`) and the memory forms reuse the worked WorkRAM slot `0x06000200`, with `R1 = 0` for the register forms and `0x06000204` for the pre-decrement stores, mirroring `sh2nc_run_interrupt_special_fixture`.

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

None. No hardcoded placeholders or unwired data paths were introduced.

## Threat Flags

None. No new network, auth or file-access surface was added; the rows read and write only in-range WorkRAM and the inhibit/slot state is CPU model-policy state, not guest-mutable memory (T-25-03 mitigated).

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- INT-02 (delayed-branch slot and special-register-form suppression, not-taken BT/S/BF/S inhibit, next-eligible acceptance) is now observable end to end through the production tick loop on top of Plan 25-01's delivery path.
- `./scripts/check.sh --headless` passes with 44 tests; profiles 1-5 and profile-6 exception words are unchanged, and no bound was raised. Plan 25-03 can add the accounting/IST-clear rows.

---
*Phase: 25-acceptance-and-frame*
*Completed: 2026-12-09*

## Self-Check: PASSED

- FOUND: tests/scu_raster_contract.c
- FOUND: 8edf248 (Task 1)
- FOUND: dc6813e (Task 2)
- FOUND: .planning/phases/25-acceptance-and-frame/25-02-SUMMARY.md
