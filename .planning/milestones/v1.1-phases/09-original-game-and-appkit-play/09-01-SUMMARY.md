---
phase: 09-original-game-and-appkit-play
plan: "01"
subsystem: original-guest-game
tags: [c17, sh2, smpc, vdp2, public-consumer, process-evidence]
requires:
  - phase: 08-guest-visible-smpc-pad
    provides: Public logical input and source-gated guest INTBACK reports
provides:
  - Reproducible original guest-owned four-cell game and final provenance manifest
  - Independent public RAM/pixel, full-frame determinism and replay observations
  - Required bounded real-process failure controls in native and sanitizer checks
affects: [09-02, 10-installed-playable-route-qualification]
tech-stack:
  added: []
  patterns: [guest-owned rules and raster, literal public oracles, existing bounded process collector]
key-files:
  created: [tests/fixtures/original-game/program.s, tests/fixtures/original-game/manifest.json, tests/original_game_contract.c, tests/original_game_record.py]
  modified: [CMakeLists.txt, scripts/build_sh2_tracer.py, scripts/check.py, src/core.c, tests/execution_contract.c, docs/api-contract.md, docs/qualification.md]
key-decisions:
  - Keep every game rule, input edge, semantic word and raster rectangle in the guest.
  - Admit only exact profile-3 TST immediate; earlier profiles retain their refusal behavior.
  - Reduce redundant guest stores to fit bounded verification; preserve all observations and existing deadlines.
requirements-completed: [EVID-02, PLAY-02, PLAY-03]
coverage:
  - id: D1
    description: Offline repeat-built original image and final source/tool/component provenance
    requirement: EVID-02
    verification:
      - {kind: integration, ref: 'scripts/build_sh2_tracer.py --fixture original-game --verify --self-test; tests/fixtures/original-game/manifest.json', status: pass}
    human_judgment: false
  - id: D2
    description: Guest movement, collection, progress and terminal state through independent public RAM/pixels
    requirement: PLAY-02
    verification:
      - {kind: e2e, ref: 'tests/original_game_contract.c#schedule/pixels/run', status: pass}
    human_judgment: false
  - id: D3
    description: Guest Start replay, held/conflicting controls and fresh whole/uneven state/frame equality
    requirement: PLAY-03
    verification:
      - {kind: e2e, ref: 'original_game_contract CTest; tests/original_game_record.py', status: pass}
    human_judgment: false
actuals:
  tokens: 13424
  tasks: 3
  commits: 6
plan_head_before: f3f3f71f464db96994a776033496548ddc813366
plan_head_after: d90092c661cd3d9689299dcf2ff4b041bfd3195c
duration: 18min
completed: 2026-11-10
status: complete
---

# Phase 9 Plan 1: Original Guest Game Summary

**Original SH-2 rules and rectangles independently reach win and replay through public logical input, RAM and copied raw frames.**

## Task Commits

| Task | Name | Commit | Files |
|---|---|---|---|
| 1 | Public move/collect tracer | `ea7cecb` | Original source/manifest, builder, public C runner, CMake |
| 2 | Full edge rules, win, replay and split invariance | `73bf646` | Guest source/manifest, runner, core, literal execution tests, API contract |
| 3 | Required process evidence and final provenance | `d90092c` | Runner/wrapper, CMake/check, final guest source/manifest, qualification delta |

RED commits: `e2aa359` (actual public readiness failed `ready_magic` against the preceding SMPC guest), `a544b3f` (new edge-history assertion and literal TST test failed), `9a0331b` (real successful game lacked the required complete observation record). Task-3 RED JSON remains ignored at `build/native/original-game-red.json`, SHA-256 `5b413a3f6522303c95b8dfa9c9e6431b226fe183a24246f0926bc3e3911438c3`. Earlier console observations have no retained full raw log; no reporter-validation history is inferred. Workflow TDD mode was disabled.

## Observed Checks

- Final `./scripts/check.sh` and `./scripts/check.sh --sanitize` passed in **15.212/37.076 seconds**, after the final code change. Every required registered check ran; aggregate game times were **2.869/8.595 seconds**. The canonical 58-second deadline and game CTest 15-second bound are unchanged.
- The final **1220-byte** image passed offline repeat ELF/raw identity, map/layout/disassembly admission and negative admission controls. Its sole authoritative content/provenance record is the [final manifest](../../../../tests/fixtures/original-game/manifest.json).
- Fixed input starts at 393216 ticks, followed by 49 intervals of 32768; total requested/consumed work is 1998848 ticks per instance, with each call at most 4096. Independent literal RAM/pixels cover wrong/duplicate collection, bounds, hold/release, opposing/simultaneous controls, two wins and replay. Fresh whole/uneven instances match all eight semantic words and complete raw frames/identity at initial and every scheduled checkpoint. Restart raster equals initial; Start history suppresses retrigger while the completed-sample counter and core time continue as documented.
- Actual children reject wrong semantics/pixels, absent input, missing/truncated/malformed frame observation, unsupported profile, guest fault, launch failure, timeout and signal crash. Timeout descendants are reaped. Cleanup refusal exercises the existing collector's signal-syscall seam on a real child; no result dictionary is fabricated. Relative identities and selected results live in ignored `build/{native,sanitize}/original-game-evidence.json` and canonical `check-evidence.json`.
- Literal `c800/c801/c880/c8ff` checks establish immediate zero extension, both T outcomes, high-bit cases, R0 preservation and unchanged profile-1/2 refusal. Existing checks remain green. Source/component/manual correspondence was inspected separately; independent phase implementation/security/goal review remains orchestrator-owned.

## Deviations from Plan

1. **[Rule 2 — contract documentation]** Added a short exhaustive-admitted-form update to `docs/api-contract.md` for the newly required TST, as authorized by the orchestrator (`73bf646`). No broader instruction admission or public symbol was added.
2. **[Rule 3 — bounded verification]** An initial sanitized game success child exceeded its eight-second collection bound; the canonical invocation failed at 47.379 seconds, within its unchanged deadline. Task 3 reduced actual guest work using adjacent-pixel long stores and retained static lanes, then pinned the shorter schedule and refreshed the final source/image identities. All original checkpoints and failure controls remain. A transient assembler operand error in that edit was corrected before successful admission (`d90092c`). Earlier failed canonical output was superseded by final passing reports; no stale log digest is claimed.

The expanded Task-3 source/manifest edits and adjacent API documentation are the complete footprint beyond the task-level file lists. Actuals use **53696 realized diff characters / 4**, not model/harness token usage; six commits are measured from the persisted plan ledger before metadata.

## Limits and Next Work

The [qualification delta](../../../../docs/qualification.md#original-local-game--phase-9-public-route) separates source facts, synthetic policy and software observations. Explicit bounded file/process access stays within the planned threat boundaries; no additional endpoint, authentication path or schema boundary was introduced. There are no blocking stubs or unrun plan verifications. Original local work is authorized; ownership proof, public license/redistribution, physical input/scanout, Saturn timing and normal firmware/CD boot are not established. Plan 09-02 owns actual AppKit play/capture; Phase 10 owns installed original-game qualification. No owner action is needed for this handoff.

## Self-Check: PASSED

All four created artifacts exist; all six task/RED commits are ancestors of the recorded final task HEAD. Final native/sanitizer reports are passing and identify the final source-built game. The task source closure is the eleven files listed in frontmatter; metadata is separate. Phase 9 remains in progress for Plan 09-02 and independent reviews.
