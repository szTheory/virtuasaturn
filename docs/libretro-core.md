# Libretro core: build, install, input and audio

The optional `VS_ENABLE_LIBRETRO` target builds `virtuasaturn_libretro.so`, a
Linux x86_64 libretro core for RetroArch. It wraps the existing deterministic
machine through the public C API; the machine, the CLI and the macOS targets
are unchanged. The option defaults to `OFF`.

The core loads an admitted `.vsimg` into the machine selected by the
`virtuasaturn_profile` core option (values 5-9, 11 and 12, default profile 5), runs
it, presents its guest-driven frames, maps the Saturn pad to RetroPad and, on
profile 5 only, submits the machine's own audio samples. Each `retro_run`
budgets 269,312 synthetic ticks and advances them as 65 chunks of 4,096 plus one
chunk of 3,072; on profile 5 it drains the audio FIFO after every chunk into a
526-frame run buffer and submits that buffer through
`retro_audio_sample_batch` (resubmitting a short accept from the unaccepted tail
a bounded number of times); profiles 6-12 drain no FIFO and submit zero audio
frames. The wrapper converts the machine's RGB555 big-endian frame to RGB565 and
presents exactly one 320x224 frame at pitch 640. The authored demo consumes the
whole budget every run; a guest that waits for an interrupt with no playing
audio slot stops its advance early (see the content and video notes).
The shipped artifact and its notes are described in
`docs/release-notes-v0.3.0.md`; the packaging and release process is in
`release/CHECKLIST.md`.

## Build on Linux x86_64

The core requires a little-endian x86_64 host. The wrapper submits the
machine's native-endian S16 audio samples and the smoke test compares the
committed reference WAV's little-endian PCM byte-for-byte, so the configure
step refuses a big-endian host whenever `VS_ENABLE_LIBRETRO` is on, even with
`BUILD_TESTING=OFF`.

```sh
cmake -S . -B build-libretro -DVS_ENABLE_LIBRETRO=ON -DBUILD_TESTING=ON \
  -DVS_ENABLE_APPKIT=OFF -DVS_ENABLE_NATIVE_TESTS=OFF
cmake --build build-libretro --target virtuasaturn_libretro
```

The smoke test (`tests/libretro_smoke.c`) is registered only with
`VS_ENABLE_LIBRETRO=ON` on a Linux host:
```sh
ctest --test-dir build-libretro -R '^libretro_smoke$' --output-on-failure
```

The macOS headless gate is separate and unchanged: `./scripts/check.sh
--headless` configures the `build/headless` tree with `VS_ENABLE_LIBRETRO` off.
`scripts/check.py` does not list `libretro_smoke` or
`libretro_determinism_scan` in its `REQUIRED`, `HEADLESS` or `NATIVE` sets.

## Build in the pinned Docker image

```sh
docker buildx build --platform linux/amd64 \
  --build-arg SOURCE_DATE_EPOCH=$(git log -1 --format=%ct) \
  -f Dockerfile.libretro -t virtuasaturn-libretro:local .
```

The recipe pins `debian:bookworm-slim` by digest, runs the smoke test and the
no-wall-clock source scan as separate CTest selections, builds a second clean
tree with the same flags and `-Wl,--build-id=none`, strips both outputs and
requires them to be byte-identical. The base image is pinned, but the apt
packages are not version-pinned: they resolve from the live bookworm
repositories, so the two-build `cmp` proves reproducibility within a single
build, not byte-identical output across rebuilds at different times. It then
runs `scripts/verify_libretro_artifact.sh` on the stripped artifact and checks
the installed tree. The script asserts an ELF 64-bit x86-64 shared object, the
unversioned SONAME `virtuasaturn_libretro.so`, exactly the 25 `retro_*`
exports with no `vs_*` leakage, and a libc-plus-loader-only dependency set.

## Install and launch

The install layout is:

- core: `${CMAKE_INSTALL_LIBDIR}/libretro/virtuasaturn_libretro.so`
- metadata: `${CMAKE_INSTALL_DATADIR}/libretro/info/virtuasaturn_libretro.info`

