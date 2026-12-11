---
phase: 44-content-and-video
verified: 2026-12-11T03:10:08Z
status: passed
score: 11/11 must-haves verified
covered_files: [".planning/phases/44-content-and-video/44-01-PLAN.md", ".planning/phases/44-content-and-video/44-01-SUMMARY.md", ".planning/phases/44-content-and-video/44-02-PLAN.md", ".planning/phases/44-content-and-video/44-02-SUMMARY.md", "CMakeLists.txt", "docs/libretro-core.md", "src/libretro.c", "tests/fixtures/audio-four-cell-game/DEMO-VSIMG-PROVENANCE.md", "tests/fixtures/audio-four-cell-game/demo.vsimg", "tests/libretro_smoke.c", "virtuasaturn_libretro.info"]
covered_digest: "v4:sha256:3aa3f2b450a6eb52da173315c2fbf3b1e4349b55640ef705435a5f6c4dc13c13"
behavior_unverified: 0
overrides_applied: 0
deferred:
  - truth: "A real RetroArch / Steam Deck frontend loads the packaged core and runs the bundled demo."
    addressed_in: "Phase 46"
    evidence: "Phase 46 success criterion 1: a fresh Deck installs the tarball and runs the bundled demo.vsimg with sound and controls. Both Phase 44 plans explicitly defer this and the roadmap assigns it to Phase 46."
---

# Phase 44: Content and video Verification Report

