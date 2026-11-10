---
phase: "03"
slug: shared-machine-interaction-evidence
status: validated
nyquist_compliant: true
wave_0_complete: true
created: 2026-11-09
---
# Phase3 Validation Strategy

Existing strict C17/CMake/CTest plus Python stdlib. Canonical `./scripts/check.sh`, sanitizer `./scripts/check.sh --sanitize`; GSD regression command is explicitly configured to canonical path. Fixed timeouts, no watch modes. All commands run from the repository root. This map is checked against retained tests and fresh post-review native, ASan/UBSan and optimized-host runs. All Phase3 requirements have green observable coverage; the installed no-gap route requires no test-generation agent.

| Task | Wave | Requirements | Retained automated check | Command | Threat ref | Status |
|---|---|---|---|---|---|---|
| 03-01-1 | 1 | CORE-04, INPUT-01 | `shared_machine_contract`: literal original guest path through shared load/input/SCU/advance/read; five guest stores, 20 timestamps, 27 attempted instructions, one actual transfer | `./scripts/check.sh` | T-03-01/02/03/04 | green |
| 03-01-2 | 1 | CORE-04, INPUT-01 | `shared_machine_contract`: independent A+4/word-sign cases, source-time/input mutation controls, uneven partitions, limits/refusals, reset/isolation; `execution_overflow`: both-profile private counter boundaries | `./scripts/check.sh && ./scripts/check.sh --sanitize` | T-03-01/02/03/04 | green |
| 03-01-3 | 1 | CORE-04, INPUT-01 | `profile_contract`, `output_capabilities`: separately named shared profile, profile-local refusals and truthful unavailable A/V | `./scripts/check.sh` | T-03-04 | green |
| 03-02-1 | 2 | RUN-03, RUN-04 | `headless_interaction_record`: real --interaction runner success and wrong-expectation classification, bounded capture, preserved legacy modes | `./scripts/check.sh` | T-03-06/07/08 | green |
| 03-02-2 | 2 | RUN-02, RUN-04 | `headless_interaction_record`: two fixture rebuilds, independently pinned listing/digests/results, three fresh runner records and complete provenance/time/output schema; optimized host validation | `./scripts/check.sh && python3 -O tests/interaction_record.py --runner build/native/virtuasaturn-headless --fixture build/native/fixtures/shared-interaction/program.bin` | T-03-07/09/10 | green |
| 03-02-3 | 2 | RUN-03 | `headless_interaction_record`: real wrong expectation, missing/malformed output, deadline cleanup/partial capture, actual invalid guest, abnormal termination, launch/validator failure, over-limit simultaneous streams, required skip/absence INCOMPLETE controls | `./scripts/check.sh && ./scripts/check.sh --sanitize` | T-03-06/07/08/09 | green |
| Both plans | 1–2 | all | Entire preexisting lifecycle/profile/execution/overflow/headless-diagnostic suite remains registered and passes in both build trees | `./scripts/check.sh && ./scripts/check.sh --sanitize` | T-03-01-SC/T-03-02-SC; all above | green |

First executable task in each plan creates and registers its own meaningful failing contract test before implementation; no separate empty scaffold plan. `shared_machine_contract` has a 10-second CTest timeout, `headless_interaction_record` 45 seconds with short internal control deadlines. Keep native or sanitizer canonical invocations under 60 seconds; investigate attributable failures rather than extending budgets automatically. Missing future test files are expected at planning time and are created by their owning tasks.

Dependency/ownership map: 03-01 consumes the existing Phase 2 core/header/contract tests and creates the shared source API and public causal proof. 03-02 depends on 03-01's tested API and exact listing, creates the runner/fixture/host record proof, and owns later changes to the shared CMake test-registration file. Shared file ownership forces sequential waves; there are no same-wave file overlaps.

No human UAT is needed for observable behaviors. Primary-manual and original-fixture semantic review remains review, not hardware truth. Source-backed PC-relative A+4 and word sign extension require independent literal cases, never expected values derived from production code. Admission/read/budget/refusal bounds preserve all state and outputs before mutation. Three matching processes establish repeatability only. Unavailable A/V, physical hardware, actual SCU MMIO, SMPC, interrupt resume, retail boot and other hosts stay unqualified. No package installs are planned.

## Post-review coverage disposition

Five independent review findings were fixed and independently re-reviewed clean before this audit. Retained controls cover source-output aliases, preloaded expected memory with actual guest fault, whole-string privacy and omitted raw excerpts, and late host failure retaining prior real observations. Fresh optimized report is PASS with three runs, fifteen required controls, eight real child privacy cases and a nonzero late-failure child retaining three runs plus one control. Current report is bounded to 69,077 bytes. Native warm full check:3.71s; sanitizer:6.57s, not guest speed measurements. All prior lifecycle/execution/headless tests remain green. No observable requirement is missing or delegated to human UAT; hardware/retail evidence remains unavailable.

## Validation Audit 2026-11-10

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
