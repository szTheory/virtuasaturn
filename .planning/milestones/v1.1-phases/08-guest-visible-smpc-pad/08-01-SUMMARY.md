---
phase: 08-guest-visible-smpc-pad
plan: 01
subsystem: core-input
tags: [c17, sh2, smpc, deterministic-input, installed-consumer]
requires:
  - phase: 07-guest-configured-vdp2-frames
    provides: Generic guest data bus and copied raw RGB555 frames
provides:
  - Byte-only peripheral INTBACK with immutable issue snapshot
  - Original offline-built guest report-to-memory-to-pixel evidence
  - Relocated installed public input observation
affects: [09-original-game-and-appkit-play, 10-installed-playable-route-qualification]
tech-stack:
  added: []
  patterns: [transactional byte MMIO, input-completion-CPU ordering, independent literal report vectors]
key-files:
  created: [tests/smpc_contract.c, tests/smpc_contract_runner.py, tests/fixtures/smpc-pad/program.s, tests/fixtures/smpc-pad/manifest.json]
  modified: [src/core.c, include/virtuasaturn/core.h, CMakeLists.txt, scripts/check.py, scripts/build_sh2_tracer.py, tests/direct_load_contract.c, tests/installed/consumer.c, tests/installed_consumer.py, tests/profile_contract.c, docs/api-contract.md, docs/qualification.md]
key-decisions:
  - Preserve the documented 201000xx odd-byte view and sole peripheral-only tuple; admit no inferred physical alias.
  - Apply input, complete prior commands, then CPU; snapshot at COMREG and publish at the next tick without IRQ.
  - Reuse pinned offline GNU tools and the existing relocated installed consumer with independent failure controls.
patterns-established:
  - Logical input, pending snapshot and completed report are separate machine state.
requirements-completed: [INPUT-02, INPUT-03, INPUT-04]
coverage:
  - id: D1
    description: Guest byte INTBACK and active-low digital-pad reports
    requirement: INPUT-02
    verification:
      - {kind: integration, ref: 'tests/smpc_contract.c#run_literal/source_path/access_refusals/guest_faults', status: pass}
    human_judgment: false
  - id: D2
    description: Copied absolute input and deterministic issue/completion/lifecycle boundaries
    requirement: INPUT-03
    verification:
      - {kind: integration, ref: 'tests/smpc_contract.c#source_path/scheduling_and_lifecycle', status: pass}
    human_judgment: false
  - id: D3
    description: Guest-owned press/hold/release semantic and pixel changes through public and installed operations
    requirement: INPUT-04
    verification:
      - {kind: e2e, ref: 'tests/smpc_contract_runner.py; tests/installed_consumer.py', status: pass}
    human_judgment: false
actuals:
  tokens: 15366
  tasks: 3
  commits: 5
commits: 5
plan_head_before: d8ade95cd674b9653d1a847ea3d1e45f6f3f4172
plan_head_after: 29e9634dbc9b2acb517c14e955f665956124d3c2
duration: 13min
completed: 2026-11-10
status: complete
---

# Phase 8 Plan 1: Guest-visible SMPC Pad Summary

**Guest-issued INTBACK reads copied logical input and drives independently expected press, hold and release memory and pixels.**

## Accomplishments

- Profile 3 admits the exact odd-byte registers, SF arming and 00/CA/F0 + COMREG10 tuple. Completion publishes CC / F1 02 plus active-low buttons atomically from the issue snapshot. Refused guest operations preserve device work; public queue/advance/load refusals preserve state and caller outputs.
- The independent literal seam and original 440-byte GNU-built guest observe all 13 buttons, simultaneous/released reports, source-owned phase/counter stores, green/yellow/blue press/hold/release frames and black no-input. Fresh instances match selected memory and every frame byte under whole and uneven advances.
- The relocated installed public consumer observes repeated guest commands, report stores and actual press/release pixels. Wrong report, wrong pixel and absent-input executions fail. Earlier profile meanings and source-gated VDP2 masks remain preserved.

## Task Commits

