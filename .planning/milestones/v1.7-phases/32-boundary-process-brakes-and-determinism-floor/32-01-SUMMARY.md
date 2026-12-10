---
phase: 32-boundary-process-brakes-and-determinism-floor
plan: 01
subsystem: docs-and-tile-seam
tags: [audit-closure, profile-7, contract-rows, pncn0, cram-decode, fixture-recipe, baseline]

# Dependency graph
requires: []
provides:
  - .planning/milestones/v1.6-AUDIT-CLOSURE.md (per-phase v1.6 security/Nyquist closure)
  - .planning/phases/32-boundary-process-brakes-and-determinism-floor/32-BASELINE.md (v1.7 headless baseline)
  - Corrected profile-7 public-contract rows in docs/api-contract.md
  - Five-offset refusal coverage in tests/tile_plane_contract.c
  - VS_VDP2_ADMITTED_PNCN0 / VS_VDP2_ADMITTED_PNT_SUPPLEMENT with a static assert
  - A production caller for vs_vdp2_cram_decode in the tile render
  - ORIGINAL_TILE_GAME_RECIPE validation, measured tool identities and two new negative controls
affects: [phase-33, phase-37, v1.7-closure]

actuals:
  tokens: 4990
  tasks: 3
  commits: 3
plan_head_before: 6591f07c4517a5d90edd1beade63f3fa10d91085
plan_head_after: d795435328669115444855e9c71759e599232060

tech-stack:
  added: []
  patterns:
    - "One macro ties admission to render: VS_VDP2_ADMITTED_PNCN0's low byte equals VS_VDP2_ADMITTED_PNT_SUPPLEMENT at compile time"
    - "The tile build argv is derived from ORIGINAL_TILE_GAME_RECIPE, so the manifest cannot drift from the commands"
    - "Baseline records the execution HEAD and the pre-plan HEAD separately"

key-files:
  created:
    - .planning/milestones/v1.6-AUDIT-CLOSURE.md
    - .planning/phases/32-boundary-process-brakes-and-determinism-floor/32-BASELINE.md
  modified:
    - docs/api-contract.md
    - docs/qualification.md
    - src/vdp2.h
    - src/vdp2.c
    - src/core.c
    - scripts/build_sh2_kernels.py
    - tests/tile_plane_contract.c
    - tests/original_tile_game_runner.py

key-decisions:
  - "Recorded the execution HEAD 6591f07 as the baseline and labelled 5e0ae49 as the pre-plan baseline, as the plan requires."
  - "Closed the security audits with an ASVS L1 review of the v1.6 additions and no high finding; the archived milestone audit is not rewritten."
  - "Validated Nyquist by mapping each v1.6 requirement to its automated owner, and re-dispositioned the Phase 31 sanitizer child as a pre-existing load-sensitive test with a trigger."
  - "Recomposed the CRAM RGB555 value from vs_vdp2_cram_decode outputs; it is byte-identical to masking bit 15 and gives the orphan helper a production caller."
  - "Measured readelf separately because it is not in the builder's admitted tool set; recorded xgcc, ld-new, objcopy, objdump and readelf under toolchain.measured."
  - "The existing tile manifest already equalled ORIGINAL_TILE_GAME_RECIPE, so manifest.json needed no edit."

metrics:
  duration: "~35 min"
  completed: 2026-12-09
  tasks: 3
  files_changed: 10
status: complete
---

# Phase 32 Plan 01: v1.6 debt closure and the v1.7 baseline Summary

Closed the owed v1.6 security/Nyquist audits, corrected the profile-7 public-contract drift,
fixed the five cheap v1.6 folds, and recorded the v1.7 headless baseline with no graphics
behavior change.

## What changed

- **v1.7 baseline.** `32-BASELINE.md` records execution HEAD `6591f07` (a3e68a5 or
  later), pre-plan baseline `5e0ae49`, 51 headless / 7 native / 58 required tests, and
  the installed payload 221,037 of 262,144 B (41,107 B free, 1,107 B slack against the
  40,000 B guard). All bounds are unchanged.
