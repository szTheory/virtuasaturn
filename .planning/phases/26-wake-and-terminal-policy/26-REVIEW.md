---
phase: 26-wake-and-terminal-policy
reviewed: 2026-12-09T10:12:04Z
depth: standard
files_reviewed: 9
files_reviewed_list:
  - src/scu.c
  - src/scu.h
  - src/core.c
  - src/sh2.c
  - src/sh2.h
  - include/virtuasaturn/core.h
  - tests/scu_raster_contract.c
  - docs/api-contract.md
  - docs/qualification.md
findings:
  critical: 0
  warning: 3
  info: 3
  total: 6
  necessity: 1
status: issues_found
---

# Phase 26: Code Review Report

**Reviewed:** 2026-12-09T10:12:04Z
**Depth:** standard
**Files Reviewed:** 9
**Status:** issues_found

## Summary

This review covered the Phase 26 wake and terminal policy: the frame-scoped
`vs_scu_wakeable_level` predicate, the `vs_sh2_wake_interrupt` entry over the
shared `sh2_enter_interrupt_common` helper, the `deliver_profile6_interrupt`
wake branch, the `wakeable` plumbing into `terminal_waiting`, the `sleep_ticks`
accounting, the new white-box cases in `tests/scu_raster_contract.c`, and the
two contract documents.

The core logic is correct as implemented. I traced the predicate at every
phase boundary (0, 767/768, 1791/1792, 229375/229376, 269055/269056,
269311): `hblanks_done` and `remaining` are right on both sides of each
boundary, the VBlank-IN / VBlank-OUT / HBlank / Timer 0 reachability rules
match the documented policy, and the mask and SR-level filters behave as
specified (mask 15 returns 0 at every sampled phase). The wake delivery path
clears `waiting_for_interrupt` and the IST bit only on `ENTERED`, saves the
instruction after `SLEEP` (including the delay-slot case, where the saved PC is
the branch target), and the `was_waiting && !accepted_tick` rule yields the
disjoint `consumed = instruction + accepted entry + sleep` partition for every
reachable profile-6 tick class (instruction, accepted entry, faulted entry,
pure wait). Profiles 1-5 are behavior-identical: the `wakeable` literal is 0
for them, the `was_waiting` expression short-circuits on `is_sh2_profile`, and
every new call is gated. The partition case's forced cuts do land exactly on
the SLEEP, entry, handler, RTE, post-LDC, branch/slot and final-HBlank ticks,
and the full-frame guest does become terminal at the same tick under 997 and
4096.

No critical (correctness/security/data-loss) defect was found. The findings
below are documentation accuracy, one test-sensitivity gap on a load-bearing
branch, and one provable dead guard.

## Warnings

### WR-01: Public header still says profile-6 interrupts are unavailable

**File:** `include/virtuasaturn/core.h:165-166`
**Issue:** The `VS_PROFILE_DIRECT_LOAD_SH2` enum comment still reads
"interrupts and timing are unavailable and the hardware is unqualified." This
is a false present-tense claim after Phase 24-26: `vs_profile_get` reports the
machine string "interrupts available; hardware timing unavailable", and
`vs_graphics_profile_get` reports `interrupts_available` 1 for profile 6
(`src/core.c:563-566`, `src/core.c:618`). `docs/api-contract.md:803-805` and
`docs/qualification.md:1723-1725` both state the available-interrupts position,
so the public header is the only remaining contradictory source and it
contradicts the very struct/query it names.
**Fix:** Reword to match the machine string, e.g.
```c
/* Provisional: built on profile 4 (graphics, no audio); modeled synthetic
 * interrupts are available; hardware timing is unavailable and the hardware
 * is unqualified. */
VS_PROFILE_DIRECT_LOAD_SH2 = 6
```

### WR-02: Timer 0 wake branch `T0C == 0` and its upper reach bound are untested

**File:** `tests/scu_raster_contract.c:1141-1154`
**Issue:** `vs_scu_wakeable_level` has an explicit `s->t0c == 0U` reachability
branch (`src/scu.c:211-213`): with `TENB` set and `T0C` zero the phase-0
boundary is always ahead. No case exercises `TENB == 1` with `T0C == 0`; every
`T0C == 0` row also has `T0B` off, and the live Timer 0 cases use `T0C` 1 and
264. A regression that drops the `t0c == 0U` disjunct (leaving only
`t0c > counter && t0c <= counter + remaining`, which is false at 0 > 0) would
therefore pass all 44 headless tests while silently making a `T0C == 0` sleep
terminal instead of waking at the next frame boundary. The exact upper bound
`T0C == counter + remaining` is also unpinned: the reachable maximum at phase 0
is 263, and an off-by-one `<=` to `<` mutant survives because only 264
(unreachable) and 1 (interior) are checked.
**Fix:** Add predicate rows that isolate the Timer 0 branch:
```c
/* TENB on, T0C 0: the next phase-0 boundary is always ahead. */
scu_wakeable_set(&s, UINT32_C(0), UINT32_C(0x0000BFF7), UINT32_C(0),
                 UINT32_C(0), UINT32_C(1), UINT32_C(0));
CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(12));
scu_wakeable_set(&s, UINT32_C(269311), UINT32_C(0x0000BFF7), UINT32_C(0),
                 UINT32_C(0), UINT32_C(1), UINT32_C(0));
CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(12));
/* Exact upper bound: T0C == counter + remaining (263 at phase 0). */
scu_wakeable_set(&s, UINT32_C(0), UINT32_C(0x0000BFF7), UINT32_C(0),
                 UINT32_C(263), UINT32_C(1), UINT32_C(0));
CHECK(vs_scu_wakeable_level(&s, UINT32_C(0)) == UINT32_C(12));
```

