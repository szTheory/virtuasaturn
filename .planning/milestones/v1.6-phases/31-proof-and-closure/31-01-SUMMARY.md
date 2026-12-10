---
phase: 31-proof-and-closure
plan: 01
subsystem: testing
tags: [tile, mutant-ladder, copy-tree, tap, qualification, headless]

# Dependency graph
requires:
  - phase: 29-cell-plane-decode-and-composition
    provides: tests/tile_plane_contract.c (18 TAP cases) and the src/vdp2.h tile decode/render seam
provides:
  - tests/tile_mutant_contract.py — copy-tree mutant ladder for the eight named tile rules
  - tests/tile_plane_contract.c — 19 cases with an observable dot-0 control and a palette-index case
  - tile_mutant_contract registered as the 51st headless test with no UNIX/TARGET guard
affects: [31-proof-and-closure]

actuals:
  tokens: 5483
  tasks: 2
  commits: 2
plan_head_before: 97d0302f5f8af116d4eaadf654d4f04a224473e4
plan_head_after: fa8ccde2775fc901caf4389311fa35e5739780b3

tech-stack:
  added: []
  patterns:
    - "Copy-tree mutant ladder: copy contract + linked sources + headers, patch exactly one literal, compile under -Werror, require the owning TAP case to fail"
    - "Compile-failure control runs on every invocation so a non-compiling mutant is never counted as a pass"

key-files:
  created:
    - tests/tile_mutant_contract.py
  modified:
    - tests/tile_plane_contract.c
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - README.md
    - docs/qualification.md

key-decisions:
  - "Kept the 90 s CTest TIMEOUT: plain ladder measured 8.86 s (under 30 s) and sanitized 17.08 s, so the provisional margin stands."
  - "Falsified the eight named rules with twelve mutants; three PNT-field mutants share pnt_decode and two scroll mutants share render_scroll, both owning cases."
  - "Added a nonzero CRAM[0] store only inside check_literal_pixel so the dot-0 transparency mutant is observable without touching the shared scene helper."

patterns-established:
  - "Tile mutation harness mirrors tests/profile6_mutant_contract.py with a TAP-line matcher instead of a CHECK-text matcher."

requirements-completed: [QUAL-02]

coverage:
  - id: D1
    description: "Copy-tree mutant ladder compiles the baseline and twelve single-replacement mutants, runs each, and requires the owning TAP case to fail; a compile failure is rejected."
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "python3 -B tests/tile_mutant_contract.py --work-dir build/headless --compiler /usr/bin/cc"
        status: pass
      - kind: integration
        ref: "python3 -B tests/tile_mutant_contract.py --work-dir build/headless-sanitize --compiler /usr/bin/cc --sanitize"
        status: pass
    human_judgment: false
  - id: D2
    description: "Strengthened tile contract with an observable dot-0 control and an additive palette_index case (19 cases), all passing unpatched."
    requirement: QUAL-02
    verification:
      - kind: unit
        ref: "build/headless/tile_plane_contract"
        status: pass
    human_judgment: false
  - id: D3
    description: "tile_mutant_contract registered without a UNIX/TARGET guard as the 51st headless test, in REQUIRED/HEADLESS and LOCK_GROUPS[vs_build_tree], with README/docs counts at 51."
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize"
        status: pass
    human_judgment: false

duration: 8min
completed: 2026-12-09
status: complete
---

# Phase 31 Plan 01: Tile Mutant Ladder Summary

**A copy-tree mutant ladder proves all eight named profile-7 tile rules are falsifiable by one-line source mutants, with a compile-failure control and the test registered as the 51st headless check.**

## Performance

- **Duration:** 8 min
- **Started:** 2026-12-10T01:21:55Z
- **Completed:** 2026-12-10T01:29:23Z
- **Tasks:** 2
- **Files modified:** 7

## Accomplishments
- `tests/tile_mutant_contract.py` copies the contract, six library sources and their headers into a scratch tree under `build/`, applies exactly one literal replacement per row, compiles under `-Werror`, and requires the owning TAP `not ok N - <case>` line.
- Twelve mutants cover the eight named rules: nibble order; PNT palette/hflip/character supplements; palette index `palette*16+dot`; dot-0 transparency; SCX and SCY wrap; per-cell H and V flips; CHCTLA tile latch; PLSZ tuple admission.
- A compile-failure control runs every invocation and must be rejected as `:compile_failed`; a surviving or wrong-assertion mutant is a ladder failure.
- `tests/tile_plane_contract.c` gained a nonzero `CRAM[0]` store inside `check_literal_pixel` and an additive `palette_index` case, for 19 cases with no existing assertion changed.
- Registered `tile_mutant_contract` as the 51st headless test: `REQUIRED`/`HEADLESS`, `LOCK_GROUPS["vs_build_tree"]`, `len(HEADLESS) == 51`, README and `docs/qualification.md` prose 50 -> 51.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end tile mutant ladder and registration** - `8c3d778` (feat)
2. **Task 2: Falsify all eight named tile rules** - `fa8ccde` (feat)

**Plan metadata:** see final docs commit below.

## Files Created/Modified
- `tests/tile_mutant_contract.py` - copy-tree harness with twelve mutants and a compile-failure control
- `tests/tile_plane_contract.c` - `CRAM[0]` dot-0 control and additive `palette_index` case
- `CMakeLists.txt` - `tile_mutant_contract` registration, TIMEOUT 90, `RESOURCE_LOCK vs_build_tree`
- `scripts/check.py` - `REQUIRED`/`HEADLESS` name and identity `files` entry
- `tests/qualification_evidence_contract.py` - `len(HEADLESS) == 51` and lock-group member
- `README.md` - headless test count 51
- `docs/qualification.md` - Phase 31 count paragraph

## Measurements

| Run | Wall time |
|-----|-----------|
| Plain ladder (`build/headless`) | 8.86 s |
| Sanitized ladder (`build/headless-sanitize`) | 17.08 s |
| `./scripts/check.sh --headless` | pass (ctest 40.32 s) |
| `./scripts/check.sh --headless --sanitize` | pass (ctest 88.58 s) |

The plain ladder is under 30 s, so the `tile_mutant_contract` CTest TIMEOUT stays at the provisional 90 s (sanitizer margin). This is a new test's own bound; no existing bound changed.

## Decisions Made
- Kept the 90 s TIMEOUT from measurement rather than raising it: plain 8.86 s and sanitized 17.08 s fit comfortably.
- Used a TAP matcher (`^not ok [0-9]+ - <case>$`) instead of the profile-6 CHECK-text matcher, because the tile contract links sources rather than textual-including them and reports TAP.
- Compiled the contract together with the six copied sources in one `/usr/bin/cc` invocation (the contract links the library, it does not include it).

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered
None.

## User Setup Required
None - no external service configuration required.

## Next Phase Readiness
- QUAL-02's mutant half is proven: every named tile rule has an owning assertion a one-line mutant falsifies, and a non-compiling mutant never counts as a pass.
- The 51-test headless count and lock-group registration are in place for the remaining Phase 31 final-gate and qualification-record plans.

---
*Phase: 31-proof-and-closure*
*Completed: 2026-12-09*

## Self-Check: PASSED

- FOUND: tests/tile_mutant_contract.py
- FOUND: .planning/phases/31-proof-and-closure/31-01-SUMMARY.md
- FOUND: 8c3d778
- FOUND: fa8ccde

