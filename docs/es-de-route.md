# Steam Deck acceptance route: profile-12 vdp1-breadth demo

This is the short acceptance route for the Steam Deck pass. It covers the
profile-12 `vdp1-breadth-demo.vsimg` only. The earlier audio preview and the
earlier profile routes are not re-tested here.

The pass is the script for the one human check of the exact release artifact.
Follow it on the same tarball whose SHA-256 you record, and record each of the
six observables below.

## Before you start

You need:

- The exact release tarball and its attached checksum file (the `.sha256`
  asset on the release page).
- RetroArch (Flatpak is the usual Steam Deck install). Note the RetroArch
  version you run: every row of the record carries it.
- The `vdp1-breadth-demo.vsimg` that ships inside the tarball.
- A controller with a D-pad, such as an Xbox controller, or the Deck's
  built-in D-pad.

Verify the tarball before installing:

```sh
sha256sum -c virtuasaturn-v*-linux-x86_64.tar.gz.sha256
```

Extract it and follow the Flatpak/Steam Deck install steps in
[INSTALL.md](../INSTALL.md): copy the core into the Flatpak Cores directory,
copy the `.info` into a writable Core Info directory, and point RetroArch at
it. Then add the ES-DE custom-system entry from
[INSTALL.md](../INSTALL.md) at `~/ES-DE/custom_systems/es_systems.xml` and put
`vdp1-breadth-demo.vsimg` under `%ROMPATH%/virtuasaturn`. ES-DE does not read
the `.info`; the custom entry launches the core directly.

## Steps

1. Boot the Deck to ES-DE.
2. Launch `vdp1-breadth-demo.vsimg` through the VirtuaSaturn system entry.
3. In RetroArch, open the core options and set `virtuasaturn_profile` to `12`.
   The option is read once at `retro_load_game`, so reload the content after
   changing it.
4. Observe the mode-4 palette-animation sprite whose four-entry palette cycles
   (see the expected observations below).
5. Press D-pad Right. This is the recorded input that advances the palette
   phase.
6. Press D-pad Left as a diagnostic check of the other direction.
7. Listen for audio. Silence is the expected observation.
8. Exit back to ES-DE and confirm the clean return.

## Expected observations

- The 8x8 sprite is visible: one mode-4 sprite drawn only through a one-level
  call/return list, with source dots above `0x0F` so a 4bpp decode cannot
  produce it.
- The sprite's palette visibly cycles: the four CRAM entries the sprite uses
  rotate, so the sampled pixel changes while the source bytes stay fixed.
- D-pad Right advances the palette phase faster than the autonomous rotation.
- D-pad Left cancels the autonomous advance, so the palette holds. This is a
  diagnostic check only and is outside the six recorded observables.
- Profiles 6-12 submit zero audio frames, so silence is expected on profile 12.
- The pass ends with a clean return to ES-DE.

If the call/return list fails, no sprite appears and a one-shot guest-fault
message prints, so the failure is visible rather than silent.

## Physical inputs to try

- **Xbox controller D-pad Right** (or the Deck's built-in D-pad): the recorded
  input; the palette phase advances.
- **Xbox controller D-pad Left** (or the Deck's built-in D-pad): a diagnostic
  input; holding it holds the current phase (the autonomous +1 cancels the -1).

If the palette does not respond to D-pad Right, check RetroArch **Settings ->
Input -> Port 1** binds and the controller autoconfig before recording a
failure. A profile-12 demo whose palette never rotates is a demo failure, not
an input setup problem.

Silence is a pass, not a failure: profile 12 is a silent profile by design.

## Record the result

Record each observable below. For a reduced digest-bound release the record is
the entry in the project's `release/CHECKLIST.md` (not shipped in this tarball);
for a full pass the six rows below are the record. The release notes are
regenerated at publish time from the tracked notes source and the untracked
owner record.

| Observable | Result | Tarball SHA-256 | Date | RetroArch version |
|------------|--------|-----------------|------|-------------------|
| Boots to ES-DE | | | | |
| launches the package as VirtuaSaturn (direct-load) with the staged core and `vdp1-breadth-demo.vsimg`, profile 12 selected | | | | |
| a mode-4 sprite whose four-entry palette visibly cycles | | | | |
| D-pad Right advances the palette phase | | | | |
| silence is the expected observation | | | | |
| clean return to ES-DE | | | | |

Each row carries the tarball SHA-256, the date and the RetroArch version. The
D-pad Left movement is a diagnostic check outside the six recorded observables;
it never becomes a seventh row.

## Limits

The full honest limits are in [INSTALL.md](../INSTALL.md), and the published
release notes carry them too:
[the release notes](https://github.com/szTheory/virtuasaturn/releases/latest).
This release has no retail Saturn disc, BIOS, firmware or boot ROM; model time
is synthetic, not Saturn hardware timing; and the release is experimental.
