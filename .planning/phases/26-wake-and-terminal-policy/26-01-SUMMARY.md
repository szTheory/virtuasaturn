---
phase: 26-wake-and-terminal-policy
plan: "01"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, sleep, wake, terminal-policy, raster, c17, cmake]

requires:
  - phase: 25-acceptance-and-frame
    provides: profile-6 source selection, production delivery and the 44-test headless gate
  - phase: 24-raster-and-scu-registers
    provides: SCU raster phase (last_line/last_tick_in_line), IMS/IST and Timer 0 state
provides:
  - src/scu.c:vs_scu_wakeable_level (frame-scoped pending-or-future predicate, 0 = terminal)
  - src/core.c: wakeable level passed to both terminal_waiting call sites for profile 6
  - tests/scu_raster_contract.c:scu_wakeable_predicate_case
affects: [26-02 wake delivery, 26-03 partition invariance, 27 qualification]

actuals:
  tokens: 2638
  tasks: 2
  commits: 2
  plan_head_before: dc836fe7ac54ba175a04aa9e7e620275c5213180
  plan_head_after: 9db0a786a47df19190446f4d7de8acd9b517fb91

tech-stack:
  added: []
  patterns:
    - Pure device predicate reads only ims/ist/t0c/t1md/timer0_counter/last_line/last_tick_in_line
    - Frame-scoped "later this frame" uses the last processed tick phase, not diagnostic_ticks
    - Shared terminal_waiting keeps its signature; only the injected level argument is gated on is_sh2_profile

key-files:
  created: []
  modified:
    - src/scu.h
    - src/scu.c
    - src/core.c
    - tests/scu_raster_contract.c

key-decisions:
  - "vs_scu_wakeable_level scans i=0..3 (level 15-i) and returns the first source that is unmasked, above SR I3-I0, and either pending now or reachable later this frame; mask 15 therefore returns 0."
  - "Reachability: VBlank-IN only before phase 229376; VBlank-OUT always at the closing boundary; HBlank-IN while remaining > 0 (last HBlank at 269056); Timer 0 when TENB and T0C is 0 or counter < T0C <= counter + remaining."
  - "Both terminal_waiting call sites pass wakeable for profile 6 and 0 for profiles 1-5 and the shared diagnostic profile, so no non-profile-6 instance reads its calloc-zeroed, never-reset SCU."
  - "The mid-phase gate is behavior-preserving because reset SR I=15 and reset IMS 0x0000BFFF mask all sources, so the predicate returns 0 and existing profile-6 sleep tests stay terminal."

requirements-completed: []

coverage:
  - id: D1
    description: "Frame-scoped wake predicate returns the exact highest pending-or-future level above the mask, and 0 at mask 15 or for masked/at-or-below-SR/unreachable sources"
    requirement: "INT-03"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c#scu_wakeable_predicate_case"
        status: pass
    human_judgment: false
  - id: D2
    description: "terminal_waiting receives the wakeable level for profile 6 and 0 for profiles 1-5; full headless suite green at 44 with byte-identical profiles-1-5 digests and terminal profile-6 sleep tests"
    requirement: "INT-03"
    verification:
      - kind: regression
        ref: "./scripts/check.sh --headless (44 tests, 0 failed)"
        status: pass
      - kind: unit
        ref: "ctest -R '^(scu_raster_contract|profile6_contract|sh2_noncontrol_contract)$'"
        status: pass
    human_judgment: false

duration: 8min
completed: 2026-12-09
status: complete
---

# Phase 26 Plan 01: Frame-Scoped Wake Predicate and Terminal Policy Gate Summary

**The SCU now answers "can any unmasked source above SR still occur this frame?", and the shared terminal decision consumes that answer for profile 6 only — landing behind a green 44-test mid-phase gate before any wake delivery exists.**

## Performance

- **Duration:** ~8 min
- **Started:** 2026-12-09T04:30Z (approx.)
- **Completed:** 2026-12-09T04:38Z
- **Tasks:** 2
- **Files modified:** 4

## Accomplishments

