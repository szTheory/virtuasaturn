# Phase 45: Input and audio - Pattern Map

**Mapped:** 2026-12-10
**Files analyzed:** 8 (6 modified, 2 new; 1 new file implied by the validation plan)
**Analogs found:** 8 / 8 (2 exact self-analogs, 2 exact sibling analogs, 2 role-match, 2 exact)

All analog paths below are git-tracked source (verified with `git ls-files -- <path>`). No gitignored mirror paths are named. Do not modify `src/core.c`, `src/scsp.c`, the other deterministic machine sources, or `scripts/check.py`.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `src/libretro.c` (modify) | adapter / wrapper service | request-response + streaming (audio) + event scheduling | itself (Phase 44 wrapper) + `src/headless.c` | exact |
| `tests/libretro_smoke.c` (modify) | test (dlopen integration harness) | request-response, batch | itself (Phase 44 smoke) + lockstep reference instance | exact |
| `CMakeLists.txt` (modify) | config / build registration | batch (configure-time) | existing `libretro_smoke` block + `core_determinism_lint` block | exact |
| `tests/fixtures/audio-four-cell-game/reference-16-frame.wav` (new) | fixture (binary test data) | file-I/O | `tests/fixtures/audio-four-cell-game/demo.vsimg` | role-match |
| `tests/fixtures/audio-four-cell-game/REFERENCE-WAV-PROVENANCE.md` (new) | docs / provenance | static | `tests/fixtures/audio-four-cell-game/DEMO-VSIMG-PROVENANCE.md` | exact |
| `tests/libretro_determinism_scan.py` (new, implied) | test (source scan) | batch, file-I/O | `tests/core_determinism_lint.py` | role-match |
| `docs/libretro-core.md` (modify) | docs | static | itself (Phase 44 sections) | exact |
| `virtuasaturn_libretro.info` (modify) | config / metadata | static | itself | exact |

**Why the implied scan script:** the CONTEXT test recipe requires asserting "no wall-clock sleep"; a compiled C smoke cannot scan its own source, and RESEARCH Wave 0 recommends "the deterministic-source scan (no sleep/clock calls) as a CTest `-P` script or a Docker step". Planner may fold this into the Docker recipe instead of a new script, but the pattern is recorded here so the assertion has an owner.

---

## Pattern Assignments

### `src/libretro.c` (adapter / wrapper service, request-response + streaming)

**Analog:** itself (Phase 44 wrapper) + `src/headless.c` (input scheduling and per-chunk drain).

**Imports and constants** (`src/libretro.c:13-28`):
```c
#include "libretro.h"

#include "virtuasaturn/core.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define VS_LIBRETRO_WIDTH 320U
#define VS_LIBRETRO_HEIGHT 224U
#define VS_LIBRETRO_PITCH (VS_LIBRETRO_WIDTH * 2U)
#define VS_LIBRETRO_FPS 59.83
#define VS_LIBRETRO_SAMPLE_RATE (526.0 * VS_LIBRETRO_FPS)
/* One synthetic video frame budget: 65 * 4,096 + 3,072 ticks. */
#define VS_LIBRETRO_TICKS_PER_FRAME UINT64_C(269312)
```

**Static state and report-once flag** (`src/libretro.c:30-49`): the existing callback pointers (`g_input_poll`, `g_input_state`, `g_audio_sample`, `g_audio_sample_batch`) are already stored. Add the input/audio bookkeeping next to `g_faulted` / `g_copy_reported`:
```c
static int g_faulted;
static int g_copy_reported;
static char g_message[96];

static uint16_t g_frame[VS_LIBRETRO_WIDTH * VS_LIBRETRO_HEIGHT];
```
Recommended additions (from RESEARCH Pattern 1/2): `g_total_ticks`, `g_last_scheduled_tick`, `g_have_scheduled`, `g_input_reported`, `g_audio_run[526*2]`, `g_audio_run_frames`, `g_audio_reported`.

