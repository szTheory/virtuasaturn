---
phase: 45-input-and-audio
plan: 03
subsystem: libretro-wrapper
tags: [libretro, capability-honesty, determinism-scan, ctest, docker, docs]

# Dependency graph
requires:
  - phase: 45-input-and-audio
    provides: plan 45-01 input scheduling and 526-frame audio submission, plan 45-02 WAV reference and soak
  - phase: 44-libretro-video-path
    provides: pinned demo fixture, lockstep reference harness, Phase 44 smoke structure and capability no-ops
provides:
  - all-id memory, real serialize-buffer, cheat and seven-line .info assertions in the smoke
  - .info passed as the fourth libretro_smoke argument with a bounded, exact-line reader
  - no-wall-clock source scan with a self-test, registered as a 15 s CTest
  - pinned Docker build runs the smoke and the scan as separate selections with both PASS lines
  - Phase 45 docs and .info description with honest limits
affects: [46]

actuals:
  tokens: 6327
  tasks: 3
  commits: 3
plan_head_before: 96eb8a75ae77a425245b9ef29652c2f6abe224c9
plan_head_after: 26d7e002e94d3138d77879ff92e02ed5c20d3ca1

tech-stack:
  added: []
  patterns:
    - "Bounded metadata read with exact whole-line assertions, not loose substrings"
    - "Runtime-vs-declaration cross-check: capability returns held to the committed .info"
    - "Fixed-token source scan that self-tests clean and planted samples on every invocation"
    - "Separate CTest selections so a missing registration fails the build instead of being masked"

key-files:
  created:
    - tests/libretro_determinism_scan.py
  modified:
    - tests/libretro_smoke.c
    - CMakeLists.txt
    - Dockerfile.libretro
    - docs/libretro-core.md
    - virtuasaturn_libretro.info

key-decisions:
  - "Assert the .info flags as exact whole lines anchored by newlines, so a key or partial value cannot match"
  - "Run the capability queries while the demo is loaded, then one healthy frame, to prove they change no machine state"
  - "Report one token per line (longest match) so usleep is named rather than its sleep substring while any hit still fails"
  - "Run the smoke and the scan as two CTest selections with explicit PASS echoes, so a missing scan registration fails the Docker build"
  - "Keep every .info capability flag unchanged; only the description becomes Phase 45 text"

patterns-established:
  - "Capability honesty test: declaration (bounded .info read) and runtime (all-id/pattern-buffer/no-op calls) asserted together"
  - "Determinism scan: fixed token tuple, self-test first on every run, file:line:token on failure"
  - "Docs gate: exact-heading and stale-text grep chain plus the unchanged macOS headless gate"

requirements-completed: [LIB-05, LIB-06, LIB-07]

coverage:
  - id: D1
    description: "The smoke holds the runtime capability returns to the committed .info: serialize size 0, false serialize/unserialize with a 64-byte pattern buffer left unchanged, memory NULL/0 for ids 0..4 plus 5 and 0xFFFFFFFF, no-op cheats, no special load, and the seven exact flag lines, then still submits 526 frames in one batch call"
    requirement: LIB-07
    verification:
      - kind: integration
        ref: "docker buildx build --platform linux/amd64 -f Dockerfile.libretro -t virtuasaturn-libretro:45-03a . (libretro_smoke: PASS)"
        status: pass
    human_judgment: false
  - id: D2
    description: "A self-tested source scan rejects sleep, usleep, nanosleep, clock_gettime, gettimeofday, time( and the unistd/time headers in src/libretro.c and runs beside the smoke in the pinned Docker build"
    requirement: LIB-05
    verification:
      - kind: integration
        ref: "docker buildx build --platform linux/amd64 -f Dockerfile.libretro -t virtuasaturn-libretro:45-03b . (libretro_smoke: PASS, libretro_determinism_scan: PASS)"
        status: pass
      - kind: unit
        ref: "python3 -B tests/libretro_determinism_scan.py --self-test"
        status: pass
    human_judgment: false
  - id: D3
    description: "docs/libretro-core.md and the .info describe Phase 45 input and audio behavior and honest limits, with both stale sample-discard sentences and the deferred-wiring text removed"
    requirement: LIB-07
    verification:
      - kind: other
        ref: "docs grep chain: exact Phase 45 title, Input and audio heading, Honest Phase 45 limits heading, RETRO_DEVICE_ID_JOYPAD_B, no wall-clock, zero stale sentences, Phase 45 .info description"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless"
        status: pass
    human_judgment: false

duration: 7 min
completed: 2026-12-11
status: complete
---

# Phase 45 Plan 03: Capability honesty, determinism scan and docs Summary

**The runtime capability refusals now match the committed `.info` line for line, a self-tested no-wall-clock scan runs beside the smoke in the pinned Docker build, and the docs and metadata describe the Phase 45 input and audio behavior with honest limits.**

## Performance

