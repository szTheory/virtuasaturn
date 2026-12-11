# Phase 45: Input and audio - Context

**Gathered:** 2026-12-11
**Status:** Ready for planning

<domain>
## Phase Boundary

Map the 13 Saturn pad bits to RetroPad, poll input once per `retro_run` and schedule one `vs_input_event` at the current synthetic tick without wall-clock sleeps, drain the profile-5 audio FIFO after every at-most-4,096-tick advance and submit 526 S16 stereo frames per full run through `retro_audio_sample_batch` at the already-declared `526 * fps` rate, and keep unsupported capabilities (save states, memory, cheats, rewind/netplay) declared unavailable rather than faked. The deterministic machine and the Phase 44 video path are unchanged. This phase covers LIB-05, LIB-06 and LIB-07.

</domain>

<decisions>
## Implementation Decisions

### Input mapping and scheduling
- Use the standard Saturn-to-RetroPad table: Up/Down/Left/Right to the same RetroPad directions, Start to Start, Saturn A→RetroPad B, B→A, C→R, X→Y, Y→X, Z→L, L→L2, R→R2; the Saturn A/B and X/Y labels stay intentionally swapped relative to RetroPad letters. — **Reversibility:** reversible — wrapper mapping table.
- Poll once per run with `retro_input_poll`, query the 13 buttons with `retro_input_state(0, RETRO_DEVICE_JOYPAD, 0, id)`, and build the active-high 13-bit mask (bits 0..12 as documented in `core.h`). — **Reversibility:** reversible — wrapper code.
- Schedule at most one `vs_input_event` per run at the current `total_ticks` (from the last advance result) before advancing, and only when the tick advanced beyond `last_scheduled_tick`; this respects the machine's duplicate-timestamp rejection and its 16-pending-event capacity. If the tick did not advance (early stop), skip scheduling and keep the last logical state. A refused schedule reports once and continues without input rather than crashing. — **Reversibility:** reversible — wrapper scheduling.
- `retro_set_controller_port_device` continues to accept only `RETRO_DEVICE_JOYPAD` on port 0; the existing `SET_INPUT_DESCRIPTORS` labels stay. — **Reversibility:** reversible — metadata.

### Audio submission
- Drain the FIFO with `vs_instance_audio_read` after every chunk's advance into a static 526-frame (2,104-byte) buffer, and submit the run's accumulated frames once through `retro_audio_sample_batch`. A full 269,312-tick run produces exactly 526 frames (269,312 / 512); an early-stop run submits only the frames actually produced (0..526) and never fabricates samples. — **Reversibility:** reversible — wrapper audio path.
- Prefer `retro_audio_sample_batch`; if the frontend supplied only `retro_audio_sample`, fall back to per-frame submission; if neither is set, drain and discard so the machine never blocks. Samples are S16 native-endian interleaved left/right, exactly what the machine publishes. — **Reversibility:** reversible — callback selection.
- Keep the declared `526 * 59.83` (about 31,470.58 Hz) sample rate; no in-core resampler in v1.9. — **Reversibility:** reversible — metadata already fixed by the roadmap.

### Capability honesty
- Keep `retro_serialize_size` 0, serialize/unserialize false, memory data/size NULL/0, cheat calls no-ops, and the `.info` `savestate=false`/`cheats=false`/`memory_descriptors=false`; do not add save-state, rewind, run-ahead or netplay claims. — **Reversibility:** reversible — declarations.
- No new `.info` capability field is invented for audio; the AV timing already declares the derived rate. — **Reversibility:** reversible — metadata.

### Testing
- Extend the pinned Docker smoke test: drive the authored demo with scheduled Left/Right, A and Start inputs and assert the guest-observable behavior (player moves, collection, restart); assert one input poll per run, no wall-clock sleep, and no duplicate-timestamp refusal; assert exactly 526 S16 stereo frames submitted per healthy run with the FIFO empty afterward; run a 60-second synthetic-tick sequence and assert no underrun/desync; compare submitted samples against the existing headless WAV reference (same synthetic samples; account for the 44.1 kHz WAV label when resampling); keep the unsupported-capability negative controls. — **Reversibility:** reversible — test recipe.
- The macOS headless gate stays unchanged with `VS_ENABLE_LIBRETRO` OFF. — **Reversibility:** reversible — test wiring.

### Decided autonomously
- [Input] Q: "Which RetroPad mapping?" → Selected: "Standard Beetle/Yabause Saturn table with A/B and X/Y swapped by design" — wrapper table, local undo.
- [Input] Q: "How is input sampled and scheduled?" → Selected: "One poll per run, 13 per-button queries, one event at current total_ticks only when the tick advanced" — wrapper code, local undo.
- [Input] Q: "What if scheduling is refused?" → Selected: "Report once, continue without input, never crash" — wrapper error handling, local undo.
- [Audio] Q: "How are samples drained and submitted?" → Selected: "Drain after every chunk into a 526-frame buffer, submit once per run via batch" — wrapper audio path, local undo.
- [Audio] Q: "What about early stops and missing callbacks?" → Selected: "Submit only produced frames; batch > sample > discard" — wrapper audio path, local undo.
- [Honesty] Q: "Any new capability claims?" → Selected: "None; keep serialize/memory/cheat no-ops and the false .info flags" — declarations, local undo.
- [Tests] Q: "How is input/audio proven?" → Selected: "Docker smoke drives the demo, asserts 526 frames/run, a 60-second no-underrun run and a WAV comparison" — test recipe, local undo.

### Claude's Discretion
Exact helper layout in `src/libretro.c`, the drain/submit loop shape, the input event bookkeeping, the smoke-test assertion organization, and the WAV resampling comparison method are at Claude's discretion. Reuse the existing static machine library; do not change the machine, `scripts/check.py`, or the macOS targets.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `src/libretro.c` — Phase 44 wrapper with profile-5 instance, chunked advance, per-chunk FIFO drain/discard, RGB565 conversion, one callback per run, reset reload and fault handling; the drain call is the seam to replace with submission.
- `include/virtuasaturn/core.h` — `vs_instance_schedule_input` (absolute synthetic timestamps, duplicate rejection, 16 pending), `vs_instance_audio_read` (S16 stereo, all-or-nothing drain), `vs_input_event`.
- `src/headless.c` — profile-5 input scheduling pattern, WAV reference writer (S16 stereo, 44.1 kHz label) and the drain loop.
- `.planning/research/libretro-core/RESEARCH.md` §3 — the exact mapping table and sampling/scheduling rules.

### Established Patterns
- Additive wrapper code; machine untouched; headless gate unchanged; honest capability declarations; bounded untrusted content; static buffers.

### Integration Points
- `src/libretro.c` (input poll/map/schedule, audio drain/submit), `tests/libretro_smoke.c` (input/audio assertions), `CMakeLists.txt` (smoke timeout/fixture), `docs/libretro-core.md` (Phase 45 behavior and limits).

</code_context>

<specifics>
## Specific Ideas

Use the research memo's section 3 table and scheduling rules verbatim. The demo is the same authored four-cell game; input must move the guest-visible player and audio must be the machine's own samples, not a synthetic tone. No wall-clock sleeps and no fabricated samples.

</specifics>

<deferred>
## Deferred Ideas

Packaging/release (Phase 46); a 44.1 kHz in-core resampler; PAL; multitap/analog; retail disc/BIOS/firmware; profiles 6-9; save states; commercial compatibility.

</deferred>