**Phase Goal:** The core validates and loads a `.vsimg` direct-load image into a profile-5 instance, advances one 269,312-tick video frame in at most 4,096-tick chunks, converts the machine's RGB555 big-endian frame to RGB565 in the wrapper, presents exactly one frame per run, and reloads the stored image on reset.
**Verified:** 2026-12-11T03:10:08Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| #   | Truth   | Status     | Evidence       |
| --- | ------- | ---------- | -------------- |
| 1 | A valid `.vsimg` (at most 64 KiB, even, `.vsimg` suffix) loads into a profile-5 instance, and the committed demo's first completed composition is presented as a 320x224 RGB565 frame at pitch 640. | ✓ VERIFIED | `src/libretro.c:309-351` admits, retains, creates `VS_PROFILE_DIRECT_LOAD_AUDIO` and calls `vs_instance_load_direct` at `VS_DIRECT_LOAD_DEFAULT_ADDRESS` twice. The smoke test reads the 9,024-byte fixture, presents a black run 1, finds the first non-black frame in runs 2-6, and checks 320x224/pitch 640 (`tests/libretro_smoke.c:275-296,605-666`). Re-ran `ctest -R '^libretro_smoke$'` in the existing image: 1/1 Passed. |
| 2 | NULL game, NULL data, size 0, size 65,537, odd size 3, a non-`.vsimg` path, and a frontend that rejects RGB565 are refused with a specific message and no crash or partial state; a 65,536-byte even `.vsimg` is accepted. | ✓ VERIFIED | Refusal branches and messages at `src/libretro.c:309-332`; RGB565 negotiation precedes the copy and instance creation (`:327-332`), so a rejected load leaves no instance or copied image. `tests/libretro_smoke.c:384-428` asserts each refusal's exact message; `:555-573` asserts the RGB565 rejection fails the load and the next run presents one black frame; `:581-587` accepts the 65,536-byte boundary and unloads safely. |
| 3 | Each `retro_run` calls the video callback exactly once — including the black pre-composition run and duplicate-frame runs — at 320x224 RGB565 pitch 640. | ✓ VERIFIED | One `g_video_refresh` call after the conditional advance/copy (`src/libretro.c:367-390`). Every measured run asserts `g_video_frames == 1` and `g_video_shape_errors == 0` (`tests/libretro_smoke.c:608-619,644-665,673-685,696-724,742-763`). |
| 4 | Each `retro_run` advances one 269,312-tick frame in chunks of at most 4,096 (65 x 4,096 + 3,072) and drains the audio FIFO after every chunk; 32 undrained chunks make the 33rd advance return `VS_NOT_READY`. | ✓ VERIFIED | `VS_LIBRETRO_TICKS_PER_FRAME` and `min(remaining, VS_DIRECT_LOAD_TICKS_PER_CALL)` with a drain after every successful chunk (`src/libretro.c:28,148-193`). The measured reference advance reports 269,312 ticks in exactly 66 calls and `VS_ADVANCE_STOP_BUDGET_EXHAUSTED` (`tests/libretro_smoke.c:620-640`); the throwaway 32-chunk control observes `VS_OK` x32, `VS_NOT_READY` on the 33rd, then `VS_OK` after a drain (`:434-454`). Evidence boundary: the 66-call total is measured on the lockstep reference mirror, not instrumented inside the `.so` (IN-07); see Observation Boundaries. |
| 5 | The wrapper's RGB555_BE to RGB565 conversion matches an independent test-local conversion of the machine's RGB555 bytes pixel for pixel, and the machine's RGB555_BE contract is unchanged. | ✓ VERIFIED | Converter `src/libretro.c:107-121` uses `r5<<11 \| ((g5<<1)\|(g5>>4))<<5 \| b5`. The reference expands to RGB24 and shifts back down, independent of the wrapper (`tests/libretro_smoke.c:237-273`), and the test compares all 71,680 pixels on the first non-black frame and after reset (`:660-663,718-721`). `git diff bdc4420..HEAD` is empty for the machine sources, so the RGB555_BE contract is untouched. |
| 6 | A run with no new composition re-presents the previous frame byte-identically, and the frame before the first composition is all zero. | ✓ VERIFIED | `VS_NOT_READY` from the copy keeps `g_frame` (`src/libretro.c:377-386`); the buffer starts zeroed at load/reset. Run 1 is all zero and a consecutive byte-identical pair is found within four later runs (`tests/libretro_smoke.c:605-619,668-685`). |
| 7 | `retro_reset` reloads the retained image and restarts the demo, with a black pre-composition frame after reset. | ✓ VERIFIED | `src/libretro.c:393-413` calls `vs_instance_reset` then `vs_instance_load_direct(g_image, ...)`; a refused or absent image zeroes the frame, sends one message and keeps running. The smoke test resets the wrapper and the reference, asserts the first post-reset frame is all zero, and finds a non-black frame within six runs that still matches the reference conversion (`tests/libretro_smoke.c:687-724`). |
| 8 | A guest fault stops advancing, keeps the last frame, reports once, and a reset clears the fault so the next run reports again; the frontend is never aborted. | ✓ VERIFIED | Sticky `g_faulted`, one `snprintf` message and return (`src/libretro.c:176-185`); later runs skip `advance_frame` and still present one frame (`:372-390`); reset clears the flag (`:406-408`). The 2-byte zero image test observes one all-zero frame and one `guest fault` message, no new message on the second run, and one new message after reset, with exit 0 (`tests/libretro_smoke.c:730-764`). The keep-last path is exercised with an all-zero last frame; the code leaves `g_frame` untouched. |
| 9 | The committed `demo.vsimg` is 9,024 bytes with SHA-256 `0fad450bc8dd9e90bd0aa6d5286a3db01edf69e2e4c2b76e58a460c36d05fa42`, has a provenance record, and is gated by CMake. | ✓ VERIFIED | `wc -c` = 9,024 and `shasum -a 256` = the pinned digest; `manifest.json` records the same size/digest and ELF digest; `DEMO-VSIMG-PROVENANCE.md` records source, recipe, toolchain 2.47.20260726, digest and Apache-2.0 redistribution; `CMakeLists.txt:1063-1087` sets `CMAKE_CONFIGURE_DEPENDS`, runs `file(SHA256 ...)` with a `FATAL_ERROR` on mismatch, passes the fixture as the smoke test's second argument, sets `TIMEOUT 60` and links `virtuasaturn`. Git mode is 100644. |
| 10 | `docs/libretro-core.md` states the Phase 44 content, pacing, conversion, duplication, reset and fault behavior and keeps the honest limits; the stale Phase 43 black-frame claims are gone. | ✓ VERIFIED | `docs/libretro-core.md` has the Phase 44 title, `## Content and video (Phase 44)` and `## Honest Phase 44 limits`, states the 269,312-tick budget, 4,096-tick chunks, per-chunk drain/discard, RGB555_BE to RGB565, one 320x224 frame at pitch 640, duplication, reset reload, fault survival, and keeps the no-disc/BIOS/profile-5/no-savestate/audio-rate limits. The docs delta grep gate passes; the stale strings are absent. |
| 11 | The deterministic machine sources, `src/headless.c`, `src/libretro.map` and `scripts/check.py` are unchanged. | ✓ VERIFIED | `git diff --name-only bdc4420..HEAD -- src/core.c src/scsp.c src/scu.c src/vdp2.c src/sh2.c src/sh2_decode.c src/headless.c scripts/check.py src/libretro.map` prints nothing. |

