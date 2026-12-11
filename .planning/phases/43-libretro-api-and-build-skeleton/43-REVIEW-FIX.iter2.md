---
phase: 43-libretro-api-and-build-skeleton
fixed_at: 2026-12-11T00:56:19Z
review_path: /Users/example/projects/virtuasaturn/.planning/phases/43-libretro-api-and-build-skeleton/43-REVIEW.md
iteration: 1
findings_in_scope: 7
fixed: 7
skipped: 0
status: all_fixed
---

# Phase 43: Code Review Fix Report

**Fixed at:** 2026-12-11T00:56:19Z
**Source review:** `/Users/example/projects/virtuasaturn/.planning/phases/43-libretro-api-and-build-skeleton/43-REVIEW.md`
**Iteration:** 1

**Summary:**
- Findings in scope (`critical_warning`): 7
- Fixed: 7
- Skipped: 0

The eight Info findings (IN-01 through IN-08) were out of scope for
`critical_warning` and remain unfixed in REVIEW.md.

## Fixed Issues

### CR-01: `.dockerignore` omitted the documented `build-libretro/` tree

**Files modified:** `.dockerignore`, `Dockerfile.libretro`
**Commit:** 4d30f16
**Applied fix:** Replaced the `build/` ignore with `build*/`, covering
`build/`, `build-libretro/` and `build-repro/`, with a comment explaining why.
As belt-and-braces, both in-image configure steps now pass `cmake --fresh`
(bookworm ships CMake 3.25, above the 3.24 requirement) so a stale host cache
could not break the configure even if it slipped into the context.

### WR-01: Manual install put the `.info` in the `cores/` directory

**Files modified:** `docs/libretro-core.md`
**Commit:** e3ccaa5
**Applied fix:** Added `INFO_DIR` and installed the `.info` into the Core Info
directory (`.../retroarch/info`), matching the sentence above the example.
Also documented the native Linux pair (`~/.config/retroarch/cores/` and
`~/.config/retroarch/info/`).

### WR-02: Docker smoke step could pass without running the smoke test

**Files modified:** `Dockerfile.libretro`
**Commit:** 2dbf2ca
**Applied fix:** Added `--no-tests=error` to the `ctest` invocation so an
unregistered or filtered-out `libretro_smoke` now fails the build instead of
printing `No tests were found!!!` and exiting 0.

### WR-03: macOS build skipped the version script and exported `vs_*` symbols

**Files modified:** `CMakeLists.txt`
**Commit:** 10d20e0
**Applied fix:** Restricted `VS_ENABLE_LIBRETRO` to `CMAKE_SYSTEM_NAME STREQUAL
"Linux"` with a clear `FATAL_ERROR`, and applied the linker version script
unconditionally inside that Linux-only block. A macOS configure with the
option on now fails instead of producing a dylib that leaks the static
archive's default-visibility `vs_*` symbols.

### WR-04: `SET_PIXEL_FORMAT` result was ignored

**Files modified:** `src/libretro.c`
**Commit:** b2fdbc0
**Status:** fixed: requires human verification (logic change)
**Applied fix:** `negotiate_environment()` now returns `bool` and reports the
`RETRO_ENVIRONMENT_SET_PIXEL_FORMAT` result. `retro_load_game` refuses the
load with a message when the frontend rejects RGB565, instead of presenting
RGB565 bytes the frontend would interpret as 0RGB1555. The environment call
was moved before the image copy so a rejected load leaves no loaded state. A
NULL environment callback still returns true (no frontend to negotiate with).

### WR-05: `.info` description overstated Phase 43 capability

**Files modified:** `virtuasaturn_libretro.info`
**Commit:** 3a4b3bc
**Applied fix:** The description now identifies the Phase 43 skeleton, says it
validates `.vsimg` and presents a black frame, and states that machine
execution lands in Phase 44.

### WR-06: Docker apt packages were unpinned

**Files modified:** `Dockerfile.libretro`, `docs/libretro-core.md`,
`third_party/libretro/README.md`
**Commit:** 249ec9f
**Applied fix:** Documented in the Dockerfile, the build docs and the
provenance README that the base image is digest-pinned but the apt packages
resolve from the live bookworm repositories. Cross-time reproducibility is
not guaranteed; the two-build `cmp` proves reproducibility within a single
image build only. Package versions were not pinned (that would require
resolving and freezing bookworm versions, which risks stale pins).

## Skipped Issues

None.

## Verification

All gates ran in the **main checkout** (`workflow.use_worktrees` is `false`),
not an isolated worktree.

- **macOS headless gate:** `./scripts/check.sh --headless` — pass
  (non-canonical record; `ctest` 34.9 s). Run after the `CMakeLists.txt`
  change.
- **CMake configure checks:** default configure (libretro OFF) succeeded;
  libretro ON on macOS failed with the intended
  `VS_ENABLE_LIBRETRO requires a Linux host` error.
- **C syntax check:** `clang -std=c17 -Wall -Wextra -Wpedantic -Werror
  -fsyntax-only` on `src/libretro.c` — pass.
- **Pinned Docker build:** ran the documented
  `docker buildx build --platform linux/amd64 ... -f Dockerfile.libretro`
  command. It passed end-to-end: `libretro_smoke` Test #68 ran and passed,
  `reproducible build: PASS`, `artifact: PASS`, `install layout: PASS`.

---

_Fixed: 2026-12-11T00:56:19Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
