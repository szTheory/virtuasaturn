# VirtuaSaturn v0.1.0

VirtuaSaturn v0.1.0 is the first public preview: a Linux x86_64 libretro core
for RetroArch (including the Flatpak install on Steam Deck). It runs authored
direct-load demos, selecting the machine profile with the `virtuasaturn_profile`
core option (profiles 5-9, default 5); it is not a Saturn replacement and it
does not load retail discs, BIOS, firmware or commercial games.

Release `v0.1.0` is a software version, separate from the GSD milestone id. It
maps to milestones **v1.9-v1.11**.

## Download

- Tarball: `virtuasaturn-v0.1.0-linux-x86_64.tar.gz`
- SHA-256 (tarball): {{TARBALL_SHA256}}
- Also attached: `virtuasaturn-v0.1.0-linux-x86_64.tar.gz.sha256`

`{{TARBALL_SHA256}}` is substituted at build time by `scripts/release.sh`. This
tracked file is the template; the release's generated notes and the attached
`.sha256` asset carry the digest of the exact tarball that was published.

The tarball contains `virtuasaturn_libretro.so`, `virtuasaturn_libretro.info`,
`LICENSE`, `NOTICE`, `LICENSE-libretro`, `demo.vsimg`, `command-demo.vsimg`,
`INSTALL.md`, `docs/es-de-route.md` and `SHA256SUMS`. Verify with
`sha256sum -c SHA256SUMS` after extracting, then check the archive against the
attached `.sha256` file. The short Steam Deck acceptance route for the
profile-9 demo is [docs/es-de-route.md](es-de-route.md).

## Install and launch

See the `INSTALL.md` in the tarball for native Linux, Flatpak/Steam Deck and
ES-DE steps. In short: copy the core into the configured Cores directory and the
`.info` into the configured Core Info directory, restart RetroArch, then load
the bundled `demo.vsimg` with **VirtuaSaturn (direct-load)**. On Flatpak the
default `/app/share/libretro/info` is read-only, so point **Settings -> Directory
-> Core Info** at a writable directory. ES-DE needs a custom
`es_systems.xml` entry; it does not read the `.info`.

The bundled demos are authored direct-load images, not retail games.
`demo.vsimg` (9,024 bytes) is the profile-5 audio demo: a silent collection
game where you move with Left/Right, collect tokens with the button RetroArch
labels **A** (libretro id **B**, since Saturn A is libretro button 0), and
restart with Start. `command-demo.vsimg` (2,144 bytes) is the profile-9 command
demo: a sprite crosses a tiled background and fills a progress bar as the run
advances, moving with Left/Right. Select the profile with the
`virtuasaturn_profile` core option; the default stays profile 5, and profiles
6-9 are silent. The full 13-button map is in
[libretro-core.md](libretro-core.md).

## Honest limits

This preview states every known limit:

- No retail Saturn disc, BIOS, firmware or boot ROM
- No commercial-game compatibility
- Profiles 5-9 selectable, default 5
- Synthetic model time, not Saturn hardware timing
- No save states, rewind, run-ahead or netplay
- No cheats or memory search
- One digital pad
- NTSC only
- Model-derived 526 * fps audio rate, silent for profiles 6-9
- Real-time performance is unmeasured
- Experimental

The audio rate is the model-derived `526 * fps` (about 31,470.58 Hz at 59.83
fps), not 44.1 kHz, and only profile 5 submits audio: profiles 6-9 submit zero
audio frames. The committed reference WAV's 44.1 kHz header is a playback label
over the synthetic cadence, not a resample target; no in-core resampler ships
in v0.1.0. Real-time performance has not been measured against any hardware
reference.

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

## Owner Deck check

The fresh Steam Deck install/launch/sound/controls check is an owner gate. The
owner recorded an overall demo pass on a fresh Steam Deck on 2026-12-11 by
launching the verified v0.1.0 tarball (SHA-256
`9ce629f7f00c3c8d9f2f83a4daf3e4a015ecad71147d10e72d3ecc20433db2e9`) through
ES-DE -> VirtuaSaturn Preview with RetroArch 1.22.2. Sound, movement, collect
and restart were not separately recorded. The full owner record and caveats
are published with this release; the Download section above carries the digest
of the artifact attached to this release.
