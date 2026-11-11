---
phase: 10-installed-playable-route-qualification
verified: 2026-11-11T00:14:07Z
status: passed
score: 6/6 must-haves verified
covered_files: [".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-01-PLAN.md",".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-01-SUMMARY.md",".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-API-COVERAGE.md",".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-NODE-REPAIR.md",".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-REVIEW-DISPOSITION.md",".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-REVIEW-FIX.md",".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-REVIEW.md",".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-SECURITY.md",".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-UI-REVIEW.md",".planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-VALIDATION.md","CMakeLists.txt","build/native/appkit-captures/fault-0.png","build/native/appkit-captures/fault-1.png","build/native/appkit-captures/large-0.png","build/native/appkit-captures/large-1.png","build/native/appkit-captures/play-0.png","build/native/appkit-captures/play-1.png","build/native/appkit-captures/win-0.png","build/native/appkit-captures/win-1.png","build/native/appkit-evidence.json","build/native/check-ctest.xml","build/native/check-evidence.json","build/native/installed-artifacts/appkit_host_integration","build/native/installed-artifacts/archive","build/native/installed-artifacts/header","build/native/installed-artifacts/installed-consumer","build/native/installed-artifacts/original_game_contract","build/native/installed-artifacts/package_config","build/native/installed-artifacts/package_targets","build/native/installed-artifacts/package_targets_configuration","build/native/installed-artifacts/virtuasaturn-appkit","build/native/installed-consumer.json","build/native/original-game-evidence.json","build/sanitize/appkit-captures/fault-0.png","build/sanitize/appkit-captures/fault-1.png","build/sanitize/appkit-captures/large-0.png","build/sanitize/appkit-captures/large-1.png","build/sanitize/appkit-captures/play-0.png","build/sanitize/appkit-captures/play-1.png","build/sanitize/appkit-captures/win-0.png","build/sanitize/appkit-captures/win-1.png","build/sanitize/appkit-evidence.json","build/sanitize/check-ctest.xml","build/sanitize/check-evidence.json","build/sanitize/installed-artifacts/appkit_host_integration","build/sanitize/installed-artifacts/archive","build/sanitize/installed-artifacts/header","build/sanitize/installed-artifacts/installed-consumer","build/sanitize/installed-artifacts/original_game_contract","build/sanitize/installed-artifacts/package_config","build/sanitize/installed-artifacts/package_targets","build/sanitize/installed-artifacts/package_targets_configuration","build/sanitize/installed-artifacts/virtuasaturn-appkit","build/sanitize/installed-consumer.json","build/sanitize/original-game-evidence.json","cmake/VirtuaSaturnConfig.cmake.in","docs/api-contract.md","docs/qualification.md","include/virtuasaturn/core.h","scripts/build_sh2_tracer.py","scripts/check.py","scripts/check.sh","src/core.c","src/headless.c","src/host/macos/appkit_host.h","src/host/macos/appkit_host.m","src/host/macos/main.m","tests/appkit_host_integration.m","tests/appkit_host_runner.py","tests/fixtures/original-game/manifest.json","tests/fixtures/original-game/program.s","tests/installed/CMakeLists.txt","tests/installed/consumer.c","tests/installed_consumer.py","tests/installed_copy_contract.py","tests/interaction_record.py","tests/original_game_contract.c","tests/original_game_record.py"]
covered_digest: "v4:sha256:80f005c4b2eed2b9d8863fcab1cfce9de534e6915fb5a3c106fbcdbdb562699a"
behavior_unverified: 0
overrides_applied: 0
human_verification: []
decision_coverage: {honored: 0, total: 0, not_honored: []}
---

# Phase 10: Installed Playable-route Qualification Verification Report

**Phase Goal:** A maintainer can reproduce and assess the same playable AppKit route from copied public consumer sources against an installed, relocated C package, with trustworthy failures and profile-scoped evidence.

