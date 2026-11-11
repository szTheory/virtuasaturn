---
phase: 11-graphics-profile-and-diagnostic-seam
plan: "01"
subsystem: core
tags: [c17, graphics, profile, bounded-work, compatibility]
requires:
  - phase: 10
    provides: Established direct-load CPU, SMPC, VDP2 and original-game contracts
provides:
  - Public baseline-only profile 4 with typed policies and exact finite work quotas
  - Canonical copied guest CPU/input/SMPC/VDP2 baseline without frame publication
  - Atomic integer-boundary and old-profile preservation observations
  - Authoritative source-backed graphics lifecycle contract
affects: [11-02, 12-drawing, 13-composition, 14-qualification]
actuals:
  tokens: 15628
  tasks: 2
  commits: 3
plan_head_before: 91b37a6901c8fb604924ab0f494beb630efe0148
plan_head_after: 6a3eb78934c59ba2911c396891a4dcad20cabae8
tech-stack:
  added: []
  patterns: [copied typed graphics discovery, conservative uint64 preflight, canonical direct-load predicate]
key-files:
  created: [tests/graphics_profile_contract.c, tests/graphics_work_overflow.c, docs/graphics-profile.md]
  modified: [include/virtuasaturn/core.h, src/core.c, tests/profile_contract.c, CMakeLists.txt, docs/api-contract.md]
key-decisions:
  - "Profile 4 exposes baseline-only execution; eventual RGB555 metadata does not advertise current output."
  - "Full requested timestamp/CPU/device capacity is checked before guest stops; reservation is never reported as completed device work."
requirements-completed: [GPROF-01, GPROF-02]
coverage:
  - id: D1
    description: Public typed graphics identity, policies, finite limits and independently specified guest marker
    requirement: GPROF-01
    verification:
      - kind: integration
        ref: tests/graphics_profile_contract.c
        status: pass
      - kind: unit
        ref: tests/graphics_work_overflow.c
        status: pass
    human_judgment: false
  - id: D2
    description: Preserved profile IDs/enums/metadata, CPU/SMPC/VDP2/game semantics and refusal/accounting behavior
    requirement: GPROF-02
    verification:
      - kind: integration
        ref: docs/graphics-profile.md#executable-preservation-map
        status: pass
      - kind: integration
        ref: "ctest build/graphics-headless focused 14-test regression; 4.88 seconds"
        status: pass
    human_judgment: false
duration: 7min
completed: 2026-11-11
status: complete
---

# Phase 11 Plan 01: Graphics Profile and Preservation Summary

**Baseline-only graphics profile 4 executes copied guest CPU/SMPC/VDP2 code with typed finite quotas and atomic counter preflight, preserving earlier profiles.**

## Accomplishments

- New profile, metadata and work queries distinguish current availability from future drawing/composition. Old numeric enums and profile metadata remain exact.
- Public literal guests prove copied marker, VDP2 word readback and SMPC report semantics; zero/max/over-limit, loader boundaries, aliases, frame NOT_READY and refusal canaries are executable.
- Private near-UINT64_MAX tests cover whole-instance atomic preflight before no-image/runnable/sleep/fault states, exact integer maxima and real pending input/SMPC progress during CPU sleep.
- [Graphics contract](../../../../docs/graphics-profile.md) owns lifecycle admission, source citations, quota accounting and the enumerated preservation map. It distinguishes hardware source facts from model policy.

## Task Commits

| Task | Name | Commit | Key files |
|---|---|---|---|
| 1 (RED) | Add failing public graphics baseline marker | da07352 | graphics_profile_contract.c, CMakeLists.txt, 11-01-RED.json |
| 1 | Discover profile 4 and execute literal guest through canonical baseline | fcbbb6c | core.h, core.c, graphics_profile_contract.c |
| 2 | Verify compatibility and finite lifecycle contract | 6a3eb78 | profile_contract.c, graphics_work_overflow.c, CMakeLists.txt, graphics-profile.md, api-contract.md |

