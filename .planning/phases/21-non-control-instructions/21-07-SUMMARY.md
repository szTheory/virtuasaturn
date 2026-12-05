---
phase: 21-non-control-instructions
plan: "07"
subsystem: testing
tags: [SH-2, compiler, kernel-oracle, headless]
requires:
  - phase: 21
    provides: Profile-6 non-control instruction support, bounded headless runner, and historical kernel oracle
provides:
  - Current original-C profile-6 kernel checked against 17 independent sanitized host words
  - Preserved Phase 20 historical kernel vectors, provenance, and source identity
  - Pure current-result failure controls and recorded headless observations
affects: [Phase 22, ISA-01, ISA-02, ISA-04]
actuals:
  tokens: 9761.5
  tasks: 2
  commits: 2
plan_head_before: 206719f15bbf6ae783abf9b5dbcaac436edcb59d
plan_head_after: 44b13930a6d392c502cbcf530de12734fc1e8b39
tech-stack:
  added: []
  patterns:
    - Keep the historical kernel set separate from the combined current verification set
    - Record current emitted mnemonics from the function body through its return delay slot
key-files:
  created:
    - tests/kernels/noncontrol_results.c
  modified:
    - scripts/build_sh2_kernels.py
    - scripts/check.py
    - tests/kernels/expected-vectors.json
    - tests/kernels/provenance.json
    - tests/kernels/README.md
    - .planning/phases/21-non-control-instructions/21-VALIDATION.md
    - .planning/phases/21-non-control-instructions/21-07-LAUNCH-REVIEW.md
key-decisions:
  - Keep the seven historical kernels and their digest records byte-identical while verifying the new current kernel through a separate combined set.
  - Measure emitted current mnemonics only within the function body, excluding literal-pool data that objdump can display as instruction words.
  - Retain the existing 4 KiB image limit, 200,000 guest tick cap, 10-second kernel oracle timeout, 300-second headless deadline, and 58-second canonical deadline.
requirements-completed: [ISA-01, ISA-02, ISA-04]
coverage:
  - id: D1
    description: The current profile-6 kernel returns all 17 host-sanitized expected words while the seven historical kernel identities remain checked.
    requirement: ISA-01
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless; ./scripts/check.sh --headless --sanitize"
        status: pass
    human_judgment: false
  - id: D2
    description: Pure result controls accept a valid outcome and reject mismatches, malformed results, faults, incomplete or capped stops, refused loads, and runner failures.
    requirement: ISA-02
    verification:
      - kind: unit
        ref: "sh2_kernel_incomplete_control (38 self-test controls)"
        status: pass
    human_judgment: false
metrics:
  duration: 30min
  completed: 2026-12-04
  status: complete
---

# Phase 21 Plan 07: Compiled C Comparison and Historical Oracle Summary

**A current original-C kernel now checks 17 profile-6 result words against an independently sanitized host build, with the seven historical digests preserved.**

## Performance

- **Duration:** 30 min
- **Started:** 2026-12-05T03:23:12Z
- **Completed:** 2026-12-05T03:52:49Z
- **Tasks:** 2
- **Files modified:** 8, including the required independent review artifact

## Accomplishments

- Added `noncontrol_results.c`, a 308-byte current kernel with 17 expected words and measured emitted-instruction provenance. Its headless runner result matched every host-sanitized word.
- Preserved all seven historical vector and provenance entries and shared source digests. The Phase 20 outcome pin remains disabled; historical digest checks still run.
- Added pure current-result controls, registered the new C source in the headless identity report, and documented the bounded verification and its scope.
- Recorded a clean independent pre-run launch review before executing the new current guest.

## Task Commits

Each implementation task was committed atomically:

1. **Task 1: Add a terminating original C comparison and keep historical digest checks** — `c89cfdb` (`feat`)
2. **Task 2: Pin current-result failure controls and record bounded observations** — `44b1393` (`test`)

The required pre-execution review was committed separately as `206719f` (`docs(21-07): record pre-execution launch review`). The plan ledger measures two task commits from that review commit.

## Verification Results

- Task 1 headless gate passed in 7.00 seconds; the post-commit tracer gate passed in 5.18 seconds. The latter ran `sh2_kernel_oracle` in 1.14 seconds and reported 17 current words, 116 instructions, seven historical kernels, and a passing current result.
- Task 2 plain headless gate passed in 5.16 seconds; the sanitizer gate passed in 19.38 seconds. Each report recorded 41 selected tests, zero failures, zero skips, and the new source identity `87f1468fcd88462596169239f383749960479ec7b5b0b1b60a799a6433da550b`.
- In Task 2, the current oracle completed in 1.10 seconds plain and 1.30 seconds sanitized. The pure self-test reported 38 controls.
- Static syntax checks and `git diff --check` passed. The exact headless selection remained fixture-free; native and installed tests were not run.

## Decisions Made

- Kept `KERNELS` as the seven historical records and used `ALL_KERNELS` only for current plus historical builds and verification. Regeneration refuses any historical vector, source/image digest, support digest, or outcome-pin change.
- Recorded current disassembly through the function's RTS delay slot and excluded literal-pool words, which objdump may render as misleading instruction entries.
- Added the current image through the existing `start_runner` admission. Its argv construction and path checks remain unchanged, and CTest registration and selection were not changed.

## Deviations from Plan

None. The independent launch review was required by the project execution gate before the new current guest could run; its report found no launch or selection blocker.

## Issues Encountered

- The initial compiler-root attempt used a relative path, which the pinned-tool admission correctly rejected before building or writing evidence. The generator was rerun with its existing default pinned local compiler and completed successfully; no download or tool setup was performed.
- The first disassembly inventory included literal-pool data that objdump printed in instruction form. The parser was constrained to the function body through the RTS delay slot, and provenance was regenerated after confirming all historical records remained unchanged.

## Scope and Limitations

All successful observations are headless emulator and compiler checks. They establish the listed source, image, runner outcome, result words, and bounded test results only; they do not claim native behavior or independent hardware accuracy. The independent Nyquist audit remains responsible for updating `nyquist_compliant` in `21-VALIDATION.md`.

## Next Phase Readiness

Plan 21-07 is complete, and the Phase 21 validation record has current task mappings and measured results. No user action is needed for this plan; Phase 22 coverage and any hardware/native claims remain outside this scope.

---
*Phase: 21-non-control-instructions*
*Completed: 2026-12-04*

## Self-Check: PASSED

The summary file exists and both task commits (`c89cfdb`, `44b1393`) are ancestors of the current branch head.
