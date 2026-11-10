---
phase: 03-shared-machine-interaction-evidence
reviewed: 2026-11-10T04:59:06Z
depth: deep
partial_scope: true
reviewed_commit: 39646b806d885f37776b96db961200dcec2b3e75
files_reviewed: 6
files_reviewed_list:
  - src/headless.c
  - tests/fixtures/shared-interaction/program.s
  - tests/fixtures/shared-interaction/encode.py
  - include/virtuasaturn/core.h
  - docs/api-contract.md
  - tests/profile_contract.c
findings:
  critical: 1
  warning: 2
  info: 0
  total: 3
  necessity: 0
status: issues_found
---

# Phase 3: Partial Runner and Profile Review

**Reviewed:** 2026-11-10T04:59:06Z  
**Depth:** deep within the assigned runner/fixture/profile slice  
**Files Reviewed:** 6  
**Status:** issues_found (partial review)

## Summary

Reviewed the new public `--interaction` runner path, its annotated original listing and bounded encoder, plus the final API-contract and shared-profile test delta. The listing's PC-relative literal addresses match the documented `((A + 4) & ~3) + 4*disp8` convention; the runner admits the expected input/SCU schedule and emits the observed values, timestamps, instruction count and transfer count from the public API. Three defects remain below.

The core implementation fingerprint is unchanged from the prior clean core review (`src/core.c`, SHA-256 `df8c733185b79ca2ec9dbc794edd70828f8e123c95be7a6295b809accfe7e60d`). The header fingerprint changed from `157253a29ae2e2a404c9b5504530e9cd9e8ae81f9cf8d3d41f53890902f6240c` to `3a2d40d4b4dc307746867b6131b0d379f6571f7cf48465e4463449690a044cbd`; inspection shows comment-only updates describing shared accounting/preflight, with public declarations and layouts unchanged.

This is a partial static review. I did not run builds or tests. The executor reports native, sanitizer and optimized-host checks passing; those results are not independently verified here. The actively edited Python collector/classifier, fixture manifest/README, root README and CMake integration are outside this report and require their own review.

## Critical Issues

### CR-01: Encoder can overwrite its own source listing

**File:** `tests/fixtures/shared-interaction/encode.py:48`  
**Classification:** BLOCKER  
**Issue:** `--source` and `--output` are independently caller-selected, and `write_bytes()` truncates an existing destination. If they name the same path (or output aliases the source through a symlink or hard link), the encoder replaces the authored `.s` listing with binary output after reading it, causing source data loss.
**Fix:** Before writing, reject output paths that resolve to the source path and reject existing output files that identify as the same file. Write validated bytes to a temporary file and atomically replace only a distinct destination.

## Warnings

### WR-01: Interaction record can mark a failed guest run as a semantic pass

**File:** `src/headless.c:646,675`  
**Classification:** WARNING  
**Issue:** The emitted `semantic.pass` is based only on matching five memory words, while the process exit status additionally requires `WAITING_FOR_INTERRUPT`. A caller can provide an image that preloads the expected words and faults at its entry; the runner then emits `semantic.pass: true` alongside a guest fault and exits nonzero. This contradicts the plan's requirement that a fault record not invent a pass, and gives downstream readers conflicting evidence.
**Fix:** Derive the record's pass field and exit status from one complete-success predicate that also requires the expected stop and exact 20 timestamps, 27 instruction attempts and one transfer. Keep the raw observed values in the record on failure.

### WR-02: API contract says instance creation supports only the direct profile

**File:** `docs/api-contract.md:18`  
**Classification:** WARNING  
**Issue:** The table row says `vs_instance_create` creates a handle for `VS_PROFILE_DIRECT_DIAGNOSTIC`, although the preceding note says creation supports both profiles and the implementation and profile test create `VS_PROFILE_SHARED_DIAGNOSTIC` handles. An integrator reading the API table gets the wrong supported-profile contract.
**Fix:** Change the row to say creation accepts either named diagnostic profile, and retain the existing unknown-profile refusal behavior.

## Revision Fingerprints

Reviewed files matched commit `39646b806d885f37776b96db961200dcec2b3e75` at inspection time. SHA-256 fingerprints:

| File | SHA-256 |
|---|---|
| `src/headless.c` | `a543c220a85aa851aaead2d16fa5536b62daa71bfe0bfee5768df020e92f4bb2` |
| `tests/fixtures/shared-interaction/program.s` | `231025920cac0747e7c2c927a014305e68a148c352bfed798803b0a96ac88a06` |
| `tests/fixtures/shared-interaction/encode.py` | `e0f7196e7f05d6a3032d5125251da9d79f16f968a33fe2fbf62dd555006f8fa4` |
| `include/virtuasaturn/core.h` | `3a2d40d4b4dc307746867b6131b0d379f6571f7cf48465e4463449690a044cbd` |
| `docs/api-contract.md` | `7fdd158cab462fa76fe36202df59db04338171be6d698a7ff868cb6ddeca27a7` |
| `tests/profile_contract.c` | `574c680e40199f797744dc6507d6dae9667bd2083d57fbaffbeeb95cb537dd90` |

---

_Reviewed: 2026-11-10T04:59:06Z_  
_Reviewer: gsd-code-reviewer (partial runner/profile review)_  
_Depth: deep within assigned scope_
