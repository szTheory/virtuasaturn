---
phase: 23-proof-and-qualification
plan: "01"
subsystem: api
tags: [C, POSIX, profile-6, CMake, CTest]
requires: []
provides:
  - Public profile-6 CPU snapshots and a bounded raw-image developer runner
  - Headless contract coverage for snapshot state, runner refusals, and selection locks
affects: [phase-23-05, headless-verification]
actuals:
  tokens: 14758
  tasks: 3
  commits: 1
plan_head_before: 14c31c08f53d70ed77786abf8b7a5dbf9b9f4cbd
plan_head_after: 19d39040f55f3694a83aed3b7b819f261590d03e
tech-stack:
  added: []
  patterns: [explicit copied CPU snapshots, bounded POSIX file intake, fixture-free CTest selection]
key-files:
  created: [src/sh2_run.c, tests/profile6_runner_contract.py]
  modified: [include/virtuasaturn/core.h, src/core.c, tests/profile6_contract.c, CMakeLists.txt, scripts/check.py, tests/qualification_evidence_contract.py, docs/api-contract.md, .planning/phases/23-proof-and-qualification/23-01-PLAN.md]
key-decisions:
  - "Keep runner state reads on the public API and admit only bounded raw profile-6 images."
  - "Serialize the build-tree runner and evidence validator with the existing vs_build_tree resource lock."
patterns-established:
  - "CPU state queries publish a local copy only on success and do not advance the machine."
  - "CTest launch contracts use explicit fixture-free selections and bounded subprocess output."
requirements-completed: [RUN-01, RUN-02]
coverage:
  - id: D1
    description: "Public CPU snapshots and a bounded profile-6 runner return execution state, typed faults, and requested bytes."
    requirement: RUN-01
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless --fixture-exclude-any '.*' -R '^(profile6_contract|profile6_runner_contract)$' --no-tests=error --output-on-failure"
        status: pass
    human_judgment: false
  - id: D2
    description: "Headless selection validation pins the runner and prevents concurrent build-tree mutation."
    requirement: RUN-02
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless --fixture-exclude-any '.*' -R '^qualification_evidence_contract$' --no-tests=error --output-on-failure"
        status: pass
    human_judgment: false
duration: 49min
completed: 2026-12-05
status: complete
---

# Phase 23 Plan 01: Public profile-6 state and runner

**Public CPU snapshots and a bounded profile-6 command expose execution state through the stable API with controlled raw-image intake.**

## Performance

- **Duration:** 49 minutes
- **Started:** 2026-12-05T23:40:46Z
- **Completed:** 2026-12-06T00:29:44Z
- **Tasks:** 3
- **Files modified:** 11

## Accomplishments

- Added `vs_cpu_state` and `vs_instance_get_cpu_state` for read-only snapshots of profile-6 master CPU registers and pending branch state.
- Added the POSIX `virtuasaturn-sh2-run` command using only the public API, bounded image intake and tick execution, explicit memory-range limits, and typed JSON fault output.
- Added positive and refusal contract coverage, documented the public API and runner, and serialized the runner with the build-tree validator.

## Task Commits

The three plan tasks were present together in the shared working tree when execution resumed and were committed as one scoped implementation change:

1. **Task 1: Public CPU state and runner** - `19d3904` (`feat`)
2. **Task 2: Runner and snapshot contracts** - `19d3904` (`feat`)
3. **Task 3: API and runner documentation** - `19d3904` (`feat`)

## Files Created/Modified

- `include/virtuasaturn/core.h`, `src/core.c` - Add the copied CPU-state API and profile checks.
- `src/sh2_run.c` - Add the bounded developer command and subsecond file-change checks.
- `tests/profile6_contract.c`, `tests/profile6_runner_contract.py` - Cover snapshots, execution results, and input refusals.
- `CMakeLists.txt`, `scripts/check.py`, `tests/qualification_evidence_contract.py` - Register and pin the headless runner; share `vs_build_tree` locking with the validator.
- `docs/api-contract.md` - Document the snapshot contract and runner example.
- `.planning/phases/23-proof-and-qualification/23-01-PLAN.md` - Include the qualification validator in the plan's scoped files.

## Decisions Made

