---
phase: 21-non-control-instructions
plan: "03"
subsystem: cpu-core
tags: [sh2, profile-6, memory-transfers, mova, swap, xtrct, headless-tests]
requires:
  - phase: 21-02
    provides: [profile-6 execution rule, bounded-bus commit pattern, special-register vector runner]
provides:
  - Profile-6 byte, word and long predecrement and post-increment MOV forms
  - Profile-6 displaced, R0-indexed and GBR-relative MOV forms
  - Profile-6 MOVA, SWAP.B, SWAP.W and XTRCT execution with manual-derived vectors
affects: [21-04, profile-6-instruction-expansion]
actuals:
  tokens: 12757
  tasks: 2
  commits: 3
commits: 3
plan_head_before: 135f860e008094cb262bd6842a9d509faff5fe22
plan_head_after: f39467a05efde27d60123cc98e8348eb5d7d3b58
tech-stack:
  added: []
  patterns: [bounded-bus-commit-after-success, alias-safe-register-snapshots, explicit-memory-span-vectors]
key-files:
  created:
    - .planning/phases/21-non-control-instructions/21-03-OPCODE-REVIEW.md
  modified:
    - src/sh2.c
    - tests/sh2_noncontrol_contract.c
    - tests/fixtures/sh2-noncontrol/vectors.h
    - .planning/phases/21-non-control-instructions/21-03-PLAN.md
key-decisions:
  - "Publish predecrement/post-increment register updates only after the bounded bus access succeeds, using prior operand snapshots for aliases."
  - "Scale raw displacements by transfer width with unsigned 32-bit effective-address arithmetic; use the decoded m field for B/W disp4 bases."
  - "Use the latched branch target plus two bytes for MOVA in an ordinary profile-6 delay slot and preserve the existing MOV.W/L PC-relative delay-slot restrictions."
patterns-established:
  - "Manual-derived vectors compare all CPU registers, typed fault fields and named guest-memory spans."
  - "R0-indexed tests pin the old index when R0 is also a source or destination."
requirements-completed: []
coverage:
  - id: D1
    description: "All planned profile-6 memory MOV forms cover their widths, addressing modes, aliases, sign extension and refused-access postconditions."
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (41 selected checks, sh2_noncontrol_contract)"
        status: pass
      - kind: integration
        ref: "./scripts/check.sh --headless (41 selected checks, sh2_noncontrol_contract)"
        status: pass
    human_judgment: false
  - id: D2
    description: "MOVA, SWAP.B, SWAP.W and XTRCT match their manual-derived PC and operand rules, including a BRA delay slot and aliased operands."
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (41 selected checks, sh2_noncontrol_contract)"
        status: pass
    human_judgment: false
duration: 42min
completed: 2026-12-04
status: complete
---

# Phase 21 Plan 03: MOV transfers and effective-address operations Summary

Profile 6 now executes byte, word and long auto-update, displaced, indexed and GBR-relative MOV forms, plus MOVA, SWAP and XTRCT, with alias-safe state commits and refusal vectors.

## Performance

- **Duration:** 42 minutes
- **Started:** Approximately 2026-12-04T23:56:00Z
- **Completed:** 2026-12-05T00:38:00Z
- **Tasks:** 2
- **Files modified:** 5

## Accomplishments

- Added all six predecrement-store and post-increment-load forms for profile 6. Vectors check separate and aliased registers, R15, sign extension, full-width long loads, misalignment, aligned map refusal, sentinel preservation and unsigned address wrap.
- Added the 18 displaced, R0-indexed and GBR-relative byte/word/long transfer forms. Vectors cover scaled and maximum displacements, sign-bit values, R0/base aliases, unscaled indexing and refused boundary accesses.
- Added MOVA for aligned normal PCs and a BRA delay slot whose target differs from the sequential PC, plus asymmetric SWAP.B, SWAP.W and XTRCT cases.
- Added a read-only opcode/vector review. It confirmed the decoder fields, vector expectations and XTRCT's corrected Rev. 5 §6.1.72 reference.

## Verification

- Task 1's final `./scripts/check.sh --headless` run passed all 41 selected checks with no failures or skips.
- Task 2's final `./scripts/check.sh --headless --sanitize` run passed all 41 selected checks with no failures or skips.
- Task-level evidence is non-canonical. Native, installed-consumer, installed-copy, installed graphics/audio and original-game validators were not run under the project headless policy.
- The independent [opcode and vector review](21-03-OPCODE-REVIEW.md) passed after the XTRCT citation correction; it did not run tests.

