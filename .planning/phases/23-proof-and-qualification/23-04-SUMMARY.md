---
phase: "23"
plan: "04"
subsystem: testing
tags: [python, qualification, measurement, sha256]
requires:
  - phase: 20
    provides: Retained five-guest QUAL-01 workload, timing samples, output identities, and recheck.
provides:
  - Bounded final-source measurement mode with exact baseline binding and pure comparison controls.
affects: [23-05, qualification]
actuals:
  tokens: 12677
  tasks: 2
  commits: 4
plan_head_before: 8a7fe2a4ad40d220b96c35a3926fdf05bb1eb417
plan_head_after: 100880aa73b14252fd6fbc7269d884600196f038
tech-stack:
  added: []
  patterns: [Atomic confined JSON publication, before-and-after source and input hashing]
key-files:
  created: [tests/test_cpu_baseline_measurement.py]
  modified: [scripts/capture_cpu_baseline.py]
key-decisions:
  - Preserve the historical slower-median selection across at most two load batches.
  - Report rates as derived measurements and label the 94-tick tracer clock-resolution dominated.
patterns-established:
  - Each repeat must match all retained guest output fields before a comparison can be assembled.
requirements-completed: [QUAL-01]
coverage:
  - id: D1
    description: Confined final-source comparison mode and pure controls for the retained five-guest measurement.
    requirement: QUAL-01
    verification:
      - kind: unit
        ref: python3 -B tests/test_cpu_baseline_measurement.py
        status: pass
    human_judgment: false
metrics:
  commits: 4
  duration: 16min
  completed: 2026-12-05
status: complete
---

# Phase 23 Plan 04: Final-source measurement tooling Summary

Added a confined final-source measurement mode that binds five timed guest runs per batch to the retained Phase 20 baseline, with output parity checks and no speed claim.

## Performance

- **Duration:** 16 min
- **Started:** 2026-12-05T23:34:00Z
- **Completed:** 2026-12-05T23:50:00Z
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Added `qual01 --measurement-output` for the exact `build/headless` fixtures, pinned Phase 20 baseline and recheck, historical per-guest budgets, optimized C17 public driver, and 120-second child deadline.
- Validated every repeat against the baseline image, stop/fault, counts, frame and PCM totals, and video/PCM/WRAM digests. The normalized record keeps both load batches, five raw timings per batch, medians, counts, load/CPU context, input and implementation hashes, source commit, and derived instruction rates.
- Confined reports to `build/phase23-qualification`, refused symlinked or existing destinations, and published only schema-validated records atomically after source, image, and comparison checks pass.
- Preserved the historical `source_hashes()` contract and legacy capture, compare, and classification modes. The report is non-canonical and states “measurement only, no speed claim”; the 94-tick tracer is marked clock-resolution dominated.

## Task Commits

1. **Task 1 RED:** `773c4be` — specify final-source measurement comparison.
2. **Task 1 GREEN:** `36f2071` — implement final-source measurement comparison.
3. **Task 2 RED:** `2ac2939` — reject unsafe measurement reports.
4. **Task 2 GREEN:** `100880a` — validate and confine measurement reports.

## Files Created/Modified

- `scripts/capture_cpu_baseline.py` — Added the measurement-only mode, exact historical/source/input binding, repeat validation, bounded workspace and atomic report publication.
- `tests/test_cpu_baseline_measurement.py` — Added synthetic comparison, rate, repeat, provenance, request, cache, path, and report-shape controls.

## Decisions Made

- Retained the existing policy: if the first batch starts with load above CPU count, collect exactly one second batch, preserve both, and select the slower median.
- Kept the rate fields informational and explicitly excluded a performance or hardware claim.

## TDD Gate Compliance

- **Task 1:** The named comparison test failed because the assembler was absent; the RED evidence classifier accepted the assertion failure. The pure suite then passed after implementation.
- **Task 2:** The named publication test failed because a malformed record could be written; the RED evidence classifier accepted the assertion failure. The full 12-test pure suite passed after adding report validation.

## Deviations from Plan

None. The additional schema validation prevents malformed success records and is within the planned failed-publication control.

## Verification

- `python3 -B tests/test_cpu_baseline_measurement.py` — passed (12 tests).
- `git diff --check -- scripts/capture_cpu_baseline.py tests/test_cpu_baseline_measurement.py` — passed.

No guest measurement or capture subprocess mode was run. Plan 23-05 owns the frozen-source run after its independent process and selection review.

## User Setup Required

None.

## Next Phase Readiness

The measurement command and pure controls are ready for the review and frozen-source comparison in Plan 23-05. The historical baseline and Phase 20 recheck remain unchanged.

## Self-Check: PASSED

The script, test, and summary files exist, and all four task commits are ancestors of the current HEAD.

---
*Phase: 23-proof-and-qualification*
*Completed: 2026-12-05*
