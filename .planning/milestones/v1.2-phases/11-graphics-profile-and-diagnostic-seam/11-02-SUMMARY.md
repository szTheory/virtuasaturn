---
phase: 11-graphics-profile-and-diagnostic-seam
plan: "02"
subsystem: testing
tags: [c17, sh2, graphics, diagnostic, provenance, independent-vectors]
requires:
  - phase: 11-01
    provides: Public baseline-only graphics profile 4 and preserved canonical CPU/SMPC/VDP2 paths
provides:
  - Original offline twice-built diagnostic with dedicated admission and measured tool/product identities
  - Public copied-load baseline with independent literal results, exact accounting and atomic refusal controls
  - Independent lifecycle/surface/composition vectors with explicit future activation and sensitive validation
affects: [12-drawing, 13-composition, 14-qualification]
tech-stack:
  added: []
  patterns: [public-only diagnostic consumer, bounded process classification, inactive independent literal vectors]
key-files:
  created:
    - tests/fixtures/vdp1-diagnostic/program.s
    - tests/fixtures/vdp1-diagnostic/manifest.json
    - tests/fixtures/vdp1-diagnostic/expected-vectors.json
    - tests/vdp1_diagnostic_contract.c
    - tests/vdp1_diagnostic_contract_runner.py
  modified: [scripts/build_sh2_tracer.py, CMakeLists.txt, docs/graphics-profile.md]
key-decisions:
  - "GPROF-03 evidence comprises source reproducibility, public baseline and retained-vector validation; drawing/composition remain pending Phases 12/13."
requirements-completed: [GPROF-03]
actuals:
  tokens: 16562
  tasks: 2
  commits: 4
plan_head_before: ed4a5a033ec104c5e1cddb9646de570e395800d6
plan_head_after: 4d45244b2dac7ae2797d03a63a199412825346e5
coverage:
  - id: D3
    description: Reproducible original diagnostic, public literal baseline, retained independent vectors and meaningful rejection controls
    requirement: GPROF-03
    verification:
      - kind: integration
        ref: tests/vdp1_diagnostic_contract.c
        status: pass
      - kind: integration
        ref: tests/vdp1_diagnostic_contract_runner.py
        status: pass
      - kind: integration
        ref: "build/graphics-headless focused 16-test selection; 1.95 seconds"
        status: pass
    human_judgment: false
duration: 13min
completed: 2026-11-11
status: complete
---

# Phase 11 Plan 02: Original Graphics Diagnostic Summary

**An original 512-byte GNU-built guest reaches independent profile-4 RAM/SMPC/VDP2 literals in 75 CPU attempts across regular and irregular calls; future graphics vectors remain explicitly inactive.**

## Accomplishments

- [Fixture manifest](../../../../tests/fixtures/vdp1-diagnostic/manifest.json) owns original-content/local-use/undecided-redistribution provenance, source/linker/tool recipe and identities, image bounds, literal observations and baseline expectations. Dedicated closed builder dispatch verifies identical repeated ELF/raw products and nine admission/tool controls. Core and original-game source/manifest are unchanged.
- Public-only consumer checks copied caller-image mutation, literal markers/report/readback, fault-none/WAITING, exact integer counters and zero device work with chunks 1, 8, 4096 and 3/1/17/2/31. Independent maximum-size code checks the 65536-byte admission cap, entry/range/alignment, zero/max/over-limit budgets, reset/reload, refusal storage and all NOT_READY frame bytes/info.
- [Independent vectors](../../../../tests/fixtures/vdp1-diagnostic/expected-vectors.json) retain lifecycle, second-source overlap, RGB black/transparency and second-end-code literals plus composition and scheduled ordering/drain/reset/retention/quota checks. Each has derivation and activation phase. The bounded runner validates their integrity and rejects an actual wrong-marker child with its dedicated mismatch signal, missing/malformed/altered records, fabricated active status and missing baseline success.

## Task Commits

