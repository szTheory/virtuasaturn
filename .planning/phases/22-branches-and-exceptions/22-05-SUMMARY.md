---
phase: 22-branches-and-exceptions
plan: "05"
subsystem: testing
tags: [sh2, oracle, coverage, headless, security]
requires:
  - phase: 22-04
    provides: Complete declared SH-2 kernel set, form inventory, and manual semantic checks
provides:
  - Exact comparison of all eight profile-6 kernels against rebuilt sanitized host vectors
  - Versioned report joining manual checks to forms observed at actual guest dispatch
  - Independent security review and launch-safety review for the bounded headless route
affects: [phase-22-verification, sh2-oracle, security]
actuals:
  tokens: 9435
  tasks: 3
  commits: 5
  plan_head_before: 3fdc96c757515f393dd243ae6fd5c04072e4ae16
  plan_head_after: a78eeb5ef9afb0556f76bbc8ee4bc310c0281217
tech-stack:
  added: []
  patterns:
    - Share one absolute child deadline across the registered verification route
    - Record decoder forms only when a one-tick machine slice consumes an instruction
key-files:
  created:
    - .planning/phases/22-branches-and-exceptions/22-SECURITY.md
  modified:
    - scripts/build_sh2_kernels.py
    - tests/kernel_runner.c
    - CMakeLists.txt
    - tests/kernels/README.md
key-decisions:
  - Keep the seven historical kernel records and digests unchanged while independently checking the complete eight-kernel set.
  - Count a form as dispatched only when the guest actually consumed its one-tick instruction; retain manual-vector evidence as a separate coverage signal.
  - Cap verify-route children at seven seconds so process-group cleanup and reporting fit within the unchanged ten-second oracle CTest limit.
  - Treat both headless records as noncanonical software evidence; they make no Saturn hardware or timing claim.
patterns-established:
  - Trace reports use the canonical decoder enum and link observed forms to only the kernels that dispatched them.
  - Publish the bounded coverage receipt only after exact results, complete kernel sets, and semantic inventory all pass.
requirements-completed: [ORC-03, ORC-04]
coverage:
  - id: D1
    description: All eight admitted profile-6 kernels match their independently rebuilt 17-word sanitized host results.
    requirement: ORC-04
    verification:
      - kind: integration
        ref: "build/headless/Testing/Temporary/LastTest.log#sh2_kernel_oracle"
        status: pass
      - kind: integration
        ref: "build/headless-sanitize/Testing/Temporary/LastTest.log#sh2_kernel_oracle"
        status: pass
    human_judgment: false
  - id: D2
    description: The 142-form report separates manual vectors from forms observed at actual guest dispatch and names any semantic gaps.
    requirement: ORC-03
    verification:
      - kind: unit
        ref: "python3 -B -m unittest -v scripts.build_sh2_kernels.KernelResultSetTests"
        status: pass
      - kind: integration
        ref: "build/headless/sh2-kernel-oracle/oracle-coverage.json"
        status: pass
      - kind: integration
        ref: "build/headless-sanitize/sh2-kernel-oracle/oracle-coverage.json"
        status: pass
    human_judgment: false
  - id: D3
    description: The fixed headless verification route has independent security and launch-safety review.
    verification:
      - kind: other
        ref: ".planning/phases/22-branches-and-exceptions/22-SECURITY.md"
        status: pass
      - kind: other
        ref: "Independent launch review of the resolved runner/companion paths, argv, process cleanup, and fixture-free CTest selection"
        status: pass
    human_judgment: false
duration: 36 min
completed: 2026-12-05
status: complete
---

# Phase 22 Plan 05: Complete kernel oracle and security audit Summary

**All eight profile-6 kernels now match sanitized host expectations, with a checked 142-form report tied to real dispatches and an independent security review.**

## Performance

- **Duration:** 36 min
- **Started:** 2026-12-05T19:20:00Z
- **Completed:** 2026-12-05T19:55:32Z
- **Tasks:** 3
- **Files modified:** 5 implementation and audit files

## Accomplishments

- Compared all eight declared kernels against 17 freshly rebuilt host words each. The seven historical records and expected vectors remain unchanged.
- Added opt-in trace mode that records a canonical form only when a one-tick dispatch consumed an instruction, then verifies trace and batched outcomes match.
- Produced byte-identical plain and sanitized coverage reports for all 142 forms: all 142 have manual-vector evidence, 90 were observed in guest dispatch, and none lack semantic coverage.
- Closed all four registered security rows with zero open high-severity findings. Independent launch review passed before the first trace invocation.

