---
phase: 45-input-and-audio
plan: 02
subsystem: libretro-wrapper
tags: [libretro, audio, wav-fixture, pcm-comparison, soak, docker]

# Dependency graph
requires:
  - phase: 45-input-and-audio
    provides: plan 45-01 per-run input scheduling and the 526-frame per-run audio submit
  - phase: 44-libretro-video-path
    provides: pinned demo fixture, lockstep reference harness, 269,312-tick chunked advance
provides:
  - committed 16-frame WAV reference (33,708 bytes, SHA-256 fc8a67f5…) with a CMake digest gate
  - bounded RIFF/WAVE/fmt/data reader and a bit-exact 33,664-byte PCM comparison over 16 runs
  - 3,590-run 60-second soak with exact frame/batch/video/poll/query counts and no message
  - libretro_smoke CTest timeout raised to 300 s
affects: [45-03, 46]

actuals:
  tokens: 12200
  tasks: 2
  commits: 2
plan_head_before: f71e56c326e08ccde82d860e29ed0d207525779f
plan_head_after: 6639956e15d5c4295841d1c9d38b842a73c2be0b

tech-stack:
  added: []
  patterns:
    - "Committed binary fixture with provenance note and CMake file(SHA256) pin"
    - "Bounded WAV parse: cap the read at the pinned size, re-derive every header field"
    - "Gated total-capture buffer appends each run's batch PCM; memcmp against the data chunk"
    - "Reference-free soak that proves no underrun/desync from exact cumulative counts"

key-files:
  created:
    - tests/fixtures/audio-four-cell-game/reference-16-frame.wav
    - tests/fixtures/audio-four-cell-game/REFERENCE-WAV-PROVENANCE.md
  modified:
    - tests/libretro_smoke.c
    - CMakeLists.txt

key-decisions:
  - "Pin the generated WAV's actual SHA-256; it matched the research candidate exactly, so no stale-candidate note was needed"
  - "Compare the PCM bit-exactly and document the 44,100 Hz header as a playback label over the 512-tick cadence; no resampling"
  - "Gate the total-capture buffer behind a flag so the other smoke blocks keep their per-run capture semantics"
  - "Keep the soak reference-free and bound it at 3,590 runs inside a 300 s CTest timeout"

patterns-established:
  - "Audio fixture: commit deterministic machine output, record provenance, pin the digest in CMake, fail configure on drift"
  - "WAV reader: bounded read, structural validation, data pointer derived from the parsed chunk, never trusted as a length"

requirements-completed: [LIB-06]

coverage:
  - id: D1
    description: "The core's per-run 16-frame sequence reproduces the committed headless WAV's 33,664-byte PCM chunk byte for byte, with the 44.1 kHz header documented as a playback label"
    requirement: LIB-06
    verification:
      - kind: integration
        ref: "docker buildx build --platform linux/amd64 -f Dockerfile.libretro (libretro_smoke: PASS, tag 45-02a)"
        status: pass
    human_judgment: false
  - id: D2
    description: "A 60-second soak of 3,590 runs submits 1,888,340 frames in 3,590 batch calls with 3,590 video callbacks, 3,590 polls, 46,670 queries and no message, inside the 300 s timeout"
    requirement: LIB-06
    verification:
      - kind: integration
        ref: "docker buildx build --platform linux/amd64 -f Dockerfile.libretro (libretro_smoke: PASS, tag 45-02b)"
        status: pass
    human_judgment: false

duration: 19 min
completed: 2026-12-11
status: complete
---

# Phase 45 Plan 02: WAV reference and 60-second soak Summary

**The core's per-run scheduled 16-frame sequence reproduces the committed headless WAV byte for byte, and a 3,590-run 60-second soak shows exact frame, batch and video counts with no underrun or desync.**

## Performance

- **Duration:** 19 min
- **Started:** 2026-12-11T04:28:00Z
- **Completed:** 2026-12-11T04:47:00Z
- **Tasks:** 2
- **Files modified:** 4 (2 created, 2 modified)

## Accomplishments

