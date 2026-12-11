---
phase: 44-content-and-video
reviewed: 2026-12-11T02:51:56Z
depth: standard
files_reviewed: 5
files_reviewed_list:
  - CMakeLists.txt
  - docs/libretro-core.md
  - src/libretro.c
  - tests/fixtures/audio-four-cell-game/DEMO-VSIMG-PROVENANCE.md
  - tests/libretro_smoke.c
findings:
  critical: 0
  warning: 4
  info: 8
  total: 12
  necessity: 2
status: issues_found
---

# Phase 44: Code Review Report

**Reviewed:** 2026-12-11T02:51:56Z
**Depth:** standard
**Files Reviewed:** 5
**Status:** issues_found

## Summary

Phase 44 wires the authored `.vsimg` demo through a profile-5 instance in the
libretro wrapper: load/retain, a 269,312-tick chunked advance with per-chunk
FIFO drain, RGB555_BE-to-RGB565 conversion, one callback per run with
duplication, reset reload and sticky guest-fault handling. I read all five
submitted text files and cross-checked them against the public API
(`include/virtuasaturn/core.h`) and the machine implementation (`src/core.c`,
`src/scsp.c`). The committed binary `demo.vsimg` was excluded as binary; its
provenance record, size and SHA-256 (`0fad450b…`) were verified against
`tests/fixtures/audio-four-cell-game/manifest.json` and the CMake gate.

No crash, memory-safety, injection or authentication defect was found. The
conversion arithmetic, bounded memcpys, FIFO sizing (256 capacity, 8
frames/chunk), tick chunking and double-destroy/double-unload paths all hold.
The substantive problems are an integrity gate that does not run on incremental
builds, a user-facing `.info` description that now lies about the core, a
documentation claim that overstates pacing, and a test regression that no
longer verifies the Phase 44 audio discard. Eight lower-severity quality and
test-evidence items follow.

## Warnings

### WR-01: Installed `.info` description still advertises the Phase 43 black-frame skeleton

**File:** `virtuasaturn_libretro.info:27`
**Issue:** The description shipped and displayed by RetroArch reads
`"VirtuaSaturn direct-load profile (Phase 43 skeleton). Validates authored
.vsimg WorkRAM-H images and presents a black frame; machine execution lands in
Phase 44."` Phase 44 now runs the machine and presents guest-driven frames
(`src/libretro.c:364-388`, `docs/libretro-core.md:8-14`). The file was not part
of this phase's diff, but the phase's behavior change makes the installed
metadata false, which violates the project rule on honest capability
declarations. It is also the only remaining stale "black frame" claim outside
`.planning/`.
**Fix:** Update the description in this phase, e.g.:
```ini
description = "VirtuaSaturn direct-load profile. Loads an authored .vsimg WorkRAM-H image into a profile-5 machine, runs it and presents its 320x224 frames. Input and audio submission are not yet wired. No retail discs, BIOS or firmware."
```

### WR-02: Demo digest gate is configure-time only and is not a configure dependency

**File:** `CMakeLists.txt:1063-1072`
**Issue:** The SHA-256 pin is checked with `file(SHA256 ...)` during configure.
The demo file is not registered with `CMAKE_CONFIGURE_DEPENDS`, so editing
`demo.vsimg` in an existing build tree does not trigger a reconfigure and the
gate never runs. The smoke test then loads the edited bytes and compares them
against a reference instance loaded from the same edited bytes, so a
same-size content change passes the test. The claim in the provenance that a
changed binary must be "a deliberate, re-recorded change, not an accidental
drift" is therefore not enforced for incremental builds. The pinned Docker
build configures fresh and is unaffected.
**Fix:** Add the demo as a configure dependency (the project already uses this
pattern for `src/sh2_decode.c`):
```cmake
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${VS_LIBRETRO_DEMO}")
```
Optionally also re-verify the digest inside `libretro_smoke` so a stale build
tree cannot bypass the gate.

### WR-03: "Advances exactly 269,312 ticks" is unconditional in the docs and code comment

**File:** `docs/libretro-core.md:8-11, 96-99` (also `src/libretro.c:143-144`)
**Issue:** The docs state each `retro_run` advances exactly 269,312 ticks, but
`advance_frame` returns early on `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` when
`result.consumed_ticks == 0` and silently drops the remainder
(`src/libretro.c:173-188`). The machine reports that stop for a sleeping guest
once no SCSP slot is playing (`src/core.c:2432-2449, 2519-2520, 2594-2596`).
The committed demo keeps a normal-loop slot busy, so it does not hit this path,
but the content policy admits any even image up to 64 KiB, and a valid image
that sleeps with no playing audio advances fewer than 269,312 ticks while the
frontend's clock still advances one frame. The docs mention the guest-fault
early stop but not this one.
**Fix:** Qualify the claim, e.g. "Each `retro_run` advances up to 269,312
synthetic ticks; a guest that waits for an interrupt with no playing audio slot
stops the advance early and the remainder is not carried." If the exact-quantum
claim is required, handle `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` explicitly
and document the halted-machine behavior.

### WR-04: Smoke test no longer asserts that Phase 44 discards audio

**File:** `tests/libretro_smoke.c:64-65, 151-163, 456-463`
**Issue:** `g_audio_samples` and `g_audio_batch_calls` are still declared,
incremented by the callbacks, and reset by `reset_run_counters`, but no test
reads them. The Phase 43 smoke test asserted both were zero after a run; that
assertion was dropped. The Phase 44 behavior "drain and discard until Phase 45"
is therefore not verified: a wrapper that submitted audio through
`retro_audio_sample_batch` would pass every current assertion. The dead
counters also signal an accidental omission.
**Fix:** Add the discard assertion after a run (before Phase 45 changes the
expectation):
```c
CHECK(g_audio_samples == 0U);
CHECK(g_audio_batch_calls == 0U);
```

