---
phase: 20-cpu-seam-and-oracles
reviewed: 2026-12-04T20:33:22Z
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
  warning: 0
  info: 0
  total: 0
  necessity: 0
status: clean
---

# Phase 20: Code Review Report

**Reviewed:** 2026-12-04T20:33:22Z
**Depth:** standard  
**Files Reviewed:** 49  
**Status:** clean

## Summary

The two warnings from the initial review were re-reviewed against commits `de73f02` and `8fa9f4b`, and the branchless sign-extension follow-up `edc86ac` was checked for C17 defined behavior. The first-failure reader validates the classification fields against the profile 4 baseline. In the decoder, all actual call sites pass masked 8-bit or 12-bit fields: both casts are representable, the shifted sign contribution stays within `uint32_t`, and the signed subtraction remains in the corresponding range [-128, 127] or [-2048, 2047]. The arithmetic has no source-level data-dependent branch and introduces no correctness or evident performance risk. All reviewed files meet quality standards; no issues were found in the fixes. No builds, tests, check scripts, CTest, or project binaries were run, per the review scope.

## Narrative Findings (AI reviewer)

The prior findings WR-01 and WR-02 are resolved. No remaining findings.

---

_Reviewed: 2026-12-04T20:33:22Z_
_Reviewer: the agent (gsd-code-reviewer)_  
_Depth: standard_
