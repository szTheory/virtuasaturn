---
phase: 45-input-and-audio
reviewed: 2026-12-11T05:21:10Z
depth: standard
files_reviewed: 8
files_reviewed_list:
  - src/libretro.c
  - tests/libretro_smoke.c
  - CMakeLists.txt
  - Dockerfile.libretro
  - docs/libretro-core.md
  - virtuasaturn_libretro.info
  - tests/libretro_determinism_scan.py
  - tests/fixtures/audio-four-cell-game/REFERENCE-WAV-PROVENANCE.md
findings:
  critical: 0
  warning: 3
  info: 6
  total: 9
  necessity: 0
status: issues_found
---

# Phase 45: Code Review Report

**Reviewed:** 2026-12-11T05:21:10Z
**Depth:** standard
**Files Reviewed:** 8
**Status:** issues_found

## Summary

The Phase 45 wiring is sound: the 13-entry Saturn-to-RetroPad map is duplicated
correctly in the wrapper and the independent smoke table; one poll and 13
queries per healthy run; the event is scheduled at the machine's synthetic
`total_ticks` before the advance and only when that tick advanced; the FIFO is
drained after every chunk into a bounded 526-frame run buffer; and the run is
submitted once with batch, then per-sample, then discard fallback. Bookkeeping
is reset on load, reset, unload and destroy, and the reset/early-stop/fault
paths are exercised. I found no memory-safety defect, no unbounded read of the
untrusted `.vsimg`, and no capability over-claim: the runtime refusals match the
`.info` and docs. I independently regenerated the committed
`reference-16-frame.wav` from the current tree with the provenance recipe and
got the pinned SHA-256 (`fc8a67f5…`), so the reference is genuine and the CMake
pin is correct.

The findings below are robustness and test-fidelity gaps rather than shipping
bugs. The two WAV/demo digest pins, the audio buffer bound, the input-queue
guard, and the `retro_load_game` admission order all hold up.

## Warnings

### WR-01: Batch audio callback's return value is discarded, silently dropping partially consumed frames

**File:** `src/libretro.c:255-256`
**Issue:** `submit_audio` calls `g_audio_sample_batch(g_audio_run, g_audio_run_frames)` and ignores the returned frame count, then unconditionally sets `g_audio_run_frames = 0`. `retro_audio_sample_batch_t` returns the number of frames the frontend actually processed; a frontend that accepts fewer than offered (e.g. a full or paused audio driver) has the remainder dropped with no diagnostic and no resubmission. The per-sample fallback has no analogous loss.
**Fix:** Capture the return and resubmit the unaccepted remainder (bounded to avoid spinning on a zero return), or explicitly document that a short return drops the remainder. If the one-call-per-run invariant is kept, note the tradeoff in `docs/libretro-core.md` and relax the smoke test's `g_audio_batch_calls == 1` assertion if resubmission is added.

### WR-02: The per-sample audio fallback is only count-checked; its PCM values are never verified

**File:** `tests/libretro_smoke.c:220-225,965-966` (and dead capture at `tests/libretro_smoke.c:110,232-234`)
**Issue:** `check_audio_fallback` runs the wrapper with `retro_audio_sample_batch` set to NULL and asserts only `g_audio_samples == 526`. `audio_sample_callback` discards `left`/`right`, so a channel swap, a wrong offset, or a wrong frame in `submit_audio`'s per-sample loop (`g_audio_run[2U * index]` / `[2U * index + 1U]`) would still pass. The WAV comparison validates only the batch path. `g_audio_capture` is populated by the batch callback but never read anywhere, which suggests an intended value check was dropped.
**Fix:** Accumulate the per-sample values in `audio_sample_callback` and compare them byte-for-byte against the WAV data chunk (or against the batch capture) inside `check_audio_fallback`. Remove `g_audio_capture` if it is truly unused, or wire it into that comparison.

### WR-03: The no-wall-clock scan's token list is narrower than its stated guarantee

**File:** `tests/libretro_determinism_scan.py:24-33`
**Issue:** The module docstring and the CTest comment say the scan rejects "sleep, clock and clock-header use", but `TOKENS` omits `timespec_get(` (the C11 wall-clock facility), `clock(`, `clock_t`, and the `CLOCK_*` names. `"time("` does not match `"timespec_get("`. A future wrapper edit using `timespec_get` would pass the gate while coupling a run to wall-clock time. The current `src/libretro.c` is clean, so this is a guard-completeness defect, not a present violation.
**Fix:** Add the missing clock tokens and a self-test case for at least `timespec_get(`, or narrow the docstring/CTest description to the facilities actually scanned.

