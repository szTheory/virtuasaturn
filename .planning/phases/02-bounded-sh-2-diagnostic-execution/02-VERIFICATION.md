---
phase: 02-bounded-sh-2-diagnostic-execution
verified: 2026-11-10T04:03:16Z
status: passed
score: 7/7 must-haves verified
covered_files:
  - .planning/phases/02-bounded-sh-2-diagnostic-execution/02-01-PLAN.md
  - .planning/phases/02-bounded-sh-2-diagnostic-execution/02-01-SUMMARY.md
  - .planning/phases/02-bounded-sh-2-diagnostic-execution/02-02-PLAN.md
  - .planning/phases/02-bounded-sh-2-diagnostic-execution/02-02-SUMMARY.md
  - CMakeLists.txt
  - README.md
  - docs/api-contract.md
  - include/virtuasaturn/core.h
  - src/core.c
  - src/headless.c
  - tests/execution_contract.c
  - tests/execution_overflow.c
  - tests/fixtures/sh2-diagnostic/README.md
  - tests/fixtures/sh2-diagnostic/encode.py
  - tests/fixtures/sh2-diagnostic/manifest.json
  - tests/fixtures/sh2-diagnostic/program.s
  - tests/headless_record.py
  - tests/profile_contract.c
covered_digest: "v4:sha256:a70dfc8ad9060bea9ece14d15d5bb596b7c4bd23cd66536cbc8a87b7b41759c6"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 2: Bounded SH-2 Diagnostic Execution Verification

**Phase Goal:** As a core developer, I want to execute a narrow authored SH-2 diagnostic through the public machine boundary, so that I can distinguish semantic guest results from consumed guest time and raw outputs.
**Verified:** 2026-11-10T04:03:16Z  
**Status:** passed  
**Re-verification:** No

## User Flow Coverage

User story: execute a narrow authored diagnostic through the public boundary and distinguish results, time, and outputs.

| Step | Expected | Evidence | Status |
|---|---|---|---|
| Rebuild and identify the fixture | Reproducible source, bytes, tool recipe, rights status, and independent expectations | `tests/fixtures/sh2-diagnostic/{program.s,encode.py,manifest.json,README.md}`; canonical admission test | ✓ |
| Execute through the public machine boundary | Five guest stores match pinned values; unsupported opcodes fault | `src/headless.c`, `src/core.c`, `tests/execution_contract.c`, `tests/headless_record.py` | ✓ |
| Inspect time and output record | 19 consumed synthetic dispatch ticks, waiting stop, empty inputs, unavailable A/V | Fresh runner JSON and `headless_diagnostic_record` | ✓ |
| Reach the promised outcome | Semantic results are separate from time and raw-output availability | Runner JSON schema and harness validation | ✓ |

## Goal Achievement

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Contributor can rebuild and identify the admitted authored diagnostic, rights record, and independent expected results. | ✓ VERIFIED | Manifest pins source SHA-256, 38-byte image SHA-256, Python recipe/version, local-only rights status, reviewed opcode listing, and expected values. The harness independently pins source/manifest/image digests and expected words/results. |
| 2 | Caller observes finite exact time, typed stops, deterministic current ordering, and bounded failure paths. | ✓ VERIFIED | Public API caps each call at 4096 ticks and preflights total overflow; docs specify preflight → dispatch → tick charge → commit/fault → stop. Named execution and overflow tests pass. |
| 3 | Authored SH-2 subset produces semantic results and unsupported instructions fail explicitly. | ✓ VERIFIED | Core implements the documented MOV/ADD/MOV.L/NOP/SLEEP subset; independent literal guest stores match. Tests assert sticky unknown-opcode fault. Renesas manual supports encoding, sign extension, load/store, and wait semantics. |
| 4 | Fresh headless run emits machine-readable semantics, separate time, fixed input schedule, and truthful raw-output availability. | ✓ VERIFIED | Runner starts a new instance and uses public load/advance/read; observed JSON has five matching values, `input_schedule: []`, 19 consumed ticks, wait stop, and video/audio unavailable with no artifacts. |
| 5 | Refusals preserve machine/output state; guest faults preserve earlier commits and identify their cause. | ✓ VERIFIED | `tests/execution_contract.c` checks sentinel preservation, failed-load preservation, sticky typed faults, prior stores, and no partial faulting store. |
| 6 | Instances remain isolated; reset clears execution state. | ✓ VERIFIED | Public contract tests exercise independent stores, reset clearing memory/image/time/fault/wait state, and destroying one instance without affecting the other. |
| 7 | Wrong expected values and early budget exhaustion cannot report success. | ✓ VERIFIED | Harness negative controls require nonzero status and failed semantic result for wrong expectation and an 18-tick budget. |

**Score:** 7/7 truths verified (0 present, behavior-unverified)

## Required Artifacts