**Status:** passed. Initial verification. All five roadmap success criteria are retained; bounded hostile-copy admission is the additional plan truth. No overrides, declared prohibitions or backstop truths apply. Phase 6–9 reports were first refreshed in order, retaining their original requirement mappings, scores, historical tables and source analysis; each actual status query returned passed.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | An independent Release consumer builds the actual copied AppKit host/route against a relocated public C package outside checkout/build roots, without private headers, internal symbols or fallback. | VERIFIED | `tests/installed/CMakeLists.txt` imports only `VirtuaSaturn::virtuasaturn` and system AppKit. Harness closed copy, temporary-root, compile/include/link/runtime checks and relocation are substantive and wired. Both final records retain Release/NDEBUG, exact copied sources, target identities and successful actual public/native execution. |
| 2 | The relocated route reproduces guest semantics, logical input, raw pixels and public refusals; missing installed header/library/metadata causes real failure. | VERIFIED | Copied legacy/game/native consumers run against installed archive/header. Both records retain actual missing-config/archive/header failures, missing copied host sources/resources, restored configure/build and diagnostic recovery, literal guest/frame/refusal checks, public replay and actual view capture. Header removal forces each applicable target compilation to fail. |
| 3 | A bounded public headless run identifies profile/build/provenance/input/work and independent semantic/raw observations; wrong results, missing/malformed frames, absent input, unsupported profile, timeout/fault/launch/crash/cleanup and required skips cannot pass. | VERIFIED | Public wrapper's successful record identifies profile 3, Release compiler/configuration, manifest/image, 49 input checkpoints, 1998848 requested/consumed model ticks and separate literal semantic/pixel/split assertions. All recorded control classifications equal their independent expected classifications. Native wrapper also retains actual capture controls, real timeout/descendant reap, crash and cleanup refusal. Canonical REQUIRED validation rejects missing/skipped entries. |
| 4 | Canonical native/sanitizer checks preserve earlier diagnostic/media/persistence/package meaning with instrumented copied consumers/core, unchanged limits and justified coverage. | VERIFIED | Final source-matching pair passes all 21 required entries in 21.639879/33.792124 seconds. Fixture setup owns one complete copied public/native observation; dependent names validate fresh same-invocation records. Harness inspects actual compilation/link flags and archive ASan/UBSan symbols, distinguishing Release/NDEBUG consumers from Debug core. Existing 58-second canonical, 40/45-second installed and native bounds remain. |
| 5 | Every requirement maps to evidence and independent review dispositions, with manual review, automated observation and rights/hardware/host/profile limits distinct. | VERIFIED | `docs/qualification.md` final section maps all 24 active IDs to authoritative source/API/provenance and final observations. Plan union exactly equals those 24 IDs, with no orphan. Independent code review finding is fixed and scoped rechecked; seven security rows closed; validation/API and actual installed-view UI dispositions present. Earlier goal refreshes are actual current passed reports, not promised work. |
| 6 | Copied sources/image/manifest are bounded regular files; hostile names, symlinks, FIFOs, mutation and size overflow fail without escaping the owned tree. | VERIFIED | `read_regular` walks no-follow descriptors, rejects special files before opening, uses nonblocking bounded reads and descriptor/path signatures. Closed `admit_copy` preflights per-file 65536 and aggregate 196608 bytes; exclusive no-follow publication stays owned. Active focused contract tests exercise real paths/FIFOs/mutation/destination/caps, stale evidence and metadata controls in both final runs. Actual payload 164046 bytes. |

**Score:** 6/6 truths verified; zero present-but-behavior-unverified. Behavioral evidence is retained executed observations reconciled by this verifier, not symbol presence. Explicit sequencing, owned instance initialization and fresh fixture/run identities establish the tested preconditions; no coincidental reliance was identified.

### Required Artifacts

| Artifact | Existence, substance and wiring | Status |
|---|---|---|
| `tests/installed_consumer.py` | Closed bounded copy, one install/relocation, actual input checks and child execution, fresh evidence validation, metadata snapshots; called by CTest setup and validators. | VERIFIED |
| `tests/installed/CMakeLists.txt` | C17 imported public target, real game and production AppKit targets, ARC/system framework and consumer sanitizer flags; copied and configured externally. | VERIFIED |
| `tests/installed_copy_contract.py` | Real filesystem/descriptor/metadata and fresh-report negative controls; required CTest with installed fixture. | VERIFIED |
| `scripts/check.py` | Exact required-test/non-skip gate, single invocation identity, final source/build/report closure and timings; canonical entry point. | VERIFIED |
| `docs/qualification.md` | Additive final installed-route and 24-ID map, stable final pair and independent dispositions; historical records preserved. | VERIFIED |

