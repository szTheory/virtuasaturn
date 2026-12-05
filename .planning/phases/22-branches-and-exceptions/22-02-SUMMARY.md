---
phase: 22-branches-and-exceptions
plan: "02"
subsystem: cpu
tags: [SH-2, profile-6, branches, delay-slots, headless-tests]

requires:
  - phase: 21-non-control-instructions
    provides: Canonical SH-2 decode forms, bounded typed accesses, and partitioned public advance.
  - phase: 22-01
    provides: Profile-6 exception entry used by the ordinary-flow TRAPA path after a not-taken delayed conditional.
provides:
  - Profile-6 BT/S and BF/S with the owner-selected no-pending-slot false path.
  - Profile-6 BRAF, BSRF, JMP, and shared delayed target latching for all implemented branch/call/return forms except RTE.
  - Target-relative MOV.W and MOV.L delay-slot loads, plus profile-6 SLEEP slot admission.
  - Literal branch and slot contracts that compare combined and partitioned advances.
affects: [22-03, 22-04, 22-05, SH-2, profile-6 verification]

actuals:
  tokens: 14280
  tasks: 3
  commits: 6
plan_head_before: 795371c1baffd14f1936924a55104b4808a73d9f
plan_head_after: 9b7ae270a395f0d70beed37781006b7f398134cf

tech-stack:
  added: []
  patterns:
    - Shared delayed-branch latch captures targets before slot effects.
    - Shared PC-relative base selects current PC+4 or latched target+2.
    - Public advance partition checks compare architectural state, outcomes, accounting, and guest bytes.

key-files:
  created: []
  modified:
    - src/sh2.c
    - tests/sh2_noncontrol_contract.c
    - tests/fixtures/sh2-noncontrol/vectors.h

key-decisions:
  - "D-01: A not-taken BT/S or BF/S creates no architectural delay slot; the next instruction is ordinary flow."
  - "D-06: A slot MOV.W/MOV.L uses target+2 as its PC-relative base, with manual-defined scaling and MOV.L alignment."
  - "Profile-6 SLEEP is admitted in a delayed slot and retains the existing sticky wait behavior after branch commit."
  - "Interrupt no-accept state remains separate from the delay slot; this plan adds no production interrupt source or wake path."

patterns-established:
  - "All implemented delayed branch forms use one helper to latch their target before executing a slot."
  - "PC-relative MOV and MOVA share one base calculation, avoiding different slot-address rules."
  - "Branch contracts compare combined and split advance calls, including zero-budget resumes and refused accesses."

requirements-completed: [ISA-06, EXC-01]
coverage:
  - id: D1
    description: Taken and false BT/S and BF/S produce the selected PC and pending-slot transitions, with ordinary TRAPA behavior after the false path.
    requirement: ISA-06
    verification:
      - kind: unit
        ref: tests/sh2_noncontrol_contract.c#sh2nc_run_conditional_branches
        status: pass
      - kind: integration
        ref: ./scripts/check.sh --headless
        status: pass
    human_judgment: false
  - id: D2
    description: Immediate, register-relative, register-indirect, call, and return branches latch original targets and links before slot writes.
    requirement: ISA-06
    verification:
      - kind: unit
        ref: tests/sh2_noncontrol_contract.c#sh2nc_run_register_branches
        status: pass
      - kind: integration
        ref: ./scripts/check.sh --headless
        status: pass
    human_judgment: false
  - id: D3
    description: Slot MOV.W/MOV.L read target-derived addresses with scaling, alignment, sign extension, and bounded refusal behavior; SLEEP commits at the branch target.
    requirement: ISA-06
    verification:
      - kind: unit
        ref: tests/sh2_noncontrol_contract.c#sh2nc_run_pc_relative_slots
        status: pass
      - kind: integration
        ref: ./scripts/check.sh --headless --sanitize
        status: pass
    human_judgment: false
  - id: D4
    description: Branch, slot, and slot-fault behavior agree across combined and partitioned public advance calls.
    requirement: ISA-06
    verification:
      - kind: unit
        ref: tests/sh2_noncontrol_contract.c#sh2nc_check_partition_equivalence
        status: pass
      - kind: integration
        ref: ./scripts/check.sh --headless --sanitize
        status: pass
    human_judgment: false

duration: 42min
completed: 2026-12-05
status: complete
---

# Phase 22 Plan 02: Branch and Delay-Slot Execution Summary

**Profile 6 executes delayed conditional and register branches with latched targets, target-relative slot loads, and partition-equivalent results.**

## Performance

- **Duration:** 42 minutes
- **Started:** 2026-12-05T16:59:59Z
- **Completed:** 2026-12-05T17:42:00Z
- **Tasks:** 3
- **Files modified:** 3

## Accomplishments

- Added profile-6 BT/S and BF/S taken and false paths. Taken paths latch the destination before the slot; false paths leave no pending slot and continue into ordinary flow. Profile 4 retains its prior refusal.
- Added BRAF, BSRF, and JMP, and routed BRA, BSR, JSR, RTS, and the new forms through shared target-latching behavior. Link and target values remain fixed when a slot modifies their source register.
- Added target-relative slot execution for MOV.W/MOV.L and SLEEP. Bounded read refusal preserves CPU and pending-slot state; literal cases cover displacement extremes, alignment, sign extension, and combined-versus-split advances.

## Verification

- Task 1's plain headless check passed, and the tracer feedback gate reran the full check successfully before expansion.
- Task 2's plain headless check passed.
- Task 3's final plain and sanitizer headless checks both passed all 41 selected tests. Native tests and installed validators remained outside this headless selection.

