---
phase: 02-bounded-sh-2-diagnostic-execution
plan: "02"
subsystem: cpu-core
tags: [C17, SH-2, CMake, CTest, Python-stdlib, headless]

requires:
  - phase: 02-bounded-sh-2-diagnostic-execution
    provides: [bounded public load/advance/read API]
provides:
  - Reproducible authored SH-2 diagnostic and pinned independent expectations
  - Public-API headless runner with bounded execution and machine-readable evidence
  - Native and sanitizer CTest admission checks
affects: [Phase 3 scheduler and input evidence]

actuals:
  tokens: 12076
  tasks: 2
  commits: 3
commits: 3
plan_head_before: 49d814a096e9e1dea0f52b2707d08b403d913359
plan_head_after: e1d98778cbb7293050f059af16462bf7b5d5f7be

tech-stack:
  added: []
  patterns:
    - Python standard-library host tooling enriches libc-only execution records with fixture hashes
    - Guest semantics pass only with independently expected memory values and a waiting stop

key-files:
  created:
    - tests/fixtures/sh2-diagnostic/program.s
    - tests/fixtures/sh2-diagnostic/encode.py
    - tests/fixtures/sh2-diagnostic/manifest.json
    - tests/fixtures/sh2-diagnostic/README.md
    - tests/headless_record.py
  modified:
    - src/headless.c
    - CMakeLists.txt
    - README.md

key-decisions:
  - "Use 8-tick chunks and a 128-tick total ceiling; these synthetic dispatch ticks do not claim Saturn timing."
  - "Keep C runtime dependency-free beyond libc; Python handles fixture generation and SHA-256 evidence."
  - "Keep project license, publication, and public redistribution rights undecided."

requirements-completed: [EVID-01, RUN-01]

coverage:
  - id: D1
    description: Original fixture bytes and expectations are reproducibly admitted.
    requirement: EVID-01
    verification:
      - kind: integration
        ref: headless_diagnostic_record#test_fixture_source_encoder_and_manifest_are_admitted
        status: pass
    human_judgment: false
  - id: D2
    description: Public headless execution reports expected guest results, synthetic time, and unavailable A/V separately.
    requirement: RUN-01
    verification:
      - kind: integration
        ref: headless_diagnostic_record#test_public_runner_emits_complete_record_and_rejects_false_success
        status: pass
    human_judgment: false
  - id: D3
    description: Wrong expectations and a budget ending before SLEEP fail without reporting success.
    requirement: CORE-02
    verification:
      - kind: integration
        ref: headless_diagnostic_record#incorrect expectation and short-budget controls
        status: pass
    human_judgment: false

duration: 28min
completed: 2026-11-09
status: complete
---

# Phase 2 Plan 2: Reproducible Direct-Diagnostic Evidence Summary

**An original 38-byte SH-2 fixture now runs through the public API and emits independently checked guest results, synthetic ticks, build identity, and unavailable A/V.**

## Verification

- ./scripts/check.sh — passed 7/7 CTests.
- ./scripts/check.sh --sanitize — passed 7/7 CTests.
- git diff --check — passed.
- Reviewed instruction words and arithmetic against the [Renesas SH-1/SH-2/SH-DSP Software Manual](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696), §§ 3.2, 6.1.2, 6.1.33–6.1.34, 6.1.44, and 6.1.61. This is source review, not hardware qualification.

## Task Commits

1. **Task 1: Run the reproducible authored fixture through the public headless caller** — 9609a40 (RED tests/fixture), 1501ca7 (runner).
2. **Task 2: Retain admission checks in the canonical build and document reproduction** — e1d9877.

## Deviations

No implementation deviations. Native execution consumed 19 synthetic dispatch ticks and stopped waiting for an interrupt. The wrong-expectation and 18-tick controls both returned failure. Video/audio remain unavailable; hardware timing, boot, media, and publication rights remain unqualified or undecided. The raw executable record marks fixture SHA-256 as host-supplied; the Python harness emits the complete record with source, image, and manifest digests.

## Review Follow-up

Independent review identified five runner/tooling issues requiring fixes and retest: stdout write failures are not reflected in the exit status; numeric input needs pre-cast range validation; Python file reads need explicit bounds; a default CMake build can have an empty configuration field; and Python assertions can be disabled with optimization. All five are now fixed in committed follow-up and independently re-reviewed clean; see `02-REVIEW-FIX.md` and `02-REVIEW.md`. Fresh native, ASan/UBSan and optimized-host-harness checks pass. The no-build-type CMake path also passed. No review finding remains open.

## User Setup Required

None.

## Self-Check: PASSED

All eight planned source, fixture, harness, build, and documentation files exist. Task commits 9609a40, 1501ca7, and e1d9877 are ancestors of plan_head_after. The five subsequent review repairs are committed and clean on bounded independent re-review. This plan is complete; phase-goal verification remains the next gate.
