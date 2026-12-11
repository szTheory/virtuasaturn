---
phase: 44-content-and-video
reviewed: 2026-12-11T03:02:24Z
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
  warning: 0
  info: 9
  total: 9
  necessity: 2
status: issues_found
---

# Phase 44: Code Review Report

**Reviewed:** 2026-12-11T03:02:24Z
**Depth:** standard
**Files Reviewed:** 5
**Status:** issues_found

## Summary

Iteration-2 re-review of Phase 44 after the fix pass (`d631ba7..4c9ae3e`).
I re-read all five submitted files, the installed `virtuasaturn_libretro.info`,
the public API (`include/virtuasaturn/core.h`), and the machine paths the
wrapper depends on (`src/core.c`, `src/scsp.c`). I also cross-checked the demo
digest and provenance against `tests/fixtures/audio-four-cell-game/manifest.json`,
ran `clang -std=c11 -fsyntax-only -Wall -Wextra` on both C files (clean), and
verified the docs' Docker/install/artifact-verifier claims against
`Dockerfile.libretro`, the CMake install rules and
`scripts/verify_libretro_artifact.sh`. The Docker smoke run recorded by the fix
report was not re-executed here; this review's evidence is static plus the
syntax-only compile.

**All four prior warnings are fixed and correct:**

- **WR-01** — `.info` line 27 now describes Phase 44 honestly: profile-5
  authored `.vsimg` content, guest-driven 320x224 frames, input/audio not wired,
  no retail disc/BIOS/firmware. No stale Phase 43 capability claim remains
  outside `.planning/` and two historical comments.
- **WR-02** — `CMakeLists.txt:1065-1068` registers the demo with
  `CMAKE_CONFIGURE_DEPENDS`; the `file(SHA256 ...)` pin at 1071-1076 is
  unchanged, so the gate is not weakened. The actual file is 9,024 bytes with
  SHA-256 `0fad450b…fa42`, matching the pin and the manifest. No target writes
  the source `demo.vsimg`, so the dependency cannot cause a reconfigure loop.
- **WR-03** — the doc summary, content notes and honest-limits list
  (`docs/libretro-core.md:9-16, 98-105, 142-144`) and the wrapper comments
  (`src/libretro.c:5-8, 27, 144-147`) now say "budget"/"up to" and describe the
  early stop. The condition matches the machine: `terminal_waiting` requires no
  playing SCSP slot (`src/core.c:2432-2449`; `vs_scsp_busy` is exactly
  `state == PLAYING`, `src/scsp.c:247-252`). The demo contains no SLEEP
  instruction and spins, so the claim that it consumes the whole budget every
  run holds.
- **WR-04** — `tests/libretro_smoke.c:612-615` restores
  `CHECK(g_audio_samples == 0U)` and `CHECK(g_audio_batch_calls == 0U)` after the
  first full-budget run. The counters are reset at 606 and incremented by the
  callbacks at 151-163; the wrapper never calls either callback (it only assigns
  them in the setters), so the assertion is meaningful and passes.

No critical or warning finding remains, and the fix pass introduced no new
correctness, security or regression defect. The prior review's eight Info items
are still accurate and are carried forward below with updated line numbers; one
new Info item concerns a residual overgeneralization in the new `.info` text.

## Narrative Findings (AI reviewer)

All findings below are Info severity. The prior eight (IN-01..IN-08) are carried
forward from iteration 1 because they remain accurate and were out of the
critical/warning fix scope; IN-09 is newly introduced by the WR-01 fix.

### IN-01: `g_loaded` is write-only dead state

**File:** `src/libretro.c:39, 99, 346`
**Issue:** `g_loaded` is set on a successful load and cleared by
`destroy_content`, but nothing reads it; `retro_run` and `retro_reset` gate on
`g_instance`/`g_image_size` instead. It is a stale invariant marker that can
drift from the real state.
**Fix:** Remove `g_loaded`, or make the run/reset gates read it instead of the
implied instance state.

### IN-02: `g_last_video_data` is write-only dead state in the smoke test

**File:** `tests/libretro_smoke.c:62, 143`
**Issue:** The callback stores the presented pointer but no assertion reads it;
the black-frame checks use `g_video_snapshot`. This is a leftover from the
Phase 43 test.
**Fix:** Remove `g_last_video_data`, or assert the pointer is non-NULL.

### IN-03: NULL path silently bypasses the documented `.vsimg` extension policy

**File:** `src/libretro.c:289-291`
**Issue:** `has_vsimg_suffix` returns `true` for a NULL path, so a frontend that
omits `game->path` can load content regardless of extension. This is probably
intentional (libretro allows a NULL path when `need_fullpath=false`), but it is
undocumented, untested and contradicts the docs' "only `.vsimg` content is
supported" without qualification.
**Fix:** Document the intentional NULL-path behavior in the function comment
and content policy, and add a smoke-test case (`game.path = NULL` with valid
data), or return `false` if the extension must always be enforced.

