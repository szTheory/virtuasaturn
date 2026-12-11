---
phase: 46-packaging-and-release-truth
plan: 01
subsystem: release-documentation
tags: [libretro, release, docs, retroarch, steam-deck, es-de, honest-limits]

# Dependency graph
requires:
  - phase: 45-input-and-audio
    provides: the profile-5 core behavior and honest capability limits documented in docs/libretro-core.md
provides:
  - release/limits.txt with the 11 canonical honest-limit phrases
  - INSTALL.md with native and Flatpak/Steam Deck install and launch truth
  - docs/release-notes-v0.1.0.md with the v1.9 mapping and tarball digest placeholder
  - README.md and virtuasaturn_libretro.info limit statements
  - release/CHECKLIST.md with the release gate, Owner Deck fields, version-bump and scrub sequence
affects: [46-02-public-history-audit, 46-03-release-tooling, 46-04-owner-deck-gate]

# Actuals (#2632) — chars/4 over the realized diff; commits measured from the plan ledger.
actuals:
  tokens: 5492
  tasks: 3
  commits: 3

# Tech tracking
tech-stack:
  added: []
  patterns: ["documentation-as-data limits gate", "manual install steps, no retroarch.cfg writer"]

key-files:
  created:
    - release/limits.txt
    - INSTALL.md
    - docs/release-notes-v0.1.0.md
    - release/CHECKLIST.md
  modified:
    - README.md
    - docs/libretro-core.md
    - virtuasaturn_libretro.info

key-decisions:
  - "The 11 canonical limit phrases live in release/limits.txt and are checked verbatim in the notes, README, .info, INSTALL.md and docs/libretro-core.md."
  - "Install docs teach Settings -> Directory -> Cores and Core Info and the Flatpak read-only /app/share/libretro/info override; the legacy ~/.config/retroarch/info default is removed."
  - "ES-DE launches through a custom es_systems.xml entry, not the .info."
  - "The tarball digest is a {{TARBALL_SHA256}} placeholder that scripts/release.sh substitutes in Plan 46-03."
  - "The Owner Deck check stays pending until the Plan 46-04 owner gate records pass or fail."

requirements-completed: [REL-01, REL-02, REL-03]

coverage:
  - id: D1
    description: "release/limits.txt holds exactly the 11 canonical honest-limit phrases"
    requirement: REL-02
    verification:
      - kind: automated
        ref: "awk 'NF{n++}END{print n+0}' release/limits.txt == 11"
        status: pass
    human_judgment: false
  - id: D2
    description: "INSTALL.md documents native and Flatpak core/Core Info paths, checksum verification, RetroArch -L launch and an ES-DE custom-system entry"
    requirement: REL-01
    verification:
      - kind: automated
        ref: "grep -Fq checks for the Flatpak paths, Core Info, ES-DE command, demo.vsimg and sha256sum -c SHA256SUMS"
        status: pass
    human_judgment: true
    rationale: "The grep proves required content is present, not that a reader can install and launch; the fresh Deck install/run check is the Plan 46-04 owner gate."
  - id: D3
    description: "docs/release-notes-v0.1.0.md states the v0.1.0/v1.9 mapping, tarball digest placeholder and all 11 limits"
    requirement: REL-02
    verification:
      - kind: automated
        ref: "grep -Fq '{{TARBALL_SHA256}}' and 'v1.9' plus the limits loop"
        status: pass
    human_judgment: false
  - id: D4
    description: "README.md, virtuasaturn_libretro.info and docs/libretro-core.md state all 11 limits; .info keeps its capability flags"
    requirement: REL-02
    verification:
      - kind: automated
        ref: "limits loop over the three files plus .info flag diff check"
        status: pass
    human_judgment: false
  - id: D5
    description: "release/CHECKLIST.md records the release gate, pending Owner Deck fields, version-bump locations and the authorized scrub/publish sequence"
    requirement: REL-03
    verification:
      - kind: automated
        ref: "grep checks for gate, scrub, version and script-stage strings plus the four Owner Deck lines"
        status: pass
    human_judgment: false

