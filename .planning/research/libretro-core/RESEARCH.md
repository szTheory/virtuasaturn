# VirtuaSaturn as a libretro core (RetroArch / Steam Deck / Linux x86_64)

**Prepared:** 2026-12-10. Read-only research: no build, test, source edit or
publication. Labels: [S] explicit in a cited source, [O] repo observation,
[I] inference or model policy, [U] unknown.

## Decision summary

| Decision | Choice | Why |
|---|---|---|
| Core shape | New `src/libretro.c` wrapper linked against the existing static `virtuasaturn` library; build a Linux x86_64 `virtuasaturn_libretro.so` | The machine is already a clean C17 library with copied outputs. The wrapper owns format conversion, host input and pacing; the machine is untouched. [O: `CMakeLists.txt:29`, `include/virtuasaturn/core.h`] |
| Machine profile | `VS_PROFILE_DIRECT_LOAD_AUDIO` (profile 5) only | It is the only profile that provides both video and audio. Profiles 6-9 have better graphics but explicitly report `audio_available=0`; profile 5 is built on profile 4 graphics plus the SCSP stream. [O: `src/core.c:115`, `src/core.c:798`] |
| Pixel format | `RETRO_PIXEL_FORMAT_RGB565` | Recommended for 16-bit cores and widely available. The source is BGR555 big-endian, so RGB565 needs one field repack per pixel. XRGB8888 needs a 5-to-8 expansion and 32-bit writes. Conversion stays in the wrapper. [S: `libretro.h` `enum retro_pixel_format`] |
| Audio | S16 stereo, native endian, interleaved; declare the rate implied by the ticks-per-frame policy, default `526 * fps`, not 44,100 Hz | One 269,312-tick video frame produces exactly 526 audio frames (269,312 / 512). At the Saturn NTSC nominal 59.83 fps that is 31,470.58 Hz. Declaring 44,100 makes RetroArch expect ~737 frames per video frame and underrun by ~28.6%. [O: `src/scu.h:28`, `core.h:42`; S: `libretro.h` `retro_audio_sample_batch_t`] |
| Content | Custom `.vsimg` raw direct-load image, maximum 65,536 bytes, even size, load and entry at `0x06004000` | The machine starts at a WorkRAM-H image, not a BIOS reset vector. `.cue/.bin/.chd` cannot work without a CD block, BIOS/IPL and boot path. [O: `core.h:11,13`, `src/core.c:1226-1252`] |
| Save states | `retro_serialize_size()` returns 0; serialize/unserialize return false | The public snapshot API is explicitly unimplemented (`VS_UNSUPPORTED`). Returning a fake size would enable broken rewind/run-ahead/netplay. [O: `core.h:607-616`] |
| Memory/cheats | `retro_get_memory_data` NULL, `retro_get_memory_size` 0; cheat calls no-ops | There is no stable public pointer to guest RAM, and copying a snapshot would not make cheats work. Honest absence beats a fake map. [O: `core.h:672-675`] |
| Packaging | `.so` + `virtuasaturn_libretro.info` + `LICENSE`/`NOTICE` + MIT notice for `libretro.h` | Manual install is the fastest route; buildbot/Online Updater inclusion is a later distribution step. [S: libretro docs, download-cores] |
| Milestone | 4 phases, roughly 900-1,100 lines of wrapper/CMake/info plus a smoke test | Phase 1 API skeleton, Phase 2 content/video, Phase 3 input/audio, Phase 4 packaging/release truth. |

RetroArch supplies the Linux window, audio device, controller mapping and
frame pacing, so the libretro core is also the shortest path to a Linux
host: no separate SDL/GTK window and audio layer is needed. The wrapper is the
only new host code.

**The one correction to the brief:** the core's samples are S16 stereo, but the
44.1 kHz figure is a WAV playback label, not the model's cadence. The project
already records this: "The WAV header rate 44100 is a playback convention, not
hardware or tick timing. The cadence is the synthetic 512 ticks per frame."
[O: `docs/qualification.md:889-890`; `docs/audio-profile.md:89`]. A libretro
core that declares 44,100 without resampling will be fed ~737 frames per video
frame while producing 526, and will underrun by design. See section 2.

---

## 1. The libretro API surface

### 1.1 All 25 symbols are mandatory exports

The libretro API is a flat C ABI. The official header declares the functions
below; the official core-development guide describes the lifecycle. More
strictly, RetroArch's loader resolves every symbol in its `CORE_SYMBOLS` macro
with `dylib_proc` and calls `retroarch_fail(1)` if any is missing. A core that
omits even a "do nothing" function will not load. [S:
`libretro.h`; S: libretro docs, *Developing Cores*; S: RetroArch
`runloop.c`, `CORE_SYMBOLS`]

| Symbol | Required behavior in this core |
|---|---|
| `retro_init` | Zero wrapper globals; do not create the machine yet. |
| `retro_deinit` | Unload any loaded game, clear callbacks and buffers. |
| `retro_api_version` | Return `RETRO_API_VERSION` (1). |
| `retro_get_system_info` | Fill static strings; callable before `retro_init`. |
| `retro_get_system_av_info` | Fill geometry/timing; only valid after a successful `retro_load_game`. |
| `retro_set_environment` | Store the frontend callback. |
| `retro_set_video_refresh` | Store the video callback. |
| `retro_set_audio_sample` | Store and ignore; the core uses the batch callback only. |
| `retro_set_audio_sample_batch` | Store and use. |
| `retro_set_input_poll` | Store and call once per `retro_run`. |
| `retro_set_input_state` | Store and use. |
| `retro_set_controller_port_device` | Accept `RETRO_DEVICE_JOYPAD` for port 0; ignore other devices. |
| `retro_load_game` | Validate `.vsimg`, create profile 5, load the image, set pixel format and input descriptors. |
| `retro_unload_game` | Destroy the machine and clear loaded state. |
| `retro_run` | Poll input, schedule it, advance one video frame, drain audio, convert and present one frame. |
| `retro_reset` | Reset the machine and reload the stored image (a hard reset, which the header permits). |
| `retro_serialize_size` | Return 0 (unsupported). |
| `retro_serialize` | Return false. |
| `retro_unserialize` | Return false. |
| `retro_get_memory_data` | Return NULL. |
| `retro_get_memory_size` | Return 0. |
| `retro_cheat_reset` | No-op. |
| `retro_cheat_set` | No-op. |
| `retro_load_game_special` | Return false (no subsystems). |
| `retro_get_region` | Return `RETRO_REGION_NTSC`. |

