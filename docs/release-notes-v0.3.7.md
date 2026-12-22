# VirtuaSaturn v0.3.7

VirtuaSaturn v0.3.7 is a Linux x86_64 libretro core for RetroArch (including the
Flatpak install on Steam Deck). It runs authored direct-load demos, selecting the
machine profile with the `virtuasaturn_profile` core option (default 5); it is not
a Saturn replacement and it does not load retail discs, BIOS, firmware or
commercial games.

Release `v0.3.7` is a software version, separate from the GSD milestone id.

## Download

- Tarball: `virtuasaturn-v0.3.7-linux-x86_64.tar.gz`
- SHA-256 (tarball): {{TARBALL_SHA256}}
- Also attached: `virtuasaturn-v0.3.7-linux-x86_64.tar.gz.sha256`

The attached `.sha256` asset carries the digest of the exact tarball that was
published; verify the download against it, then `sha256sum -c SHA256SUMS` after
extracting.

The `SHA-256 (tarball)` value in the Download line is filled at publish time with
the digest of the exact published tarball, so these notes bind the published
digest; a local rehearsal digest is machinery evidence only.

## Install and launch

See the `INSTALL.md` in the tarball for native Linux, Flatpak/Steam Deck and
ES-DE steps. The bundled demos are authored direct-load images, not retail games.

## Changes

The shipped demos and the `virtuasaturn_profile` core-option selector are
unchanged, and this release makes no public capability change. It records private
probe evidence and evidence-chain hardening behind the existing interfaces.

## Limits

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

## Accepted non-blocking debt

- Real-time performance remains unmeasured; the core runs the authored demos, not
  timed hardware.
- The single human Deck check is recorded separately as the Owner Deck check
  section and does not change the interface or the shipped demos.
- The private retail probe and its captures stay outside this repository and never
  ship in a release artifact.

## Privacy

This release contains no firmware, game data, saves, captures, owner paths or
secrets. The private retail probe and its captures are opt-in, live outside this
repository, and never ship in a release artifact.
