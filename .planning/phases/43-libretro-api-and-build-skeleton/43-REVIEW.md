---
phase: 43-libretro-api-and-build-skeleton
reviewed: 2026-12-11T01:01:21Z
depth: standard
files_reviewed: 11
files_reviewed_list:
  - .dockerignore
  - CMakeLists.txt
  - Dockerfile.libretro
  - NOTICE
  - docs/libretro-core.md
  - scripts/verify_libretro_artifact.sh
  - src/libretro.c
  - src/libretro.map
  - tests/libretro_smoke.c
  - third_party/libretro/README.md
  - virtuasaturn_libretro.info
findings:
  critical: 0
  warning: 0
  info: 9
  total: 9
  necessity: 0
status: issues_found
---

# Phase 43: Code Review Report (iteration 2)

**Reviewed:** 2026-12-11T01:01:21Z
**Depth:** standard
**Files Reviewed:** 11
**Status:** issues_found (0 critical, 0 warning, 9 info)

## Summary

No structural (fallow) findings were provided; every finding below is narrative and was found by direct review. This is the iteration-2 re-review after the fix pass in commits `4d30f16..249ec9f`.

**All seven in-scope fixes landed and are correct. No regressions were found.**

- **CR-01** (`.dockerignore`): `.dockerignore:1-5` now ignores `build*/`, covering `build/`, `build-libretro/` and `build-repro/`; both in-image configure steps use `cmake --fresh` (`Dockerfile.libretro:22,33`). A host `CMakeCache.txt` can no longer reach the container context.
- **WR-01** (install layout): `docs/libretro-core.md:66-75` now installs the `.info` into `INFO_DIR` (`.../retroarch/info`) and documents the native Linux pair.
- **WR-02** (silent smoke skip): `Dockerfile.libretro:31` adds `--no-tests=error`, so an unregistered `libretro_smoke` now fails the build. `--no-tests` requires CMake >= 3.20; the pinned bookworm image ships 3.25.
- **WR-03** (macOS symbol leak): `CMakeLists.txt:66-95` FATAL_ERRORs unless `CMAKE_SYSTEM_NAME` is `Linux`, and the version script is now applied unconditionally inside that block. I reproduced both branches: `cmake -DVS_ENABLE_LIBRETRO=ON` on this macOS host fails with "VS_ENABLE_LIBRETRO requires a Linux host", while the default (libretro OFF) configure succeeds. The export story is sound: `RETRO_API` expands to `__attribute__((visibility("default")))` (`third_party/libretro/libretro.h:79-80`), which overrides `-fvisibility=hidden` for the `retro_*` entry points, and `local: *` in `src/libretro.map` hides the archive's `vs_*` symbols.
- **WR-04** (pixel format ignored): `negotiate_environment()` now returns `bool` and reports the `SET_PIXEL_FORMAT` result; `retro_load_game` refuses the load before copying any state (`src/libretro.c:56-68,200-227`). The call order matches the header contract (call inside `retro_load_game`). No partial-state regression: on rejection `g_image`/`g_image_size`/`g_loaded` are untouched. The new rejection branch is untested (IN-09).
- **WR-05** (`.info` overstatement): `virtuasaturn_libretro.info:27` now describes the Phase 43 skeleton honestly.
- **WR-06** (unpinned apt): the limitation is documented in `Dockerfile.libretro:11-13`, `docs/libretro-core.md:44-47` and `third_party/libretro/README.md:28-31`.

Other cross-checks: the 25 `retro_*` exports remain consistent across `src/libretro.c`, `src/libretro.map` and the sorted expected list in `scripts/verify_libretro_artifact.sh`; the vendored `libretro.h` SHA-256 matches the provenance README (`469b0fbe…`); the MIT text matches `NOTICE`; the changed C sources pass `clang -std=c17 -Wall -Wextra -Wpedantic -Werror -fsyntax-only`; `scripts/check.py` still does not pass or assert `VS_ENABLE_LIBRETRO` (so IN-05 stands). I did not re-run the end-to-end Docker build; that verification rests on the fixer's record (`43-REVIEW-FIX.md`) plus the static review above.

The eight Info findings from iteration 1 were out of fix scope. Each was re-checked against the current source and is still accurate; they are carried below unchanged in substance (with updated line numbers). IN-09 is new and was introduced by the WR-04 fix. No necessity findings: the NULL/`g_environment` guards sit on the frontend trust boundary and the empty controller-device branch is already category-3 (IN-02), so `necessity: 0`.

## Info

### IN-01: Phase-43 state is written but never read

**File:** `src/libretro.c:24-33`
**Issue:** `g_image`, `g_image_size`, `g_loaded`, `g_audio_sample`, `g_audio_sample_batch` and `g_input_state` are assigned but never read; `g_loaded` never gates `retro_run`. This is intentional scaffolding for Phases 44/45, but it is inert in Phase 43 and the compiler may elide the `g_image` copy entirely.
**Fix:** Keep the scaffold if the phase plan requires it, but add a comment that it is inert until Phase 44/45 so a later reader does not assume the image is used.

