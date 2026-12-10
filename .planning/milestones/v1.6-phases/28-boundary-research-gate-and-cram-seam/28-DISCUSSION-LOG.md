# Phase 28: Boundary, research gate and CRAM seam - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-09
**Phase:** 28-boundary-research-gate-and-cram-seam
**Areas discussed:** Public tile capability contract, Profile 7 one-way name

---

## Public tile capability contract

| Option | Description | Selected |
|--------|-------------|----------|
| Capability + geometry + unavailable mask | Availability flags, 8x8/4bpp/16-colour geometry, CRAM 2048 / 7-bit palette / 4-bit dot, 64x64 cells, integer scroll, under-sprites priority, unavailable mask, hardware_timing_qualified=0; mirrors existing profile structs | ✓ |
| Mask-only struct | Availability + unavailable mask + four headline numbers; callers hardcode CRAM size, palette and dot bits | |

**User's choice:** Accept recommended
**Notes:** Keeps callers free of hardcoded constants and consistent with `vs_graphics_profile_info` / `vs_audio_profile_info`.

---

## Profile 7 one-way name

| Option | Description | Selected |
|--------|-------------|----------|
| direct-load-sh2-tile | Short; does not signal provisional or CRAM | |
| direct-load-sh2-cram-tile-provisional | Explicit about CRAM, tile plane and provisional status; longest | |
| direct-load-sh2-tile-provisional | Marks provisional and extends the profile-6 suffix | ✓ (Claude's Discretion) |

**User's choice:** "Follow your recommendations." No recommendation was marked, so this was treated as delegated to Claude's Discretion.
**Notes:** Chose `direct-load-sh2-tile-provisional` to match the profile-6 `-provisional` suffix.

---

## Claude's Discretion

- Profile 7 name (above).
- Exact `unavailable_features` bit assignment for the tile mask, following the audio mask convention.

## Deferred Ideas

- Tile decode/composition/scroll (Phase 29), guest/oracle (Phase 30), proof ladder (Phase 31).
- Per-dot priority, indexed sprites, other tile modes (v1.7+).