**Score:** 11/11 truths verified (0 present, behavior-unverified)

### Deferred Items

Items not yet met but explicitly addressed in later milestone phases.

| # | Item | Addressed In | Evidence |
|---|------|-------------|----------|
| 1 | Real RetroArch / Steam Deck load of the packaged core | Phase 46 | Phase 46 success criterion 1: a fresh Deck installs the tarball and runs the bundled `demo.vsimg` with sound and controls. Both Phase 44 plans defer this; the dlopen smoke proves the ABI and callbacks, not RetroArch's loader. |

### Required Artifacts

| Artifact | Expected    | Status | Details |
| -------- | ----------- | ------ | ------- |
| `tests/fixtures/audio-four-cell-game/demo.vsimg` | Committed authored demo, SHA-256 checked | ✓ VERIFIED | 9,024 bytes; digest matches the manifest, provenance and CMake pin; wired as the smoke test's content argument. |
| `tests/fixtures/audio-four-cell-game/DEMO-VSIMG-PROVENANCE.md` | Source, recipe, toolchain, digest, redistribution record | ✓ VERIFIED | Names `program.s`, the `audio_game_fixture` target/`build_sh2_tracer.py`, toolchain `2.47.20260726`, size, digest, ELF digest and the project-authored Apache-2.0 statement. |
| `src/libretro.c` | Profile-5 lifecycle, chunked advance, FIFO drain, RGB565 conversion, one-callback presentation, reset, fault survival | ✓ VERIFIED | 461 lines; helpers and statics present; built into the `.so` and exercised by the smoke test. |
| `tests/libretro_smoke.c` | dlopen smoke proving load, frame shape, pixel-exact conversion, refusals, duplication, reset, fault, pacing and drain control | ✓ VERIFIED | 788 lines; registered in CMake and run by the pinned Docker recipe; re-ran green. |
| `CMakeLists.txt` | Fixture SHA-256 gate, fixture argument, 60 s timeout, `virtuasaturn` link | ✓ VERIFIED | `:1059-1088`; configure dependency, digest check, second argument, timeout, static-library link. |
| `docs/libretro-core.md` | Phase 44 behavior and honest limits | ✓ VERIFIED | Title, two required sections, 269,312 and every behavior/limit present; stale claims removed. |
| `virtuasaturn_libretro.info` | Honest installed metadata | ✓ VERIFIED | Phase 44 description updated in the fix pass (`d631ba7`); declares `vsimg`, `savestate=false`, `cheats=false`, `memory_descriptors=false`. |

### Key Link Verification

