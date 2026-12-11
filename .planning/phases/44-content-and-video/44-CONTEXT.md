# Phase 44: Content and video - Context

**Gathered:** 2026-12-11
**Status:** Ready for planning

<domain>
## Phase Boundary

Load a validated `.vsimg` direct-load image into a profile-5 instance, advance one 269,312-tick synthetic video frame per `retro_run` in chunks of at most 4,096 ticks, convert the machine's RGB555 big-endian frame to RGB565 in the wrapper, present exactly one 320x224 frame per run (duplicating the last frame when no new composition exists), reload the stored image on `retro_reset`, and keep presenting the last frame instead of crashing when the guest faults. The deterministic machine and its RGB555_BE frame contract are unchanged; input scheduling and audio submission are Phase 45. This phase covers LIB-03 and LIB-04.

</domain>

<decisions>
## Implementation Decisions

### Content lifecycle
- `retro_load_game` creates the profile-5 instance with `vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, ...)` and calls `vs_instance_load_direct(instance, image, size, 0x06004000, 0x06004000)` after the Phase 43 admission checks pass; a failed create or load destroys any partial instance, reports a message and returns false. — **Reversibility:** reversible — wrapper code.
- The admitted image copy (`g_image`/`g_image_size`) is retained for the instance lifetime and is the reset source; `retro_unload_game` and `retro_deinit` destroy the instance and clear the image. — **Reversibility:** reversible — wrapper state.
- `retro_reset` restarts the stored image: reset the instance's execution state and re-run `vs_instance_load_direct` with the retained image; if no valid image or the reload is refused, clear the frame to black, report a message and keep running without crashing. — **Reversibility:** reversible — wrapper behavior.

### Frame advance and presentation
- Each `retro_run` advances exactly 269,312 synthetic ticks as 65 chunks of 4,096 plus one chunk of 3,072, never exceeding the API's 4,096-tick cap. — **Reversibility:** reversible — fixed arithmetic.
- Profile 5 refuses an advance (`VS_NOT_READY`) when pending audio frames plus the chunk's worst-case frames would exceed the 256-frame FIFO. Phase 44 therefore drains the FIFO after each chunk and discards the samples; Phase 45 replaces the discard with `retro_audio_sample_batch` submission. This keeps the declared 269,312-tick frame exact without faking or skipping guest time. — **Reversibility:** reversible — Phase 45 supersedes the drain call.
- After advancing, copy the latest completed composition with `vs_instance_copy_video_frame`; when it reports `VS_NOT_READY` (no new composition yet), present the previous RGB565 buffer again. The buffer is initialized to black so the first `retro_run` always has a valid frame. Exactly one `retro_video_refresh` call is made per run at pitch 640. — **Reversibility:** reversible — wrapper presentation.
- A guest stop of kind `VS_ADVANCE_STOP_GUEST_FAULT` stops the remaining chunks for that run and every later run, keeps presenting the last frame, and reports the fault once via `RETRO_ENVIRONMENT_SET_MESSAGE`; it never aborts the frontend. — **Reversibility:** reversible — wrapper error handling.

### RGB565 conversion
- The wrapper converts each big-endian RGB555 word (`B[14:10] G[9:5] R[4:0]`) to RGB565 as `r5 << 11 | ((g5 << 1) | (g5 >> 4)) << 5 | b5`, matching the research memo's bit-replication rule. The machine's RGB555_BE contract and the existing frame tests are unchanged. — **Reversibility:** reversible — wrapper-local conversion.
- The smoke test derives its expected RGB565 independently from the source RGB555 bytes (a separate reference implementation), not by calling the wrapper's converter, so the comparison can fail. — **Reversibility:** reversible — test approach.

### Diagnostics
- Load, validation, reset and guest-fault messages use `RETRO_ENVIRONMENT_SET_MESSAGE`, consistent with Phase 43; no new log interface dependency. — **Reversibility:** reversible — wrapper diagnostics.