**Descriptor table already encodes the mapping** (`src/libretro.c:51-66`). Saturn A is RetroPad `B` (id 0), not RetroPad A:
```c
static struct retro_input_descriptor g_input_descriptors[] = {
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_UP, "Up"},
    ...
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_B, "A"},
    {0U, RETRO_DEVICE_JOYPAD, 0U, RETRO_DEVICE_ID_JOYPAD_A, "B"},
    ...
    {0U, 0U, 0U, 0U, NULL}
};
```
Planner may keep this array and add a parallel `g_pad_map` (id, saturn_bit, label) that drives the 13 mask queries, or derive the mask from the same 13 triples. Keep the existing `SET_INPUT_DESCRIPTORS` call at `:78`.

**Existing drain to replace** (`src/libretro.c:123-142`): the Phase 44 discard is the exact seam. Replace the discard body with append-to-run-buffer, preserving the all-or-nothing read loop shape:
```c
static int drain_audio_fifo(void)
{
    static int16_t drain[VS_AUDIO_READ_FRAMES_PER_CALL * 2U];

    for (;;) {
        vs_audio_read_info info;

        if (vs_instance_audio_read(g_instance, drain, VS_AUDIO_READ_FRAMES_PER_CALL, &info) != VS_OK) {
            return 0;
        }
        if (info.frames == 0U) {
            return 1;
        }
        if (info.frames < VS_AUDIO_READ_FRAMES_PER_CALL) {
            return 1;
        }
    }
}
```
The append must bound-check `g_audio_run_frames + info.frames > 526` and `memcpy(&g_audio_run[g_audio_run_frames * 2U], drain, info.frames * 4U)`.

**Advance loop keeps the per-chunk drain seam** (`src/libretro.c:144-193`). Update `g_total_ticks` from `result.total_ticks` after every `VS_OK` advance (Pitfall 2). Keep the `VS_NOT_READY` drain-then-retry, the guest-fault message, and the `consumed_ticks == 0` early return:
```c
static void advance_frame(void)
{
    uint64_t remaining = VS_LIBRETRO_TICKS_PER_FRAME;

    while (remaining > 0U) {
        const uint64_t chunk = remaining < VS_DIRECT_LOAD_TICKS_PER_CALL ?
            remaining : VS_DIRECT_LOAD_TICKS_PER_CALL;
        vs_advance_result result;
        vs_status status = vs_instance_advance(g_instance, chunk, &result);

        if (status == VS_NOT_READY) {
            if (!drain_audio_fifo()) { return; }
            status = vs_instance_advance(g_instance, chunk, &result);
        }
        if (status != VS_OK) { return; }
        ...
        if (!drain_audio_fifo()) { return; }
        if (result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT) { ... return; }
        ...
    }
}
```

**Per-run flow to extend** (`src/libretro.c:367-391`). The poll already happens first; add poll→mask→schedule before `advance_frame()`, reset `g_audio_run_frames = 0` at the top, and submit once after the loop:
```c
RETRO_API void retro_run(void)
{
    if (g_input_poll != NULL) {
        g_input_poll();
    }
    if (g_instance != NULL && !g_faulted) {
        vs_video_frame_info info;
        vs_status copy_status;

        advance_frame();
        copy_status = vs_instance_copy_video_frame(g_instance, g_rgb555, sizeof g_rgb555, &info);
        ...
    }
    if (g_video_refresh != NULL) {
        g_video_refresh(g_frame, VS_LIBRETRO_WIDTH, VS_LIBRETRO_HEIGHT, VS_LIBRETRO_PITCH);
    }
}
```
Scheduling rule (locked): one `vs_input_event` at `g_total_ticks`, only when `!g_have_scheduled || g_total_ticks > g_last_scheduled_tick`; a refusal reports once via `send_message` and continues (RESEARCH Code Examples).

**Reset bookkeeping** (`src/libretro.c:393-413`): `retro_reset` reloads the image and clears `g_faulted`. Add the input/audio resets here and in `retro_load_game` (`:309-351`), `retro_unload_game` (`:362-365`) and `destroy_content` (`:94-103`) — mandatory per Pitfall 1, because the machine resets `diagnostic_ticks` to 0 and clears its queue.

**Controller port and capability refusals are unchanged** (`src/libretro.c:274-280`, `:420-460`). Keep the truth table; Phase 45 only adds assertions in the smoke:
```c
RETRO_API void retro_set_controller_port_device(unsigned port, unsigned device)
{
    if (port != 0U || device != RETRO_DEVICE_JOYPAD) {
        return;
    }
}
```