### IN-02: `retro_set_controller_port_device` is an empty no-op with a pointless branch

**File:** `src/libretro.c:165-171`
**Issue:** The early `return` and the fall-through do the same thing (nothing); the condition communicates no behavior.
**Fix:** Replace the body with a comment describing the Phase 45 plan, or record the selected device once input is wired.

### IN-03: `retro_deinit` clears callbacks that the frontend may not re-register

**File:** `src/libretro.c:89-100`
**Issue:** `retro_deinit` nulls `g_environment` and all callback pointers. If a frontend calls `retro_init` again without re-calling the setters, `negotiate_environment()` silently no-ops and no pixel format is negotiated.
**Fix:** Preserve the callback pointers in `retro_deinit` (reset only loaded state and buffers), or document that the frontend must re-register.

### IN-04: `-O2` is overridden by the `-O3` from `Release`

**File:** `Dockerfile.libretro:23,28,34,39`
**Issue:** `CMAKE_C_FLAGS` contains `-O2`, but `CMAKE_BUILD_TYPE=Release` appends `-O3` after it and GCC uses the last `-O` flag, so the intended optimization level is not what compiles. Both trees use the same flags, so the `cmp` still passes.
**Fix:** Drop `-O2`, or set `-DCMAKE_C_FLAGS_RELEASE="-O2 -ffile-prefix-map=/src=."` so the intended level is effective.

### IN-05: Docs claim the headless gate forces `VS_ENABLE_LIBRETRO` off, but the gate relies on the default

**File:** `docs/libretro-core.md:29-32`
**Issue:** `scripts/check.py:268` passes only `-DVS_ENABLE_APPKIT=OFF -DVS_ENABLE_NATIVE_TESTS=OFF`; it neither passes `-DVS_ENABLE_LIBRETRO=OFF` nor asserts it in the cache check at `scripts/check.py:373-374`. A stale `build/headless` cache configured with the option ON would keep it ON, contradicting the docs. (After WR-03 this would now FATAL_ERROR on macOS instead of building, but the documented statement is still not enforced.)
**Fix:** Qualify the docs ("the option defaults to OFF"), or (outside this phase's constraint that `check.py` stay unchanged) assert `VS_ENABLE_LIBRETRO:BOOL=OFF` in the headless cache.

### IN-06: Docs content-policy and intro wording are imprecise

**File:** `docs/libretro-core.md:3-5,88-90`
**Issue:** The content policy says "at most 65,536 bytes with an even length", but `retro_load_game` also rejects size 0 (`src/libretro.c:206`); the nonzero minimum is undocumented. The intro also says the core "wraps the existing deterministic machine through the public C API", but Phase 43 calls no machine functions (the limits section later corrects this).
**Fix:** State "a nonzero even length", and reword the intro to say the wrapper will drive the machine from Phase 44.

### IN-07: Smoke-test coverage gaps and an unused include

**File:** `tests/libretro_smoke.c:7,181-214,287`
**Issue:** The admission tests reject 65,537 bytes but never prove the 65,536-byte boundary is accepted; the descriptor test checks only `g_input_descriptor_count >= 13`, not port/device/id contents; `<stdlib.h>` (line 7) is unused.
**Fix:** Add a 65,536-byte accept case, assert at least one descriptor's `port == 0`, `device == RETRO_DEVICE_JOYPAD` and a known `id`, and drop the unused include.

### IN-08: `has_vsimg_suffix(NULL)` returning true is intentional but undocumented

**File:** `src/libretro.c:173-198` (the NULL branch at `180-182`)
**Issue:** Returning `true` for a NULL path is required by the `need_fullpath=false` contract (the frontend may pass `path == NULL`), but it reads like an inverted check.
**Fix:** Add a one-line comment: "NULL path is allowed when need_fullpath is false; the data/size are authoritative."

### IN-09: The RGB565-rejection branch added by the WR-04 fix has no automated test

**File:** `tests/libretro_smoke.c:65-95` and `src/libretro.c:63-65,218-221`
**Issue:** The fix added a new failure path — `negotiate_environment()` returns false when the frontend rejects `SET_PIXEL_FORMAT`, and `retro_load_game` then refuses the load and sets no state. The smoke test's `environment_callback` returns `true` for `SET_PIXEL_FORMAT` unconditionally, so that branch is never exercised. The fixer's own report marks WR-04 "requires human verification (logic change)", and this is the only in-scope logic change in the fix set without an automated negative control.
**Fix:** Add a negative-control test: make the environment callback (or a flag it reads) return false for `SET_PIXEL_FORMAT`, then assert `retro_load_game` returns false and that `g_image_size`/`g_loaded` are not left set (e.g. a subsequent valid load still succeeds and `g_pixel_format_calls` increments exactly once). This keeps the new path covered without touching the machine sources.

---

_Reviewed: 2026-12-11T01:01:21Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
