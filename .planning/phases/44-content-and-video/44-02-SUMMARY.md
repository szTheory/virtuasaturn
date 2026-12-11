---
phase: 44-content-and-video
plan: 02
subsystem: libretro-core
tags: [libretro, profile-5, pacing, fifo-drain, reset, guest-fault, duplication, docker, ctest, docs]

requires:
  - phase: 44-content-and-video
    provides: committed demo.vsimg, profile-5 load, 269,312-tick chunked advance, RGB565 conversion and one frame per run from 44-01
provides:
  - reset reload proof (vs_instance_reset + vs_instance_load_direct on the retained image)
  - no-new-composition frame duplication proof (byte-identical consecutive pair)
  - sticky guest-fault survival with one message per episode and reset re-reporting
  - exact 269,312-tick / 66-call pacing proof and a 32-chunk FIFO-drain negative control
  - Phase 44 content and video documentation with honest limits
affects: [45, 46]

actuals:
  tokens: 3829
  tasks: 3
  commits: 3

tech-stack:
  added: []
  patterns:
    - "Measured reference advance reports tick and call totals plus the terminal stop reason"
    - "Throwaway profile-5 instance proves the FIFO refusal and post-drain retry"
    - "Sticky wrapper fault flag: stop advancing, keep the last frame, report once, clear on reset"

key-files:
  created: []
  modified:
    - tests/libretro_smoke.c
    - docs/libretro-core.md

key-decisions:
  - "Kept the reset/fault/keep-last wrapper behavior that 44-01 already implemented; 44-02 adds the proving assertions instead of re-editing src/libretro.c"
  - "Measured pacing on the first healthy reference frame and report the stop reason plus consumed count when a frame ends early"
  - "Used a second throwaway profile-5 instance (not the wrapper) for the 32-undrained-chunk control"
  - "Documented the exact 269,312-tick chunk arithmetic, per-chunk drain/discard, duplication, reset and fault behavior; removed the stale Phase 43 black-frame claims"

patterns-established:
  - "Smoke-test duplication check compares the current snapshot with the callback-captured previous frame"
  - "Reset and fault controls reload the reference instance identically to the wrapper before comparing"

requirements-completed: [LIB-03, LIB-04]

coverage:
  - id: D1
    description: "Reset reloads the retained image and restarts the demo: first post-reset frame black, authored frame returns within six runs matching the independent reference"
    requirement: LIB-03
    verification:
      - kind: integration
        ref: "tests/libretro_smoke.c#reset reload block (pinned Docker ctest, image virtuasaturn-libretro:44-02a)"
        status: pass
    human_judgment: false
  - id: D2
    description: "A run with no new composition re-presents the previous frame byte for byte"
    requirement: LIB-04
    verification:
      - kind: integration
        ref: "tests/libretro_smoke.c#duplication block (pinned Docker ctest, image virtuasaturn-libretro:44-02a)"
        status: pass
    human_judgment: false
  - id: D3
    description: "A guest fault stops advancing, keeps the last frame, reports once per episode, and reports again after reset"
    requirement: LIB-03
    verification:
      - kind: integration
        ref: "tests/libretro_smoke.c#guest fault block (pinned Docker ctest, image virtuasaturn-libretro:44-02a)"
        status: pass
    human_judgment: false
  - id: D4
    description: "One healthy frame consumes exactly 269,312 ticks in 66 advance calls; 32 undrained chunks make the 33rd advance return VS_NOT_READY and a drain makes the retry succeed"
    requirement: LIB-04
    verification:
      - kind: integration
        ref: "tests/libretro_smoke.c#pacing proof and check_drain_control (pinned Docker ctest, image virtuasaturn-libretro:44-02b)"
        status: pass
    human_judgment: false
  - id: D5
    description: "docs/libretro-core.md states the Phase 44 content, pacing, conversion, duplication, reset and fault behavior, keeps the honest limits, and drops the stale Phase 43 black-frame claims"
    requirement: LIB-04
    verification:
      - kind: other
        ref: "docs delta grep gates + ./scripts/check.sh --headless"
        status: pass
    human_judgment: false
  - id: D6
    description: "Real RetroArch / Steam Deck load of the packaged core"
    verification: []
    human_judgment: true
    rationale: "Requires owner hardware and a real frontend; the dlopen smoke proves the ABI and callbacks, not RetroArch's loader. Deferred and re-covered by Phase 46's Deck release check."