### 1.2 What is optional

Only behavior is optional, not the export. The guide says serialization is
optional and `retro_serialize_size` should return 0 when unsupported; the
header marks `retro_load_game_special` as only necessary for subsystem-capable
cores; memory and cheat functions may return NULL/0 or do nothing. The core
must still export them. [S: libretro docs, *Developing Cores*; S: `libretro.h`
declarations for `retro_load_game_special`, `retro_serialize_size`,
`retro_get_memory_data`, `retro_cheat_reset`]

### 1.3 Callback rules that shape the wrapper

- `retro_run` must call the video callback **exactly once** per call and the
  input-poll callback **at least once**. [S: libretro docs, *Developing Cores*;
  S: `libretro.h` `retro_run`]
- Use only one of the two audio callbacks. This core uses
  `retro_audio_sample_batch`. [S: `libretro.h`
  `retro_audio_sample_batch_t`]
- `retro_get_system_info` must return statically allocated data.
  `retro_get_system_av_info` is queried after a valid load; the frontend does
  not guarantee the output struct is zeroed, so the core must fill every field.
  [S: `libretro.h` `retro_get_system_info`, `retro_get_system_av_info`]
- Cores are single-instance; global state is allowed. No thread-safety
  guarantees exist. [S: libretro docs, *Developing Cores*]
- The frontend paces the core. Do not use `sleep()` or wall-clock time inside
  `retro_run`; the frontend handles fast-forward, slow-motion and pause.
  [S: libretro docs, *Developing Cores*]

---

## 2. Pixel and audio formats

### 2.1 Source format

`vs_instance_copy_video_frame` publishes 320x224 packed RGB555 in **big-endian
byte order**, 640 bytes per row, bit 15 clear, fields `B[14:10]`, `G[9:5]`,
`R[4:0]`. This is Saturn BGR555, not libretro's `0RGB1555` (which is
`0 RRRRR GGGGG BBBBB`). [O: `core.h:260-263`, `core.h:691-704`; O:
`src/headless.c:1176-1190`]

`vs_instance_audio_read` publishes signed 16-bit native-endian interleaved
left/right, 4 bytes per frame. This is exactly what
`retro_audio_sample_batch_t` expects. No sample conversion is needed on
x86_64. [O: `core.h:374-378`, `core.h:719-722`; S: `libretro.h`
`retro_audio_sample_batch_t`]

### 2.2 Pixel format choice: RGB565, not XRGB8888

`libretro.h` recommends RGB565 "if 16-bit pixels are desired, as it is
available on a variety of devices and APIs"; `0RGB1555` is deprecated; XRGB8888
is 32-bit. [S: `libretro.h` `enum retro_pixel_format`]

Conversion cost per 71,680-pixel frame:

| Format | Work per pixel | Bytes/frame | Verdict |
|---|---|---:|---|
| `0RGB1555` | Swap the 5-bit red and blue fields; bit 15 stays 0 | 143,360 | Absolute minimum conversion, but deprecated. Use only as a fallback if the frontend rejects RGB565. |
| `RGB565` | Swap red/blue fields and expand green 5→6 | 143,360 | **Recommended.** Same bytes as the source, no row padding, widely supported. |
| `XRGB8888` | Swap, expand 5→8 with bit replication, write 32 bits | 286,720 | Most work and double bandwidth. Not justified. |

RGB565 conversion, wrapper-side:

```c
static void bgr555be_to_rgb565(const uint8_t *src, uint16_t *dst, size_t pixels)
{
    size_t i;
    for (i = 0; i < pixels; ++i) {
        uint16_t w = (uint16_t)(((uint16_t)src[2 * i] << 8) | src[2 * i + 1]);
        uint16_t r5 = (uint16_t)(w & 0x1F);
        uint16_t g5 = (uint16_t)((w >> 5) & 0x1F);
        uint16_t b5 = (uint16_t)((w >> 10) & 0x1F);
        uint16_t g6 = (uint16_t)((g5 << 1) | (g5 >> 4));
        dst[i] = (uint16_t)((r5 << 11) | (g6 << 5) | b5);
    }
}
```

Fallback if `RETRO_ENVIRONMENT_SET_PIXEL_FORMAT` rejects RGB565:

```c
/* 0RGB1555 target: R[14:10], G[9:5], B[4:0], bit 15 clear. */
dst[i] = (uint16_t)((w & 0x03E0) | ((w & 0x7C00) >> 10) | ((w & 0x001F) << 10));
```

The conversion belongs in `src/libretro.c`, not in `core.c`/`vdp2.c`. The
machine's RGB555_BE contract is public and is asserted by the existing frame
tests; changing it would break the API and the evidence. [O:
`core.h:260-263`; O: `tests/frame_artifact_contract.c`]

`retro_video_refresh_t` takes a byte pitch, so pass `640` (320 × 2). The RGB565
buffer is `uint16_t[320 * 224]`; no row repacking is needed. [S: `libretro.h`
`retro_video_refresh_t`]

