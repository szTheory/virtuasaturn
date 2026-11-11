---
phase: 07-guest-configured-vdp2-frames
plan: "01"
subsystem: video
tags: [c17, sh2, vdp2, deterministic, rgb555]
requires:
  - phase: 06-direct-load-profile-and-sh-2-tracer
    provides: Bounded direct-load machine and pinned offline GNU SH tools
provides:
  - Guest-configured NBG0 bitmap scanout through a copied public frame API
  - Original assembled bitmap fixture with independent crop and color literals
  - Public transactional, lifecycle, alias, fetch and chunking observations
affects: [07-02, guest-visible-smpc-pad, original-game-and-appkit-play]
tech-stack:
  added: []
  patterns: [instance-owned completed frames, full-span device preflight, RAM-only fetch]
key-files:
  created:
    - tests/vdp2_frame_contract.c
    - tests/vdp2_frame_contract_runner.py
    - tests/fixtures/vdp2-frame/program.s
    - tests/fixtures/vdp2-frame/manifest.json
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - CMakeLists.txt
    - scripts/check.py
    - scripts/build_sh2_tracer.py
    - tests/profile_contract.c
    - tests/direct_load_contract.c
    - tests/tracer_record.py
key-decisions:
  - Keep frame publication synthetic at 1024 cumulative attempted dispatches, independent of advance call boundaries.
  - Preserve the existing unsupported JMP contract; use admitted JSR to observe RAM-only fetch refusal.
requirements-completed: [VIDEO-02, VIDEO-03, VIDEO-04]
coverage:
  - id: video-public-frame
    description: Guest-written NBG0 state produces copied RGB555 pixels and metadata
    requirement: VIDEO-02
    verification:
      - {kind: integration, ref: "tests/vdp2_frame_contract.c#check_assembled_fixture", status: pass}
    human_judgment: false
  - id: video-copy-lifecycle
    description: Frame copies and lifecycle operations preserve refusal postconditions
    requirement: VIDEO-03
    verification:
      - {kind: integration, ref: "tests/vdp2_frame_contract.c#check_capability_and_copy_contract", status: pass}
    human_judgment: false
  - id: video-cumulative-boundaries
    description: Guest transitions and device fetch restrictions survive different advance chunks
    requirement: VIDEO-04
    verification:
      - {kind: integration, ref: "tests/vdp2_frame_contract.c#check_boundary_transitions", status: pass}
      - {kind: integration, ref: "tests/vdp2_frame_contract.c#check_chunk_invariance_and_device_fetch", status: pass}
    human_judgment: false
actuals:
  tokens: 25515
  tasks: 3
  commits: 10
plan_head_before: 2d307a77b092f4533d02a5ea1684b4e66db7776e
plan_head_after: 7773fea4aff78e4cb1e2c482701ceec066f3ea2a
duration: 43min
completed: 2026-11-10
status: complete
---

# Phase 7 Plan 1: Guest-configured VDP2 Frames Summary

**Original SH-2 guests configure NBG0 and produce copied 320×224 RGB555 frames with cumulative synthetic identity and transactional device access.**

## Performance

- Started: 2026-11-10T19:53:10Z; completed: 2026-11-10T20:36:00Z (43 minutes including interrupted execution and continuation).
- Three tasks; 14 changed files including two retained RED evidence records.
- Actual tokens use realized diff characters divided by four. The measured ten commits include three concurrent routing/Phase 8 documentation commits; seven commits belong to this plan. The ledger range is retained without substituting a narrated count.

## Accomplishments

- Profile 3 alone admits bounded word/long VDP2 accesses and the source-disposed NBG0 tuple. A separate fetch accessor preserves executable WorkRAM-H admission. Each instance owns VRAM and completed output.
- `vs_instance_copy_video_frame` exports 143360 packed big-endian bytes, 640-byte rows, fixed geometry and frame identity, with explicit not-ready, blank and unsupported outcomes. Pointer, capacity and output-overlap refusals precede writes.
- The shared offline builder admits the original 308-byte bitmap fixture without another assembler or downloads; public checks compare literal colors, adjacent rows, visible corners and crop behavior, with a wrong-pixel negative control.
- Guest-driven lifecycle, invalid register-pair/byte writes, aliases, signed device loads, fetch faults, stopped execution, repeated polling and chunked transition observations remain bounded under the existing per-call limit.

## Task Commits