### Wave-level verification

- `./scripts/check.sh --headless` passed all 41 selected checks with no failures or skips; its non-canonical record is `build/headless/headless-evidence.json`.
- `./scripts/check.sh --headless --sanitize` passed all 41 selected checks with no failures or skips and no sanitizer findings; its non-canonical record is `build/headless-sanitize/headless-evidence.json`.
- Both wrappers verified the fixture-free headless selection. Native, installed-consumer and original-game validators were not run.
- These wave-level results are separate from the per-task results above.

## Task Commits

1. **Task 1: Execute all predecrement and post-increment moves** — `89bc663` (`feat`)
2. **Task 2: Complete displaced, indexed, GBR and effective-address transfers** — `c381234` (`feat`)

**Documentation correction:** `f39467a` corrects the XTRCT reference to Rev. 5 §6.1.72 and records the independent audit.

## Files Created/Modified

- `src/sh2.c` — profile-6 admission and execution for transfer, MOVA, SWAP and XTRCT forms.
- `tests/sh2_noncontrol_contract.c` — auxiliary-register seeding and post-state comparison for alias vectors.
- `tests/fixtures/sh2-noncontrol/vectors.h` — transfer values, memory spans, alias cases and refusal expectations.
- `21-03-PLAN.md` — corrected the XTRCT manual section reference.
- `21-03-OPCODE-REVIEW.md` — recorded the independent read-only decoder/vector audit.

## Decisions Made

- Auto-update state is committed only after a successful width- and alignment-admitted bus operation; aliased operands use their prior values.
- B/W disp4 forms use the decoded `m` register as base, while long disp4 stores use `n` and long disp4 loads use `m`.
- MOVA uses `((PC + 4) & ~3) + disp8*4` normally and `((latched_target + 2) & ~3) + disp8*4` in the tested delay slot.
- ISA-01 and ISA-05 remain pending until the full Phase 21 scope is complete.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Test oracle] Corrected several encoded words in the new vectors.**

- **Found during:** Tasks 1 and 2 verification, then the read-only opcode audit
- **Issue:** Some new predecrement, indexed-load, legacy indirect-store and XTRCT rows encoded `n` and `m` in the opposite order; the MOVA delay-slot row used BSR where the plan requires BRA.
- **Fix:** Re-encoded each word from the decoder format and changed the delay-slot branch to BRA.
- **Files modified:** `tests/fixtures/sh2-noncontrol/vectors.h`
- **Verification:** The final sanitizer and headless runs passed all selected checks with no skips.
- **Committed in:** `89bc663`, `c381234`

**2. [Rule 1 - Evidence reference] Corrected the XTRCT manual section citation.**

- **Found during:** Independent opcode/vector review
- **Issue:** The plan and two vectors cited §6.1.74, but the official Rev. 5 manual indexes XTRCT under §6.1.72.
- **Fix:** Updated the plan and vector references; the reviewer confirmed the corrected section against the official manual index.
- **Files modified:** `.planning/phases/21-non-control-instructions/21-03-PLAN.md`, `tests/fixtures/sh2-noncontrol/vectors.h`
- **Verification:** Read-only reviewer confirmation; no source logic changed after the passing checks.
- **Commit:** `f39467a`

**Total deviations:** 2 auto-fixed issues. Both corrections improve the accuracy of the implementation evidence; there was no scope change.

## Issues Encountered

The initial bounded runs exposed misencoded fixture words. Their causes were corrected before the final passing runs; failed attempt logs were retained through summary creation. The B/W displacement-store path was also corrected to use the decoder's `m` base field before verification.

## Known Stubs

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

Plan 21-03 is complete and ready for the remaining Phase 21 instruction plans. ISA-01 and ISA-05 remain pending until their full phase scope is complete. No user action is needed.

---
*Phase: 21-non-control-instructions*
*Completed: 2026-12-04*

## Self-Check: PASSED

- The summary, opcode review, source, vector header and contract runner exist.
- Task commits `89bc663`, `c381234` and documentation commit `f39467a` are ancestors of HEAD.