## Verification

- `python3 -B -m unittest -v scripts.build_sh2_kernels.KernelResultSetTests`: 8 tests passed.
- Builder `--self-test`: 40 controls passed, including wrong expectation, withheld kernel, malformed and duplicate trace IDs, and missing manual evidence.
- `./scripts/check.sh --headless`: passed; all 41 selected tests ran without skips. The oracle completed in 3.49 seconds and compared all eight kernels.
- `./scripts/check.sh --headless --sanitize`: the oracle passed in 3.49 seconds and produced the same 23,975-byte coverage report as the plain tree. The full selection failed only because the pre-existing `original_graphics_game_contract` child exceeded its unchanged 10-second timeout (10.12 seconds). All other selected tests passed. This load-sensitive timeout is already recorded in Phase 22 `WINDOWS.md` entry 14 and `deferred-items.md`; it was not retried or changed.
- Both runs used the exact 41-test headless allowlist with `--fixture-exclude-any '.*'`, AppKit and native tests OFF, and the oracle's unchanged 10-second timeout. The results are noncanonical software evidence and do not qualify Saturn hardware behavior or timing.

## Task Commits

Each task was committed atomically:

1. **Task 1: Compare the full original kernel set and exercise both failure controls** - `daa4848` (TDD RED), `c12e3a5` (fix).
2. **Task 2: Bind the per-form report to manual checks and actual guest execution** - `b98b55d` (TDD RED), `d19ce88` (feature).
3. **Task 3: Obtain the independent phase security audit and verify both headless modes** - `a78eeb5` (audit artifact).

## Files Created/Modified

- `scripts/build_sh2_kernels.py` - Complete kernel-set validation, trace parsing, semantic inventory, bounded child lifecycle, and deterministic report publication.
- `tests/kernel_runner.c` - Test-only trace option tied to actual profile-6 dispatches; ordinary CLI and JSON remain unchanged.
- `CMakeLists.txt` - Supplies the admitted semantic companion to the existing oracle test without adding a test or changing its timeout.
- `tests/kernels/README.md` - Documents the reproduction recipe, report fields, and evidence limits.
- `.planning/phases/22-branches-and-exceptions/22-SECURITY.md` - Independent source-grounded threat review and accepted-risk record.

## Decisions Made

- Preserve the historical seven-kernel records and verify the eighth current kernel through the same exact result gate.
- Keep manual semantic evidence distinct from executed-form evidence; require manual evidence for every form not emitted by the compiler corpus.
- Use a shared seven-second child deadline so timeout cleanup fits under the existing 10-second CTest deadline.
- Keep the interrupt seam test-injected and the host/guest comparison explicitly noncanonical.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 2 - Missing critical functionality] Bound verify-route child cleanup beneath the CTest timeout**

- **Found during:** Task 2 launch-safety review
- **Issue:** The prior per-child deadline was longer than the 10-second oracle CTest limit. Because children run in their own sessions, CTest could terminate the Python wrapper while a child remained alive. CMake 3.21 compatibility rules out using the newer timeout-signal property.
- **Fix:** Added a shared seven-second absolute child deadline for the registered verify route. Expiry kills the dedicated process group and reaps the direct child, leaving three seconds for cleanup and reporting. The 10-second oracle timeout and all other plan bounds remain unchanged.
- **Files modified:** `scripts/build_sh2_kernels.py`
- **Verification:** Independent launch review passed before route execution; the sanitized oracle completed successfully in 3.49 seconds.
- **Committed in:** `d19ce88`

**Total deviations:** 1 auto-fixed (Rule 2)
**Impact on plan:** The launch review's process-lifetime finding is closed without increasing any deadline. One unrelated pre-existing sanitizer timeout remains documented and was not retried.

## Issues Encountered

The full sanitized headless check encountered the known load-sensitive graphics runner timeout. Its own isolated graphics test, all other selected cases, and the new sanitized SH-2 oracle passed. Per the existing boundary, the CTest timeout was not raised and the full sanitizer suite was not repeated.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

The Phase 22 software oracle and independent audit artifacts are complete. The remaining full sanitized-suite timeout is the previously recorded graphics test item; no Phase 22 kernel or launch-safety issue is open.

---
*Phase: 22-branches-and-exceptions*
*Completed: 2026-12-05*

## Self-Check: PASSED
