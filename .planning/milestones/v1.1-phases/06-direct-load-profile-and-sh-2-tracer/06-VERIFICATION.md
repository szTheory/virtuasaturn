---
phase: 06-direct-load-profile-and-sh-2-tracer
verified: 2026-11-11T00:14:07Z
status: passed
score: "12/12 must-haves verified"
covered_files: [".planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-01-PLAN.md",".planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-01-SUMMARY.md",".planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-02-PLAN.md",".planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-02-SUMMARY.md",".planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-03-PLAN.md",".planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-03-SUMMARY.md","CMakeLists.txt","build/native/Testing/Temporary/LastTest.log","build/native/appkit-captures/fault-0.png","build/native/appkit-captures/fault-1.png","build/native/appkit-captures/large-0.png","build/native/appkit-captures/large-1.png","build/native/appkit-captures/play-0.png","build/native/appkit-captures/play-1.png","build/native/appkit-captures/win-0.png","build/native/appkit-captures/win-1.png","build/native/appkit-evidence.json","build/native/check-ctest.xml","build/native/check-evidence.json","build/native/fixtures/sh2-tracer/build-evidence.json","build/native/fixtures/sh2-tracer/program.bin","build/native/fixtures/sh2-tracer/program.elf","build/native/fixtures/sh2-tracer/program.lst","build/native/fixtures/sh2-tracer/program.map","build/native/installed-artifacts/appkit_host_integration","build/native/installed-artifacts/archive","build/native/installed-artifacts/header","build/native/installed-artifacts/installed-consumer","build/native/installed-artifacts/original_game_contract","build/native/installed-artifacts/package_config","build/native/installed-artifacts/package_targets","build/native/installed-artifacts/package_targets_configuration","build/native/installed-artifacts/virtuasaturn-appkit","build/native/installed-consumer.json","build/native/original-game-evidence.json","build/sanitize/Testing/Temporary/LastTest.log","build/sanitize/appkit-captures/fault-0.png","build/sanitize/appkit-captures/fault-1.png","build/sanitize/appkit-captures/large-0.png","build/sanitize/appkit-captures/large-1.png","build/sanitize/appkit-captures/play-0.png","build/sanitize/appkit-captures/play-1.png","build/sanitize/appkit-captures/win-0.png","build/sanitize/appkit-captures/win-1.png","build/sanitize/appkit-evidence.json","build/sanitize/check-ctest.xml","build/sanitize/check-evidence.json","build/sanitize/fixtures/sh2-tracer/build-evidence.json","build/sanitize/fixtures/sh2-tracer/program.bin","build/sanitize/fixtures/sh2-tracer/program.elf","build/sanitize/fixtures/sh2-tracer/program.lst","build/sanitize/fixtures/sh2-tracer/program.map","build/sanitize/installed-artifacts/appkit_host_integration","build/sanitize/installed-artifacts/archive","build/sanitize/installed-artifacts/header","build/sanitize/installed-artifacts/installed-consumer","build/sanitize/installed-artifacts/original_game_contract","build/sanitize/installed-artifacts/package_config","build/sanitize/installed-artifacts/package_targets","build/sanitize/installed-artifacts/package_targets_configuration","build/sanitize/installed-artifacts/virtuasaturn-appkit","build/sanitize/installed-consumer.json","build/sanitize/original-game-evidence.json","cmake/VirtuaSaturnConfig.cmake.in","docs/api-contract.md","docs/qualification.md","include/virtuasaturn/core.h","scripts/build_sh2_tracer.py","scripts/check.py","src/core.c","src/headless.c","tests/direct_load_contract.c","tests/execution_overflow.c","tests/fixtures/sh2-tracer/README.md","tests/fixtures/sh2-tracer/manifest.json","tests/fixtures/sh2-tracer/program.s","tests/fixtures/sh2-tracer/workram-h.ld","tests/installed/CMakeLists.txt","tests/installed_consumer.py","tests/installed_copy_contract.py","tests/tracer_record.py"]
covered_digest: "v4:sha256:d16de5958324d839749767c55f3e67464fb8fab9916271a8c76238a73ca9d332"
behavior_unverified: 0
overrides_applied: 0
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
human_verification: []
re_verification:
  previous_status: passed
  previous_score: "12/12"
  gaps_closed: []
  gaps_remaining: []
  regressions: []

---

# Phase 6: Direct-load Profile and SH-2 Tracer Verification Report

**Phase Goal:** A public C caller can load an original SH-2 tracer into a distinct direct-load profile and observe bounded guest execution with explicit state, stops and refusals.
**Verified:** 2026-11-10T19:18:52Z  
**Status:** passed

## Current Regression Verification — 2026-11-11T00:14:07Z

