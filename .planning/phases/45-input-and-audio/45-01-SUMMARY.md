---
phase: 45-input-and-audio
plan: 01
subsystem: libretro-wrapper
tags: [libretro, input, retropad, audio, scsp, smoke-test, docker]

# Dependency graph
requires:
  - phase: 44-libretro-video-path
    provides: profile-5 instance, 269,312-tick chunked advance, RGB565 conversion, pinned demo fixture, lockstep reference harness
provides:
  - 13-entry Saturn-to-RetroPad map with one poll and 13 per-button queries per run
  - one vs_input_event per run at the machine's current synthetic tick with reset bookkeeping
  - per-chunk FIFO drain into a 526-frame run buffer and one retro_audio_sample_batch submit per healthy run
  - batch/per-sample/discard audio fallback and early-stop no-fabrication behavior
  - pinned Docker smoke record oracle, descriptor table, negative aliases, duplicate/capacity guards, SLEEP control and exact audio counts
affects: [45-02, 45-03, 46]

actuals:
  tokens: 10896
  tasks: 3
  commits: 1

tech-stack:
  added: []
  patterns:
    - "Wrapper-local input adapter: read_pad_mask -> schedule_input at result.total_ticks before advance"
    - "Wrapper-local audio accumulator: 256-frame scratch drain appended to a fixed 526-frame run buffer, one submit"
    - "Bounded wait-until-record test predicate instead of fixed frame indices"
    - "Lockstep reference instance as the guest-memory oracle because LIB-07 exposes no memory through the ABI"

key-files:
  created: []
  modified:
    - src/libretro.c
    - tests/libretro_smoke.c

key-decisions:
  - "Saturn A is RetroPad B (id 0); RetroPad A (id 8) is the negative control for the A-collect assertion"
  - "Schedule one event per run at the machine's current total_ticks only when the tick advanced; a refused schedule reports once"
  - "Drain the FIFO after every chunk into a static 526-frame buffer and submit once: batch, then per-sample, then discard"
  - "Reset g_total_ticks, g_last_scheduled_tick, g_have_scheduled, report flags and the run buffer on load/reset/unload/destroy"
  - "Use the RESEARCH A1 mitigation (bounded wait-until-record) because the demo publishes in its second 269,312-tick run"

patterns-established:
  - "Input: one poll, 13 queries, one machine-timestamped event per run; no frontend value used as an index or length"
  - "Audio: per-chunk drain, fixed 526-frame bound, single submit, zero-frame runs never call a callback"
  - "Test oracle: read the demo record from a lockstep reference at 0x06020400; never expose guest memory through the ABI"

requirements-completed: [LIB-05, LIB-06]

coverage:
  - id: D1
    description: "RetroPad input maps the 13 Saturn bits, polls once per run, queries 13 buttons and schedules one event at the machine's current tick"
    requirement: LIB-05
    verification:
      - kind: integration
        ref: "docker buildx build --platform linux/amd64 -f Dockerfile.libretro (libretro_smoke: PASS)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Audio drains after every chunk and submits exactly 526 S16 stereo frames per healthy run via retro_audio_sample_batch with batch/sample/discard fallback"
    requirement: LIB-06
    verification:
      - kind: integration
        ref: "docker buildx build --platform linux/amd64 -f Dockerfile.libretro (libretro_smoke: PASS)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Smoke test proves the demo record progression, descriptor table, negative aliases, duplicate/capacity guards, SLEEP early stop, reset bookkeeping and exact per-run audio counts"
    requirement: LIB-05
    verification:
      - kind: integration
        ref: "docker buildx build --platform linux/amd64 -f Dockerfile.libretro (libretro_smoke: PASS)"
        status: pass
    human_judgment: false

duration: 13 min
completed: 2026-12-11
status: complete
---

# Phase 45 Plan 01: Input and audio wiring Summary

**RetroPad input scheduling and profile-5 audio submission are wired end to end: one poll and 13 queries per run, one machine-timestamped event, per-chunk FIFO drain into a 526-frame buffer, and one batch submit, proven by the demo record and exact audio counts in the pinned Docker smoke.**

## Performance

- **Duration:** 13 min
- **Started:** 2026-12-11T04:19:37Z
- **Completed:** 2026-12-11T04:32:10Z
- **Tasks:** 3
- **Files modified:** 2

## Accomplishments

- `src/libretro.c` now maps the 13 Saturn pad bits with `g_pad_map`, polls once per run, queries exactly 13 RetroPad ids, and schedules one `vs_input_event` at `result.total_ticks` only when the tick advanced. Input, tick, report and audio bookkeeping reset on load, reset, unload and destroy.
- Audio is drained after every at-most-4,096-tick chunk into a static 526-frame run buffer and submitted once through `retro_audio_sample_batch`; the fallback is per-sample, then discard. Zero-frame runs never call a callback, and the run buffer resets at the top of every `retro_run`.
- `tests/libretro_smoke.c` proves the guest-observable behavior through a lockstep reference: the demo record at `0x06020400` moves 1→2→3, collects tokens 8/12/13, sets the win flag, resets on Start, and leaves the record unchanged for the nine non-observed aliases (including RetroPad A as the Saturn-B negative control). Descriptor pairs, duplicate/pending guards, the SLEEP early stop and the batch/per-sample/discard fallback are asserted.

