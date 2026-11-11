---
phase: "10"
slug: "installed-playable-route-qualification"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-10"
---

# Phase 10 — Validation Strategy

Plan: [10-01-PLAN.md](10-01-PLAN.md), one sequential three-task wave. The
[frozen source map](10-PATTERNS.md) reconciles the 12-entry 155,839-byte payload;
the retained 308-byte VDP2 input brings admission to 156,147 bytes. Admission
limits are 65,536 bytes per file and 196,608 aggregate. No new dependency or
visual design is introduced.

Use existing CTest/Python/native integration, one installed Release relocation,
and `./scripts/check.sh` / `./scripts/check.sh --sanitize`, each with the unchanged
58-second shared deadline. Preserve installed 40-second/CTest 45-second bounds
and existing native wrapper/integration limits. The new focused admission test
is created red before its guards in Task 2; existing runners already provide
the other test infrastructure. Wave 0 completion remains false until that test
is implemented. This is planned coverage, not passed execution evidence.

| Requirement | Required independent observation |
|---|---|
| CORE-07 | Prior direct/shared/media/persistence/public/installed checks retain meaning |
| PKG-03/04 | Real relocated copied native/public consumers, actual imported inputs, package removal/restoration failures |
| RUN-05/06 | Profile/content/event/time/semantic/raw/capture record and real failure-sensitive process/input/frame/cleanup controls |
| QUAL-03 | Current canonical native/sanitizer, no required skip, measured critical path without duplicate builds |
| QUAL-04 | Complete profile-scoped requirement map and independent review dispositions with explicit evidence/rights/hardware limits |

| Task | Automated observation | RED / negative direction | Acceptance |
|---|---|---|---|
| 1 | Configure/build existing native tree, then `ctest --test-dir build/native -R '^installed_consumer$' --output-on-failure` | Assert installed original/native records absent at current baseline; add real copied production/game paths | Public-only copied Release consumers, actual guest/raw/native capture and inspected compiler/link inputs |
| 2 | `ctest --test-dir build/native -R '^(installed_copy_contract\|installed_consumer\|original_game_contract\|appkit_host_integration)$' --output-on-failure` after configure/build | Real symlink/FIFO/traversal/cap/change probes; actual missing package/module/image; stale/missing/mode/digest/skip rejection | Fixture setup runs each full copied game/native observation once; dependent names validate fresh same-invocation artifacts |
| 3 | `./scripts/check.sh`; separately `./scripts/check.sh --sanitize` | Every existing wrong semantic/pixel/input/frame/profile/fault/process/cleanup control remains required | Final frozen pair, unchanged limits and all required checks run; source/report/capture identities reconcile |

The sanitizer route must compile every copied C/Objective-C consumer with
ASan/UBSan and link the already-instrumented installed archive. Release/NDEBUG
is retained and distinguished from the core build mode. An uninstrumented
installed pass cannot replace sanitizer coverage. Build-tree executable targets
remain available; current canonical reports truthfully identify the installed
boundary rather than relabeling it as a build-tree run.

The fixture setup owns fresh outputs, invocation identity and digests; dependent
validators cannot accept stale records or repeat complete guest schedules.
Inspect measured critical-path stages before broadening checks. Use one final
native/sanitizer pair after the last code fix, then reuse it through prose-only
edits and independent reviews.

Source/provenance and implementation reasoning remain manual review. Software
automation observes the native window/responder/view; it grants no physical
keyboard, scanout, console, normal-boot, publication or license qualification.

Parent workflow owns independent implementation/security/API-coverage/UI/goal
dispositions and scoped Phase 6–9 goal refresh through genuine CLI fingerprints,
all against the same frozen artifacts. It then performs authorized local
milestone audit/archive; no extra execution phase or owner UAT is needed.

Sign-off remains pending implementation, actual observations and independent
review dispositions. Source reconciliation and executable planning are complete.

## Execution audit

All three task rows and seven phase requirements have their named automated observations in the final source-matching native/sanitizer pair (21.639879/33.792124 seconds); all 21 required CTest entries ran without failure or skip. The focused admission/evidence test exists and exercises real path/descriptor/cap/metadata/fixture failures. Every copied consumer and installed core has the claimed instrumentation checked independently of build labels. Original game/native full observations execute once per invocation, with fresh dependent validators; prior registered diagnostic/refusal checks remain present and green. The metadata review fix adds real template mutation and absent/corrupt Config/Targets rejection. No missing behavioral automation was found. Independent source, security and actual installed-view parity reviews are separate records; final goal/qualification acceptance remains the verifier's decision. Physical keyboard, scanout, hardware timing and publication rights remain outside scope, not outstanding owner UAT.
