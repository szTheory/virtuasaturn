---
phase: 44-content-and-video
plan: 01
subsystem: libretro-core
tags: [libretro, profile-5, rgb565, direct-load, docker, ctest, demo-fixture]

requires:
  - phase: 43-libretro-api-and-build-skeleton
    provides: vendored libretro.h, the 25-export version-scripted core, bounded .vsimg admission, and the pinned Docker smoke recipe
provides:
  - committed authored demo.vsimg (9,024 B) with provenance and a CMake SHA-256 gate
  - profile-5 instance lifecycle (create/load/destroy) after admission
  - one 269,312-tick frame per retro_run in at-most-4,096-tick chunks with a per-chunk audio FIFO drain
  - wrapper-local RGB555_BE to RGB565 conversion proven against an independent lockstep reference
  - exactly one retro_video_refresh per run at 320x224 pitch 640 with last-frame duplication
  - admission and RGB565-rejection negative controls, closing Phase 43 IN-09
affects: [44-02, 45, 46]

actuals:
  tokens: 9739
  tasks: 2
  commits: 2

tech-stack:
  added: []
  patterns:
    - "Profile-5 wrapper owns a vs_instance and retained admitted image; machine sources unchanged"
    - "Bounded chunked advance (min(remaining, 4096)) with drain-after-every-chunk"
    - "Copy-or-keep presentation with a black-initialized RGB565 buffer and one callback per run"
    - "Independent lockstep reference instance in the smoke test for pixel-exact conversion"

key-files:
  created:
    - tests/fixtures/audio-four-cell-game/demo.vsimg
    - tests/fixtures/audio-four-cell-game/DEMO-VSIMG-PROVENANCE.md
  modified:
    - src/libretro.c
    - tests/libretro_smoke.c
    - CMakeLists.txt

key-decisions:
  - "Commit the 9,024-byte authored demo with a CMake file(SHA256) gate rather than building a sh-elf toolchain in Docker (D-12)"
  - "Advance 269,312 ticks as 65 x 4,096 + 3,072 chunks, draining and discarding the FIFO after each chunk (D-04, D-05)"
  - "Convert RGB555_BE to RGB565 with green bit replication; prove it against a test-local PPM-algebra reference, never the wrapper converter (D-08, D-09, D-13)"
  - "Scan runs 2 through 6 for the first non-black frame instead of hard-coding run 2 (D-14)"
  - "Refuse RGB565 before copying bytes or creating an instance so a rejected load leaves no partial state (D-15)"

patterns-established:
  - "Bounded untrusted content: validate size/even/suffix, then copy into a fixed 64 KiB buffer; the machine re-validates"
  - "Static buffers only in the wrapper: g_image, g_rgb555, g_frame, g_message; no per-frame allocation"
  - "Diagnostics via RETRO_ENVIRONMENT_SET_MESSAGE with report-once fault handling"
  - "Smoke-test assertion style: linear main, CHECK with line-number diagnostics, callback counters reset per measured phase"

requirements-completed: [LIB-03, LIB-04]

coverage:
  - id: D1
    description: "Committed authored demo.vsimg (9,024 B, SHA-256 pinned) with provenance and a CMake digest gate"
    requirement: LIB-03
    verification:
      - kind: integration
        ref: "docker buildx build -f Dockerfile.libretro . (CMake file(SHA256) gate + libretro_smoke)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Profile-5 load, 269,312-tick chunked advance, FIFO drain, RGB565 conversion and one frame per run"
    requirement: LIB-04
    verification:
      - kind: integration
        ref: "tests/libretro_smoke.c#lockstep 71,680-pixel comparison (pinned Docker ctest)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Admission and RGB565-rejection refusals with messages, no crash and no partial state; 65,536-byte boundary accepted"
    requirement: LIB-03
    verification:
      - kind: integration
        ref: "tests/libretro_smoke.c#check_admission_rejections and IN-09 RGB565 rejection (pinned Docker ctest)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Real RetroArch / Steam Deck load of the packaged core"
    verification: []
    human_judgment: true
    rationale: "Requires owner hardware and a real frontend; the dlopen smoke proves the ABI and callbacks, not RetroArch's loader. Deferred and re-covered by Phase 46's Deck release check."

duration: 7min
completed: 2026-12-11
status: complete
plan_head_before: bdc4420119594d3b0b014395c88244f905db25d0
plan_head_after: b00ec0155c58150bde0f5e4efd1e8f726b3ee3f5
---

# Phase 44 Plan 01: Content and video tracer Summary

**The committed four-cell demo loads into a profile-5 core, advances 269,312 synthetic ticks per run, converts RGB555_BE to RGB565, and presents exactly one pixel-exact 320x224 frame per run.**

## Performance

- **Duration:** 7 min
- **Started:** 2026-12-11T02:10:48Z
- **Completed:** 2026-12-11T02:18:38Z
- **Tasks:** 2
- **Files modified:** 5

## Accomplishments

