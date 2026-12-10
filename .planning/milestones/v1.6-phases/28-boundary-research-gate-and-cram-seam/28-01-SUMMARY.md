---
phase: 28-boundary-research-gate-and-cram-seam
plan: "01"
subsystem: vdp2-cram
tags: [cram, vdp2, profile-7, typed-faults, headless]

requires:
  - phase: 27-proof-and-closure
    provides: profile-6 interrupts, synthetic raster and the headless gate
provides:
  - profile 7 enum and one-way name
  - vs_vdp2_tile_profile_info / vs_vdp2_tile_profile_get
  - typed colour-RAM window at 0x05F00000/0x25F00000 with word/long only
  - mode-0 first-half write mirror and CC/B/G/R decode helpers
  - tile_profile_cram_contract public-API test
  - docs/tile-profile.md pinned contract record
affects: [29-cell-plane-decode-and-composition, 30-original-guest-and-literal-oracles, 31-proof-and-closure]

actuals:
  tokens: 26000
  tasks: 4
  commits: 4

tech-stack:
  added: []
  patterns:
    - private device seam (src/vdp2.c/.h) beside scsp/scu
    - append-only profile and fault enums
    - size-aware CRAM window with validate-before-mutate

key-files:
  created:
    - src/vdp2.h
    - src/vdp2.c
    - tests/tile_profile_cram_contract.c
    - docs/tile-profile.md
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - src/headless.c
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
    - tests/profile6_contract.c
    - README.md
    - tests/profile6_mutant_contract.py
    - scripts/capture_cpu_baseline.py

key-decisions:
  - "CRAM_UNSUPPORTED covers a word/long CRAM access while RAMCTL[13:12] != 00."
  - "Misaligned word/long reports DATA_ALIGNMENT from the SH-2 alignment pre-check; MOV.B reports CRAM_ACCESS_WIDTH. Both are typed and change no state."
  - "Profile 7 inherits the profile-6 bitmap tuple this phase; the tile register tuple is Phase 29."
  - "The headless literal moves 46 -> 47 here; the milestone reaches 50 as later phases add three more tests."

patterns-established:
  - "CRAM window helper derives a 16-bit word index from an even base-relative offset and bounds the full access before indexing."
  - "The tile query follows the existing NULL-then-profile refusal order with output unchanged on refusal."

requirements-completed: [PROF-01, PROF-02, CRAM-01, CRAM-02, CRAM-03]

coverage:
  - id: D1
    description: "Profile 7 enum, one-way name and tile capability query"
    requirement: "PROF-01"
    verification:
      - kind: unit
        ref: "tile_profile_cram_contract: profile-7 identity and query"
        status: pass
    human_judgment: false
  - id: D2
    description: "Profiles 1-6 refuse the CRAM window and every new offset; profile-6 unknown-id update"
    requirement: "PROF-02"
    verification:
      - kind: unit
        ref: "tile_profile_cram_contract + profile6_contract"
        status: pass
    human_judgment: false
  - id: D3
    description: "Word/long CRAM admission with typed byte/misaligned refusals and no state change"
    requirement: "CRAM-01"
    verification:
      - kind: unit
        ref: "tile_profile_cram_contract: fault taxonomy"
        status: pass
    human_judgment: false
  - id: D4
    description: "2048 x 16-bit CRAM, zero after reset/load, mode-0 first-half mirror visible on read-back"
    requirement: "CRAM-02"
    verification:
      - kind: unit
        ref: "tile_profile_cram_contract: zero, mirror and longword reconstruction"
        status: pass
    human_judgment: false
  - id: D5
    description: "CC/B/G/R decode and palette*16+dot index with dot 0 transparent at N0TPON=0"
    requirement: "CRAM-03"
    verification:
      - kind: unit
        ref: "tile_profile_cram_contract: decode and palette index"
        status: pass
    human_judgment: false

metrics:
  duration: 27min
  completed: 2026-12-09
  status: complete
---

# Phase 28 Plan 01: Boundary, research gate and CRAM seam Summary

Profile 7 is public with a pinned tile capability query, and a typed colour-RAM window now stores and reads 16-bit entries through the mode-0 mirror while profiles 1-6 keep their exact behavior.

## Performance

- **Duration:** ~27 min
- **Started:** 2026-12-09T13:13:56-05:00
- **Completed:** 2026-12-09T13:41:07-05:00
- **Tasks:** 4
- **Files modified:** 21

