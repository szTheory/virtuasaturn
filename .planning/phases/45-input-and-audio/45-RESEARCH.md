# Phase 45: Input and audio - Research

**Researched:** 2026-12-11
**Domain:** libretro core wrapper over the VirtuaSaturn deterministic machine (profile 5): RetroPad mapping and synthetic-tick input scheduling, SCSP FIFO drain and audio submission, capability honesty
**Confidence:** HIGH (all material facts read from this repository this session; the demo's input semantics and the audio/WAV equality were confirmed with an in-session probe linking the machine library)

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

**Input mapping and scheduling**
- Use the standard Saturn-to-RetroPad table: Up/Down/Left/Right to the same RetroPad directions, Start to Start, Saturn A→RetroPad B, B→A, C→R, X→Y, Y→X, Z→L, L→L2, R→R2; the Saturn A/B and X/Y labels stay intentionally swapped relative to RetroPad letters. — **Reversibility:** reversible — wrapper mapping table.
- Poll once per run with `retro_input_poll`, query the 13 buttons with `retro_input_state(0, RETRO_DEVICE_JOYPAD, 0, id)`, and build the active-high 13-bit mask (bits 0..12 as documented in `core.h`). — **Reversibility:** reversible — wrapper code.
- Schedule at most one `vs_input_event` per run at the current `total_ticks` (from the last advance result) before advancing, and only when the tick advanced beyond `last_scheduled_tick`; this respects the machine's duplicate-timestamp rejection and its 16-pending-event capacity. If the tick did not advance (early stop), skip scheduling and keep the last logical state. A refused schedule reports once and continues without input rather than crashing. — **Reversibility:** reversible — wrapper scheduling.
- `retro_set_controller_port_device` continues to accept only `RETRO_DEVICE_JOYPAD` on port 0; the existing `SET_INPUT_DESCRIPTORS` labels stay. — **Reversibility:** reversible — metadata.

**Audio submission**
- Drain the FIFO with `vs_instance_audio_read` after every chunk's advance into a static 526-frame (2,104-byte) buffer, and submit the run's accumulated frames once through `retro_audio_sample_batch`. A full 269,312-tick run produces exactly 526 frames (269,312 / 512); an early-stop run submits only the frames actually produced (0..526) and never fabricates samples. — **Reversibility:** reversible — wrapper audio path.
- Prefer `retro_audio_sample_batch`; if the frontend supplied only `retro_audio_sample`, fall back to per-frame submission; if neither is set, drain and discard so the machine never blocks. Samples are S16 native-endian interleaved left/right, exactly what the machine publishes. — **Reversibility:** reversible — callback selection.
- Keep the declared `526 * 59.83` (about 31,470.58 Hz) sample rate; no in-core resampler in v1.9. — **Reversibility:** reversible — metadata already fixed by the roadmap.

**Capability honesty**
- Keep `retro_serialize_size` 0, serialize/unserialize false, memory data/size NULL/0, cheat calls no-ops, and the `.info` `savestate=false`/`cheats=false`/`memory_descriptors=false`; do not add save-state, rewind, run-ahead or netplay claims. — **Reversibility:** reversible — declarations.
- No new `.info` capability field is invented for audio; the AV timing already declares the derived rate. — **Reversibility:** reversible — metadata.

**Testing**
- Extend the pinned Docker smoke test: drive the authored demo with scheduled Left/Right, A and Start inputs and assert the guest-observable behavior (player moves, collection, restart); assert one input poll per run, no wall-clock sleep, and no duplicate-timestamp refusal; assert exactly 526 S16 stereo frames submitted per healthy run with the FIFO empty afterward; run a 60-second synthetic-tick sequence and assert no underrun/desync; compare submitted samples against the existing headless WAV reference (same synthetic samples; account for the 44.1 kHz WAV label when resampling); keep the unsupported-capability negative controls. — **Reversibility:** reversible — test recipe.
- The macOS headless gate stays unchanged with `VS_ENABLE_LIBRETRO` OFF. — **Reversibility:** reversible — test wiring.

### Claude's Discretion
Exact helper layout in `src/libretro.c`, the drain/submit loop shape, the input event bookkeeping, the smoke-test assertion organization, and the WAV resampling comparison method are at Claude's discretion. Reuse the existing static machine library; do not change the machine, `scripts/check.py`, or the macOS targets.

### Deferred Ideas (OUT OF SCOPE)
Packaging/release (Phase 46); a 44.1 kHz in-core resampler; PAL; multitap/analog; retail disc/BIOS/firmware; profiles 6-9; save states; commercial compatibility.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| LIB-05 | The 13 Saturn pad bits map to RetroPad IDs; Left/Right move the authored demo's player, A collects, and Start restarts; input is scheduled at the current tick without wall-clock sleeps. | Mapping table + descriptor array read; demo decode/rules/record read and probe-confirmed; `vs_instance_schedule_input` contract and tick application read; the SLEEP fixture probe defines the early-stop/0-tick control; the headless-WAV bit-exact probe proves per-run scheduling lands on the same ticks as an all-at-once schedule. |
| LIB-06 | Audio drains the FIFO after every advance and submits 526 S16 stereo frames per run through `retro_audio_sample_batch`, declaring the derived `526 * fps` rate; a 60-second run has no underrun or desync. | Audio constants and `vs_instance_audio_read` contract read; 526 = 269,312/512 and the 66-call pacing read/probed; 3,590-run soak measured at 34.6 s native; bit-exact 16-frame WAV comparison against the headless writer verified; early-stop 0-frame count verified. |
| LIB-07 | `retro_reset` reloads the stored `.vsimg`; `retro_serialize_size` returns 0; `retro_get_memory_data`/`retro_get_memory_size` return NULL/0; save states, cheats, rewind and netplay are declared unavailable rather than faked. | Phase 44 wrapper already implements every refusal; the `.info` flags are read; this phase adds the missing all-id memory, serialize-buffer and `.info` assertions and the docs statement. No new code path is needed. |
</phase_requirements>

## Evidence legend

The brief asks for observation, inference, recommendation and unknowns to stay separate. This document uses four labels in prose plus the provenance tags:

- **Observation** — read from a file this session, or produced by the in-session probe. Not hardware truth; the probe drives the emulator, and the emulator's output is not a Saturn measurement.
- **Inference** — derived by arithmetic or from the API contracts, not directly observed.
- **Recommendation** — a design choice for the planner; reversible unless it repeats a locked decision.
- **Unknown** — not established here.

Provenance tags: `[VERIFIED: path:lines]` (read this session, quoted verbatim), `[CITED: source]` (referenced from an authoritative document, not re-derived here), `[ASSUMED]` (training knowledge or an estimate, needs confirmation).

## Summary

This is a wrapper-only phase. The deterministic machine already provides the input queue, the SMPC snapshot, the 512-tick audio cadence, the 256-frame FIFO and the all-or-nothing drain; Phase 45 wires the libretro callbacks to them and proves the wiring in the pinned Docker smoke. No machine source, `scripts/check.py`, or macOS target changes.

The demo is a usable guest oracle. It polls the SMPC roughly 85 times per 269,312-tick frame, decodes only OREG byte 2 (Left, Right, Start, A), and republishes a record at WorkRAM-H `0x06020400` on every poll: magic `0x56534747`, then cell, token bits, collect count, win flag, previous decoded flags and publish count. Its unchanged-state loop is dominated by a 1,024-iteration delay (`[VERIFIED: tests/fixtures/audio-four-cell-game/program.s:323-329,338]`), and a draw path is longer; the probe shows the record reflects a press within the same 269,312-tick frame, so one frame per press/release is ample. A probe linking the machine library confirmed the exact progression: Right moves the cell 1→2→3, Left moves it 3→2→1→0, A collects tokens 4/8/1 at cells 2/3/0, A at cell 1 does nothing, three collects set the win flag, and Start resets cell/tokens/count/win. Because the libretro ABI deliberately exposes no guest memory (LIB-07), the smoke reads this record from a lockstep reference instance and compares the core's presented RGB565 frame to the reference's frame after every step.

Audio is exactly bounded: one synthetic frame is 269,312 ticks = 526 × 512 ticks, and each 4,096-tick chunk produces at most 8 frames, so 65 chunks plus the final 3,072-tick chunk produce exactly 526 frames. Draining after every chunk into a static 526-frame run buffer keeps the FIFO at ≤8 frames and makes one `retro_audio_sample_batch` call per healthy run safe. An in-session probe drove the same 16-frame input sequence two ways — all events scheduled at once through the headless CLI, and one event per run at the current tick — and the two 33,664-byte PCM streams were byte-identical. That proves both the per-run scheduling model and the WAV comparison method.

**Primary recommendation:** implement the input/audio wiring in `src/libretro.c`, extend `tests/libretro_smoke.c` with the record oracle, a pinned 16-frame WAV comparison, a 3,590-run soak and the capability controls, raise the smoke timeout to 300 s, and update `docs/libretro-core.md` and the `.info` description. Follow the CONTEXT scheduling rule verbatim (one event per run at the current `total_ticks` when the tick advanced); note that the research memo's "only when the mask changed" is superseded by the locked decision.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| RetroPad polling and 13-bit mask construction | libretro wrapper (`src/libretro.c`) | — | The machine has no host input API; the wrapper owns the RetroPad IDs and the Saturn bit order. |
| Input event timestamping and duplicate/pending guards | libretro wrapper | Machine (`vs_instance_schedule_input`) | The wrapper tracks `total_ticks` from advance results; the machine validates non-past, unique timestamps and the 16-event capacity. |
| SMPC snapshot and OREG encoding | Machine (`src/core.c`, `complete_smpc`) | — | Guest-visible device behavior; the wrapper must not reimplement it. |
| Audio frame production and FIFO | Machine (`src/scsp.c`) | — | The 512-tick cadence, 256-frame FIFO and all-or-nothing drain are machine policy. |
| Audio drain, accumulation and submission | libretro wrapper | Machine (`vs_instance_audio_read`) | The wrapper chooses the callback and the per-run buffer; the machine owns the samples. |
| Video frame pacing (269,312 ticks) | libretro wrapper | Machine (`vs_instance_advance`) | Established in Phase 44; unchanged. |
| Capability declarations (serialize, memory, cheats, `.info`) | libretro wrapper + `.info` | Machine (`VS_UNSUPPORTED` snapshot API) | The wrapper returns the ABI answers; the machine already refuses snapshots. |
| Demo behavior oracle | Authored guest fixture | — | The record at `0x06020400` and the composed frame are the observable evidence. |

## Standard Stack

### Core

| Library | Version | Purpose | Why Standard |
|---------|---------|---------|--------------|
| C17 | project standard | Wrapper and smoke test | Existing code and CMake flags; no new language or runtime. |
| Vendored `libretro.h` | MIT, pinned in Phase 43 | ABI types and callback contracts | The only external header; already vendored and notice-tracked. |
| VirtuaSaturn machine (`libvirtuasaturn.a`) | in-repo | Input queue, SMPC, SCSP FIFO, advance, video copy | Reused unchanged; the smoke links it for the reference instance. |
| CTest + pinned Debian Docker | CMake 4.4.3 / `debian:bookworm-slim` digest-pinned | Linux smoke execution | Existing Phase 43/44 recipe; no new test framework. |

### Supporting

| Library | Version | Purpose | When to Use |
|---------|---------|---------|-------------|
| Python 3 | 3.15.2 local; image `python3` | Existing fixture/digest tooling only | Not used by the new smoke assertions; no new Python dependency. |
| GNU sh-elf binutils | 2.47.20260726 local only | Fixture rebuilds when the demo source changes | Not needed in Docker; `demo.vsimg` is committed. |

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Per-button `retro_input_state` queries | `RETRO_DEVICE_ID_JOYPAD_MASK` one-call | Fewer calls, but the CONTEXT locks per-button queries; the mask call is an optional optimization and would add a 16-bit unpacking step. |
| Static 526-frame run buffer | Growable buffer / ring | The per-run production is exactly 526; a fixed bound is simpler and matches the contract. |
| Bit-exact WAV PCM comparison | Resample the WAV to 31,470.58 Hz and compare with tolerance | Resampling is lossy and would fail by construction; the producers do not resample. See Open Questions. |
| Committed pinned WAV fixture | Exec the headless CLI at test time | Exec avoids a binary fixture but requires building `virtuasaturn-headless` in the Docker image and process/path handling in the smoke. |

**Installation:** none. No packages are added, removed or upgraded.

**Version verification:** no package versions are introduced by this phase. The existing tool versions are recorded in Phase 44's Environment Availability and were not re-derived here.

## Package Legitimacy Audit

Not applicable: this phase installs no external packages. It uses only the vendored `libretro.h`, the in-repo machine library, CTest and the existing pinned Docker image.

## Architecture Patterns

### System Architecture Diagram

```
Frontend (RetroArch / smoke test)
  |  retro_input_poll()                       (once per retro_run)
  |  retro_input_state(0, JOYPAD, 0, id) x13  (13 queries)
  |  retro_audio_sample_batch / retro_audio_sample
  |  retro_video_refresh(frame, 320, 224, 640)
  v
src/libretro.c (wrapper)
  1. poll once; read 13 buttons -> 13-bit mask (bits 0..12)
  2. if instance alive and !faulted and (never scheduled or total_ticks > last_scheduled_tick):
       vs_instance_schedule_input(mask @ total_ticks)      (one event)
  3. for each chunk of the 269,312-tick frame (65 x 4,096 + 3,072):
       vs_instance_advance(chunk) -> result.total_ticks, stop_reason
       vs_instance_audio_read(256-frame scratch) -> append to 526-frame run buffer
       retry once on VS_NOT_READY after draining
  4. submit the run buffer once: batch > per-sample > discard
  5. copy latest composition, RGB555_BE -> RGB565, one video callback
  v
Deterministic machine (profile 5)
  - applies a scheduled event at the exact diagnostic tick, before the CPU step
  - complete_smpc() encodes the logical bits into OREG bytes 2..3
  - vs_scsp_tick() renders one S16 stereo frame every 512 ticks into the FIFO
  - vs_instance_advance() preflights FIFO capacity and stops early on a fault or a
    terminal wait with no playing slot
```

The wrapper never opens files, reads a clock, sleeps, or inspects guest memory; the machine never sees a RetroPad ID.

### Pattern 1: Per-run input poll, map and schedule

**What:** Call `retro_input_poll` exactly once at the top of `retro_run`, query the 13 buttons, build the active-high mask in the `core.h` bit order, and schedule one event at the current `total_ticks` before advancing.

**When to use:** Every `retro_run` with a live, non-faulted instance. When the tick did not advance (the previous advance consumed 0 ticks), skip scheduling and keep the machine's last logical state.

**Why this order:** The machine applies an event only when `inputs[i].timestamp == diagnostic_ticks` at the top of a tick, before `complete_smpc` and the CPU step. Scheduling at the previous advance's `total_ticks` therefore applies the event to the first tick of the new run. Scheduling after advancing would miss that tick and risk a past timestamp.

**Source anchors (observation):** `core.h:653-660` declares absolute synthetic timestamps and the bit order; `core.c:2176-2193` validates and queues; `core.c:2528-2538` applies at the exact tick. Verbatim:

```c
/* core.h:657 */
 * Logical active-high bits: Up,Down,Left,Right,Start,A,B,C,X,Y,Z,L,R (bits 0..12).
```

```c
/* core.c:2182-2190 */
    if (count > VS_SHARED_INPUT_CAPACITY-instance->input_count) return VS_LIMIT_EXCEEDED;
    for (size_t i=0;i<count;++i) {
        if ((events[i].buttons & ~VS_SHARED_BUTTON_MASK) ||
            events[i].timestamp < instance->diagnostic_ticks || events[i].timestamp == UINT64_MAX)
            return VS_INVALID_ARGUMENT;
        for (size_t j=0;j<i;++j)
            if (events[j].timestamp==events[i].timestamp) return VS_INVALID_ARGUMENT;
        for (size_t j=0;j<instance->input_count;++j)
            if (instance->inputs[j].timestamp==events[i].timestamp) return VS_INVALID_ARGUMENT;
    }
```

**Mapping table (observation):** The memo pins the table at `.planning/research/libretro-core/RESEARCH.md:285-304`, citing the Yabause joypad table; the CONTEXT locks it. The wrapper's descriptor array already encodes the same labels (`src/libretro.c:51-66`):

| Saturn | Logical bit | RetroPad ID | ID value | Existing label |
|---|---:|---|---:|---|
| Up | 0 | `RETRO_DEVICE_ID_JOYPAD_UP` | 4 | "Up" |
| Down | 1 | `RETRO_DEVICE_ID_JOYPAD_DOWN` | 5 | "Down" |
| Left | 2 | `RETRO_DEVICE_ID_JOYPAD_LEFT` | 6 | "Left" |
| Right | 3 | `RETRO_DEVICE_ID_JOYPAD_RIGHT` | 7 | "Right" |
| Start | 4 | `RETRO_DEVICE_ID_JOYPAD_START` | 3 | "Start" |
| A | 5 | `RETRO_DEVICE_ID_JOYPAD_B` | 0 | "A" |
| B | 6 | `RETRO_DEVICE_ID_JOYPAD_A` | 8 | "B" |
| C | 7 | `RETRO_DEVICE_ID_JOYPAD_R` | 11 | "C" |
| X | 8 | `RETRO_DEVICE_ID_JOYPAD_Y` | 1 | "X" |
| Y | 9 | `RETRO_DEVICE_ID_JOYPAD_X` | 9 | "Y" |
| Z | 10 | `RETRO_DEVICE_ID_JOYPAD_L` | 10 | "Z" |
| L | 11 | `RETRO_DEVICE_ID_JOYPAD_L2` | 12 | "L" |
| R | 12 | `RETRO_DEVICE_ID_JOYPAD_R2` | 13 | "R" |

The ID values are `[VERIFIED: third_party/libretro/libretro.h:347-386]` (`#define RETRO_DEVICE_ID_JOYPAD_B 0` … `#define RETRO_DEVICE_ID_JOYPAD_R2 13`). The Saturn names are `[CITED: .planning/research/libretro-core/RESEARCH.md:285-304]` and locked by CONTEXT. The important trap for the planner and the test: **Saturn A is RetroPad B (id 0), not RetroPad A (id 8).** The demo's "A collects" is therefore a press of `RETRO_DEVICE_ID_JOYPAD_B`.

**Bookkeeping (recommendation):**

```c
static uint64_t g_total_ticks;        /* result.total_ticks from the last advance */
static uint64_t g_last_scheduled_tick;
static int g_have_scheduled;
static int g_input_reported;
```

Schedule when `!g_have_scheduled || g_total_ticks > g_last_scheduled_tick`; on success set both. Reset all three to zero on `retro_load_game`, `retro_reset`, `retro_unload_game` and `retro_deinit`. **This reset is mandatory:** the machine's `clear_execution_state` sets `diagnostic_ticks = 0` and clears the input queue (`[VERIFIED: src/core.c:542,564-566]`), so a stale `last_scheduled_tick` would silently suppress input after a reset until the tick climbed past the old value.

### Pattern 2: Per-chunk drain into a 526-frame run buffer, one submit

**What:** After every successful `vs_instance_advance`, read the FIFO into a 256-frame scratch, append to a static 526-frame run buffer, and after the advance loop call `retro_audio_sample_batch` once with the accumulated count.

**Why 526 is exact:** One frame is 269,312 ticks; the SCSP renders one frame per 512 ticks, and 269,312 = 526 × 512. Each 4,096-tick chunk produces at most `(512 - 1 + 4096) / 512 = 8` frames; the final 3,072-tick chunk produces at most 6; 65 × 8 + 6 = 526. `[VERIFIED: include/virtuasaturn/core.h:42-48]`, `[VERIFIED: src/scsp.c:214-226]`:

```c
/* core.h:42-48 */
#define VS_AUDIO_TICKS_PER_FRAME UINT64_C(512)
#define VS_AUDIO_FIFO_FRAMES UINT64_C(256)
#define VS_AUDIO_READ_FRAMES_PER_CALL UINT64_C(256)
#define VS_AUDIO_FRAMES_PER_ADVANCE \
    ((VS_AUDIO_TICKS_PER_FRAME - 1 + VS_DIRECT_LOAD_TICKS_PER_CALL) / VS_AUDIO_TICKS_PER_FRAME)
```

```c
/* scsp.c:221-226 */
int vs_scsp_would_overflow(const vs_scsp *s, uint64_t tick_budget)
{
    if (tick_budget > VS_DIRECT_LOAD_TICKS_PER_CALL) return 1;
    return (uint64_t)s->count + ((uint64_t)s->carry + tick_budget) / VS_AUDIO_TICKS_PER_FRAME >
           VS_AUDIO_FIFO_FRAMES;
}
```

**Drain contract (observation):** `vs_instance_audio_read` is all-or-nothing; a capacity below the pending count is `VS_LIMIT_EXCEEDED`; an empty FIFO is `VS_OK` with `frames=0` and the destination untouched. `[VERIFIED: include/virtuasaturn/core.h:705-722]`, implemented at `[VERIFIED: src/core.c:1103-1126]`:

```c
/* core.h:709-716 */
 * order: NULL instance, destination or out_info (a NULL destination is always
 * refused) is VS_INVALID_ARGUMENT; another profile is VS_UNSUPPORTED; overlap of
 * the destination's first min(capacity_frames, 256) * 4 bytes with out_info is
 * VS_INVALID_ARGUMENT; capacity_frames below the pending count is
 * VS_LIMIT_EXCEEDED. Consumption is all-or-nothing: success removes every
 * pending frame and writes frames * 4 bytes plus out_info, whose first_frame_id
 * counts frames since reset or load. An empty FIFO is VS_OK with frames=0 and
 * the destination untouched.
```

Use a 256-frame scratch rather than reading directly into the run buffer's remaining space: after a normal chunk the pending count is ≤8, but a scratch makes the capacity independent of the run-buffer position and keeps the bound check obvious. The FIFO never exceeds 256 frames, so a 256-frame read never refuses.

**Current Phase 44 discard (observation):** `src/libretro.c:123-142` drains into a scratch and discards; `src/libretro.c:144-193` calls it after every chunk and on `VS_NOT_READY`. Phase 45 replaces the discard with an append and adds the submit.

**Submission (recommendation):**

```c
static int16_t g_audio_run[526 * 2];   /* 2,104 bytes */
static size_t g_audio_run_frames;
static int g_audio_reported;

static int drain_audio_fifo(void)      /* append; 0 on read failure or overflow */
static void submit_audio(void)
{
    if (g_audio_run_frames == 0U) return;            /* never call batch with 0 */
    if (g_audio_sample_batch != NULL) {
        (void)g_audio_sample_batch(g_audio_run, g_audio_run_frames);
    } else if (g_audio_sample != NULL) {
        for (size_t i = 0; i < g_audio_run_frames; ++i)
            g_audio_sample(g_audio_run[2U * i], g_audio_run[2U * i + 1U]);
    }
    g_audio_run_frames = 0U;
}
```

`retro_audio_sample_batch` takes interleaved left/right `int16_t` frames and returns the frames processed; the core must use only one of the two audio callbacks (`[VERIFIED: third_party/libretro/libretro.h:9695-9713]`):

```c
/* libretro.h:9700,9712-9713 */
 * @note Only one of the audio callbacks must ever be used.
typedef size_t (RETRO_CALLCONV *retro_audio_sample_batch_t)(const int16_t *data,
      size_t frames);
```

The machine's samples are S16 native-endian interleaved left/right (`[VERIFIED: include/virtuasaturn/core.h:374-378]`: `VS_AUDIO_FORMAT_S16`, "Signed 16-bit native-endian samples, interleaved left then right."), so no conversion is needed.

**Definitions the smoke should encode (recommendation):**
- **Underrun** — a healthy (full 269,312-tick) run that submits fewer than 526 frames, or a run whose FIFO still holds frames after the drain. The residual case is observable only indirectly: a later run would submit more than 526, or the advance would return `VS_NOT_READY`; both fail the exact-526 assertion. The FIFO-empty state itself is not visible through the libretro ABI (LIB-07), so the exact count is the observable proxy.
- **A/V desync** — cumulative submitted frames ≠ 526 × runs, or video callbacks ≠ runs. The declared rate makes 526 / 31,470.58 exactly equal to 1 / 59.83 s per run, so integer counts are the complete check.

### Pattern 3: Early stop and callback fallback

**What:** If the advance stops early, submit only the frames actually drained. If the batch callback is missing, use the per-sample callback; if both are missing, drain and discard so the machine never blocks.

**Observed early-stop counts (probe):**

| Guest | First advance | Later advances | Audio frames |
|---|---|---|---|
| Demo (`demo.vsimg`) | 269,312 ticks, 66 calls, budget exhausted | same every run | 526 per run |
| 2-byte `SLEEP` image `{0x00,0x1B}` | 1 tick, stop `WAITING_FOR_INTERRUPT` | 1 tick per run while an event is scheduled; 0 ticks when none is | 0 |
| 2-byte zero image `{0x00,0x00}` | 1 tick, stop `GUEST_FAULT`, fault kind 5 | 0 ticks, sticky fault | 0 |

The SLEEP image is the practical early-stop control: it is constructed in memory (like the existing zero-image control), needs no new fixture, and proves the wrapper submits 0 frames rather than fabricating 526. The 1-tick-per-run behavior with scheduling is a machine consequence: `terminal_waiting` requires `input_count == 0` (`[VERIFIED: src/core.c:2432-2448]`), so a pending event lets one tick run before the wait becomes terminal. Without a scheduled event the same guest consumes 0 ticks. Neither case produces audio. A partial 1..525-frame early stop is not constructible with the committed fixtures; the wrapper's loop submits whatever was drained, so the 0-frame and 526-frame cases bracket the same code path.

**Recommendation:** do not call the audio callback at all when the run produced 0 frames. Submit the partial buffer exactly as accumulated; reset `g_audio_run_frames` at the start of every `retro_run`.

**Phase 44 counter reshaping (observation):** the existing smoke asserts `g_audio_samples == 0` and `g_audio_batch_calls == 0` because Phase 44 discards (`[VERIFIED: tests/libretro_smoke.c:612-615]`). Phase 45 inverts these to exact per-run counts: one batch call per healthy run with 526 frames, and 0 calls on the zero-image fault run and the SLEEP early-stop runs. The guest-fault path drains before it checks the stop reason (`src/libretro.c:173-185`), so frames produced up to a fault are submitted once and then no further advance occurs.

### Pattern 4: Capability honesty

**What:** Keep every unsupported call a truthful refusal and add no fake feature.

**Observation:** Phase 44 already returns `retro_serialize_size() == 0`, `retro_serialize() == false`, `retro_unserialize() == false`, `retro_get_memory_data() == NULL`, `retro_get_memory_size() == 0`, no-op cheats, and `retro_load_game_special() == false` (`[VERIFIED: src/libretro.c:420-460]`, `:353-360`). The `.info` already declares `savestate = "false"`, `cheats = "false"`, `memory_descriptors = "false"`, `libretro_saves = "false"`, `supports_no_game = "false"` (`[VERIFIED: virtuasaturn_libretro.info:14-21]`). The only work is the missing assertions (all memory ids, a real serialize buffer, the `.info` text) and the docs statement that rewind/run-ahead/netplay follow from the absent save-state support.

### Anti-Patterns to Avoid

- **Scheduling after the advance.** The event timestamp would be in the past (`timestamp < diagnostic_ticks` → `VS_INVALID_ARGUMENT`) or would land one frame late.
- **Scheduling unconditionally at a fixed tick.** Duplicate timestamps are rejected; the tick-advance guard is the fix.
- **Draining once per run.** The 256-frame FIFO overflows at the 33rd undrained 4,096-tick chunk; the Phase 44 negative control proves `VS_NOT_READY` (`tests/libretro_smoke.c:430-454`).
- **Reading 526 frames from a FIFO that can hold 256.** Use a 256-frame scratch and append; a 526 capacity read is legal only because pending is small, and it obscures the bound.
- **Submitting a zero-frame batch.** Skip the callback; a partial or empty run submits only what exists.
- **Calling both audio callbacks.** The API says only one may be used.
- **Assuming the demo observes all 13 bits.** It reads OREG byte 2 only and decodes Left, Right, Start and A. The other nine bits are mapped and declared but not guest-observable through this demo.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Input event queue, duplicate/past validation, capacity | A wrapper-side ring or timestamp map | `vs_instance_schedule_input` | The machine already enforces non-past, unique timestamps and 16 pending; a second queue would diverge. |
| SMPC pad encoding | OREG byte construction in the wrapper | The machine's `complete_smpc` | The active-low byte/mask table is guest device behavior; duplicating it invites a second source of truth. |
| Audio mixing, cadence, FIFO | A wrapper ring buffer or mixer | `vs_instance_advance` + `vs_instance_audio_read` | The 512-tick cadence, 256-frame FIFO and all-or-nothing drain are machine policy; the wrapper only accumulates. |
| 44.1 kHz resampling | An in-core resampler | Declare `526 * fps`; let the frontend resample | Deferred by the roadmap; a resampler would be new DSP, new tests and a new claim. |
| WAV parsing | A general media library | A bounded 44-byte/RIFF chunk reader in the smoke | The reference is a canonical header plus PCM; a library adds a dependency for no capability. |
| Pacing | `sleep`, `nanosleep`, `clock_gettime` | The frontend's frame clock | The core is deterministic; wall-clock calls would break the contract and the test. |

**Key insight:** every hard part of this phase already exists in the machine. The wrapper's job is a small, auditable adapter: map, timestamp, drain, submit.

## Runtime State Inventory

Not a rename/refactor/migration phase. Omit.

## Common Pitfalls

### Pitfall 1: Stale `last_scheduled_tick` across reset or reload
**What goes wrong:** After `retro_reset`, input stops working until the tick count climbs past the pre-reset value.
**Why it happens:** The machine resets `diagnostic_ticks` to 0 and clears the input queue (`src/core.c:542,564-566`), but a wrapper static still holds the old tick.
**How to avoid:** Reset `g_total_ticks`, `g_last_scheduled_tick`, `g_have_scheduled`, the report flags and `g_audio_run_frames` in `retro_load_game`, `retro_reset`, `retro_unload_game` and `destroy_content`.
**Warning signs:** Input works before reset and not after; the smoke's post-reset Right press does not move the cell.

### Pitfall 2: Scheduling with the requested budget instead of `result.total_ticks`
**What goes wrong:** An early stop consumes fewer ticks than requested; the next run schedules at a tick the machine has already passed, or repeats a timestamp.
**Why it happens:** `total_ticks` is the machine's `diagnostic_ticks` after the advance, not the 269,312 budget.
**How to avoid:** Update `g_total_ticks` from every `vs_instance_advance` result that returns `VS_OK`; never read `out_result` after `VS_NOT_READY`.
**Warning signs:** `VS_INVALID_ARGUMENT` from `vs_instance_schedule_input`; the wrapper's one-shot refusal message.

### Pitfall 3: Draining once per run
**What goes wrong:** The 256-frame FIFO fills; the next advance returns `VS_NOT_READY`.
**Why it happens:** 32 undrained 4,096-tick chunks produce 256 frames; the 33rd preflight refuses.
**How to avoid:** Drain after every chunk, including the `VS_NOT_READY` retry path. The Phase 44 control already proves the refusal (`tests/libretro_smoke.c:430-454`).
**Warning signs:** A 33rd-chunk refusal in a new test; a run submitting 0 frames after a successful one.

### Pitfall 4: Buffer overflow or a refused read at the end of the run
**What goes wrong:** `g_audio_run_frames + info.frames > 526`, or a read capacity smaller than pending.
**Why it happens:** Appending without a bound check, or reading into the remaining run-buffer space instead of a 256-frame scratch.
**How to avoid:** Bound-check every append; use the scratch; treat overflow as a report-once error and submit what was accumulated.
**Warning signs:** Memory corruption, or `VS_LIMIT_EXCEEDED` from `vs_instance_audio_read`.

### Pitfall 5: Submitting fabricated or duplicated samples
**What goes wrong:** A short run submits 526 frames of stale/zero data, or the next run submits 1,052.
**Why it happens:** Not resetting the run buffer per run, or padding an early stop.
**How to avoid:** Reset `g_audio_run_frames = 0` at the top of every `retro_run`; submit exactly the accumulated count; skip a zero count.
**Warning signs:** The per-run callback count is not 526 on a full run; an early-stop control submits audio.

### Pitfall 6: Treating the WAV's 44.1 kHz label as the core's rate
**What goes wrong:** The comparison resamples and fails, or the docs imply 44.1 kHz output timing.
**Why it happens:** The headless writer labels the header 44,100 as a playback convention while the stream is 512 synthetic ticks per frame (`[VERIFIED: src/headless.c:77-87,1289-1320]`; `[CITED: docs/audio-profile.md:87]`).
**How to avoid:** Compare the PCM bytes directly; document that the label is presentation metadata and the core declares 31,470.58 Hz.
**Warning signs:** A tolerance-based comparison with no exact-match control; a claim of 44.1 kHz timing.

### Pitfall 7: The 60-second run exceeds the CTest timeout
**What goes wrong:** CTest kills the smoke with no assertion failure.
**Why it happens:** 3,590 × 269,312 = 966,830,080 ticks; a local macOS probe took 34.6 s, and the Docker `linux/amd64` image may run under QEMU.
**How to avoid:** Raise the `libretro_smoke` timeout to 300 s; keep the soak reference-free (counts only).
**Warning signs:** A timeout, not a check failure; the test log stops mid-run.

### Pitfall 8: Testing "A collects" with the wrong RetroPad ID
**What goes wrong:** The smoke presses RetroPad A and expects a collect; nothing happens.
**Why it happens:** Saturn A is RetroPad B (id 0); RetroPad A (id 8) is Saturn B, which the demo ignores.
**How to avoid:** Press `RETRO_DEVICE_ID_JOYPAD_B` for Saturn A and assert a collect; press `RETRO_DEVICE_ID_JOYPAD_A` as a negative control and assert no collect.
**Warning signs:** A failing "A collects" assertion that passes when the mapping is inverted.

### Pitfall 9: Assuming the demo observes all 13 bits
**What goes wrong:** The test tries to prove X/Y/Z/L/R through the demo and cannot.
**Why it happens:** The demo reads OREG byte 2 only; its decode tests `0x40`, `0x80`, `0x08` and `0x04` (Left, Right, Start, A).
**How to avoid:** Prove the four observable buttons end-to-end; verify the descriptor table for all 13; use negative alias checks for the other nine; document the limit.
**Warning signs:** A test that claims full 13-bit behavioral coverage it cannot observe.

### Pitfall 10: Reading guest memory through the libretro ABI
**What goes wrong:** The test looks for the demo record through `retro_get_memory_data`.
**Why it happens:** LIB-07 requires NULL/0.
**How to avoid:** Read the record from the lockstep reference instance; compare the core's frame to the reference's frame.
**Warning signs:** A test that contradicts LIB-07 or weakens it to expose memory.

## Code Examples

### Input mask and scheduling (recommendation, grounded in the contracts)

```c
/* One source of truth for the id/bit/label triples. The descriptor array can be
 * filled from this table in negotiate_environment(), keeping the labels and the
 * mask in lockstep. */
static const struct {
    unsigned retro_id;
    uint32_t saturn_bit;
    const char *label;
} g_pad_map[] = {
    {RETRO_DEVICE_ID_JOYPAD_UP,    0U,  "Up"},
    {RETRO_DEVICE_ID_JOYPAD_DOWN,  1U,  "Down"},
    {RETRO_DEVICE_ID_JOYPAD_LEFT,  2U,  "Left"},
    {RETRO_DEVICE_ID_JOYPAD_RIGHT, 3U,  "Right"},
    {RETRO_DEVICE_ID_JOYPAD_START, 4U,  "Start"},
    {RETRO_DEVICE_ID_JOYPAD_B,     5U,  "A"},   /* Saturn A */
    {RETRO_DEVICE_ID_JOYPAD_A,     6U,  "B"},   /* Saturn B */
    {RETRO_DEVICE_ID_JOYPAD_R,     7U,  "C"},
    {RETRO_DEVICE_ID_JOYPAD_Y,     8U,  "X"},
    {RETRO_DEVICE_ID_JOYPAD_X,     9U,  "Y"},
    {RETRO_DEVICE_ID_JOYPAD_L,    10U,  "Z"},
    {RETRO_DEVICE_ID_JOYPAD_L2,   11U,  "L"},
    {RETRO_DEVICE_ID_JOYPAD_R2,   12U,  "R"},
};

static uint32_t read_pad_mask(void)
{
    uint32_t mask = 0U;
    size_t i;

    if (g_input_state == NULL) return 0U;
    for (i = 0U; i < sizeof g_pad_map / sizeof g_pad_map[0]; ++i) {
        if (g_input_state(0U, RETRO_DEVICE_JOYPAD, 0U, g_pad_map[i].retro_id) != 0) {
            mask |= UINT32_C(1) << g_pad_map[i].saturn_bit;
        }
    }
    return mask;
}

static void schedule_input(uint32_t mask)
{
    vs_input_event event;

    if (g_input_state == NULL) return;
    if (g_have_scheduled && g_total_ticks <= g_last_scheduled_tick) return;
    event.timestamp = g_total_ticks;
    event.buttons = mask & VS_SHARED_BUTTON_MASK;
    if (vs_instance_schedule_input(g_instance, &event, 1U) != VS_OK) {
        if (!g_input_reported) {
            send_message("VirtuaSaturn: input schedule refused");
            g_input_reported = 1;
        }
        return;
    }
    g_last_scheduled_tick = g_total_ticks;
    g_have_scheduled = 1;
}
```

The mask bound `0x1fff` and the 16-event capacity are `[VERIFIED: include/virtuasaturn/core.h:16-17]`:

```c
#define VS_SHARED_INPUT_CAPACITY ((size_t)16)
#define VS_SHARED_BUTTON_MASK UINT32_C(0x1fff)
```

### Audio accumulation and submission

```c
static int drain_audio_fifo(void)
{
    static int16_t scratch[VS_AUDIO_READ_FRAMES_PER_CALL * 2U];

    for (;;) {
        vs_audio_read_info info;

        if (vs_instance_audio_read(g_instance, scratch,
                                   VS_AUDIO_READ_FRAMES_PER_CALL, &info) != VS_OK) {
            return 0;
        }
        if (info.frames == 0U) return 1;
        if (g_audio_run_frames + info.frames > 526U) return 0;
        (void)memcpy(&g_audio_run[g_audio_run_frames * 2U], scratch, info.frames * 4U);
        g_audio_run_frames += info.frames;
        if (info.frames < VS_AUDIO_READ_FRAMES_PER_CALL) return 1;
    }
}
```

The loop's second iteration is normally an empty read; a single call would also work because the drain is all-or-nothing and the 256-frame capacity covers the FIFO. Keeping the loop mirrors `src/headless.c:1747-1777` and the Phase 44 wrapper.

### Demo record oracle (test side)

The demo writes eight big-endian words at `0x06020400` on every poll (`[VERIFIED: tests/fixtures/audio-four-cell-game/program.s:302-323,331-338]`):

```asm
.L_PUBLISH:
 add #1,r13
 mov.l .L_RECORD,r1
 add #4,r1
 mov #1,r0
 mov.l r0,@r1        /* +4  = 1 */
 add #4,r1
 mov.l r8,@r1        /* +8  = cell 0..3 */
 add #4,r1
 mov.l r9,@r1        /* +12 = token bits (1|4|8) */
 add #4,r1
 mov.l r10,@r1       /* +16 = collect count */
 add #4,r1
 mov.l r11,@r1       /* +20 = win flag */
 add #4,r1
 mov.l r12,@r1       /* +24 = previous decoded flags */
 add #4,r1
 mov.l r13,@r1       /* +28 = publish count */
 mov.l .L_RECORD,r1
 mov.l .L_MAGIC,r0
 mov.l r0,@r1        /* +0  = 0x56534747 "VSGG" */
```

```asm
.L_RECORD: .long 0x06020400
.L_MAGIC:  .long 0x56534747
```

The decode is `[VERIFIED: tests/fixtures/audio-four-cell-game/program.s:182-202]`:

```asm
 mov r0,r3
 mov #0,r14
 tst #64,r0          /* 0x40 = Left  */
 bf .L_NO_LEFT
 add #4,r14
.L_NO_LEFT:
 mov r3,r0
 tst #128,r0         /* 0x80 = Right */
 bf .L_NO_RIGHT
 add #8,r14
.L_NO_RIGHT:
 mov r3,r0
 tst #8,r0           /* 0x08 = Start */
 bf .L_NO_START
 add #16,r14
.L_NO_START:
 mov r3,r0
 tst #4,r0           /* 0x04 = A     */
 bf .L_DECODED
 add #32,r14
```

The rules are `[VERIFIED: tests/fixtures/audio-four-cell-game/program.s:222-295]`: Left on a rising edge decrements the cell unless it is 0; Right increments unless it is 3; A on a rising edge collects at cells 0, 2 and 3 (tokens 1, 4, 8) and does nothing at cell 1; three collects set the win flag; Start on a rising edge resets cell 1, tokens 0, count 0 and win 0. The probe observed exactly this progression (below).

**Probe observation (not hardware truth):** a local C probe linked `build/headless/libvirtuasaturn.a`, loaded `demo.vsimg`, scheduled one logical event per frame at the current `total_ticks`, advanced 269,312 ticks in 4,096-tick chunks, drained after every chunk, and read the record. Every demo run consumed 269,312 ticks in 66 calls and produced 526 frames. The record progression was:

| Step | Logical mask | cell | tokens | count | win | prev |
|---|---:|---:|---:|---:|---:|---:|
| after boot (frame 1) | 0 | 1 | 0 | 0 | 0 | 0 |
| Right | 8 | 2 | 0 | 0 | 0 | 8 |
| release | 0 | 2 | 0 | 0 | 0 | 0 |
| Right | 8 | 3 | 0 | 0 | 0 | 8 |
| A at cell 3 | 32 | 3 | 8 | 1 | 0 | 32 |
| Left | 4 | 2 | 8 | 1 | 0 | 4 |
| A at cell 2 | 32 | 2 | 12 | 2 | 0 | 32 |
| Left | 4 | 1 | 12 | 2 | 0 | 4 |
| A at cell 1 | 32 | 1 | 12 | 2 | 0 | 32 |
| Left | 4 | 0 | 12 | 2 | 0 | 4 |
| A at cell 0 | 32 | 0 | 13 | 3 | 1 | 32 |
| Start | 16 | 1 | 0 | 0 | 0 | 16 |
| Right (post-reset) | 8 | 2 | 0 | 0 | 0 | 8 |

### WAV comparison (test side)

The headless writer produces a canonical 44-byte RIFF/WAVE header with `FRAME_WAV_RATE` 44,100 followed by the machine's PCM (`[VERIFIED: src/headless.c:77-87,1289-1320]`):

```c
#define FRAME_WAV_RATE UINT32_C(44100)
...
    frame_wav_le32(header + 24, FRAME_WAV_RATE);
    frame_wav_le32(header + 28,
                   FRAME_WAV_RATE * FRAME_WAV_CHANNELS * (FRAME_WAV_BITS / 8U));
```

The reference for the smoke is a 16-frame capture generated by:

```sh
./build/headless/virtuasaturn-headless \
  --frame tests/fixtures/audio-four-cell-game/demo.vsimg \
  --profile 5 --ticks 4308992 \
  --wav <out.wav> \
  --input-start 0 --input-step 269312 \
  --buttons 0,0,8,0,32,0,8,0,32,0,4,0,4,0,4,32
```

`4308992 = 16 × 269312`; the run produces 8,416 audio frames (33,664 PCM bytes) and the file is 33,708 bytes. The mask list is logical (Right=8, A=32, Left=4) at frames 2, 4, 6, 8, 10, 12, 14 and 15; the resulting cues are at video frames 4, 8 and 15. The observed SHA-256 of the candidate fixture is `fc8a67f54fa09d3faa5597c9d516bbed2bc54ed290fe9af4aae374d0c680f4a5`; regenerate and re-pin if the writer or machine changes.

The comparison is byte-for-byte on the data chunk. **Observation:** a probe drove the same 16-frame sequence one event per run at the current tick and produced a 33,664-byte PCM stream byte-identical to the headless WAV's data chunk. That is the evidence that per-run scheduling at `total_ticks` reproduces the all-at-once headless schedule exactly.

Do not resample the WAV to 31,470.58 Hz before comparing: the WAV is not a 44.1 kHz capture that needs conversion, it is the machine's 512-tick stream with a playback label. The label only affects playback duration (8,416 frames last 0.1908 s at 44.1 kHz and 0.2674 s at 31,470.58 Hz); the sample values are the same. `[CITED: docs/audio-profile.md:87]`: "the WAV header rate 44100 ... is a playback convention for ordinary players, not hardware or tick timing", and no 44.1 kHz output timing is claimed.

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Phase 44 drains and discards the FIFO; input scheduling deferred | Phase 45 submits the machine's own samples once per run and schedules one input event per run | This phase | LIB-05/LIB-06 become true; the demo becomes interactive and audible |
| Declare 44.1 kHz because the WAV says so | Declare `526 * fps` (31,470.58 Hz) and let the frontend resample | Memo §2.4, already implemented in Phase 43 | No 28.6% shortfall; A/V stays in sync |
| Per-button queries vs `RETRO_DEVICE_ID_JOYPAD_MASK` | Per-button queries (locked) | This phase | Simple, robust, 13 calls per run; the mask optimization remains optional |

**Deprecated/outdated:** the Phase 44 doc text "discarding the samples until Phase 45" and the `.info` sentence "Input and audio submission are not yet wired" become false and must be replaced.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The demo's record layout and decode are exactly as read and as the probe observed; one frame per press/release is enough because the demo polls ~85 times per frame. | Summary, Pattern 1, Code Examples | The smoke's expected values or step timing fail; mitigate with a bounded wait-until-record predicate instead of fixed run indices. |
| A2 | The per-run schedule reproduces the headless all-at-once schedule bit-exactly. | Pattern 2, WAV comparison | The WAV comparison fails; verified in-session on this machine, not on the Docker runner. |
| A3 | The 3,590-run soak fits a 300 s CTest timeout on the Docker `linux/amd64` image. | Pitfall 7, Validation Architecture | Timeout; 34.6 s native macOS measured; QEMU factor is an estimate. |
| A4 | A committed 16-frame WAV fixture is acceptable test content (project-authored machine output, Apache-2.0). | Open Questions | If not, generate it at test time by building the headless target in Docker. |
| A5 | `savestate = "false"` plus a zero serialize size is the correct way to declare rewind/run-ahead/netplay unavailable; libretro has no separate flag. | Pattern 4 | A frontend could still offer the feature; the runtime refusal (`retro_serialize` false) is the backstop. |
| A6 | The nine non-observable buttons are adequately covered by the descriptor table plus negative alias checks; no new mask-echo fixture is in scope. | Pitfall 9 | A wrong bit position among X/Y/Z/L/R could pass; documented as an observation limit. |
| A7 | The smoke's frame comparison can reuse the Phase 44 pattern (compare when the reference copy is `VS_OK` and the core frame is non-black). | Validation Architecture | A missed comparison step would weaken the input proof; the record assertions remain the primary evidence. |

**If this table is not empty:** A1, A2, A3, A4 and A6 are the items the planner should keep visible. A2 was verified in-session; A3 is the only estimate that affects CI.

## Open Questions (RESOLVED)

1. **Committed WAV fixture vs. generated at test time** — RESOLVED: commit the pinned 16-frame WAV fixture with a provenance note and SHA-256 pin, the same pattern as `demo.vsimg`; do not build the headless CLI into the Docker image.
   - What we know: the headless CLI produces the exact reference; a committed 33,708-byte fixture needs a digest pin and provenance, while generating it requires building `virtuasaturn-headless` in the Docker image and exec'ing it from the smoke.
   - Recommendation adopted: commit the pinned WAV; it is deterministic, self-contained and avoids process execution in the test.

2. **What "matches when resampled" means** — RESOLVED: compare the PCM bit-exactly and document that the WAV's 44.1 kHz header is a label over the synthetic 31,470.58 Hz cadence; no lossy resampling step.
   - What we know: neither producer resamples; the WAV's 44.1 kHz header is a label; the PCM streams are identical.
   - Recommendation adopted: bit-exact PCM comparison plus documented label arithmetic.

3. **Timeout placement for the 60-second soak** — RESOLVED: keep the soak in `libretro_smoke` with `TIMEOUT 300`; split it only if Docker proves too slow.
   - What we know: 966,830,080 ticks took 34.6 s natively; QEMU is an unknown multiplier.
   - Recommendation adopted: `TIMEOUT 300` on the existing smoke target.

4. **Full 13-bit behavioral coverage** — RESOLVED: no new fixture in Phase 45; document that the demo observes four bits, rely on the descriptor table and negative alias checks for the other nine.
   - What we know: the demo observes four bits; the other nine are mapped and declared but invisible to it.
   - Recommendation adopted: descriptors + negative alias checks, limit documented.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| Docker + buildx | Pinned Linux smoke | Yes | Docker 29.5.2 / buildx 0.34.0 (Phase 44 record) | Native x86_64 CI runner |
| CMake | Build | Yes | 4.4.3 (Phase 44 record) | — |
| C compiler | Build | Yes | Apple clang 21.0.0 (Phase 44 record) | — |
| Python 3 | Existing fixture/digest tooling only | Yes | 3.15.2 | — |
| GNU sh-elf binutils | Rebuilding the demo only | Yes (local) | 2.47.20260726 | Committed `demo.vsimg`; no rebuild needed |
| `virtuasaturn-headless` | Generating the WAV fixture once | Yes (local `build/headless`) | current tree | Commit the generated WAV; no Docker build of the CLI |

**Missing dependencies with no fallback:** none for the planned implementation. The Docker image does not build `virtuasaturn-headless`; the committed-WAV recommendation avoids needing it there.

**Missing dependencies with fallback:** a Docker-side headless CLI (fallback: committed WAV); the sh-elf toolchain in Docker (fallback: committed `demo.vsimg`).

## Validation Architecture

> `workflow.nyquist_validation` is `true` in `.planning/config.json`, so this section is included.

### Test Framework

| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 + the pinned Debian x86_64 Docker build; `tests/libretro_smoke.c` is a C `dlopen` harness that also links `libvirtuasaturn.a` for the reference instance |
| Config file | `CMakeLists.txt` (`VS_ENABLE_LIBRETRO`, smoke registration at `:1059-1087`), `Dockerfile.libretro` |
| Quick run command | `./scripts/check.sh --headless` (macOS gate, machine unchanged, `VS_ENABLE_LIBRETRO` OFF) |
| Full suite command | `./scripts/check.sh --headless` plus `docker buildx build --platform linux/amd64 -f Dockerfile.libretro .` |
| Libretro smoke command | `ctest --test-dir build-libretro -R '^libretro_smoke$' --output-on-failure` |
| Estimated runtime | ~35-40 s native for the 3,590-run soak plus ~2 s for the other blocks; Docker build a few minutes; QEMU factor unknown |

### Phase Requirements → Test Map

| Req ID | Behavior / truth | Test type | Automated observation | File exists? |
|--------|------------------|-----------|-----------------------|--------------|
| LIB-05 | 13 descriptors declare the documented id→label pairs | unit (smoke) | capture `SET_INPUT_DESCRIPTORS`; assert count 13 and each `(id, description)` pair | Wave 0 (extend `tests/libretro_smoke.c`) |
| LIB-05 | Left/Right move the demo player | integration (smoke + reference) | record cell 1→2→3 and 3→2→1→0; frame equality vs reference | Wave 0 |
| LIB-05 | A collects (Saturn A = RetroPad B) | integration | record tokens 8/12/13 and count 1/2/3; A at cell 1 is a no-op | Wave 0 |
| LIB-05 | Start restarts | integration | record cell 1, tokens 0, count 0, win 0 after a Start press | Wave 0 |
| LIB-05 | One poll per run | unit (smoke) | `g_input_polls == runs` | Wave 0 |
| LIB-05 | 13 queries per run | unit (smoke) | `g_input_state_calls == 13 * runs_with_instance`; query shape `(0, JOYPAD, 0, id)` | Wave 0 |
| LIB-05 | Input scheduled at the current tick, no wall-clock sleeps | integration + static | 16-frame PCM equals the headless WAV byte-for-byte; source scan finds no sleep/clock calls | Wave 0 |
| LIB-05 | Duplicate-timestamp and pending limits respected | unit (smoke) | no "input schedule refused" message across the sequence; SLEEP 0/1-tick control; machine-level duplicate control returns `VS_INVALID_ARGUMENT` | Wave 0 |
| LIB-05 | Nine non-observable buttons do not alias the four decoded bits | unit (smoke) | pressing RetroPad A/R/Y/X/L/L2/R2/Up/Down leaves cell/tokens/count/win unchanged | Wave 0 |
| LIB-06 | Drain after every advance, FIFO empty afterward | unit (smoke) | 66-chunk positive control: 526 frames total, final read 0 frames | Wave 0 |
| LIB-06 | Exactly 526 S16 stereo frames per healthy run via batch | integration | callback receives 526 frames; one batch call per run | Wave 0 |
| LIB-06 | Declares `526 * fps` | unit (smoke) | `info.timing.sample_rate == 526.0 * 59.83` (existing check) | Existing at `tests/libretro_smoke.c:193-207` |
| LIB-06 | 60-second run has no underrun or desync | integration (soak) | 3,590 runs × 526 frames = 1,888,340; batch calls = 3,590; video callbacks = 3,590; no message | Wave 0 |
| LIB-06 | Submitted audio matches the headless WAV | integration | 16-frame PCM byte-identical to the pinned WAV data chunk; header rate 44,100 | Wave 0 |
| LIB-06 | Early stop submits only produced frames | unit (smoke) | SLEEP image: 1 tick, 0 frames, no batch call; zero image: 1 tick, 0 frames | Wave 0 |
| LIB-06 | Batch > sample > discard | unit (smoke) | batch NULL → 526 per-sample calls; both NULL → no callback and the next run still submits 526 | Wave 0 |
| LIB-07 | Reset reloads the stored image | integration | existing reset block; post-reset Right moves the cell and the next run submits 526 | Existing + Wave 0 |
| LIB-07 | `retro_serialize_size` 0; serialize/unserialize false | unit (smoke) | size 0; both return false with a non-NULL buffer; buffer unchanged | Existing + Wave 0 |
| LIB-07 | Memory data/size NULL/0 | unit (smoke) | loop ids 0..4 plus a sentinel; every data NULL and size 0 | Existing SYSTEM_RAM check + Wave 0 |
| LIB-07 | Cheats are no-ops | unit (smoke) | `retro_cheat_reset` / `retro_cheat_set` do not crash and do not change the next run's 526 | Existing + Wave 0 |
| LIB-07 | Save states/rewind/run-ahead/netplay declared unavailable | unit (smoke) + docs | `.info` flags `savestate=false`, `cheats=false`, `memory_descriptors=false`, `libretro_saves=false`, `supports_no_game=false`; docs state the consequence | Wave 0 |

### Negative Controls (required)

| Control | Expected observation |
|---------|----------------------|
| Poll twice (a wrapper regression) | `g_input_polls > runs`; the equality assertion fails |
| Query count not 13 | `g_input_state_calls != 13 * runs`; the equality assertion fails |
| Wall-clock sleep in the wrapper | source scan finds `sleep`/`nanosleep`/`clock_gettime`/`gettimeofday`/`time(`; the scan test fails |
| Duplicate timestamp attempted | machine-level control: a second `vs_instance_schedule_input` at the same tick returns `VS_INVALID_ARGUMENT`; the wrapper sequence produces no refusal message. A live waiting guest advances 1 tick per run while an event is pending, so the wrapper never reuses a tick; the `last_scheduled_tick` guard is the structural second line of defense. |
| Stalled guest (SLEEP image) | 1 tick per run while scheduling, 0 frames, no batch call; after a sticky fault the wrapper skips scheduling and the advance consumes 0 ticks; no refusal message either way. |
| Early stop | SLEEP run: 1 tick, 0 frames, no batch call; zero-image fault: 1 tick, 0 frames, one fault message |
| FIFO left non-empty | a later run would submit >526 or the advance would return `VS_NOT_READY`; the exact-526 assertion fails |
| Over-submission / fabricated samples | per-run frames != 526 on a full run; the assertion fails |
| Batch callback missing | 526 per-sample calls; no batch call |
| Both audio callbacks missing | no callback, no crash; the next run with batch restored submits exactly 526 (no residual) |
| Memory id not handled | `retro_get_memory_data(id) != NULL` or size != 0; the all-id loop fails |
| Serialize buffer written | the pattern buffer changes; the assertion fails |
| Unsupported capability faked | `.info` flag or runtime return contradicts the declaration; the assertion fails |

### Sampling Rate

- **Per task commit:** `./scripts/check.sh --headless` for wrapper/test edits; the Docker smoke for any `src/libretro.c`, `tests/libretro_smoke.c`, `CMakeLists.txt` or fixture change.
- **Per wave merge:** both the macOS headless gate and the Docker smoke.
- **Phase gate:** both green before `/gsd-verify-work`; the real RetroArch/Steam Deck load remains the deferred human check that Phase 46 re-covers.
- **Max feedback latency:** ~35-40 s for the local soak; Docker bounded to one build per relevant change.

### Wave 0 Gaps

- [ ] Extend `tests/libretro_smoke.c` with: descriptor table check; record oracle and frame equality; 16-frame audio capture and WAV comparison; 3,590-run soak; SLEEP/zero-image early-stop controls; callback fallback/discard controls; all-id memory, serialize-buffer, cheat and `.info` controls.
- [ ] Add the 16-frame WAV fixture under `tests/fixtures/audio-four-cell-game/` with a provenance note and a SHA-256 pin in `CMakeLists.txt` (or add the headless target to the Docker build and generate it at test time).
- [ ] Update `CMakeLists.txt` to pass the WAV and `.info` paths to the smoke and raise `libretro_smoke` `TIMEOUT` to 300.
- [ ] Add the deterministic-source scan (no sleep/clock calls) as a CTest `-P` script or a Docker step.
- [ ] Update `docs/libretro-core.md` (title, intro, Phase 45 input/audio section, honest limits) and `virtuasaturn_libretro.info` (description).
- [ ] No machine change, no `scripts/check.py` change, no macOS target change, no `Dockerfile.libretro` change if the WAV is committed.

### Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Real RetroArch / Steam Deck input and audio | LIB-05, LIB-06 (frontend path) | The frontend and Deck are owner hardware; the dlopen smoke proves the ABI and callbacks, not RetroArch's loader or audio device | Load the core and `demo.vsimg`; press Left/Right (player moves), RetroPad B (labeled "A"; collects), Start (restarts); expect audio cues and no A/V drift |

## Security Domain

`security_enforcement` is `true` (ASVS level 1). The new untrusted surface is the frontend's input callbacks and the test's WAV fixture; both are bounded.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | No | No accounts or sessions. |
| V3 Session Management | No | No session state. |
| V4 Access Control | No | No principals or permissions. |
| V5 Input Validation | Yes | Input values are reduced to the 13 known bits via the fixed table; the mask is `& 0x1fff`; the audio read capacity is 256 and the run buffer is bound-checked at 526; timestamps come from the machine, not the frontend. |
| V6 Cryptography | No | No cryptography. |

### Known Threat Patterns for the libretro wrapper stack

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Malicious/buggy frontend input callback | Tampering | Only known RetroPad IDs are queried; nonzero is one bit; the mask is bounded; no frontend value is used as an index or length. |
| Audio buffer overflow | Tampering | Fixed 526-frame buffer, `frames <= 256` per read, explicit `g_audio_run_frames + frames > 526` check. |
| Unbounded run / hang | DoS | 4,096-tick chunks, 269,312-tick runs, no wall-clock calls; a stalled guest stops early. |
| Callback reentrancy or lifetime | Tampering | Callbacks are invoked synchronously from `retro_run`; the audio buffer is static and consumed before the next run. |
| Malformed WAV fixture | Tampering | Test-only input; bounded read, RIFF/WAVE check, fixed data size, `memcmp` length from the parsed chunk. |
| Capability spoofing | Repudiation | Every unsupported call returns the documented refusal; the `.info` matches; no fake save state. |

## Sources

### Primary (HIGH confidence)

- `include/virtuasaturn/core.h:12,16-17,42-48,374-378,396-404,653-660,705-722` — tick cap, input capacity/mask, audio cadence/FIFO, S16 format, audio capability, input bit order and scheduling contract, audio drain contract.
- `src/core.c:520-576` — `clear_execution_state` resets ticks/input and the SCSP; `src/core.c:1103-1126` audio read; `:2176-2193` input schedule; `:2432-2448` terminal wait; `:2502-2504` FIFO preflight; `:2521-2538` event application; `:2598-2600` result totals.
- `src/scsp.c:188-226` — render/carry/overflow/pending/first-frame-id/drain.
- `src/libretro.c:22-66,123-193,229-242,367-413,420-460` — Phase 44 wrapper, descriptors, drain/discard, advance, run, reset, capabilities.
- `tests/libretro_smoke.c:151-177,298-372,430-454,595-665,766-774` — callbacks, reference advance, drain control, lockstep, existing capability checks.
- `tests/fixtures/audio-four-cell-game/program.s:155-215,222-295,302-338` — demo SMPC poll, decode, rules, record, addresses.
- `src/headless.c:77-87,1289-1320,1605-1620,1699-1777` — WAV label/header, button scheduling, per-chunk drain.
- `third_party/libretro/libretro.h:347-386,537-551,9695-9713,9788-9817` — RetroPad IDs, memory IDs, audio callback contracts, input callbacks.
- `.planning/research/libretro-core/RESEARCH.md:230-267,271-332` — audio rate correction, mapping table, sampling/scheduling rules.
- `docs/audio-profile.md:87-89` — WAV header rate is a playback convention; no 44.1 kHz output timing.
- `docs/qualification.md:2423-2445` — headless WAV path bounds.
- `docs/libretro-core.md:1-17,91-148` — Phase 44 behavior and limits to update.
- `virtuasaturn_libretro.info:14-27` — capability flags and the description to update.
- `45-CONTEXT.md` — locked decisions and test recipe.

### Secondary (MEDIUM confidence)

- None used. No external web source was consulted; the phase's facts are in-repo or pinned by the project memo.

### Tertiary (LOW confidence)

- None.

### In-session probe (observation, not hardware truth)

- A local C probe linked `build/headless/libvirtuasaturn.a`, loaded `tests/fixtures/audio-four-cell-game/demo.vsimg`, scheduled one logical event per frame at the current tick, advanced 269,312 ticks in 4,096-tick chunks, drained after each chunk, and read `0x06020400`. It produced the record progression above, 66 advance calls and 526 audio frames per run.
- The same probe ran 3,590 frames (966,830,080 ticks, 1,888,340 audio frames) in 34.6 s wall time on the local macOS host.
- A second probe produced the 16-frame WAV through the headless CLI and the same sequence through the per-run schedule; the 33,664-byte PCM streams were byte-identical.
- A third probe confirmed the 2-byte SLEEP image (`{0x00,0x1B}`) consumes 1 tick and stops `WAITING_FOR_INTERRUPT` with 0 audio frames, and the 2-byte zero image consumes 1 tick and stops `GUEST_FAULT` with 0 frames.

## Adversarial review of the material choices

| Choice | Attack | Disposition |
|--------|--------|-------------|
| Schedule one event every run (CONTEXT) rather than only on mask change (memo) | A waiting guest advances 1 tick per run while an event is pending because `terminal_waiting` requires `input_count == 0`; the frontend still advances a video frame, so the guest can underrun by design. | Accept: the CONTEXT rule is locked; the demo never waits; document the stalled-guest consequence. The alternative would leave the machine at 0 ticks and still underrun. |
| 60-second soak inside the existing smoke | 966,830,080 ticks may exceed a 60 s timeout under QEMU. | Accept with `TIMEOUT 300`; fall back to a second test with its own timeout if measured too slow. |
| Committed WAV fixture | Another binary artifact; drift if the machine or writer changes. | Accept with a SHA-256 pin and provenance; the alternative (exec the CLI) adds Docker target and process handling. |
| Bit-exact PCM comparison | "Resampled" wording in CONTEXT. | Accept: the WAV is an un-resampled machine stream; bit-exact is the strongest check. Document the label arithmetic. |
| Reference instance as the record oracle | The reference is the same machine, so it is not independent of the machine; it only proves the wrapper reproduces the intended logical stream. | Accept with the test's literal RetroPad-ID expectations and descriptor table as the independent anchors; the frame equality transfers the record assertion to the core. |
| Nine bits covered only by descriptors and negative alias checks | A wrong bit position among X/Y/Z/L/R could pass. | Accept for Phase 45 (CONTEXT names only Left/Right/A/Start); document the observation limit; a mask-echo fixture is future work. |

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — no new dependencies; all components read in-repo.
- Architecture: HIGH — the wrapper, machine contracts and Phase 44 flow were read; the input/audio behavior was probe-confirmed.
- Demo semantics: HIGH — source lines quoted and probe-confirmed; still emulator observation, not hardware truth.
- WAV comparison: HIGH — the per-run schedule and the headless schedule produced byte-identical PCM in-session.
- Timing/timeout: MEDIUM — 34.6 s native measured; the Docker/QEMU factor is an estimate.
- Coverage of the nine non-observable buttons: HIGH on the source facts, but the test coverage is intentionally partial.

**Research date:** 2026-12-11
**Valid until:** 30 days for the stable contracts (machine API, libretro ABI, demo image). Re-check if `src/core.c`, `src/scsp.c`, `src/libretro.c`, `src/headless.c`, `demo.vsimg` or the vendored `libretro.h` changes.
