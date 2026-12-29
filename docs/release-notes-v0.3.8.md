# VirtuaSaturn v0.3.8

VirtuaSaturn v0.3.8 is a Linux x86_64 libretro core for RetroArch (including the
Flatpak install on Steam Deck). It runs authored direct-load demos, selecting the
machine profile with the `virtuasaturn_profile` core option (default 5); it is not
a Saturn replacement and it does not load retail discs, BIOS, firmware or
commercial games.

Release `v0.3.8` is a software version, separate from the GSD milestone id.

## Download

- Tarball: `virtuasaturn-v0.3.8-linux-x86_64.tar.gz`
- SHA-256 (tarball): {{TARBALL_SHA256}}
- Also attached: `virtuasaturn-v0.3.8-linux-x86_64.tar.gz.sha256`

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

- Automatic publication now requires the tagged commit's build and libretro tests
  to succeed.
- The development-only retail model, which the core option cannot select, follows
  the documented SCU interrupt mask and status writes and reads the CD command
  code from the CR1 high byte.
- The undocumented SCU interrupt-mask bits are accepted and discarded; their
  effect is unknown.
- The shipped demos and the `virtuasaturn_profile` core-option selector are
  unchanged. There is no new visible capability, and this release makes no
  title-screen or compatibility claim.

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

## Live Deck checks

These live Steam Deck checks are pending for this release. None of them is
claimed as passed.

- ES-DE launch: pending
- Visible colour cycling: pending
- D-pad response: pending
- Quit back to ES-DE: pending

## Privacy

This release contains no firmware, game data, saves, captures, owner paths or
secrets. The private retail probe and its captures are opt-in, live outside this
repository, and never ship in a release artifact.
