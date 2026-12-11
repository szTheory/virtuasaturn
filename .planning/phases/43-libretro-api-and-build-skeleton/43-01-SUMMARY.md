---
phase: 43-libretro-api-and-build-skeleton
plan: 01
subsystem: libretro-core-build
tags: [libretro, retrorch, cmake, docker, dlopen, mit, rgb565]

# Dependency graph
requires:
  - phase: 43-libretro-api-and-build-skeleton
    provides: phase context, research memo, pattern map and validation strategy
provides:
  - vendored MIT libretro.h with provenance and LICENSE
  - all 25 retro_* exports in src/libretro.c
  - linker version script exposing only the 25 symbols
  - optional VS_ENABLE_LIBRETRO shared target (default OFF)
  - pinned Debian x86_64 Docker build recipe
  - dlopen smoke test covering ABI, metadata, negotiation and two black frames
affects: [44-content-and-video, 45-input-and-audio, 46-packaging-and-release]

actuals:
  tokens: 105694
  tasks: 3
  commits: 3
plan_head_before: e91835c42d007ac13b36295c39f31a682cf52cf2
plan_head_after: 624e6844ce4c51b0e486ff6ff486118e4bbee209

tech-stack:
  added: [vendored libretro.h (MIT), Debian bookworm-slim Docker builder]
  patterns: [optional CMake shared target, GNU version script, dlopen smoke harness]

key-files:
  created:
    - third_party/libretro/libretro.h
    - third_party/libretro/LICENSE
    - third_party/libretro/README.md
    - src/libretro.c
    - src/libretro.map
    - tests/libretro_smoke.c
    - Dockerfile.libretro
    - .dockerignore
  modified:
    - CMakeLists.txt

key-decisions:
  - "Vendor libretro.h at commit ae22debd425c33fe355ac2e51d9a140d7e8b3fa6 and record its SHA-256 in third_party/libretro/README.md"
  - "Keep the libretro target optional and default OFF; scripts/check.py and the deterministic machine sources are unchanged"
  - "Use RGB565, 320x224, 59.83 fps and 526 * 59.83 Hz from the research memo; Phase 43 presents a static black frame"
  - "Admission rejects null, empty, oversized, odd and non-.vsimg inputs before copying into the bounded 65,536-byte buffer"

patterns-established:
  - "Optional core target: POSITION_INDEPENDENT_CODE on the static archive, -fvisibility=hidden, version script on UNIX AND NOT APPLE, PREFIX \"\" and no SOVERSION"
  - "Smoke test links only ${CMAKE_DL_LIBS}, resolves symbols with dlsym + memcpy and is registered only under VS_ENABLE_LIBRETRO on Linux"
  - "Docker recipe configures with BUILD_TESTING=ON and runs ctest -R '^libretro_smoke$' before echoing libretro_smoke: PASS"

requirements-completed: [LIB-01, LIB-02]

coverage:
  - id: D1
    description: "A pinned Debian x86_64 Docker build produces virtuasaturn_libretro.so with exactly the 25 retro_* exports, no vs_* leakage, an unversioned SONAME and libc-only dependencies"
    requirement: LIB-01
    verification:
      - kind: integration
        ref: "docker buildx build --platform linux/amd64 -f Dockerfile.libretro . (libretro_smoke: PASS; nm -D shows 25 retro_* and no other defined exports; readelf shows SONAME virtuasaturn_libretro.so and NEEDED libc.so.6)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The MIT libretro.h is vendored with its license, source URL, commit, retrieval date and SHA-256 provenance"
    requirement: LIB-01
    verification:
      - kind: other
        ref: "third_party/libretro/LICENSE contains 'Permission is hereby granted'; README records commit ae22debd... and SHA-256 469b0fbe..."
        status: pass
    human_judgment: false
  - id: D3
    description: "System and AV info report VirtuaSaturn 0.1.0, vsimg, need_fullpath=false, 320x224 RGB565, 59.83 fps and 526 * 59.83 Hz; load negotiates RGB565 and one digital pad"
    requirement: LIB-02
    verification:
      - kind: integration
        ref: "tests/libretro_smoke.c inside Docker (checks system info, AV fields, SET_PIXEL_FORMAT and SET_INPUT_DESCRIPTORS)"
        status: pass
    human_judgment: false
  - id: D4
    description: "A trivial 2-byte .vsimg is admitted while null, empty, oversized, odd and non-.vsimg inputs are rejected; two retro_run calls present exactly two black 320x224 RGB565 frames at pitch 640 with input polling and no audio callbacks"
    requirement: LIB-02
    verification:
      - kind: integration
        ref: "tests/libretro_smoke.c inside Docker (admission rejections, two-frame black check, input poll >= 2, audio calls == 0, double unload/deinit)"
        status: pass
    human_judgment: false
  - id: D5
    description: "The macOS headless gate and the deterministic machine sources are unchanged; VS_ENABLE_LIBRETRO defaults OFF and the smoke test is not in the macOS selection"
    requirement: LIB-02
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless (62 tests pass); git diff --quiet HEAD~3 -- scripts/check.py src/core.c src/scsp.c src/scu.c src/vdp2.c src/sh2.c src/sh2_decode.c include/virtuasaturn/core.h"
        status: pass
    human_judgment: false

