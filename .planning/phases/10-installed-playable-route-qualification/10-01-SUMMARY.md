---
phase: 10-installed-playable-route-qualification
plan: "01"
subsystem: testing
tags: [cmake, c17, appkit, installed-consumer, asan, ubsan]
requires:
  - phase: 09-original-game-and-appkit-play
    provides: Original guest, public predicates and production AppKit route
provides:
  - Bounded copied Release public/native route against one relocated package
  - Fresh fixture-owned observations and real admission/package/evidence controls
  - Frozen native/sanitizer pair and additive 24-requirement qualification map
affects: [milestone-audit, qualification, installed-consumer]
tech-stack:
  added: []
  patterns: [no-follow descriptor admission, single CTest observation owner, current-run digest validation]
key-files:
  created: [tests/installed_copy_contract.py]
  modified: [tests/installed_consumer.py, tests/installed/CMakeLists.txt, CMakeLists.txt, scripts/check.py, tests/appkit_host_integration.m, docs/qualification.md]
key-decisions:
  - Keep copied Release consumers and Debug core configurations distinct; inspect compilation, linking and installed archive instrumentation.
  - Reuse one installed fixture observation per invocation; named tests validate fresh identities.
requirements-completed: [CORE-07, PKG-03, PKG-04, RUN-05, RUN-06, QUAL-03, QUAL-04]
requirements-pending: []
actuals:
  tokens: 18827
  tasks: 3
  commits: 9
plan_head_before: 353122d137b0f4bf74095562424127d63aa86302
plan_head_after: 61ce1625d58535068f3ae803d9f3055204fbf765
duration: 35min
completed: 2026-11-10
status: complete
coverage:
  - id: D1
    description: Copied relocated public/native Release route and inspected instrumentation
    requirement: PKG-03
    verification:
      - kind: e2e
        ref: ./scripts/check.sh and ./scripts/check.sh --sanitize
        status: pass
    human_judgment: false
  - id: D2
    description: Real hostile-input/package/evidence controls and single fixture ownership
    requirement: RUN-06
    verification:
      - kind: integration
        ref: installed_copy_contract and installed_consumer
        status: pass
    human_judgment: false
---

# Phase 10 Plan 01: Installed Playable-route Qualification Summary

Copied public/game and production AppKit consumers run in Release against one relocated public package, with bounded input admission and fresh failure-sensitive evidence.

## Task Commits

| Task | Name | Commit | Verification |
| ---- | ---- | ------ | ------------ |
| 1 | Copied relocated public/native route | e97d8a5 (RED), 95ac52b (GREEN) | Actual copied route passed in 13.46 seconds |
| 2 | Failure coverage and single observation owner | c62d3db (RED), 41c420e (GREEN); repair 2875e96 | Approved repaired focused selection passed 4/4; final pair passed |
| 3 | Frozen observations and qualification delta | 61ce162 | All 24 unique rows, local links and frozen digests checked |

Both actual unittest RED records received `RED_EVIDENCE_OK`: missing copied observations, then a real destination-symlink escape. GREEN adds the copied route and no-follow admission/publication. No separate refactor was needed. Actuals use chars/4 of seven realized source/qualification diffs; measured commits include intervening repair/handoff commits. Duration is elapsed from the first recorded RED commit, including stops; initial setup time was not retained.

## Final Observations

Final unchanged source ran once per mode with authorized GUI access. Native passed in **28.630309 seconds**, sanitizer in **38.707046 seconds**; all 21 required tests ran without failure or skip. Installed setup took 16.589877/25.159117 seconds, public wrappers 1.438715/4.623634 and native wrappers 5.525273/8.744088. Existing limits remain unchanged. The 13-input payload is 164046 bytes under the 65536/196608 caps.

Canonical native/sanitizer digests are `85694a62431a586a3774f94dbec57419d21de3b166b7d501ee8d9066c9816c04` and `e4a8d9d9a6971042ca76d01ac155b9208cc63d89e972a96352882adb2b3a38a5`. Files remain at `build/{native,sanitize}/check-evidence.json`; the authoritative [qualification delta](../../../docs/qualification.md#installed-playable-route--phase-10-qualification-delta) freezes ancillary report/capture identities. Both modes agree on current source identities; referenced artifact/report/capture bytes were reconciled after the final pair. Prose/reviews need no common-log regeneration.

## Deviations from Plan

- **[Rule 1 - Bug] Integration synchronization:** copied Release observations exposed focus/delivery preconditions. Integration-only real activation/key-state observation and stable receipts through NSApplication/superclass dispatch were repaired without changing product/core/game or original assertions. Exhausted attempts, one excess executor auto-fix and explicit owner renewals remain in [10-NODE-REPAIR.md](10-NODE-REPAIR.md). The final renewed diagnostic passed; two approved runs were unused and the cycle closed. The original sampled-button failure runtime cause remains unproven.
- Numeric native JSON truth validation and failed-record retention were corrected in Task 2. Planned hostile-file/publication guards and actual package/input controls are implemented. No stubs or additional unmodeled threat surface were found.

## Parent Handoff

Implementation tasks are complete. **QUAL-04 acceptance remains pending** genuine current independent implementation/security/API-coverage/UI/goal dispositions and scoped earlier-goal refresh against this identical pair. Parent owns review, phase acceptance and local milestone audit/closeout. Earlier semantic reviews remain historical evidence. No user action or owner UAT is needed; rights, hardware, license, publication and release stops remain unchanged.

## Self-Check: PASSED

Created source, qualification and final report files exist; every task/repair commit above is an ancestor of HEAD. Required checks passed with current source/artifact identities. Parent review and qualification acceptance remain explicitly pending.

## Parent closeout disposition

The earlier handoff above records implementation-time status. Parent independent code/security/coverage/API/UI review is complete; the metadata finding is fixed and independently rechecked. All five current goal reports and cross-phase integration pass. QUAL-04 is accepted against the final post-fix 21.639879/33.792124-second pair. This adds no runtime observation or rights/publication claim.
