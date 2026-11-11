---
phase: 08-guest-visible-smpc-pad
verified: 2026-11-11T00:14:07Z
status: passed
score: 6/6 must-haves verified
covered_files: [".planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-01-PLAN.md",".planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-01-SUMMARY.md",".planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-ADVERSARIAL.md",".planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-REVIEW-DISPOSITION.md",".planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-REVIEW-FIX.md",".planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-REVIEW.md",".planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-SECURITY.md",".planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-VALIDATION.md","CMakeLists.txt","build/native/appkit-captures/fault-0.png","build/native/appkit-captures/fault-1.png","build/native/appkit-captures/large-0.png","build/native/appkit-captures/large-1.png","build/native/appkit-captures/play-0.png","build/native/appkit-captures/play-1.png","build/native/appkit-captures/win-0.png","build/native/appkit-captures/win-1.png","build/native/appkit-evidence.json","build/native/check-ctest.xml","build/native/check-evidence.json","build/native/installed-artifacts/appkit_host_integration","build/native/installed-artifacts/archive","build/native/installed-artifacts/header","build/native/installed-artifacts/installed-consumer","build/native/installed-artifacts/original_game_contract","build/native/installed-artifacts/package_config","build/native/installed-artifacts/package_targets","build/native/installed-artifacts/package_targets_configuration","build/native/installed-artifacts/virtuasaturn-appkit","build/native/installed-consumer.json","build/native/original-game-evidence.json","build/sanitize/appkit-captures/fault-0.png","build/sanitize/appkit-captures/fault-1.png","build/sanitize/appkit-captures/large-0.png","build/sanitize/appkit-captures/large-1.png","build/sanitize/appkit-captures/play-0.png","build/sanitize/appkit-captures/play-1.png","build/sanitize/appkit-captures/win-0.png","build/sanitize/appkit-captures/win-1.png","build/sanitize/appkit-evidence.json","build/sanitize/check-ctest.xml","build/sanitize/check-evidence.json","build/sanitize/installed-artifacts/appkit_host_integration","build/sanitize/installed-artifacts/archive","build/sanitize/installed-artifacts/header","build/sanitize/installed-artifacts/installed-consumer","build/sanitize/installed-artifacts/original_game_contract","build/sanitize/installed-artifacts/package_config","build/sanitize/installed-artifacts/package_targets","build/sanitize/installed-artifacts/package_targets_configuration","build/sanitize/installed-artifacts/virtuasaturn-appkit","build/sanitize/installed-consumer.json","build/sanitize/original-game-evidence.json","cmake/VirtuaSaturnConfig.cmake.in","docs/api-contract.md","docs/qualification.md","include/virtuasaturn/core.h","scripts/build_sh2_tracer.py","scripts/check.py","src/core.c","tests/direct_load_contract.c","tests/fixtures/sh2-tracer/workram-h.ld","tests/fixtures/smpc-pad/manifest.json","tests/fixtures/smpc-pad/program.s","tests/installed/CMakeLists.txt","tests/installed/consumer.c","tests/installed_consumer.py","tests/installed_copy_contract.py","tests/profile_contract.c","tests/smpc_contract.c","tests/smpc_contract_runner.py"]
covered_digest: "v4:sha256:beb896483e475e32686ee0785dcb99b8e7150426efd89f1f5896679f6c9ac020"
behavior_unverified: 0
overrides_applied: 0
human_verification: []
decision_coverage: {honored: 0, total: 0, not_honored: []}
re_verification:
  previous_status: passed
  previous_score: "6/6"
  gaps_closed: []
  gaps_remaining: []
  regressions: []

---

# Phase 8: Guest-visible SMPC Pad Verification Report

**Phase Goal:** A guest reads real admitted SMPC controller reports and changes its state and pixels deterministically for logical press, hold and release.
**Verified:** 2026-11-10T21:33:15Z  
**Status:** passed  
**Re-verification:** No — initial verification

## Current Regression Verification — 2026-11-11T00:14:07Z

