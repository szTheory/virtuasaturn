---
phase: 26-wake-and-terminal-policy
plan: "02"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, sleep, wake, terminal-policy, raster, sleep-ticks, c17, cmake]

requires:
  - phase: 26-wake-and-terminal-policy
    plan: "01"
    provides: frame-scoped wake predicate and the wakeable-level terminal gate
  - phase: 25-acceptance-and-frame
    provides: profile-6 source selection, production delivery and the 44-test headless gate

provides:
  - src/sh2.c:sh2_enter_interrupt_common (shared entry helper with allow_waiting)
  - src/sh2.c:vs_sh2_wake_interrupt (additive wake entry; clears waiting only on ENTERED)
  - src/core.c: wake branch in deliver_profile6_interrupt
  - src/core.c: sleep_ticks accounting with the disjoint instruction/entry/sleep partition
  - tests/scu_raster_contract.c: scu_sleep_wake_case, scu_terminal_sleep_case, scu_timer0_wake_case, scu_budget_sleep_case

affects: [26-03 partition invariance, 27 qualification]

actuals:
  tokens: 5239
  tasks: 2
  commits: 2
  plan_head_before: 4b95a3fd918f360c84f3de5ef0bfb9a5c62fddc6
  plan_head_after: 2aa5b885cb9f7537195817d0b6b934f513b97079

tech-stack:
  added: []
  patterns:
    - Additive CPU entry variant over a shared static helper; the pinned seam keeps allow_waiting = 0
    - Clear waiting_for_interrupt only on VS_SH2_INTERRUPT_ENTERED so a fault/refusal preserves sleep state
    - Capture was_waiting before the delivery/CPU step; sleep_ticks increments only on was_waiting && !accepted_tick
    - Disjoint tick partition consumed = instruction + accepted entry + sleep

key-files:
  created: []
  modified:
    - src/sh2.c
    - src/sh2.h
    - src/core.c
    - src/scu.h
    - include/virtuasaturn/core.h
    - tests/scu_raster_contract.c

key-decisions:
  - "vs_sh2_enter_interrupt keeps its exact signature and waiting refusal by calling sh2_enter_interrupt_common(..., allow_waiting=0); vs_sh2_wake_interrupt is the only new symbol and clears waiting_for_interrupt only on VS_SH2_INTERRUPT_ENTERED."
  - "deliver_profile6_interrupt still selects a pending source first, then branches to the wake variant for a waiting CPU; vs_scu_accept runs only on ENTERED and a fault/refusal returns 0 without clearing IST."
  - "The SLEEP tick is an instruction tick (was_waiting=0) and the wake entry tick is an accepted entry tick (accepted_tick=1), so neither is a sleep tick; consumed = instruction + accepted entry + sleep."
  - "The test guest keeps pc == 0x06002108 but uses VBR 0x06000000 (vector slot 0x06000108) instead of the plan's 0x06002000, which would put the vector slot at 0x06002108 and collide it with the handler address."

requirements-completed: [INT-03]

coverage:
  - id: D1
    description: "A mask-0 sleeping profile-6 CPU wakes at the next eligible source; entry costs one tick/zero instructions, clears waiting, saves SLEEP+2 at SP, clears the source IST bit; the pinned vs_sh2_enter_interrupt waiting refusal is unchanged"
    requirement: "INT-03"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_sleep_wake_case"
        status: pass
      - kind: unit
        ref: "tests/sh2_noncontrol_contract.c (waiting CPU cannot accept, unchanged)"
        status: pass
    human_judgment: false
  - id: D2
    description: "sleep_ticks counts pure waiting ticks only, giving the disjoint invariant; mask 15, all-masked IMS, TENB=0 and T0C=264 stay terminal; budget-before-source reports BUDGET_EXHAUSTED with 99 sleep ticks"
    requirement: "INT-03"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_terminal_sleep_case, #scu_timer0_wake_case, #scu_budget_sleep_case"
        status: pass
      - kind: regression
        ref: "./scripts/check.sh --headless (44 tests, 0 failed)"
        status: pass
    human_judgment: false

duration: 15min
completed: 2026-12-09
status: complete
---

# Phase 26 Plan 02: Wake-Capable Entry and Sleep Accounting Summary

**A mask-0 sleeping profile-6 CPU now wakes at the next eligible source through the production tick loop — one tick, zero instructions, saved PC after SLEEP — while `sleep_ticks` counts only pure waiting ticks under a disjoint partition and the pinned `vs_sh2_enter_interrupt` waiting refusal stays untouched.**

## Performance

- **Duration:** ~15 min
- **Started:** 2026-12-09T04:28Z (approx.)
- **Completed:** 2026-12-09T04:44Z (approx.)
- **Tasks:** 2
- **Files modified:** 6

## Accomplishments