## Task Commits

Each task was committed atomically with a failing contract followed by its implementation:

1. **Task 1: Execute both paths of BT/S and BF/S through a tick boundary** - `d2d25ad` (RED), `a5aa40c` (implementation).
2. **Task 2: Complete register branches and preserve call and return latching** - `58ea8b9` (RED), `31f4687` (implementation).
3. **Task 3: Execute target-relative slots and compare advance partitions** - `2e86ced` (RED), `9b7ae27` (implementation).

**Plan metadata:** Added after GSD state and roadmap updates.

## Files Created/Modified

- `src/sh2.c` - Shared delayed-branch latching, profile-6 branch dispatch, and target-relative PC load bases.
- `tests/sh2_noncontrol_contract.c` - Literal behavior, refusal, and partition-equivalence assertions.
- `tests/fixtures/sh2-noncontrol/vectors.h` - Independent branch and target-relative slot vectors.

## Decisions Made

- Applied D-01: false BT/S and BF/S have no architectural slot; the next sequential instruction executes normally. The manual-defined interrupt no-accept window remains independent and is handled in the separately scoped 22-03 seam work.
- Applied D-06: in a real delayed slot, PC-relative loads use the fixed target plus two. MOV.W scales by two and sign-extends; MOV.L aligns that base down to four bytes before scaling by four.
- Allowed SLEEP in a profile-6 slot as an ordinary non-PC-rewriting operation, preserving sticky wait state after the delayed target commits.

## TDD Evidence

- **Task 1 RED:** `sh2_noncontrol_contract` executed and failed the planned first-tick PC assertion: BT/S stayed at issue PC `0x06004000` instead of advancing to `0x06004002` because the form was refused. The classifier accepted the current-run report and the failure matched the planned behavior.
- **Task 2 RED:** `sh2_noncontrol_contract` executed and failed because BRAF returned `UNSUPPORTED_INSTRUCTION` rather than latching a delayed target. The classifier accepted the current-run report and the observed refusal matched the planned missing form.
- **Task 3 RED:** `sh2_noncontrol_contract` executed and failed because slot MOV.W returned `UNSUPPORTED_INSTRUCTION` instead of loading from the latched target base. The classifier accepted the current-run report and the observed refusal matched the planned missing slot admission.
- Each RED was followed by its matching implementation commit. All final plain and sanitizer headless selections passed 41/41 tests. No refactor commit was needed.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Corrected test helper declaration order before accepting Task 1 RED**
- **Found during:** Task 1
- **Issue:** The first test build could not compile because a newly used helper was declared after its call site.
- **Fix:** Moved the declaration before use, then reran the headless command and confirmed the target assertion produced a valid RED.
- **Files modified:** `tests/sh2_noncontrol_contract.c`
- **Verification:** Accepted RED evidence followed by passing implementation checks.
- **Committed in:** `d2d25ad`.

**2. [Rule 1 - Test expectation] Corrected branch fixture operands and slot placement before accepting RED evidence**
- **Found during:** Tasks 2 and 3
- **Issue:** Initial fixture literals used an incorrect link expectation and placed the target-relative slot opcode at the target instead of at issue PC+2.
- **Fix:** Corrected the link literal and put the slot instruction at the dispatch slot address before recording valid REDs.
- **Files modified:** `tests/sh2_noncontrol_contract.c`, `tests/fixtures/sh2-noncontrol/vectors.h`
- **Verification:** The classifier accepted each target-specific RED; all final branch and slot assertions passed.
- **Committed in:** `58ea8b9`, `2e86ced`.

**3. [Rule 1 - Test expectation] Corrected the MOV.W sign-extension oracle**
- **Found during:** Task 3 sanitizer verification
- **Issue:** The fixture expected `0x00009100` from a negative 16-bit load, but SH-2 MOV.W sign-extends it to `0xffff9100`.
- **Fix:** Corrected the independent expected literal.
- **Files modified:** `tests/fixtures/sh2-noncontrol/vectors.h`
- **Verification:** The final plain and sanitizer headless checks passed.
- **Committed in:** `9b7ae27`.

**Total deviations:** 3 auto-fixed test issues (1 blocking test-build correction, 2 incorrect test-oracle/fixture corrections).
**Impact on plan:** These corrections made the planned contracts accurately express the selected behavior. No production behavior beyond the plan was added.

## Issues Encountered

- An early sanitizer run timed out in the unrelated `original_graphics_game_contract` under host load with four CTest jobs. After inspecting the exact fixture-free selection, the test passed in isolation serially, and the final full headless sanitizer wrapper passed all 41 tests. The final plain headless wrapper also passed all 41 tests.
- macOS denied process enumeration with `ps` (`operation not permitted`), so lingering child processes could not be independently listed. The bounded test runner and CTest calls returned, and the later full checks completed normally.

## User Setup Required

None - no external service configuration is required.

## Next Phase Readiness

The branch and delay-slot work is ready for the separately scoped internal interrupt acceptance work. The test-injected interrupt seam remains separate from delay-slot state; no production interrupt source, guest wake path, native authority, hardware qualification, or address-error delivery was added or claimed.

---
*Phase: 22-branches-and-exceptions*
*Completed: 2026-12-05*

## Self-Check: PASSED

- Summary output exists at the requested path.
- All six task commits are ancestors of the plan head.
- `git diff --check` reported no whitespace errors.
