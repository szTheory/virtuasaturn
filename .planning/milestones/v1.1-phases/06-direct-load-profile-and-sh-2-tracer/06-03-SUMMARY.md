---
phase: 06-direct-load-profile-and-sh-2-tracer
plan: "03"
subsystem: emulator-core
tags: [c17, sh-2, direct-load, headless-tracer, provenance]

requires:
  - phase: 06-02
    provides: Direct-load SH-2 subset, assembled fixture, literal results and final map
provides:
  - Bounded public headless process for the assembled direct-load tracer
  - Failure-sensitive tracer controls admitted to canonical native and sanitizer checks
  - Fixture provenance, direct-load API coverage map and scoped qualification record
affects: [direct-load-profile, sh-2-tracer, phase-09-evid-02]

actuals:
  tokens: 15483
  tasks: 3
  commits: 4
plan_head_before: 83c58df5e79ff092e02d075130d5856ad4921831
plan_head_after: b3b839f9e0087a2a67786c05696e2ba2388c44b5

tech-stack:
  added: []
  patterns: [bounded public process observation, literal semantic verdict, controlled artifact identities]

key-files:
  created:
    - tests/tracer_record.py
    - tests/fixtures/sh2-tracer/README.md
    - .planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-03-tdd-red-evidence.json
  modified:
    - src/headless.c
    - CMakeLists.txt
    - scripts/check.py
    - docs/api-contract.md
    - docs/qualification.md
    - tests/fixtures/sh2-tracer/manifest.json

key-decisions:
  - "Keep tracer execution in the existing public headless process; add no new exported C symbol."
  - "Require the independent 14-word vector, 94 synthetic dispatches, waiting stop and no fault for a passing record."
  - "Record owner-authorized local fixture use separately from undecided public license and redistribution rights."

patterns-established:
  - "A child exit is insufficient: validate bounded output, semantic fields, exit status and terminal state together."
  - "Keep source/manual expectations, local build identities, software observations and unknown hardware/rights claims distinct."

requirements-completed: [PROF-03, LOAD-01, CORE-05, CORE-06]
coverage:
  - id: D1
    description: The assembled tracer runs through the public direct-load API and produces the literal result vector and bounded stop.
    requirement: CORE-05
    verification:
      - kind: integration
        ref: "direct_load_assembled and headless_tracer_record in ./scripts/check.sh"
        status: pass
      - kind: integration
        ref: "direct_load_assembled and headless_tracer_record in ./scripts/check.sh --sanitize"
        status: pass
    human_judgment: false
  - id: D2
    description: Wrong results, guest faults, short budgets, invalid inputs and bounded process failures are classified as nonpassing.
    requirement: CORE-06
    verification:
      - kind: integration
        ref: "headless_tracer_record in native and ASan/UBSan canonical reports"
        status: pass
    human_judgment: false
  - id: D3
    description: The direct-load CLI, source/tool provenance and scoped software evidence are documented without claiming hardware or public rights.
    requirement: PROF-03
    verification:
      - kind: manual_procedural
        ref: "Source/listing/map review; tests/fixtures/sh2-tracer/README.md, manifest.json and docs/api-contract.md"
        status: pass
      - kind: integration
        ref: "Fresh native and ASan/UBSan canonical reports"
        status: pass
    human_judgment: false
  - id: D4
    description: The admitted fixture entry, image span, result range and reserved stack are linked and cross-checked against the direct-load policy.
    requirement: LOAD-01
    verification:
      - kind: manual_procedural
        ref: "Final linker map and assertions; tests/fixtures/sh2-tracer/README.md"
        status: pass
    human_judgment: false

# Metrics
duration: 42min
completed: 2026-11-10
status: complete
commits: 4
---

# Phase 6 Plan 03: Public Tracer and Qualification Summary

**The original SH-2 tracer now runs through a bounded public headless process with strict semantic and failure-sensitive evidence.**

## Performance

- **Duration:** 42 minutes
- **Started:** 2026-11-10T17:58:52Z
- **Completed:** 2026-11-10T18:41:03Z
- **Tasks:** 3
- **Files modified:** 9, including the committed TDD evidence record

## Accomplishments

- Added `--tracer` with bounded image reads, budget/chunk limits, strict JSON, literal 14-word checks, an exact 94-dispatch requirement and typed fault reporting.
- Added actual guest and process failure controls, valid recovery runs, and exact native/sanitizer test admission. Both canonical modes passed all 16 required tests with no skips.
- Recorded the original fixture's local-only provenance and unresolved public rights; updated the API contract and added a concise Phase 6 qualification delta.

## Task Commits

1. **Task 1 RED: failing public tracer oracle** — `a3cbfc4` (`test`)
2. **Task 1 GREEN: bounded assembled tracer mode** — `19d50a3` (`feat`)
3. **Task 2: sensitive tracer process controls** — `d4b1a44` (`test`)
4. **Task 3: provenance and qualification** — `b3b839f` (`docs`)

## Files Created/Modified

- `src/headless.c`, `CMakeLists.txt`, `scripts/check.py` — bounded public tracer mode and canonical test/evidence admission.
- `tests/tracer_record.py` — three fresh chunked executions, wrong-result and guest-fault controls, invalid inputs, process classifications and recovery checks.
- `docs/api-contract.md`, `docs/qualification.md` — CLI contract, one API declaration-to-test map and Phase 6 evidence delta.
- `tests/fixtures/sh2-tracer/manifest.json`, `tests/fixtures/sh2-tracer/README.md` — source/tool identity, recipe, source review and rights boundaries.
- `.planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-03-tdd-red-evidence.json` — pre-implementation failure record.

## Decisions Made

- Keep `--tracer` in the host process and call the existing public C API; Plan 06-03 adds no exported C symbol.
- A pass requires the independent literal vector, exact work count, waiting stop, no fault, valid output and consistent process exit.
- Local fixture work is authorized; the project license and public redistribution status remain undecided.

## TDD Evidence

- **RED:** `a3cbfc4` failed specifically because `--tracer` was not yet recognized; the record is in `06-03-tdd-red-evidence.json`.
- **GREEN:** `19d50a3` added the mode and public assembled execution; the focused tests and canonical suites pass.

## Observed Checks

- `./scripts/check.sh` — passed; 16 required tests, 9.113 seconds.
- `./scripts/check.sh --sanitize` — passed; 16 required tests, 15.733 seconds.
- `git diff --check` and fixture manifest JSON parsing — passed.
- The runner produced identical literal results at chunk sizes 1, 8 and 94. Wrong expectation, actual unknown opcode, short budget, invalid image/arguments and bounded process failures were nonpassing; valid recovery executions passed.

## Qualification Limits and Review Disposition

The final listing/map review confirms the 296-byte image at `0x06004000..0x06004128`, the result range, the reserved 64 KiB stack and the 94-attempt source path. Renesas manual-derived comparison and instruction expectations agree with the authored fixture. Native/sanitizer report identities are recorded in `docs/qualification.md`; detailed tool and fixture provenance remains in the manifest and README.

This is local software evidence for the named direct-load profile. It makes no Saturn hardware, clock/timing, normal boot, gameplay, broad compatibility or public redistribution claim. Independent implementation/security review and phase-level goal verification remain with the orchestrator and are not claimed complete here. No user setup or UAT is required for this plan.

## Deviations from Plan

None. The source and fixture oracles matched the corrected 06-02 CMP/GE behavior; no new deviation was required.

## Self-Check: PASSED

- Summary and created fixture/evidence files exist.
- All four task commits are ancestors of the current HEAD.
- Stub scan found no TODO, FIXME, placeholder or unfinished fixture UI/data path.