**Input/audio contract source of truth** (`include/virtuasaturn/core.h:653-660`, `:705-722`, `:42-48`): absolute timestamps, active-high bits 0..12, all-or-nothing drain, 512-tick cadence, 256-frame FIFO, `VS_AUDIO_READ_FRAMES_PER_CALL = 256`. Read these before editing; do not re-derive them.

---

### `tests/libretro_smoke.c` (test harness, request-response + batch)

**Analog:** itself (Phase 44 smoke) + its lockstep reference instance.

**Callbacks to extend** (`tests/libretro_smoke.c:95-177`): `environment_callback` already captures descriptor count and messages; `audio_sample_callback` and `audio_sample_batch_callback` already count calls. Add frame accounting:
```c
static void audio_sample_callback(int16_t left, int16_t right)
{
    (void)left;
    (void)right;
    ++g_audio_samples;
}

static size_t audio_sample_batch_callback(const int16_t *data, size_t frames)
{
    (void)data;
    ++g_audio_batch_calls;
    return frames;
}
```
Extend `input_state_callback` (`:170-177`) to return the test's current synthetic pad mask and to count queries. It currently ignores everything and returns 0. The query shape is `(0, RETRO_DEVICE_JOYPAD, 0, id)`.

**Reference instance pattern** (`tests/libretro_smoke.c:595-599`): the test links `libvirtuasaturn.a` and keeps a second machine in lockstep. This is the oracle for the demo record at WorkRAM-H `0x06020400` because the libretro ABI exposes no guest memory:
```c
CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &reference) == VS_OK);
CHECK(reference != NULL);
CHECK(vs_instance_load_direct(reference, g_fixture, g_fixture_size,
                              VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                              VS_DIRECT_LOAD_DEFAULT_ADDRESS) == VS_OK);
```

**Reference drain and advance** (`tests/libretro_smoke.c:298-372`): reuse `reference_drain` and `reference_advance_frame` verbatim to keep the reference in lockstep; add `vs_instance_read_memory(reference, 0x06020400, ...)` after each step to read the record (magic `0x56534747`, then +4=1, +8=cell, +12=tokens, +16=count, +20=win, +24=prev, +28=publish count — `tests/fixtures/audio-four-cell-game/program.s:302-338`).

**Counter reset helper** (`tests/libretro_smoke.c:456-463`): add `g_audio_frames` (sum of batch frame args), `g_input_state_calls`, and per-run reset of the test's pad mask. Note Phase 44 currently asserts zero audio (`:612-615`); Phase 45 inverts these:
```c
    /* Phase 44 drains and discards ... until Phase 45 wires it up. */
    CHECK(g_audio_samples == 0U);
    CHECK(g_audio_batch_calls == 0U);
```
Replace with one batch call and exactly 526 frames per healthy run; 0 calls for the SLEEP/zero-image early stops.

**Drain negative control** (`tests/libretro_smoke.c:430-454`): keep as-is. It proves why draining once per run fails (33rd advance `VS_NOT_READY`).

**Existing capability checks** (`tests/libretro_smoke.c:766-774`): extend from one memory id to all ids plus a sentinel, pass a real non-NULL buffer to serialize, and keep cheats no-op:
```c
CHECK(p_retro_serialize_size() == 0U);
CHECK(!p_retro_serialize(NULL, 0U));
CHECK(!p_retro_unserialize(NULL, 0U));
CHECK(p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM) == NULL);
CHECK(p_retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM) == 0U);
```

**Args and fixture loading** (`tests/libretro_smoke.c:275-296`, `:476-481`): `load_fixture` bounds-reads and asserts the pinned size; `argc != 3` currently accepts core + demo. Phase 45 adds the WAV and `.info` paths, so update usage/arity and the CMake command together. Load the WAV with the same bounded-regular-file discipline (read header, verify RIFF/WAVE, fixed data size, `memcmp` only the parsed data chunk).

**Demo oracle values** (`tests/fixtures/audio-four-cell-game/program.s:182-202`, `:222-295`): decode tests `0x40` Left, `0x80` Right, `0x08` Start, `0x04` A. The probe progression is in RESEARCH ("Probe observation"): Right 1→2→3, Left 3→2→1→0, A collects tokens 4/8/1 at cells 2/3/0, A at cell 1 is a no-op, three collects set win, Start resets. Press `RETRO_DEVICE_ID_JOYPAD_B` for Saturn A; use `RETRO_DEVICE_ID_JOYPAD_A` as the negative control (Pitfall 8).

