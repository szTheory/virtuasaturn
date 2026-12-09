---
phase: 25-acceptance-and-frame
plan: "01"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, interrupts, acceptance, frame, rte, c17, cmake]

requires:
  - phase: 24-raster-and-scu-registers
    provides: profile-6 SCU device core, IMS/IST state and vs_scu_accept clear-one-bit body
  - phase: 23-proof-and-qualification
    provides: profile-6 CPU route, test-injected entry seam and 44-test headless gate
provides:
  - src/scu.c:vs_scu_select_source (highest-level pending unmasked source, fixed tie order)
  - src/core.c:deliver_profile6_interrupt and the tick-loop delivery/CPU-step skip
  - tests/scu_raster_contract.c:scu_accept_delivery_case, scu_level_vector_case, scu_rte_resume_case
affects: [25-02 inhibit/slot rows, 25-03 accounting/IST-clear rows, 26 sleep wake, 27 qualification]

actuals:
  tokens: 3944
  tasks: 2
  commits: 2
  plan_head_before: 903a693e4b03d3cd4b49decb69a832d0443454f3
  plan_head_after: 45f1b48b6d2195260def2692d0420a5a45d5a22d

tech-stack:
  added: []
  patterns:
    - Device-owned source selection returns an index; the loop maps level 15-i and vector 0x40+i
    - Additive delivery wrapper over the existing vs_sh2_enter_interrupt; accept only on ENTERED
    - Accepted or faulted tick skips the CPU step; tick increments stay unconditional

key-files:
  created: []
  modified:
    - src/scu.h
    - src/scu.c
    - src/core.c
    - tests/scu_raster_contract.c

key-decisions:
  - "vs_scu_select_source scans i=0..3 (level 15-i, vector 0x40+i), requiring pending, unmasked and level > SR; the first match is the highest level and the fixed tie order."
  - "deliver_profile6_interrupt returns 0 for a waiting CPU (SLEEP wake stays Phase 26) and calls vs_scu_accept only on VS_SH2_INTERRUPT_ENTERED, so a failed entry loses no event."
  - "The CPU step is guarded by !accepted_tick && fault == NONE; instruction counters stay inside the step loop, so an accepted tick costs one tick and zero instructions."
  - "Profiles 1-5 are untouched because both the delivery call and the CPU-step skip are gated on is_sh2_profile."

requirements-completed: [INT-01]

coverage:
  - id: D1
    description: "A pending unmasked profile-6 source is selected, framed, vectored and entered end-to-end through vs_instance_advance with one-tick/zero-instruction accounting"
    requirement: "INT-01"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_accept_delivery_case"
        status: pass
    human_judgment: false
  - id: D2
    description: "Level-vs-SR gate, per-source VBR+4n handler map and RTE resume of the exact saved PC"
    requirement: "INT-01"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_level_vector_case, #scu_rte_resume_case"
        status: pass
    human_judgment: false

duration: 3min
completed: 2026-12-09
status: complete
---

# Phase 25 Plan 01: Production Interrupt Delivery, Stacked Frame and RTE Resume Summary

**Pending profile-6 sources now deliver through the production tick loop: highest-level selection, stacked non-delayed frame, VBR+4n vector, IST clear-on-acceptance and RTE resume, pinned by three white-box contract cases.**

## Performance

- **Duration:** ~3 min
- **Started:** 2026-12-09T08:18:31Z
- **Completed:** 2026-12-09T08:20:57Z
- **Tasks:** 2
- **Files modified:** 4

## Accomplishments

- Added `vs_scu_select_source` in `src/scu.c`/`src/scu.h`: it scans indices 0..3 (VBlank-IN, VBlank-OUT, HBlank-IN, Timer 0), keeps only pending (`ist`), unmasked (`ims` bit 0 = enabled) sources whose level (`15 - i`) exceeds SR I3-I0, and returns the first match — the highest level under the fixed tie order.
- Added `static deliver_profile6_interrupt` in `src/core.c`: refuses a waiting CPU (SLEEP wake stays Phase 26), selects a source, enters via the existing `vs_sh2_enter_interrupt(15 - i, 0x40 + i)`, and calls `vs_scu_accept` only on `VS_SH2_INTERRUPT_ENTERED`; a fault returns without clearing IST and a refusal runs the CPU step normally.
- Wired delivery once per consumed tick after `vs_scu_tick` and before the CPU step, gated on `is_sh2_profile`. The CPU-step loop now runs only under `!accepted_tick && instance->fault.kind == VS_GUEST_FAULT_NONE`, so an accepted or faulted tick dispatches no instruction while tick increments stay unconditional.
- Added the Task 1 tracer `scu_accept_delivery_case`: proves the stacked frame (saved SR at SP+4, saved PC at SP, SP -= 8), SR I=level, `VBR+4*0x40` handler, `delay_pending == 0`, IST bit 0 cleared, `accepted[0] == 1`, and `consumed_ticks == 1` with `consumed_instructions == 0` and `instructions == 0`.
- Added `scu_level_vector_case`: for each source, refusal at level == I (loaded NOP steps, PC advances, IST stays pending) and acceptance at level > I into that source's distinct `VBR+4n` handler, plus the all-pending/highest-wins row where only VBlank-IN (vector 0x40) enters.
- Added `scu_rte_resume_case`: handler MOV executes, RTE restores SP/SR and latches `delay_target == saved_pc`, and the RTE delay-slot NOP completes to the exact saved PC with `delay_pending == 0`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Production source selection + delivery wrapper and the end-to-end tracer** - `a14bcb6` (feat)
2. **Task 2: Level-vs-SR gate, per-source vector map and RTE resume** - `45f1b48` (test)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `src/scu.h` - `vs_scu_select_source` declaration
- `src/scu.c` - `vs_scu_select_source` implementation with the SCU Table 2.1 source comment and `[U]` IST-clear policy label
- `src/core.c` - `deliver_profile6_interrupt` wrapper, the once-per-tick delivery call and the CPU-step skip
- `tests/scu_raster_contract.c` - `scu_accept_delivery_case`, `scu_level_vector_case`, `scu_rte_resume_case`, the level/vector setup helper and their registration from `main`

## Decisions Made

- Selection lives in the SCU device and returns an index; the tick loop owns the level/vector mapping and the entry/accept ordering. This keeps device mask semantics in `scu.c` and accounting in `core.c`.
- The delivery wrapper is additive: `vs_sh2_enter_interrupt`, `vs_core_exception_frame`, RTE and `terminal_waiting` are unchanged, so the Phase 22/24 seam contracts keep proving the primitives directly.
- The CPU-step skip and the delivery call are both gated on `is_sh2_profile`; profiles 1-5 keep `accepted_tick == 0` and the unchanged loop.

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

None. No hardcoded placeholders or unwired data paths were introduced.

## Threat Flags

None. No new network, auth or file-access surface was added; the guest-controlled VBR/SP/vector path reuses the existing `vs_core_exception_frame` preflight, and `vs_scu_accept` is called only on a successful entry (T-25-01, T-25-02, T-25-05 mitigated).

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- INT-01 (level-vs-SR gate, stacked frame, vector, no-delay entry, RTE resume) is observable end to end through the production tick loop; plan 25-02 can add the inhibit/slot and not-taken BT/S/BF/S rows, and 25-03 the accounting/IST-clear rows.
- `./scripts/check.sh --headless` passes with 44 tests; profiles 1-5 digests and profile-6 exception words are unchanged, and no bound was raised.

---
*Phase: 25-acceptance-and-frame*
*Completed: 2026-12-09*

## Self-Check: PASSED