This is an additive current-source regression refresh after Phase 10 changed CMake fixture ownership, common evidence logs and installed integration. The original tables, source analysis, independent reviews and measurements below retain their historical scope. No old whole-scope review is represented as newly performed. Current evidence is the frozen post-metadata-fix native/sanitizer pair, **21.639879/33.792124 seconds**, identified in [qualification](../../../../docs/qualification.md#final-review-disposition-and-stable-evidence) and [fix evidence](../10-installed-playable-route-qualification/10-REVIEW-FIX.md). This verifier independently reconciled every canonical source identity, referenced public/native report, installed artifact/metadata snapshot, generated fixture and current capture digest; zero mismatches. All 21 required entries ran with no failure or skip in each mode. Existing passed behavioral observations are reused under AUTONOMY's prose-only evidence policy; no tests or common logs were regenerated.

`smpc_contract` and the relocated installed consumer ran and passed in both final records. The identity-matched core and guest still connect logical schedules through INTBACK reports to guest memory and raw pixels; protocol, uneven chunking, refusals and reset/reload assertions remain active. INPUT-02/03/04 retain their original mappings and 6/6 score.

The real fingerprint owner generated the covered fields above from current bytes; it includes current installed evidence and packaging sources because those are the changed regression boundary. No phase requirement was removed or deferred. No new blocker, warning, behavior-unverified item, human UAT or coincidental-reliance dependency was found. Physical keyboard delivery, monitor scanout, console accuracy and unresolved content/publication authority remain outside the qualified software scope; existing stops remain in force. **Current status: passed.**

### Advisory (New Scope, Unevidenced)

None.

## Goal Achievement

### Observable Truths

The three roadmap criteria are retained below; the plan adds refusal, lifecycle/legacy and installed-boundary detail. All six require runtime evidence.

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | A guest issues admitted INTBACK, observes command/status and source-supported active-low OREG reports; host supplies logical buttons without private game-state writes or diagnostic latch substitution. | VERIFIED | `src/core.c:807-864,982-999,1214-1237`; fresh `smpc_contract` exercises literal and source-built guests, all 13 independent button vectors, simultaneous/released reports, SF/SR and signed guest loads. |
| 2 | Identical bounded sequences at named guest-time boundaries yield identical guest state/raw frames across fresh instances and different advance chunking. | VERIFIED | `tests/smpc_contract.c:95-152,156-170,235-251`: copied caller events, 1024/4096/8192 checkpoints, 1/7/31/2/509 partitions, selected guest bytes and complete raw frames; exact issue/completion snapshot and terminal whole/split full-state equality. |
| 3 | Independent public-path runs observe distinct guest-driven press/hold/release state/pixels, reset/no-input and explicit unsupported-command behavior. | VERIFIED | `source_path` asserts phase/progress/counters and RGB555 03E0/03FF/7C00 versus initial black; actual guest report loads drive stores. `run_literal`, `scheduling_and_lifecycle`, `guest_faults` and required runner negative controls pass. |
| 4 | Malformed MMIO, busy/unsupported commands and rejected input batches preserve specified device/pending/caller state. | VERIFIED | `access_refusals`, `scheduling_and_lifecycle`, `terminal_issue`, `guest_faults`: complete-state comparisons, caller/result sentinels, pending snapshot preserved, exact PC/opcode/address and consumed ticks. |
| 5 | Reset/successful reload clear queued input, logical state and pending reports; diagnostic profiles retain established meanings. | VERIFIED | `clear_execution_state` clears each field; both lifecycle branches exercised at `tests/smpc_contract.c:180-195`; fresh required profile/direct/shared contracts pass. |
| 6 | An installed public C consumer observes SMPC→guest→pixels without private headers or source fallback. | VERIFIED | `tests/installed/consumer.c:351-375` schedules copied press/release, advances guest and checks actual report/memory/pixels; `installed_consumer.py:70-134` checks relocated Release compile/link/runtime isolation and three real mismatch outcomes. |

**Score:** 6/6 truths verified; 0 present but behavior-unverified. No overrides, prohibitions, coincidental reliance, gaps or deferred gaps.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `src/core.c`, `include/virtuasaturn/core.h` | Public queue/device/bus/lifecycle implementation | VERIFIED | Substantive, CPU-wired byte MMIO, copied events, snapshot/completion/reset; implementation read directly. |
| `tests/smpc_contract.c`, runner | Independent causal and refusal observations | VERIFIED | CMake registers bounded required test; check.py requires it; all four subprocess outcomes checked. |
| `tests/fixtures/smpc-pad/program.s` | Original guest owns commands/state/pixels | VERIFIED | Actual polling, report loads, counters/phase stores and VDP2 writes; offline-built 440-byte image consumed by required test. |
| Fixture manifest and `scripts/build_sh2_tracer.py` | Provenance, bounded offline recipe and independent expectations | VERIFIED | Closed selector, source/tool/product identities, repeat builds and mutated expectation self-tests; no core-generated oracle. |
| Installed consumer/harness | Public package path | VERIFIED | Actual relocated header/archive inputs and guest execution; package-removal controls retained. |
| `docs/api-contract.md:557`, qualification delta | Exact scope and evidence limits | VERIFIED | Byte view/tuple, active-low layout, synthetic ordering/counter policy and source-versus-hardware distinction match implementation. |

Artifact CLI: 4/4 declared artifacts pass existence/substance. Full source delta, including core/header and adjacent capability checks, was inspected rather than relying on summary extraction.

### Key Link Verification

| From | To | Via | Status |
|---|---|---|---|
| Public schedule | COMREG snapshot | Full-batch validation/copy → due event → logical_buttons → smpc_snapshot | WIRED |
| Guest byte stores | SF/SR/OREG | CPU generic data writes → smpc_write → complete_smpc → guest data reads | WIRED |
| Source guest | Copied frame | Actual report loads → guest branch/counters/VRAM stores → publish_vdp2_frame → public copy | WIRED |
| Installed consumer | Installed package | Copied source, relocated Release package, verified compile/link inputs, actual public operations | WIRED |

The key-link CLI cannot resolve the plan's conceptual source/target labels (two non-path sources and two descriptive targets). Its four heuristic misses are not evidence of absent wiring; direct source tracing and exercised positive/negative tests establish each connection above.

### Data-Flow Trace (Level 4)

| Value | Real source and chain | Status |
|---|---|---|
| Pad report | Copied public event → due logical sample → immutable issue snapshot → active-low encoding → actual guest loads | FLOWING |
| Guest progress/color | Guest report comparisons → guest counter/phase stores and VRAM writes → frame renderer/copy; no host game-state writes | FLOWING |
| Installed memory/pixel | Installed library executes embedded literal guest; public memory/frame reads check independent numeric values | FLOWING |

### Behavioral Spot-Checks

| Behavior | Command/evidence | Result |
|---|---|---|
| Guest protocol, causality, ordering, lifecycle and terminal-counter regression | Fresh `./scripts/check.sh`, required named `smpc_contract` | PASS; 0.104595 s, including wrong-report, wrong-pixel and absent-input controls |
| Installed public path and earlier contracts | Same single fresh canonical run | PASS; all 18 required tests ran, none skipped/failed; installed test 2.976940 s |
| Sanitized current-source coverage | Retained `build/sanitize/check-evidence.json`; independently checked every recorded source identity against current bytes | PASS; 23.539194 s, all required tests; zero identity mismatches |

Fresh canonical native command exited 0 in 8.953655 s; CTest dominated at 7.742272 s. No duplicate full run or sanitizer rerun was needed. No server or service started.

### Probe Execution

N/A — no declared/conventional phase shell probe; required CTest/Python observations above are the executable checks.

### Requirements Coverage

| Requirement | Plan | Description | Status | Evidence |
|---|---|---|---|---|
| INPUT-02 | 08-01 | Real admitted SMPC pad path | SATISFIED | Truth 1; all mapped active-low values and guest protocol loads |
| INPUT-03 | 08-01 | Bounded copied input, fresh/chunk determinism | SATISFIED | Truths 2/4; issue/completion and terminal-time transitions |
| INPUT-04 | 08-01 | Independent guest state/pixel causality and controls | SATISFIED | Truths 3/5/6; source-built and installed public paths |

No orphaned Phase 8 requirements.

### Decision Coverage

No trackable decisions in CONTEXT.md (owner query: skipped, 0/0). Locked prose decisions were compared directly with code: only odd byte `201000xx`, SF→00/CA/F0→COMREG10, conditional CC/F1 02 layout, all 13 active-low buttons, input→completion→CPU and explicit t+1 synthetic completion without IRQ claims.

### Test Quality and Anti-Patterns

Requirement tests are active and use value/behavioral assertions, independent literal bit vectors, numeric phase/color oracles, full-frame comparisons and real failed-process controls. No disabled requirement tests, circular core-generated expectations, empty/stub path or unreferenced debt marker found. `SystemExit` regex matches are ordinary Python exits. `git diff --check` passed.

Internal full-state/busy/counter probes use the private test seam only for otherwise inaccessible model states; causal guest input/report/memory/pixel observations use public calls, independently reinforced by the installed public consumer.

### Human Verification Required

None. This core-library phase's software outcomes are programmatically observed. The plan's source-semantic review is completed review evidence in `08-ADVERSARIAL.md`, not pending owner UAT or automated hardware proof. Current validation is compliant, six security mitigations are closed, and review/fix/disposition contain zero open findings.

### Gaps Summary

No blocking gaps. Source/manual semantics, provenance and independent code review remain distinct from automated software evidence. Hardware timing/IRQ, physical devices, broader SMPC compatibility and publication rights remain outside this profile. Later game/AppKit and installed playable-route work remains in Phases 9–10; no Phase 8 criterion was deferred. Earlier phase fingerprints were not changed.

_Verifier: gsd-verifier. No implementation/state/roadmap edits or commits._

## Archival Path Rebase

The phase archive changed planning paths and relative links only. The real fingerprint command regenerated the covered fields against the existing covered set at its archived paths, after preceding phase reports were settled. Findings, scores, historical measurements and the frozen 21.639879/33.792124-second observations are unchanged; no new runtime observation or test was performed.

