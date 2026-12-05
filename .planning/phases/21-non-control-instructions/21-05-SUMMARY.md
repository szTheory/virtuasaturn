---
phase: 21-non-control-instructions
plan: "05"
subsystem: cpu-core
tags: [sh2, profile-6, multiply, mac, div1, headless-tests]
requires:
  - phase: 21-04
    provides: [profile-6 execution path, non-control vector harness, opcode decoder checks]
provides:
  - Profile-6 MUL and DMUL forms with explicit signed widening and product-word results
  - Transactional MAC.W and MAC.L reads, alias updates, wrapping and saturation
  - DIV0 and manual DIV1 recurrence vectors plus fixed signed and unsigned quotient sequences
affects: [21-06, 21-07, profile-6-instruction-expansion]
actuals:
  tokens: 12959
  tasks: 3
  commits: 3
commits: 3
plan_head_before: d4993744fd98ec81bb4708a0f40426d26097b585
plan_head_after: f08d1d3fa827a3e9ce59ce8b0fcce23ec572afa2
tech-stack:
  added: []
  patterns: [bounded-signed-bit-widening, staged-bus-read-commit, independent-div1-recurrence-vectors]
key-files:
  created: []
  modified: [src/sh2.c, tests/sh2_noncontrol_contract.c, tests/fixtures/sh2-noncontrol/vectors.h]
key-decisions:
  - "Apply the SH-2 operation note for MAC.W S=1: clamp signed MACL and preserve MACH; the MACH overflow note is SH-1-only in the manual."
  - "Keep host division in the test oracle only after nonzero-divisor and INT32_MIN/-1 guards; guest DIV1 uses the documented recurrence."
  - "Leave ISA-02, ISA-04 and ISA-05 pending until all Phase 21 plans complete."
patterns-established:
  - "Audit literal opcode fields and independently computed results before sanitizer checks."
  - "Stage compound instruction effects until all required guest reads succeed."
requirements-completed: []
coverage:
  - id: D1
    description: "Profile-6 signed, unsigned and double-length multiply forms produce the stated MACL or MACH:MACL words."
    requirement: ISA-04
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (Task 1; sh2_noncontrol_contract; 41 selected checks)"
        status: pass
    human_judgment: false
  - id: D2
    description: "MAC.W and MAC.L stage ordered reads, handle same-register adjacency, wrap, saturate and preserve refusal state."
    requirement: ISA-04
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (Task 2; sh2_noncontrol_contract; 41 selected checks)"
        status: pass
    human_judgment: false
  - id: D3
    description: "DIV0 flags, DIV1 single-step recurrence and fixed manual-sequence quotients match independent expectations."
    requirement: ISA-04
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (Task 3 retest; sh2_noncontrol_contract; 41 selected checks)"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless (post-wave; sh2_noncontrol_contract; 41 selected checks)"
        status: pass
    human_judgment: false
duration: 40min
completed: 2026-12-04
status: complete
---

# Phase 21 Plan 05: Multiply, MAC saturation and divide-step Summary

Profile 6 now executes the five planned multiply forms, transactional MAC.W/MAC.L operations, and DIV0/DIV1 using independent manual vectors and guarded host quotient checks.

## Performance

- **Duration:** 40 minutes
- **Started:** 2026-12-04T20:31:17-05:00 (first task scratch creation)
- **Completed:** 2026-12-04T21:11:45-05:00
- **Tasks:** 3
- **Files modified:** 3

## Accomplishments

- Implemented MUL.L, MULS.W, MULU.W, DMULS.L and DMULU.L behind the profile-6 gate, using bounded signed widening and defined unsigned result-word conversion.
- Implemented ordered, staged MAC.W and MAC.L reads, same-register adjacent accesses, post-success base updates, 64-bit wrapping, and the documented signed saturation ranges. Refused reads preserve accumulator, base registers, SR, PC and memory.
- Implemented DIV0U, DIV0S and the four-branch DIV1 recurrence. Added all Q/M cases crossed with both old dividend high bits and T values, plus alias and zero-divisor step vectors, and ran the manual Examples 2 and 4 sequences across the fixed quotient table.
- Kept ISA-02, ISA-04 and ISA-05 pending because Phase 21 still has Plans 21-06 and 21-07 remaining.

