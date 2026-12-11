---
phase: 45-input-and-audio
reviewed: 2026-12-11T05:34:51Z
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
  warning: 0
  info: 6
  total: 6
  necessity: 0
status: issues_found
---

# Phase 45: Code Review Report

**Reviewed:** 2026-12-11T05:34:51Z
**Depth:** standard
**Files Reviewed:** 8
**Status:** issues_found

## Summary

Iteration-2 re-review of the Phase 45 input and audio work after the fix pass
(commits `9a9c93a`..`942b56e`). All three prior warnings are verified fixed and
correct, and I found no regression from the fixes:

- **WR-01 fixed.** `submit_audio` (`src/libretro.c:266-293`) now captures the
  `retro_audio_sample_batch` accepted-frame return and resubmits the unaccepted
  tail via `&g_audio_run[offset * 2U]`, bounded to
  `VS_LIBRETRO_AUDIO_SUBMIT_ATTEMPTS` (4) calls with a zero-accept stall break.
  The tail pointer, offset arithmetic (`offset < g_audio_run_frames` before each
  call), and the 526-frame bound are correct; the remainder is documented as
  dropped in the source comment and `docs/libretro-core.md`. The new
  `check_audio_short_accept` (`tests/libretro_smoke.c:1021-1053`) simulates a
  200-frame accept limit and asserts exactly three calls (200 + 200 + 126), 526
  accepted frames, no overflow, and a byte-for-byte match with the WAV data
  chunk's first run. The normal path still returns `accepted == frames`, so the
  existing `g_audio_batch_calls == 1` invariants elsewhere hold.
- **WR-02 fixed.** `audio_sample_callback`
  (`tests/libretro_smoke.c:229-237`) now accumulates delivered L/R into the
  bounded `g_audio_capture` and `check_audio_fallback`
  (`tests/libretro_smoke.c:983-993`) poisons the buffer, requires exactly 526
  captured frames, and compares 2,104 bytes against the WAV's first run, so a
  channel swap, wrong offset or wrong frame fails. The batch-NULL control really
  exercises the per-sample path, and the poison memset prevents a stale batch
  copy from masking a missing write.
- **WR-03 fixed.** `TOKENS` (`tests/libretro_determinism_scan.py:25-38`) now
  includes `timespec_get(`, `clock(`, `clock_t` and `CLOCK_`, with self-test
  cases for `timespec_get(` and `CLOCK_`. I ran the scan: `--self-test` PASS and
  `--source src/libretro.c` PASS. The docstring and CTest comment now match the
  token set.

Verification performed: re-read all eight scoped files;
`cc -std=c11 -Wall -Wextra -Werror -fsyntax-only` is clean for
`src/libretro.c` and `tests/libretro_smoke.c`; re-checked the committed
`demo.vsimg` (`0fad450b…`) and `reference-16-frame.wav` (`fc8a67f5…`) digests
against the CMake pins. I did not re-run the pinned Docker build; the fix
report records it passing.

No Critical or Warning findings remain. The six prior Info findings are still
accurate and remain out of fix scope; they are carried forward below (not
re-reported as new). No necessity findings were identified.

## Narrative Findings (AI reviewer)

### IN-01: Write-only static state in the wrapper and the smoke test (carried over; still present)

**File:** `src/libretro.c:52,500`; `tests/libretro_smoke.c:76,221,250-252`
**Issue:** `g_loaded` is set on load and cleared on destroy but never read (the
wrapper keys off `g_instance != NULL`). In the smoke test, `g_last_video_data`
is assigned in `video_refresh_callback` and never read. Additionally, the
batch-side `memcpy(g_audio_capture, data, …)` at `tests/libretro_smoke.c:250-252`
is now also unread: the only reader (`check_audio_fallback`'s memcmp at line 993)
runs with `retro_audio_sample_batch` set to NULL, so only the per-sample writer
is consumed. Dead state invites a future maintainer to trust a value nothing
enforces.
**Fix:** Remove `g_loaded`, `g_last_video_data`, and the batch-side
`g_audio_capture` copy, or use each where the equivalent live state is
currently consulted.

### IN-02: `g_pad_map[].label` is unused and the descriptor table is a second source of the mapping (carried over; still present)

**File:** `src/libretro.c:76-113`
**Issue:** The `label` member of `g_pad_map` is never read; labels and ids live
duplicated in `g_input_descriptors`. The comment calls `g_pad_map` the "one
source of truth for the id/bit/label triples", but an edit to one table can
drift from the other. The smoke test's independent `g_test_pad_map` catches
descriptor drift only when the smoke test runs.
**Fix:** Drop the unused `label` member, or build `g_input_descriptors` from
`g_pad_map` at runtime (or with a compile-time count assert) so the mapping has
one source.

### IN-03: No static assertion ties the 526-frame run buffer to the machine's tick/frame cadence (carried over; still present)

**File:** `src/libretro.c:35-36`; `tests/libretro_smoke.c:35`
**Issue:** `VS_LIBRETRO_AUDIO_FRAMES` (526) is derived from
`VS_LIBRETRO_TICKS_PER_FRAME / VS_AUDIO_TICKS_PER_FRAME`, but nothing asserts
that relation. The smoke test's `_Static_assert` only checks the
`65 * 4096 + 3072` decomposition. If either core constant changes, the wrapper
silently under-submits or drops frames at the overflow guard rather than failing
to build.
**Fix:** Add
`_Static_assert(VS_LIBRETRO_TICKS_PER_FRAME / VS_AUDIO_TICKS_PER_FRAME == VS_LIBRETRO_AUDIO_FRAMES, "audio frame quantum");`
in `src/libretro.c` (and the matching check in the smoke test).

### IN-04: The "Never read result after NOT_READY" comment is misleading (carried over; still present)

**File:** `src/libretro.c:318-319`
**Issue:** The comment says "Never read result after NOT_READY", but the code
does read `result` after a NOT_READY retry (correctly, because the retry
overwrites it). What the code guarantees is that the result of a *failed*
NOT_READY call is never read.
**Fix:** Reword to "A NOT_READY call's result is never read; only the retry's
result is used."

### IN-05: Machine advance refusals end the run silently, unlike the other error paths (carried over; still present)

**File:** `src/libretro.c:315-317`
**Issue:** `if (status != VS_OK) return;` abandons the run with no
`send_message`, whereas the input-schedule, video-copy, guest-fault and
audio-overflow paths all report once. The documented `vs_instance_advance`
refusals are unreachable with the wrapper's current inputs, but if one ever
occurred the frontend would see a frozen core with no diagnostic.
**Fix:** Add a report-once flag/message for `status != VS_OK`, mirroring the
other failure paths.

### IN-06: The WAV byte comparison assumes a little-endian host while the build guard only checks "Linux" (carried over; still present)

**File:** `CMakeLists.txt:70-72`; `tests/libretro_smoke.c:993,1417`
**Issue:** The core target refuses non-Linux hosts but not non-x86_64 ones, and
the PCM comparisons compare the machine's native-endian S16 samples to a
little-endian WAV byte-for-byte. On a big-endian Linux host the core would
configure and the smoke test would fail (the docs and
`verify_libretro_artifact.sh` only promise x86_64; the Docker build pins amd64,
so CI is unaffected). This is a portability/documentation inconsistency, not a
defect on the supported target.
**Fix:** Add a `CMAKE_SYSTEM_PROCESSOR` guard alongside the Linux check (or a
configure-time endianness check) and state the little-endian requirement in the
docs.

---

_Reviewed: 2026-12-11T05:34:51Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