| From | To  | Via | Status | Details |
| ---- | --- | --- | ------ | ------- |
| `CMakeLists.txt` | `tests/fixtures/audio-four-cell-game/demo.vsimg` | `file(SHA256 ...)` compare + second `libretro_smoke` argument | ✓ WIRED | `CMakeLists.txt:1063-1087`; hash matches the file. |
| `tests/libretro_smoke.c` | `virtuasaturn` static library | `target_link_libraries(libretro_smoke PRIVATE ${CMAKE_DL_LIBS} virtuasaturn)` | ✓ WIRED | `CMakeLists.txt:1083`; the reference instance links and runs. |
| `src/libretro.c` `retro_load_game` | `vs_instance_create` / `vs_instance_load_direct` | Admission then profile-5 create/load | ✓ WIRED | `src/libretro.c:334-350`; `VS_PROFILE_DIRECT_LOAD_AUDIO` and `VS_DIRECT_LOAD_DEFAULT_ADDRESS` twice. |
| `src/libretro.c` `retro_run` | `retro_video_refresh` | `vs_instance_copy_video_frame` -> `rgb555be_to_rgb565` -> one call | ✓ WIRED | `src/libretro.c:372-390`; exactly one call, pitch 640. |
| `src/libretro.c` `retro_reset` | `vs_instance_reset` -> `vs_instance_load_direct` | Retained `g_image` bytes | ✓ WIRED | `src/libretro.c:396-408`. |
| `src/libretro.c` `retro_run` | `vs_instance_advance` -> `vs_instance_audio_read` | 269,312-tick loop with a drain after every chunk | ✓ WIRED | `src/libretro.c:148-193,376`. |
| `vs_advance_result.stop_reason` | `g_faulted` and `RETRO_ENVIRONMENT_SET_MESSAGE` | One-shot fault report, keep-last presentation | ✓ WIRED | `src/libretro.c:176-185,372`. |
| `Dockerfile.libretro` | `libretro_smoke` | `ctest --test-dir build-libretro -R '^libretro_smoke$' --no-tests=error` | ✓ WIRED | `Dockerfile.libretro:30-32`; re-ran green in the built image. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `src/libretro.c` | `g_frame` | `vs_instance_copy_video_frame(g_instance, g_rgb555)` after the advance; profile-5 publishes `graphics_frames` from VDP1 composition, then `rgb555be_to_rgb565` writes `g_frame` | Yes — the first non-black frame is pixel-equal to the independently converted reference, so it is machine output, not a static buffer | ✓ FLOWING |
| `src/libretro.c` | `g_image` | `game->data` from the frontend, admitted and copied, retained for reset reload | Yes — the smoke test reads the committed 9,024-byte fixture and the demo renders | ✓ FLOWING |
| `src/libretro.c` | `g_rgb555` | The machine's RGB555_BE frame copied by `vs_instance_copy_video_frame` | Yes — 143,360 bytes compared against the reference source | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Demo load, frame presentation, conversion, duplication, reset, fault, admission, pacing and drain control | `docker run --rm --platform linux/amd64 virtuasaturn-libretro:44-reviewfix ctest --test-dir build-libretro -R '^libretro_smoke$' --output-on-failure` | `1/1 Test #68: libretro_smoke ... Passed 0.17 sec`; 100% passed | ✓ PASS |
| Exported artifact shape (25 `retro_*`, no `vs_*`, SONAME, libc-only) | `sh scripts/verify_libretro_artifact.sh build-libretro/virtuasaturn_libretro.so` in the same image | `artifact: PASS` | ✓ PASS |
| Docs Phase 44 delta gate | title + two headings + `269,312` present; both stale strings absent | PASS | ✓ PASS |
| Wrapper and smoke test compile cleanly | `clang -std=c11 -fsyntax-only -Wall -Wextra -Ithird_party/libretro -Iinclude ...` | Both clean | ✓ PASS |
| macOS headless regression gate (does not build or run the wrapper) | `./scripts/check.sh --headless` | `pass`; ctest 26.9 s; native tests not run | ✓ PASS |

### Probe Execution

N/A — no probe scripts are declared in the Phase 44 plans and no `scripts/*/tests/probe-*.sh` matches this phase's work. The Docker smoke test is the phase's runnable check and is recorded above.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| LIB-03 | 44-01, 44-02 | `retro_load_game` validates a `.vsimg` direct-load image (at most 64 KiB, even length, load/entry `0x06004000`), creates a profile-5 instance, loads it, and rejects malformed or oversized content with a clear message rather than crashing. | ✓ SATISFIED | Admission branches and messages (`src/libretro.c:309-351`); smoke refusals and 65,536 boundary (`tests/libretro_smoke.c:384-428,581-587`); reset reload and fault survival (`:687-764`). REQUIREMENTS.md marks LIB-03 `[x]` Complete for Phase 44. |
| LIB-04 | 44-01, 44-02 | `retro_run` advances one 269,312-tick video frame in at most 4,096-tick chunks, converts the machine's RGB555 big-endian frame to RGB565 in the wrapper, and presents exactly one frame per run (duplicating the last frame when no new composition exists). | ✓ SATISFIED | Advance loop (`src/libretro.c:148-193`); converter (`:107-121`); one callback (`:388-390`); smoke pixel comparison, duplication and measured pacing (`tests/libretro_smoke.c:605-685`). REQUIREMENTS.md marks LIB-04 `[x]` Complete for Phase 44. |