## Verification

Task 1's planned headless configure/build/CTest passed, with its required success marker. The final planned focused build and CTest selection passed all 14 selected tests in 4.88 seconds. Selected tests were graphics_profile_contract, graphics_work_overflow, graphics_legacy_game, profile_contract, output_capabilities, direct_load_contract, direct_load_assembled, smpc_contract, vdp2_frame_contract, execution_contract, execution_overflow, shared_machine_contract, media_contract and persistence_contract. New markers and the original-game JSON pass were inspected in the generated LastTest.log. The original game completed its unchanged semantic/pixel/replay and split-invariance checks.

No AppKit, canonical script, native application, installed-consumer fixture or hosted CI ran. This plan's verification consists only of software-model observations, not hardware qualification. No dependency or protected content was added. Post-code tests are fresh; no additional production change followed them. Whitespace validation passed. Actual tokens use realized committed diff characters/4 (62512/4), not runtime token usage; commit count is measured from the persisted plan ledger before this metadata commit.

## TDD Gate Compliance

RED compiled and executed the actual target, failing the intended public profile-4 creation prerequisite (VS_UNSUPPORTED instead of VS_OK). The unchanged TAP report and semantic assessment are retained in [11-01-RED.json](11-01-RED.json); the installed classifier returned RED_EVIDENCE_OK. The RED commit precedes GREEN. GREEN passes independent literal RAM, metadata and bus expectations; no refactor commit was necessary. Task 2 adds tests/contracts without changing production code.

## Assumption Dispositions and Change Triggers

| Assumption | Disposition from observed checks | Change trigger |
|---|---|---|
| GPROF-01 discovery flagged during planning | Resolved for baseline stage: exact ID/name/typed policies/availability/dimensions/category and transaction bounds, zero device work and literal guest marker pass | Engine arrival requires actual device work, persistent cursors, drain and all category/transaction-limit controls |
| GPROF-02 preservation flagged during planning | Resolved for enumerated software rows: exact old enums/metadata, loader/admission/accounting/SMPC/VDP2/game and refusal owners pass | Shared helper changes require relevant regression rows; no inference of hardware accuracy |
| Device execution | Pending Phase 12, explicitly unavailable | Real start/draw/END/erase/change, live-memory ordering, sleep drain and fault/limit controls |
| Composition/publication | Pending Phase 13, explicitly unavailable | Independent literal frame, identity, incomplete/fault retention and reset/reload controls |

The pending stages are planned scope, not stubs preventing this baseline goal. No skipped tests or unrun plan verification occurred.

## Decisions Made

Followed the approved profile/lifecycle policy. Profile 3 alone retains its periodic publication gate. Profile 4's quiescence includes real pending input and SMPC work; device job integration remains Phase 12. Conservative device reservation checks capacity without fabricating completed units.

## Deviations from Plan

None in product scope or behavior. [Rule 3 - Blocking] The pre-execution STATE still said no plans and could not be parsed by state.advance-plan. Added the required numeric plan position, then the SDK successfully advanced to plan 2 of 2. This is a bookkeeping-only repair. The configured main-branch commit override and authorized sandbox escalation were used for local commits. No branch/worktree was created. The test-first task uses separate RED and GREEN commits as required.

## Issues Encountered

The filesystem sandbox initially refused writing the git ledger. Authorized escalation completed the ledger and commits; no work remains blocked. No authentication gate occurred. No new endpoint, host file access or trust-boundary schema was introduced outside the plan's threat model. Source and caller boundaries retain bounded validation and unchanged refusal outputs.

## Next Plan Readiness

11-02 can build its separate original diagnostic against the public baseline. Drawing and composed-frame claims remain unavailable. Existing native automation and historical diagnostic stops remain preserved. No user setup is required.

## Self-Check: PASSED

All new artifacts exist. The three task commits are ancestors of HEAD. The canonical implementation and focused selected regression are verified; metadata updates are recorded separately.
