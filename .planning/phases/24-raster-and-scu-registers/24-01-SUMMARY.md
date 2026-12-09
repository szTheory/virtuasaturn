---
phase: 24-raster-and-scu-registers
plan: "01"
subsystem: emulation-core
tags: [sega-saturn, sh2, scu, raster, timer0, tvstat, c17, cmake]

requires:
  - phase: 23-proof-and-qualification
    provides: profile-6 CPU route, test-injected interrupt seam and bounded runner
  - phase: 20-cpu-seam-and-oracles
    provides: profile-6 graphics path and is_sh2_profile gating
provides:
  - src/scu.c/src/scu.h device core (raster phase, Timer 0, TVSTAT shadow, IMS/IST state)
  - once-per-tick vs_scu_tick wiring in vs_instance_advance and vs_scu_reset in clear_execution_state
  - white-box literal raster/Timer-0/TVSTAT contract tests/scu_raster_contract.c
affects: [24-02 register window and public query, 24-03 acceptance and gate counts, 25 interrupt acceptance, 26 sleep wake]

actuals:
  tokens: 5824
  tasks: 3
  commits: 4
  plan_head_before: f5191c84f82716df425d86cc0b2b7c4bedb2a750
  plan_head_after: c04fe228f07aec664fce8e039e5dc2bd531364a7

tech-stack:
  added: []
  patterns:
    - Profile-specific device translation unit modelled on src/scsp.c (reset/tick/read/write/in_window)
    - Once-per-tick device step before the CPU step, gated on is_sh2_profile
    - TVSTAT shadow written big-endian to vdp2_registers[0x004] each tick

key-files:
  created:
    - src/scu.h
    - src/scu.c
    - tests/scu_raster_contract.c
  modified:
    - src/core.c
    - CMakeLists.txt
    - tests/audio_fault_contract.c
    - tests/cpu_classify_sweep.c
    - tests/execution_overflow.c
    - tests/graphics_work_overflow.c
    - tests/kernel_runner.c
    - tests/smpc_contract.c
    - tests/sh2_noncontrol_contract.c
    - scripts/check.py
    - tests/qualification_evidence_contract.py

key-decisions:
  - "Tick 0 is the V-Blank-OUT boundary after line 262; line 0 first; HBlank at line tick 768; VBlank-IN at line 224."
  - "Timer 0 clears its counter at V-Blank-OUT, increments at each HBlank before the compare, and fires IST bit 3 only at the literal T0C ticks."
  - "vs_scu_read/write/in_window/accept are linkable stubs in this plan; admission and acceptance bodies are Wave 2/3."
  - "scu_raster_contract is classified in the headless gate now (plan deferred it) because an unclassified CTest test fails the gate with registry_unclassified."

patterns-established:
  - "Synthetic raster is a pure function of diagnostic_ticks modulo 269312 with explicit device state."
  - "Every new profile-6 path is gated on is_sh2_profile; profiles 1-5 are untouched."

requirements-completed: [TIM-02, TIM-03]

coverage:
  - id: D1
    description: "Profile-6 synthetic raster and Timer 0 device core wired once per tick into the CPU tick loop"
    requirement: "TIM-02"
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless -R '^scu_raster_contract$'"
        status: pass
    human_judgment: false
  - id: D2
    description: "Literal raster/Timer-0/TVSTAT table pinned in a white-box contract, with profiles 1-5 preservation"
    requirement: "TIM-03"
    verification:
      - kind: unit
        ref: "tests/scu_raster_contract.c"
        status: pass
    human_judgment: false

duration: 5min
completed: 2026-12-09
status: complete
---

# Phase 24 Plan 01: Profile-6 Synthetic Raster and SCU Device Core Summary

**A deterministic profile-6 raster timeline and Timer 0 source, ticked once per CPU step and pinned to literal VBlank/HBlank/T0C/TVSTAT tables.**

## Performance

- **Duration:** ~5 min
- **Started:** 2026-12-09T06:02:32Z
- **Completed:** 2026-12-09T06:08:03Z
- **Tasks:** 3
- **Files modified:** 14 (3 created, 11 modified)

## Accomplishments

- Added `src/scu.h`/`src/scu.c` with a pure phase raster (269,312 ticks/frame, 1,024/line, 263 lines), Timer 0 counter/compare, IST/IMS state and the TVSTAT shadow.
- Wired `vs_scu_reset` into `clear_execution_state` and `vs_scu_tick` once per consumed tick before the CPU step, writing TVSTAT big-endian to `vdp2_registers[0x004]`; both paths are gated on profile 6.
- Added `tests/scu_raster_contract.c`, a white-box contract proving tick-0 VBlank-OUT, 263 HBlank-IN and 1 VBlank-IN per frame, the literal T0C 0/1/2/224/225/263 ticks, 264/1023 and TENB=0 suppression, counter clear at VBlank-OUT, the four DISP=1 TVSTAT words plus DISP=0, reset defaults, frame-edge line values and profiles 1-5 preservation.
- Added `src/scu.c` to the library and included `../src/scu.c` in the seven textual-`core.c` tests so the full tree still links.