## Accomplishments
- Added `VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7` and the one-way name `direct-load-sh2-tile-provisional`, with `vs_vdp2_tile_profile_info`/`vs_vdp2_tile_profile_get` reporting capability, geometry and an unavailable-feature mask without changing any existing struct, enum or signature.
- Added the `src/vdp2.c/.h` seam: 2048 x 16-bit CRAM, a size-aware window for both bases, word/long admission, mode-0 first-half write mirror, longword reconstruction, CC/B/G/R decode and a palette index helper.
- Appended fault kinds 21-22 (`CRAM_ACCESS_WIDTH`, `CRAM_UNSUPPORTED`) and wired the CRAM window through `core.c` with validate-before-mutate refusals; profiles 1-6 fall through to the existing `DATA_RANGE` path.
- Recorded the pinned research-gate contract in `docs/tile-profile.md` with `[S]/[I]` labels and printed page citations; 44EF is explicitly rejected for tile mode.
- `tile_profile_cram_contract` proves CRAM-01/02/03 and PROF-01/02; `profile6_contract` now treats 7 as supported and 8 as unknown.

## Task Commits

1. **Task 1: Profile-7 identity, CRAM seam and mirror round-trip** - `5a5414f` (feat)
2. **Task 2: Full CRAM fault taxonomy, zero/longword and decode cases** - `2cbc17c` (test)
3. **Task 3: Profiles-1-6 refusal, profile6 unknown-id 7->8 and pinned record** - `edf64a7` (test)
4. **Task 4: Wave-1 white-box link and compute paths** - `dfdee03` (test)

## Files Created/Modified
- `src/vdp2.h` - private CRAM seam declarations.
- `src/vdp2.c` - private CRAM state and pure decode helpers.
- `tests/tile_profile_cram_contract.c` - public-API contract for CRAM-01/02/03 and PROF-01/02.
- `docs/tile-profile.md` - pinned register/cycle/PNT/CRAM contract with citations.
- `include/virtuasaturn/core.h` - enum 7, two fault kinds, the tile info struct and query.
- `src/core.c` - predicates, profile-7 name/machine, CRAM window wiring, reset zeroing, CPU-state predicate.
- `src/headless.c` - the two new fault-kind names.
- `CMakeLists.txt`, `scripts/check.py` - new source, test registration and the 46 -> 47 literals.
- `tests/profile6_contract.c` - deliberate unknown-id 7 -> 8 update.
- Eight white-box tests - `#include "../src/vdp2.c"`.
- `tests/profile6_mutant_contract.py`, `tests/illegal_slot_mutation_contract.py`, `scripts/capture_cpu_baseline.py` - `vdp2.c`/`vdp2.h` in the copy and compile lists.

## Decisions Made
- CRAM_UNSUPPORTED is a word/long access while RAMCTL[13:12] != 00; misaligned word/long stays DATA_ALIGNMENT.
- Profile 7 inherits the profile-6 bitmap tuple until Phase 29 adds the tile tuple.
- The headless literal is 47 in this phase, reaching 50 across the milestone.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 2 - Missing Critical] Extra files in Task 4 for link closure**
- **Found during:** Task 4
- **Issue:** Making `core.c` call `vs_vdp2_*` broke the headless CLI switch and the mutant/copy-tree compile paths beyond the eight textual includes.
- **Fix:** Added the two fault-kind names to `src/headless.c`, `src/vdp2.c` to `tests/illegal_slot_mutation_contract.py`, `vdp2.c`/`vdp2.h` to `tests/profile6_mutant_contract.py`, and `src/vdp2.c` to `scripts/capture_cpu_baseline.py`.
- **Files modified:** src/headless.c, tests/illegal_slot_mutation_contract.py, tests/profile6_mutant_contract.py, scripts/capture_cpu_baseline.py
- **Verification:** `./scripts/check.sh --headless` passes.
- **Committed in:** `dfdee03`

---

**Total deviations:** 1 auto-fixed (Rule 2)
**Impact on plan:** Necessary for the wave gate to link and run; no scope creep.

## Issues Encountered
- The first wave-gate run reported `qualification_evidence_contract` failed transiently, likely from the interrupted executor's partial artifact. Two clean re-runs passed; no source change was needed.

## User Setup Required
None - no external service configuration required.

## Next Phase Readiness
- Profile 7 and the CRAM seam are ready for Phase 29 to admit the tile register tuple and render the cell plane.
- The tile cycle tuple, PNT form and register values are pinned in `docs/tile-profile.md`.
- Headless only; native/AppKit remains unauthorized and unobserved.