`cmake --install build-libretro --prefix /path` produces both. For a manual
RetroArch install, copy them into the configured Cores and Core Info
directories. These are separate settings under **Settings -> Directory ->
Cores** and **Settings -> Directory -> Core Info**; use whatever those settings
show. Native Linux commonly uses `~/.config/retroarch/cores/` for the core, and
the Core Info directory is either that same directory or a packaged
`/usr/share/libretro/info`. Flatpak RetroArch (the usual Steam Deck install)
uses `~/.var/app/org.libretro.RetroArch/config/retroarch/cores/` for cores; its
packaged default Core Info directory `/app/share/libretro/info` is read-only, so
point **Settings -> Directory -> Core Info** at a writable directory such as
`~/.var/app/org.libretro.RetroArch/config/retroarch/info` and copy the `.info`
there:

```sh
CORE_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores"
INFO_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/info"
install -m 755 virtuasaturn_libretro.so   "$CORE_DIR/"
install -m 644 virtuasaturn_libretro.info "$INFO_DIR/"
```

RetroArch reads `.info` metadata from its Core Info directory, not `cores/`, so
the `.info` must be in the configured Core Info directory. On Flatpak the
default `/app/share/libretro/info` is read-only and needs the override above;
do not rely on it for a manual install.

Restart RetroArch, then use **Load Content** to select a `.vsimg` and choose
**VirtuaSaturn (direct-load)**. The CLI form is:

```sh
flatpak run org.libretro.RetroArch \
  -L "$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores/virtuasaturn_libretro.so" \
  "$HOME/Games/virtuasaturn/demo.vsimg"
```

The `v0.3.0` <!-- x-release-please-version --> preview tarball ships the `.so`, `.info`, `LICENSE`, `NOTICE`, the
MIT `libretro.h` license, the authored `demo.vsimg`, the profile-9
`command-demo.vsimg`, the profile-11 `dual-plane-demo.vsimg`, the profile-12
`vdp1-breadth-demo.vsimg`, an `INSTALL.md`,
the short Steam Deck acceptance route at
`docs/es-de-route.md` and `SHA256SUMS`; see the release notes in
`docs/release-notes-v0.3.0.md`.

### ES-DE

ES-DE does not read the `.info`; it launches through its own system definition.
Add a custom entry at `~/ES-DE/custom_systems/es_systems.xml`:

```xml
<systemList>
  <system>
    <name>virtuasaturn</name>
    <fullname>VirtuaSaturn (direct-load)</fullname>
    <path>%ROMPATH%/virtuasaturn</path>
    <extension>.vsimg .VSIMG</extension>
    <command>%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/virtuasaturn_libretro.so %ROM%</command>
    <platform>saturn</platform>
    <theme>saturn</theme>
  </system>
</systemList>
```

ES-DE already searches the Flatpak Cores directory, so `.vsimg` files under
`%ROMPATH%/virtuasaturn` launch through RetroArch with the VirtuaSaturn core.
The short profile-12 vdp1-breadth Deck acceptance pass is
[docs/es-de-route.md](es-de-route.md).

## Core options

The core advertises one V2 core option, `virtuasaturn_profile`, with the seven
values `5`, `6`, `7`, `8`, `9`, `11` and `12` and default `5`. The list is
non-contiguous: profile 10 is `--frame`-only and stays out of the selector. The
option is read once at `retro_load_game` and applies to that load: profile 5
(`direct-load audio`) keeps the audio demo path, profile 6 is the SH-2 interrupt
profile, profile 7 adds the tiled NBG0 plane, profile 8 adds indexed sprites,
profile 9 adds the command list and per-sprite priority, profile 11
(`11 - NBG1 dual-plane`) renders NBG0 and NBG1 together, and profile 12
(`12 - VDP1 breadth`) draws a mode-4 palette-animation sprite through a
call/return list. An unset, unknown or
malformed value falls back to profile 5 without failing the load. The shipped
`demo.vsimg` is the profile-5 audio demo, `command-demo.vsimg` is the profile-9
command demo, `dual-plane-demo.vsimg` is the profile-11 dual-plane demo and
`vdp1-breadth-demo.vsimg` is the profile-12 palette-animation/call-return demo:
the two planes scroll at independent rates and D-pad Left/Right changes the NBG1
scroll, while the breadth demo's palette rotates on its own, D-pad Right advances
the phase faster and D-pad Left cancels the autonomous advance. A
content/profile mismatch that still executes (for example the command demo
loaded as profile 6) surfaces as the one-shot guest-fault message and stops
cleanly rather than crashing.

