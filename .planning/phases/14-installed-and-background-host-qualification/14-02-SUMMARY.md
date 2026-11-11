---
phase: 14-installed-and-background-host-qualification
plan: "02"
subsystem: testing
tags: [installed-package, public-api, graphics, evidence, background]
requires:
  - phase: 14-01
    provides: Compiled background production host and compact native smoke
provides:
  - Independent compact public diagnostic/game consumer with real wrong-result controls
  - Bounded copied route and current-schema evidence validators prepared for runtime qualification
  - Exact canonical test identities and nested stage measurements
affects: [14-03, qualification]
tech-stack:
  added: []
  patterns: [public-only literal oracles, no-follow inventory, offline validator mutation controls]
key-files:
  created: [tests/installed/graphics_consumer.c, tests/qualification_evidence_contract.py]
  modified: [tests/installed/CMakeLists.txt, tests/installed_consumer.py, tests/installed_copy_contract.py, scripts/check.py, CMakeLists.txt]
key-decisions:
  - Diagnostic manifest and build admissions are checked and hash-bound by the parent harness; the unused diagnostic manifest is excluded from the copied runtime payload.
  - Installed route schema 2 requires the compact background runner and exact current resources; synthetic validator inputs establish rejection behavior only.
requirements-completed: []
actuals:
  tokens: 21727
  tasks: 2
  commits: 2
plan_head_before: 7a0701dc6fd3cde2be8e86014145915fbc174fe5
plan_head_after: 695119c85dced4bb1f73928c5fb3286988d5fa2f
coverage:
  - id: D1
    description: Compact public diagnostic/game seam and actual wrong-result controls pass headlessly
    verification:
      - kind: integration
        ref: installed_graphics_public; read-only --inventory-only
        status: pass
    human_judgment: false
  - id: D2
    description: Offline evidence controls reject stale or invalid identities and results; complete native targets compile
    verification:
      - kind: unit
        ref: qualification_evidence_contract; installed_copy_contract.py without installed evidence
        status: pass
      - kind: other
        ref: cmake --build build/background-preflight
        status: pass
    human_judgment: false
duration: 18min
completed: 2026-11-11
status: complete
---

# Phase 14 Plan 02: Installed qualification preparation Summary

**Independent public diagnostic/game observations and bounded copied/background evidence integration are ready for the runtime safety gate. Installed and native acceptance remain unobserved.**

## Accomplishments

- The compact public-header consumer checks the diagnostic marker, completed VDP1 work, raw overlap and composed border pixels; game initial/movement/collection/win/replay semantics and literal geometry; complete 143360-byte frames and publication identities across fixed partitions; NOT_READY, reset and refused operations. Real wrong diagnostic marker/pixel, game semantic/pixel and withheld-input children fail at their intended predicates. Their literal oracles are attributed to the current source assertion owners.
- One copied Release/NDEBUG project now includes the graphics consumer and compact background smoke in place of the old focus-only integration source. Existing package disappearance/recovery, hostile-copy, process/cleanup, privacy, installed-only include/link and sanitizer probes remain. New targets/resources join exact compile, artifact and removal controls. No install or relocated build was performed here.
- Installed schema 2 binds source, generated image, manifest/admission/tool measurements, public header/archive/package metadata, executable/compile-source closure, owner/run/invocation/mode, graphics controls and capture bytes. Native validation requires `appkit-background` schema 2, twelve observations, zero unsafe counters and the five current PNGs. Old focus-schema evidence is refused. The canonical required set matches the generated native CTest set exactly.
- Nested measurements distinguish root configure/build/CTest/validation, install/relocation/external build, individual diagnostic/game time, legacy/native wrapper stages and setup/probe counts. Nested durations are explicitly excluded from additive top-level wall-time interpretation. All existing caps and deadlines remain unchanged.

## Task Commits

| Task | Name | Commit |
| --- | --- | --- |
| 1 | Add compact public graphics qualification route | `18ad19c` |
| 2 | Reject stale qualification evidence and measure nested costs | `695119c` |

## Verification

The inspected fixture-free AppKit-OFF selection of sixteen source/public/validator tests passed in 6.11 seconds. After subsequent timing/validator changes, the focused `qualification_evidence_contract` and `installed_graphics_public` selection passed in 0.97 seconds. Direct hostile-copy admission tests passed; both headless and complete AppKit-ON target sets compiled. Python syntax, exact canonical/generated test-set equality and whitespace checks passed. The retired native executable compiled but was never launched.

Current inventory before mutation was 170038 bytes. The initial proposal measured 199127 bytes and was correctly rejected. Omitting the unused copied diagnostic manifest while retaining parent admission/hash binding brought the final measured payload to **191622 bytes**, maximum file **49491 bytes**, within unchanged 196608 aggregate/65536 per-file limits. The reader-only inventory path is checked with child collection forbidden. The generated local inventory is `build/graphics-headless/installed-inventory.json`.

Two intermediate offline mutation runs were preempted by `copy_changed`, before their intended rejection predicate. One hundred reader-only inventory traversals showed stable signatures, traced retests did not reproduce a changed read, and final controls passed. The cause was not established. The protected reader was not weakened or retried internally; the offline test now prints only a changed file's basename for diagnosis if this recurs. This is a fail-closed test reliability observation, not native/installed success evidence.

## Decisions and Evidence Limits

The diagnostic manifest and complete build-admission records remain parent-side inputs; their digests, source/linker identities, measured tools and admitted images are bound in the installed report. Only manifests consumed by copied wrappers join runtime copying. No copied assembly/tool inputs, new dependency or rights grant was introduced.

Offline records are controlled validator inputs in temporary directories. They launch no children and cannot populate the canonical installed/native evidence files. The actual source public consumer uses real generated images and runs its real negative children through the bounded collector.

No app, native test, installed fixture or full canonical command ran. Therefore no installed runtime budget, detached production capture, sanitizer canonical result or GQUAL requirement is claimed. Parent current-source/invocation review and the bounded background smoke remain prerequisites in [14-03](14-03-PLAN.md). Distinct fault-retained rendering versus actual timer guest fault remains as documented in [14-01](14-01-SUMMARY.md).

## Deviations from Plan

None. The rejected initial inventory was resolved by excluding a runtime-unused resource while preserving parent provenance/admission checks, as the plan's compact-closure policy permits. Timing fields added to the compact consumer in Task 2 implement its requested per-diagnostic/game measurements.

## Next Action

Parent reviews current source and exact native/canonical invocations, then executes 14-03 within its existing limits. Keep native/installed execution stopped until that review. Requirements-completed remains empty and Phase 14 remains in progress. No user action is needed.

## Self-Check: PASSED

Both created files exist, both task commits are ancestors of HEAD, the final focused checks pass, and whitespace validation passes. Actual token cost is realized task-diff characters divided by four, rounded up; the two task commits are measured from the persisted plan ledger before metadata bookkeeping. Duration covers the first recorded implementation timestamp (06:01:45Z) through the final task commit (06:19:18Z), rounded up; initial context-loading and metadata bookkeeping time were not measured.