| Task | Name | Commit | Key files |
|---|---|---|---|
| 1 (RED) | Assert independent diagnostic baseline marker | 09eed10 | vdp1_diagnostic_contract.c, CMakeLists.txt, 11-02-RED.json |
| 1 | Build and execute original public diagnostic baseline | dfa3c2e | program.s, manifest.json, build_sh2_tracer.py, public C consumer, CMakeLists.txt |
| 2 (RED) | Require independent pending graphics vectors | 1e3b8ea | expected-vectors.json, bounded runner, 11-02-VECTORS-RED.json |
| 2 | Retain independent graphics vectors and sensitive controls | 4d45244 | expected-vectors.json, bounded runner, CMakeLists.txt, graphics-profile.md |

## Verification

Task 1's planned headless configure/build/baseline CTest passed; the initial configured build/check took 3.72 seconds and baseline CTest 0.46 seconds. Its pre-commit repeat passed in 0.02 seconds. Dedicated fixture verification built twice offline and passed nine controls, including changed manifest source identity/marker, actual observed endian/map/range mutation and existing tool-identity controls.

Task 2's exact planned selected headless targets built, then all 16 selected tests passed in 1.95 seconds: diagnostic baseline/runner, graphics profile/overflow/legacy game, profile/output, direct-load/plain and assembled, SMPC, VDP2 frame, execution/overflow, shared machine, media and persistence. LastTest.log contains the mandatory baseline/overall markers and explicit pending drawing/composition lines. The separate vector-only assertion also passes. These timings measure local verification cost, not emulator throughput.

No AppKit, foreground/native app, canonical script, installed route, hosted CI, network fetch, dependency install, protected content or hardware observation was used. Phase review/goal verification is the orchestrator's next work. Actual tokens are realized committed diff characters/4 (66247/4 rounded up); four commits are measured from the persisted ledger before this metadata commit.

## TDD Gate Compliance

Both marked tasks have an executed assertion RED, accepted by the installed classifier as RED_EVIDENCE_OK, before their GREEN commits. [Baseline RED](11-02-RED.json) observes zero fresh RAM where the independently specified marker must be produced; creation/read succeed. [Vector RED](11-02-VECTORS-RED.json) loads valid JSON and fails the literal-vector assertion on the empty case list. Neither RED is a load/import/build/timeout failure. GREEN preserves the same independent marker/vector obligations and passes through the source-built consumer/runner. No refactor commit was needed.

## Assumption Dispositions and Change Triggers

| Assumption | Current evidence | Change trigger |
|---|---|---|
| GPROF-03 source/public baseline | Resolved: original offline repeated products, literal results, copied admission, integer accounting and sensitive controls pass | Source/tool/recipe or canonical baseline changes require the owning checks |
| Drawing/lifecycle vectors | Retained and validated, pending Phase 12; baseline never accesses VDP1 MMIO | Implement device jobs and execute actual surface/lifecycle/order/drain/quota assertions |
| Composition/publication vectors | Retained and validated, pending Phase 13 | Implement composition and observe actual literal pixels, frame identity and incomplete/fault/reset retention |

The inert future-entry/data symbols intentionally reserve diagnostic-owned inputs for scheduled work; they are not executed graphics or current coverage. No known stub prevents this plan's source-build/baseline goal. No skipped test or unrun planned verification remains.

## Deviations from Plan

None in scope or behavior. Required test-first work uses separate RED/GREEN commits for each task. The authorized main-branch commit override and sandbox escalation were used for local git metadata. A temporary Python bytecode file produced during tool inspection was removed; no generated file remains untracked.

## Issues Encountered

No product blocker or authentication gate. No new trust boundary outside the plan's source/tool, public guest and bounded child/vector surfaces was introduced. Existing native automation and historical diagnostic stops remain preserved.

## Next Plan Readiness

Phase 11 is ready for orchestrator review and goal verification. Phase 12 may activate real device assertions; Phase 13 owns composed-frame assertions. No user setup or action is needed for the review handoff.

## Self-Check: PASSED

All five new fixture/consumer/runner artifacts and the SUMMARY exist. All four task commits are ancestors of HEAD. The ledger measures four commits from the recorded base; selected headless checks and required markers pass, with no generated files left untracked. Core/header/original-game source and manifest have no plan diff.