- Committed `tests/fixtures/audio-four-cell-game/demo.vsimg` (9,024 B, SHA-256 `0fad450b...`) with a provenance note and a CMake `file(SHA256)` gate; regenerated reproducibly from the tracked `program.s` with the pinned GNU sh-elf binutils `2.47.20260726`.
- `retro_load_game` now creates and loads a `VS_PROFILE_DIRECT_LOAD_AUDIO` instance after admission and retains the admitted image for reset.
- Each `retro_run` advances exactly 269,312 ticks as 65 x 4,096 + 3,072 chunks, drains the 256-frame audio FIFO after every chunk, converts the machine's RGB555_BE frame to RGB565, and presents exactly one 320x224 frame at pitch 640.
- The smoke test advances a second profile-5 instance in lockstep and compares all 71,680 pixels against a test-local PPM-algebra reference; the first run is black, and the first authored frame appears inside runs 2 through 6.
- Every admission refusal (NULL, NULL data, size 0, size 65,537, odd size, non-`.vsimg`) sends a specific message; the RGB565-rejection control (Phase 43 IN-09) fails the load and leaves a black following frame; the 65,536-byte boundary is accepted and unload is safe.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end load, advance, convert, present** - `12ef6c9` (feat)
2. **Task 2: Content admission and pixel-format refusals, including IN-09** - `b00ec01` (test)

**Plan metadata:** (this SUMMARY commit)

## Files Created/Modified

- `tests/fixtures/audio-four-cell-game/demo.vsimg` - committed authored demo image (9,024 B, SHA-256 pinned)
- `tests/fixtures/audio-four-cell-game/DEMO-VSIMG-PROVENANCE.md` - source, recipe, toolchain, digest and redistribution record
- `src/libretro.c` - profile-5 lifecycle, chunked advance, FIFO drain, RGB565 conversion, one-callback presentation, reset reload and fault handling
- `tests/libretro_smoke.c` - fixture load, message capture, lockstep reference, pixel comparison, admission and RGB565 refusals
- `CMakeLists.txt` - demo path, SHA-256 gate, second smoke argument, 60 s timeout, `virtuasaturn` link

## Decisions Made

- Committed the demo image with a CMake digest gate rather than adding a Docker sh-elf toolchain stage (D-12).
- Chunked the frame as 65 x 4,096 + 3,072 and drained/discarded the FIFO after each chunk; Phase 45 replaces the discard with batch submission (D-04, D-05).
- Used the PPM-algebra reference (expand to RGB24, shift back to RGB565) as the independent converter so the comparison can fail if the wrapper swaps fields (D-08, D-09, D-13).
- Scanned runs 2 through 6 for the first non-black frame instead of hard-coding run 2 (D-14).
- Refused RGB565 before any byte copy or instance creation (D-15).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Const-qualified local assignment in `retro_run`**
- **Found during:** Task 1 (local syntax check before the Docker build)
- **Issue:** `const vs_status copy_status;` cannot be assigned after declaration.
- **Fix:** Removed the `const` qualifier.
- **Files modified:** `src/libretro.c`
- **Verification:** `cc -std=c17 -fsyntax-only -Wall -Wextra` clean; pinned Docker build PASS.
- **Committed in:** `12ef6c9`

**2. [Rule 1 - Bug] Committed fixture inherited executable mode**
- **Found during:** Task 1 commit review
- **Issue:** `demo.vsimg` was staged as mode 100755 because the build output is executable.
- **Fix:** Set mode 0644 and amended the Task 1 commit.
- **Files modified:** `tests/fixtures/audio-four-cell-game/demo.vsimg`
- **Verification:** `git show --stat` reports `create mode 100644`.
- **Committed in:** `12ef6c9`

**3. [Rule 3 - Blocking] Pre-existing STATE.md line-count gate failure**
- **Found during:** Overall headless gate (`./scripts/check.sh --headless`)
- **Issue:** `process_brakes_contract` requires STATE.md under 80 lines; STATE.md was 87 lines (also in `HEAD` before this plan), so the gate failed before any Phase 44 change.
- **Fix:** Trimmed STATE.md to under 80 lines while performing the required plan-completion state update.
- **Files modified:** `.planning/STATE.md`
- **Verification:** `ctest --test-dir build/headless -R '^process_brakes_contract$'` passes after the trim.
- **Committed in:** metadata commit

---

**Total deviations:** 3 auto-fixed (2 bugs, 1 blocking)
**Impact on plan:** Two local code/mode fixes were required for correctness and clean history; the third resolved a pre-existing project gate failure in a file this plan is required to update. No scope creep.

## Issues Encountered

- The macOS headless gate initially failed only on the pre-existing STATE.md line count (87 lines vs the <80 contract). The machine and `scripts/check.py` are unchanged; the pinned Docker build (the task verify) passed on both tasks.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Ready for 44-02: reset reload, duplicate-frame presentation, guest-fault keep-last/report-once tests and `docs/libretro-core.md` updates.
- The real RetroArch/Steam Deck load remains an owner-deferred manual check, re-covered by Phase 46's packaged release check.
- Machine sources, `src/headless.c`, `src/libretro.map` and `scripts/check.py` are unchanged (`git diff` empty for those paths).

---
*Phase: 44-content-and-video*
*Completed: 2026-12-11*

## Self-Check: PASSED