# Metrics
duration: 3min
completed: 2026-12-11
status: complete
---

# Phase 46 Plan 01: Packaging and release truth Summary

**Release documentation layer: a canonical 11-limit list, corrected native/Flatpak/ES-DE install and launch truth, v0.1.0 release notes with a digest placeholder, README/.info limit statements and a repeatable release checklist.**

## Performance

- **Duration:** 3 min
- **Started:** 2026-12-11T12:15:05Z
- **Completed:** 2026-12-11T12:18:05Z
- **Tasks:** 3
- **Files modified:** 7 (4 created, 3 modified)

## Accomplishments

- `release/limits.txt` with exactly the 11 canonical honest-limit phrases, reused verbatim across five documents.
- `INSTALL.md` with the eight tarball members, checksum verification, native and Flatpak core/Core Info directories, the read-only `/app/share/libretro/info` override, the RetroArch `-L` launch with the bundled `demo.vsimg`, and the ES-DE custom `es_systems.xml` entry.
- `docs/release-notes-v0.1.0.md` with the v0.1.0 -> v1.9 mapping, tarball name and `{{TARBALL_SHA256}}` placeholder, all 11 limits, the 44.1 kHz label explanation and the within-one-build reproducibility caveat.
- `README.md` Libretro core v0.1.0 section and a `.info` `notes` line carrying every limit; capability flags and `display_version` unchanged.
- `release/CHECKLIST.md` restating the release gate, the pending Owner Deck fields, the version-bump locations and the authorized scrub/publish sequence.

## Task Commits

Each task was committed atomically:

1. **Task 1: Canonical limits and install/launch truth** - `71dc5f0` (feat)
2. **Task 2: Release notes, README, docs and .info honest limits** - `c2807f7` (docs)
3. **Task 3: Release checklist and repeatable cadence** - `1510640` (docs)

**Plan metadata:** committed after this SUMMARY.

## Files Created/Modified

- `release/limits.txt` - the 11 canonical limit phrases
- `INSTALL.md` - tarball install/launch truth for native, Flatpak and ES-DE
- `docs/release-notes-v0.1.0.md` - v0.1.0 release notes
- `release/CHECKLIST.md` - repeatable release cadence and scrub/publish sequence
- `README.md` - Libretro core v0.1.0 section with limits
- `docs/libretro-core.md` - corrected Core Info guidance, ES-DE entry, limits
- `virtuasaturn_libretro.info` - `notes` line with all 11 limits

## Decisions Made

- One canonical limit list (`release/limits.txt`) is the negative-control lever; the docs gate requires each phrase verbatim in all five documents.
- The install docs teach the RetroArch settings rather than a guessed path; the legacy `~/.config/retroarch/info` default is removed.
- ES-DE compatibility is a custom `es_systems.xml` entry because ES-DE does not read the `.info`.
- The tarball digest is a placeholder substituted by `scripts/release.sh` in Plan 46-03; the Owner Deck check is pending until the Plan 46-04 gate.

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

- `docs/release-notes-v0.1.0.md`: `SHA-256 (tarball): {{TARBALL_SHA256}}` — intentional placeholder; `scripts/release.sh` substitutes the real digest in Plan 46-03.
- `release/CHECKLIST.md`: `Owner Deck check result: pending` — intentional pending field; the Plan 46-04 owner gate records `pass` or `fail`.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The canonical limit list and install/launch truth are ready for the Plan 46-02 audit and Plan 46-03 release verifier to check mechanically.
- REL-01's fresh Deck install/run clause remains the Plan 46-04 owner gate; this plan does not claim it.

---
*Phase: 46-packaging-and-release-truth*
*Completed: 2026-12-11*

## Self-Check: PASSED

- All 7 deliverable files exist on disk.
- All 3 task commits (71dc5f0, c2807f7, 1510640) are ancestors of HEAD.
- The plan-level limits check passes in all 5 documents; no machine source, `scripts/check.py`, `Dockerfile.libretro` or `.info` capability flag changed.
