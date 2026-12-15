# Steam Deck acceptance route: profile-9 demo (v0.1.0)

This is the short acceptance route for the `v0.1.0` Steam Deck pass. It covers
the profile-9 command demo only. The earlier `v0.1.0` preview covered
profile-5 audio; that is not re-tested here.

The pass is the script for the one human check of the exact release artifact.
Follow it on the same tarball whose SHA-256 you record, and record each of the
six observables below.

## Before you start

You need:

- The exact release tarball, `virtuasaturn-v0.1.0-linux-x86_64.tar.gz`, and the
  attached `virtuasaturn-v0.1.0-linux-x86_64.tar.gz.sha256`.
- RetroArch (Flatpak is the usual Steam Deck install). Note the RetroArch
  version you run: every row of the record carries it.
- The `command-demo.vsimg` that ships inside the tarball.
- A controller with a D-pad, such as an Xbox controller, or the Deck's
  built-in D-pad.

Verify the tarball before installing:

```sh
sha256sum -c virtuasaturn-v0.1.0-linux-x86_64.tar.gz.sha256
```

Extract it and follow the Flatpak/Steam Deck install steps in
[INSTALL.md](../INSTALL.md): copy the core into the Flatpak Cores directory,
copy the `.info` into a writable Core Info directory, and point RetroArch at
it. Then add the ES-DE custom-system entry from
[INSTALL.md](../INSTALL.md) at `~/ES-DE/custom_systems/es_systems.xml` and put
`command-demo.vsimg` under `%ROMPATH%/virtuasaturn`. ES-DE does not read the
`.info`; the custom entry launches the core directly.

## Steps

1. Boot the Deck to ES-DE.
2. Launch `command-demo.vsimg` through the VirtuaSaturn system entry.
3. In RetroArch, open the core options and set `virtuasaturn_profile` to `9`.
   The option is read once at `retro_load_game`, so reload the content after
   changing it.
4. Observe the background, the sprite and the progress bar (see the expected
   observations below).
5. Press D-pad Right. This is the recorded input.
6. Press D-pad Left as a diagnostic check of the other direction.
7. Listen for audio. Silence is the expected observation.
8. Exit back to ES-DE and confirm the clean return.

## Expected observations

- A tiled checkerboard background fills the screen.
- One sprite is visible near the left, starting at x=40.
- A vertical progress bar fills progressively over roughly ten runs and stays
  full once complete.
- D-pad Right moves the sprite right in 8-pixel steps and stops at x=200.
- D-pad Left moves the sprite left in 8-pixel steps and stops at x=0. This is a
  diagnostic check only and is outside the six recorded observables.
- Profiles 6-9 submit zero audio frames, so silence is expected on profile 9.
- The pass ends with a clean return to ES-DE.

## Physical inputs to try

- **Xbox controller D-pad Right** (or the Deck's built-in D-pad): the recorded
  input; the sprite moves right in 8-pixel steps to x=200.
- **Xbox controller D-pad Left** (or the Deck's built-in D-pad): a diagnostic
  input; the sprite moves left in 8-pixel steps to x=0.

If the sprite does not move, check RetroArch **Settings -> Input -> Port 1**
binds and the controller autoconfig before recording a failure. A profile-9
demo that never sees input is a setup problem, not a failed demo.

Silence is a pass, not a failure: profile 9 is a silent profile by design.

## Record the result

Record each observable below. The published record is the release notes'
**Owner Deck check** section; the release notes are generated at publish time
from the untracked owner record.

| Observable | Result | Tarball SHA-256 | Date | RetroArch version |
|------------|--------|-----------------|------|-------------------|
| Boots to ES-DE | | | | |
| launches the package as VirtuaSaturn (direct-load) | | | | |
| profile-9 demo progress (sprite and bar) | | | | |
| D-pad Right moves the sprite | | | | |
| silence is the expected observation | | | | |
| clean return to ES-DE | | | | |

Each row carries the tarball SHA-256, the date and the RetroArch version. The
D-pad Left movement is a diagnostic check outside the six recorded observables;
it never becomes a seventh row.

## Limits

The full honest limits are in [INSTALL.md](../INSTALL.md), and the published
release notes carry them too:
[VirtuaSaturn v0.1.0 release notes](https://github.com/szTheory/virtuasaturn/releases/tag/v0.1.0).
This release has no retail Saturn disc, BIOS, firmware or boot ROM; model time
is synthetic, not Saturn hardware timing; and the release is experimental.
