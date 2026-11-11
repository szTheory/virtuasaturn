---
phase: 13-vdp2-composition-and-original-graphics-play
plan: "02"
subsystem: graphics
tags: [c17, sh2, vdp1, smpc, deterministic, headless]
requires:
  - phase: 13-01
    provides: Bounded composition, atomic publication and independent diagnostic
provides:
  - Separate original guest-owned sprite game with interaction, ending and Start replay
  - Copyable public consumer with fixed semantic/pixel/frame/work observations
  - Offline repeat-build admission, failure-sensitive process validation and actual frame captures
affects: [14-installed-and-background-host-qualification]
tech-stack:
  added: []
  patterns: [fixed absolute inputs, instruction-derived stage waits, independent literal oracles, actual copied-frame evidence]
key-files:
  created: [tests/fixtures/original-four-cell-graphics/program.s, tests/fixtures/original-four-cell-graphics/manifest.json, tests/original_graphics_game_contract.c, tests/original_graphics_game_runner.py, docs/original-graphics-game.md]
  modified: [scripts/build_sh2_tracer.py, CMakeLists.txt, docs/graphics-profile.md]
key-decisions:
  - "Reuse only project-authored four-cell rules; keep the new guest identity, sprite commands, patterns and semantic record separate from original-game."
  - "Use EDSR drawing completion and separate 23894-iteration three-instruction waits for 71680 erase and composition units; retain fixed 2097152/524288 input cadence."
requirements-completed: [GPLAY-01, GPLAY-02, GPLAY-03, COMP-02, COMP-03]
coverage:
  - id: D1
    description: Guest-owned original graphics interaction, ending and replay
    requirement: GPLAY-01
    verification:
      - kind: e2e
        ref: "original_graphics_game: independent schedule, plus/diamond masks and RGB555 samples"
        status: pass
    human_judgment: false
  - id: D2
    description: Equal full frames, identity and semantic records at fixed boundaries
    requirement: GPLAY-02
    verification:
      - kind: integration
        ref: "tests/original_graphics_game_contract.c#run"
        status: pass
    human_judgment: false
  - id: D3
    description: Pending-output retention, reset/reload cancellation and independent diagnostic preservation
    requirement: GPLAY-03
    verification:
      - kind: integration
        ref: "original_graphics_game; graphics_profile_contract; vdp1_diagnostic_contract"
        status: pass
    human_judgment: false
  - id: D4
    description: Strict public process/admission controls and actual copied initial/win/replay frames
    verification:
      - kind: e2e
        ref: "original_graphics_game_contract: ignored build/graphics-headless/evidence/original-four-cell-graphics/evidence.json"
        status: pass
    human_judgment: false
actuals:
  tokens: 23536
  tasks: 3
  commits: 4
plan_head_before: 30190df49d94c68d935f3582f56b3d1924fd638d
plan_head_after: 73f1494ab213c9181a74bd77e122edd0629e5ea5
duration: 16min
completed: 2026-11-11
status: complete
---

# Phase 13 Plan 02: Original graphics play Summary

**A separate SH-2 guest owns sprite artwork, SMPC edges, four-cell rules, ending and replay, verified through fixed public semantic/frame observations.**

## Task Commits

| Task | Name | Commit | Files |
| ---- | ---- | ------ | ----- |
| 1 RED | Separate graphics identity and input/pixel contract | ba0f257 | tests/original_graphics_game_contract.c |
| 1 | Offline source-built guest through input and composed pixels | 933d78b | program.s, manifest.json, builder, CMake, public consumer |
| 2 | Ending/replay, partition/work equality and cancellation | a2d974e | manifest.json, public consumer |
| 3 | Failure-sensitive admission/process evidence and reusable route | 73f1494 | builder, CMake, consumer, runner, public docs |

Eight implementation files changed. Actual tokens are measured as 94144 realized
diff characters / 4; four commits are measured from the persisted plan ledger.

## Verification and measured bounds

- Task 1's contract first failed on the distinct ready-record assertion when run
  with the legacy image. The new source-built route then passed strict admission
  and the direct move/collect contract before expansion. Task 2 expanded the
  independent assertions over the complete reused guest rules.