### Key Link Verification and Data-Flow Trace

| From | To | Actual connection | Status |
|---|---|---|---|
| Root CMake | Installed harness | `installed_consumer` owns `FIXTURES_SETUP installed_route`; public/native/evidence contract names require it. | WIRED |
| External CMake | Public header/archive | Relocated imported target only; source/include/link closure inspected and package disappearance causes failure. | WIRED |
| Installed harness | Copied public/native wrappers | Explicit copied executable, original image and manifest arguments, bounded collector, same-run identity, retained report/capture/artifact digests. | WIRED |
| Canonical check | Qualification | Real source/report identities and distinct timing records support final qualification; documentation does not create the passing observations. | WIRED |
| Logical events | Guest state/raw pixels | Actual native responder → held logical state → public schedule → admitted SMPC → actual guest rules/stores → VDP2 → public copied frame. | FLOWING |
| Copied guest frame | Captured production view | Actual public bytes → production conversion/draw → NSView bitmap capture; independent semantic/raw/captured-pixel checks remain separate. | FLOWING |

No output chain ends in a static success result, empty prop or host substitute gameplay. The core/public API and original guest are unchanged by Phase 10; the native integration receipt repair changes observation synchronization, not production rules.

### Behavioral Spot-Checks and Evidence Reconciliation

No runtime command was repeated: AUTONOMY explicitly reuses current passed checks through documentation-only work, and the handoff requires keeping the frozen pair intact. This verifier read implementation and controls, then independently hashed current sources, every generated fixture reference, installed artifacts/metadata, public/native report references and current captures. Both canonical source maps and installed source closures match current bytes; all artifact/reference comparisons match.

| Evidence | Current result |
|---|---|
| `build/native/check-evidence.json` | PASS; 21.639879 s; SHA-256 `b5eabbdc4c0199e1333fae2e10ecf44ad3b628f62969ea8d883e06178217ac5b` |
| `build/sanitize/check-evidence.json` | PASS; 33.792124 s; SHA-256 `9f9b27d13b5deb38111a744e4985a797f13a0d9a28fa5e553569318e2c0eb167` |
| Required regression entries | All 21 ran without failure/skip in each mode, including direct/shared, overflow, tracer, VDP2, SMPC, media and persistence/refusal. |
| Copied installed public/native records | Public literal semantics/raw/split pass; native 100 semantic/raw/capture observations and 270/270 synthetic dispatch receipts per mode; actual focus transfer/release, lifecycle and pacing/render/chunk policy invariance pass. |
| Failure controls | Package/resource/admission/staleness, wrong semantic/pixel/input/frame/profile, guest fault and process/cleanup controls reject their faults; required non-skip gate remains active. |
| Metadata fix | Actual package template is source-bound; bounded Config/Targets/configuration snapshots are artifact-bound. Focused tests mutate template and remove/corrupt snapshots, then restore and validate. |
| Measurements | Installed setup 16.222475/22.317101 s; public wrapper 1.500067/4.515163 s; native wrapper 5.472369/8.367485 s. Distinct setup and validator ownership avoids duplicate full native schedules; these are validation costs, not emulator performance claims. |

The original sampled-button failure's runtime cause remains unproven. Repair history, exhausted attempts and renewals remain in `10-NODE-REPAIR.md`; final real assertion passes without weakened predicates, time limits or hidden retry authority. No new diagnostic or resource window was opened.

### Probe Execution

Not applicable: no declared/conventional shell probes. The actual canonical CTest/Python/public/native route above supplies the executable evidence; SUMMARY narration is not used as a probe result.

### Requirements Coverage

