---
phase: 45-input-and-audio
fixed_at: 2026-12-11T05:28:14Z
review_path: /Users/example/projects/virtuasaturn/.planning/phases/45-input-and-audio/45-REVIEW.md
iteration: 1
findings_in_scope: 3
fixed: 3
skipped: 0
status: all_fixed
---

# Phase 45: Code Review Fix Report

**Fixed at:** 2026-12-11T05:28:14Z
**Source review:** `.planning/phases/45-input-and-audio/45-REVIEW.md`
**Iteration:** 1

**Summary:**
- Findings in scope: 3 (WR-01, WR-02, WR-03; the 6 Info findings are out of scope)
- Fixed: 3
- Skipped: 0

## Fixed Issues

### WR-01: Batch audio callback's return value is discarded, silently dropping partially consumed frames

**Files modified:** `src/libretro.c`, `docs/libretro-core.md`, `tests/libretro_smoke.c`
**Commits:** `9a9c93a`, `59b908b`
**Applied fix:** `submit_audio` now captures `retro_audio_sample_batch`'s
accepted-frame return and resubmits the unaccepted tail from the 526-frame run
buffer, bounded to `VS_LIBRETRO_AUDIO_SUBMIT_ATTEMPTS` (4) calls per run, with a
zero-accept stall break. The buffer is never extended past 526 frames; any
remainder still unaccepted after the bounded attempts is dropped (documented in
the source comment, `docs/libretro-core.md`, and here). `docs/libretro-core.md`
and the file header were updated from "submitted once" to the resubmission
behavior. The smoke test gained `check_audio_short_accept`, which simulates a
frontend accepting 200 frames per call and asserts three calls (200 + 200 + 126)
deliver all 526 frames in order and byte-identically to the WAV data chunk's
first run; the batch callback now returns its accepted count and accumulates only
accepted bytes.

### WR-02: The per-sample audio fallback is only count-checked; its PCM values are never verified

**File modified:** `tests/libretro_smoke.c`
**Commit:** `af1cbea`
**Applied fix:** `audio_sample_callback` now accumulates the delivered L/R
samples into the bounded `g_audio_capture` buffer (`g_audio_sample_frames`
counts them), and `check_audio_fallback` poisons that buffer, requires exactly
526 captured frames, and compares them byte-for-byte against the WAV data
chunk's first 526 frames inside the batch-NULL control. A channel swap, a wrong
offset, or a wrong frame now fails. This also wires in the previously dead
`g_audio_capture` batch buffer.

### WR-03: The no-wall-clock scan's token list is narrower than its stated guarantee

**Files modified:** `tests/libretro_determinism_scan.py`, `CMakeLists.txt`
**Commit:** `942b56e`
**Applied fix:** `TOKENS` now includes `timespec_get(`, `clock(`, `clock_t`
and `CLOCK_`, so the scan matches its stated guarantee. The self-test gained
cases for `timespec_get(` and `CLOCK_`, and the module docstring and the CTest
comment were updated to name the C11 wall-clock facility. The current
`src/libretro.c` still scans clean.

## Skipped Issues

None.

## Verification

- Per-fix Tier 1 re-read and Tier 2 syntax checks passed: `cc -fsyntax-only`
  on `src/libretro.c` and `tests/libretro_smoke.c`, `ast.parse` on the scan, and
  the scan's own self-test plus the clean-source scan.
- The pinned Docker build (`docker buildx build --platform linux/amd64
  --build-arg SOURCE_DATE_EPOCH=$(git log -1 --format=%ct) -f Dockerfile.libretro
  -t virtuasaturn-libretro:45-reviewfix .`) exited 0 and reported:
  `libretro_smoke: PASS` (including the new short-accept and per-sample value
  checks), `libretro_determinism_scan: PASS`, `reproducible build: PASS`,
  `artifact: PASS`, and `install layout: PASS`.
- Verification ran in the pinned Docker build; `workflow.use_worktrees` is
  `false`, so fixes were edited and committed in the main checkout directly.

---

_Fixed: 2026-12-11T05:28:14Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