### 2.3 Frame geometry and pacing

- `base_width=320`, `base_height=224`, `max_width=320`, `max_height=224`.
- `aspect_ratio=0.0f` derives 320/224 (square pixels), matching the existing
  AppKit host, which scales by `min(width/320, height/224)`. Users can choose
  4:3 in RetroArch if they prefer TV geometry. [O:
  `src/host/macos/appkit_host.m:320-321`]
- Advance exactly `269312` synthetic ticks per `retro_run` (the model's raster
  frame). This is a presentation quantum, not hardware timing. [O:
  `src/scu.h:28`]
- Declare `fps = 59.83`, the Saturn NTSC nominal recorded in the project's
  research (Beetle Saturn documents 59.83 Hz NTSC / 49.92 Hz PAL). This is a
  presentation convention; the machine's time is synthetic. [O:
  `.planning/bootstrap/EMULATOR-DNA.md:63`; S: Beetle Saturn docs]
- `vs_instance_advance` refuses a budget above `4096` ticks, so the wrapper
  must loop: 65 chunks of 4096 plus one of 3072 = 269,312 ticks. [O:
  `core.h:12`, `src/core.c:2493`]

```c
info->geometry.base_width  = 320;
info->geometry.base_height = 224;
info->geometry.max_width   = 320;
info->geometry.max_height  = 224;
info->geometry.aspect_ratio = 0.0f;
info->timing.fps           = 59.83;
info->timing.sample_rate   = 526.0 * 59.83; /* 31,470.58 Hz */
```

Frame duplication: `vs_instance_copy_video_frame` returns the latest completed
composition, or `VS_NOT_READY` before the first one. Keep the previous RGB565
buffer and present it again when no new frame is available; initialize it to
black so the first `retro_run` always has a valid buffer. This satisfies the
"exactly one video callback per run" rule without relying on
`RETRO_ENVIRONMENT_GET_CAN_DUPE`. [O: `core.h:691-704`; S: libretro docs,
*Developing Cores*]

The guest's composition cadence is not tied to the 269,312-tick budget. If the
guest composes more than once per budget, present the latest frame and drop the
intermediate ones; if it composes less often, duplicate. That is normal
libretro behavior, but it means the demo's visible animation rate follows the
guest loop, not the frontend's 59.83 Hz. Do not try to advance until a new
composition every run; that would break the fixed audio cadence.

Use fixed static buffers: 143,360 bytes for the RGB555 source, 143,360 bytes
for the RGB565 destination and at least 526 frames (2,104 bytes) for audio.
No per-frame allocation is needed, and static buffers keep the wrapper simple
and deterministic.

**Tick-rate policy (material):** the model has no hardware-derived
tick-to-wall-clock mapping. The AppKit host advances 65,536 ticks per 60 Hz
callback (about 3.93M ticks/s) and underruns audio by design. The
269,312-ticks-per-59.83-fps choice is about 16.1M ticks/s, 4.1x faster, so the
authored demo's guest loop and motion will run about 4.1x faster than in the
AppKit host, while the audio rate is 31,470.58 Hz rather than the 44.1k WAV
label. This is a presentation policy, not a correctness claim. If the owner
prefers the AppKit host's game speed, use 65,536 ticks per 59.83 fps and declare
7,680 Hz; video will duplicate more and audio pitch will be lower. Pick one
policy, document it in the release notes, and keep the declared rate equal to
`(ticks_per_frame / 512) * fps`. [O: `src/host/macos/appkit_host.m:538-554`;
O: `docs/audio-profile.md:89`]

### 2.4 Audio rate: the critical correction

One video frame is 269,312 ticks; the audio model produces one stereo frame per
512 ticks. Therefore the core produces exactly `269312 / 512 = 526` audio
frames per `retro_run`, independent of the declared rate. [O:
`src/scu.h:28`, `core.h:42`]

At `fps = 59.83`, the true rate is:

```
sample_rate = 526 * 59.83 = 31,470.58 Hz
```

If the core instead declares `sample_rate = 44,100`, RetroArch expects
`44100 / 59.83 = 737.09` frames per video frame. The core supplies 526, a
28.6% shortfall, so the frontend will underrun and audio will not stay in sync.
The project's WAV writer labels 44,100 as a playback convention and explicitly
claims no 44.1 kHz output timing. [O: `docs/qualification.md:889-890`; O:
`docs/audio-profile.md:89`]

**Recommendation for v0.1:** declare the derived rate `526 * fps` and let
RetroArch resample to the device rate. This is honest, requires no DSP code,
and keeps A/V sync. If 44.1 kHz is a hard product requirement, add a wrapper
resampler as a separate phase: consume 526 input frames per video frame and
emit `44100 / fps` output frames with a phase accumulator and linear
interpolation. Do not declare 44,100 without that resampler.

`retro_system_timing.sample_rate` is a `double`, so a non-integer rate is
valid. [S: `libretro.h` `struct retro_system_timing`]

Implementation detail: each 4,096-tick advance produces at most 8 audio frames
(`(512 - 1 + 4096) / 512 = 8`). After every advance, call
`vs_instance_audio_read` with a capacity of at least 256 frames (the FIFO
capacity; a smaller capacity than the pending count is refused), append to a
run buffer of at least 526 frames, and call `retro_audio_sample_batch` once for
the frame. Do not advance the full 269,312 ticks in one call: the FIFO
preflight will return `VS_NOT_READY` once pending plus worst-case new frames
exceed 256. [O: `core.h:43-44`, `core.h:719-722`; O: `src/core.c:2493`]

---

## 3. Input mapping

### 3.1 SMPC pad bits