- Added `vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level)` in `src/scu.c` and declared it in `src/scu.h`. It is a pure read of `ims`, `ist`, `t0c`, `t1md`, `timer0_counter`, `last_line` and `last_tick_in_line`; it NULL-checks `s`, mutates nothing, calls no tick and allocates nothing.
- Implemented the frame-scoped formula from the research: phase `p = last_line * 1024 + last_tick_in_line`; `hblanks_done` from the HBlank anchor clamped to 263; `remaining = 263 - hblanks_done`. Sources are scanned `i = 0..3` (level `15 - i`, highest first) and skipped when masked or `level <= sr_level`. A source wakes when pending in IST or reachable later this frame: VBlank-IN iff `p < 229376`; VBlank-OUT always; HBlank-IN iff `remaining > 0`; Timer 0 iff TENB and (`t0c == 0` or `counter < t0c <= counter + remaining`). Returns 0 when nothing qualifies.
- Added `scu_wakeable_predicate_case` to `tests/scu_raster_contract.c`, registered from `main`. It uses a fresh stack `vs_scu` and pins phases 0, 768, 229376, 229377, 269056, 269057 and 269311 against masks 0 and 15, plus masked-source, pending-now, TENB=0, T0C 264 unreachable, T0C 1 reachable, late-frame VBlank-OUT-only (14) and last-HBlank (0) rows. No CTest or CMake change: the headless count stays 44.
- Wired the predicate into `vs_instance_advance` in `src/core.c`: `wakeable` is computed once before the pre-loop `terminal_waiting` and recomputed after each `vs_scu_tick` for the end-of-tick check, both gated on `is_sh2_profile`. The two call sites pass `wakeable`; profiles 1-5 and the shared diagnostic profile keep the literal 0. `terminal_waiting`'s signature, body, `deliver_profile6_interrupt`, the CPU step and the tick increments are unchanged.
- Ran the mid-phase gate: `./scripts/check.sh --headless` passes with 44 tests and 0 failures; the profiles-1-5 digest contracts (original graphics/audio game, legacy graphics, direct-load) and the profile-6 sleep tests remain green.

## Task Commits

Each task was committed atomically:

1. **Task 1: Frame-scoped wakeable-level predicate and its contract table** - `1a848b6` (feat)
2. **Task 2: Gate terminal_waiting on the wakeable level and run the mid-phase gate** - `9db0a78` (feat)

**Plan metadata:** the docs commit that records this SUMMARY, STATE.md and ROADMAP.md.

## Files Created/Modified

- `src/scu.h` - `vs_scu_wakeable_level` declaration with the 0-means-terminal contract
- `src/scu.c` - `vs_scu_wakeable_level` implementation immediately after `vs_scu_select_source`
- `src/core.c` - `wakeable` local, start-of-advance and per-tick computation, both `terminal_waiting` arguments
- `tests/scu_raster_contract.c` - `scu_wakeable_set` helper, `scu_wakeable_predicate_case`, registration from `main`

## Decisions Made

- The predicate lives in the SCU device because it owns IMS/IST, Timer 0 and the raster phase; the tick loop only supplies SR I3-I0 and consumes the level. This mirrors the Phase 25 split where selection stays device-side.
- "Later this frame" is relative to the last processed tick phase (`last_line`/`last_tick_in_line`), never `diagnostic_ticks`, so the start-of-advance and end-of-tick checks agree and there is no wrap off-by-one.
- VBlank-OUT is always wakeable when unmasked and above SR because the frame's closing boundary is the next VBlank-OUT; this keeps a mask-0 late-frame sleep non-terminal. A guest that masks VBlank-OUT and sleeps after line 224 with only VBlank-IN enabled is terminal by the locked frame-scoped policy; the Phase 27 guest must enable VBlank-OUT or sleep early.
- Profiles 1-5 never evaluate the predicate: their SCU is calloc-zeroed and never reset, so passing 0 keeps the shared terminal path byte-identical.

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

None. The predicate is fully wired and tested; wake delivery is intentionally out of scope for this plan and lands in 26-02.

## Threat Flags

None. T-26-01 is mitigated because the predicate is called only under `is_sh2_profile` and NULL-checks its argument; T-26-02 is mitigated by the fixed four-iteration scan with no allocation, bounded by the existing 4096-tick per-call cap; T-26-SC is vacuous (no package or dependency added).

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The predicate and terminal policy are in place behind `is_sh2_profile`; 26-02 can add the wake-capable entry variant and clear `waiting_for_interrupt` only on a successful entry, then 26-03 can pin partition invariance.
- INT-03 remains pending at the requirement level: this plan implements its predicate and mask-15/masked-source clauses, but the mask-0 wake-at-next-source, saved-PC and `sleep_ticks` clauses are 26-02 work. PART-01 is 26-03.
- `./scripts/check.sh --headless` passes with 44 tests; profiles 1-5 digests are byte-identical and no bound was raised.

---
*Phase: 26-wake-and-terminal-policy*
*Completed: 2026-12-09*

## Self-Check: PASSED