- The runner is developer-only, accepts raw images for profile 6, and performs machine reads through the public API.
- The runner and qualification validator share `RESOURCE_LOCK vs_build_tree` because each may create temporary entries under the build tree.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Corrected the expected typed guest fault**
- **Found during:** Task 2 runner contract
- **Issue:** The test expected a direct illegal-instruction fault for opcode `0xF000`; with default VBR zero, the general-illegal vector access at `0x10` instead causes a typed data-range fault.
- **Fix:** Assert the observed fault kind, PC, opcode, and vector address exactly (`kind: 4`, image PC, opcode `0xF000`, address `0x10`).
- **Files modified:** `tests/profile6_runner_contract.py`
- **Verification:** Independent review refreshed and approved the corrected launch digest; the bounded two-test CTest selection passed.
- **Committed in:** `19d3904`

**2. [Rule 3 - Blocking verification] Serialized build-tree temporary-file activity and updated the headless validator**
- **Found during:** The single `./scripts/check.sh --headless` wave-gate attempt
- **Issue:** `qualification_evidence_contract` still asserted 41 headless tests after the new runner made 42. Concurrent temporary-directory activity under the build tree also changed ancestor metadata during evidence comparison.
- **Fix:** Give `profile6_runner_contract` the existing `vs_build_tree` lock, add it to the validator's lock group and pinned HEADLESS membership, and update the count to 42. Add the validator to Plan 23-01's file scope.
- **Files modified:** `CMakeLists.txt`, `tests/qualification_evidence_contract.py`, `.planning/phases/23-proof-and-qualification/23-01-PLAN.md`
- **Verification:** Independent review refreshed and approved the lock/validator digests; the one authorized fixture-free validator rerun passed.
- **Committed in:** `19d3904`

**3. [Rule 2 - Missing critical correctness check] Compare subsecond file timestamps**
- **Found during:** Independent launch review
- **Issue:** Whole-second file metadata checks could miss an image modification within the same second.
- **Fix:** Compare Darwin `st_mtimespec`/`st_ctimespec` or POSIX `st_mtim`/`st_ctim` in the post-read snapshot check while preserving device, inode, size, whole-second, and EOF checks.
- **Files modified:** `src/sh2_run.c`
- **Verification:** The refreshed reviewer GO covered the resulting source digest; runner contract passed.
- **Committed in:** `19d3904`

**Total deviations:** 3 auto-fixed issues (Rule 1: 1, Rule 2: 1, Rule 3: 1)
**Impact on plan:** The corrections keep the approved scope and close a test expectation error, a build-tree race, and a subsecond file-change gap.

## Issues Encountered

- The exact profile-6 selection initially failed only at `typed_guest_fault`; the expected vector-access data-range fault was corrected and both selected contract tests then passed.
- The single headless wave gate failed only at `qualification_evidence_contract` due to the stale test count and concurrent build-tree temporary directory entries. The focused validator test passed after the lock and count corrections. The wave gate was not repeated; Phase 23-05 owns the final frozen-source gates.
- The successful targeted validator result was 1/1 passed in 2.88 seconds. Its bounded collector reported clean process reaping, no timeout, and no truncated output.

## Verification

- Headless CMake configure with `VS_ENABLE_APPKIT=OFF` and `VS_ENABLE_NATIVE_TESTS=OFF` succeeded.
- CLI and snapshot contract targets built successfully.
- The exact fixture-free profile selection passed both `profile6_contract` and `profile6_runner_contract` after the expected-fault correction.
- The exact fixture-free `qualification_evidence_contract` selection passed after the resource-lock and validator updates.
- Static `git diff --check` and Python AST parsing passed. Fresh `ctest -N` listings showed exactly the intended two-test and one-test selections. Registry inspection confirmed both build-tree tests carry `vs_build_tree` and no fixtures.
- The full headless gate was run once and failed as described above. It was not retried. No native/AppKit test or sanitizer aggregate was run.

## User Setup Required

None.

## Next Phase Readiness

Plan 23-01 deliverables are complete. Phase 23-05 should run the final frozen-source gates; the known headless validator failure is fixed and has a passing focused retest.

## Self-Check: PASSED

---
*Phase: 23-proof-and-qualification*
*Completed: 2026-12-05*