### Testing
- Extend `tests/libretro_smoke.c` inside the pinned Docker build to load the authored four-cell demo image, assert one video callback per run, a 320x224 pitch-640 RGB565 frame, pixel-exact conversion against the independent reference, reset reload, frame duplication before the first composition, and the guest-fault keep-last-frame path. The macOS headless gate stays unchanged and `VS_ENABLE_LIBRETRO` stays OFF there. — **Reversibility:** reversible — test recipe.

### Decided autonomously
- [Content] Q: "Where is the profile-5 instance created and loaded?" → Selected: "In retro_load_game after admission; destroy partial state on failure" — wrapper code, local undo.
- [Content] Q: "What does retro_reset reload?" → Selected: "The retained admitted image via load_direct; black frame plus message on refusal" — wrapper behavior, local undo.
- [Pacing] Q: "How are 269,312 ticks advanced within the 4,096 cap?" → Selected: "65 x 4,096 + 3,072 loop" — fixed arithmetic, local undo.
- [Pacing] Q: "How is the profile-5 audio FIFO kept from blocking video advance before Phase 45?" → Selected: "Drain and discard after each chunk; Phase 45 submits instead" — wrapper-local, superseded next phase.
- [Video] Q: "How is one callback per run guaranteed with no new composition?" → Selected: "Keep and re-present the previous RGB565 buffer, black-initialized" — wrapper-local, local undo.
- [Video] Q: "What conversion is used?" → Selected: "Research memo's RGB555_BE to RGB565 bit-replication formula" — wrapper-local, local undo.
- [Faults] Q: "What happens on a guest fault?" → Selected: "Stop advancing, keep the last frame, report once, never crash" — wrapper error handling, local undo.
- [Diagnostics] Q: "How are errors reported?" → Selected: "RETRO_ENVIRONMENT_SET_MESSAGE, as in Phase 43" — wrapper diagnostics, local undo.
- [Tests] Q: "How is conversion proven?" → Selected: "Independent RGB565 reference in the Docker smoke test" — test recipe, local undo.

### Claude's Discretion
Exact helper layout inside `src/libretro.c`, the drain-loop shape, static buffer sizing, message text, and the smoke-test assertion organization are at Claude's discretion. Reuse the existing static machine library and `vs_instance_copy_video_frame`; do not change the machine, `scripts/check.py`, or the macOS targets.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/libretro.c` — Phase 43 wrapper with admission, negotiation, callbacks and a static black RGB565 frame; `g_image`/`g_image_size` already retain the admitted bytes.
- `include/virtuasaturn/core.h` — `vs_instance_create`, `vs_instance_load_direct`, `vs_instance_advance`, `vs_instance_copy_video_frame`, `vs_instance_audio_read`, `vs_instance_reset`, `vs_instance_destroy`; `VS_DIRECT_LOAD_TICKS_PER_CALL` (4,096) and the 269,312-tick raster constant.
- `src/headless.c` — existing RGB555_BE-to-RGB24 PPM path and frame/audio seams to mirror in the smoke test.
- `tests/fixtures/audio-four-cell-game/` — authored profile-5 demo (`program.s`, manifest, oracle, expected vectors); its built `program.bin` is the intended `demo.vsimg`.

### Established Patterns
- Additive, optional wrapper code; machine untouched; headless gate unchanged; honest capability declarations; bounded untrusted content; static buffers and no per-frame allocation.

### Integration Points
- `src/libretro.c` (instance lifecycle, advance loop, conversion, reset, fault handling), `tests/libretro_smoke.c` (content/video assertions), `Dockerfile.libretro` (fixture availability in the image), `CMakeLists.txt` (smoke-test registration only).

</code_context>

<specifics>
## Specific Ideas

Use the research memo's section 2.2 conversion, 2.3 pacing/duplication and 4.1 content rules. The demo is the authored four-cell game image; the first core presents its guest-driven frames, not a fabricated animation. The 269,312-tick choice is the roadmap's documented presentation policy, not hardware timing.

</specifics>

<deferred>
## Deferred Ideas

Input scheduling and audio submission (Phase 45); packaging/release (Phase 46); retail disc/BIOS/firmware; profiles 6-9; save states; a 44.1 kHz in-core resampler; PAL; multitap/analog; cheats; commercial compatibility.

</deferred>