The public input contract is a logical active-high 13-bit mask:
Up, Down, Left, Right, Start, A, B, C, X, Y, Z, L, R at bits 0..12. Profiles
3-9 snapshot it at SMPC COMREG issue, before the next tick's CPU work. [O:
`core.h:16-17`, `core.h:657-660`; O: `src/core.c:1419`]

### 3.2 Standard Saturn-to-RetroPad mapping

Both Beetle Saturn and Yabause use this convention; follow it so users' muscle
memory and RetroArch autoconfig work. [S: Yabause docs, *Joypad* table]

| Saturn | Logical bit | RetroPad ID | Value |
|---|---:|---|---:|
| Up | 0 | `RETRO_DEVICE_ID_JOYPAD_UP` | 4 |
| Down | 1 | `RETRO_DEVICE_ID_JOYPAD_DOWN` | 5 |
| Left | 2 | `RETRO_DEVICE_ID_JOYPAD_LEFT` | 6 |
| Right | 3 | `RETRO_DEVICE_ID_JOYPAD_RIGHT` | 7 |
| Start | 4 | `RETRO_DEVICE_ID_JOYPAD_START` | 3 |
| A | 5 | `RETRO_DEVICE_ID_JOYPAD_B` | 0 |
| B | 6 | `RETRO_DEVICE_ID_JOYPAD_A` | 8 |
| C | 7 | `RETRO_DEVICE_ID_JOYPAD_R` | 11 |
| X | 8 | `RETRO_DEVICE_ID_JOYPAD_Y` | 1 |
| Y | 9 | `RETRO_DEVICE_ID_JOYPAD_X` | 9 |
| Z | 10 | `RETRO_DEVICE_ID_JOYPAD_L` | 10 |
| L | 11 | `RETRO_DEVICE_ID_JOYPAD_L2` | 12 |
| R | 12 | `RETRO_DEVICE_ID_JOYPAD_R2` | 13 |

The Saturn A/B and X/Y labels are intentionally swapped relative to the
RetroPad letters (Saturn A = RetroPad B, Saturn B = RetroPad A, Saturn X =
RetroPad Y, Saturn Y = RetroPad X); C/Z/L/R go to the shoulders/triggers.
[S: Yabause docs]

### 3.3 Sampling and scheduling

In `retro_run`:

1. Call `input_poll()` once.
2. Query each of the 13 buttons with
   `input_state(0, RETRO_DEVICE_JOYPAD, 0, id)` and build the 13-bit mask.
   Per-button queries are simple and robust; `RETRO_DEVICE_ID_JOYPAD_MASK`
   (256) is an optional one-call optimization. [S: `libretro.h`
   `RETRO_DEVICE_ID_JOYPAD_MASK`, `retro_input_state_t`]
3. If the mask changed, schedule one `vs_input_event` at the current
   `total_ticks` via `vs_instance_schedule_input`. The machine applies it at
   that tick before CPU work. If no event is scheduled, the machine keeps its
   last logical state.
4. Guard the timestamp-uniqueness rule: `schedule_input` rejects duplicate
   timestamps and more than 16 pending events. Track `last_scheduled_tick` and
   skip scheduling if the tick has not advanced. [O: `src/core.c:2176-2193`]

This gives at most one video frame of input latency, which is normal for
libretro. The existing AppKit host uses the same pattern: schedule at
`self.tick`, then advance. [O: `src/host/macos/appkit_host.m:528-535`]

`retro_set_controller_port_device` should accept `RETRO_DEVICE_JOYPAD` and
ignore other device types; the core supports one digital pad only. Call
`RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS` with the labels above so RetroArch's
controller UI is readable. [S: `libretro.h`
`RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS`]

---

## 4. Content loading

### 4.1 Accept a custom `.vsimg`

`retro_load_game` receives `struct retro_game_info`. With
`need_fullpath=false`, the frontend supplies `data`/`size` in memory; `path`
may be NULL. [S: `libretro.h` `struct retro_game_info`,
`struct retro_system_info`]

`retro_get_system_info` returns static values:

```c
info->library_name     = "VirtuaSaturn";
info->library_version  = "0.1.0";
info->valid_extensions = "vsimg";
info->need_fullpath    = false;
info->block_extract    = false;
```

Validation:

- `game != NULL`, `game->data != NULL`, `game->size > 0`.
- `size <= VS_DIRECT_LOAD_IMAGE_CAPACITY` (65,536).
- `size` even (the loader requires an even image).
- If `game->path` is non-NULL, require a case-insensitive `.vsimg` suffix.
  The size/even checks are the real guard; the suffix check keeps a forced
  `.bin`/`.cue` launch from being mistaken for supported content.
- Load and entry both `VS_DIRECT_LOAD_DEFAULT_ADDRESS` (0x06004000) for v0.1.

Then:

```c
vs_instance_create(VS_PROFILE_DIRECT_LOAD_AUDIO, &g.instance);
vs_instance_load_direct(g.instance, g.image, g.image_size,
                        VS_DIRECT_LOAD_DEFAULT_ADDRESS,
                        VS_DIRECT_LOAD_DEFAULT_ADDRESS);
```

[O: `core.h:11,13`; O: `src/core.c:1226-1252`]

The `.vsimg` is a raw SH-2 WorkRAM-H image, not a Saturn ROM or disc format.
The loader copies it verbatim; the guest reads it as big-endian SH-2 code and
data. It is exactly what the existing `--tracer`/`--frame` paths load. The bundled
demo should be the profile-5 audio four-cell game image built from
`tests/fixtures/audio-four-cell-game/program.s` (build-tree
`fixtures/audio-four-cell-game/program.bin`), renamed `demo.vsimg` for the
release tarball. [O: `src/headless.c:1112-1114`,
`src/headless.c:1679-1681`; O: `CMakeLists.txt:283-294`]

### 4.2 Why `.cue/.bin/.chd` cannot be supported