### WR-03: Impossible-state guard — `hblanks_done` clamp cannot fire

**File:** `src/scu.c:188`
**Category:** necessity
**Issue:** `if (hblanks_done > VS_SCU_FRAME_LINES) hblanks_done = VS_SCU_FRAME_LINES;`
guards an impossible state. `last_line` and `last_tick_in_line` are written
only by `vs_scu_tick` (`phase / 1024` and `phase % 1024`, where
`phase = tick % 269312`, so `last_line <= 262` and `last_tick_in_line <= 1023`)
and by `vs_scu_reset` (both 0); the test helper writes only valid phases.
Therefore `p <= 269311` and
`hblanks_done = (p - 768) / 1024 + 1 <= 263 == VS_SCU_FRAME_LINES` exactly, so
the branch never executes and `remaining` cannot underflow.
**Fix:** Keep the invariant explicit rather than a dead runtime branch, e.g.
```c
/* last_line <= 262 (vs_scu_tick/vs_scu_reset only), so hblanks_done <= 263
 * and remaining never underflows. */
remaining = VS_SCU_FRAME_LINES - hblanks_done;
```
or replace the clamp with an `assert` in debug builds. Do not remove the
invariant without also proving `remaining` cannot underflow.

## Info

### IN-01: Stale `accepted` field comment in the public header

**File:** `include/virtuasaturn/core.h:245`
**Issue:** `uint64_t accepted[4]; /* zero until Phase 25 */` describes a state
that no longer exists. Acceptance has been counted since Phase 25
(`vs_scu_accept` increments it on every production entry) and the field is
published by `vs_instance_interrupt_work_get`; the adjacent `sleep_ticks`
comment was updated by this phase but this one was not.
**Fix:** `uint64_t accepted[4]; /* per-source acceptance counts since reset/load */`

### IN-02: Qualification record claims an observed faulted/refused wake entry that no case exercises

**File:** `docs/qualification.md:1899-1904`
**Issue:** The "Observed software behavior" bullet states "A faulted or refused
entry preserves the sleep state and the pending IST bit." No headless case
drives `vs_sh2_wake_interrupt` to `FAULT` or `REFUSED`: every wake case uses a
valid VBR/SP frame, and the transactional-fault case in
`tests/sh2_noncontrol_contract.c` exercises the seam
`vs_sh2_enter_interrupt`, not the wake wrapper. The behavior is correct by
construction (`sh2_enter_interrupt_common` preflights the frame and
`vs_sh2_wake_interrupt` clears `waiting_for_interrupt` only on `ENTERED`;
`vs_scu_accept` is called only on `ENTERED`), but the section labels it as a
headless observation. A guest can reach this path with a guest-controlled SP or
VBR, so it is not a purely theoretical branch.
**Fix:** Add a wake-fault case (e.g. pending HBlank, waiting CPU, VBR or SP at
an unmapped address) asserting `VS_SH2_INTERRUPT_FAULT`,
`waiting_for_interrupt == 1` and the HBlank IST bit still set; or reword the
bullet as source-verified rather than observed.

### IN-03: Full-frame sub-case bounds the terminal stop tick but does not pin it

**File:** `tests/scu_raster_contract.c:1617`
**Issue:** The full-frame sub-case asserts only
`instance->diagnostic_ticks > 269056` and then compares the two schedules to
each other. The cross-schedule comparison pins invariance, not the absolute
stop tick, so a uniform off-by-one in the wake/sleep loop (identical under 997
and 4096) would pass. With the current guest the last HBlank wake is at
269056, the handler/RTE/LDC/BRA/slot sequence consumes 269057-269064, `SLEEP`
executes at 269065 and the end-of-tick terminal check fires after it, so the
expected stop timestamp is 269066.
**Fix:** Add `CHECK(instance->diagnostic_ticks == UINT64_C(269066));` beside
the existing `> 269056` assertion (or replace it), so an absolute drift is
caught as well as a partition-dependent one.

---

_Reviewed: 2026-12-09T10:12:04Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
