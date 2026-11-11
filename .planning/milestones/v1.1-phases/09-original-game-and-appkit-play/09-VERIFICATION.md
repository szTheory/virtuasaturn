---
phase: 09-original-game-and-appkit-play
verified: 2026-11-11T00:14:07Z
status: passed
score: 6/6 must-haves verified
behavior_unverified: 0
overrides_applied: 0
human_verification: []
decision_coverage: {honored: 0, total: 0, not_honored: []}
covered_files: [".planning/milestones/v1.1-phases/09-original-game-and-appkit-play/09-01-PLAN.md",".planning/milestones/v1.1-phases/09-original-game-and-appkit-play/09-01-SUMMARY.md",".planning/milestones/v1.1-phases/09-original-game-and-appkit-play/09-02-PLAN.md",".planning/milestones/v1.1-phases/09-original-game-and-appkit-play/09-02-SUMMARY.md","CMakeLists.txt","build/native/appkit-captures/fault-0.png","build/native/appkit-captures/fault-1.png","build/native/appkit-captures/large-0.png","build/native/appkit-captures/large-1.png","build/native/appkit-captures/play-0.png","build/native/appkit-captures/play-1.png","build/native/appkit-captures/win-0.png","build/native/appkit-captures/win-1.png","build/native/appkit-evidence.json","build/native/check-ctest.xml","build/native/check-evidence.json","build/native/installed-artifacts/appkit_host_integration","build/native/installed-artifacts/archive","build/native/installed-artifacts/header","build/native/installed-artifacts/installed-consumer","build/native/installed-artifacts/original_game_contract","build/native/installed-artifacts/package_config","build/native/installed-artifacts/package_targets","build/native/installed-artifacts/package_targets_configuration","build/native/installed-artifacts/virtuasaturn-appkit","build/native/installed-consumer.json","build/native/original-game-evidence.json","build/sanitize/appkit-captures/fault-0.png","build/sanitize/appkit-captures/fault-1.png","build/sanitize/appkit-captures/large-0.png","build/sanitize/appkit-captures/large-1.png","build/sanitize/appkit-captures/play-0.png","build/sanitize/appkit-captures/play-1.png","build/sanitize/appkit-captures/win-0.png","build/sanitize/appkit-captures/win-1.png","build/sanitize/appkit-evidence.json","build/sanitize/check-ctest.xml","build/sanitize/check-evidence.json","build/sanitize/installed-artifacts/appkit_host_integration","build/sanitize/installed-artifacts/archive","build/sanitize/installed-artifacts/header","build/sanitize/installed-artifacts/installed-consumer","build/sanitize/installed-artifacts/original_game_contract","build/sanitize/installed-artifacts/package_config","build/sanitize/installed-artifacts/package_targets","build/sanitize/installed-artifacts/package_targets_configuration","build/sanitize/installed-artifacts/virtuasaturn-appkit","build/sanitize/installed-consumer.json","build/sanitize/original-game-evidence.json","cmake/VirtuaSaturnConfig.cmake.in","docs/api-contract.md","docs/qualification.md","scripts/build_sh2_tracer.py","scripts/check.py","src/core.c","src/host/macos/appkit_host.h","src/host/macos/appkit_host.m","src/host/macos/main.m","tests/appkit_host_integration.m","tests/appkit_host_runner.py","tests/execution_contract.c","tests/fixtures/original-game/manifest.json","tests/fixtures/original-game/program.s","tests/installed/CMakeLists.txt","tests/installed_consumer.py","tests/installed_copy_contract.py","tests/original_game_contract.c","tests/original_game_record.py"]
covered_digest: "v4:sha256:a14e375264e994e3252e6391d6cb96039d13f3a076cafd6d855236e610ff374b"
re_verification:
  previous_status: passed
  previous_score: "6/6"
  gaps_closed: []
  gaps_remaining: []
  regressions: []

---

# Phase 9: Original Game and AppKit Play Verification Report

**Phase Goal:** A user can pursue an objective, reach a terminal outcome and restart one reproducible original guest game in a visible macOS AppKit window.

**Status:** passed. Initial verification; no previous report or overrides existed. All five roadmap success criteria were retained, with the additional public-C schedule truth from the plans. Other plan truths refine these same behaviors. No declared prohibitions or backstop truths were present.

## Current Regression Verification — 2026-11-11T00:14:07Z

