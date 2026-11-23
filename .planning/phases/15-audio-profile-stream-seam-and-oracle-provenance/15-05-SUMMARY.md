---
phase: 15-audio-profile-stream-seam-and-oracle-provenance
plan: 05
subsystem: core-api
tags: [c17, profile-5, graphics-predicate, vdp1, ctest]

requires:
  - phase: 15-01
    provides: "profile 5 identity, is_audio_profile, scsp_busy seam, audio_profile_contract TAP 1-8"
provides:
  - "is_graphics_profile (profile 4 or 5) at every former profile-4 equality site in src/core.c; the enum token remains on one line only"
  - "vs_graphics_profile_get(5) returns profile-4 content with audio_available 1; terminal_waiting carries the !scsp_busy Phase-16 seam"
  - "audio_profile_contract TAP 9 profile4_inheritance (byte-identical frame, graphics work, advance results and VDP1 memory, profile 4 vs 5)"
  - "graphics_work_overflow preflight states also run on profile 5; graphics_profile_contract profile-5 block; profile_contract ordinal pins 4/5/S16"
affects: [15-02 docs, 15-03 fixture, 15-04 runner (expects 9 TAP lines), phase-16 slot engine]

actuals:
  tokens: 6044
  tasks: 2
  commits: 5
plan_head_before: 139594236143bad5c336541cf0251471977c0ab9
plan_head_after: 4d2d73a57d3815656990da49bfd283c3212fd0a8

tech-stack:
  added: []
  patterns:
    - "One graphics predicate before its first use; profile-specific enum equality lives only inside the predicate"
    - "Twin-instance inheritance check: same guest and chunk schedule on two profiles, compare every public output byte for byte"

key-files:
  created: []
  modified: [src/core.c, include/virtuasaturn/core.h, tests/audio_profile_contract.c, tests/graphics_profile_contract.c, tests/profile_contract.c, tests/graphics_work_overflow.c]

key-decisions:
  - "Profile 5 inherits all profile-4 graphics through is_graphics_profile; the profile-3 publish equality and the vs_profile_get name choice stay unchanged"
  - "The inheritance scene is a literal port of graphics_profile_contract compose_scene(0x83e0) plus three guest VDP1 readbacks, so the guest data-read path is observed too"

patterns-established:
  - "Site audits are backed by per-site throwaway mutation probes that delete objects and executables before each rebuild (make's 1 s mtime resolution otherwise skips relinks)"

requirements-completed: [AUD-01]

coverage:
  - id: D1
    description: "Profile 5 runs the composed profile-4 scene with identical advance results, graphics work, VDP1/RAM memory and byte-identical published frame and frame_id"
    requirement: AUD-01
    verification:
      - kind: unit
        ref: "tests/audio_profile_contract.c#profile4_inheritance"
        status: pass
    human_judgment: false
  - id: D2
    description: "Single predicate: one VS_PROFILE_DIRECT_LOAD_GRAPHICS line in core.c, 14 is_graphics_profile uses, overflow preflight inherited by profile 5"
    requirement: AUD-01
    verification:
      - kind: unit
        ref: "tests/graphics_work_overflow.c#overflow_states(profile 5)"
        status: pass
      - kind: other
        ref: "grep -c VS_PROFILE_DIRECT_LOAD_GRAPHICS src/core.c == 1"
        status: pass
    human_judgment: false
  - id: D3
    description: "vs_graphics_profile_get(5) equals profile 4 except audio_available 1; ids 1-3 and 99 refuse with outputs unchanged; profile 4 keeps audio_available 0; ordinals 4, 5 and S16 pinned"
    requirement: AUD-01
    verification:
      - kind: unit
        ref: "ctest -R '^(profile_contract|graphics_profile_contract|output_capabilities|audio_profile_contract)$'"
        status: pass
    human_judgment: false
  - id: D4
    description: "Existing headless suite unaffected; src/headless.c and src/host unchanged"
    verification:
      - kind: integration
        ref: "ctest --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$' (26/26)"
        status: pass
    human_judgment: false

duration: 9min
completed: 2026-11-23
status: complete
---

# Phase 15 Plan 05: Profile-5 Graphics Predicate Summary

**Profile 5 now runs every profile-4 graphics path through one `is_graphics_profile` predicate. On the same composed guest, profiles 4 and 5 give identical advance results, graphics work and VDP1 memory, plus a byte-identical copied frame. `vs_graphics_profile_get(5)` reports the profile-4 fields with `audio_available` 1.**

## Performance

- **Duration:** 9 min (2026-11-23T23:29:19Z to 2026-11-23T23:38:57Z)
- **Tasks:** 2 | **Files:** 6 modified