A Saturn disc image is not a direct-load image:

- The machine boots by copying an image into WorkRAM-H and starting at
  `0x06004000`; there is no BIOS/IPL reset vector, no CD command block, no
  sector-read device, no filesystem and no boot sequence. [O:
  `src/core.c:1226-1252`; O: `src/core.c:740-750` boot route text]
- `vs_instance_media_*` is a host-native authored-block channel for the shared
  diagnostic profile, not a guest CD device; it cannot serve a Saturn program.
  [O: `core.h:591-605`]
- `.cue` is a text track list; `.bin` is raw CD sectors; `.chd` is a
  compressed container requiring a CHD library. None of them gives the guest
  a bootable program without the missing CD/BIOS path.

Declaring `valid_extensions = "vsimg"` and rejecting anything else is the
honest content model. Do not advertise `cue|bin|chd` "for later"; RetroArch
will offer the core for those files and users will get a guest fault. If a
`.bin` fallback is desired for developer convenience, make it an explicit
advanced option, not a supported extension.

---

## 5. Build and packaging

### 5.1 CMake target

Add a `VS_ENABLE_LIBRETRO` option (default OFF) and a shared target:

```cmake
option(VS_ENABLE_LIBRETRO "Build the libretro core" OFF)
if(VS_ENABLE_LIBRETRO)
    if(NOT UNIX)
        message(FATAL_ERROR "The libretro core target requires a Unix-like host")
    endif()
    # The static archive must be position-independent to link into a .so.
    set_target_properties(virtuasaturn PROPERTIES POSITION_INDEPENDENT_CODE ON)

    add_library(virtuasaturn_libretro SHARED src/libretro.c)
    target_link_libraries(virtuasaturn_libretro PRIVATE virtuasaturn)
    target_include_directories(virtuasaturn_libretro SYSTEM PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/libretro")
    target_compile_options(virtuasaturn_libretro PRIVATE -fvisibility=hidden)

    set_target_properties(virtuasaturn_libretro PROPERTIES
        PREFIX ""
        OUTPUT_NAME "virtuasaturn_libretro")

    if(UNIX AND NOT APPLE)
        target_link_options(virtuasaturn_libretro PRIVATE
            "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/src/libretro.map")
    endif()

    install(TARGETS virtuasaturn_libretro LIBRARY
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/libretro")
    install(FILES virtuasaturn_libretro.info
        DESTINATION "${CMAKE_INSTALL_DATADIR}/libretro/info")
endif()
```

Notes:

- `PREFIX ""` is required: RetroArch expects the file to be named
  `virtuasaturn_libretro.so`, not `libvirtuasaturn_libretro.so`.
- Do not set `SOVERSION`: a versioned `libvirtuasaturn_libretro.so.0` plus
  symlink complicates manual install. CMake's default SONAME for the unversioned
  shared object is `virtuasaturn_libretro.so`; verify with `readelf -d`.
- `POSITION_INDEPENDENT_CODE ON` on the static library is the smallest change;
  the alternative is a separate PIC object library shared by the static and
  shared targets. Without PIC, x86_64 linking fails with
  `relocation R_X86_64_32S ... can not be used when making a shared object`.
- The version script should export only the 25 `retro_*` symbols and hide
  `vs_*` internals:

```ld
{
  global:
    retro_init; retro_deinit; retro_api_version;
    retro_get_system_info; retro_get_system_av_info;
    retro_set_environment; retro_set_video_refresh;
    retro_set_audio_sample; retro_set_audio_sample_batch;
    retro_set_input_poll; retro_set_input_state;
    retro_set_controller_port_device;
    retro_load_game; retro_load_game_special; retro_unload_game;
    retro_run; retro_reset; retro_get_region;
    retro_serialize_size; retro_serialize; retro_unserialize;
    retro_get_memory_data; retro_get_memory_size;
    retro_cheat_reset; retro_cheat_set;
  local:
    *;
};
```

- `RETRO_API` already applies `__attribute__((visibility("default")))` on
  GCC/Clang, so definitions must carry it. The version script is the backstop
  for the statically linked `vs_*` symbols. [S: `libretro.h` `RETRO_API`]
- `libretro.h` should be included as a system header (`-isystem`) because the
  project builds with `-Wall -Wextra -Wpedantic -Werror`.

### 5.2 Vendor `libretro.h`

- Copy `libretro.h` from `libretro/libretro-common/include/libretro.h` into
  `third_party/libretro/libretro.h`.
- Keep the MIT header intact. It is Copyright (C) 2010-2024 The RetroArch
  team, MIT. [S: `libretro.h` file header]
- Add `third_party/libretro/LICENSE` with the MIT text and a `README.md` with
  the source URL, commit/tag and retrieval date.
- Add a line to the root `NOTICE`:

```
libretro.h
Copyright (C) 2010-2024 The RetroArch team
MIT License; see third_party/libretro/LICENSE
```

Apache-2.0 and MIT are compatible: MIT is permissive and can be included in an
Apache-2.0 work provided the copyright and permission notice are retained.
Apache-2.0 §4(d) requires the NOTICE file to be included in distributions that
include one; this project already has a NOTICE, so extending it is the correct
obligation. The core `.so` tarball should include `LICENSE`, `NOTICE` and
`third_party/libretro/LICENSE`. The `.info` `license` field should be
`Apache-2.0`; the MIT notice covers the vendored header. No GPL code is linked
into the core.

### 5.3 Reproducible Linux x86_64 build

Use a pinned Debian bookworm (glibc 2.36) builder so the binary runs on newer
SteamOS/Arch glibc. The core uses libc only, so no runtime libraries are
needed beyond glibc.

