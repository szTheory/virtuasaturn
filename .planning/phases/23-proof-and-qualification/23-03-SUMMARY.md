---
phase: 23-proof-and-qualification
plan: "03"
subsystem: testing
tags: [C, SH-2, profile-6, installed-consumer, CMake, CTest]
requires:
  - phase: 23-proof-and-qualification
    provides: 23-01 public CPU-state query and 23-02 integrated qualification-test edits
provides:
  - Relocated installed consumer that observes profile-6 branch state through the installed public header
  - Synthetic profile6_public validator rejection controls and package-identity binding
affects: [phase-23-05, headless-installed-evidence]
actuals:
  tokens: 6043
  tasks: 2
  commits: 17
plan_head_before: 4c7ac79ba81c14aeb0f6baf9c2730089e72bbe8e
plan_head_after: d5439e9faefe33cbbc4da54afd9fe0788c1e43d2
tech-stack:
  added: []
  patterns: [fixed-argument installed probe, staged-then-published evidence, exact-type evidence validation]
key-files:
  created: [.planning/phases/23-proof-and-qualification/23-03-LAUNCH-REVIEW.md]
  modified: [tests/installed/consumer.c, tests/installed_consumer.py, tests/qualification_evidence_contract.py]
key-decisions:
  - "The profile-6 probe is an exact argc==2 --profile6-state mode launched only on the no-native route; no copied source or CTest registration was added."
  - "The consumer's guest branches over a detectable R2 write so a sequential fallthrough fails, and every result and snapshot is sentinel-initialized."
  - "The record is staged, checked against pre/post-build and retained package/executable identities, and published only after the overall deadline holds."
  - "Accepted launch-review residuals: concurrent runs against one build directory (excluded by the serial-execution rule) and no mocked-main route test (beyond the plan's validator pattern)."
patterns-established:
  - "A fixed-argument installed probe publishes its observation only after source, copy, artifact and executable identities agree."
  - "Evidence validators use exact-type checks and independently authored literal records so bool/float substitutes fail."
requirements-completed: [PRF-02, RUN-02]
coverage:
  - id: D1
    description: "The relocated installed consumer builds against the moved archive and header, runs an original MOV/BRA/slot/SLEEP guest, and reports a pending branch, slot result, clean wait and stack through the public CPU-state query."
    requirement: PRF-02
    verification:
      - kind: integration
        ref: "build/headless/installed-headless.json profile6_public (status pass, pending target 100679690, slot delay_pending 0)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The synthetic validator controls accept the valid record and reject a wrong target, wrong cleared flag, missing/extra fields, bool-for-int and float-for-int values, and malformed identities."
    requirement: PRF-02
    verification:
      - kind: unit
        ref: "ctest --test-dir build/headless --fixture-exclude-any '.*' -R '^qualification_evidence_contract$' --no-tests=error --output-on-failure"
        status: pass
    human_judgment: false
  - id: D3
    description: "The relocated observation is bound to the run's installed header, archive and executable identities and cannot satisfy the canonical validator."
    requirement: RUN-02
    verification:
      - kind: integration
        ref: "installed-headless.json profile6_public.identities == report.identities header/archive; validate_evidence requires native/sanitize mode"
        status: pass
    human_judgment: false
duration: about 2 hours across 16 independent review rounds
completed: 2026-12-08
status: complete
---

# Phase 23 Plan 03: Relocated public profile-6 consumer

**The relocated installed consumer now observes profile-6 branch state through the installed public header, and the headless report binds that observation to the moved package.**

## Performance

- **Duration:** About 2 hours, dominated by 16 read-only independent review rounds
- **Started:** 2026-12-09T00:54Z
- **Completed:** 2026-12-09T01:40Z
- **Tasks:** 2
- **Files modified:** 4 (including the launch-review record)

## Accomplishments

- Added an exact `argc==2` `--profile6-state` mode at the start of the copied
  consumer's `main`, before fixture I/O. It loads an original 12-byte
  `MOV #0x12,R0; MOV #0x34,R1; BRA over MOV #0x99,R2; slot ADD #1,R1; SLEEP`
  guest, reads the pending PC/R0/target, then the slot R1/pending state, then
  the clean wait, final PC, R2 and stack through `vs_instance_get_cpu_state`.
- Every output struct and advance result is sentinel-initialized, the branch
  target skips a detectable R2 write, the waiting call is repeated to prove
  sticky state, and the record write/flush is checked.
- Ran the probe only inside `if args.no_native:` after relocation, configure,
  build, compile/link closure and package-path checks. The launched argv is
  exactly `command[:-1] + ["--profile6-state"]`.
- Bound the record to the configured installed header/archive before and after
  the build and to the retained archive/header/executable at publication; a
  stale or mispackaged install cannot pass.
- Added `validate_profile6_public` with a closed raw shape and exact types, and
  an independent `Profile6PublicEvidence` test class covering the valid record,
  wrong target, wrong cleared flag, missing/extra fields, bool-for-int,
  float-for-int and malformed identities, plus AST checks on the guarded launch
  and report write.
- Kept the copy manifest, CTest registry, native exclusions, 40 s overall limit,
  65,536 B per-file and 262,144 B aggregate caps unchanged. No new copied source
  and no new CTest registration.

## Task Commits

The independent review gate (T-23-09) drove one implementation commit and a
chain of review-fix commits. All are scoped to the plan's three source files
plus the launch-review record.

1. **Task 1: Observe profile-6 CPU state from the relocated consumer** — `ede0725` (`feat`)
2. **Task 1 review fixes** — `a917fca`, `a725fe3`, `b33770a`, `880c8e9`, `0852591`, `6066d89` (`fix`)
3. **Task 2: Pin the relocated evidence boundary and size checks** — `436ab89`, `29e326d`, `7a62e1c`, `4ad8904`, `83e92fd`, `204a7c9`, `9903149`, `8925aa1`, `4cb3a97` (`fix`)
4. **Launch review record** — `d5439e9` (`docs`)

