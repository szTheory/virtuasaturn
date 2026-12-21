# Install VirtuaSaturn v0.3.4 <!-- x-release-please-version -->

VirtuaSaturn is a Linux x86_64 libretro core for RetroArch. It runs
authored direct-load demos selected with the `virtuasaturn_profile` core option
(profiles 5-9, 11 and 12, default profile 5); it does not load retail Saturn discs, BIOS,
firmware or commercial games. This file ships inside
the [GitHub releases](https://github.com/szTheory/virtuasaturn/releases) tarball and lists the manual install and launch
steps for native Linux, Flatpak (Steam Deck) and ES-DE.

## Tarball contents

The tarball carries twelve members:

- `virtuasaturn_libretro.so` — the core
- `virtuasaturn_libretro.info` — the RetroArch metadata file
- `LICENSE` — the Apache License 2.0
- `NOTICE` — the attribution and MIT `libretro.h` notice
- `LICENSE-libretro` — the vendored MIT license text for `libretro.h`
- `demo.vsimg` — the bundled profile-5 audio demo image
- `command-demo.vsimg` — the bundled profile-9 command demo image
- `dual-plane-demo.vsimg` — the bundled profile-11 dual-plane demo image
- `vdp1-breadth-demo.vsimg` — the bundled profile-12 palette-animation/call-return demo image
- `INSTALL.md` — this file
- `docs/es-de-route.md` — the short Steam Deck acceptance route for the profile-12 vdp1-breadth demo
- `SHA256SUMS` — SHA-256 digests of every other member

## Verify the download

Verify the inner checksums after extracting, then verify the tarball itself
against the published `.sha256`:

```sh
sha256sum -c SHA256SUMS
sha256sum -c virtuasaturn-v<version>-linux-x86_64.tar.gz.sha256
```

The inner `SHA256SUMS` covers every tarball member except `SHA256SUMS` itself;
the outer `.sha256` file is the published digest of the archive.

## Native Linux

RetroArch reads the core from its configured **Cores** directory and the
metadata from its configured **Core Info** directory. These are separate
settings. On a native build the Cores directory is commonly
`~/.config/retroarch/cores`, and the Core Info directory is either that same
directory or a packaged `/usr/share/libretro/info`. Confirm both under
**Settings -> Directory -> Cores** and **Settings -> Directory -> Core Info**
before copying, and use whatever those settings show.

```sh
CORE_DIR="$HOME/.config/retroarch/cores"
INFO_DIR="$HOME/.config/retroarch/cores"   # or the packaged /usr/share/libretro/info
mkdir -p "$CORE_DIR" "$INFO_DIR"
install -m 755 virtuasaturn_libretro.so   "$CORE_DIR/"
install -m 644 virtuasaturn_libretro.info "$INFO_DIR/"
```

Restart RetroArch, then use **Load Content** to select a `.vsimg` and choose
**VirtuaSaturn (direct-load)**.

## Flatpak / Steam Deck

The usual Steam Deck install is Flatpak RetroArch (`org.libretro.RetroArch`).
Its Cores directory is writable, but its packaged default Core Info directory
`/app/share/libretro/info` is read-only. Copy the `.info` into a writable
directory and point **Settings -> Directory -> Core Info** at it; otherwise
RetroArch will not show the core's name or its `.vsimg` extension.

```sh
CORE_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores"
INFO_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/info"
mkdir -p "$CORE_DIR" "$INFO_DIR"
install -m 755 virtuasaturn_libretro.so   "$CORE_DIR/"
install -m 644 virtuasaturn_libretro.info "$INFO_DIR/"
```

Then set **Settings -> Directory -> Core Info** to that same
`~/.var/app/org.libretro.RetroArch/config/retroarch/info` directory. The default
`/app/share/libretro/info` is read-only and cannot be used for a manual install
without an override. Restart RetroArch after the change.

## Launch from RetroArch

Load the bundled demo with the core directly:

```sh
flatpak run org.libretro.RetroArch \
  -L "$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores/virtuasaturn_libretro.so" \
  "$HOME/Games/virtuasaturn/demo.vsimg"
```

On a native install, use the same `-L .../virtuasaturn_libretro.so` form with
your own core path and the `demo.vsimg` that shipped in the tarball.

## Controls

The profile-5 audio `demo.vsimg` moves with **Left**/**Right**, collects with
the button RetroArch labels **A**, and restarts with **Start**. The profile-9
`command-demo.vsimg`, profile-11 `dual-plane-demo.vsimg` and profile-12
`vdp1-breadth-demo.vsimg` respond only to **Left**/**Right**; the breadth demo's
palette rotates on its own; Right advances the phase faster and Left cancels the
autonomous advance, so holding it holds the current phase.

Saturn **A** is libretro button id 0, which the RetroPad calls **B**. The core
publishes input descriptors that relabel it, so RetroArch's own UI shows **A**
for the button that collects. If you bind controls by physical controller label
instead of RetroArch's label, expect the Saturn A/B and X/Y letters to be
swapped relative to the RetroPad letters. The full 13-button map is in
[docs/libretro-core.md](https://github.com/szTheory/virtuasaturn/blob/main/docs/libretro-core.md).

## ES-DE

ES-DE does not read the `.info` file; it launches through its own system
definition. Add a custom entry at
`~/ES-DE/custom_systems/es_systems.xml`:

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

ES-DE already searches the Flatpak Cores directory, so the `.vsimg` files in
`%ROMPATH%/virtuasaturn` launch through RetroArch with the VirtuaSaturn core.
For the scripted profile-12 vdp1-breadth Deck acceptance pass, follow
[docs/es-de-route.md](docs/es-de-route.md).

## Honest limits

This release states every known limit. Read these before installing.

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
audio frames. The committed reference WAV's 44.1 kHz header is a playback label
over the synthetic cadence, not a resample target; no in-core resampler ships
in this release.

## Reproducibility caveat

The build recipe pins the Debian base image by digest and builds twice to prove
reproducibility within one build. The apt packages are not version-pinned and
resolve from the live bookworm repositories, so a rebuild at a different time is
not guaranteed byte-identical.

## License

VirtuaSaturn is licensed under the Apache License 2.0 (see `LICENSE`). The
vendored `libretro.h` is MIT-licensed (see `NOTICE` and `LICENSE-libretro`). No
Sega firmware, boot ROMs, retail discs, cartridge dumps or SDK material is
included.