- Factored the body of `vs_sh2_enter_interrupt` into `static sh2_enter_interrupt_common(instance, cpu, source_level, vector_number, allow_waiting)` in `src/sh2.c`. The `cpu->waiting_for_interrupt != 0U` refusal is applied only when `allow_waiting == 0`; the vector address, NULL/vector checks, `vs_core_interrupt_request_eligible`, `sh2_enter_exception`, the SR I3-I0 write and the inhibit clear are shared verbatim. `vs_sh2_enter_interrupt` now calls it with `allow_waiting = 0`, so its signature and refusal are unchanged.
- Added `vs_sh2_wake_interrupt` (declared in `src/sh2.h` beside the seam entry) calling the helper with `allow_waiting = 1` and clearing `cpu->waiting_for_interrupt` only when the result is `VS_SH2_INTERRUPT_ENTERED`. A faulted or refused wake leaves both the waiting flag and the pending event intact.
- Rewrote `deliver_profile6_interrupt` in `src/core.c` to select the pending source first, then branch on `instance->cpus[0].waiting_for_interrupt` to the wake variant or the seam entry, mapping `source_index` to level `15 - source_index` and vector `0x40 + source_index`. `vs_scu_accept` still runs only on `ENTERED`; fault/refusal returns 0.
- Added `was_waiting` capture at the top of the `vs_instance_advance` tick-loop body (before delivery and the CPU step) and incremented `instance->scu.sleep_ticks` only when `was_waiting && !accepted_tick`. The SLEEP tick (`was_waiting == 0`) and the wake entry tick (`accepted_tick == 1`) are therefore not sleep ticks, yielding `consumed = instruction + accepted entry + sleep`.
- Updated the two stale forward-deferring comments: `src/scu.h` now says `sleep_ticks counts ticks spent waiting`; `include/virtuasaturn/core.h` now says `/* ticks spent waiting */`.
- Added four cases to `tests/scu_raster_contract.c`, all registered from `main` with the headless count unchanged at 44: `scu_sleep_wake_case` (mask-0 HBlank wake, saved PC `0x06004002`, zero-instruction entry, IST clear, `sleep_ticks == 767`, disjoint invariant, work-query parity), `scu_terminal_sleep_case` (mask 15 and all-masked IMS both terminal, later call consumes 0), `scu_timer0_wake_case` (TENB=1/T0C=1 wakes at tick 768 via Timer 0 with saved PC SLEEP+2; TENB=0 and T0C=264 terminal), and `scu_budget_sleep_case` (100-tick advance stops `BUDGET_EXHAUSTED` with `sleep_ticks == 99` and still waiting).
- Ran the full headless gate: `./scripts/check.sh --headless` passes with 44 tests and 0 failures.

## Task Commits

Each task was committed atomically:

1. **Task 1: Add vs_sh2_wake_interrupt and deliver wake end-to-end** - `64de460` (feat)
2. **Task 2: Count sleep_ticks and pin terminal/timer/budget cases** - `2aa5b88` (feat)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `src/sh2.c` - shared `sh2_enter_interrupt_common`, unchanged `vs_sh2_enter_interrupt`, new `vs_sh2_wake_interrupt`
- `src/sh2.h` - `vs_sh2_wake_interrupt` declaration beside the seam entry
- `src/core.c` - wake branch in `deliver_profile6_interrupt`; `was_waiting` capture and `sleep_ticks` increment
- `src/scu.h` - `sleep_ticks` comment now describes ticks spent waiting
- `include/virtuasaturn/core.h` - public `sleep_ticks` comment updated
- `tests/scu_raster_contract.c` - `scu_make_sleep_instance` helper and the four new cases

## Decisions Made

- **Additive wake entry, not an edit to the seam.** The pinned waiting-refusal at `tests/sh2_noncontrol_contract.c:3182-3184` is preserved by keeping `allow_waiting = 0` on the existing function and exposing the wake behavior only through the new symbol.
- **Clear waiting only on `ENTERED`.** This is the T-26-04 mitigation: a faulted or refused wake cannot strand a running CPU or drop the pending event.
- **Sleep accounting boundary.** `was_waiting` is captured before delivery/CPU so the SLEEP tick and the accepted wake entry tick are excluded; this makes "wake adds zero ticks" literal and gives a partition the contract can assert.
- **Test layout deviation for the vector table.** The plan's VBR 0x06002000 with vector 0x42 places the vector slot at 0x06002108, the same address asserted as the handler PC. The test uses VBR 0x06000000 so the slot (0x06000108) holds the handler pointer and pc is still exactly 0x06002108.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Vector slot collided with the asserted handler PC in the test guest**
- **Found during:** Task 1 (`scu_sleep_wake_case` setup)
- **Issue:** With `VBR = 0x06002000`, vector `0x42` addresses the vector slot at `0x06002000 + 4*0x42 = 0x06002108`. The plan also asserts `pc == 0x06002108` and places the handler code there, so the slot would have to hold the handler pointer and the handler code at the same four bytes — impossible.
- **Fix:** Kept the handler code at `0x06002108` (and therefore `pc == 0x06002108` exactly as planned) and set the test guest's `VBR = 0x06000000`, putting the vector slot at `0x06000108` where it holds the handler address. No production code change; every asserted value in the plan except the test-only VBR is unchanged.
- **Files modified:** `tests/scu_raster_contract.c`
- **Commit:** `64de460` (refined into the shared helper in `2aa5b88`)

## Known Stubs

None. The wake path and the sleep counter are fully wired and tested through the production `vs_instance_advance` loop.

## Threat Flags

None. T-26-03 is mitigated because the wake entry reuses `vs_core_exception_frame`'s preflight and commits nothing on refusal; T-26-04 is mitigated by clearing `waiting_for_interrupt` only on `VS_SH2_INTERRUPT_ENTERED`; T-26-05 is mitigated because `sleep_ticks` is `uint64_t`, incremented under the `is_sh2_profile`-gated `was_waiting`, and `diagnostic_ticks` overflow is preflighted before mutation. T-26-SC is vacuous (no package or dependency added).

## Issues Encountered

None beyond the test-layout deviation above.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The wake path and sleep accounting are in place; 26-03 can pin partition invariance (PART-01) across the 1/17/211/997/4096 schedules with cuts at the sleep, entry, RTE, branch/slot and post-LDC boundaries.
- `./scripts/check.sh --headless` passes with 44 tests; profiles 1-5 digests are unchanged and no bound was raised.
- INT-03 is complete: mask-0 wake at the next source, saved PC after SLEEP, zero-tick wake, mask-15/masked-source terminality and `sleep_ticks` observability are all pinned.

---

*Phase: 26-wake-and-terminal-policy*
*Completed: 2026-12-09*

## Self-Check: PASSED
