---
phase: 22-branches-and-exceptions
plan: "04"
subsystem: cpu
tags: [sh-2, profile-6, execution-sweep, exception-contract, semantic-coverage]

# Dependency graph
requires:
  - phase: 22-03
    provides: "Profile-6 branch, exception and interrupt-inhibit behavior exercised by literal cases"
provides:
  - "Bounded real dispatch of all 65,536 SH-2 words, with exact invalid-entry assertions"
  - "Successful manual semantic coverage for all 142 valid forms and a stable report mode"
  - "Phase-22 profile-6 instruction and exception policies documented with public citations"
affects: [22-05, ORC-03, profile-6]

# Actuals (#2632), measured as changed source/document chars divided by four.
actuals:
  tokens: 7870
  tasks: 2
  commits: 2
commits: 2
plan_head_before: 39b0ae31926eef84f08d5d40e7453b9f405dfc33
plan_head_after: 519c1cc16cbd9eeaeb1a8460da7cc01c0be10ef0

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Reuse one profile-6 instance while resetting bounded CPU, counter, fault and operand state per opcode word."
    - "Credit semantic form coverage only after expected literal-case postconditions pass."

key-files:
  created:
    - .planning/phases/22-branches-and-exceptions/deferred-items.md
  modified:
    - tests/sh2_noncontrol_contract.c
    - tests/fixtures/sh2-noncontrol/vectors.h
    - docs/api-contract.md

key-decisions:
  - "A not-taken BT/S or BF/S creates no architectural delay slot."
  - "Failed exception entry and failed RTE reads preserve architectural and frame state and stop with one typed fault."
  - "PC-relative MOV.W and MOV.L in a delay slot use the latched branch target plus two bytes; longword access aligns that base."
  - "Each attempted instruction or exception entry consumes one synthetic dispatch tick."
  - "The interrupt seam remains test-injected; no production interrupt source or wake path is added."

patterns-established:
  - "Initialize bounded guest operands and guard bytes for every word, then require the real profile-6 dispatch result."
  - "Expose canonical form IDs only after independent literal semantic checks, not decoder recognition counts."

requirements-completed: [EXC-01, EXC-03, ORC-03]
coverage:
  - id: D1
    description: "All 65,536 words reach profile-6 dispatch with valid execution and exact vector-4 invalid handling."
    requirement: EXC-01
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless (full fixture-free suite, including profile-1–5 and independent decoder checks)"
        status: pass
      - kind: unit
        ref: "sh2_noncontrol_contract in the sanitizer headless CTest selection"
        status: pass
    human_judgment: false
  - id: D2
    description: "All 142 valid forms have passing manual semantic coverage and the optional mode emits canonical form arrays."
    requirement: ORC-03
    verification:
      - kind: unit
        ref: "build/headless-sanitize/sh2_noncontrol_contract --report-forms; one-line JSON checked against VS_SH2_FORM_LIST"
        status: pass
      - kind: unit
        ref: "ctest --test-dir build/headless-sanitize -R '^sh2_noncontrol_contract$' --fixture-exclude-any '.*' --output-on-failure"
        status: pass
    human_judgment: false
  - id: D3
    description: "The API contract records branch, exception, failure-state, timing and interrupt boundaries with public manuals."
    requirement: EXC-03
    verification:
      - kind: unit
        ref: "qualification_evidence_contract in the plain and sanitizer headless suites"
        status: pass
    human_judgment: false

# Metrics
duration: 17min
completed: 2026-12-05
status: complete
---

# Phase 22 Plan 04: Full Word Dispatch and Form Coverage Summary

**Profile 6 now dispatches the complete 16-bit opcode domain under bounded state and reports all 142 successfully checked semantic forms.**

## Performance

- **Duration:** 17 min
- **Started:** 2026-12-05T18:53:45Z
- **Completed:** 2026-12-05T19:10:42Z
- **Tasks:** 2
- **Files modified:** 4, including the deferred verification record

## Accomplishments

- Added a single-instance sweep across every 16-bit word. It checks one dispatch tick, valid/invalid outcomes, exception frames and handlers, TRAPA entry, first-phase RTE state, bounded memory writes and guard bytes.
- Added 13 literal manual identities for control, branch, exception and trap forms. Coverage is credited only after the associated semantic checks pass; the optional `--report-forms` mode emits exactly one JSON line with `all_forms` and `manual_vector_forms`.
- Updated the profile-6 API contract with the selected branch-slot and failure-state policies, manual references, synthetic tick accounting and the test-only interrupt boundary.

## Task Commits

1. **Task 1: Dispatch every 16-bit word with bounded, valid guest operands** - `97ee2c7` (test)
2. **Task 2: Publish exact manual-vector coverage by form** - `519c1cc` (test)

## Files Created/Modified

- `tests/sh2_noncontrol_contract.c` - Full-word dispatch and semantic form accounting/report mode.
- `tests/fixtures/sh2-noncontrol/vectors.h` - Literal identities and manual sections for the 13 control/trap forms.
- `docs/api-contract.md` - Phase-22 profile-6 behavior and evidence limits.
- `.planning/phases/22-branches-and-exceptions/deferred-items.md` - Precise sanitizer timeout record.

## Decisions Made

- Not-taken `BT/S` and `BF/S` do not create a delay slot.
- Failed exception entry and failed `RTE` reads preserve state without partial entry or restore.
- Delay-slot PC-relative loads use the latched branch target plus two; longword loads align that base.
- Attempted instructions and exception entries each consume one synthetic dispatch tick.
- Interrupt entry remains available only through the internal test seam; production interrupt sources and wake behavior remain unavailable.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Restored required hardware-boundary wording in the API contract**
- **Found during:** Task 1 verification
- **Issue:** The Phase-22 prose replacement omitted a sentence required by the existing qualification contract; its failure caused the bounded CTest collector to stop on excessive failure output.
- **Fix:** Restored the explicit sentence that the rules are software-model rules, not Saturn timing or hardware observations.
- **Files modified:** `docs/api-contract.md`
- **Verification:** The focused qualification contract and complete plain headless suite passed afterward.
- **Committed in:** `97ee2c7`

**Total deviations:** 1 auto-fixed blocking issue. No implementation scope was added.

## Issues Encountered

The full sanitizer headless suite failed twice only in the existing `original_graphics_game_contract`, which reported `child_timeout` at 10.1288 seconds in a serial run (`-j1`, one-minute load average 19.09 on 18 CPUs) and 10.1218 seconds in a parallel run (`-j4`, load average 8.82). The fixture-free isolated test passed in 13.27 seconds after the first failure. The updated `sh2_noncontrol_contract` passed in both full sanitizer runs and again as an isolated sanitizer test. The full-suite issue remains documented in `deferred-items.md` and existing open ledger item 14 in `.planning/WINDOWS.md`; the check gate is not reported as passing.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

The canonical full-form list and independently checked manual-coverage list are available to Phase 22 Plan 05. The sanitizer graphics timeout remains an existing open verification concern; no user action is needed to continue Plan 05.

## Self-Check: PASSED

The summary and deferred record exist, and both task commits are ancestors of the current HEAD.

---
*Phase: 22-branches-and-exceptions*
*Completed: 2026-12-05*