### IN-04: Guest-fault message ignores `fault_pc_valid`

**File:** `src/libretro.c:178-180`
**Issue:** The message always prints `pc=%08x` from `result.fault_pc` even when
`result.fault_pc_valid == 0`, so a fault without a valid PC reports
`pc=00000000`, indistinguishable from a genuine PC of zero.
**Fix:** Branch on `result.fault_pc_valid` and print `pc=unknown` (or omit the
field) when it is zero.

### IN-05: Impossible-state guard — `VS_NOT_READY` retry in `advance_frame`

**File:** `src/libretro.c:158-163`
**Category:** necessity
**Issue:** The retry cannot fire under the current invariants. The FIFO holds
256 frames (`include/virtuasaturn/core.h:43`), a 4,096-tick advance produces at
most 8 frames (`core.h:42,45-46`), every chunk size is a multiple of 512
(269,312 = 526 x 512; 4,096 = 8 x 512; 3,072 = 6 x 512), and the wrapper drains
after every chunk (`src/libretro.c:173`), so pending is always 0 at each advance
and 0 + 8 <= 256. `vs_instance_advance` therefore never returns `VS_NOT_READY`
here. The plan explicitly asked for the retry, so keeping it as a contract guard
is defensible; it is not a correctness defect.
**Fix:** Keep it but annotate the invariant, or remove it and rely on the
per-chunk drain invariant. Removal is a scope decision.

### IN-06: Impossible-state guard — video-copy failure reporting branch

**File:** `src/libretro.c:380-386`
**Category:** necessity
**Issue:** For the profile-5 instance with `sizeof g_rgb555` exactly equal to
`VIDEO_FRAME_CAPACITY`, `vs_instance_copy_video_frame` can return only `VS_OK`
or `VS_NOT_READY`: profile 5 sets `video_frame_availability` only to
`VIDEO_FRAME_NONE` or `VIDEO_FRAME_AVAILABLE` (`src/core.c:538, 1802`);
`VIDEO_FRAME_UNSUPPORTED` is written only by `publish_vdp2_frame`, which runs
only for profile 3 (`src/core.c:2586-2589`); the capacity is exact; and the
buffers are disjoint. The `copy_status != VS_NOT_READY && !g_copy_reported`
branch, and the `g_copy_reported` state it drives, are unreachable.
**Fix:** Keep as a defensive guard with a comment citing the profile-5 status
set, or remove `g_copy_reported` and the branch. Removal is a scope decision.

### IN-07: Pacing and per-chunk drain are proven on the reference mirror, not the loaded core

**File:** `tests/libretro_smoke.c:620-640` (also `:434-454`)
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

**File:** `tests/libretro_smoke.c:358-360` (wrapper: `src/libretro.c:176-191`)
**Issue:** The reference breaks the loop on any stop reason other than
`VS_ADVANCE_STOP_BUDGET_EXHAUSTED`; the wrapper returns on guest fault and
no-image but continues after `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT` when
`consumed_ticks > 0`. The two models therefore desynchronize if the demo ever
waits mid-chunk, and the "lockstep mirror" comment is not exactly true. The
committed demo's spin loop (no SLEEP) keeps this unreachable today.
**Fix:** Mirror the wrapper's stop handling exactly (continue on a waiting stop
with non-zero consumption, return only on fault/no-image/zero consumption), so
the oracle cannot silently diverge if the demo or machine behavior changes.

### IN-09: `.info` "first frame is black" is demo-specific, not a core property

**File:** `virtuasaturn_libretro.info:27`
**Issue:** The new description ends the sentence "presents its 320x224
guest-driven frames; the first frame is black." The bundled demo does present a
black first frame (proven at `tests/libretro_smoke.c:605-619`), but the wrapper
presents the first completed composition whenever one exists, and the content
policy admits any even `.vsimg` up to 64 KiB. A guest that triggers composition
early and draws a background or sprite can complete one inside the first
269,312-tick run: composition advances one pixel per synthetic tick
(`src/core.c:1731, 1798-1802`) against a 71,680-pixel transaction
(`include/virtuasaturn/core.h:38`), well under the budget, and admission accepts
a TV-off register state (`src/core.c:1474`), so a small image can reach the
trigger quickly. Such an image would present a non-black first frame, so the
clause overstates the core's behavior for non-demo content.
**Fix:** Scope the clause to the bundled demo (e.g., "the bundled demo's first
frame is black") or drop it; the existing docs wording "before the first
composition the frame is black" (`docs/libretro-core.md:110-112`) is the
accurate general statement.

---

_Reviewed: 2026-12-11T03:02:24Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
