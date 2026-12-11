# Phase 46: Packaging and release truth - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-11
**Phase:** 46-packaging-and-release-truth
**Areas discussed:** Release artifact and layout, Honest limits and notes, Install and launch, Public-history audit and publication

---

## Release artifact and layout

| Option | Description | Selected |
|--------|-------------|----------|
| Pinned Docker build + tarball + SHA256SUMS | Six required files plus INSTALL.md, checksums | ✓ |
| Build on the host | Not reproducible and not the pinned target | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** The artifact is built inside the same pinned image that proves it; the tarball is the release unit.

---

## Honest limits and notes

| Option | Description | Selected |
|--------|-------------|----------|
| Enumerate every roadmap limit | Notes, README and .info all carry the list | ✓ |
| Minimal "experimental" note | Would understate the unsupported surface | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** The demo is authored content; no retail compatibility is claimed.

---

## Install and launch

| Option | Description | Selected |
|--------|-------------|----------|
| Native + Flatpak paths + ES-DE launch | Covers Steam Deck and desktop RetroArch | ✓ |
| RetroArch only, no ES-DE | Incomplete for the stated Deck route | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** The `.info` must sit in the Core Info directory, not the cores directory.

---

## Public-history audit and publication

| Option | Description | Selected |
|--------|-------------|----------|
| Full-history read-only audit, then publish | Scan all commits, then push and create v0.1.0 | ✓ |
| Publish without a full-history audit | Violates the owner's release gate | |

**User's choice:** Decided autonomously; publication is owner-authorized (AUTONOMY.md 2026-12-10).
**Notes:** A finding requiring history rewrite is an owner stop.

---

## Decided autonomously

[auto] [Artifact] — Q: "How is the release built and laid out?" → Selected: "Pinned Docker build, tarball with the six required files plus INSTALL.md, SHA256SUMS" (reversible technical — decided autonomously: packaging, local undo)
[auto] [Cadence] — Q: "How is repeatability captured?" → Selected: "scripts/release.sh plus a docs checklist" (reversible technical — decided autonomously: tooling, local undo)
[auto] [Version] — Q: "How are version and milestone related?" → Selected: "v0.1.0 release, notes map to milestone v1.9" (reversible technical — decided autonomously: metadata, local undo)
[auto] [Limits] — Q: "Where do honest limits live?" → Selected: "release notes, README and .info, enumerated from the roadmap" (reversible technical — decided autonomously: documentation, local undo)
[auto] [Install] — Q: "Which install paths are documented?" → Selected: "native and Flatpak RetroArch cores/info dirs plus an ES-DE launch path" (reversible technical — decided autonomously: documentation, local undo)
[auto] [Audit] — Q: "How is the public-history audit run?" → Selected: "read-only full-history scan for protected content, private paths, secrets and large binaries" (reversible technical — decided autonomously: read-only, local undo)
[auto] [Publish] — Q: "When is the release published?" → Selected: "only after audit, clean tree and verification; push main and create v0.1.0" (reversible technical — decided autonomously: owner-authorized one-way action)

## Claude's Discretion

Tarball filename, notes wording, audit command set and script structure.

## Deferred Ideas

None — discussion stayed within phase scope.
