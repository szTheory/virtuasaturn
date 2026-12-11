# Libretro core: build, install and Phase 44 limits

The optional `VS_ENABLE_LIBRETRO` target builds `virtuasaturn_libretro.so`, a
Linux x86_64 libretro core for RetroArch. It wraps the existing deterministic
machine through the public C API; the machine, the CLI and the macOS targets
are unchanged. The option defaults to `OFF`.

Phase 44 loads an admitted `.vsimg` into a profile-5 instance and presents its
guest-driven frames. Each `retro_run` budgets 269,312 synthetic ticks and
advances them as 65 chunks of 4,096 plus one chunk of 3,072, drains the
profile-5 audio FIFO after every chunk (discarding the samples until Phase 45),
converts the machine's RGB555 big-endian frame to RGB565 in the wrapper, and
presents exactly one 320x224 frame at pitch 640. The authored demo consumes the
whole budget every run; a guest that waits for an interrupt with no playing
audio slot stops its advance early (see the content and video notes). Input
scheduling and audio submission land in Phase 45; packaging and release land in
Phase 46.

## Build on Linux x86_64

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
`scripts/check.py` does not list `libretro_smoke` in its `REQUIRED`,
`HEADLESS` or `NATIVE` sets.

## Build in the pinned Docker image

```sh
docker buildx build --platform linux/amd64 \
  --build-arg SOURCE_DATE_EPOCH=$(git log -1 --format=%ct) \
  -f Dockerfile.libretro -t virtuasaturn-libretro:local .
```

The recipe pins `debian:bookworm-slim` by digest, runs the smoke test, builds a
second clean tree with the same flags and `-Wl,--build-id=none`, strips both
outputs and requires them to be byte-identical. The base image is pinned, but
the apt packages are not version-pinned: they resolve from the live bookworm
repositories, so the two-build `cmp` proves reproducibility within a single
build, not byte-identical output across rebuilds at different times. It then runs
`scripts/verify_libretro_artifact.sh` on the stripped artifact and checks the
installed tree. The script asserts an ELF 64-bit x86-64 shared object, the
unversioned SONAME `virtuasaturn_libretro.so`, exactly the 25 `retro_*`
exports with no `vs_*` leakage, and a libc-plus-loader-only dependency set.

## Install and launch

The install layout is:

- core: `${CMAKE_INSTALL_LIBDIR}/libretro/virtuasaturn_libretro.so`
- metadata: `${CMAKE_INSTALL_DATADIR}/libretro/info/virtuasaturn_libretro.info`

`cmake --install build-libretro --prefix /path` produces both. For a manual
RetroArch install, copy them into the configured Cores and Core Info
directories. Native Linux commonly uses `~/.config/retroarch/cores/`; Flatpak
RetroArch (the usual Steam Deck install) uses
`~/.var/app/org.libretro.RetroArch/config/retroarch/cores/`:

```sh
CORE_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores"
INFO_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/info"
install -m 755 virtuasaturn_libretro.so   "$CORE_DIR/"
install -m 644 virtuasaturn_libretro.info "$INFO_DIR/"
```

RetroArch reads `.info` metadata from its Core Info directory, not `cores/`.
For a native Linux install the pair is `~/.config/retroarch/cores/` and
`~/.config/retroarch/info/`.

Restart RetroArch, then use **Load Content** to select a `.vsimg` and choose
**VirtuaSaturn (direct-load)**. The CLI form is:

```sh
flatpak run org.libretro.RetroArch \
  -L "$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores/virtuasaturn_libretro.so" \
  "$HOME/Games/virtuasaturn/demo.vsimg"
```

## Content and video (Phase 44)

- `retro_load_game` admits a `.vsimg` of at most 64 KiB with an even length and
  a load and entry address of `0x06004000`, retains the bytes, creates a
  profile-5 (`VS_PROFILE_DIRECT_LOAD_AUDIO`) instance and calls
  `vs_instance_load_direct`. A malformed or oversized image is refused with a
  message and no crash.
- Each `retro_run` budgets 269,312 synthetic ticks and advances them as 65
  chunks of 4,096 plus one chunk of 3,072, never above the API's 4,096-tick
  cap. The authored demo uses the full budget every run. An admitted image that
  waits for an interrupt while no audio slot is playing stops the advance early:
  the unconsumed remainder is not carried, and the frontend's clock still
  advances one frame. The 256-frame audio FIFO is drained after every chunk and
  the samples are discarded until Phase 45, which replaces the discard with
  `retro_audio_sample_batch` submission.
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

## Content policy

The only supported extension is `.vsimg`, a raw SH-2 WorkRAM-H direct-load
image of at most 65,536 bytes with an even length, loaded and entered at
`0x06004000`. `need_fullpath=false`: the frontend supplies the small image in
memory. The `.info` declares `supported_extensions = "vsimg"` and does not
advertise `.cue`, `.bin`, `.chd` or any disc container.

## Honest Phase 44 limits

- No retail Saturn disc, BIOS, firmware or boot ROM. No commercial-game
  compatibility.
- Profile 5 only in the planned machine path; profiles 6-9 are not part of
  this core.
- No save states, rewind, run-ahead or netplay. No cheats or memory search.
  The `.info` declares `savestate = "false"`, `cheats = "false"` and
  `memory_descriptors = "false"`.
- No SRAM or backup memory. One digital pad is planned; input scheduling and
  audio submission are Phase 45. No analog, multitap, keyboard, mouse or light
  gun.
- A guest that waits for an interrupt with no playing audio slot stops a run's
  advance early instead of consuming the full 269,312-tick budget; the
  frontend's clock still advances one frame and the remainder is not carried.
- Synthetic model time, not Saturn hardware timing. The planned audio rate is
  the model-derived `526 * fps` (about 31,470.58 Hz at 59.83 fps), not
  44.1 kHz, and no in-core resampler ships in v1.9.
- Experimental: not a replacement for Beetle Saturn, Kronos or Ymir.
