---
phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
plan: 01
subsystem: graphics
tags: [vdp1, vdp2, indexed-sprites, research-gate, public-api]
requires:
  - 34-RESEARCH.md (settled seven-item gate)
  - profile-7 tile/CRAM seam
provides:
  - frozen 34-GATE.md record (run ID, commit, citations)
  - VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8 enum value
  - vs_vdp1_sprite_profile_info and vs_vdp1_sprite_profile_get
  - documented profile-8 raw-word surface contract
affects:
  - 34-02 (identity/predicates/registration consume the enum and query)
  - 34-03 (draw/composition implements the pinned surface contract)
tech-stack:
  added: []
  patterns:
    - profile-gated additive public query (mirrors vs_vdp2_tile_profile_get)
    - TAP-style headless C contract linked to the public library
key-files:
  created:
    - .planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-GATE.md
    - tests/sprite_profile_contract.c
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - CMakeLists.txt
    - docs/graphics-profile.md
    - docs/qualification.md
decisions:
  - "Gate frozen before any oracle/requirement with opaque run_id gate-34-7f3a9c2b1d4e and commit 861a82c"
  - "Profile 8 surface holds raw 16-bit colour-bank words decoded through CRAM; profiles 1-7 keep RGB555"
  - "Query reports PRIORITY_COMPARATOR unavailable in Phase 34; Phase 35 removes it"
metrics:
  duration: "~15m"
  completed: "2026-12-10"
status: complete
actuals:
  tokens: 4777
  tasks: 2
  commits: 2
plan_head_before: 861a82c2c685360f1f58c2a8e23cee86be718c30
plan_head_after: 630ec90f4133d4de397bc1efedf29f2cb6e54e03
---

# Phase 34 Plan 01: Research gate and profile-8 query contract Summary

Freeze the seven-item indexed-sprite research gate as a durable record and land
the profile-8 public query contract plus its raw-word surface documentation.

## What changed

- `34-GATE.md` freezes the seven gate items (surface encoding, opacity/priority
  source, tie order, `CMDCOLR` bank subset, `SPCTL` tuple, CRAM write point,
  raster sample point) with run ID `gate-34-7f3a9c2b1d4e`, frozen commit
  `861a82c`, date, per-item [S]/[O]/[I] label, and the headless-unobservable
  boundary.
- `include/virtuasaturn/core.h` appends `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8`,
  the `VS_VDP1_SPRITE_UNAVAILABLE_*` mask, the surface/CRAM/sample/tie policy
  enums, `vs_vdp1_sprite_profile_info` and the `vs_vdp1_sprite_profile_get`
  declaration.
- `src/core.c` implements the query: NULL → `VS_INVALID_ARGUMENT`; any non-8
  profile → `VS_UNSUPPORTED` with output untouched; profile 8 fills every pinned
  field, the unavailable mask and `time_model_version`.
- `tests/sprite_profile_contract.c` asserts every pinned field, the mask, the
  NULL precedence and unchanged-output refusals for profile 7 and id 99.
- `CMakeLists.txt` adds the `sprite_profile_contract` build target (no CTest
  registration in this plan).
- `docs/graphics-profile.md` adds the "Profile 8 indexed surface contract" and
  corrects the composition-sampling sentence to state the tile plane is
  trigger-latched at `FBCR=3` while the bitmap path stays live.
- `docs/qualification.md` adds the Phase 34 delta (headless count stays 57).

## Tasks

| Task | Name | Commit |
| ---- | ---- | ------ |
| 1 | Freeze the gate record and land the profile-8 query contract | `1ce8de3` |
| 2 | Document the raw-surface contract and correct the raster sample point | `630ec90` |

## Verification evidence

- Task 1 automated verify: configure + build `sprite_profile_contract` + run
  `sprite_profile_contract` → PASS. Acceptance greps for `run_id`,
  `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED`, `vs_vdp1_sprite_profile_get`,
  `VS_VDP1_SURFACE_INDEXED_BANK_WORD`, and the CMake target all present.
- Task 2 automated verify: greps for `raw 16-bit colour-bank`,
  `trigger-latched at`, `Profile 8 indexed surface contract` and `Phase 34` →
  PASS.
- `./scripts/check.sh --headless`: build, registry, selection and 61/62 tests
  passed; the single failure is the pre-existing
  `process_brakes_contract` "STATE is under 80 lines" assertion (STATE.md is
  exactly 80 lines at HEAD and is orchestrator-owned). No test, bound or
  profile-1-7 behavior changed. `sprite_profile_contract` is not registered in
  CTest, so the headless count stays 57.

## Deviations from Plan

None - plan executed exactly as written.

## Known Stubs

None.

## Threat Flags

None. The new query is a read-only capability report; no new network, auth,
file-access or trust-boundary surface was introduced.

## Deferred / out of scope

- `process_brakes_contract` fails on the pre-existing 80-line STATE.md digest.
  STATE.md is owned by the orchestrator and was not modified by this plan.
- Profile-8 draw behavior is deliberately not claimed here; it lands in 34-03.

## Residual risk

- The raw-word surface contract is a model-policy-backed public contract; it is
  documented and query-visible but not hardware-observed. Its behavioral proof
  is Phase 34-03.
- The query's `PRIORITY_COMPARATOR` bit is reported unavailable in Phase 34 by
  design; Phase 35 removes it when per-sprite priority lands.

## Self-Check: PASSED

- Created files exist: `34-GATE.md`, `tests/sprite_profile_contract.c`.
- Commits exist: `1ce8de3`, `630ec90` are ancestors of HEAD.
- Task verifies passed; pre-existing headless failure documented above.
