---
phase: 14-installed-and-background-host-qualification
plan: "03"
subsystem: testing
tags: [installed-package, appkit, background, graphics, sanitizer, qualification]
requires:
  - phase: 14-01
    provides: Shared production view/timer and safe automation preparation
  - phase: 14-02
    provides: Compact installed public consumer and exact evidence validators
provides:
  - Actual Prohibited/windowless production bitmap and lifecycle acceptance
  - Current native and instrumented installed routes with sensitive controls
  - Measured qualification delta and explicit inherited/unobserved boundaries
affects: [v1.2-audit, qualification]
tech-stack:
  added: []
  patterns: [Actual policy postconditions, deterministic Apple archive indexing, bounded builder source closure]
key-files:
  created: [scripts/sh2_admission.py, .planning/phases/14-installed-and-background-host-qualification/14-03-SUMMARY.md]
  modified: [docs/qualification.md, .planning/phases/14-installed-and-background-host-qualification/14-VALIDATION.md, CMakeLists.txt, scripts/build_sh2_tracer.py, scripts/check.py, tests/tracer_record.py]
key-decisions:
  - Require actual Prohibited policy and independent production bitmap pixels; preserve windowless execution and all historical stops.
  - Preserve exact package identity and source limits through deterministic Apple indexing and complete bounded helper provenance.
  - Remove only the measured duplicate direct graphics positive; retain its stronger full-frame/control wrapper and distinct modes.
requirements-completed: [GQUAL-01, GQUAL-02, GQUAL-03, GQUAL-04]
actuals:
  tokens: 17300
  tasks: 3
  commits: 7
plan_head_before: 0704fce36f456c265136c19f938cf83f855156d0
plan_head_after: 9fad61d1f0fb89df8982e8e8461a4668b97342ce
coverage:
  - id: D1
    description: Actual production timer and bitmap render profile-4 play and profile-3 parity without own activation/windows
    requirement: GQUAL-03
    verification:
      - kind: automated_ui
        ref: build/background-preflight/appkit-evidence.json; current copied native/sanitizer appkit-evidence.json
        status: pass
    human_judgment: false
  - id: D2
    description: Relocated installed public diagnostic/game routes and sensitive package/process/result controls pass in both modes
    requirement: GQUAL-01
    verification:
      - kind: integration
        ref: build/native/installed-consumer.json; build/sanitize/installed-consumer.json
        status: pass
    human_judgment: false
  - id: D3
    description: Exact current canonical required sets, mutation controls, measured costs and evidence dispositions pass
    requirement: GQUAL-04
    verification:
      - kind: e2e
        ref: scripts/check.sh; scripts/check.sh --sanitize; persisted-record validate_evidence; qualification_evidence_contract.py --build-dir build/{native,sanitize}
        status: pass
    human_judgment: false
  - id: D4
    description: Actual wrong-result, malformed/limit/fault, package/copy/process and stale-record controls reject intended failures
    requirement: GQUAL-02
    verification:
      - kind: integration
        ref: installed_copy_contract; qualification_evidence_contract; installed graphics and AppKit negative controls in both canonical records
        status: pass
    human_judgment: false
duration: 37min
completed: 2026-11-11
status: complete
---

# Phase 14 Plan 03: Installed and background host acceptance Summary

**Actual windowless production pixels and relocated public graphics routes pass current native/sanitizer checks within unchanged limits.**

## Accomplishments