No orphaned requirements: ROADMAP.md assigns only LIB-03 and LIB-04 to Phase 44, and both plans declare both IDs.

### Anti-Patterns Found

No blockers, no debt markers (`TBD`/`FIXME`/`XXX`), no placeholder or empty implementations in the phase's changed files. The code review's nine remaining Info findings do not block the phase goal:

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| `src/libretro.c` | 39, 99, 346 | `g_loaded` is write-only dead state | ℹ️ Info | No behavioral effect; run/reset gate on `g_instance`/`g_image_size`. |
| `src/libretro.c` | 158-163, 380-386 | Defensive guards for states unreachable under current profile-5 invariants | ℹ️ Info | Defensive only; not a correctness defect. |
| `src/libretro.c` | 289-291 | NULL path accepts content regardless of extension | ℹ️ Info | Libretro-legal when `need_fullpath=false`; extension policy is documented for non-NULL paths. |
| `src/libretro.c` | 178-180 | Fault message ignores `fault_pc_valid` | ℹ️ Info | Diagnostic wording only; `fault_pc=00000000` can be ambiguous. |
| `tests/libretro_smoke.c` | 62, 143 | `g_last_video_data` is write-only | ℹ️ Info | Test-only dead state. |
| `tests/libretro_smoke.c` | 620-640 | Pacing measured on the reference mirror, not instrumented inside the `.so` | ℹ️ Info | Evidence boundary, not a defect; see Observation Boundaries. |
| `tests/libretro_smoke.c` | 358-360 | Reference stop handling differs from the wrapper on a non-zero-consumption `WAITING_FOR_INTERRUPT` | ℹ️ Info | Unreachable for the demo (it spins, no SLEEP). |
| `virtuasaturn_libretro.info` | 27 | "the first frame is black" is demo-specific, not a core property | ℹ️ Info | Metadata generalization; the docs state the accurate general rule. |

### Human Verification Required

None for this phase. The real RetroArch / Steam Deck load is an explicit Phase 46 deliverable and is listed under Deferred Items.

### Observation Boundaries

- The pinned Docker build was **not** re-run here (bounded verification). The existing `virtuasaturn-libretro:44-reviewfix` image was verified to contain byte-identical copies of every covered source file (SHA-256 of `src/libretro.c`, `tests/libretro_smoke.c`, `CMakeLists.txt`, `demo.vsimg`, `docs/libretro-core.md` and `virtuasaturn_libretro.info` matched the working tree), and the smoke test plus artifact verifier were executed inside it. The image's configure, two-build reproducibility `cmp`, and install-layout stages were not re-executed; their recorded PASS comes from the fix pass (`44-REVIEW-FIX.iter2.md`).
- The exact 66-call / 269,312-tick decomposition and the per-chunk drain are established by the wrapper's loop code plus the lockstep reference measurement, not by a counter inside the `.so` (IN-07). The machine rejects any chunk above 4,096 ticks with `VS_LIMIT_EXCEEDED`, and the pixel-exact frame comparison locks the demo's guest progress to the reference, but a wrapper that drained once per run would also pass (it would take the documented `VS_NOT_READY` retry).
- The macOS headless gate does not build or exercise the wrapper: `VS_ENABLE_LIBRETRO` is OFF and the libretro target is Linux-only.
- The smoke test proves the wrapper pipeline and the demo's machine output. It does not establish retail-game compatibility, Saturn hardware accuracy, or that the authored frame visually contains four cells beyond being non-black and pixel-equal to the machine reference. The `.info`/docs do not claim more than that.

### Gaps Summary

No gaps. The phase goal is achieved in code and exercised by the pinned Linux smoke test: admission and profile-5 load, one 269,312-tick frame in at-most-4,096-tick chunks with a per-chunk drain, pixel-exact RGB555_BE to RGB565 conversion, exactly one presented frame per run with duplication, and reset reload. The four iteration-1 warnings are fixed and re-reviewed as 0 critical / 0 warning; the nine remaining Info findings are non-blocking.

---

_Verified: 2026-12-11T03:10:08Z_
_Verifier: Claude (gsd-verifier)_