## Task Commits

Each task was committed atomically:

1. **Task 1: Create src/scu.c + src/scu.h and wire vs_scu_tick into the tick loop** - `67da6ab` (feat)
2. **Task 2: Pin the literal Timer 0 and TVSTAT tables** - `c620fe3` (test)
3. **Task 3: Pin raster line boundaries and reset defaults, and guard profiles 1-5** - `74c669a` (test)

**Deviation fix:** `c04fe22` (fix: classify scu_raster_contract in the headless gate)

## Files Created/Modified

- `src/scu.h` - private `vs_scu` struct, `VS_SCU_*` constants and function declarations
- `src/scu.c` - reset, raster/Timer-0/TVSTAT tick, and Wave-2 admission stubs
- `src/core.c` - `vs_scu` instance field, reset call, per-tick call and TVSTAT write
- `CMakeLists.txt` - `src/scu.c` in the library; `scu_raster_contract` CTest registration
- `tests/scu_raster_contract.c` - white-box raster/Timer-0/TVSTAT/reset/preservation contract
- Seven textual-`core.c` tests - `#include "../src/scu.c"`
- `scripts/check.py`, `tests/qualification_evidence_contract.py` - classify the new test (deviation)

## Decisions Made

- Followed the plan's literal tick table: tick 0 is the VBlank-OUT boundary, line 0 first, HBlank at line tick 768, VBlank-IN at line 224.
- Kept `vs_scu_read/write/in_window/accept` as linkable no-op/refuse stubs; admission and acceptance belong to plans 24-02/24-03.
- Wrote the TVSTAT shadow with the existing `write_u16_be` helper only for profile 6, after computing `DISP` from `TVMD` word 0x000 bit 15.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Classified `scu_raster_contract` in the headless gate**
- **Found during:** Plan-level verification (`./scripts/check.sh --headless`)
- **Issue:** The plan registers `scu_raster_contract` with `add_test` but explicitly defers `scripts/check.py` changes. An unclassified CTest test makes `check.py` fail with `registry_unclassified`, so the required gate could not pass.
- **Fix:** Added `scu_raster_contract` to `REQUIRED` and `HEADLESS` in `scripts/check.py` and updated `len(HEADLESS)` 43 -> 44 plus the subset in `tests/qualification_evidence_contract.py`. No bound was raised.
- **Files modified:** `scripts/check.py`, `tests/qualification_evidence_contract.py`
- **Verification:** The new test runs and passes in the gate selection; the only remaining gate failures are pre-existing environment issues (below).
- **Committed in:** `c04fe22`

---

**Total deviations:** 1 auto-fixed (1 blocking)
**Impact on plan:** Necessary to remove a failure introduced by registering the test; the classification is exactly the Wave 0 item later plans already specify.

## Issues Encountered

The executor's first full headless gate exposed three failures, all outside 24-01's planned files:
- `qualification_evidence_contract` read the pre-archive path `.planning/phases/21-non-control-instructions/21-RESEARCH.md`, which commit `128aa65` moved to `.planning/milestones/v1.4-phases/`.
- `direct_load_contract` compiled `src/core.c` without the new `src/scu.c`, so the mutant build failed with undefined `vs_scu_*` symbols.
- `sh2_kernel_oracle` read the pre-archive first-failure record path `.planning/phases/20-cpu-seam-and-oracles/...`, which is now under `.planning/milestones/v1.4-phases/`.

**Post-execution gate repair (orchestrator):** the archive paths now fall back to the `milestones/v1.4-phases/` location, `src/scu.c` is added to the mutant and measurement source lists, and `src/scu.c`/`src/scu.h` are in the `check.py` identity list. `./scripts/check.sh --headless` now passes (43 -> 44 tests). The repair is committed separately from the plan tasks.

All Phase 24-relevant tests (`scu_raster_contract`, `profile6_contract`, `sh2_noncontrol_contract`) pass and the full-tree headless build succeeds.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The profile-6 raster/Timer-0/TVSTAT device core and tick-loop wiring are in place for plan 24-02 (register window and public query) and plan 24-03 (acceptance and gate counts).
- The full headless gate is green after the post-execution archive/compile repair; plans 24-02 and 24-03 can proceed.

---
*Phase: 24-raster-and-scu-registers*
*Completed: 2026-12-09*

## Self-Check: PASSED