duration: ~20min
completed: 2026-12-11
status: complete
---

# Phase 43 Plan 01: Libretro API and build skeleton Summary

**Loadable Linux x86_64 libretro skeleton exporting all 25 `retro_*` symbols, negotiating RGB565 and one Saturn pad, admitting a trivial `.vsimg`, and presenting two black 320x224 frames in a pinned Debian Docker smoke test.**

## Performance

- **Duration:** ~20 min
- **Started:** 2026-12-10T23:50:00Z (approx.)
- **Completed:** 2026-12-11T00:09:00Z
- **Tasks:** 3
- **Files modified:** 9 (8 created, 1 modified)

## Accomplishments

- Vendored the MIT `libretro.h` at commit `ae22debd425c33fe355ac2e51d9a140d7e8b3fa6` with its license text, source URL, retrieval date and SHA-256 record.
- Added `src/libretro.c` with all 25 `retro_*` exports and `src/libretro.map` with an explicit global list and `local: *;`.
- Added the optional `VS_ENABLE_LIBRETRO` shared target (default OFF) with PIC, `-fvisibility=hidden`, no SOVERSION and a Linux-only version script.
- Added a pinned `debian:bookworm-slim` Docker recipe and a dlopen smoke test that passes end to end (`libretro_smoke: PASS`).
- Confirmed the artifact: exactly 25 exported `retro_*` symbols, zero non-`retro_*` defined exports, SONAME `virtuasaturn_libretro.so`, and `libc.so.6` as the only dependency.
- Kept `scripts/check.py` and every deterministic machine source byte-identical; the macOS headless gate stays green at 62 tests.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end loadable core skeleton: vendor, build, dlopen** - `f1cfac0` (feat)
2. **Task 2: System and AV info, environment negotiation, honest optional calls** - `47d722f` (feat)
3. **Task 3: Trivial .vsimg admission, two black frames, and teardown** - `624e684` (feat)

**Plan metadata:** committed after this SUMMARY (docs: complete 43-01 plan)

### TDD evidence

- Task 1 RED: stub `retro_init` only → `libretro_smoke: missing symbol retro_deinit`; GREEN after all 25 exports.
- Task 2 RED: `libretro_smoke:232: check failed: g_pixel_format_calls == 1U`; GREEN after `SET_PIXEL_FORMAT`/`SET_INPUT_DESCRIPTORS` negotiation.
- Task 3 RED: `libretro_smoke:205: check failed: !p_retro_load_game(&game)` (odd-size admission); GREEN after full admission rules and input polling.

## Files Created/Modified

- `third_party/libretro/libretro.h` - unmodified vendored MIT libretro API header (10,164 lines).
- `third_party/libretro/LICENSE` - upstream MIT text.
- `third_party/libretro/README.md` - source URL, commit, retrieval date and SHA-256 provenance.
- `src/libretro.c` - all 25 exports, system/AV info, environment negotiation, bounded `.vsimg` admission and the static black frame.
- `src/libretro.map` - linker version script exposing only the 25 `retro_*` symbols.
- `tests/libretro_smoke.c` - dlopen harness for the ABI, metadata, negotiation, admission, two frames and teardown.
- `Dockerfile.libretro` - pinned Debian bookworm x86_64 configure/build/smoke recipe.
- `.dockerignore` - excludes `.git/`, `build/`, `.planning/`, `.claude/` and `**/.DS_Store`.
- `CMakeLists.txt` - adds `VS_ENABLE_LIBRETRO` (OFF), the guarded shared target and the Linux-only smoke-test registration.

## Decisions Made

- Used the research memo's final metadata values in Task 1 rather than throwaway placeholders, so Task 2 only adds negotiation and assertions.
- `retro_reset` clears the loaded image and frame, as the plan's Task 1 action states; Phase 44 owns reset-reload behavior.
- The smoke test compares the exact AV literals (`59.83`, `526.0 * 59.83`) because both sides use the same compile-time constants.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- None. The pinned `debian:bookworm-slim` digest resolved to `sha256:e67eeead736ff7bbe258ef088bff683635c561b1fcfefad0806c1df4ab49ce0e`; the first Docker build pulled the image and cached the apt layer.

## User Setup Required

None - no external service configuration required.

## Known Stubs

None. The static black frame is the intended Phase 43 skeleton behavior; Phase 44 wires the profile-5 machine, RGB555_BE conversion and frame pacing.

## Next Phase Readiness

- Phase 44 can replace the static frame path with a profile-5 instance, `vs_instance_load_direct`, 269,312-tick advancement in at-most-4,096-tick chunks, RGB555_BE-to-RGB565 conversion and reset reload.
- `retro_load_game` already stores the admitted image in a bounded static buffer, which Phase 44 can hand to `vs_instance_load_direct`.
- The smoke test harness, Docker recipe and version-script target are reusable; the audio assertion remains deferred to Phase 45.

---
*Phase: 43-libretro-api-and-build-skeleton*
*Completed: 2026-12-11*

## Self-Check: PASSED