## Info

### IN-01: `g_loaded` is write-only dead state

**File:** `src/libretro.c:38, 98, 343`
**Issue:** `g_loaded` is set to 1 on a successful load and cleared by
`destroy_content`, but nothing ever reads it; `retro_run` and `retro_reset` gate
on `g_instance`/`g_image_size` instead. It is a stale invariant marker that can
drift from the real state.
**Fix:** Remove `g_loaded`, or make the run/reset gates read it instead of the
implied instance state.

### IN-02: `g_last_video_data` is write-only dead state in the smoke test

**File:** `tests/libretro_smoke.c:62, 143`
**Issue:** The callback stores the presented pointer but no assertion reads it;
the black-frame checks now use `g_video_snapshot`. This is a leftover from the
Phase 43 test.
**Fix:** Remove `g_last_video_data`, or assert the pointer is non-NULL.

### IN-03: NULL path silently bypasses the documented `.vsimg` extension policy

**File:** `src/libretro.c:286-288`
**Issue:** `has_vsimg_suffix` returns `true` for a NULL path, so a frontend that
omits `game->path` can load content regardless of extension. This is probably
intentional (libretro allows a NULL path when `need_fullpath=false`), but it is
undocumented, untested and contradicts the docs' "only `.vsimg` content is
supported" without qualification.
**Fix:** Document the intentional NULL-path behavior in the function comment
and content policy, and add a smoke-test case (`game.path = NULL` with valid
data), or return `false` if the extension must always be enforced.

### IN-04: Guest-fault message ignores `fault_pc_valid`

**File:** `src/libretro.c:175-177`
**Issue:** The message always prints `pc=%08x` from `result.fault_pc` even when
`result.fault_pc_valid == 0`, so a fault without a valid PC reports
`pc=00000000`, indistinguishable from a genuine PC of zero.
**Fix:** Branch on `result.fault_pc_valid` and print `pc=unknown` (or omit the
field) when it is zero.

### IN-05: Impossible-state guard — `VS_NOT_READY` retry in `advance_frame`

**File:** `src/libretro.c:155-160`
**Category:** necessity
**Issue:** The retry cannot fire under the current invariants. The FIFO holds
256 frames (`include/virtuasaturn/core.h:43`), a 4,096-tick advance produces at
most 8 frames (`core.h:42,45-46`), every chunk size is a multiple of 512
(269,312 = 526 × 512; 4,096 = 8 × 512; 3,072 = 6 × 512), and the wrapper drains
after every chunk (`src/libretro.c:170`), so pending is always 0 at each
advance and 0 + 8 ≤ 256. `vs_instance_advance` therefore never returns
`VS_NOT_READY` here. The plan explicitly asked for the retry, so keeping it as
a contract guard is defensible; it is not a correctness defect.
**Fix:** Keep it but annotate the invariant, or remove it and rely on the
per-chunk drain invariant. Removal is a scope decision.

### IN-06: Impossible-state guard — video-copy failure reporting branch

**File:** `src/libretro.c:377-383`
**Category:** necessity
**Issue:** For the profile-5 instance with `sizeof g_rgb555` exactly equal to
`VIDEO_FRAME_CAPACITY`, `vs_instance_copy_video_frame` can return only `VS_OK`
or `VS_NOT_READY`: profile 5 sets `video_frame_availability` only to
`VIDEO_FRAME_NONE` or `VIDEO_FRAME_AVAILABLE` (`src/core.c:538, 1802`), never
`VIDEO_FRAME_UNSUPPORTED`; the capacity is exact; and the buffers are disjoint.
The `copy_status != VS_NOT_READY && !g_copy_reported` branch, and the
`g_copy_reported` state it drives, are unreachable.
**Fix:** Keep as a defensive guard with a comment citing the profile-5 status
set, or remove `g_copy_reported` and the branch. Removal is a scope decision.

### IN-07: Pacing and per-chunk drain are proven on the reference mirror, not the loaded core

**File:** `tests/libretro_smoke.c:616-636` (also `:434-454`)
**Issue:** The 66-call / 269,312-tick assertion measures
`reference_advance_frame` on a separate instance linked into the test binary;
the core's internal advance calls are not observable. A core that drained once
per run instead of once per chunk would still pass: it would hit `VS_NOT_READY`
at chunk 33, take the retry path, drain, and complete with matching video.
Likewise, a different chunking that stayed within the 4,096 cap could pass the
frame comparison. The comment "Pacing proof" therefore overstates what the test
observes.
**Fix:** Reword the comment to say the reference mirror's pacing is measured,
or add a test-only advance/drain counter (compiled only for the smoke build) if
the core's exact 65+1 chunking and per-chunk drain must be proven.

### IN-08: Reference advance model diverges from the wrapper on `WAITING_FOR_INTERRUPT`

**File:** `tests/libretro_smoke.c:358-360` (wrapper: `src/libretro.c:173-189`)
**Issue:** The reference breaks the loop on any stop reason other than
`VS_ADVANCE_STOP_BUDGET_EXHAUSTED`; the wrapper returns on guest fault and
no-image but continues after `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` when
`consumed_ticks > 0`. The two models therefore desynchronize if the demo ever
waits mid-chunk, and the "lockstep mirror" comment is not exactly true. The
committed demo's normal-loop audio keeps this unreachable today.
**Fix:** Mirror the wrapper's stop handling exactly (continue on a waiting stop
with non-zero consumption, return only on fault/no-image/zero consumption), so
the oracle cannot silently diverge if the demo or machine behavior changes.

---

_Reviewed: 2026-12-11T02:51:56Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