- **Profile-7 contract rows.** `vs_instance_create` names
  `VS_PROFILE_DIRECT_LOAD_SH2_TILE`; `vs_instance_get_cpu_state` covers profiles 6 and 7;
  `vs_instance_load_direct`, `vs_video_capability` and `vs_instance_copy_video_frame`
  name direct-load profiles 3, 4, 5, 6 and 7.
- **Five-offset refusal.** `check_profiles_refuse_tile_offsets` now loops profiles 3-6
  over `0x030`, `0x03a`, `0x040`, `0x042` and `0x0e4`, creating a fresh instance and a
  fresh one-store image per offset and asserting `VS_GUEST_FAULT_DATA_RANGE` at that
  address.
- **v1.6 audit closure.** `v1.6-AUDIT-CLOSURE.md` has four `## Phase 2x` sections, each
  with `security_audit:` and `nyquist:` dispositions and reasons; `docs/qualification.md`
  links it.
- **Cheap folds.** `VS_VDP2_ADMITTED_PNCN0` and `VS_VDP2_ADMITTED_PNT_SUPPLEMENT` are
  tied by a `_Static_assert`; `core.c` uses the first and the render uses the second plus
  `vs_vdp2_cram_decode`. The tile builder derives its assembler/linker/objcopy argv from
  `ORIGINAL_TILE_GAME_RECIPE`, validates the manifest recipe and tool-identity hex,
  records `toolchain.measured`, and adds `reject_changed_recipe` and
  `reject_malformed_tool_identity` to both the builder controls and the Python runner.

## Tasks and commits

| Task | Name | Commit |
|---|---|---|
| 1 | Baseline the headless gate and correct the profile-7 contract rows | `f4a12ad` |
| 2 | Close or re-disposition the v1.6 security and Nyquist audits | `d90fd49` |
| 3 | Wire the orphan CRAM decode, couple PNCN0 admission to render, validate the tile fixture recipe | `d795435` |

## Verification evidence

- `./scripts/check.sh --headless` → `pass`, 51 tests, non-canonical record
  `build/headless/headless-evidence.json`.
- `ctest -R '^(tile_plane_contract|tile_profile_cram_contract|original_tile_game_contract|tile_oracle_self_check)$'`
  → 4/4 passed; the guest and oracle digests are unchanged.
- Installed inventory: `actual` 221,037, `aggregate` 262,144, `status` pass.
- Acceptance greps: one `VS_PROFILE_DIRECT_LOAD_SH2_TILE`; three
  `direct-load profiles 3, 4, 5, 6 and 7`; one `profiles 6 and 7`; two
  `vs_vdp2_cram_decode` references in `src/vdp2.c`; `toolchain.measured` present in the
  generated `build-evidence.json` with all five tools.

## Deviations from Plan

None. `tests/fixtures/original-tile-game/manifest.json` was listed in `files_modified`
but the existing manifest already equalled `ORIGINAL_TILE_GAME_RECIPE`, so no edit was
needed.

## Known Stubs

None.

## Residual risk

- All evidence is headless and non-canonical; native/AppKit, Saturn hardware timing,
  retail/firmware/disc boot, other hosts and other host loads remain unobserved.
- The seam-only residuals named in the closure record (out-of-range `GRAPHICS_RANGE`
  retention, PNT flips, non-zero SCY, SCX=511 wrap) remain seam-only.
- The full sanitizer gate remains load-sensitive on the pre-existing
  `original_graphics_game_contract` 10 s child deadline; the trigger is recorded.

## Self-Check: PASSED

- `32-BASELINE.md`, `v1.6-AUDIT-CLOSURE.md`, the contract edits, the refusal test, the
  PNCN0 macros, the decode caller and the recipe validation all exist and are committed.
- Commits `f4a12ad`, `d90fd49`, `d795435` are ancestors of HEAD.
