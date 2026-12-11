---
phase: 43-libretro-api-and-build-skeleton
reviewed: 2026-12-10T19:45:00Z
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
  critical: 1
  warning: 6
  info: 8
  total: 15
  necessity: 0
status: issues_found
---

# Phase 43: Code Review Report

**Reviewed:** 2026-12-10T19:45:00Z
**Depth:** standard
**Files Reviewed:** 11
**Status:** issues_found

## Summary

No structural (fallow) findings were provided; every finding below is narrative and was found by direct review. The 25 `retro_*` exports are consistent across `src/libretro.c`, `src/libretro.map`, and the expected list in `scripts/verify_libretro_artifact.sh` (verified by diffing all three). The vendored `libretro.h` SHA-256 matches the recorded provenance, the MIT text matches `NOTICE`, and the `.vsimg` admission bounds checks are correct. The main defects are in the build/verification plumbing and the user-facing install documentation rather than in the C core: the documented local build creates a directory that the documented Docker build then copies into its context and fails on; the Docker smoke step can pass without running the smoke test; and the manual RetroArch install puts the `.info` in the wrong directory. The C core has one latent ABI-contract bug (ignored `SET_PIXEL_FORMAT` result) and a macOS build path that leaks internal symbols.

## Critical Issues

### CR-01: `.dockerignore` omits the documented `build-libretro/` tree, so the documented Docker build hard-fails after a local build

**File:** `.dockerignore:1-5`
**Issue:** Only `build/` is ignored. The docs tell users to build locally into `build-libretro/` (`docs/libretro-core.md:16-19`), and the Docker recipe configures `build-libretro` and `build-repro` inside the image (`Dockerfile.libretro:19,30`). A developer who follows the docs in order (local build, then Docker build) has a host `build-libretro/CMakeCache.txt`; `COPY . .` copies it to `/src/build-libretro`, and `cmake -S . -B build-libretro` then aborts with:

```
CMake Error: The current CMakeCache.txt directory /src/build-libretro/CMakeCache.txt is different than the directory <host>/build-libretro where CMakeCache.txt was created.
```

I reproduced this by configuring a project in one directory, copying the tree, and re-running configure: CMake refuses to proceed. The same applies to `build-repro/`. This breaks the phase's primary artifact-verification path for anyone who builds locally first.

**Fix:** Exclude every build tree the docs or recipe can create, e.g. add `build*/` (or `build-libretro/` and `build-repro/`) to `.dockerignore`. As belt-and-braces, configure the container trees with `cmake --fresh` (CMake >= 3.24).

## Warnings

### WR-01: Manual install puts the `.info` in the `cores/` directory instead of the Core Info directory

**File:** `docs/libretro-core.md:63-67`
**Issue:** The prose says "copy them into the configured Cores and Core Info directories", but the example copies both files into `$CORE_DIR` (`.../retroarch/cores`). RetroArch reads `.info` files from the Core Info directory (`.../retroarch/info`, or the Flatpak equivalent `.../config/retroarch/info`), not `cores/`. Following the example leaves the metadata unapplied: the display name ("VirtuaSaturn (direct-load)"), `supported_extensions`, and the honest capability flags are not picked up, and "Load Content" will not present the core as documented. The example also contradicts the sentence immediately above it.

**Fix:**
```sh
CORE_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores"
INFO_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/info"
install -m 755 virtuasaturn_libretro.so   "$CORE_DIR/"
install -m 644 virtuasaturn_libretro.info "$INFO_DIR/"
```

### WR-02: Docker smoke step can report success without running the smoke test

**File:** `Dockerfile.libretro:28-29`
**Issue:** `ctest --test-dir build-libretro -R '^libretro_smoke$'` exits 0 when no test matches. I verified this: ctest prints `No tests were found!!!` and returns 0. If the test registration regresses (for example a guard or option change), the build still runs the unconditional `echo 'libretro_smoke: PASS'` and continues to the artifact checks, silently dropping the behavioral proof (admission, two frames, teardown). The verify script only checks the artifact's symbol/dependency shape, so the loss is not caught.