## Accomplishments
- core.c: `is_graphics_profile` sits between `is_audio_profile` and `is_direct_load_profile`. All 12 former sites now use it, and `is_direct_load_profile` uses it too. The profile-4 enum token remains on one line only, the predicate's return expression. The getter sets `audio_available` from `is_audio_profile`, and terminal_waiting now also requires `!scsp_busy`.
- TAP 9 `profile4_inheritance`: the same 8-step chunk schedule runs on both profiles until SLEEP. After every call it compares results, work, frame status, metadata and bytes, and it drains idle audio each call (frames == ticks/512). It then compares the VDP1 VRAM, surface, RAM and readback windows, terminal re-advance, and the getter for ids 1-3, 5 and 99.
- graphics_profile_contract keeps its refusal loop for ids 1-3 and adds a literal profile-5 block. profile_contract pins `VS_PROFILE_DIRECT_LOAD_GRAPHICS==4`, `VS_PROFILE_DIRECT_LOAD_AUDIO==5` and `VS_AUDIO_FORMAT_S16==1`.

## Task Commits

1. **Task 1: Single graphics predicate and the profile-4 inheritance check** - `b8b8eac` (test, RED), `20f2d2d` (feat, GREEN), `c6c3764` (test, data-read strengthening)
2. **Task 2: Profile-5 graphics block and ordinal pins** - `c345b92` (test)
3. **Header comment (deviation 3)** - `4d2d73a` (docs)

## TDD Record
- **RED (Task 1):** `audio_profile_contract_tests` exited 1. Tests 1-8 passed, then `not ok 9 - profile4_inheritance` at the graphics-work comparison: profile 5 refused `vs_instance_graphics_work_get`. graphics_work_overflow also failed for profile 5 (no VS_OVERFLOW). The classifier returned `RED_EVIDENCE_OK` (target_test_failed). The five Plan-01 `partition=` stdout lines were first rejected as non-TAP, so they are kept separately in the record and the TAP lines are unchanged. Semantic assessment: the target ran and failed on the planned comparison, not at build or load.
- **GREEN:** `20f2d2d`; the Task 1 subset passed 5/5.
- **Probes (throwaway, core.c restored byte-identical):** I reverted each of the 14 predicate uses one at a time, deleting objects and executables before each rebuild. 13 were caught on the first full pass. The `data_pointer` read branch went uncaught, so `c6c3764` adds guest readbacks, and the re-probe catches it. The overflow preflight is caught only by the profile-5 pass of graphics_work_overflow. Task 2 probes: profile-5 `audio_available` 0, profile-4 `audio_available` 1, and a profile-5-only surface width are each caught by graphics_profile_contract and TAP 9.

## Deviations from Plan

1. **[Rule 2 - Test strength] graphics_work_overflow runs its overflow states on profile 5.** The plan's T-15-18 mitigation cited this test, but it covered profile 4 only, so a missed preflight site would have passed. Commit `b8b8eac`.
2. **[Rule 2 - Test strength] Guest VDP1/EDSR readbacks added to the inheritance scene.** A probe showed the `data_pointer` graphics branch was otherwise unobserved. Commit `c6c3764`.
3. **[Rule 2 - Contract accuracy] core.h `vs_instance_copy_video_frame` comment now names profile 5**, which Plan 01 had flagged. The comment is the only change. Commit `4d2d73a`.

**Total deviations:** 3 (all Rule 2). **Impact:** stronger evidence and an accurate header. There is no behavior change beyond the plan.

## Issues Encountered
- The first probe pass reported results one probe late. Make's 1 s mtime resolution skipped relinks. Deleting the executables and library before each build fixed it, and every result above comes from the corrected runs.

## Known Stubs
- `scsp_busy` still returns 0 (the Plan 01 seam). terminal_waiting now consults it for Phase 16.

## Next Phase Readiness
- Plan 04 can require nine TAP lines through `ok 9 - profile4_inheritance`. Plan 02 can cite `check_profile4_inheritance` and the profile-5 graphics block in its preservation map.

## Self-Check: PASSED
- Files: all 6 modified files found. Commits b8b8eac, 20f2d2d, c6c3764, c345b92 and 4d2d73a are ancestors of HEAD, and the evaluation scope resolved 5 plan commits.
- Criteria: Task 1 passed 7/7 (token count 1, 1 inside the predicate, 14 uses, order audio/graphics/direct_load, `id<=5` 0, `scsp_busy` 1, TAP 9 then PASS). Task 2 passed 3/3 (1, 5 and 1 matches). Task 1 CTests 5/5 and Task 2 CTests 4/4. The headless wave gate passed 26/26 in 7.30 s, with `ctest -N` inspected first. The D-25 diff is empty.
