---
phase: "04"
slug: bounded-media-and-refusal-safe-lifecycle
status: validated
nyquist_compliant: true
wave_0_complete: true
created: 2026-11-10
---
# Phase4 Validation Strategy

C17/CMake/CTest and existing sanitizer mode. Canonical `./scripts/check.sh`, `./scripts/check.sh --sanitize`; same configured GSD regression command. All commands run from the checkout root. No new framework/dependency, watch mode or manual UAT.

| Task | Requirements | Retained test files / CTest names | Observable behavior | Automated command | Status |
|---|---|---|---|---|---|
| 04-01 Task1 tracer | MEDIA-01 | `tests/media_contract.c` / `media_contract` | copied descriptor/ticket/owned response/read bytes, caller mutation independence, instance isolation, nonconsuming reads/atomic overwrite, no guest time | `./scripts/check.sh` | green |
| 04-01 Task2 expansion | MEDIA-02, MEDIA-03 | `tests/media_contract.c` / `media_contract`; `tests/execution_overflow.c` / `execution_overflow` | full layout/range arithmetic, missing/unsupported/wrong/stale/duplicate/short data, output guards, active-input/SCU peer continuation; reset/load/eject/replace and counter exhaustion | `./scripts/check.sh && ./scripts/check.sh --sanitize` | green |
| 04-01 Task3 persistence | SAVE-01 | `tests/persistence_contract.c` / `persistence_contract` | distinct real backup import/export and snapshot capture/restore, pointer precedence, all caller bytes/sizes/state unchanged, public matched-peer continuation | `./scripts/check.sh && ./scripts/check.sh --sanitize` | green |
| Every task / final regression | all | existing lifecycle/profile/output/execution/shared native CTests and headless diagnostic/interaction evidence CTests | all Phase1–3 semantics, bounded classifier, privacy and partial-report cases retained | `./scripts/check.sh`; final `./scripts/check.sh --sanitize` | green |

## Scaffold and feedback contract

Task1 creates/registers `tests/media_contract.c` before implementing its native path; Task3 creates/registers `tests/persistence_contract.c` before its functions. Both link the library through the public header and use10second CTest timeouts. `tests/execution_overflow.c` already supplies the private include-core seam and is extended only for counters unreachable through bounded public work. No test-only public setter is introduced. These are the exact scaffold actions; no unassigned Wave0 work remains. `wave_0_complete` is true because both public test executables are registered and execute green after genuine behavioral RED/GREEN evidence.

Each behavior-adding slice captures a real failing runtime assertion before GREEN; absent declarations/link failures do not establish behavioral RED. Run the task's canonical command after GREEN. Native feedback was seconds in Phase3; retain finite timeouts and do not infer rights or hardware accuracy from passing tests. Final review checks the exact test registry still includes earlier runner/privacy/late-failure cases.

Original sector recipe lives in `tests/media_contract.c`; source/rights/recipe and independent literal expectations are recorded in `docs/api-contract.md`. Manual semantic review stays explicit; it does not qualify physical media, protected rights or durable storage. Execution statuses change only after fresh evidence. No human UAT is needed for observable native paths. Installed/relocated consumer proof belongs to Phase5.

## Validation Audit Evidence

Fresh post-review orchestrator native and ASan/UBSan canonical checks pass all retained tests, including the earlier interaction/privacy/partial-evidence harness. Public media/persistence tests use copied arbitrary original bytes, output sentinels and active matched-peer continuation. The existing private overflow seam covers otherwise unreachable counter issuance/exhaustion, including failed replacement at generation exhaustion with both pending/ready work; it is not mislabeled public-path evidence. All four requirement behaviors have green retained coverage; installed no-gap route applies without a generator agent. No human UAT is essential. Warm native/sanitizer checks took5.45/7.92seconds, not guest performance evidence.

## Validation Audit 2026-11-10

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
