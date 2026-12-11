---
phase: 44-content-and-video
fixed_at: 2026-12-11T02:56:23Z
review_path: /Users/example/projects/virtuasaturn/.planning/phases/44-content-and-video/44-REVIEW.md
iteration: 1
findings_in_scope: 4
fixed: 4
skipped: 0
status: all_fixed
---

# Phase 44: Code Review Fix Report

**Fixed at:** 2026-12-11T02:56:23Z
**Source review:** `.planning/phases/44-content-and-video/44-REVIEW.md`
**Iteration:** 1

**Summary:**
- Findings in scope: 4 (WR-01 through WR-04; the 8 Info findings are out of scope for `critical_warning`)
- Fixed: 4
- Skipped: 0

## Fixed Issues

### WR-01: Installed `.info` description still advertised the Phase 43 black-frame skeleton

**Files modified:** `virtuasaturn_libretro.info`
**Commit:** `d631ba7`
**Applied fix:** Replaced the stale "Phase 43 skeleton ... presents a black frame" description with a Phase 44 description: loads an authored `.vsimg` into a profile-5 machine, runs it, and presents 320x224 guest-driven frames (first frame black); input and audio submission not yet wired; no retail discs, BIOS or firmware.

### WR-02: Demo digest gate was configure-time only and not a configure dependency

**Files modified:** `CMakeLists.txt`
**Commit:** `e3e4c37`
**Applied fix:** Registered the committed demo with `CMAKE_CONFIGURE_DEPENDS` immediately after `VS_LIBRETRO_DEMO` is set, so editing `demo.vsimg` in an existing build tree triggers a reconfigure and re-runs the existing `file(SHA256 ...)` pin. The configure-time digest check itself is unchanged (not weakened).

### WR-03: "Advances exactly 269,312 ticks" was unconditional in docs and comments

**Files modified:** `docs/libretro-core.md`, `src/libretro.c`
**Commit:** `609ab06`
**Applied fix:** Reworded the pacing claim in the doc summary, the "Content and video" section, and the honest-limits list to describe 269,312 ticks as the per-run budget, note that the authored demo consumes the full budget, and state that an admitted image which waits for an interrupt with no playing audio slot stops early with the remainder not carried while the frontend clock still advances one frame. Updated the wrapper's file-header, macro, and `advance_frame` comments to match.

### WR-04: Smoke test no longer asserted that Phase 44 discards audio

**Files modified:** `tests/libretro_smoke.c`
**Commit:** `4c9ae3e`
**Applied fix:** Added `CHECK(g_audio_samples == 0U)` and `CHECK(g_audio_batch_calls == 0U)` after the first healthy full-budget run, restoring the drain-and-discard assertion so a wrapper that submitted audio through either callback would fail.

## Verification

- **C syntax:** `clang -std=c11 -fsyntax-only -Wall -Wextra` on `src/libretro.c` and `tests/libretro_smoke.c` (main checkout, macOS host) — both clean.
- **Docker smoke (authoritative for the libretro core):** `docker buildx build --platform linux/amd64 -f Dockerfile.libretro` from the main checkout succeeded end to end: configure (validates the new `CMAKE_CONFIGURE_DEPENDS` line), build, `ctest -R '^libretro_smoke$'`, reproducible-build `cmp`, `verify_libretro_artifact.sh`, and install layout all passed. The smoke test was also re-run directly inside the built image (`ctest --test-dir build-libretro -R '^libretro_smoke$'`): **1/1 passed**, which exercises the restored WR-04 audio assertions.
- **Isolation note:** `workflow.use_worktrees` is `false` in `.planning/config.json`, so all edits and commits were made in the main checkout (no worktree). The Docker build also ran from the main checkout; its evidence is reproducible from this tree.

---

_Fixed: 2026-12-11T02:56:23Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