This is an additive current-source regression refresh after Phase 10 changed CMake fixture ownership, common evidence logs and installed integration. The original tables, source analysis, independent reviews and measurements below retain their historical scope. No old whole-scope review is represented as newly performed. Current evidence is the frozen post-metadata-fix native/sanitizer pair, **21.639879/33.792124 seconds**, identified in [qualification](../../../../docs/qualification.md#final-review-disposition-and-stable-evidence) and [fix evidence](../10-installed-playable-route-qualification/10-REVIEW-FIX.md). This verifier independently reconciled every canonical source identity, referenced public/native report, installed artifact/metadata snapshot, generated fixture and current capture digest; zero mismatches. All 21 required entries ran with no failure or skip in each mode. Existing passed behavioral observations are reused under AUTONOMY's prose-only evidence policy; no tests or common logs were regenerated.

The current canonical `original_game_contract` and `appkit_host_integration` names validate the same-invocation observations executed once by the installed fixture, rather than rerunning the historical build-tree schedule. Copied Release/NDEBUG public/native consumers execute the unchanged guest and production host; sanitizer consumers and the installed Debug core are instrumented with ASan/UBSan. Both records retain 100 semantic/raw/captured-pixel observations, 270 delivered/requested synthetic dispatch receipts, policy invariance, actual focus transfer and release, reset/fault/recovery/close, and production launch/close. Literal game/pixel oracles and required wrong-result/input/frame/process controls pass. EVID-02, PLAY-02/03 and HOST-02–05 retain their mappings and 6/6 score. The historical waiting PNG/source inspection below remains historical; it is not one of the current report's eight captures. Current installed-view parity is the scoped Phase 10 UI review, not a new whole-view review. The original sampled-button failure cause remains unproven; final assertions passed without weakening them.

The real fingerprint owner generated the covered fields above from current bytes; it includes current installed evidence and packaging sources because those are the changed regression boundary. No phase requirement was removed or deferred. No new blocker, warning, behavior-unverified item, human UAT or coincidental-reliance dependency was found. Physical keyboard delivery, monitor scanout, console accuracy and unresolved content/publication authority remain outside the qualified software scope; existing stops remain in force. **Current status: passed.**

### Advisory (New Scope, Unevidenced)

None.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Contributor can rebuild the identified original game offline with pinned tools, complete provenance, local-use disposition and independent expectation sources, without protected inputs. | VERIFIED | Fresh builder `--verify --self-test` passed repeat ELF/raw identity and nine negative admission controls. Manifest identifies the 1220-byte image, original assembly/data, tool source/version/selected executable identities, recipe, layout, local authorization and unresolved redistribution. Source review finds no firmware/SDK/media input. |
| 2 | Guest SH-2 code owns movement, collection, progress, terminal result and controller restart, including held and simultaneous controls. | VERIFIED | `program.s` reads INTBACK, applies edge/rule logic, writes the semantic record and draws VDP2 rectangles. Fresh `original_game_contract` passed literal semantic/raw-pixel checkpoints, two wins, replay, conflict/bounds/duplicate/held controls and split execution. The host maps keys and copies pixels without substitute gameplay. |
| 3 | Visible native window presents copied frames, objective/controls and readable failures; keyboard/focus/reset/fault/close preserve input and instance lifetime. | VERIFIED | Production `open/key/pace/refreshFrame/reloadImage/fail/close` paths are substantive and public-only. Current native and sanitizer actual-window tests pass focus transition and next sampled release, reload clearing, fault dispatch/timer stop, recovery and idempotent close. Production executable launch/close passes separately. Current waiting/fault/play PNGs were personally inspected: complete wrapped copy, fault guidance without waiting text, clear controls and guest raster. |
| 4 | Native automation exercises actual application/window/responder events, actual view bitmap, guest progress, win, restart and close, with physical boundaries identified. | VERIFIED | `postEvent` → `sendEvent` → production first responder; `cacheDisplayInRect` captures the production view. Both records contain 100 successful semantic/raw/capture observations over two policies; real wrong-semantic/pixel, withheld-input, missing/malformed-frame and missing-capture controls are rejected. No physical keyboard or monitor claim is inferred. |
| 5 | Host pacing/render/scaling/chunk differences preserve guest semantics and raw frames at equal guest-time/input boundaries. | VERIFIED | Native test uses 60/120 Hz timers, render-every 1/3, whole/uneven chunks and different window sizes. Explicit sequencing enforces guest boundaries; all eight semantic words and full raw bytes/frame identity compare at all 50 paired checkpoints; admitted event arrays also compare. Final native/sanitizer records pass policy invariance. |
| 6 | A bounded public-C schedule independently checks semantic RAM/raw pixels across fresh instances and advance partitions. | VERIFIED | Public header include and direct public calls are present; independent literal schedule/pixel expectations and full-frame comparisons are active. Named CTest passed independently during this verification; wrapper retains real failure-sensitive process controls. |

**Score:** 6/6 truths verified; zero present-but-behavior-unverified. No reliance on an undeclared precondition, incidental ordering or fixture-only production precondition was identified: the production path creates/loads its own instance, copies frames and schedules input explicitly. Test comparison baselines prove invariance only; independent literals separately prove the defined game semantics.

### Required Artifacts

| Artifact | Substantive implementation and wiring | Status |
|---|---|---|
| `tests/fixtures/original-game/program.s` | Actual INTBACK/rule/record/raster program selected by offline builder and loaded by public/native consumers. | VERIFIED |
| `tests/fixtures/original-game/manifest.json` | Source/tool/recipe/image/layout/component/rights/expectation record admitted by builder and process wrappers. | VERIFIED |
| `tests/original_game_contract.c` | Literal public-only game oracle, fresh instances, bounded advance, replay and complete-frame comparison; required CTest. | VERIFIED |
| `tests/original_game_record.py` | Real child collection and semantic/pixel/input/frame/profile/fault/process negative controls; canonical aggregate. | VERIFIED |
| `src/host/macos/appkit_host.h` | Public core types and native consumer declarations, used by production and integration entry points. | VERIFIED |
| `src/host/macos/appkit_host.m` | Real responder/view, serialized timer/input, frame copy/conversion and explicit lifetime; linked shared host target. | VERIFIED |
| `src/host/macos/main.m` | Explicit bounded regular-file image load, actual application loop and last-window termination. | VERIFIED |
| `tests/appkit_host_integration.m` | Actual native events/view capture, independent oracles, two policies, focus/reset/fault/close checks. | VERIFIED |
| `tests/appkit_host_runner.py` | Bounded native/process controls, image identity, required checkpoint validation and production launch/close; registered CTest. | VERIFIED |

Installed artifact queries passed all nine declared artifacts. Existence was supplemented by the source and behavioral checks above.

### Key Links and Data Flow

| Link | Concrete evidence | Status |
|---|---|---|
| Builder → source → executable guest | Closed original-game selector; pinned GNU assembly/link/objcopy recipe; repeat-built admitted bytes loaded through public API. | WIRED |
| Public-C consumer → public core | Includes `virtuasaturn/core.h`; create/load/schedule/advance/read/copy calls execute in the named passing test. | WIRED |
| Guest controller → RAM/VDP2 | `program.s` INTBACK reads feed edge/rule logic, semantic writes and guest rectangle stores. | WIRED |
| Native event → logical input | Posted real NSEvents dispatch through NSApplication/window/first responder; `key` sets held state; `pace` schedules it before bounded CPU work. | WIRED |
| Guest frame → production view → bitmap | Public copied RGB555 bytes → validated RGB conversion → NSImage → nearest-neighbor production draw → AppKit bitmap capture. No static/mock gameplay data ends this chain. | FLOWING |
| Window lifecycle → timer/instance | Focus clears input; reload clears queued/held state; fault invalidates timer; close invalidates before destroy and is idempotent. | WIRED |

The generic key-link query could resolve only one declaration: six plan links use descriptive component names rather than file paths, and the public include omits its build include-directory prefix. These are query/schema limitations, not missing implementation. All seven links were manually resolved to the concrete source paths and passing behavioral evidence above.

### Behavioral Spot-Checks and Evidence Reuse

| Check | Result |
|---|---|
| `ctest --test-dir build/native -R '^original_game_contract$' --output-on-failure` | Fresh independent pass, 1.63 seconds. |
| `python3 scripts/build_sh2_tracer.py --fixture original-game --output-dir build/native/fixtures/original-game --verify --self-test` | Fresh pass; final image identity reproduced; nine negative admission controls passed. |
| Source-identity/readback assertions against both canonical JSON records | All 50 recorded source identities match existing files in each mode; every registered check ran without failure or skip. |
| Native/sanitizer actual AppKit record validation | Both pass; all 100 observations have semantic/raw and captured-pixel success; lifecycle/policy flags true; required negative classifications match. |
| Current capture hashes and direct image inspection | Waiting/fault/play identities match `09-REVIEW-FIX.md`; independently inspected current images confirm the scoped corrections. |
| `git diff --check` and debt/disabled-test scan | Pass; no unreferenced blocking debt marker or disabled requirement-linked test found. |

Final canonical native/sanitizer runs are **18.951099/39.726564 seconds**, after the last implementation change; fresh regression evidence is reused rather than rerunning unchanged suites. Sanitizer AppKit success/aggregate times are **8.510655/11.309011 seconds** under unchanged 11/14-second collector, 15-second CTest and 58-second canonical limits. All prior registered checks ran. Earlier timeouts remain historical evidence, not current failures.

The fresh named public-game CTest refreshed `build/native/original-game-evidence.json`; its fingerprint covers that newer same-source passing record. The canonical record's stored game-evidence digest identifies its earlier canonical run. AppKit evidence and captures were not regenerated or changed by this verifier. No claim depends on those two public-game run records being byte-identical.

### Probe Execution

No phase-declared shell probes or conventional probe scripts apply. The two runnable CTest aggregates, builder admission controls and process wrappers above are the phase's actual checks; no SUMMARY pass claim substitutes for their records.

### Requirements Coverage

| Requirement | Source plan | Status | Evidence |
|---|---|---|---|
| EVID-02 | 09-01 | SATISFIED | Truth 1; manifest, reviewed original source and fresh offline repeat build. |
| PLAY-02 | 09-01, 09-02 | SATISFIED | Truths 2/4/6; guest-owned collection/progress/win and independent RAM/raw/native captures. |
| PLAY-03 | 09-01, 09-02 | SATISFIED | Guest Start edge resets state/raster; literal replay/held-Start checkpoints pass public/native paths. |
| HOST-02 | 09-02 | SATISFIED | Visible production window, actual copied guest frame, objective/controls/failure copy and inspected PNGs. |
| HOST-03 | 09-02 | SATISFIED | Real responder mapping; actual focus transition/sample, reload/fault clearing and bounded production close. |
| HOST-04 | 09-02 | SATISFIED | Real NSEvent route and production-view capture, guest win/replay and cleanup; explicit physical boundary. |
| HOST-05 | 09-02 | SATISFIED | Equal-time event/state/full-frame invariance across both actual host policies. |

All seven roadmap/requirements mappings are claimed by plans and covered; no orphaned Phase 9 requirement found. Phase 10's relocated installed playable route is future scope, not a hidden Phase 9 gap.

### Test Quality and Adversarial Checks

Requirement-linked public/native tests are active and use value/behavior assertions. Literal semantic/pixel expectations are separate from the guest implementation. Fresh-instance baseline comparisons prove determinism, not independent hardware accuracy, and are not used as semantic correctness oracles. Generated captures are observations, not golden expected pixels. No disabled-only coverage, circular correctness oracle or insufficient status-only assertion was identified.

Three plausible false passes were checked: host-side substitute rules (absent; host only maps/copies), a capture of a second renderer (absent; actual production NSView), and cleanup/cropping weakening the assertions (not observed). Per-observation autorelease pools release only temporary captures/converted bitmaps; NSData copies and arrays retain the comparison evidence. Crop-origin subtraction is checked against AppKit backing conversion including flipped Y; dimensions and bounds are asserted, and named states keep full-view captures. Four observation-only negative controls share an unchanged ready host; withheld-input still runs actual play and missing-frame still uses a fresh host. Exact rejected details and closed-instance/timer assertions remain. Process launch, malformed output, real timeout/descendant reap, signal crash and cleanup-refusal controls are separately retained.

### Review Disposition

The completed 16-file code review's only warning is fixed by explicit AppKit ON in the Darwin canonical configuration; raw CMake C-only builds remain available. Independent security review closes all planned rows without accepted risk. The UI audit's historical findings are closed by current wrapping/state/group/line-height source and assertions plus the personally inspected current PNGs; the earlier pillar scores are historical and were not silently rescored. The final validation record retains the complete regression coverage.

Planner-deferred semantic authorship/source review and independent implementation/security/UI review are fulfilled by those review artifacts and this inspection; they are not outstanding owner UAT. No implementation was changed by this verifier.

### Decision Coverage

Installed decision-coverage query: **No trackable decisions in CONTEXT.md.** Its unnumbered decisions are represented by the plans and implementation; no missing numbered decision was inferred.

### Human Verification Required

None for the scoped local software outcome. Synthetic native event routing and software view capture are directly observed. Physical keyboard delivery, monitor scanout, Saturn hardware timing, normal firmware/CD boot, audio accuracy and ownership/public redistribution remain unestablished and outside this phase's accepted scope. Existing authority stops remain in force.

### Gaps Summary

No blocking gap, incomplete wiring or unverified behavior remains within the Phase 9 contract. The original local game route achieves the goal; the orchestrator may proceed with the already authorized milestone work.

---

_Verifier: gsd-verifier. No commit or phase completion performed._

## Archival Path Rebase

The phase archive changed planning paths and relative links only. The real fingerprint command regenerated the covered fields against the existing covered set at its archived paths, after preceding phase reports were settled. Findings, scores, historical measurements and the frozen 21.639879/33.792124-second observations are unchanged; no new runtime observation or test was performed.
