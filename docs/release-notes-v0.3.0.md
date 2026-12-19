# VirtuaSaturn v0.3.0

VirtuaSaturn v0.3.0 is a Linux x86_64 libretro core for RetroArch (including
the Flatpak install on Steam Deck). It runs authored direct-load demos,
selecting the machine profile with the `virtuasaturn_profile` core option
(default 5); it is not a Saturn replacement and it does not load retail discs,
BIOS, firmware or commercial games.

Release `v0.3.0` is a software version, separate from the GSD milestone id. It
maps to milestone **v1.13**.

## Download

- Tarball: `virtuasaturn-v0.3.0-linux-x86_64.tar.gz`
- SHA-256 (tarball): {{TARBALL_SHA256}}
- Also attached: `virtuasaturn-v0.3.0-linux-x86_64.tar.gz.sha256`

The attached `.sha256` asset carries the digest of the exact tarball that was
published; verify the download against it.

The tarball contains twelve members: `virtuasaturn_libretro.so`,
`virtuasaturn_libretro.info`, `LICENSE`, `NOTICE`, `LICENSE-libretro`,
`demo.vsimg`, `command-demo.vsimg`, `dual-plane-demo.vsimg`,
`vdp1-breadth-demo.vsimg`, `INSTALL.md`, `docs/es-de-route.md` and
`SHA256SUMS`. Verify with `sha256sum -c SHA256SUMS` after extracting, then
check the archive against the attached `.sha256` file.

## Install and launch

See the `INSTALL.md` in the tarball for native Linux, Flatpak/Steam Deck and
ES-DE steps. In short: copy the core into the configured Cores directory and the
`.info` into the configured Core Info directory, restart RetroArch, then load a
bundled `.vsimg` with **VirtuaSaturn (direct-load)**. On Flatpak the default
`/app/share/libretro/info` is read-only, so point **Settings -> Directory ->
Core Info** at a writable directory. ES-DE needs a custom `es_systems.xml`
entry; it does not read the `.info`. The short Steam Deck acceptance route is
[docs/es-de-route.md](https://github.com/szTheory/virtuasaturn/blob/main/docs/es-de-route.md).

The bundled demos are authored direct-load images, not retail games.
`demo.vsimg` (9,024 bytes) is the profile-5 audio demo: a silent collection
game where you move with Left/Right, collect tokens with the button RetroArch
labels **A** (libretro id **B**, since Saturn A is libretro button 0), and
restart with Start. `command-demo.vsimg` (2,144 bytes) is the profile-9 command
demo: a sprite crosses a tiled background and fills a progress bar as the run
advances, moving with Left/Right. `dual-plane-demo.vsimg` (1,920 bytes) is the
profile-11 dual-plane demo: two independently scrolling planes move at
different rates, and the D-pad moves only the front plane.
`vdp1-breadth-demo.vsimg` (2,948 bytes) is the profile-12
palette-animation/call-return demo: one mode-4 sprite is drawn only through a
one-level call/return list, and its four-entry palette visibly cycles while
D-pad Right advances the phase faster and D-pad Left cancels the autonomous
advance. Select the profile with the
`virtuasaturn_profile` core option; the default stays profile 5. The full
13-button map is in
[libretro-core.md](https://github.com/szTheory/virtuasaturn/blob/main/docs/libretro-core.md).

## Honest limits

This preview states every known limit:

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

The audio rate is the model-derived `526 * fps` (about 31,470.58 Hz at 59.83
fps), not 44.1 kHz, and only profile 5 submits audio: profiles 6-12 submit zero
audio frames, and the profile-12 vdp1-breadth demo is silent too. The committed
reference WAV's 44.1 kHz header is a playback label over the synthetic cadence,
not a resample target; no in-core resampler ships in v0.3.0. Real-time
performance has not been measured against any hardware reference.

## Reproducibility

The build recipe pins the Debian base image by digest and builds two clean trees
to prove reproducibility within one build. The apt packages are not
version-pinned and resolve from the live bookworm repositories, so a rebuild at
a different time is not guaranteed byte-identical.

## Licensing

VirtuaSaturn is licensed under the Apache License 2.0 (see `LICENSE`). The
vendored `libretro.h` is MIT-licensed; see `NOTICE` and `LICENSE-libretro`. No
Sega firmware, boot ROMs, retail discs, cartridge dumps or SDK material is
included or redistributed.