```dockerfile
FROM debian:bookworm-slim@sha256:<pin>
RUN apt-get update \
 && apt-get install -y --no-install-recommends build-essential cmake ca-certificates \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -S . -B build-libretro \
      -DCMAKE_BUILD_TYPE=Release \
      -DVS_ENABLE_APPKIT=OFF \
      -DVS_ENABLE_LIBRETRO=ON \
      -DBUILD_TESTING=OFF \
      -DCMAKE_C_FLAGS="-O2 -ffile-prefix-map=/src=." \
 && cmake --build build-libretro --target virtuasaturn_libretro -j"$(nproc)" \
 && strip --strip-unneeded build-libretro/virtuasaturn_libretro.so
```

Build and extract:

```sh
docker buildx build --platform linux/amd64 -f Dockerfile.libretro -t vs-libretro .
id=$(docker create vs-libretro)
docker cp "$id:/src/build-libretro/virtuasaturn_libretro.so" .
docker rm "$id"
```

For byte-reproducible artifacts, pin the base image digest and set
`SOURCE_DATE_EPOCH` from the source commit; keep the build flags fixed and
strip last. `BUILD_TESTING=OFF` avoids the Python and SH-toolchain test
dependencies. `VS_ENABLE_APPKIT=OFF` avoids Objective-C/AppKit. On Apple Silicon, use
`--platform linux/amd64` (QEMU) or, preferably, a native x86_64 CI runner.
Do not build the release `.so` with `VS_ENABLE_SANITIZERS`: a sanitized shared
object needs the sanitizer runtime inside the RetroArch process and is a
development artifact, not a release. Verify the artifact with `file`,
`readelf -d` (SONAME), `nm -D --defined-only` (exactly the 25 exports) and
`ldd` (libc only). [O: `CMakeLists.txt:9-13`, `CMakeLists.txt:29`,
`CMakeLists.txt:104-105`]

### 5.4 Smoke test

Add `tests/libretro_smoke.c` (or a small Python `ctypes` harness) that:

1. `dlopen`s the built `.so` and resolves all 25 symbols.
2. Calls `retro_api_version` and checks 1.
3. Sets a fake environment callback that accepts `SET_PIXEL_FORMAT` and
   `SET_INPUT_DESCRIPTORS`.
4. Sets video/audio/input callbacks, loads a fixture `.vsimg`, calls
   `retro_get_system_av_info`, and checks 320x224, fps 59.83, sample rate
   ~31,470.58.
5. Runs two frames; checks the video callback was called twice with pitch 640,
   and the audio callback received ~526 frames per run.
6. Calls `retro_unload_game` and `retro_deinit`.

Register it only when `VS_ENABLE_LIBRETRO` is ON. It does not need RetroArch
and can run in CI. A full RetroArch launch test is optional and harder to
automate.

---

## 6. Save states

The public API has snapshot intent but no format:

> "Distinct durable backup and whole-machine snapshot intent; no format exists.
> Valid calls return VS_UNSUPPORTED without inspecting content or writing any
> bytes/size/state." [O: `core.h:607-616`]

Therefore:

- `retro_serialize_size()` returns 0.
- `retro_serialize()` and `retro_unserialize()` return false.
- The `.info` file sets `savestate = "false"`.
- RetroArch disables save states, rewind, run-ahead and netplay for this core.
  That is the honest behavior; a fake size would enable features that cannot
  work.

A future whole-machine serializer could map to `retro_serialize` once the
project defines a versioned state format. The deterministic core makes that
tractable, but it is machine work, not wrapper work. Do not block the first
core on it.

---

## 7. RetroArch / Steam Deck install and launch

### 7.1 Core info file

Name the file `virtuasaturn_libretro.info` to match the `.so`. Minimal honest
contents:

```ini
display_name = "VirtuaSaturn (direct-load)"
categories = "Emulator"
authors = "VirtuaSaturn contributors"
corename = "VirtuaSaturn"
supported_extensions = "vsimg"
license = "Apache-2.0"
permissions = ""
display_version = "0.1.0"

manufacturer = "Sega"
systemname = "Sega Saturn"
systemid = "saturn"

savestate = "false"
cheats = "false"
input_descriptors = "true"
memory_descriptors = "false"
libretro_saves = "false"
core_options = "false"
load_subsystem = "false"
supports_no_game = "false"
single_purpose = "false"
database = ""
is_experimental = "true"
needs_fullpath = "false"

description = "VirtuaSaturn direct-load profile. Runs authored .vsimg WorkRAM-H images; no retail discs, BIOS, firmware or commercial game compatibility."
```

All fields are optional, but these are the ones RetroArch uses for naming,
extension filtering, save-state/rewind availability and the experimental
badge. [S: `00_example_libretro.info`]

### 7.2 Where to copy it

RetroArch's authoritative location is **Settings > Directory > Cores**; the
matching **Core Info** directory holds the `.info`. Without the `.info`, the
core still loads but RetroArch does not know its name or extensions. [S:
libretro docs, *Download Cores*]

Common paths:

- Native Linux: `~/.config/retroarch/cores/` (core and often the `.info`).
- Flatpak RetroArch (the usual Steam Deck install):
  `~/.var/app/org.libretro.RetroArch/config/retroarch/cores/`.
- Steam Deck / EmuDeck: `/home/deck/.var/app/org.libretro.RetroArch/config/retroarch/`
  with `cores/`, `saves/`, `states/` inside. [S: Flathub
  `org.libretro.RetroArch`; S: EmuDeck SteamOS docs]

Install:

```sh
CORE_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores"
install -m 755 virtuasaturn_libretro.so "$CORE_DIR/"
install -m 644 virtuasaturn_libretro.info "$CORE_DIR/"
```

Restart RetroArch. [S: libretro docs, *Download Cores*]

### 7.3 Launch