**Test-side pacing definitions** (RESEARCH Pattern 2): underrun = a full run submitting fewer than 526 or a later run/advance failing; desync = cumulative frames ≠ 526 × runs or video callbacks ≠ runs. Assert exact integer counts.

---

### `CMakeLists.txt` (config / build registration, batch)

**Analog:** existing `libretro_smoke` block + `core_determinism_lint` block.

**Current smoke registration** (`CMakeLists.txt:1055-1088`): digest-pin the committed demo, register the test, pass core + demo, `TIMEOUT 60`.
```cmake
    if(VS_ENABLE_LIBRETRO AND UNIX AND NOT APPLE)
        set(VS_LIBRETRO_DEMO
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/audio-four-cell-game/demo.vsimg")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${VS_LIBRETRO_DEMO}")
        set(VS_LIBRETRO_DEMO_SHA256
            "0fad450bc8dd9e90bd0aa6d5286a3db01edf69e2e4c2b76e58a460c36d05fa42")
        file(SHA256 "${VS_LIBRETRO_DEMO}" VS_LIBRETRO_DEMO_ACTUAL_SHA256)
        if(NOT VS_LIBRETRO_DEMO_ACTUAL_SHA256 STREQUAL VS_LIBRETRO_DEMO_SHA256)
            message(FATAL_ERROR ...)
        endif()

        add_executable(libretro_smoke tests/libretro_smoke.c)
        target_include_directories(libretro_smoke SYSTEM PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libretro")
        target_link_libraries(libretro_smoke PRIVATE ${CMAKE_DL_LIBS} virtuasaturn)
        add_dependencies(libretro_smoke virtuasaturn_libretro)
        add_test(NAME libretro_smoke COMMAND libretro_smoke
            $<TARGET_FILE:virtuasaturn_libretro> "${VS_LIBRETRO_DEMO}")
        set_tests_properties(libretro_smoke PROPERTIES TIMEOUT 60)
    endif()
```
Phase 45 changes: add the WAV fixture (same `file(SHA256)` pin + `CMAKE_CONFIGURE_DEPENDS` pattern), pass the WAV and `.info` paths to the smoke, and raise `TIMEOUT 60` → `300` (Pitfall 7). If the scan script is added, register it like `core_determinism_lint`.

**Python CTest registration pattern** (`CMakeLists.txt:1007-1011`):
```cmake
    add_test(NAME core_determinism_lint COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/core_determinism_lint.py" ...)
    set_tests_properties(core_determinism_lint PROPERTIES TIMEOUT 15)
```

**Do not** add `libretro_smoke` to `scripts/check.py`; the macOS headless gate stays `VS_ENABLE_LIBRETRO` OFF and unchanged.

---

### `tests/fixtures/audio-four-cell-game/reference-16-frame.wav` (new fixture, file-I/O)

**Analog:** `tests/fixtures/audio-four-cell-game/demo.vsimg` (committed deterministic binary, provenance note, SHA-256 pin).

**Generation recipe** (RESEARCH Code Examples) — run once, commit the bytes:
```sh
./build/headless/virtuasaturn-headless \
  --frame tests/fixtures/audio-four-cell-game/demo.vsimg \
  --profile 5 --ticks 4308992 \
  --wav <out.wav> \
  --input-start 0 --input-step 269312 \
  --buttons 0,0,8,0,32,0,8,0,32,0,4,0,4,0,4,32
```
`4308992 = 16 × 269312`; output is 8,416 frames = 33,664 PCM bytes; file 33,708 bytes. Candidate SHA-256: `fc8a67f54fa09d3faa5597c9d516bbed2bc54ed290fe9af4aae374d0c680f4a5`. Recompute and re-pin if the writer or machine changes.

**WAV writer contract** (`src/headless.c:77-87`, `:1289-1320`): canonical 44-byte RIFF/WAVE header, fmt PCM (1), 2 channels, 16 bits, `FRAME_WAV_RATE 44100` label, then little-endian interleaved S16. The 44.1 kHz label is a playback convention, not the core rate (`docs/audio-profile.md:87-89`); compare PCM bit-exactly, do not resample (Pitfall 6).