- The standalone smoke passes in 2.757407 seconds: twelve independent raw/state/production-bitmap observations, 111 timer callbacks, five captures, waiting/reset/fault/close and sensitive native/process controls. Actual policy stays Prohibited, inactive and windowless, with zero own unsafe events. Later host-unchanged repairs reuse that observation.
- The settled 31-test native/sanitizer pair passes in **22.550813/46.908439 seconds**, without failures or skips. Installed routes pass in **13.029269/20.597989 seconds**, preserving Debug/Release/NDEBUG/instrumentation, package isolation and exact source/artifact/tool/resource/schema/invocation closures. The 193054-byte payload and largest 49491-byte file fit unchanged caps.
- [Qualification](../../../docs/qualification.md#phase-14-installed-and-background-graphics-qualification) owns final report digests, nested costs/counts and observation limits. [Validation](14-VALIDATION.md) resolves all five edge and nine UI rows, retains exact failure history, and separates software capture from inherited input/layout evidence and unobserved physical behavior.

## Task Commits

| Task | Name | Commit |
|---|---|---|
| 1 | Observe the real background production timer and view | `a3fc7e0` |
| 2 | Accept actual installed/native and sanitizer routes | `1dc7812` |
| 3 | Retain qualification costs and evidence boundaries | `9fad61d` |

Root remediation between tasks is committed as `c21813a` (bounded builder provenance), `38fec00` (renewed preflight), `73874ca` (exact Apple archive identity) and `789ec1d` (measured duplicate-positive removal). Initial policy/capture corrections `7826be0`/`0704fce` precede the persisted task ledger and are documented in [preflight](14-BACKGROUND-PREFLIGHT.md).

## Deviations from Plan

- **[Rule 1 — Bug] Policy/capture acceptance:** diagnose actual setter return versus unavailable/already-Prohibited state; require the actual policy postcondition and tag the detached destination sRGB before production caching. No oracle/tolerance or safety relaxation. Root reviewed each affected source before bounded observation.
- **[Rule 3 — Blocking] Builder provenance:** split cohesive unchanged helpers so both files fit the original 65536-byte read limit; bind both source identities and dependencies across all six fixtures. [Repair evidence](14-PROVENANCE-FIX.md) preserves identical products and meaningful rejection/recovery controls.
- **[Rule 1 — Bug] Installed archive identity:** Apple-only deterministic indexing preserves exact build/installed bytes; strict validators stay unchanged. [Repair evidence](14-ARCHIVE-FIX.md).
- **Diagnosed generated-output cleanup:** archive exact obsolete waiting captures in each mode, then an unowned tracer-control directory/FIFO left by the prior timeout. Failed reports remain local; no source, ownership record or bound was changed by cleanup.
- **Verification command correction:** standalone validator CLI intentionally rejects a new parent, and the offline contract requires `--build-dir`. Revalidation used the same `validate_evidence` API as canonical checking with actual stored CTest owner/invocation; no ownership was forged. Both offline build-specific mutation selections pass.

Measured duplicate consolidation was explicitly permitted by the plan: the removed direct source positive cost 1.96/5.50 seconds; the stronger wrapper retains the same executable, independent 49-state/full-frame assertions and all controls. [Efficiency evidence](14-EFFICIENCY-FIX.md). No cache, concurrency, dependency, cap/deadline increase or historical allowance renewal occurred.

## Verification and Accounting

Both final canonical commands pass; subsequent read-only persisted-record validation confirms current source hashes, exact package/capture closures, original owner/invocation and documentation digests. Build-specific offline mutation controls and whitespace validation pass after documentation edits. No full runtime check was repeated for prose-only work. No known stubs, skipped final tests, deferred defects or new network/auth surface remain from this plan.

Duration covers the first recorded executor timestamp (06:25:16Z) through task completion (07:02Z), including root repair/handoff intervals; initial context loading was not measured. Actual tokens are realized ledger-to-task-HEAD diff characters divided by four, rounded up; seven commits are measured from the persisted ledger before summary bookkeeping. Eleven changed task/remediation files exclude this summary and state metadata.

## Next Action

The parent can perform Phase 14 independent reviews/goal verification and the authorized local milestone audit/closeout. No owner UAT or user action is needed. Physical input/scanout/console, other hosts, normal boot/audio, protected assets, rights/license/visibility, hosted CI, publication/release and a new milestone remain outside this acceptance and retain their existing stops.

## Self-Check: PASSED

All named created/output files exist; all seven ledger commits are ancestors of
HEAD. Current canonical/source/report assertions, both offline mutation selections
and whitespace validation pass. No generated untracked files remain.

## Post-review final evidence

The original task observations above are historical after the schema-3 review delta. The ready-status correction and shell assertions passed the bounded smoke in 2.619959 seconds. Following PNG validation repair, the final current native/sanitizer pair passed 25.302024/55.041404 seconds with 31 tests per mode/no failures or skips; installed 13.389492/23.323185 seconds. Current exact source/ownership/package/schema 3/PNG evidence was revalidated. Payload 194458/largest 49491 remains within original caps. Current authoritative digests and measured stages are in qualification.md#final-schema-3-acceptance. The original ledger and duration remain historical task accounting. Focused reviews and goal verification follow; no extra runtime check is needed for documentation-only edits.

## Final integration clarification and retained evidence

Integration review found no broken connection and all five flows complete. Its narrow SMPC comments now explicitly name profiles 3/4; removing comments leaves C tokens unchanged. Final native/sanitizer qualification rebinds the public header and current source at 37.726056/50.373188 seconds, all 31 tests/no failures/skips per mode; installed 15.532012/20.782804. The first rebuilt sanitizer attempt timed out without a recorded test failure; diagnosis and one same-source bounded retest are retained in qualification.md. Current exact source/package/ownership/schema 3/PNG validation passed. [Portable observations](../../milestones/v1.2-evidence/README.md) retain normalized records and exact project-only captures. Earlier numeric acceptance rows are historical observations; the final schema 3 qualification table is authoritative. No software change follows this clarification.
