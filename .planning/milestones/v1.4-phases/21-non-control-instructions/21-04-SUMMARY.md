---
phase: 21-non-control-instructions
plan: "04"
subsystem: cpu-core
tags: [sh2, profile-6, arithmetic, comparisons, logic, shifts, rotates, headless-tests]
requires:
  - phase: 21-03
    provides: [profile-6 execution path, non-control vector harness, opcode decoder checks]
provides:
  - Profile-6 arithmetic and comparison execution with explicit carry, borrow, overflow and T results
  - Profile-6 sign and zero extension, register and immediate logic, rotates and shifts
affects: [21-05, 21-06, 21-07, profile-6-instruction-expansion]
actuals:
  tokens: 8537
  tasks: 2
  commits: 2
commits: 2
plan_head_before: 2a6108f8b7f53232675d8d8b054afa5b3d4022ff
plan_head_after: 333e10c236f7ffbc8555190c93691195f268f965
tech-stack:
  added: []
  patterns: [defined-unsigned-arithmetic, decoder-field-audit, independent-register-and-SR-vectors]
key-files:
  created: []
  modified: [src/sh2.c, tests/sh2_noncontrol_contract.c, tests/fixtures/sh2-noncontrol/vectors.h]
key-decisions:
  - "Use defined unsigned arithmetic and sign-bit ordering for arithmetic, overflow and signed comparison behavior."
  - "Keep all new instruction execution gated to profile 6 and check opcode n/m/imm fields alongside expected machine state."
  - "Leave ISA-02 pending until the full Phase 21 instruction coverage is complete."
patterns-established:
  - "Audit the complete literal opcode and expected-state table before invoking sanitizer checks."
  - "Use asymmetric operand and status-register vectors to expose source, destination, carry, borrow and T-bit distinctions."
requirements-completed: []
coverage:
  - id: D1
    description: "Profile-6 arithmetic and comparison forms produce the specified destination, carry, borrow, overflow and T results while preserving unrelated SR bits."
    requirement: ISA-02
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (sh2_noncontrol_contract; 41 selected checks)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Profile-6 extension, logic, rotate and shift forms produce the specified register and T-bit results."
    requirement: ISA-02
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (sh2_noncontrol_contract; 41 selected checks)"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless (sh2_noncontrol_contract; 41 selected checks)"
        status: pass
    human_judgment: false
duration: 36min
completed: 2026-12-04
status: complete
---

# Phase 21 Plan 04: Arithmetic, logic and shifts Summary

Profile 6 now executes the planned arithmetic, comparison, extension, logic, shift and rotate forms with audited opcode encodings and independent register/SR expectations.

## Performance

- **Duration:** 36 minutes
- **Started:** 2026-12-04T19:42:03-05:00
- **Completed:** 2026-12-04T20:18:17-05:00
- **Tasks:** 2
- **Files modified:** 3

## Accomplishments

- Implemented ADDC, ADDV, SUB, SUBC, SUBV, NEG, NEGC, DT, immediate and register comparisons, and CMP/STR with explicit carry, borrow, overflow and T-bit behavior.
- Implemented signed/unsigned byte and word extension, register/immediate logic, TST, four rotate forms, four one-bit shifts and six fixed shifts.
- Added 84 independent ALU vectors and decoder assertions for 42 unique opcode words, checking decoded form and n/m/immediate fields before execution checks.
- Preserved the requested ISA-02 pending status; Phase 21 still has remaining instruction plans.

## Verification

- Task 1's `./scripts/check.sh --headless --sanitize` passed the 41-test headless selection with no failures or skips.
- The tracer feedback sanitizer check passed after Task 1. Task 2's `./scripts/check.sh --headless --sanitize` passed the same 41-test selection, and the post-task wave `./scripts/check.sh --headless` passed all 41 selected tests.
- The complete 84-row literal table was audited before checks. The audit verified opcode n/m/imm encoding and independently calculated each expected destination and SR result.
- These are headless observations only. Native tests, installed validators and protected-content tests were not run.

## Task Commits

1. **Task 1: Execute wrapping arithmetic and all comparison flags** - `860943a` (feat)
2. **Task 2: Execute logic, extension, shifts and rotates** - `333e10c` (feat)

## Files Created/Modified

- `src/sh2.c` - Profile-6 arithmetic, comparison, extension, logic, rotate and shift execution.
- `tests/sh2_noncontrol_contract.c` - Opcode decoder-field assertions and contract harness entries.
- `tests/fixtures/sh2-noncontrol/vectors.h` - Independent vectors for arithmetic, SR flags, extensions, logic, rotates and shifts.

## Decisions Made

- Use unsigned operations for wrapping arithmetic and shifts, and compare signed operands through sign-bit ordering to avoid undefined behavior.
- Preserve the strict profile-6 admission boundary and verify decoded operand fields independently of execution results.
- Keep ISA-02 pending until all Phase 21 instruction forms are covered.

## Deviations from Plan

None. The pre-run audit corrected two fixture issues before the first check: a NEGC case needed incoming T cleared, and an AND expected value was recalculated from its literal operands. No implementation or test-check failure occurred.

## Issues Encountered

The required literal-table audit caught those two incorrect fixture expectations before execution. The full table passed after correction.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

The arithmetic and logic instruction families are ready for the remaining Phase 21 plans. ISA-02 remains pending until full Phase 21 coverage is complete.

---
*Phase: 21-non-control-instructions*
*Completed: 2026-12-04*

## Self-Check: PASSED

- Summary file exists.
- Task commits `860943a` and `333e10c` are ancestors of the current plan head.
