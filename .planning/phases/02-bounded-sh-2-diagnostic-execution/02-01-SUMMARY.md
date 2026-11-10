---
phase: 02-bounded-sh-2-diagnostic-execution
plan: "01"
subsystem: cpu-core
tags: [C17, SH-2, CMake, CTest, sanitizer]

# Dependency graph
requires:
  - phase: 01-executable-instance-and-profile-contract
    provides: [opaque instance lifecycle, profile query, native CMake/CTest scaffold]
provides:
  - Copied bounded diagnostic image loading and guest-memory observation
  - Private SH-2 subset execution with finite synthetic dispatch ticks and typed stops
  - Refusal, fault, reset, overflow, replacement, and instance-isolation regressions
affects: [02-02 diagnostic runner, Phase 3 scheduler]

# Actuals are measured as changed diff characters / 4, on the plan estimate scale.
actuals:
  tokens: 14832
  tasks: 3
  commits: 6
commits: 6
plan_head_before: a935df797536a0cb05460c5217dc46bf7e73596b
plan_head_after: 784bbd22c1ae7db7279deacb18b7a9377a013be6

# Tech tracking
tech-stack:
  added: []
  patterns:
    - Private fixed-size diagnostic memory with validate-before-mutate operations
    - Explicit big-endian fetch/load/store and unsigned 32-bit guest arithmetic
    - One synthetic tick per attempted dispatch, including faulting instructions

key-files:
  created:
    - tests/execution_contract.c
    - tests/execution_overflow.c
    - .planning/debug/02-01-task1-red.json
    - .planning/debug/02-01-task2-red.json
  modified:
    - include/virtuasaturn/core.h
    - src/core.c
    - CMakeLists.txt
    - tests/profile_contract.c
    - src/headless.c
    - docs/api-contract.md
    - .planning/phases/02-bounded-sh-2-diagnostic-execution/02-CONTRACT-RESEARCH.md

key-decisions:
  - "Use a 4096-byte diagnostic memory/image bound and a 4096 synthetic dispatch-tick per-call cap; these are model bounds, not Saturn hardware specifications."
  - "Charge one tick for each attempted instruction, including a guest fault; full-request cumulative overflow is refused before machine or result mutation."
  - "Keep guest registers and the decoder private; expose guest effects through copied byte reads and explicit fault/wait results."

patterns-established:
  - "Validate full API and guest-memory ranges before copying or committing instruction effects."
  - "Keep hardware boot, Saturn timing, video, audio, media, and peripheral claims explicitly unqualified or unavailable."

requirements-completed: [CORE-02, CORE-03]
coverage:
  - id: D1
    description: "Public callers load copied diagnostic words, advance finite budgets, and read guest stores."
    requirement: CORE-02
    verification:
      - kind: unit
        ref: "tests/execution_contract.c#copied image stores a value and SLEEP remains waiting"
        status: pass
      - kind: unit
        ref: "tests/execution_contract.c#exact and chunked budgets produce the same completed stores"
        status: pass
    human_judgment: false
  - id: D2
    description: "Literal SH-2 instruction semantics, sticky guest faults, memory preservation, and reset/isolation behavior are observable through the public API."
    requirement: CORE-03
    verification:
      - kind: unit
        ref: "tests/execution_contract.c#signed immediates, wrapping ADD, MOV and MOV.L produce guest results"
        status: pass
      - kind: unit
        ref: "tests/execution_contract.c#guest faults charge once, stay sticky and retain earlier stores"
        status: pass
      - kind: unit
        ref: "tests/execution_contract.c#reset, replacement and instance RAM remain independent"
        status: pass
    human_judgment: false
  - id: D3
    description: "API refusals preserve caller outputs and machine state, including cumulative counter overflow while running, waiting, or faulted."
    requirement: CORE-02
    verification:
      - kind: unit
        ref: "tests/execution_contract.c#zero/no-image stops and advance refusals preserve outputs"
        status: pass
      - kind: unit
        ref: "tests/execution_overflow.c#running, waiting, and faulted total-overflow cases"
        status: pass
    human_judgment: false

