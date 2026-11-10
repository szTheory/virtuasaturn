---
phase: 04-bounded-media-and-refusal-safe-lifecycle
plan: "01"
subsystem: native-media-lifecycle
tags: [C17, media, lifecycle, persistence, sanitizer]
requires:
  - phase: 03-shared-machine-interaction-evidence
    provides: shared diagnostic machine, logical input, SCU and public continuation observations
provides:
  - Copied authored media descriptor, request, supply and read path
  - Transactional media lifecycle and nonrewinding identity counters
  - Four distinct callable unsupported backup and snapshot operations
affects: [installed consumer qualification, future guest CD, future persistence]
tech-stack:
  added: []
  patterns: [fixed copied media storage, exact field tickets, full preflight before mutation]
key-files:
  created:
    - tests/media_contract.c
    - tests/persistence_contract.c
    - .planning/phases/04-bounded-media-and-refusal-safe-lifecycle/04-01-media-red.json
    - .planning/phases/04-bounded-media-and-refusal-safe-lifecycle/04-01-bounds-red.json
    - .planning/phases/04-bounded-media-and-refusal-safe-lifecycle/04-01-persistence-red.json
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - tests/execution_overflow.c
    - CMakeLists.txt
    - docs/api-contract.md
key-decisions:
  - "Keep authored media native-only with bounded owned bytes and no guest device, guest time or host I/O."
  - "Reset/load retain mounts and monotonic counters while invalidating pending and ready work."
  - "Declare distinct backup/snapshot operations with pointer-first unsupported refusals and no format or size negotiation."
requirements-completed: [MEDIA-01, MEDIA-02, MEDIA-03, SAVE-01]
coverage:
  - id: D1
    description: Copied authored metadata and actual owned sector bytes through the native public path
    requirement: MEDIA-01
    verification:
      - kind: integration
        ref: tests/media_contract.c#copied authored media public path
        status: pass
    human_judgment: false
  - id: D2
    description: Bounded transactional refusals preserve caller storage and active guest/input/SCU/media continuation
    requirement: MEDIA-02
    verification:
      - kind: integration
        ref: tests/media_contract.c#refusal sentinels and matched active continuation
        status: pass
      - kind: integration
        ref: tests/media_contract.c#not-ready refusals preserve active peer continuation
        status: pass
    human_judgment: false
  - id: D3
    description: Lifecycle identity invalidates stale work and never wraps media counters
    requirement: MEDIA-03
    verification:
      - kind: integration
        ref: tests/media_contract.c#lifecycle invalidates work and retains specified state
        status: pass
      - kind: unit
        ref: tests/execution_overflow.c#private media counters refuse exhaustion with full state preserved
        status: pass
    human_judgment: false
  - id: D4
    description: Four distinct unsupported persistence operations preserve buffers, sizes and continuation
    requirement: SAVE-01
    verification:
      - kind: integration
        ref: tests/persistence_contract.c
        status: pass
    human_judgment: false
actuals:
  tokens: 16021
  tasks: 3
  commits: 7
commits: 7
plan_head_before: 16eb489abff76348c37f3d58a25368e5e492b05b
plan_head_after: 6151869cf47cd00eea867e7d3626eefee7cf60b5
duration: 10min
completed: 2026-11-10
status: complete
---

# Phase 4 Plan 1: Bounded Media and Refusal-Safe Lifecycle Summary

The shared diagnostic profile now copies authored track metadata and sector responses through exact native tickets, preserves transactional lifecycle state, and exposes four explicit unsupported persistence operations.

## Accomplishments

- Added at most four tracks, 256 total authored 2048-byte sectors, four sectors per request and one 8192-byte owned response with simultaneous pending and ready tickets. All calls consume zero guest time.
- Added copied identity/layout queries, full layout/range preflight, exact field ticket matching, nonconsuming complete reads, atomic overwrite and lifecycle invalidation. Reset/load retain mounted identity and monotonic counters; eject/replacement preserve guest/input/SCU state.
- Added separate backup import/export and snapshot capture/restore. Valid calls return unsupported without content inspection or mutation; required pointer validation takes precedence.

