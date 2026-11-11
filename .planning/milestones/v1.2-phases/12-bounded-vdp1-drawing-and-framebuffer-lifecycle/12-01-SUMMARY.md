---
phase: 12-bounded-vdp1-drawing-and-framebuffer-lifecycle
plan: "01"
subsystem: graphics
tags: [c17, vdp1, deterministic, headless]
requires:
  - phase: 11-graphics-profile-and-diagnostic-seam
    provides: Profile 4 scheduling, frozen quotas and public diagnostic baseline
provides:
  - Canonical bounded guest VDP1 drawing and raw drawing-buffer reads
  - Explicit END, front erase and ownership-change lifecycle
  - Public literal, live-latch, cancellation, fault and reachable-limit contracts
affects: [12-02, 13-vdp2-composition-and-original-graphics-play]
tech-stack:
  added: []
  patterns: [one charged device unit after CPU, persistent word and pixel latches]
key-files:
  created: []
  modified: [include/virtuasaturn/core.h, src/core.c, tests/graphics_profile_contract.c, tests/graphics_work_overflow.c, tests/vdp1_diagnostic_contract.c, docs/graphics-profile.md]
key-decisions:
  - "Phase 12 exposes drawing and raw current-owner memory; change retains counters and swaps ownership without composition or completed video."
requirements-completed: [DRAW-01, DRAW-02, DRAW-03, DRAW-04, DRAW-05]
coverage:
  - id: bus
    description: Guest widths, word-only controls and copied raw-memory admission
    requirement: DRAW-01
    verification: [{kind: integration, ref: "tests/graphics_profile_contract.c#bus_edges", status: pass}]
    human_judgment: false
  - id: lifecycle
    description: END, erase, ownership, CEF/BEF and rejected transitions
    requirement: DRAW-02
    verification: [{kind: integration, ref: "tests/graphics_profile_contract.c#drawing_tracer,transitions", status: pass}]
    human_judgment: false
  - id: pixels
    description: Literal RGB, black, transparency, overlap and row end codes
    requirement: DRAW-03
    verification: [{kind: integration, ref: "tests/graphics_profile_contract.c#drawing_partitions,live_sampling", status: pass}]
    human_judgment: false
  - id: work
    description: Resumable units, sleep, partitions, integer preflight and reachable quotas
    requirement: DRAW-04
    verification: [{kind: integration, ref: "tests/graphics_profile_contract.c#reachable_limits; tests/graphics_work_overflow.c", status: pass}]
    human_judgment: false
  - id: faults
    description: Deterministic fault provenance, refusal canaries and reset/reload cancellation
    requirement: DRAW-05
    verification: [{kind: integration, ref: "tests/graphics_profile_contract.c#malformed_commands,cancellation_and_cpu_fault", status: pass}]
    human_judgment: false
actuals:
  tokens: 15772
  tasks: 3
  commits: 3
plan_head_before: 6c3a42bfd76abb6138561733707b5d3b560c27df
plan_head_after: e10e2a0cca57d2b2b6c41ede73a1887eace1060c
duration: 11min
completed: 2026-11-11
status: complete
---

# Phase 12 Plan 01: Bounded VDP1 Device Summary

**Guest-controlled RGB sprites now draw through canonical VDP1 memory, with resumable reads/writes, bounded front erase and explicit ownership change.**

## Task Commits

| Task | Name | Commit | Key files |
|---|---|---|---|
| 1 | Draw one literal sprite, erase and change through the public machine | d9754b1 | core.h, core.c, graphics_profile_contract.c, vdp1_diagnostic_contract.c |
| 2 | Expand normal RGB drawing and prove timestamp/cursor behavior | d4d822e | graphics_profile_contract.c, graphics_work_overflow.c |
| 3 | Close bus, fault and reachable-limit predicates with preserved regressions | e10e2a0 | core.c, graphics contracts, graphics-profile.md |

## Verification

- Task 1's exact headless configure/build/CTest selection passed: actual guest stores/readback show 801F/8000, CEF, eight erased 83E0 words after ownership change and exactly 50 device units. The unchanged source-built baseline retains 75 CPU attempts and zero device units.
- Task 2's exact focused selection passed. Chunks 1, 8, 4096 and 3/1/17/2/31 with zero calls agree on literal pixels and category/lifetime totals. Guest writes distinguish live not-yet-fetched command/source words from latched values awaiting a destination write. Sleep drains jobs; CPU faults skip their timestamp's unit; fetch/write/erase reset and reload cancellation pass.
- Task 3's full specified headless build and 16-test preservation selection passed after the final core edit (5.17 seconds CTest). Additional public crossing and fault-frame canaries then passed the focused graphics selection (0.40 seconds). Profiles 1–3, the original game, SMPC, VDP2, execution, shared machine, media and persistence retain their checked behavior.
- Public stress guests reach 256 records/4096 words, then reject a missing END before another fetch; reach 131072 source reads with both opaque coincident writes and transparent read-only exhaustion; reject one more read; complete a 131072-pixel erase while asleep. Legal 504×130 and rejected 504×131 dimensions preserve the 65536 policy. A guest MOV.W sign-extension regression establishes low-16-bit register bus semantics.
- All large guests terminate within explicit call ceilings and one million total ticks. Whole-budget uint64 refusal preserves the entire machine and result across no-image, runnable, sleeping, faulted and real pending-device states. Raw partial pixels remain distinct from unavailable completed video, with untouched NOT_READY outputs after change and partial-drawing faults.

## Decisions Made

Followed the frozen contract. The appended copied job/category/owner fields expose real progress and the Phase 13 seam. Exact 65536 sprite pixels and a separate aggregate-overrun guest are unreachable under the encoded geometry and enforced category bounds; the authoritative [graphics policy](../../../../docs/graphics-profile.md) records the proofs and reachable controls without changing quotas.

## Deviations from Plan

None. General normal-command traversal was implemented with the tracer in task 1; task 2 expanded its independent evidence. Task 3 completed word-store truncation semantics and its sign-extended guest regression within the planned bus work. No extra dependency, asset, network, hardware or native route was used.

## Issues Encountered

None outstanding. The pre-execution STATE had an unnumbered plan position; restored its numeric 1-of-2 position before the SDK advanced it to plan 2, keeping Phase 12 active. No stubs or skipped/unrun plan verifications were introduced. The existing source-built diagnostic remains baseline-only until plan 12-02 activates its retained drawing sequence; this plan independently exercises the public guest/device path.

## Evidence Limits and Next Step

These checks establish the deterministic software profile only. Hardware timing/arbitration, physical scanout, composition and completed video remain unqualified or deferred. Native/installed checks retain existing background-safety stops and historical allowances. Continue with plan 12-02, then independent phase review/verification; Phase 12 is not advanced by this plan. No user action is needed.

## Self-Check: PASSED

All six implementation files and this summary exist. Each task commit is an ancestor of the recorded plan head. The ledger measures three implementation commits; the separate metadata commit records this summary and planning progress.