- **Duration:** 7 min
- **Started:** 2026-12-11T04:50:05Z
- **Completed:** 2026-12-11T04:57:28Z
- **Tasks:** 3
- **Files modified:** 6 (1 created, 5 modified)

## Accomplishments

- `tests/libretro_smoke.c` now takes the `.info` as its fourth argument, reads it with a bounded null-terminated buffer, and asserts the seven exact capability lines. While the demo is loaded it asserts serialize size 0, false serialize/unserialize with a 64-byte `0xA5` pattern buffer left unchanged, memory NULL/0 for ids 0..4 plus sentinel 5 and `0xFFFFFFFF`, no-op cheat calls and no special load, then runs one healthy frame and still sees one batch call with exactly 526 frames.
- `CMakeLists.txt` passes `virtuasaturn_libretro.info` to the smoke and registers `libretro_determinism_scan` with a 15 s timeout inside the libretro block.
- `tests/libretro_determinism_scan.py` scans `src/libretro.c` for `sleep(`, `usleep(`, `nanosleep`, `clock_gettime`, `gettimeofday`, `time(`, `<unistd.h>` and `<time.h>`; its self-test (clean sample, one planted token) runs on every invocation before the source is read.
- `Dockerfile.libretro` runs `libretro_smoke` and `libretro_determinism_scan` as separate CTest selections with explicit PASS echoes, so a missing scan registration fails the build rather than being masked by the smoke selection.
- `docs/libretro-core.md` is retitled for Phase 45, both stale sample-discard sentences are replaced by the per-chunk drain and single batch submit, a 13-row mapping table and the audio path are documented, and the limits section states the save-state/rewind/run-ahead/netplay consequence and the demo's four observed bits. The `.info` description is Phase 45 text with every capability flag unchanged.

## Task Commits

Each task was committed atomically:

1. **Task 1: assert capability refusals against the .info declaration** - `bd984e3` (feat)
2. **Task 2: register a no-wall-clock scan for the wrapper** - `d33b2f7` (feat)
3. **Task 3: document Phase 45 input and audio with honest limits** - `26d7e00` (docs)

**Plan metadata:** docs commit follows this SUMMARY.

_Note: the tracer's verification tag (`45-03a`) and the scan task's tag (`45-03b`) both ran the full pinned Docker build and passed._

## Files Created/Modified

- `tests/libretro_determinism_scan.py` - fixed-token wall-clock scan with an unconditional clean/planted self-test
- `tests/libretro_smoke.c` - bounded `.info` reader, exact-line flag assertions, all-id/pattern-buffer/cheat capability block, post-capability 526-frame proof
- `CMakeLists.txt` - `.info` fourth smoke argument and the `libretro_determinism_scan` CTest registration
- `Dockerfile.libretro` - two CTest selections with both PASS echoes
- `docs/libretro-core.md` - Phase 45 title, intro, input/audio section, honest limits
- `virtuasaturn_libretro.info` - Phase 45 description, flags unchanged

## Decisions Made

- Asserted `.info` flags as whole lines (`\nkey = "value"\n`) so a different key or a partial value cannot satisfy the check.
- Moved the capability block from after `retro_unload_game` to while the demo is loaded, then ran one healthy frame, exactly as the plan requires to prove the queries change no machine state.
- The scan reports the longest matching token per line, so `usleep(` is named rather than its `sleep(` substring while any hit still exits non-zero.
- Kept `scripts/check.py` and the macOS headless selection untouched; the scan runs only in the pinned Docker build.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- LIB-05, LIB-06 and LIB-07 evidence is complete: the runtime refusals match the declaration, the no-wall-clock property is enforced by a registered scan, and the docs and `.info` are Phase 45 text.
- All three Phase 45 plans are complete; Phase 46 (packaging and release) can build on the pinned Docker build, the artifact gate and the install layout.
- The real RetroArch/Steam Deck input and audio check remains the deferred human verification that Phase 46 re-covers. No blockers.

---
*Phase: 45-input-and-audio*
*Completed: 2026-12-11*

## Self-Check: PASSED

- `tests/libretro_determinism_scan.py`, `tests/libretro_smoke.c`, `CMakeLists.txt`, `Dockerfile.libretro`, `docs/libretro-core.md` and `virtuasaturn_libretro.info` exist.
- Task commits `bd984e3`, `d33b2f7` and `26d7e00` are ancestors of HEAD; the measured plan commit count is 3.
- Docker tags `45-03a` and `45-03b` exit 0; `libretro_smoke: PASS` and `libretro_determinism_scan: PASS` appear in the `45-03b` build log.
- The docs grep chain exits 0 and `./scripts/check.sh --headless` reports pass.
- `git diff --name-only HEAD -- src/core.c src/scsp.c src/scu.c src/vdp2.c src/sh2.c src/sh2_decode.c src/headless.c scripts/check.py` prints nothing.