## Verification and TDD Evidence

Both final canonical commands, `./scripts/check.sh` and `./scripts/check.sh --sanitize`, passed all 11 CTests. The nine earlier registrations remain intact, including real runner/classifier/privacy and partial-evidence regressions. ASan/UBSan and strict C17 warnings report no failure; `git diff --check` passed. The tracer command also passed again before expansion.

Three retained real TAP RED records were accepted by the installed `tdd-red-evidence` checker as `RED_EVIDENCE_OK`: copied media failed at descriptor acceptance against a linkable unsupported scaffold; descriptor expansion failed because an early total-cap check masked a later malformed track; persistence failed at required pointer precedence against linkable unsupported definitions. Each failure executed its intended assertion, with no compile/link/fixture failure. GREEN commits follow each RED. Additional boundary tests passed against the complete implementation; no artificial failing evidence was created for already-correct behavior.

Public-header tests use independent literal pattern bytes, caller descriptor/response mutation, output and suffix sentinels, field comparisons rather than padding equality, fresh active peers for malformed and not-ready refusal families, exact capacities, near-UINT64_MAX ranges, stale and duplicate tickets, reset/load/eject/same-ID replacement, and unsupported profiles. Peer continuation compares media identity, ticket/range/bytes, all memory windows, ticks, instructions, SCU transfers and unavailable A/V. Persistence checks both profiles and ordinary/zero/SIZE_MAX extents with no content access.

Only the existing private include-core overflow executable injects unreachable counters. It checks last issuance, exhausted request refusal, generation-exhausted mounted eject and replacement with old mount plus simultaneous ready/pending work fully preserved, absent eject, retained counters and legacy reset-generation wrap. This is private boundary evidence, not billions of public calls.

## Task Commits

1. Copied media tracer: `cebfcb3` RED; `d28fd9a` GREEN.
2. Bounds/lifecycle: `87802c9` RED; `d69ab3c` GREEN; `6151869` additional not-ready continuation coverage.
3. Persistence: `95fad27` RED; `c6fb1d0` GREEN.

The seven-commit count is measured from the persisted plan ledger. Duration is the measured 10-minute interval from the first RED commit to result recording, excluding initial context loading. Actual tokens are realized diff characters divided by four, rounded up.

## Deviations from Plan

**[Rule 2 - Contract completeness] Clarified read output-storage validity.** Read-only review identified that overlapping destination and out_size storage cannot hold both complete payload and size. The public header and API document now require those objects to be disjoint, alongside existing live-pointer/storage preconditions. Existing independent payload/suffix/size checks verify valid disjoint calls. No pointer-order comparison, runtime alias-authentication promise, new dependency or architectural change was added.

Descriptor total-cap precedence was fixed within the planned boundary work in `d69ab3c`; it is not an out-of-scope repair. No auth gate or package install occurred.

## Provenance and Limits

Sector bytes are original source-authored in-memory test data: `(sector*17+i*3+0x5a) modulo256`, with independently written literal observations at block offsets and sector transitions. The CMake test build is its recipe. No copied/protected content, firmware, disc, SDK or hardware was used. Local execution is authorized; redistribution/license/publication remain undecided. The precise ownership, refusal order and recovery rules are in `docs/api-contract.md`.

There are no incomplete stubs, skipped tests or unrun plan checks. Explicit unsupported persistence is the delivered contract, not a fake save artifact. No new trust surface outside the planned in-process metadata/response/lifecycle/persistence boundaries was introduced. Guest CD behavior, durable storage, retail boot/playability, hardware accuracy, stable ABI and LibFuturo adoption remain unsupported or unqualified. Independent installed/relocated-consumer qualification remains Phase 5 work. No user action is required for this plan.

## Self-Check: PASSED

All created test and RED evidence files exist. All seven listed commits are ancestors of the recorded plan head; no tracked file deletion occurred. Task source/tests/docs are committed. The final metadata commit records this summary and routine state progress separately.