## Verification

- Task 1 `./scripts/check.sh --headless --sanitize` passed the registered 41-test selection. Its tracer feedback sanitizer gate also passed before expansion.
- Task 2 `./scripts/check.sh --headless --sanitize` passed the same selection. Independent audits checked all 14 literal MAC results, opcode fields and ten refusal addresses before the run.
- Task 3's first sanitizer run caught a DIV1 sequence opcode-field error. After correcting it, the bounded retest passed all 41 selected checks; `sh2_noncontrol_contract` passed. A separate `./scripts/check.sh --headless` wave check passed all 41 selected checks on the committed source.
- The multiply, MAC, DIV1 and quotient literal tables were audited independently before their checks. The host quotient table excludes zero divisors and signed `INT32_MIN / -1`; guest DIV1 performs no host division.
- The records are headless observations only. Native tests and installed validators were not run.

## Task Commits

1. **Task 1: Observe the five multiply forms** - `6d5988e` (feat)
2. **Task 2: Stage MAC reads and clamp accumulator results** - `942e1a3` (feat)
3. **Task 3: Run DIV0 and DIV1 and compare fixed quotient results** - `f08d1d3` (feat)

## Files Created/Modified

- `src/sh2.c` - Profile-6 multiply, MAC, DIV0 and DIV1 execution.
- `tests/sh2_noncontrol_contract.c` - Decoder field expectations and manual-sequence quotient runner with a guarded host oracle.
- `tests/fixtures/sh2-noncontrol/vectors.h` - Independent product, MAC, refusal and DIV0/DIV1 state vectors.

## Decisions Made

- Follow the processor-specific MAC.W note in Renesas Rev. 5 §6.1.32: S=1 clamps signed MACL and preserves MACH on base SH-2. The manual's general overflow prose conflicts with that note; this interpretation has no hardware observation.
- Use the Rev. 5 §6.1.19 Q/M/T recurrence for guest DIV1, and restrict C division to an explicitly guarded host oracle for the listed quotient domain.
- Keep ISA-02, ISA-04 and ISA-05 pending until the complete Phase 21 scope is delivered.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Corrected the DIV1 R0,R1 opcode field in the sequence runner**
- **Found during:** Task 3 verification
- **Issue:** The initial literal `0x3014` encoded n=0,m=1 instead of n=1,m=0 for `DIV1 R0,R1`.
- **Fix:** Changed the instruction and decoder expectation to `0x3104`, then re-audited all sequence opcode fields.
- **Files modified:** `tests/sh2_noncontrol_contract.c`
- **Verification:** Corrected sanitizer retest passed the 41-test selection; the separate post-wave headless run also passed.
- **Committed in:** `f08d1d3`

**Total deviations:** 1 auto-fixed bug (Rule 1)
**Impact on plan:** The test opcode was corrected without changing selection or scope; the bounded retest passed.

## Issues Encountered

The first Task 3 sanitizer run stopped at the decoder expectation for `0x3014`. The failure log was retained until the corrected retest passed; no test-selection changes were made.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Plan 21-06 can build on the committed profile-6 arithmetic and the expanded non-control vector harness. ISA-02, ISA-04 and ISA-05 remain pending until the rest of Phase 21 is complete.

---
*Phase: 21-non-control-instructions*
*Completed: 2026-12-04*

## Self-Check: PASSED

- Summary file exists and its measured actuals match the plan ledger.
- Task commits `6d5988e`, `942e1a3` and `f08d1d3` are ancestors of the plan head.
- Requirements remain pending in both this summary and project state until Phase 21 completes.
