---
phase: 03-shared-machine-interaction-evidence
plan: "01"
subsystem: shared-machine-core
tags: [C17, SH-2, SCU, input, deterministic, sanitizer]
requires:
  - phase: 02-bounded-sh-2-diagnostic-execution
    provides: copied diagnostic image, private decoder, public bounded advance and reads
provides:
  - Shared diagnostic profile with two CPU contexts and one common decoder
  - Guest-produced WorkRAM-H transfer to VDP1 VRAM and guest-observed logical input
  - Bounded deterministic scheduler and atomic admission/overflow refusal evidence
affects: [03-02 interaction runner, media lifecycle, installed consumer]
tech-stack:
  added: []
  patterns: [fixed timestamp phases, profile-aware bounded memory, copied event admission]
key-files:
  created:
    - tests/shared_machine_contract.c
    - .planning/phases/03-shared-machine-interaction-evidence/03-01-red.json
    - .planning/phases/03-shared-machine-interaction-evidence/03-01-boundaries-red.json
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - CMakeLists.txt
    - tests/execution_contract.c
    - tests/execution_overflow.c
    - tests/profile_contract.c
    - docs/api-contract.md
key-decisions:
  - "Preserve legacy profile admission and tick semantics; shared timestamps apply input, SCU, master, slave."
  - "SCU admission carries configuration only; execution reads current guest-produced bytes."
  - "Keep logical pad encoding and scheduler timing explicit diagnostic policy, with unavailable A/V."
requirements-completed: [CORE-04, INPUT-01]
coverage:
  - id: D1
    description: Two actual CPU contexts observe guest-produced transfer bytes and shared stores.
    requirement: CORE-04
    verification:
      - kind: integration
        ref: tests/shared_machine_contract.c#guest producer transfer consumer and input stores
        status: pass
      - kind: unit
        ref: tests/shared_machine_contract.c#source-time and logical-input mutation controls
        status: pass
    human_judgment: false
  - id: D2
    description: Fixed logical pad events are sampled before same-time guest reads.
    requirement: INPUT-01
    verification:
      - kind: integration
        ref: tests/shared_machine_contract.c#source-time and logical-input mutation controls
        status: pass
    human_judgment: false
  - id: D3
    description: Partitioned time, refusals, faults, reset and overflow preserve the specified boundaries.
    verification:
      - kind: unit
        ref: tests/shared_machine_contract.c
        status: pass
      - kind: unit
        ref: tests/execution_overflow.c
        status: pass
      - kind: unit
        ref: tests/profile_contract.c
        status: pass
    human_judgment: false
actuals:
  tokens: 19277
  tasks: 3
  commits: 5
commits: 5
plan_head_before: e529c81fd7ea144dd18b6be0a14f45320f132c67
plan_head_after: c00eb9f6d39e02ce381e56e025eeeff4636d48fb
duration: 11min
completed: 2026-11-09
status: complete
---

# Phase 3 Plan 1: Shared Diagnostic Machine Summary

Two SH-2 contexts now execute through one decoder, copying actual guest-produced WorkRAM-H bytes into VRAM and storing guest observations of signed words and scheduled input.

## Accomplishments

- Added profile 2, copied shared load, 16-entry logical input admission, one pending aligned four-byte SCU transfer, bounded memory windows and fixed input/SCU/master/slave scheduling.
- The independent literal listing produces `7, 0x00007fff, 0xffff8001, 5, 7` after exactly 20 timestamps, 27 instruction attempts and one transfer.
- Added shared-only MOV.W sign extension and PC-relative MOV.L using the current-address A+4 convention; the direct profile retains its map, instructions, fixture and runner behavior.
- Tests cover actual source-time and input-time mutations, literal ISA addresses/results, uneven partitions, both CPU faults and same-time stores, queue/transfer bounds, sentinel refusals, reset/reload/peer isolation and full-state counter overflow in running/no-image/waiting/faulted states.

## Verification

`./scripts/check.sh` passed all eight CTests, including every Phase 1/2 regression. `./scripts/check.sh --sanitize` passed all eight with ASan/UBSan after the final profile/header changes; `git diff --check` passed. The tracer feedback rerun also passed before expansion.

Both retained RED TAP records were accepted as `RED_EVIDENCE_OK`. Task 1 executed and failed on absent shared-profile admission; Task 2 failed specifically because an excluded SCU window endpoint was classified as unsupported rather than malformed. Neither failure was a build or harness failure. GREEN commits follow their RED commits. Additional tests passed against the corrected implementation without invented failing evidence.

Source rationale follows the cited Sega and Renesas references already reviewed in `03-SCU-RESEARCH.md`: literal encodings, independent A=0/A=2 address expectations, sign extension and legal transfer route. Schedule, dispatch rate, atomic transfer timing and tiny windows remain chosen model policy, not hardware evidence.

## Task Commits

1. Tracer: `64191b6` (RED), `98eaf83` (implementation).
2. Boundaries: `feb00b1` (RED), `d4a29e3` (implementation and expanded semantic checks).
3. Profile and contract: `c00eb9f`.

## Deviations from Plan

**[Rule 3 - Blocking] Existing positional result initializer required extension.** Adding public result fields triggered strict missing-field-initializer errors in `tests/execution_contract.c`. The initializer now explicitly zeroes the appended fields, retaining its original assertions. Fixed in `98eaf83`, verified by both build modes, recorded as fixed in the cross-phase ledger. No architectural or authority change.

## Evidence Limits and Readiness

No protected content, dependency, host I/O in execution or publication was introduced. No stubs, skipped tests, unrun verification or newly unmodeled security surface remain. Actual SCU MMIO, SMPC wire encoding, interrupt resume, rendering/audio, Saturn timing, retail boot, stable ABI and LibFuturo adoption remain unsupported or unqualified. Plan 03-02 can consume the tested public API and exact listing; no owner action is needed.

## Self-Check: PASSED

Created test/evidence files and contract exist. All five listed task commits are ancestors of the recorded plan head; the commit count was measured from the persisted plan ledger. No tracked files were deleted.
