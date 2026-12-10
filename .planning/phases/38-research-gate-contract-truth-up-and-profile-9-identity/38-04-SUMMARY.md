---
phase: 38-research-gate-contract-truth-up-and-profile-9-identity
plan: 04
subsystem: public-header-and-contract-truth-up
tags: [profile-9, contract-truth-up, header-comments, api-contract, qualification, process-brakes, headless-gate]

requires:
  - phase: 38
    plan: 03
    provides: VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9 and vs_vdp1_command_profile_get whose contract this plan publishes
  - phase: 38
    plan: 02
    provides: the same-cycle ordering contract section this plan asserts
  - phase: 34
    provides: the profile-8 sprite query row and the process-brakes profile-row guard pattern

provides:
  - Corrected public header comments naming profiles 6-9, 7-9, 2-9 and 3-9 where the predicates admit them
  - A vs_vdp1_command_profile_get API-contract row and a profile-9 graphics-profile section
  - A corrected --frame 5|6|7 qualification list with the profile-8 non-admission note
  - test_contract_truth_up and test_same_cycle_ordering_doc regression assertions

affects: [39-command-list-control, 40-per-sprite-priority, 42-proof-and-closure]

actuals:
  tokens: 7000
  tasks: 2
  commits: 2
  plan_head_before: ba37943945f38b3d83feaa992d705f84c1bbd36d
  plan_head_after: 7ed70539c32e51e17f0e757fd32223f57dfdc8c1

tech-stack:
  added: []
  patterns:
    - Comments-and-docs-only truth-up with a comments-only header diff
    - Casefold-and-collapse normalization for stale-phrase regression assertions
    - Additive API-contract row that leaves the prior profile-8 row byte-identical

key-files:
  created: []
  modified:
    - include/virtuasaturn/core.h
    - docs/qualification.md
    - docs/api-contract.md
    - docs/graphics-profile.md
    - tests/qualification_evidence_contract.py
    - tests/process_brakes_contract.py

key-decisions:
  - "Header comments now name the profile range each predicate actually admits: 6-9 for the SH-2, graphics, raster and CPU-state queries, 7-9 for the tile query, 3-9 for direct load, 2-9/3-9 for schedule_input, and profile-3 through profile-9 for the frame copy with 4-9 incrementing it."
  - "The vs_vdp1_sprite_profile_get comment stays Profile 8 only; the new profile-9 command query is exact-equality 9, so the sprite query is not widened."
  - "The api-contract profile-8 sprite row is left unchanged; the profile-9 row is appended after it and the profile lists are extended to 3-9/6-9."
  - "The process-brakes Phase 32 guard moves to the extended direct-load profiles 3-9 and profiles 6-9 literals in the same change, so the headless gate stays green."
  - "The qualification --frame list matches the CLI at 5|6|7 and records that profile 8 is not admitted, citing src/headless.c:1517, :1163 and :1957."

patterns-established:
  - "A truth-up is proven comments-only by diffing the header before commit and by a casefolded stale-phrase assertion that fails if a retired claim returns."

requirements-completed: [BND-02]

coverage:
  - id: D1
    description: "Every public header comment that omitted or misstated the admitted profile range now names the correct range, with the sprite query deliberately unchanged."
    requirement: "BND-02"
    verification:
      - kind: static
        ref: "python3 -I stale/corrected phrase assertion over include/virtuasaturn/core.h"
        status: pass
      - kind: unit
        ref: "tests/qualification_evidence_contract.py#test_contract_truth_up"
        status: pass
    human_judgment: false
  - id: D2
    description: "The qualification --frame list, API contract and graphics profile match the implemented profiles and CLI with no behavior change."
    requirement: "BND-02"
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless -R '^(qualification_evidence_contract|process_brakes_contract)$' --output-on-failure"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless (62 selected tests)"
        status: pass
    human_judgment: false

duration: 7min
completed: 2026-12-10
status: complete
---

# Phase 38 Plan 04: Contract Truth-Up Summary

**Corrected every stale public header profile-range comment, aligned the `--frame` list with the CLI at 5|6|7, appended the profile-9 `vs_vdp1_command_profile_get` API-contract row and graphics-profile section, and added casefolded stale-phrase assertions — comments and docs only, no behavior change, headless gate green at 62 tests.**

## Performance

- **Duration:** ~7 min
- **Started:** 2026-12-10T18:06:00Z (approx.)
- **Completed:** 2026-12-10T18:12:04Z
- **Tasks:** 2
- **Files modified:** 6 (0 created, 6 modified)

## Accomplishments