## Content and video

- `retro_load_game` admits a `.vsimg` of at most 64 KiB with an even length and
  a load and entry address of `0x06004000`, retains the bytes, creates an
  instance for the selected profile (profile 5 is
  `VS_PROFILE_DIRECT_LOAD_AUDIO`) and calls `vs_instance_load_direct`. A
  malformed or oversized image is refused with a message and no crash.
- Each `retro_run` budgets 269,312 synthetic ticks and advances them as 65
  chunks of 4,096 plus one chunk of 3,072, never above the API's 4,096-tick
  cap. The authored demo uses the full budget every run. An admitted image that
  waits for an interrupt while no audio slot is playing stops the advance early:
  the unconsumed remainder is not carried, and the frontend's clock still
  advances one frame. On profile 5 the 256-frame audio FIFO is drained after
  every chunk into a static 526-frame run buffer and submitted through
  `retro_audio_sample_batch`; a short accept is resubmitted from the unaccepted
  tail and any remainder is dropped. Profiles 6-12 drain no FIFO and submit no
  audio (see the input and audio section).
- After the advance the wrapper copies the latest completed composition,
  converts each big-endian RGB555 word (`B[14:10] G[9:5] R[4:0]`) to RGB565,
  and presents exactly one 320x224 frame at pitch 640 through
  `retro_video_refresh`.
- A run with no new composition re-presents the previous frame, so the one
  callback per run is always valid; before the first composition the frame is
  black.
- `retro_reset` reloads the retained image and restarts the demo.
- A guest fault stops advancing, keeps presenting the last frame, and reports
  the fault once through `RETRO_ENVIRONMENT_SET_MESSAGE`; it never aborts the
  frontend. `retro_unload_game` and `retro_deinit` destroy the instance and
  clear the retained content.
- The deterministic machine's RGB555_BE output contract, the existing frame
  tests and the macOS headless gate are unchanged; conversion and pacing live
  in the wrapper.

## Input and audio

Input is sampled once per run and scheduled against the machine's own synthetic
clock. The wrapper calls `retro_input_poll` once, queries the 13 mapped buttons
with `retro_input_state(0, RETRO_DEVICE_JOYPAD, 0, id)` and builds the
active-high 13-bit Saturn mask. It then schedules at most one `vs_input_event`
at the machine's current `total_ticks` before advancing, and only when that
tick advanced beyond the last scheduled one. A refused schedule reports once
and continues without input rather than crashing. There are no wall-clock
sleeps: every timestamp comes from the machine's synthetic tick counter.

| Saturn | RetroPad | RetroPad id |
|--------|----------|-------------|
| Up | Up | `RETRO_DEVICE_ID_JOYPAD_UP` |
| Down | Down | `RETRO_DEVICE_ID_JOYPAD_DOWN` |
| Left | Left | `RETRO_DEVICE_ID_JOYPAD_LEFT` |
| Right | Right | `RETRO_DEVICE_ID_JOYPAD_RIGHT` |
| Start | Start | `RETRO_DEVICE_ID_JOYPAD_START` |
| A | B | `RETRO_DEVICE_ID_JOYPAD_B` (id 0) |
| B | A | `RETRO_DEVICE_ID_JOYPAD_A` |
| C | R | `RETRO_DEVICE_ID_JOYPAD_R` |
| X | Y | `RETRO_DEVICE_ID_JOYPAD_Y` |
| Y | X | `RETRO_DEVICE_ID_JOYPAD_X` |
| Z | L | `RETRO_DEVICE_ID_JOYPAD_L` |
| L | L2 | `RETRO_DEVICE_ID_JOYPAD_L2` |
| R | R2 | `RETRO_DEVICE_ID_JOYPAD_R2` |