# Metrics
duration: 24min
completed: 2026-11-09
status: complete
---

# Phase 2 Plan 1: Bounded SH-2 Diagnostic Execution Summary

**A copied-image C API now executes a bounded SH-2 subset, exposes guest stores, and distinguishes synthetic work, waiting, guest faults, and refused requests.**

## Performance

- **Duration:** 24 minutes
- **Started:** 2026-11-10T02:28:10Z
- **Completed:** 2026-11-10T02:52:05Z
- **Tasks:** 3
- **Files modified:** 10

## Accomplishments

- Added `vs_instance_load`, `vs_instance_read_memory`, and `vs_instance_advance` with 4096-byte diagnostic memory/image limits and a 4096-tick per-call limit.
- Implemented `MOV #imm,Rn`, `MOV Rm,Rn`, `ADD #imm,Rn`, `MOV.L Rm,@Rn`, `MOV.L @Rm,Rn`, `NOP`, and `SLEEP` with big-endian memory and unsigned 32-bit wrapping arithmetic.
- Added sticky typed fetch/data/opcode faults, a sticky waiting stop, atomic API refusals, reset/replacement clearing, and per-instance isolation.
- Updated the public contract and profile/headless wording. Retail IPL, firmware/disc boot, Saturn timing, hardware behavior, media, video, and audio remain unqualified or unavailable.

## Verification

- `./scripts/check.sh` — passed all 6 CTests.
- `./scripts/check.sh --sanitize` — passed all 6 CTests under AddressSanitizer and UndefinedBehaviorSanitizer.
- `git diff --check` — passed.
- Independently compared the literal words and expected arithmetic/store bytes with `02-SH2-RESEARCH.md`'s Renesas-manual section references; this is source-grounded test rationale, not hardware verification.
- Task 1 and Task 2 RED TAP reports were accepted by `gsd_run check tdd-red-evidence`; both targeted test failures were semantic assertions, not build or harness errors.
- The private overflow test seeds only the internal counter and confirms the full-request overflow refusal while running, waiting, and faulted. No public state mutator was added.

## Task Commits

1. **Task 1: Execute one real public load/advance/read path** — `febf0dd` (RED test), `685533d` (implementation).
2. **Task 2: Expand semantic, fault and preservation coverage** — `280f507` (RED tests), `080f0d1` (implementation), `e828b25` (additional reset-fault and surviving-instance assertions).
3. **Task 3: Make the executable profile and contract describe delivered behavior** — `784bbd2`.

## Decisions Made

- Diagnostic ticks count attempted interpreter dispatches; they are not SH-2 nominal cycles, Saturn clock time, or bus timing.
- The supported instruction set stays small and explicit. Unsupported opcodes fault rather than being treated as no-ops.
- The headless lifecycle runner remains lifecycle-only; it does not execute the guest.

## Deviations from Plan

None. The contract research note was updated as requested by Task 3 to mark the nominal-cycle/in-flight option as rejected. A supplemental test-only commit added reset-fault and peer-instance-destruction assertions.

## Issues Encountered

The first Task 2 native run caught an incorrect mask for `ADD #imm,Rn`; the low immediate nibble had been included in the decode mask. The mask was corrected to match the opcode class before the implementation commit, and both native and sanitizer suites then passed.

The ROADMAP plan row updated to 1/2. `state.update-progress` declined to recalculate the global counters because STATE.md asserts milestone `v1.0` while ROADMAP.md has no matching milestone heading; the existing counters were left unchanged for the orchestrator to reconcile before the next plan.

## User Setup Required

None.

## Known Stubs

None. Video and audio remain intentionally unavailable in this profile; no placeholder buffers or fabricated output were added.

## Next Plan Readiness

Plan 02-02 can build an authored diagnostic runner on the copied load/advance/read interface. The current API and tests establish bounded behavior only; they do not qualify Saturn hardware timing, retail boot, or A/V.

## Self-Check: PASSED

All listed source, test, documentation, RED-evidence, and SUMMARY files exist. All six task commits are ancestors of the plan head recorded above.

---
*Plan: 02-01*
*Completed: 2026-11-09*