## Info

### IN-01: Write-only static state in the wrapper and the smoke test

**File:** `src/libretro.c:46,470`; `tests/libretro_smoke.c:76,212`
**Issue:** `g_loaded` is set on load and cleared on destroy but never read; the wrapper keys off `g_instance != NULL`. In the smoke test, `g_last_video_data` is assigned in `video_refresh_callback` and never read. Both are dead state that invites a future maintainer to trust a value nothing enforces.
**Fix:** Remove `g_loaded` and `g_last_video_data`, or use them where the equivalent live state is currently consulted.

### IN-02: `g_pad_map[].label` is unused and the descriptor table is a second source of the mapping

**File:** `src/libretro.c:87-107`
**Issue:** The `label` member of `g_pad_map` is never read; the labels live only in `g_input_descriptors`. The comment calls `g_pad_map` the "one source of truth for the id/bit/label triples", but the labels and ids are duplicated in the descriptor table, so an edit to one table can drift from the other. The smoke test catches descriptor drift against its own independent table only when the smoke test runs.
**Fix:** Drop the unused `label` member, or build `g_input_descriptors` from `g_pad_map` at runtime (or with a compile-time count assert) so the mapping has one source.

### IN-03: No static assertion ties the 526-frame run buffer to the machine's tick/frame cadence

**File:** `src/libretro.c:31-35`; `tests/libretro_smoke.c:17-19`
**Issue:** `VS_LIBRETRO_AUDIO_FRAMES` (526) is derived from `VS_LIBRETRO_TICKS_PER_FRAME / VS_AUDIO_TICKS_PER_FRAME`, but nothing asserts that relation. The smoke test's `_Static_assert` only checks the `65 * 4096 + 3072` decomposition. If either core constant changes, the wrapper silently under-submits or drops frames at the overflow guard rather than failing to build.
**Fix:** Add `_Static_assert(VS_LIBRETRO_TICKS_PER_FRAME / VS_AUDIO_TICKS_PER_FRAME == VS_LIBRETRO_AUDIO_FRAMES, "audio frame quantum");` in `src/libretro.c` (and the matching check in the smoke test).

### IN-04: The "Never read result after NOT_READY" comment is misleading

**File:** `src/libretro.c:288-290`
**Issue:** The comment says "Never read result after NOT_READY", but the code does read `result` after a NOT_READY retry (correctly, because the retry overwrites it). What the code actually guarantees is that the result of a *failed* NOT_READY call is never read.
**Fix:** Reword to "A NOT_READY call's result is never read; only the retry's result is used."

### IN-05: Machine advance refusals end the run silently, unlike the other error paths

**File:** `src/libretro.c:285-287`
**Issue:** `if (status != VS_OK) return;` abandons the run with no `send_message`, whereas the input-schedule, video-copy, guest-fault and audio-overflow paths all report once. The documented `vs_instance_advance` refusals are unreachable with the wrapper's current inputs (chunk <= 4096, live instance), but if one ever occurred the frontend would see a frozen core with no diagnostic.
**Fix:** Add a report-once flag/message for `status != VS_OK`, mirroring the other failure paths.

### IN-06: The WAV byte comparison assumes a little-endian host while the build guard only checks "Linux"

**File:** `CMakeLists.txt:70-72`; `tests/libretro_smoke.c:1352`
**Issue:** The core target refuses non-Linux hosts but not non-x86_64 ones, and `check_wav`/the PCM comparison compares the machine's native-endian S16 samples to a little-endian WAV byte-for-byte. On a big-endian Linux host the core would configure and the smoke test would fail (the docs and `verify_libretro_artifact.sh` only promise x86_64; the Docker build pins amd64, so CI is unaffected). This is a portability/documentation inconsistency, not a defect on the supported target.
**Fix:** Add a `CMAKE_SYSTEM_PROCESSOR` guard alongside the Linux check (or a configure-time endianness check) and state the little-endian requirement in the docs.

---

_Reviewed: 2026-12-11T05:21:10Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