| Requirement | Source plan | Status | Evidence |
|---|---|---|---|
| CORE-07 | 10-01 | SATISFIED | Truth 4; all prior diagnostic/shared/media/persistence/refusal checks ran with preserved assertions. |
| PKG-03 | 10-01 | SATISFIED | Truths 1/2; real copied Release production/public consumers, relocation and public-only compile/link closure. |
| PKG-04 | 10-01 | SATISFIED | Truths 2/6; real missing/restored package/source/resource, admission and stale/malformed-evidence controls. |
| RUN-05 | 10-01 | SATISFIED | Truth 3; finite independent public observations and profile/build/provenance/input/time/raw identity. |
| RUN-06 | 10-01 | SATISFIED | Truth 3; genuine wrong-result/input/frame/profile/fault/process/cleanup controls and required non-skip enforcement. |
| QUAL-03 | 10-01 | SATISFIED | Truth 4; exact-source native/instrumented pair, unchanged bounds, measured one-owner integration. |
| QUAL-04 | 10-01 | SATISFIED | Truth 5; 24-ID qualification matrix, actual refreshed prior goal reports and completed independent dispositions. |

Cross-check: Phase 6 owns PROF-03/LOAD-01/CORE-05/06; Phase 7 VIDEO-02/03/04; Phase 8 INPUT-02/03/04; Phase 9 EVID-02/PLAY-02/03/HOST-02/03/04/05; Phase 10 the seven IDs above. All 24 active IDs are represented by plan requirements and current goal evidence. No orphaned requirement or deferred current goal remains. Milestone audit/administrative closeout is the parent workflow's next action.

### Test Quality, Anti-Patterns and Review Disposition

Public/native expectations are explicit literal semantic and pixel oracles. Fresh-instance/full-frame baseline comparisons establish invariance only and do not substitute for those expectations. PNGs are observations, not self-generated correctness goldens. Focus/lifetime/sample assertions and negative controls remain active. No disabled requirement test, circular semantic oracle, insufficient status-only assertion, stub output or unreferenced TBD/FIXME/XXX marker was found in the scoped phase files.

Disconfirmation checked three plausible false passes: source-tree fallback (rejected by real input closure and missing package controls), sanitizer labels without instrumented copied consumers (actual compiler/link/archive checks), and stale evidence surviving metadata source changes (fixed template/snapshot checks and actual mutation controls). No uncovered scoped failure was established.

Independent [code review/disposition](10-REVIEW-DISPOSITION.md), [fix](10-REVIEW-FIX.md) and the original review's scoped recheck close its one finding; the original adverse review history is preserved. [Security](10-SECURITY.md) closes seven mitigations with no accepted risk. [Validation](10-VALIDATION.md) and [API coverage](10-API-COVERAGE.md) account for retained behavioral and public policy coverage. [UI parity](10-UI-REVIEW.md) independently inspected actual installed play/win/large/fault PNGs for the unchanged production view; its earlier bundle identity remains its observation history, not a claim it reviewed a newly generated whole design. Current final capture digests were reconciled separately here.

### Decision Coverage

Actual decision-owner query: No trackable decisions in CONTEXT.md (0/0; non-blocking). Unnumbered bounded-copy, one-owner installed route, failure sensitivity and final qualification decisions are directly represented above.

### Human Verification Required

None for the accepted local software outcome. Actual native responder/view observations and scoped visual review are completed evidence. Physical keyboard delivery, monitor scanout, Saturn hardware timing, broader hosts/devices, normal firmware/IPL/CD boot, audio, stable ABI/LibFuturo adoption and rights/publication/release authority remain unestablished and outside the qualified profile. Existing authority stops are preserved; passing this phase does not grant those permissions.

### Gaps Summary

No blocker, warning, missing artifact, incomplete wiring or unexercised scoped behavior remains. All six merged truths are verified. The real fingerprint command produced the fields above; earlier reports are covered only after they were settled, avoiding cycles. No implementation, common report, state, roadmap, phase-completion or commit mutation was performed by this verifier.

---

_Verified: 2026-11-11T00:14:07Z_  
_Verifier: gsd-verifier_

## Archival Path Rebase

The phase archive changed planning paths and relative links only. The real fingerprint command regenerated the covered fields against the existing covered set at its archived paths, after preceding phase reports were settled. Findings, scores, historical measurements and the frozen 21.639879/33.792124-second observations are unchanged; no new runtime observation or test was performed.