1. **Task 1 RED: define profile-3 frame capability** — `3517e1a` (`test`); `tests/vdp2_frame_contract.c`, `CMakeLists.txt`, `scripts/check.py`, task-1 RED evidence.
2. **Task 1 GREEN: copy guest-configured NBG0 frames** — `71cf7be` (`feat`); `include/virtuasaturn/core.h`, `src/core.c`, `tests/vdp2_frame_contract.c`, `tests/profile_contract.c`, `tests/direct_load_contract.c`, `tests/tracer_record.py`.
3. **Task 2: assemble the bounded bitmap guest** — `2e39760` (`feat`); `scripts/build_sh2_tracer.py`, fixture source/manifest, `tests/vdp2_frame_contract.c`, `tests/vdp2_frame_contract_runner.py`, `CMakeLists.txt`, `scripts/check.py`.
4. **Task 3 RED: refusal and fetch observations** — `d44f2d1` (`test`); `tests/vdp2_frame_contract.c`, task-3 RED evidence.
5. **Task 3 initial implementation: reach fetch through JMP** — `9d69127` (`feat`); `src/core.c`. Superseded by the next corrective commit; retained as actual execution history.
6. **Task 3 correction: preserve unsupported JMP** — `ed1f82e` (`fix`); `src/core.c`, `tests/vdp2_frame_contract.c`.
7. **Task 3 completion: boundary transitions and device readback** — `7773fea` (`test`); `tests/vdp2_frame_contract.c`.

## Observed Checks

| Check | Observation |
|---|---|
| Initial task-1 RED | Public video capability assertion executed and failed because profile 3 reported unavailable; retained [evidence](07-01-task1-red-evidence.json) describes the semantic failure. |
| Initial task-3 RED | Fetch test executed and failed because its JMP was unsupported before target fetch; retained [evidence](07-01-task3-red-evidence.json) describes that actual failure. It did not establish a missing JSR fetch guard or justify ISA expansion. |
| Continuation reproduction | Existing VDP2 target passed; `direct_load_contract:511` failed on the required JMP refusal after JMP admission. Replacing test JMP with existing JSR and removing admission made both focused contracts pass. |
| Transition/readback target | Passed after adding exact guest writes at attempts 2048/3072, valid→unsupported/blank→valid output, split-call equality, canonical signed word reads after alias writes, and VRAM/register fetch faults. Initial compile probes used an incorrect waiting-enum spelling; corrected to the existing public constant before execution. |
| `./scripts/check.sh` | Passed, no required test skipped. Configure 0.353 s, build 0.877 s, CTest 8.121 s; [machine evidence](../../../../build/native/check-evidence.json) is generated locally under `build/native/`. |
| `./scripts/check.sh --sanitize` | Passed with ASan/UBSan, no required test skipped. Configure 0.307 s, build 1.964 s, CTest 14.936 s; generated local evidence is `build/sanitize/check-evidence.json`. |
| Original tracer builder `--verify --self-test` | Passed with unchanged 296-byte image identity and four negative admission controls. Both canonical builds also exercise the VDP2 fixture runner and wrong-pixel rejection. |

These checks observe deterministic software behavior and original fixture expectations. They establish neither Saturn timing nor independent hardware accuracy. Exact register admission and primary manual links remain authoritative in [07-ADVERSARIAL.md](07-ADVERSARIAL.md); fixture provenance and tuple/literal expectations remain in [the manifest](../../../../tests/fixtures/vdp2-frame/manifest.json).

## Decisions Made

- Publish at each 1024 cumulative attempted dispatches after that dispatch's writes; count blank and unsupported boundaries. This is model policy, separate from hardware scanout.
- Preserve the Phase 6 instruction subset. An existing JSR reaches the device fetch refusal without adding JMP support.

## Deviations from Plan

**[Rule 1 - Bug] Removed unnecessary JMP admission.** The interrupted executor implemented JMP to satisfy an overconstrained fetch test, breaking a prior direct-load assertion. The continuation used JSR and removed only that admission. Verification and commits are recorded above.

**[Rule 2 - Critical coverage] Added minimal missing public observations.** Existing static configurations and final chunk equality did not observe replacement of an already completed frame. Added boundary transitions, full refusal sentinels, signed alias readback and register-address fetch refusal within the same bounded contract; no new target, dependency or ISA expansion.

**Verification history limitation:** Task 2 has no separate retained pre-implementation RED report. The task-1 and task-3 RED records are preserved as observed; no additional historical RED evidence is claimed. The configured global TDD runtime gate was disabled, and the plan type is `execute`.

## Issues Encountered

Execution was handed off after task-3 commits while the legacy JMP assertion was failing. The continuation resumed task 3 without reexecuting completed task implementations and resolved the failure before the final canonical checks. No authentication gate, protected input, new dependency or intentional file deletion occurred.

## Next Plan Readiness

Plan 07-02 still owns installed/relocated frame observations and the authoritative API/qualification documentation delta. Phase 7 remains in progress; this summary does not claim that plan or the phase is complete. No user action is needed for the orchestrator to continue authorized work.

## Self-Check: PASSED

All declared outputs and the additional contract runner exist. All seven plan commits are ancestors of the recorded head; `git diff --check` passes. Native and sanitizer canonical commands passed after the last source change. The measured ledger range and actual source/test files are recorded above.
