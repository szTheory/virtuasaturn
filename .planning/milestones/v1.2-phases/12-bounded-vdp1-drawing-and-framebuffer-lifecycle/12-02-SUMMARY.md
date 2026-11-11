---
phase: 12-bounded-vdp1-drawing-and-framebuffer-lifecycle
plan: "02"
subsystem: testing
tags: [vdp1, sh2, diagnostic, provenance, bounded-runner]
requires:
  - phase: 12-01
    provides: Canonical bounded drawing, raw drawing-owner reads and lifecycle observations
provides:
  - Twice-built original guest drawing entry with independent literal pixel and ownership observations
  - Active Phase 12 case-to-public-assertion map and bounded failure controls
affects: [phase-12-review, phase-13-composition]
tech-stack:
  added: []
  patterns: [separate baseline and drawing entries, observed active-vector owners, reused public engine predicates]
key-files:
  created: []
  modified: [tests/fixtures/vdp1-diagnostic/program.s, tests/fixtures/vdp1-diagnostic/manifest.json, tests/fixtures/vdp1-diagnostic/expected-vectors.json, scripts/build_sh2_tracer.py, tests/vdp1_diagnostic_contract.c, tests/vdp1_diagnostic_contract_runner.py, CMakeLists.txt, docs/graphics-profile.md]
key-decisions:
  - Reuse exact successful public graphics-contract assertions for live sampling, cancellation, malformed commands and reachable limits; active vector flags alone cannot pass.
  - Preserve the 75-attempt baseline entry and label its drawing observations not executed; the separately admitted drawing entry establishes active Phase 12 coverage.
requirements-completed: [DRAW-01, DRAW-02, DRAW-03, DRAW-04, DRAW-05]
coverage:
  - id: D1
    description: Source-built guest normal sprites and independent surface literals
    requirement: DRAW-01
    verification: [{kind: integration, ref: "vdp1_diagnostic_drawing#drawing_partition", status: pass}]
    human_judgment: false
  - id: D2
    description: Guest reports, erase/change ownership and next-start CEF/BEF latches
    requirement: DRAW-02
    verification: [{kind: integration, ref: "tests/vdp1_diagnostic_contract.c#drawing_partition,lifecycle_observations", status: pass}]
    human_judgment: false
  - id: D3
    description: Reachable work exhaustion and derived category bounds
    requirement: DRAW-03
    verification: [{kind: integration, ref: "graphics_profile_contract#reachable_limits; vdp1_diagnostic_contract#validate_active", status: pass}]
    human_judgment: false
  - id: D4
    description: Partition invariance, zero calls, live sampling and sleep drainage
    requirement: DRAW-04
    verification: [{kind: integration, ref: "vdp1_diagnostic_contract#drawing_partition,validate_engine", status: pass}]
    human_judgment: false
  - id: D5
    description: Malformed input, cancellation and failure-sensitive runner controls
    requirement: DRAW-05
    verification: [{kind: integration, ref: "vdp1_diagnostic_contract#mutation_controls,process_controls", status: pass}]
    human_judgment: false
actuals:
  tokens: 16536
  tasks: 2
  commits: 2
plan_head_before: 218681d7f633479031d2a69829ef0e7523e932a4
plan_head_after: 43ad1f86dad3bd210732fe0f33e2ae86160c14b5
duration: 11min
completed: 2026-11-11
status: complete
---

# Phase 12 Plan 02: Source-built VDP1 Diagnostic Summary

**The separately assembled guest now draws three original sprites, reports raw framebuffer words, erases the front surface and changes ownership under independent literal checks.**

## Task Commits

| Task | Name | Commit | Key files |
|---|---|---|---|
| 1 | Execute source-built drawing and independently read pixels | 9b50f86 | diagnostic source/manifest, builder, public C consumer |
| 2 | Activate observed vectors and bounded failure controls | 43ad1f8 | vectors, runner/C consumer, CMake, graphics policy and current status/provenance |

## Verification

- Task 1's exact configure/build/drawing/baseline command passed. Offline admission built identical ELF/raw products twice, retained all 15 admission controls and validated actual entry/code boundaries and drawing opcodes. Current image is 2816 bytes; exact identities, tool provenance and local-use/undecided-redistribution authority remain in the [manifest](../../../../tests/fixtures/vdp1-diagnostic/manifest.json).
- Four drawing partitions (1, 8, 4096 and 3/1/17/2/31) plus zero calls agree on 197346 CPU attempts/ticks and 131164 device units: 64 fetched words, 20 source reads, 8 writes and 131072 erase pixels. Independent C row literals include opaque black/transparent zero, second-end-code termination and second-source overlap. Guest framebuffer/EDSR loads report matching values. After change, raw CPU memory names the erased former front; no display-memory read is claimed.
- Public variants establish idle/no-device work, one-word incomplete fetch, END without erase/swap, and the first next-start fetch with CEF=0/BEF=1. Completed-video copy remains NOT_READY with untouched canaries. Existing public engine assertions are reused for live before/after-read mutation, sleep drainage, reset/reload cancellation, malformed commands/ranges/transitions, exact reachable record/read exhaustion and full erase. Their named TAP observations must actually be present for each active case.
- Task 2's exact headless configure/build and all 17 selected preservation tests passed in 4.43 seconds. Profiles 1–3, unchanged original-game source/products, SMPC, VDP2, execution, shared machine, media and persistence retain checked behavior. A final source-comment/status refresh left ELF/raw identities unchanged; fixture admission and all three focused diagnostic tests then passed in 0.86 seconds.
- Real wrong-marker and wrong-pixel children fail with their dedicated literal mismatch signals. The runner rejects missing/malformed/oversized/non-UTF8/duplicate/altered vectors, false composition/owner/success claims and missing observations. Real bounded helper children establish timeout/reap, output limit, launch failure, nonzero exit and signal termination handling; an injected unreaped record separately exercises the reap-failure classifier.

## Decisions Made

Reused existing public engine predicates instead of copying their large stress guests. Corrected the vector's unreachable independent-overrun claim to actual maximum/exhaustion observations plus derived relationships, preserving every quota. The authoritative [graphics policy](../../../../docs/graphics-profile.md) records current owners, geometry boundaries and retained Phase 13 composition allowance. Baseline execution remains 75 attempts/zero device units; its record explicitly says drawing was not executed by that entry.

## Deviations from Plan

None. Task 2 also refreshed the diagnostic source comments and manifest/builder activation label so current provenance and baseline-only records remain truthful. No core change, dependency, network, protected asset, hardware or native application route was needed.

## Issues Encountered

No unresolved implementation issue, stub or skipped/unrun plan verification. The sandbox required elevated filesystem authority for the authorized local Git commits; both succeeded without altering unrelated work.

## Evidence Limits and Next Step

These are deterministic software-profile observations. Composition and completed video remain pending Phase 13; hardware timing, physical scanout and native/installed qualification remain unqualified. Historical allowances and background-safety stops remain intact. Phase 12 execution is ready for the parent orchestrator's independent review/verification; this plan does not advance phases. No user action is needed.

## Self-Check: PASSED

All eight implementation files and this summary exist. Both task commits are ancestors of the recorded plan head; the persisted ledger measures two implementation commits. The separate metadata commit records this summary and planning progress. No phase transition or independent verification claim is made here.