| Artifact | Status | Evidence |
|---|---|---|
| `include/virtuasaturn/core.h` | ✓ VERIFIED | Public copied load/read and typed finite-advance declarations and named limits. |
| `src/core.c` | ✓ VERIFIED | Private per-instance RAM/registers, big-endian dispatch, bounds, typed sticky stops/faults, reset and isolation. |
| `tests/execution_contract.c`, `tests/execution_overflow.c` | ✓ VERIFIED | Public behavior and private counter-boundary regressions are substantive and registered in CTest. |
| `tests/fixtures/sh2-diagnostic/program.s`, `encode.py`, `manifest.json` | ✓ VERIFIED | Original source encodes to the pinned 38-byte image and carries provenance and independent expectations. |
| `src/headless.c`, `tests/headless_record.py` | ✓ VERIFIED | Fresh runner calls public API; harness checks complete record, identities, false-success controls, and bounded host reads. |

## Key Link Verification

| From | To | Status | Evidence |
|---|---|---|---|
| `tests/execution_contract.c` | Public header/API | WIRED | Includes `virtuasaturn/core.h`; public load/advance/read/reset calls are exercised. |
| `src/core.c` | Guest memory | WIRED | Private memory range checks guard big-endian fetch/load/store operations. |
| `tests/fixtures/sh2-diagnostic/encode.py` | `program.s` | WIRED | Encoder defaults to its sibling `program.s`, reads it with a bound, and emits checked big-endian words. |
| `src/headless.c` | Public load/advance/read API | WIRED | Fresh instance loads copied image, advances finite chunks, then reads five guest result words. |
| `tests/headless_record.py` | `manifest.json` | WIRED | Reads and hashes manifest; validates its layout and reviewed words against independent literals. |

The generic key-link query reported four “target not referenced” false negatives because several targets are conceptual rather than literal source paths; direct imports and call sites above verify those links.

## Data-Flow Trace

| Artifact | Data | Source → result | Status |
|---|---|---|---|
| Headless runner | Guest words | Bounded host image read → copied public load → private interpreter stores → public memory reads → JSON observations | ✓ FLOWING |
| Evidence harness | Expected values and identities | Independent literals + manifest/source/image hashes → comparison with runner JSON | ✓ FLOWING |

## Behavioral Spot-Checks

| Command | Result | Status |
|---|---|---|
| `./scripts/check.sh` | Native CMake/CTest, 7/7 passed | ✓ PASS |
| `./scripts/check.sh --sanitize` | ASan/UBSan CMake/CTest, 7/7 passed | ✓ PASS |
| `ctest --test-dir build/native -R '^execution_contract$' --output-on-failure` | Named public behavior test passed | ✓ PASS |
| `ctest --test-dir build/native -R '^execution_overflow$' --output-on-failure` | Named overflow test passed | ✓ PASS |
| `ctest --test-dir build/native -R '^headless_diagnostic_record$' --output-on-failure` | Named fixture/runner/negative-control test passed | ✓ PASS |
| `build/native/virtuasaturn-headless --diagnostic build/native/fixtures/sh2-diagnostic/program.bin` | JSON reported five expected values, 19 consumed / 24 requested-by-core ticks, waiting stop, and unavailable video/audio | ✓ PASS |

## Requirements Coverage

| Requirement | Status | Evidence |
|---|---|---|
| EVID-01 | ✓ SATISFIED | Pinned source and output identities, recipe/toolchain, local rights status, and independent manual-derived expectations. |
| CORE-02 | ✓ SATISFIED | Exact tick accounting, typed stops, deterministic current dispatch order, request bounds, overflow and refusal tests. |
| CORE-03 | ✓ SATISFIED | Real guest execution for the declared subset, semantic stores, and explicit unsupported-opcode failure. |
| RUN-01 | ✓ SATISFIED | Fresh public runner and machine-readable semantic/time/output record. |

No Phase 2 requirements are orphaned. No external service/API or UI is part of this headless core slice.

## Test Quality and Anti-Patterns

The linked tests are active, make value/behavior assertions, and use independently pinned expectations; no circular expected-value generation was found. The POSIX closed-stdout control ran on this host. No unreferenced `TBD`/`FIXME`/`XXX`, placeholder, empty implementation, or console-only implementation was found. Empty list matches are encoder accumulation and the intentionally empty phase input schedule, not stubs. No phase-declared or conventional probe scripts were found.

Phase security register is authored at ASVS L1 with all listed mitigations present; the fresh sanitizer run passed. The independent combined code review reports the five runner findings fixed and no open findings.

## Qualification Limits and Future Trigger

This verifies the authored direct-diagnostic model only. Synthetic ticks are not SH-2/Saturn cycles. There is no retail IPL, firmware/disc boot, interrupt source, CPU/SCU interaction, media, peripheral, or raw A/V implementation; no hardware accuracy, playability, license, or public redistribution claim follows.

The Renesas manual’s SLEEP operation pseudocode decrements PC by two before waiting for an exception. This phase instead advances the private PC by two and returns a sticky waiting stop. PC is not exposed and there is no interrupt/resume path in this profile, so the difference does not change the verified public Phase 2 result. **Before adding interrupt wake/resume behavior in Phase 3, reconcile and source-verify the PC/wake semantics and add a behavioral test.** [Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696), §6.1.61.

## Human Verification Required

None. The observable contributor flow is covered by the native/sanitizer and named boundary tests; hardware, protected content, and external-service tests are outside this phase and make no claims here.

## Gaps Summary

No blocking gaps found. The phase goal and all four mapped requirements are achieved in the current codebase.

---

_Verified: 2026-11-10T04:03:16Z_  
_Verifier: the agent (gsd-verifier)_
