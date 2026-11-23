---
phase: 15-audio-profile-stream-seam-and-oracle-provenance
plan: 01
subsystem: core-api
tags: [c17, scsp, audio, profile-5, fifo, ctest]

requires:
  - phase: 14
    provides: profile 4 direct-load graphics core, output_ranges_overlap, clear_execution_state lifecycle
provides:
  - "Public profile 5 (VS_PROFILE_DIRECT_LOAD_AUDIO) identity, VS_AUDIO_FORMAT_S16, synthetic audio constants and 14 unavailable-feature bits (Phase-15 mask 0x3fff)"
  - "vs_audio_profile_get and the consuming drain vs_instance_audio_read (locked refusal order, all-or-nothing)"
  - "Advance FIFO preflight: profile 5 returns VS_NOT_READY before any mutation"
  - "Private src/scsp.c/.h: 512-tick frame clock, carry, 256-frame ring FIFO, idle render seam, scsp_busy seam"
  - "audio_profile_contract CTest (TAP 1-8, five partition lines, --wrong-cadence/--wrong-total controls)"
affects: [15-04 runner, 15-05 graphics predicate, phase-16 slot engine]

actuals:
  tokens: 12202
  tasks: 2
  commits: 3
plan_head_before: 413106b6aef035320d533d263b4c4731248e3602
plan_head_after: deefcb1f5c3c6014deabe85defc16f781d9ed261

tech-stack:
  added: []
  patterns:
    - "Per-tick scsp_tick after ++diagnostic_ticks, unconditional on faults (invariant produced*512 + carry == total_ticks)"
    - "Textually included SCSP unit: every scsp.c static carries the scsp_ prefix"

key-files:
  created: [src/scsp.c, src/scsp.h, tests/audio_profile_contract.c]
  modified: [include/virtuasaturn/core.h, src/core.c, CMakeLists.txt, tests/smpc_contract.c, tests/graphics_work_overflow.c, tests/execution_overflow.c, scripts/check.py, tests/installed_consumer.py]

key-decisions:
  - "No zero-capacity probe: vs_instance_audio_read refuses a NULL destination at every capacity; callers size from vs_audio_profile_info (CONTEXT discretion)"
  - "The overlap check covers min(capacity_frames, 256) * 4 destination bytes, clamped before multiplying, and runs before the short-capacity check (locked order, pinned by a both-conditions test)"
  - "core.c ORs the 14 public unavailable bits; 0x3fff is pinned only as a test literal, not a public macro"

patterns-established:
  - "Profile-5 contract binary: public API only, TAP lines from a case table, flag-selected negative controls that run only check_partitions"

requirements-completed: [AUD-01, AUD-02]

coverage:
  - id: D1
    description: "Profile 5 identity, S16 capability 512/1, audio profile info fields and 0x3fff mask public and pinned; profiles 1-4 unchanged"
    requirement: AUD-01
    verification:
      - kind: unit
        ref: "tests/audio_profile_contract.c#profile5_identity, #preserved_profiles"
        status: pass
      - kind: unit
        ref: "ctest -R '^(profile_contract|output_capabilities|graphics_profile_contract)$'"
        status: pass
    human_judgment: false
  - id: D2
    description: "Consuming drain gives floor(ticks/512) idle frames across five partitions and fault/SLEEP/no-image stops, with atomic refusals in the locked order"
    requirement: AUD-02
    verification:
      - kind: unit
        ref: "tests/audio_profile_contract.c#drain_refusals, #partitions, #stop_paths"
        status: pass
      - kind: unit
        ref: "build/audio-headless/audio_profile_contract_tests --wrong-cadence / --wrong-total (exit 1, frames_mismatch partition=regular_4096)"
        status: pass
    human_judgment: false
  - id: D3
    description: "Advance preflight refuses with VS_NOT_READY before mutation; reset and load_direct clear carry and FIFO"
    requirement: AUD-02
    verification:
      - kind: unit
        ref: "tests/audio_profile_contract.c#preflight, #lifecycle"
        status: pass
    human_judgment: false
  - id: D4
    description: "Existing headless suite unaffected (three textual-include tests build with scsp.c)"
    verification:
      - kind: integration
        ref: "ctest --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$' (26/26)"
        status: pass
    human_judgment: false

duration: 13min
completed: 2026-11-23
status: complete
---

# Phase 15 Plan 01: Audio Profile Stream Seam Summary

**Profile 5 is public, with S16 stereo at a synthetic 512-tick cadence, a 256-frame FIFO and mask 0x3fff. A per-tick SCSP frame clock in a new src/scsp.c feeds an all-or-nothing drain (`vs_instance_audio_read`), and advance refuses with VS_NOT_READY before any mutation when the FIFO could overflow. Output is idle zero frames only.**

## Performance

- **Duration:** 13 min (2026-11-23T23:13:37Z to 2026-11-23T23:26:20Z)
- **Tasks:** 2 | **Files:** 11 (3 created, 8 modified)