- Corrected the `core.h` comments to the admitted ranges: profiles 6-9 for the master SH-2 view, `vs_graphics_profile_get`, the raster policy, `vs_raster_profile_get` and `vs_instance_get_cpu_state`; profiles 7-9 for `vs_vdp2_tile_profile_get`; direct-load profiles 3-9 for `vs_instance_load_direct`; profiles 2-9 admission and 3-9 snapshot/active-low-SMPC for `vs_instance_schedule_input`; profile-3 through profile-9 for `vs_instance_copy_video_frame` with profiles 4-9 incrementing `frame_id`.
- Left the `vs_vdp1_sprite_profile_get` comment exactly "Profile 8 only".
- Changed the qualification `--frame` list from `--profile 6|7` to `--profile 5|6|7` and added the profile-8 non-admission sentence citing `src/headless.c:1517`, `:1163` and `:1957`.
- Appended the `vs_vdp1_command_profile_get` row to the API contract in the same sentence order as the sprite row, extended the create/cpu-state/load-direct/video-capability/copy-frame profile lists to 3-9/6-9, and left the profile-8 sprite row byte-identical.
- Added the "Profile 9 command-record and priority contract" section to `docs/graphics-profile.md` with the identity, the predicate integration table, the 38-GATE link and the deferred 8bpp/call-return/sprite-vs-sprite list.
- Updated the process-brakes Phase 32 guard to `direct-load profiles 3-9` and `profiles 6-9` so the headless gate stays green.
- Added `test_contract_truth_up` and `test_same_cycle_ordering_doc` to the evidence contract with `subTest` per assertion and named stale/corrected phrases.

## Task Commits

Each task was committed atomically:

1. **Task 1: Correct the public header comments that omit or misstate profiles 7 and 8** - `a02ac0a` (docs)
2. **Task 2: Correct the qualification and API-contract docs and add truth-up assertions** - `7ed7053` (docs)

**Plan metadata:** committed after this SUMMARY (docs: complete plan).

## Files Created/Modified

- `include/virtuasaturn/core.h` - comment-only profile-range corrections; no struct, enum, macro or signature change.
- `docs/qualification.md` - `--profile 5|6|7` and the profile-8 non-admission note.
- `docs/api-contract.md` - the `vs_vdp1_command_profile_get` row and extended profile lists; profile-8 sprite row unchanged.
- `docs/graphics-profile.md` - the additive profile-9 command-record and priority contract section.
- `tests/process_brakes_contract.py` - extended `direct-load profiles 3-9` and `profiles 6-9` assertions.
- `tests/qualification_evidence_contract.py` - `test_contract_truth_up` and `test_same_cycle_ordering_doc`.

## Decisions Made

- The truth-up names the range each predicate actually admits rather than a single inherited label, so the header matches `src/core.c`'s `is_sh2_profile`, `is_tile_profile`, `is_indexed_profile` and `is_direct_load_profile`.
- The profile-8 sprite query comment and API row are treated as frozen: the new profile-9 query is appended without widening or rewriting them.
- The process-brakes literals move in the same commit as the api-contract edit so no intermediate state can fail `./scripts/check.sh --headless`.

## Deviations from Plan

None - plan executed exactly as written. The plan's quoted line numbers for `tests/process_brakes_contract.py` had drifted, so the two assertions were replaced by content (the direct-load count and the CPU-state range) while the profile-8 enum assertion was correctly left in place; this matches the plan's stated intent.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Threat Flags

None. No new network, auth, file-access or schema surface. The truth-up is comments and docs only; the header diff was confirmed comments-only before commit, and the profile-8 sprite row/comment are unchanged (T-38-14). The full headless gate and the profiles 1-7 `0x13d34bad` preservation digest ran green (T-38-15).

## Known Stubs

None.

## Next Phase Readiness

- BND-02 is satisfied: the header comments name profiles 7-9 where admitted, the qualification `--frame` list matches the CLI at 5|6|7 with the profile-8 non-admission note, and the README 62-test count is unchanged.
- The truth-up is comments/docs/test-literal only; no struct, enum or signature changed and no time, size or tick bound was raised.
- `./scripts/check.sh --headless` passes all 62 selected tests (build 9.07 s, CTest 36.20 s).

---

*Phase: 38-research-gate-contract-truth-up-and-profile-9-identity*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: `include/virtuasaturn/core.h`
- FOUND: `docs/api-contract.md`
- FOUND: `docs/graphics-profile.md`
- FOUND: `docs/qualification.md`
- FOUND: `tests/qualification_evidence_contract.py`
- FOUND: `tests/process_brakes_contract.py`
- FOUND: commit `a02ac0a`
- FOUND: commit `7ed7053`