**Test-side reading:** bounded read; verify `RIFF`/`WAVE`, `fmt ` PCM 16-bit stereo, `data` size; compare the core's submitted PCM against the data chunk with `memcmp`.

---

### `tests/fixtures/audio-four-cell-game/REFERENCE-WAV-PROVENANCE.md` (new docs, static)

**Analog:** `tests/fixtures/audio-four-cell-game/DEMO-VSIMG-PROVENANCE.md`.

**Provenance structure to copy** (`DEMO-VSIMG-PROVENANCE.md:1-42`): Identity table (bytes, SHA-256, source), Source and recipe, Redistribution. Mirror it:
- Bytes 33,708; SHA-256 pinned; produced from `demo.vsimg` (its own SHA-256) by the headless command above.
- Recipe: exact command, tick count, button sequence; state that the PCM is the machine's own samples, not a synthetic tone.
- Redistribution: project-authored machine output, Apache-2.0, not legal clearance.
- Note the 44.1 kHz header is a playback label over the 512-tick synthetic cadence.

---

### `tests/libretro_determinism_scan.py` (new test, source scan; implied)

**Analog:** `tests/core_determinism_lint.py`.

**Scan token list and shape** (`tests/core_determinism_lint.py:1-46`, `:151`): the existing lint already scans a fixed source list for host facilities. A Phase 45 scan should target `src/libretro.c` only and reject wall-clock/sleep tokens:
```python
HOST_TOKENS = (
    "time(", "clock(", "getenv(", ...,
    "clock_gettime", ...
)
```
For this phase the relevant tokens are `sleep(`, `usleep(`, `nanosleep`, `clock_gettime`, `gettimeofday`, `time(`, and `<unistd.h>`/`<time.h>` includes. Exit non-zero with a message naming the offending line; register as a CTest test (see CMake pattern above) or fold into the Docker step. This closes the CONTEXT "no wall-clock sleep" assertion.

---

### `docs/libretro-core.md` (docs, static)

**Analog:** itself (Phase 44 sections).

**Sections to update:**
- Title and intro (`docs/libretro-core.md:1-17`): replace "Phase 44 limits", "discarding the samples until Phase 45", and "Input scheduling and audio submission land in Phase 45".
- Content and video (`:91-120`): replace the drain/discard sentence (`:103-105`) with the per-chunk drain into the 526-frame buffer and one `retro_audio_sample_batch` submission; state early-stop submits only produced frames and the batch > sample > discard fallback.
- Add a Phase 45 input section: 13-bit mapping table, Saturn A = RetroPad B, one poll per run, one event at the current tick, no wall-clock sleeps, refused schedule reports once.
- Honest limits (`:130-148`): keep no save states/rewind/run-ahead/netplay/cheats/memory; state rewind/run-ahead/netplay follow from absent save-state support; keep `526 * fps` rate and no resampler; document that the demo observes only Left/Right/Start/A and the other nine bits are declared but not guest-observable.
- Note the WAV's 44.1 kHz header is a playback label, not output timing.

**Reference doc for rate language:** `docs/audio-profile.md:87-89`.

---

### `virtuasaturn_libretro.info` (config / metadata, static)

**Analog:** itself.

**Current flags and description** (`virtuasaturn_libretro.info:14-27`): keep `savestate="false"`, `cheats="false"`, `memory_descriptors="false"`, `libretro_saves="false"`, `supports_no_game="false"`, `input_descriptors="true"`. Only the description changes:
```ini
description = "VirtuaSaturn direct-load profile (Phase 44). ... Input and audio submission are not yet wired. ..."
```
Replace with Phase 45 text: input maps the 13 Saturn pad bits to RetroPad and audio submits the machine's own samples; still no retail discs/BIOS/firmware, no save states/rewind/netplay, and the experimental note. Do not invent a new capability field for audio (locked decision).

---

## Shared Patterns