The plan metadata commit (this summary and state) follows separately.

## Files Created/Modified

- `tests/installed/consumer.c` — Original profile-6 state guest and exact-mode dispatch.
- `tests/installed_consumer.py` — No-native-gated probe, package/executable identity checks, staged publication and `validate_profile6_public`.
- `tests/qualification_evidence_contract.py` — `Profile6PublicEvidence` synthetic controls and route AST checks.
- `.planning/phases/23-proof-and-qualification/23-03-LAUNCH-REVIEW.md` — Independent launch review, examined digests and accepted residuals.

## Decisions Made

- The probe uses the public `VS_PROFILE_DIRECT_LOAD_SH2`, `vs_instance_load_direct`, `vs_instance_advance`, `vs_instance_get_cpu_state` and `vs_instance_destroy` APIs only; the installed target compiles with `NDEBUG`, so every observation is an explicit check.
- The guest branches over an `MOV #0x99,R2` so a CPU that ignores the delay-slot target fails at `slot.pc` and `r2`, not only at the pending flag.
- The record is staged locally and published only after the deadline and all identity checks; any failure clears `status` and drops the staged record.
- No CTest registration was added; the probe remains a direct `--no-native` command as the plan requires.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Initial guest/record defects found by the first independent review**
- **Found during:** Pre-execution launch review, round 1
- **Issue:** The consumer record omitted `schema_version`; the image buffer was sized `sizeof guest * 2` and loaded uninitialized bytes; the branch target equalled the sequential PC; and the harness masked child-supplied identities before validation.
- **Fix:** Emit `schema_version`, size the image to `sizeof guest`, branch over a detectable R2 write, and validate the raw child shape before binding harness identities.
- **Files modified:** `tests/installed/consumer.c`, `tests/installed_consumer.py`
- **Committed in:** `a917fca`

**2. [Rule 2 - Missing critical validation] Provenance and observation hardening from later review rounds**
- **Found during:** Pre-execution launch review, rounds 2-16
- **Issue:** Pending R1 was unchecked, partial result writes could inherit fields, stdout framing was loose, package identities were checked after launch, the retained executable was not rechecked at publication, and the validator had no negative controls.
- **Fix:** Sentinel-initialize snapshots/results, assert sticky waiting state, require one newline-terminated record, verify configured package bytes before/after build, recheck retained artifacts and executable at publication, and add the `Profile6PublicEvidence` rejection controls.
- **Files modified:** the plan's three source files
- **Committed in:** `a725fe3` through `4cb3a97`

**3. [Rule 3 - Blocking verification] Validator controls were required before the launch**
- **Found during:** Pre-execution launch review
- **Issue:** The review classified the missing negative validator controls as Medium and would not issue a clean launch verdict without them.
- **Fix:** Implemented the Task 2 synthetic controls before the first probe execution, then ran the plan's Task 2 verify selection. The two tasks were therefore interleaved; the Task 2 implementation is committed in the review-fix chain.
- **Files modified:** `tests/qualification_evidence_contract.py`
- **Committed in:** `436ab89` onward

**Total deviations:** 3 process/implementation deviations (Rule 1: 1, Rule 2: 1, Rule 3: 1)
**Impact on plan:** No scope, cap, deadline, native-exclusion or canonical-evidence change. The launch path was hardened beyond the plan text by the required independent review.

## Issues Encountered

- The independent review lane found a genuine High defect (`schema_version` omission) and multiple Medium provenance/test gaps across sixteen rounds. Each was fixed and re-reviewed; the final review left only the two accepted residuals recorded in `23-03-LAUNCH-REVIEW.md`.
- The probe's first execution occurred only after the launch review was committed and its examined digests matched the tree.

## Verification

- Read-only inventory before execution: `status pass`, 219,609 B actual, 262,144 B aggregate, 42,535 B headroom; `consumer.c` 26,814 B of 65,536 B.
- Both headless caches OFF: `VS_ENABLE_APPKIT:BOOL=OFF`, `VS_ENABLE_NATIVE_TESTS:BOOL=OFF`.
- Reviewed headless installed run: exit 0, `status pass`, `mode headless`, `canonical false`, elapsed 5.8468 s of 40 s; `profile6_state` stage 0.006665 s.
- `profile6_public`: pending `pc=100679686, r0=18, target=100679690, delay_pending=1`; slot `r1=53, pc=100679690, delay_pending=0`; final `stop=waiting_for_interrupt, ticks=5, r1=53, r2=0, stack=101711872`.
- Record identities match the run: header `3d610038dd6f…d15339`, archive `05523129b8bd…a1b2c9`, executable `74126e97680e…`.
- Task 2 selection: `ctest --test-dir build/headless -N --fixture-exclude-any '.*' -R '^qualification_evidence_contract$'` shows exactly one test; the run passed 61 tests in 0.98 s.
- Wave gate `./scripts/check.sh --headless`: pass, non-canonical record, 43 headless tests, ctest 4.82 s; native and installed validators listed as not run.
- `git diff --check` clean.

## Known Stubs

None.

## Threat Flags

None. The probe adds no new endpoint, auth path, file-access pattern or trust-boundary schema; it reuses the existing installed-consumer launcher and public API.

## Next Phase Readiness

Plan 23-03 is complete. Plan 23-05 still owns the frozen-source plain and focused sanitizer ladder, installed evidence on final sources, the independent security audit and the final qualification record. Native authority remains ungranted.

## Self-Check: PASSED