| Task | Name | Commit | Files |
|---|---|---|---|
| 1 RED | Expose missing guest-visible pad path | d6528a3 | tests/smpc_contract.c, CMakeLists.txt, scripts/check.py, 08-01-RED.json |
| 1 | Implement byte SMPC and issue snapshot | 0e577f0 | src/core.c, include/virtuasaturn/core.h, tests/smpc_contract.c, tests/direct_load_contract.c |
| 2 | Source-built all-bit and causal coverage | 2633e82 | scripts/build_sh2_tracer.py, tests/fixtures/smpc-pad/program.s, tests/fixtures/smpc-pad/manifest.json, tests/smpc_contract.c, tests/smpc_contract_runner.py, CMakeLists.txt |
| 3 | Installed public observation and exact scope | 29e9634 | tests/installed/consumer.c, tests/installed_consumer.py, tests/profile_contract.c, docs/api-contract.md, docs/qualification.md |

Measured ledger range contains five commits: these four owned commits and concurrent Phase 9 planning commit aad5528. The actuals token value is a diff-size token estimate (proxy), ceil(61,462 task-owned diff characters / 4), excluding that unrelated planning diff and this summary; it is not measured LLM token usage. Sixteen task-owned files changed. Execution began 2026-11-10T21:06:53Z; final code committed at 21:18Z, followed by routine records.

## Observed Checks

- Recorded intentional RED: profile-3 scheduling returned UNSUPPORTED where the public test expected OK. The unmodified CTest JUnit report in 08-01-RED.json passed the installed RED classifier and semantic inspection; GREEN subsequently passed the same literal guest path.
- Offline builder verification/self-tests passed for the existing tracer and the new smpc-pad selector. Repeat ELF/raw products match; map/layout, tool/source identity, opcode and changed-report/pixel controls are checked. Earlier selectors retain their validation.
- Final `./scripts/check.sh`: passed, 13.949 seconds; configure/build/CTest 0.692/0.982/12.232 seconds.
- Final `./scripts/check.sh --sanitize`: passed, 34.068 seconds; configure/build/CTest 0.611/5.224/28.159 seconds. Every required registered test ran successfully. Sanitized SMPC contract: 1.233 seconds; installed observation: 6.597 seconds.
- Real-process negative controls change report/pixel expectations or remove input. Guest faults retain exact consumed ticks and PC/opcode/address; busy/unsupported and queue/lifecycle/overflow checks observe preserved future work or complete state as appropriate.
- `git diff --check` passed. Stub scan found no introduced stub. Task commits contain no deleted tracked file. Generated Python cache was removed; other agents' planning artifacts were preserved.

Generated evidence: build/{native,sanitize}/check-evidence.json, installed-consumer.json and fixtures/smpc-pad/build-evidence.json. Prose-only changes reuse the final observations. CTest dominates the measured local runs; existing package/tool setup is reused without caches, dependencies or concurrency changes.

## Decisions Made

Followed the locked source/model policy. The [API delta](../../../../docs/api-contract.md#phase-8-additive-contract-profile-3-smpc-digital-pad) is authoritative for admitted behavior; the [fixture manifest](../../../../tests/fixtures/smpc-pad/manifest.json) is authoritative for provenance and independent expectations. Source review supports the protocol fields; synthetic dispatch cadence and reset-off status remain model decisions rather than measured Saturn behavior.

## Deviations from Plan

- **[Rule 2 - Missing critical regression alignment]** Updated the adjacent tests/direct_load_contract.c capability assertion when profile 3 gained its real peripheral. The existing exact “no peripherals” assertion otherwise failed the canonical suite. Included in Task 1 commit 0e577f0.
- **[Rule 2 - Verification wiring]** Added tests/smpc_contract_runner.py so changed-report, changed-pixel and absent-input controls are actual bounded failed processes in the required contract test. Included in Task 2 commit 2633e82.
- Tasks 2 and 3 extended the proven slice with fixtures and consumer coverage; separate pre-implementation RED records were not retained for those expansion tasks. The first tracer has the recorded RED→GREEN sequence; this statement does not claim independent RED evidence for every task.

## Known Stubs

None.

## Threat Flags

None. The changed caller-input, guest-MMIO, fixture-tool and installed-package surfaces are covered by the plan's existing threat model.

## Next Phase Readiness

The game phase can consume the public copied queue and guest-visible polling path. Independent phase reviews and goal verification remain orchestrator work. Hardware/IRQ timing, physical input, broader SMPC behavior, game/AppKit qualification and standing rights/publication stops retain their existing scope.

## Self-Check: PASSED

All declared source, fixture, contract, documentation and summary files exist; all four owned task commits are ancestors of the recorded final code HEAD. Final native and sanitizer observations cover the committed implementation.