- Generated `reference-16-frame.wav` (33,708 bytes; 33,664-byte data chunk; 8,416 S16 stereo frames) with the tracked `virtuasaturn-headless` target and committed the exact bytes. Its actual SHA-256 `fc8a67f54fa09d3faa5597c9d516bbed2bc54ed290fe9af4aae374d0c680f4a5` matched the research candidate, so the candidate was pinned directly.
- Added `REFERENCE-WAV-PROVENANCE.md` with the identity table (bytes, digest, data size, source `demo.vsimg` digest), the exact recipe and tick count, the toolchain/writer identity, the "machine's own samples, not a synthetic tone" statement, the Apache-2.0 redistribution note and the 44.1 kHz playback-label explanation.
- `CMakeLists.txt` now defines `VS_LIBRETRO_WAV`, appends it to `CMAKE_CONFIGURE_DEPENDS`, runs `file(SHA256 …)`, fails configure with `FATAL_ERROR` on a mismatch, and passes the WAV as the third `libretro_smoke` argument. The smoke timeout is raised from 60 s to 300 s.
- `tests/libretro_smoke.c` requires four arguments, adds a bounded `load_wav` that validates RIFF/WAVE/fmt/data (PCM 1, 2 channels, 16 bits, rate 44,100, data 33,664), accumulates each run's batch PCM into a gated 33,664-byte buffer, drives the 16-mask sequence one event per run and asserts a `memcmp`-exact match, 8,416 total frames and 526 per run.
- Added `check_soak`: 3,590 consecutive runs with the demo loaded and the 16-mask sequence cycled, asserting 1,888,340 frames, 3,590 batch calls, 3,590 video callbacks, 3,590 polls, 46,670 input-state queries, zero shape errors and no message.

## Task Commits

Each task was committed atomically:

1. **Task 1: generate, pin and compare the 16-frame WAV reference** - `208a285` (feat)
2. **Task 2: 60-second soak with exact counts and a 300 s timeout** - `6639956` (feat)

**Plan metadata:** docs commit follows this SUMMARY.

_Note: both task verification tags (`45-02a`, `45-02b`) ran the full pinned Docker smoke and passed._

## Files Created/Modified

- `tests/fixtures/audio-four-cell-game/reference-16-frame.wav` - committed 16-frame S16 stereo PCM reference, SHA-256 pinned
- `tests/fixtures/audio-four-cell-game/REFERENCE-WAV-PROVENANCE.md` - source, recipe, toolchain, digest, rate-label and redistribution record
- `tests/libretro_smoke.c` - bounded WAV reader, 16-frame capture/compare block, 3,590-run soak
- `CMakeLists.txt` - WAV digest gate, third smoke argument, `TIMEOUT 300`

## Decisions Made

- Pinned the actual generated digest rather than the research candidate; they were identical, so the provenance records the actual value with no discrepancy note.
- Kept the PCM comparison bit-exact and resampling-free, with the 44.1 kHz header documented as a playback label over the 512-tick synthetic cadence (D-20).
- Gated the total-capture accumulation behind `g_capture_total` so the Phase 44/45 per-run blocks and the SLEEP/fault controls keep their existing capture semantics.
- Kept the soak reference-free and count-only, bounded at 3,590 runs, per D-21 and Pitfall 7.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- LIB-06 audio evidence is complete: the WAV comparison proves per-run scheduling matches the headless all-at-once schedule, and the soak proves the per-run accounting holds over 3,590 runs.
- Plan 45-03 can build on the bounded fixture-loading pattern and the exact-count helpers; the unsupported-capability controls and the deterministic-source scan remain.
- No blockers.

## Self-Check: PASSED

- `tests/fixtures/audio-four-cell-game/reference-16-frame.wav` exists, is 33,708 bytes and is committed in `208a285`.
- `tests/fixtures/audio-four-cell-game/REFERENCE-WAV-PROVENANCE.md` exists and is committed in `208a285`.
- `CMakeLists.txt` pins `fc8a67f54fa09d3faa5597c9d516bbed2bc54ed290fe9af4aae374d0c680f4a5` and sets `TIMEOUT 300`.
- Docker tags `45-02a` and `45-02b` exit 0 with `libretro_smoke: PASS`.
- `./scripts/check.sh --headless` reports pass after both tasks.
- `git diff --name-only HEAD -- src/core.c src/scsp.c src/scu.c src/vdp2.c src/sh2.c src/sh2_decode.c src/headless.c scripts/check.py` prints nothing.

---
*Phase: 45-input-and-audio*
*Completed: 2026-12-11*
