# Steam Deck acceptance route: profile-11 dual-plane demo (v0.2.0)

This is the short acceptance route for the `v0.2.0` Steam Deck pass. It covers
the profile-11 dual-plane demo only. The earlier profile-5 audio preview and the
v0.1.0 profile-9 pass are not re-tested here.

The pass is the script for the one human check of the exact release artifact.
Follow it on the same tarball whose SHA-256 you record, and record each of the
six observables below.

## Before you start

You need:

- The exact release tarball, `virtuasaturn-v0.2.0-linux-x86_64.tar.gz`, and the
  attached `virtuasaturn-v0.2.0-linux-x86_64.tar.gz.sha256`.
- RetroArch (Flatpak is the usual Steam Deck install). Note the RetroArch
  version you run: every row of the record carries it.
- The `dual-plane-demo.vsimg` that ships inside the tarball.
- A controller with a D-pad, such as an Xbox controller, or the Deck's
  built-in D-pad.

Verify the tarball before installing:

```sh
sha256sum -c virtuasaturn-v0.2.0-linux-x86_64.tar.gz.sha256
```

Extract it and follow the Flatpak/Steam Deck install steps in
[INSTALL.md](../INSTALL.md): copy the core into the Flatpak Cores directory,
copy the `.info` into a writable Core Info directory, and point RetroArch at
it. Then add the ES-DE custom-system entry from
[INSTALL.md](../INSTALL.md) at `~/ES-DE/custom_systems/es_systems.xml` and put
`dual-plane-demo.vsimg` under `%ROMPATH%/virtuasaturn`. ES-DE does not read the
`.info`; the custom entry launches the core directly.

## Steps

1. Boot the Deck to ES-DE.
2. Launch `dual-plane-demo.vsimg` through the VirtuaSaturn system entry.
3. In RetroArch, open the core options and set `virtuasaturn_profile` to `11`.
   The option is read once at `retro_load_game`, so reload the content after
   changing it.
4. Observe the two scrolling planes and the D-pad response (see the expected
   observations below).
5. Press D-pad Right. This is the recorded input that shifts the NBG1 band.
6. Press D-pad Left as a diagnostic check of the other direction.
7. Listen for audio. Silence is the expected observation.
8. Exit back to ES-DE and confirm the clean return.

## Expected observations

- Both planes are visible: the NBG0 and NBG1 backgrounds fill the screen
  together.
- The NBG0 and NBG1 backgrounds scroll at visibly different rates.
- D-pad Right shifts the NBG1 band.
- D-pad Left shifts the NBG1 band back. This is a diagnostic check only and is
  outside the six recorded observables.
- Profiles 6-11 submit zero audio frames, so silence is expected on profile 11.
- The pass ends with a clean return to ES-DE.

## Physical inputs to try

- **Xbox controller D-pad Right** (or the Deck's built-in D-pad): the recorded
  input; the NBG1 band shifts.
- **Xbox controller D-pad Left** (or the Deck's built-in D-pad): a diagnostic
  input; the NBG1 band shifts back.

If the band does not move, check RetroArch **Settings -> Input -> Port 1**
binds and the controller autoconfig before recording a failure. A profile-11
demo that never sees input is a setup problem, not a failed demo.

Silence is a pass, not a failure: profile 11 is a silent profile by design.

## Record the result

Record each observable below. The published record is the release notes'
**Owner Deck check** section; the release notes are generated at publish time
from the untracked owner record.

| Observable | Result | Tarball SHA-256 | Date | RetroArch version |
|------------|--------|-----------------|------|-------------------|
| Boots to ES-DE | | | | |
| launches the package as VirtuaSaturn (direct-load) | | | | |
| both planes visible, scrolling at visibly different rates | | | | |
| D-pad Right shifts the NBG1 band | | | | |
| silence is the expected observation | | | | |
| clean return to ES-DE | | | | |

Each row carries the tarball SHA-256, the date and the RetroArch version. The
D-pad Left movement is a diagnostic check outside the six recorded observables;
it never becomes a seventh row.

## Limits

The full honest limits are in [INSTALL.md](../INSTALL.md), and the published
release notes carry them too:
[VirtuaSaturn v0.2.0 release notes](https://github.com/szTheory/virtuasaturn/releases/tag/v0.2.0).
This release has no retail Saturn disc, BIOS, firmware or boot ROM; model time
is synthetic, not Saturn hardware timing; and the release is experimental.