GUI: **Load Content** > select `demo.vsimg` > choose **VirtuaSaturn
(direct-load)**.

CLI (Flatpak):

```sh
flatpak run org.libretro.RetroArch \
  -L "$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores/virtuasaturn_libretro.so" \
  "$HOME/Games/virtuasaturn/demo.vsimg"
```

Steam Deck Gaming Mode: add RetroArch as a non-Steam game, or use EmuDeck's
Steam ROM Manager. Because `.vsimg` is a custom extension, EmuDeck will not
auto-associate it; launch it through RetroArch's Load Content or a manual Steam
shortcut with the `-L` arguments above. Keep the `.vsimg` under an accessible
path (`~/Games`, `~/Emulation`) so the Flatpak sandbox can read it; otherwise
grant access with Flatseal.

### 7.4 Distribution beyond manual install

To appear in **Online Updater > Core Downloader**, the core needs a build
recipe in `libretro-super` / the libretro buildbot and an entry in
`libretro-core-info`. That is a later distribution step; the manual `.so` +
`.info` tarball is the fastest installable artifact. [S: libretro docs,
*Developing Cores* ("Add your Libretro core info to libretro-super
repository")]

---

## 8. Honest limits for the release

State these in the README, `.info` description and release notes:

- **No retail Saturn discs.** No `.cue`, `.bin`, `.chd`, ISO or multi-disc
  playlist. No CD block, no BIOS/IPL, no firmware, no boot ROM.
- **No commercial game compatibility.** The core runs authored `.vsimg`
  direct-load images; the bundled demo is the original audio four-cell game.
- **Profile 5 only.** VDP1 graphics plus the SCSP audio stream. No VDP2 tile
  plane, no 4bpp indexed sprites, no VDP1 command-list control or per-sprite
  priority (profiles 7-9), no modeled interrupts (profile 6+), no second CPU
  or SCU interaction (shared profile).
- **Synthetic time.** The 269,312-tick frame, 512-tick audio cadence and
  interrupt timing are model policy, not Saturn hardware timing. Hardware is
  unqualified.
- **No save states, rewind, run-ahead or netplay.** `retro_serialize_size`
  returns 0.
- **No cheats or memory search.** `retro_get_memory_data` returns NULL.
- **No SRAM/backup memory.**
- **One digital pad.** No 3D pad, analog, multitap, keyboard, mouse or
  light gun.
- **NTSC only.** No PAL or region selection; `retro_get_region` returns NTSC
  as a presentation convention.
- **Audio rate is model-derived.** It is `526 * fps` (~31,470.58 Hz at 59.83
  fps), not 44.1 kHz. RetroArch resamples; a native 44.1 kHz output needs a
  wrapper resampler.
- **Real-time performance is unmeasured.** The existing AppKit host is
  unpaced and produces about 7,680 audio frames/s; the libretro core must
  sustain ~16.1M synthetic ticks/s at 59.83 fps. Benchmark on the Steam Deck
  before claiming playable speed. [O: `docs/audio-profile.md:89`]
- **Experimental.** Not a replacement for Beetle Saturn, Kronos or Ymir; it
  does not run their content.

---

## 9. Suggested milestone shape and risks

### 9.1 Phases

**Phase 1 - API and build skeleton (~250-350 LOC).**
Vendor `libretro.h` and its MIT notice; add `src/libretro.c` with all 25
exports and static no-op behavior; add the CMake target, version script and
`.info`; add a smoke test that dlopens the `.so`, checks the exports and loads
a trivial `.vsimg`.
*Acceptance:* RetroArch loads the core and shows a black 320x224 frame;
`nm -D` shows exactly the 25 exports; `readelf -d` shows the expected SONAME;
`ldd` shows libc only.

**Phase 2 - Content and video (~250-350 LOC).**
Implement `.vsimg` validation, profile-5 instance creation, `load_direct`,
RGB555_BE-to-RGB565 conversion, 269,312-tick frame pacing in 4,096-tick chunks,
frame duplication when no new composition exists, and `retro_reset` reload.
*Acceptance:* the audio four-cell demo renders; a reference conversion matches
the headless PPM path; reset reloads the image; a 65,537-byte or odd image is
rejected.

**Phase 3 - Input and audio (~200-300 LOC).**
Map the 13 pad bits, schedule input at the current tick, drain the audio FIFO
after every advance, submit 526 frames per run through
`retro_audio_sample_batch`, and declare the derived sample rate.
*Acceptance:* Left/Right move the player, A collects, Start restarts; the audio
callback receives ~526 frames per run; a 60-second run has no underrun or
desync; the audio matches the existing WAV reference when resampled.

**Phase 4 - Packaging and release truth (~150-250 LOC + docs).**
Docker x86_64 build, install script, `.info` polish, LICENSE/NOTICE updates,
release notes with the limits above, RetroArch/Steam Deck instructions, and the
smoke test in CI.
*Acceptance:* a fresh Steam Deck installs the tarball, loads `demo.vsimg`,
plays with sound and controls; the release notes state every limit in section
8.

**Optional Phase 5.** 44.1 kHz resampler; save states when a serializer lands;
core options for profile selection; PAL; more content formats. Do not put these
on the critical path to the first installable core.

### 9.2 Main risks and pitfalls

| Risk | Severity | Mitigation |
|---|---|---|
| Declaring 44,100 Hz without resampling | High | Declare `526 * fps`; add a resampler only as a separate phase. Test a 60-second run for underrun. |
| Undefined tick-to-real-time policy | High | Pick and document one ticks-per-frame policy. The 269,312-tick choice is A/V-consistent but runs the demo ~4.1x faster than the AppKit host; the 65,536-tick choice matches the host's speed but lowers audio pitch. Do not leave it implicit. |
| Profile 5's visual ceiling | High | Be explicit: the demo is profile-4-level VDP1 graphics plus audio. A future profile combining profile-9 graphics with profile-5 audio is machine work, not wrapper work. |
| Real-time throughput on Steam Deck | High | Benchmark `vs_instance_advance` at 16.1M ticks/s on the target. The existing host is unpaced; there is no real-time evidence yet. Optimize the core loop or reduce per-tick overhead if needed. |
| Audio FIFO `VS_NOT_READY` | Medium | Advance in <=4,096-tick chunks and drain after every advance; retry once after a drain; fail with a message on a second refusal. [O: `core.h:688-690`, `src/core.c:2493`] |
| Static library not PIC | Medium | Set `POSITION_INDEPENDENT_CODE ON` before linking the shared object; verify with a clean Linux build. |
| Hidden `retro_*` symbols | Medium | Put `RETRO_API` on every export and use the version script; check `nm -D`. |
| Content confusion | Medium | Only `.vsimg`; reject other sizes/extensions with a clear message; do not advertise `cue/bin/chd`. |
| Guest fault freezes the core | Medium | Detect `VS_ADVANCE_STOP_GUEST_FAULT`, stop advancing, keep presenting the last frame, and log via `RETRO_ENVIRONMENT_SET_MESSAGE` or the log interface. Never crash RetroArch. |
| Reset clears the image | Medium | Store the `.vsimg` bytes in the wrapper and reload on `retro_reset`; `vs_instance_reset` clears `image_loaded`. [O: `src/core.c:520-545`, `src/core.c:1128-1137`] |
| Input timestamp collision | Low | Track `last_scheduled_tick`; schedule only when the tick advanced; one event per frame is enough. |
| RetroArch/Flatpak path confusion | Low | Document both native and Flatpak core directories; point users at Settings > Directory > Cores. |
| License/NOTICE omission | Low | Vendor the MIT text; extend `NOTICE`; include all notices in the tarball. |
| Fake save-state/memory support | Low | Return 0/false/NULL; set `savestate=false`, `cheats=false`, `memory_descriptors=false`. |

### 9.3 What not to do

- Do not change the machine's RGB555_BE output or audio cadence to suit
  libretro; convert in the wrapper.
- Do not use XRGB8888 or 0RGB1555 as the primary format; RGB565 is the best
  trade.
- Do not declare `cue|bin|chd` or `supports_no_game=true`.
- Do not return a non-zero serialize size, a fake memory pointer or a fake
  cheat implementation.
- Do not call both audio callbacks or call `video_refresh` zero/twice per run.
- Do not use `sleep()` or wall-clock time in `retro_run`.
- Do not ship without the `.info` file; RetroArch will load the core but not
  know its name or extensions.
- Do not claim Saturn hardware timing, retail compatibility or 44.1 kHz output
  without the corresponding evidence.

---

## References

- libretro API header, `libretro.h` (MIT), `libretro/libretro-common`:
  <https://github.com/libretro/libretro-common/blob/master/include/libretro.h>
  (accessed 2026-12-10). Specific identifiers: `RETRO_API_VERSION`,
  `enum retro_pixel_format`, `struct retro_game_info`,
  `struct retro_system_info`, `struct retro_system_av_info`,
  `struct retro_game_geometry`, `struct retro_system_timing`,
  `retro_video_refresh_t`, `retro_audio_sample_batch_t`,
  `retro_input_state_t`, `RETRO_DEVICE_ID_JOYPAD_*`,
  `RETRO_ENVIRONMENT_SET_PIXEL_FORMAT`,
  `RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS`,
  `RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME`,
  `RETRO_ENVIRONMENT_GET_CAN_DUPE`, `RETRO_MEMORY_*`, `RETRO_REGION_*`.
- libretro docs, *Developing Cores*:
  <https://docs.libretro.com/development/cores/developing-cores/> (accessed
  2026-12-10). Lifecycle, required callbacks, `need_fullpath`, serialization
  optionality, single-instance/threading, frontend pacing.
- libretro docs, *Download Cores*:
  <https://docs.libretro.com/guides/download-cores/> (accessed 2026-12-10).
  Manual `.so` + `.info` install, Settings > Directory > Cores/Core Info,
  restart requirement.
- RetroArch core loader, `runloop.c`, `CORE_SYMBOLS`:
  <https://github.com/libretro/RetroArch/blob/master/runloop.c> (accessed
  2026-12-10). All 25 symbols are resolved with `dylib_proc`; a missing symbol
  fails core load.
- libretro core info example, `00_example_libretro.info`:
  <https://github.com/libretro/libretro-core-info/blob/master/00_example_libretro.info>
  (accessed 2026-12-10). Field names and meanings.
- libretro docs, *Yabause* (Saturn joypad table):
  <https://docs.libretro.com/library/yabause/> (accessed 2026-12-10). Saturn
  A/B/C/X/Y/Z/L/R/Start to RetroPad mapping.
- Beetle Saturn docs (Saturn NTSC 59.83 Hz / PAL 49.92 Hz):
  <https://docs.libretro.com/library/beetle_saturn/> (accessed 2026-12-10);
  also recorded in `.planning/bootstrap/EMULATOR-DNA.md:63`.
- Flathub `org.libretro.RetroArch` and EmuDeck SteamOS docs (Flatpak core
  path): <https://github.com/flathub/org.libretro.RetroArch>,
  <https://github.com/EmuDeck/emudeck.github.io> (accessed 2026-12-10).
- Project observations: `CMakeLists.txt`, `include/virtuasaturn/core.h`,
  `src/core.c`, `src/scu.h`, `src/headless.c`,
  `src/host/macos/appkit_host.m`, `docs/audio-profile.md`,
  `docs/qualification.md`, `NOTICE`.