- Final all-target Debug build used `VS_ENABLE_APPKIT=OFF`. The exact inspected
  fixture-excluded selection passed all 14 tests in 8.34 seconds: new direct/process
  game, distinct baseline/drawing diagnostic and validator, profile/work contracts,
  direct legacy game, discovery/output/load/SMPC/VDP2/assembled regressions. No
  installed validator, automatic fixture, native host or canonical check launched.
- Main inputs start at 2097152; 49 fixed intervals of 524288 end at 27787264.
  Every call is at most 4096 ticks. Fresh regular4096 and repeating1/17/997/4096/211
  runs agree on all eight semantic words, full 143360-byte frames, geometry,
  successful-transaction identity and accumulated CPU/device work at all 50
  boundaries. Independent masks, transparent corners, colors and rules establish
  meaning beyond equal output. Final frame identity is15.
- Initial readiness is observed at499712, with145672 device units. Initial erase,
  composition and publication are first observed at356352/430080/499712. Each
  erase/composition wait covers71682 instructions for71680 charged pixels; the
  maximum observed action-publication bound151552 fits the fixed cadence. Main
  final CPU/device counts are27787264/2186448. The manifest and process validator
  bind these actual observations, with at most4095-tick observation quantization.
- A distinct fixed input at460000 during composition later produces collection.
  Reset and reload during later composition cancel pending work; fresh runs
  reproduce initial and ending bytes. Separate lifecycle work is bounded by
  16977216 ticks; both main partitions plus lifecycle total at most72551744.
  Sampled pending stages preserve last-complete bytes/id; pre-first and canceled
  output is NOT_READY with unchanged storage. Engine/diagnostic tests retain
  independent fault/copy/opaque-black/overlap coverage from13-01.
- Offline source/linker/tool/product/ELF/layout/opcode and repeat-build admission
  passed17 controls. The public runner checks seven actual wrong-state/pixel/API
  controls plus timeout, crash, launch, bounded-output, JSON and reaping failures.
  It reuses one correct child per invocation. Final measured child/validator times
  were2.35/3.30 seconds, below10-second child and30-second CTest bounds.

## Retained evidence and architecture

The authoritative fixture provenance, rights limits, recipe, identity, record
layout and actual measurements live in its [manifest](../../../../tests/fixtures/original-four-cell-graphics/manifest.json).
The [route documentation](../../../../docs/original-graphics-game.md) explains the
copyable public consumer and captures. Actual initial/win/replay RGB555 bytes,
matching state/tick/frame-id JSON and derived PNG previews are retained under
ignored `build/graphics-headless/evidence/original-four-cell-graphics/`. IDs are
1/7/8 at2097152/15204352/17301504. Initial/replay hashes match; win differs.
`evidence.json` retains their exact hashes and the validated complete observation.
These are actual public copies, never images synthesized from expected vectors.

Executor semantic review observes guest-owned commands/patterns/SMPC/rules and
public-only observation/input in C. Pixel expectations do not feed the machine;
previews consume only copied output. No core/header or legacy source/manifest
changes occurred. This is a semantic review, not an ownership or hardware proof.
Parent source, guest-visual and goal verification remain pending.

## Deviations from Plan

None. Complete project-authored rules were reused in Task1's executable slice;
Task2 added the full independent ending/replay and interruption observations.
Implementation-time register admission and harness classification mistakes were
corrected before their task commits; no scope or architecture change was needed.

## Issues, stubs and remaining qualification

No known blocking issue, stub, skipped test or unrun required headless verification.
No dependency, protected asset, network, hardware or new authority was used.
Native/background and installed acceptance remain Phase14. Hardware timing,
scanout, audio, normal boot, broader compatibility and public rights remain
unqualified; historical stops stay in force. Phase13 stays active for parent
reviews and independent verification. No user action is needed.

## Self-Check: PASSED

Declared files exist, all four implementation/test commits are ancestors of HEAD,
and validated evidence plus three exact143360-byte copied frame payloads exist.
