---
phase: 21-non-control-instructions
plan: "02"
subsystem: cpu-core
tags: [sh2, profile-6, special-registers, headless-tests]
requires:
  - phase: 21-01
    provides: [profile-6 CPU rules, canonical SR.T state, manual-derived vector runner]
provides:
  - Profile-6 direct LDC/LDS/STC/STS forms for SR, GBR, VBR, MACH, MACL and PR
  - CLRT, SETT and CLRMAC execution under the profile-6 rule
  - Width-four post-increment loads and pre-decrement stores through the bounded core bus
  - Failure vectors that check typed faults and preserve CPU and memory state
affects: [21-03, profile-6-instruction-expansion]
actuals:
  tokens: 10809
  tasks: 2
  commits: 2
tech-stack:
  added: []
  patterns: [bounded-bus-commit-after-success, explicit-CPU-state-vectors]
key-files:
  created:
    - .planning/phases/21-non-control-instructions/deferred-items.md
  modified:
    - src/sh2.c
    - tests/sh2_noncontrol_contract.c
    - tests/fixtures/sh2-noncontrol/vectors.h
    - tests/profile6_contract.c
key-decisions:
  - "Mask SR loads and STC SR reads with the existing 0x000003f3 writable mask; keep other special registers full-width."
  - "Commit an auto-updated Rn base only after the width-four bounded bus operation succeeds."
  - "Keep PR transfer values literal and the six zero values as software-model defaults, not hardware reset claims."
patterns-established:
  - "Special-register vectors compare every CPU register, fault field and named memory span."
  - "Memory-form tests pin big-endian four-byte accesses and refused-operation prestate."
requirements-completed: []
coverage:
  - id: D1
    description: "Profile 6 executes all direct special-register transfers and flag operations with SR masking."
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless (profile6_contract, sh2_noncontrol_contract)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Profile 6 executes every longword special-register form through bounded memory and preserves state on refused accesses."
    verification:
      - kind: integration
        ref: "./scripts/check.sh --headless --sanitize (sh2_noncontrol_contract)"
        status: pass
    human_judgment: false
commits: 2
plan_head_before: 4fb7939ee5870e63fb9959bc1759f8bca47e5dcc
plan_head_after: d864d8ad8c305973752f13d2679593f67dd24bf7
duration: 35min
completed: 2026-12-04
status: complete
---

# Phase 21 Plan 02: Special-register transfers Summary

Profile 6 now executes the six special-register transfer families, flag operations, and width-four memory forms with SR masking and post-success address updates.

## Performance

- **Duration:** 35 min
- **Started:** 2026-12-04T23:20:15Z
- **Completed:** 2026-12-04T23:55:34Z
- **Tasks:** 2
- **Files modified:** 4

## Accomplishments

- Added profile-6-only direct LDC/LDS/STC/STS forms for SR, GBR, VBR, MACH, MACL and PR, plus CLRT, SETT and CLRMAC.
- Added six post-increment loads and six pre-decrement stores through the bounded bus. SR is masked on loads and reads; the other special values retain all 32 bits.
- Added literal vectors for direct values, T-dependent branches, four-byte big-endian transfers, alignment refusals and range refusals. Fault cases compare the complete CPU snapshot and the applicable memory span.
- Kept the prior profile-4/profile-6 equivalence sample limited to previously shared instructions and added a profile-4 CLRT refusal check.

## Task Commits

1. **Task 1: Round-trip the six special registers and exercise T** - `bb9fa71` (`feat`)
2. **Task 2: Commit longword special-register loads and stores after the bus succeeds** - `d864d8a` (`refactor`)

## Verification

- `./scripts/check.sh --headless` passed after the vector corrections and again as the post-commit tracer feedback check. Each run selected and passed 41 tests with no skips. The result is non-canonical headless evidence.
- `./scripts/check.sh --headless --sanitize` passed 41 selected tests with no skips. The sanitizer result is also non-canonical headless evidence.
- Native, installed-consumer and original-game validators were not run; the configured headless route excludes them.
- The first build exposed a missing test-helper forward declaration. Early test runs also exposed a stale profile comparison and two vector oracle/input mistakes. These were corrected before the passing runs; their useful failure evidence was retained in task scratch until this summary was written.

### Wave-level verification

- `./scripts/check.sh --headless` passed after both task commits. Its non-canonical record is `build/headless/headless-evidence.json`; native and installed-route tests were not run.
- `./scripts/check.sh --headless --sanitize` passed after both task commits. Its non-canonical record is `build/headless-sanitize/headless-evidence.json`; native and installed-route tests were not run.
- Post-wave gates found no schema drift, skipped codebase drift because the project has no `STRUCTURE.md`, and found no UI files requiring a safety review.
- These wave-level checks are separate from the per-task results above.

## Decisions Made

- SR loads and STC SR reads use the existing `0x000003f3` writable mask. STC leaves the stored SR unchanged.
- The special-register memory forms use local snapshots and expose `Rn ± 4` only after `vs_core_read` or `vs_core_write` succeeds.
- The tests identify software-model zero values and do not claim hardware reset semantics.
- ISA-03 and ISA-05 remain pending until their full phase scope is complete.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Test compatibility] Updated the profile-6 baseline sample for newly admitted forms.**
- **Found during:** Task 1 verification
- **Issue:** The prior profile-4/profile-6 equivalence sample included CLRT, SETT and STS MACH,R0, which this plan intentionally enables only for profile 6.
- **Fix:** Removed those words from the shared-instruction sample and added an explicit profile-4 CLRT refusal assertion.
- **Files modified:** `tests/profile6_contract.c`
- **Commit:** `bb9fa71`

**2. [Rule 1 - Test oracle] Corrected SR transfer expectations and inputs.**
- **Found during:** Task 1 verification
- **Issue:** STC SR readback used a raw `0x3f3` expectation for a seeded `0xdeadbeef` SR, and the T=0 branch vectors loaded zero while expecting the other writable bits to remain set.
- **Fix:** Expect `0x2e3` for the masked STC read and load `0x3f2` in the T=0 branch vectors.
- **Files modified:** `tests/fixtures/sh2-noncontrol/vectors.h`
- **Commit:** `bb9fa71`

**3. [Rule 3 - Build] Added a forward declaration for the special-register test seeder.**
- **Found during:** Task 1 verification
- **Issue:** The runner used the helper before its static definition.
- **Fix:** Declared the helper before its first use.
- **Files modified:** `tests/sh2_noncontrol_contract.c`
- **Commit:** `bb9fa71`

### Sequencing Deviation

The shared `src/sh2.c` switch and vector table were edited together, so Task 1 commit `bb9fa71` contains the complete memory-form implementation and vectors alongside the direct forms. Task 2 then made the original base snapshot explicit in `src/sh2.c` and ran the required sanitizer check. The commit path lists were checked after each task commit.

## Known Stubs

None.

## Deferred Issues

- GSD state commands warn that the owner-modified `.planning/config.json` contains an unknown `preferences` key. The file was preserved unchanged; see `deferred-items.md`.

## Self-Check: PASSED

- Summary file exists at the planned phase path.
- Deferred-item record exists at the phase path.
- Both task commits (`bb9fa71`, `d864d8a`) are ancestors of current HEAD.
