---
phase: 20-cpu-seam-and-oracles
reviewed: 2026-12-04T20:16:14Z
depth: standard
files_reviewed: 49
files_reviewed_list:
  - CMakeLists.txt
  - include/virtuasaturn/core.h
  - scripts/build_sh2_kernels.py
  - scripts/capture_cpu_baseline.py
  - scripts/check.py
  - scripts/sh2_admission.py
  - src/core.c
  - src/sh2.c
  - src/sh2.h
  - src/sh2_decode.c
  - src/sh2_decode.h
  - tests/audio_fault_contract.c
  - tests/audio_profile_contract_runner.py
  - tests/cpu_classification_contract.py
  - tests/cpu_classify_public.c
  - tests/cpu_classify_sweep.c
  - tests/cpu_throughput_public.c
  - tests/execution_overflow.c
  - tests/fixtures/cpu-baseline/README.md
  - tests/fixtures/cpu-baseline/classification.json
  - tests/fixtures/cpu-baseline/qual01-baseline.json
  - tests/graphics_work_overflow.c
  - tests/host_audio_sink_contract.c
  - tests/illegal_slot_mutation_contract.py
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/kernel_runner.c
  - tests/kernels/README.md
  - tests/kernels/arith_logic.c
  - tests/kernels/call_chain.c
  - tests/kernels/compare_test.c
  - tests/kernels/crt0.S
  - tests/kernels/dense_switch.c
  - tests/kernels/expected-vectors.json
  - tests/kernels/host_main.c
  - tests/kernels/kernel.h
  - tests/kernels/multiply_divide.c
  - tests/kernels/narrow_memory.c
  - tests/kernels/probe/ub_probe.c
  - tests/kernels/provenance.json
  - tests/kernels/shifts_rotates.c
  - tests/launch_guard_scan.py
  - tests/profile6_contract.c
  - tests/profile_contract.c
  - tests/qualification_evidence_contract.py
  - tests/sh2_decode_dump.c
  - tests/sh2_decode_forms.py
  - tests/sh2_decode_oracle.py
  - tests/smpc_contract.c
findings:
  critical: 0
  warning: 2
  info: 0
  total: 2
  necessity: 0
status: issues_found
---

# Phase 20: Code Review Report

**Reviewed:** 2026-12-04T20:16:14Z  
**Depth:** standard  
**Files Reviewed:** 49  
**Status:** issues_found

## Summary

Reviewed the Phase 20 source and test scope at standard depth, including the SH-2 execution/decoder seam, profile 6 integration, and the build and oracle scripts. Two warnings remain: the first-failure verifier does not revalidate the classification equality claim, and decoder sign extension depends on an implementation-defined conversion. No builds, tests, check scripts, CTest, or project binaries were run, per the review scope.

## Narrative Findings (AI reviewer)

### WR-01: First-failure verification does not validate the classification claim

**Severity:** WARNING  
**File:** `scripts/build_sh2_kernels.py:758-766`  
**Issue:** `read_first_failure_record()` checks the record's top-level keys and kernel entries but never validates the `classification` object. `check_first_failure()` only compares kernel image/source digests and pinned runner outcomes. As a result, after record creation, the profile-6 and profile-4 hashes or the equality statement can be removed or changed and `--verify --runner` still accepts the record. The verifier therefore does not establish the profile 6 = profile 4 classification claim that the record documents.
**Fix:** Validate the classification object's exact keys and value types when reading it, and compare both recorded hashes against the profile 4 digest in `CLASSIFICATION_BASELINE`; reject unless the two hashes and statement match the supported equality claim.

### WR-02: Signed immediate decoding relies on an implementation-defined conversion

**Severity:** WARNING  
**File:** `src/sh2_decode.c:22-24`  
**Issue:** For a negative immediate or displacement, `(value ^ sign_bit) - sign_bit` is computed as `uint32_t`, producing a value outside the `int32_t` range. Converting that value to `int32_t` is implementation-defined in C17, so the decoder's negative fields are not fully portable across conforming C implementations, despite the project targeting a portable C core.
**Fix:** Convert the signed magnitude only after making it representable, for example: `if ((value & sign_bit) != 0U) return -(int32_t)((sign_bit << 1) - value); return (int32_t)value;`. The call sites sign-extend only 8-bit and 12-bit fields, so the negative magnitude fits in `int32_t`.

---

_Reviewed: 2026-12-04T20:16:14Z_  
_Reviewer: the agent (gsd-code-reviewer)_  
_Depth: standard_