### Bounded untrusted input
**Source:** `src/libretro.c:315-325` (image admission) and `include/virtuasaturn/core.h:16-17`.
**Apply to:** input mask and audio buffer.
```c
#define VS_SHARED_INPUT_CAPACITY ((size_t)16)
#define VS_SHARED_BUTTON_MASK UINT32_C(0x1fff)
```
Mask with `& VS_SHARED_BUTTON_MASK`; query only the 13 known RetroPad ids; never use a frontend value as an index or length. Bound the audio append with `g_audio_run_frames + info.frames > 526`.

### Report-once messages
**Source:** `src/libretro.c:82-92`, `:176-184`, `:380-386`.
**Apply to:** input-schedule refusal and audio overflow/read failure.
```c
static void send_message(const char *text)
{
    struct retro_message message;
    if (g_environment == NULL) { return; }
    message.msg = text;
    message.frames = 180U;
    (void)g_environment(RETRO_ENVIRONMENT_SET_MESSAGE, &message);
}
```
Guard each new report with its own `g_*_reported` flag; never abort the frontend.

### Reset bookkeeping
**Source:** `src/libretro.c:94-103` (`destroy_content`), `:309-351`, `:362-365`, `:393-413`.
**Apply to:** every static added in Phase 45.
Reset `g_total_ticks`, `g_last_scheduled_tick`, `g_have_scheduled`, `g_input_reported`, `g_audio_run_frames`, `g_audio_reported` in `retro_load_game`, `retro_reset`, `retro_unload_game` and `destroy_content`. Omitting this is Pitfall 1 (input silently stops after reset).

### Determinism / no wall clock
**Source:** `tests/core_determinism_lint.py:29-46`; `src/libretro.c:144-147` comment.
**Apply to:** `src/libretro.c` and the new scan.
No `sleep`, `usleep`, `nanosleep`, `clock_gettime`, `gettimeofday`, `time(`, or clock headers. Timestamps come from `result.total_ticks`, never the host.

### Capability honesty
**Source:** `src/libretro.c:420-460`; `virtuasaturn_libretro.info:14-25`.
**Apply to:** all capability paths and the `.info`.
Keep every unsupported call a truthful refusal; add no save-state, rewind, run-ahead or netplay claim. The smoke asserts the `.info` text matches the runtime returns.

### Test oracle: lockstep reference, not guest-memory access
**Source:** `tests/libretro_smoke.c:298-372`, `:595-599`, `:644-665`.
**Apply to:** all behavioral input assertions.
Read the demo record from a second in-process machine (`vs_instance_read_memory` at `0x06020400`) and compare the core's presented RGB565 frame to the reference's frame. Do not add or weaken `retro_get_memory_data` (LIB-07).

### Fixture provenance + digest pin
**Source:** `tests/fixtures/audio-four-cell-game/DEMO-VSIMG-PROVENANCE.md`; `CMakeLists.txt:1063-1076`.
**Apply to:** the new WAV and its note.
Commit deterministic bytes, record SHA-256 + recipe, pin with `file(SHA256 ...)` and `CMAKE_CONFIGURE_DEPENDS`, and fail configure on drift.

---

## No Analog Found

| File | Role | Data Flow | Reason |
|------|------|-----------|--------|
| `tests/fixtures/audio-four-cell-game/reference-16-frame.wav` | fixture | file-I/O | No `.wav` fixture exists in the repository; the closest analog is the committed `demo.vsimg` (binary + provenance + digest pin). Use the RESEARCH generation recipe and `src/headless.c:1289-1320` for the header shape. |

Everything else has an exact or role-match analog.

## Metadata

**Analog search scope:** `src/`, `tests/`, `docs/`, `include/`, `third_party/libretro/`, `CMakeLists.txt`, fixture provenance files.
**Files scanned:** `src/libretro.c`, `tests/libretro_smoke.c`, `src/headless.c` (targeted), `include/virtuasaturn/core.h` (targeted), `CMakeLists.txt` (targeted), `docs/libretro-core.md`, `docs/audio-profile.md` (targeted), `virtuasaturn_libretro.info`, `tests/core_determinism_lint.py`, `tests/fixtures/audio-four-cell-game/{DEMO-VSIMG-PROVENANCE.md,manifest.json,program.s}` (targeted), `third_party/libretro/libretro.h` (targeted).
**Tracked-source gate:** all named analog paths verified with `git ls-files -- <path>`.
**Pattern extraction date:** 2026-12-10