Saturn A is `RETRO_DEVICE_ID_JOYPAD_B` (id 0), not RetroPad A; the Saturn A/B
and X/Y labels are intentionally swapped relative to the RetroPad letters.
Only port 0 with `RETRO_DEVICE_JOYPAD` is accepted, and the input descriptors
carry these labels.

Audio is the machine's own samples, not a synthetic tone, and only profile 5
submits it. On profile 5 the FIFO is drained after every at-most-4,096-tick
chunk into a static 526-frame (2,104-byte) run buffer and submitted per run
through `retro_audio_sample_batch`. The callback returns the frames it accepted,
so a short accept is resubmitted from the unaccepted tail at most four calls per
run; any remainder still unaccepted is dropped rather than retained, and the run
buffer never grows past 526 frames. On profile 5 a full 269,312-tick run
produces exactly 526 S16 stereo frames (269,312 / 512); an early-stop run
submits only the frames actually produced (0 to 526) and never fabricates
samples. Profiles 6-12 drain no FIFO and submit zero audio frames, so they never
fabricate samples either. If the frontend supplied only
`retro_audio_sample`, the wrapper falls back to per-frame submission; if neither
callback is set, it drains and discards so the machine never blocks. The
declared rate is the model-derived `526 * fps` (about 31,470.58 Hz at 59.83
fps), with no in-core resampler. The committed reference WAV's 44.1 kHz header
is a playback label, not output timing; the smoke test compares its PCM
bit-exactly without resampling.

## Content policy

The only supported extension is `.vsimg`, a raw SH-2 WorkRAM-H direct-load
image of at most 65,536 bytes with an even length, loaded and entered at
`0x06004000`. `need_fullpath=false`: the frontend supplies the small image in
memory. The `.info` declares `supported_extensions = "vsimg"` and does not
advertise `.cue`, `.bin`, `.chd` or any disc container.

## Honest limits (v0.3.0)

The preview states every known limit:

- No retail Saturn disc, BIOS, firmware or boot ROM
- No commercial-game compatibility
- Profiles 5-9, 11 and 12 selectable, default 5
- Synthetic model time, not Saturn hardware timing
- No save states, rewind, run-ahead or netplay
- No cheats or memory search
- One digital pad
- NTSC only
- Model-derived 526 * fps audio rate, silent for profiles 6-12
- Real-time performance is unmeasured
- Experimental

The mechanism behind each:

- No save states, rewind, run-ahead or netplay follows from the absent
  save-state support: `retro_serialize_size` returns 0 and
  `retro_serialize`/`retro_unserialize` return false, so a frontend has no
  state to save, rewind or roll back. The `.info` declares
  `savestate = "false"` and `libretro_saves = "false"`.
- No cheats or memory search: cheat calls are no-ops and
  `retro_get_memory_data`/`retro_get_memory_size` return NULL/0 for every id;
  the `.info` declares `cheats = "false"` and `memory_descriptors = "false"`.
- Profiles 5-9, 11 and 12 selectable: the default stays profile 5 (the audio demo);
  profiles 6-9, 11 and 12 are reachable through the `virtuasaturn_profile` core
  option, and profile 10 stays `--frame`-only and out of the selector.
- No SRAM or backup memory. One digital pad on port 0. No analog, multitap,
  keyboard, mouse or light gun. NTSC only; PAL is not supported.
- The profile-5 `demo.vsimg` observes Left, Right, Start and A; the profile-9
  `command-demo.vsimg`, profile-11 `dual-plane-demo.vsimg` and profile-12
  `vdp1-breadth-demo.vsimg` observe only
  Left and Right. The other pad bits are declared and mapped, but no shipped
  demo reads them, so they are not guest-observable in the shipped fixtures.
- A guest that waits for an interrupt with no playing audio slot stops a run's
  advance early instead of consuming the full 269,312-tick budget; the
  frontend's clock still advances one frame and the remainder is not carried.
- Synthetic model time, not Saturn hardware timing. The audio rate is the
  model-derived `526 * fps` (about 31,470.58 Hz at 59.83 fps), not 44.1 kHz,
  and no in-core resampler ships in v0.3.0. Profiles 6-12 submit no audio
  frames. Real-time performance is unmeasured.
- Experimental: not a replacement for Beetle Saturn, Kronos or Ymir.