## Task Commits

Tasks 1-3 were implemented as one interdependent wrapper-and-test change and committed atomically in one commit:

1. **Tasks 1-3: input wiring, full behavior and audio controls** - `adc707f` (feat)

**Plan metadata:** (docs commit follows this SUMMARY)

_Note: all three task verification tags (`45-01a`, `45-01b`, `45-01c`) ran the full pinned Docker smoke and passed._

## Files Created/Modified

- `src/libretro.c` - 13-entry pad map, `read_pad_mask`, `schedule_input`, append-and-submit audio, tick/bookkeeping reset
- `tests/libretro_smoke.c` - independent pad table, record oracle, poll/query counters, audio capture, bounded wait-until-record sequence, negative aliases, scheduling/SLEEP/reset/audio controls

## Decisions Made

- Saturn A is RetroPad B (id 0); RetroPad A (id 8) is a negative control. This matches the locked D-01/D-24 mapping.
- One event per run at the machine's current tick, only when the tick advanced; a refused schedule reports once and continues (D-03/D-14).
- Per-chunk drain into a fixed 526-frame buffer and one submit; batch > per-sample > discard (D-05/D-06/D-15/D-16).
- Reset all new statics on load/reset/unload/destroy to avoid stale-tick input suppression (D-23).
- The demo's observable timing is driven by a bounded wait-until-record predicate, the RESEARCH Assumption A1 mitigation.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Demo publish timing is one run later than the plan assumed**
- **Found during:** Task 1 (tracer)
- **Issue:** The plan and research table assumed the demo's first publish lands in the first 269,312-tick run and that a one-run Right press moves the cell to 2. A direct machine probe showed the record is all zero after the first run and first publishes in the second run; a press held only on the first run is cleared by the zero-mask event at the next frame boundary before the demo's first poll observes it.
- **Fix:** Adopted the RESEARCH Assumption A1 mitigation: a bounded wait-until-record predicate instead of fixed run indices. The tracer holds Right until the record shows cell 2; `drive_sequence` waits for each expected cell/token/count/win state; the reset-bookkeeping proof does the same. This preserves every intended assertion (Right moves 1→2→3, A collects, Start resets) without depending on the off-by-one frame index.
- **Files modified:** `tests/libretro_smoke.c`
- **Verification:** The pinned Docker smoke passes; the validated progression is boot (2 runs), Right 1→2 (1 run), Right 2→3, A at 3 tokens 8, Left 3→2, A at 2 tokens 12, Left 2→1, A at 1 no-op (3 runs unchanged), Left 1→0, A at 0 tokens 13/win 1, Start resets, post-reset Right 2.
- **Committed in:** `adc707f`

**2. [Rule 3 - Blocking] Tasks 1-3 share one implementation commit**
- **Found during:** Task sequencing
- **Issue:** The wrapper and the smoke helpers are interdependent (the tracer, sequence, reset proof and fallback all use the same lockstep/record helpers), so splitting the file changes into three compilable per-task commits would have required artificial intermediate states.
- **Fix:** Implemented tasks 1-3 as one atomic wrapper-and-test change and ran all three task verification commands (`45-01a`, `45-01b`, `45-01c`), each exiting 0 with `libretro_smoke: PASS`.
- **Files modified:** `src/libretro.c`, `tests/libretro_smoke.c`
- **Verification:** All three Docker tags exit 0; `reproducible build: PASS`, `artifact: PASS`, `install layout: PASS`; the macOS `./scripts/check.sh --headless` gate passes.
- **Committed in:** `adc707f`

---

**Total deviations:** 2 (1 auto-fixed correctness/timing, 1 process)
**Impact on plan:** The timing adaptation keeps every intended input/audio truth; no machine source, `src/headless.c`, `scripts/check.py` or macOS target changed.

## Issues Encountered

- The first Docker run failed at `record.magic` because the demo had not published after one frame. A local machine probe (linked `build/headless/libvirtuasaturn.a`) established the actual publish timing and the hold-until-observed behavior; the test was then made timing-robust.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- LIB-05 and LIB-06 wiring is proven in the pinned Docker smoke; Plans 02 and 03 can build on the record oracle, audio capture and exact-count helpers.
- The real RetroArch/Steam Deck input and audio check remains the deferred human verification that Phase 46 re-covers.
- No blockers.

## Self-Check: PASSED

- `src/libretro.c` and `tests/libretro_smoke.c` exist and are committed in `adc707f`.
- `git diff --name-only HEAD -- src/core.c src/scsp.c src/scu.c src/vdp2.c src/sh2.c src/sh2_decode.c src/headless.c scripts/check.py` prints nothing.
- Docker tags `45-01a`, `45-01b`, `45-01c` exit 0 with `libretro_smoke: PASS`.
- `./scripts/check.sh --headless` reports pass.

---
*Phase: 45-input-and-audio*
*Completed: 2026-12-11*