## Accomplishments
- core.h: profile 5, `VS_AUDIO_FORMAT_S16`, `vs_audio_time_policy`, synthetic constants (512, 256, 256, 8), 14 `VS_AUDIO_UNAVAILABLE_*` bits, `vs_audio_profile_info`/`vs_audio_read_info`, and the two new calls with their refusal-order docs. The advance, load_direct and schedule_input comments now name profile 5.
- core.c: `is_audio_profile` is defined before `is_direct_load_profile` and joins it. Also added: `scsp_reset` in `clear_execution_state`, the profile-5 name and the D-12 machine label, the capability, the getter, the drain, the preflight after the VS_OVERFLOW returns, and `scsp_tick` after `++diagnostic_ticks`. `VS_PROFILE_DIRECT_LOAD_GRAPHICS` count stays 13 and the reset body is unchanged.
- `audio_profile_contract` CTest (no fixtures) passes in 0.02 s. check.py REQUIRED and both source-identity lists now include it.

## Task Commits

1. **Task 1: Tracer, profile 5 drain returns idle frames** - `69a26bf` (test, RED), `8aa7d64` (feat, GREEN)
2. **Task 2: Expand the contract and register check lists** - `deefcb1` (test)

## TDD Record
- **RED (Task 1):** `build/audio-headless/audio_profile_contract_tests` exited 1 with `not ok 1 - tracer_stream` at `vs_profile_get(AUDIO,&profile)==VS_OK`. The classifier returned `RED_EVIDENCE_OK` (tap, target_test_failed). Semantic assessment: the target ran and failed on the planned profile-5 discovery assertion. It did not fail at build or load.
- **GREEN:** `8aa7d64`. Tracer passed, and the 7-test selection passed.
- **Task 2:** this expands coverage over behavior that Task 1 GREEN already implemented, so its checks passed on first run. To show they discriminate, I ran five throwaway core.c mutations, rebuilt each, and restored core.c afterward. Each was caught by the intended check:

| Mutation | Caught by |
|---|---|
| Fault-gated tick | stop_paths |
| No `scsp_reset` | partitions, stop_paths, lifecycle |
| Capacity checked before overlap | drain_refusals |
| Unclamped overlap length | drain_refusals |
| Preflight disabled | preflight |

## Deviations from Plan

1. **[Rule 3 - Blocking] The RED commit carried the declared interface and refusing stubs.** Without them the test fails at compile time, which counts as INVALID_RED. With them, RED fails on its first planned assertion. Commit `69a26bf`.
2. **[Rule 2 - Test strength] Added boundary stop cases.** A fault on tick 512 (511 NOPs) and SLEEP on tick 1024 (1023 NOPs) were added. The planned 1000- and 1100-NOP guests give the same frame count whether or not the stopping tick counts. Also added refusal cases: destination inside out_info, capacity 0 with frames pending, NULL destination at capacity 0, and NULL result while full. Commit `deefcb1`.
3. **[Implementation choice] Partition drains trigger on each 8192-tick crossing** (16 frames at 512), because pending frames cannot be observed without draining. This keeps the controls' first failure at the per-partition `frames_mismatch` comparison. Commit `deefcb1`.

**Total deviations:** 3 (1 blocking, 1 test strength, 1 implementation choice). **Impact:** no scope change. Contract behavior matches the plan.

## Issues Encountered
- The first mutation probe run used a stale library. Restoring core.c in the same second as the build left equal mtimes. I reran with explicit touches, and the final tree is clean and verified at `audio_profile_contract: PASS`.

## Known Stubs
- `scsp_push_idle` (src/scsp.c) and `scsp_busy` (always 0) form the planned idle-only seam. Phase 16 replaces them with slot playback, and the stubs are labeled in core.h and scsp.h.

## Next Phase Readiness
- Plan 05 must still route profile 5 through the graphics predicate. Until then, `vs_graphics_profile_get` refuses profile 5 and profile 5 publishes no video frames. The core.h graphics-getter comment already says "Profiles 4 and 5", as the plan directed. The `vs_instance_copy_video_frame` comment still names profiles 3 and 4.
- Plan 04 can parse `ok 1..8` plus five `partition=<name> ticks=32768 frames=64` lines, and the two control flags (exit 1, stderr `frames_mismatch`).

## Self-Check: PASSED
- Files: src/scsp.c, src/scsp.h, tests/audio_profile_contract.c and include/virtuasaturn/core.h all found.
- Commits: 69a26bf, 8aa7d64 and deefcb1 are ancestors of HEAD, and the evaluation scope resolved 3 plan commits.
- Verification: Task 1 7/7 and Task 2 2/2 CTests pass. Both negative controls exit 1. The AST check reports `source_identities missing: []`. The headless wave gate passes 26/26 (7.22 s), with `ctest -N` inspected first. D-25 diff is empty.
