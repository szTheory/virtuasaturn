---
phase: 06-direct-load-profile-and-sh-2-tracer
verified: 2026-11-10T19:18:52Z
status: passed
score: "12/12 must-haves verified"
covered_files:
  - ".planning/phases/06-direct-load-profile-and-sh-2-tracer/06-01-PLAN.md"
  - ".planning/phases/06-direct-load-profile-and-sh-2-tracer/06-01-SUMMARY.md"
  - ".planning/phases/06-direct-load-profile-and-sh-2-tracer/06-02-PLAN.md"
  - ".planning/phases/06-direct-load-profile-and-sh-2-tracer/06-02-SUMMARY.md"
  - ".planning/phases/06-direct-load-profile-and-sh-2-tracer/06-03-PLAN.md"
  - ".planning/phases/06-direct-load-profile-and-sh-2-tracer/06-03-SUMMARY.md"
  - "CMakeLists.txt"
  - "build/native/Testing/Temporary/LastTest.log"
  - "build/native/check-ctest.xml"
  - "build/native/check-evidence.json"
  - "build/native/fixtures/sh2-tracer/build-evidence.json"
  - "build/native/fixtures/sh2-tracer/program.bin"
  - "build/native/fixtures/sh2-tracer/program.elf"
  - "build/native/fixtures/sh2-tracer/program.lst"
  - "build/native/fixtures/sh2-tracer/program.map"
  - "build/sanitize/Testing/Temporary/LastTest.log"
  - "build/sanitize/check-ctest.xml"
  - "build/sanitize/check-evidence.json"
  - "build/sanitize/fixtures/sh2-tracer/build-evidence.json"
  - "build/sanitize/fixtures/sh2-tracer/program.bin"
  - "build/sanitize/fixtures/sh2-tracer/program.elf"
  - "build/sanitize/fixtures/sh2-tracer/program.lst"
  - "build/sanitize/fixtures/sh2-tracer/program.map"
  - "docs/api-contract.md"
  - "docs/qualification.md"
  - "include/virtuasaturn/core.h"
  - "scripts/build_sh2_tracer.py"
  - "scripts/check.py"
  - "src/core.c"
  - "src/headless.c"
  - "tests/direct_load_contract.c"
  - "tests/execution_overflow.c"
  - "tests/fixtures/sh2-tracer/README.md"
  - "tests/fixtures/sh2-tracer/manifest.json"
  - "tests/fixtures/sh2-tracer/program.s"
  - "tests/fixtures/sh2-tracer/workram-h.ld"
  - "tests/tracer_record.py"
covered_digest: "v4:sha256:83b4854b849b80081905742ee0fe0904e0c578020f318f6eecd4d88bbd819d2a"
behavior_unverified: 0
overrides_applied: 0
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
human_verification: []
---

# Phase 6: Direct-load Profile and SH-2 Tracer Verification Report

**Phase Goal:** A public C caller can load an original SH-2 tracer into a distinct direct-load profile and observe bounded guest execution with explicit state, stops and refusals.
**Verified:** 2026-11-10T19:18:52Z  
**Status:** passed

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