duration: 10min
completed: 2026-12-11
status: complete
plan_head_before: 2ce22643eb8847e5cf7c83ef79aac9a1c47f9139
plan_head_after: 2990d1ce84b8a15de435dde182d4e3429e2a5877
---

# Phase 44 Plan 02: Content and video completion Summary

**Reset reloads the retained demo, no-new-composition runs duplicate the last frame, a guest fault stops and reports once without aborting, and the smoke test proves the exact 269,312-tick / 66-call pacing plus the 32-chunk FIFO refusal.**

## Performance

- **Duration:** 10 min
- **Started:** 2026-12-11T02:23:09Z
- **Completed:** 2026-12-11T02:33:31Z
- **Tasks:** 3
- **Files modified:** 2

## Accomplishments

- Proved `retro_reset` reloads the retained `g_image` through `vs_instance_reset` + `vs_instance_load_direct` and restarts the demo: the first post-reset run is black, and the authored frame reappears within six runs and still matches the independently converted lockstep reference.
- Proved the no-new-composition path: after the first composition, a run presents a frame byte-identical to the previous one.
- Proved guest-fault survival with a 2-byte zero image: one all-zero frame and one `guest fault` message on the first run, no new message on the second, and one new message after reset. The frontend is never aborted.
- Proved the exact frame quantum with a static assertion and a measured reference advance: 269,312 ticks in exactly 66 calls (65 x 4,096 plus one 3,072), terminating with `VS_ADVANCE_STOP_BUDGET_EXHAUSTED`.
- Added the 32-undrained-chunk negative control on a throwaway profile-5 instance: the first 32 advances return `VS_OK`, the 33rd returns `VS_NOT_READY`, and a FIFO drain makes the retry succeed.
- Rewrote `docs/libretro-core.md` for Phase 44: profile-5 loading, chunked pacing, per-chunk FIFO drain/discard, RGB555_BE to RGB565, one 320x224 frame at pitch 640, duplication, reset reload, fault survival, and honest Phase 44 limits.

## Task Commits

Each task was committed atomically:

1. **Task 1: Reset reload, frame duplication and guest-fault survival** - `d8564a5` (test)
2. **Task 2: Exact 269,312-tick pacing proof and 32-chunk FIFO-drain control** - `ccd532d` (test)
3. **Task 3: Document Phase 44 content and video behavior and limits** - `2990d1c` (docs)

**Plan metadata:** (this SUMMARY commit)

## Files Created/Modified

- `tests/libretro_smoke.c` - reset, duplication, guest-fault, exact pacing and 32-chunk drain assertions; measured reference advance
- `docs/libretro-core.md` - Phase 44 title, intro, `Content and video (Phase 44)` section and honest Phase 44 limits

`src/libretro.c` was listed by the plan but required no change: 44-01 had already implemented reset reload, sticky guest-fault handling, keep-last presentation and teardown. This plan added the assertions that prove them.

## Decisions Made

- Kept the wrapper behavior from 44-01 and made Task 1 a test-only change rather than re-editing identical code.
- Measured pacing on the first healthy reference frame; an early stop prints its stop reason and consumed count before the assertions fail.
- Used a second throwaway profile-5 instance for the 32-chunk control so the wrapper's own drain behavior is not disturbed.
- Replaced the Phase 43 black-frame claims with the Phase 44 behavior and kept every honest limit, adding that input and audio submission are Phase 45.

## Deviations from Plan

None - plan executed as written, with one plan/reality note: `src/libretro.c` already satisfied Task 1's behavior from 44-01, so the Task 1 commit contains only the proving assertions.

## Issues Encountered

- The first Task 3 `./scripts/check.sh --headless` run failed on `vdp1_diagnostic_contract` with `wrong_control_predicate:child_timeout` under system load. The test is unrelated to this plan (it exercises the VDP1 diagnostic runner, not the libretro wrapper or docs), and the immediate re-run passed. No code change was made.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Ready for Phase 45: input scheduling and audio submission. The wrapper already drains the FIFO after every chunk; Phase 45 replaces the discard with `retro_audio_sample_batch`.
- Both task Docker builds exited 0 and printed `libretro_smoke: PASS`; the macOS headless gate passes.
- The deterministic machine sources, `src/headless.c` and `scripts/check.py` are unchanged (`git diff` empty for those paths).
- The real RetroArch/Steam Deck load remains an owner-deferred manual check, re-covered by Phase 46's packaged release check.

---
*Phase: 44-content-and-video*
*Completed: 2026-12-11*

## Self-Check: PASSED