This is an additive current-source regression refresh after Phase 10 changed CMake fixture ownership, common evidence logs and installed integration. The original tables, source analysis, independent reviews and measurements below retain their historical scope. No old whole-scope review is represented as newly performed. Current evidence is the frozen post-metadata-fix native/sanitizer pair, **21.639879/33.792124 seconds**, identified in [qualification](../../../../docs/qualification.md#final-review-disposition-and-stable-evidence) and [fix evidence](../10-installed-playable-route-qualification/10-REVIEW-FIX.md). This verifier independently reconciled every canonical source identity, referenced public/native report, installed artifact/metadata snapshot, generated fixture and current capture digest; zero mismatches. All 21 required entries ran with no failure or skip in each mode. Existing passed behavioral observations are reused under AUTONOMY's prose-only evidence policy; no tests or common logs were regenerated.

`direct_load_contract`, `direct_load_assembled`, `execution_contract`, `execution_overflow`, `sh2_tracer_fixture_contract` and `headless_tracer_record` all ran and passed in both final records. The generic core, public header and tracer source remain identity-matched; bounded execution, delay/refusal and literal semantic assertions remain active. PROF-03, LOAD-01 and CORE-05/06 retain their original mappings and 12/12 score.

The real fingerprint owner generated the covered fields above from current bytes; it includes current installed evidence and packaging sources because those are the changed regression boundary. No phase requirement was removed or deferred. No new blocker, warning, behavior-unverified item, human UAT or coincidental-reliance dependency was found. Physical keyboard delivery, monitor scanout, console accuracy and unresolved content/publication authority remain outside the qualified software scope; existing stops remain in force. **Current status: passed.**

### Advisory (New Scope, Unevidenced)

None.

## Goal Achievement

| # | Observable truth | Status | Evidence |
|---|---|---|---|
| 1 | Caller can identify the distinct master-SH-2 direct-load profile, initial/entry contract, unavailable outputs and unsupported boot/devices, with area and video uncertainty separate. | VERIFIED | `vs_profile_get` and capability APIs in `src/core.c`; public bounds in `core.h`; profile contract and `docs/api-contract.md`. Existing diagnostic profiles retain their separate metadata and tests. |
| 2 | Bounded images load into WorkRAM-H at a validated entry; rejected requests preserve machine and caller state. | VERIFIED | Atomic preflight/copy in `vs_instance_load_direct`; `direct_load_contract` covers boundaries, invalid inputs, failed replacement and successful reload. `check_successful_load_clears_guest_state` observes R0–R14, R15, PR, T, RAM, PC and counters after reload. |
| 3 | Original tracer instructions use the generic decoder/bus, produce independent guest stores, and unsupported operations/faults stop explicitly. | VERIFIED | Pinned-tool build admits the 296-byte original fixture; literal and assembled public-path tests verify 14 result words, typed faults and 94 dispatches. Native/sanitizer fixture image SHA-256: `80482798a2680b99d02015267fb699be1138410a5f67f0ea7de148922a61b37c`. |
| 4 | Finite advances report exact model time and stops, including cap/overflow and mutation-free refusals. | VERIFIED | `execution_overflow`, `direct_load_contract`, assembled split-run and headless failure controls cover zero/cap/chunk/overflow, faults, waiting and refusal preservation. Ticks are explicitly synthetic dispatch units. |

Plan-specific must-haves deduplicate to these four roadmap truths plus eight distinct details, including handle isolation/serialization, admitted instruction and delay-slot coverage, edge-probe dispositions, process failure sensitivity, canonical test admission and provenance/claim boundaries: **12/12 verified**. All 15 declared plan artifacts passed the GSD artifact check. The GSD key-link checker could not parse descriptive `from` labels as file paths; source, CMake and test wiring were manually traced and is present.

## Current Behavioral Evidence

Saved canonical evidence was reused; no suite was rerun. `build/native/check-evidence.json` and `build/sanitize/check-evidence.json` each record 16/16 required tests run, zero failures/skips, and matching source identities for this phase. Elapsed times: 5.990937s native and 11.917701s sanitizer. The four phase tests (`direct_load_contract`, `direct_load_assembled`, `sh2_tracer_fixture_contract`, `headless_tracer_record`) pass in both modes.

| Mode | JUnit SHA-256 | `LastTest.log` SHA-256 |
|---|---|---|
| Native | `496be01f31d4d50864f8cc5aa9a8c03a36340964214dafcd5447b3df01f5f033` | `2431825bc43b6db58a39247648ae752907f596590aec5732e4854ffd274857b9` |
| ASan/UBSan | `4f95589ef820972070371a3d59f6498ffe39c7195f4b39e60972f77c0094ed2a` | `d49d4b57cdf3e63fafa8ec14e3d1f7f277aa90526a33276d125ca39bbd881e22` |

## Requirements and Scope

| Requirement | Status | Evidence |
|---|---|---|
| PROF-03 | SATISFIED | Profile/capability API, old-profile contracts and explicit uncertainty/unsupported metadata. |
| LOAD-01 | SATISFIED | Loader boundary/refusal tests plus guest-observed reset state. |
| CORE-05 | SATISFIED | Independent literal and admitted assembled guest results; typed stops/faults. |
| CORE-06 | SATISFIED | Exact finite counters, chunking, cap/overflow and refusal behavior. |

Builder input flows from authored `program.s` and linker map through the pinned offline GNU tools to the image, then through bounded `--tracer` file admission, the public load/advance/read APIs and literal result comparison. No static-result fallback is used. Review/fix dispositions and the security register report no open findings. Anti-pattern, debt-marker and disabled-test scans found none.

Decision coverage: no trackable decisions in CONTEXT.md. Human verification: N/A; all phase acceptance behavior is observable in automated software checks. The manual source/listing/map review supports instruction semantics and provenance only. This phase does not establish Saturn hardware accuracy, normal IPL/firmware/disc boot, playability, broad-host compatibility or public redistribution rights; no protected assets or owner hardware were used.

---
_Verified: 2026-11-10T19:18:52Z_  
_Verifier: the agent (gsd-verifier)_

## Archival Path Rebase

The phase archive changed planning paths and relative links only. The real fingerprint command regenerated the covered fields against the existing covered set at its archived paths, after preceding phase reports were settled. Findings, scores, historical measurements and the frozen 21.639879/33.792124-second observations are unchanged; no new runtime observation or test was performed.