**Fix:** Add `--no-tests=error` (supported by the project's CMake >= 3.21; verified it exits non-zero) to the ctest invocation, and/or assert the test is present with `ctest -N`.

### WR-03: macOS build skips the version script, exporting the static library's `vs_*` symbols

**File:** `CMakeLists.txt:66-88`
**Issue:** The only host guard is `if(NOT UNIX)`, so on macOS (`UNIX` true, `APPLE` true) `virtuasaturn_libretro` builds. The version script is applied only under `if(UNIX AND NOT APPLE)`, and `-fvisibility=hidden` applies only to `src/libretro.c`, not to the `virtuasaturn` static archive. Without an export list, the dylib exports every default-visibility symbol pulled from `virtuasaturn.a`, including `vs_*` internals. That violates the stated ABI ("exactly the 25 `retro_*` exports with no `vs_*` leakage"), and `scripts/verify_libretro_artifact.sh` never runs on macOS to catch it.

**Fix:** Restrict the feature to Linux: `if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux") message(FATAL_ERROR "VS_ENABLE_LIBRETRO requires Linux") endif()`. Alternatively, add a macOS export list (`-Wl,-exported_symbols_list`) mirroring `src/libretro.map`.

### WR-04: `SET_PIXEL_FORMAT` result is ignored; RGB565 is presented even if rejected

**File:** `src/libretro.c:56-63` (and call site at `src/libretro.c:217`)
**Issue:** `negotiate_environment()` casts the `RETRO_ENVIRONMENT_SET_PIXEL_FORMAT` return to `(void)`. Per `third_party/libretro/libretro.h:884-897`, the default frontend format is `RETRO_PIXEL_FORMAT_0RGB1555` and the call returns false if RGB565 is unsupported. If a frontend rejects RGB565, the core still sends RGB565 bytes that the frontend interprets as 0RGB1555. The all-zero Phase 43 frame masks this (0x0000 is black in both formats), but the real video planned for Phase 44 will be miscolored.

**Fix:** Capture the result: if it is false, either fail `retro_load_game` with a message or fall back to emitting 0RGB1555 and record the negotiated format for `retro_run`.

### WR-05: `.info` description overstates Phase 43 capability

**File:** `virtuasaturn_libretro.info:27`
**Issue:** `description = "... Runs authored .vsimg WorkRAM-H images; ..."` is user-facing metadata, but Phase 43 only admits a trivial `.vsimg` and presents a black frame; it does not execute anything (`docs/libretro-core.md:8-12,86-102`). A user who installs the core and loads an image sees a black screen. This conflicts with the project's honest-capability rule.

**Fix:** Qualify the description for the skeleton (e.g. "Phase 43 skeleton: validates `.vsimg`; execution lands in Phase 44") or defer the "runs" claim until the machine is wired.

### WR-06: Docker apt packages are unpinned, so the build is not reproducible across rebuilds

**File:** `Dockerfile.libretro:11-14`
**Issue:** The base image is pinned by digest, but `apt-get update && apt-get install` resolves current bookworm package versions from live repositories. The toolchain (GCC, binutils, CMake) can change between rebuilds, producing a different artifact or a failed build. The phase's stated goal is a pinned, reproducible Docker build; the two-build `cmp` only proves reproducibility within a single run.

**Fix:** Pin package versions (`build-essential=<ver> cmake=<ver> ...`), or record the resolved versions in the provenance README and state that cross-time reproducibility is not guaranteed. A digest-pinned apt snapshot would be the robust option.

## Info

### IN-01: Phase-43 state is written but never read

**File:** `src/libretro.c:24-35`
**Issue:** `g_image`, `g_image_size`, `g_loaded`, `g_audio_sample`, `g_audio_sample_batch`, and `g_input_state` are assigned but never read; `g_loaded` never gates `retro_run`. This is intentional scaffolding for Phases 44/45, but it is dead in Phase 43, and the compiler may elide the `g_image` copy entirely.
**Fix:** Leave it if the phase plan requires the scaffold, but add a comment that it is inert until Phase 44/45 so a later reader does not assume the image is used.

### IN-02: `retro_set_controller_port_device` is an empty no-op with a pointless branch

**File:** `src/libretro.c:160-166`
**Issue:** The early `return` and the fall-through do the same thing (nothing). The condition currently communicates no behavior.
**Fix:** Replace the body with a comment describing the Phase 45 plan, or record the selected device once input is wired.

### IN-03: `retro_deinit` clears callbacks that the frontend may not re-register

**File:** `src/libretro.c:84-95`
**Issue:** `retro_deinit` nulls `g_environment` and all callback pointers. If a frontend calls `retro_init` again without re-calling the setters, `negotiate_environment()` silently no-ops and no pixel format is negotiated. The libretro contract keeps callbacks valid until the core is unloaded.
**Fix:** Preserve the callback pointers in `retro_deinit` (reset only loaded state and buffers), or document that the frontend must re-register.

### IN-04: `-O2` is overridden by the `-O3` from `Release`

**File:** `Dockerfile.libretro:25,36`
**Issue:** `CMAKE_C_FLAGS` contains `-O2`, but `CMAKE_BUILD_TYPE=Release` appends `-O3` after it, and GCC uses the last `-O` flag. The intended optimization level is not what compiles.
**Fix:** Drop `-O2`, or set `-DCMAKE_C_FLAGS_RELEASE="-O2 -ffile-prefix-map=/src=."` so the intended level is effective.

### IN-05: Docs claim the headless gate forces `VS_ENABLE_LIBRETRO` off, but the gate relies on the default

**File:** `docs/libretro-core.md:29-32`
**Issue:** `scripts/check.py:264-273` passes only `-DVS_ENABLE_APPKIT=OFF` and `-DVS_ENABLE_NATIVE_TESTS=OFF`; it does not pass `-DVS_ENABLE_LIBRETRO=OFF`, and the cache check at `scripts/check.py:374` asserts only `VS_ENABLE_NATIVE_TESTS=OFF`. A stale `build/headless` cache configured with the option ON would keep it ON, contradicting the docs.
**Fix:** Qualify the docs ("the option defaults to OFF"), or (outside this phase's constraint that `check.py` stay unchanged) assert `VS_ENABLE_LIBRETRO:BOOL=OFF` in the headless cache.

### IN-06: Docs content-policy and intro wording are imprecise

**File:** `docs/libretro-core.md:3,80-84`
**Issue:** The content policy says "at most 65,536 bytes with an even length", but `retro_load_game` also rejects size 0 (`src/libretro.c:201`); the nonzero minimum is undocumented. The intro also says the core "wraps the existing deterministic machine through the public C API", but Phase 43 calls no machine functions (the limits section later corrects this).
**Fix:** State "a nonzero even length", and reword the intro to say the wrapper will drive the machine from Phase 44.

### IN-07: Smoke-test coverage gaps and an unused include

**File:** `tests/libretro_smoke.c:181-214,287`
**Issue:** The admission tests reject 65,537 bytes but never prove the 65,536-byte boundary is accepted; the descriptor test checks only `g_input_descriptor_count >= 13`, not port/device/id contents; `<stdlib.h>` (line 7) is unused.
**Fix:** Add a 65,536-byte accept case, assert at least one descriptor's `port == 0`, `device == RETRO_DEVICE_JOYPAD` and a known `id`, and drop the unused include.

### IN-08: `has_vsimg_suffix(NULL)` returning true is intentional but undocumented

**File:** `src/libretro.c:168-193`
**Issue:** Returning `true` for a NULL path is required by the `need_fullpath=false` contract (the frontend may pass `path == NULL`), but it reads like an inverted check.
**Fix:** Add a one-line comment: "NULL path is allowed when need_fullpath is false; the data/size are authoritative."

---

_Reviewed: 2026-12-10T19:45:00Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
