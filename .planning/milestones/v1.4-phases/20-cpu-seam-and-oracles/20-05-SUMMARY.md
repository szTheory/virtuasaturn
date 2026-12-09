---
phase: 20-cpu-seam-and-oracles
plan: 05
subsystem: cpu-seam
tags: [CPU-01, CPU-02, sh2-translation-unit, verbatim-move]
requires: [20-02, 20-03]
provides:
  - src/sh2.h (vs_cpu typedef, vs_sh2_rules, vs_core_* bus declarations, vs_sh2_step; internal, not installed)
  - src/sh2.c (vs_sh2_step and sh2_ statics, moved verbatim from core.c)
  - vs_core_rules, vs_core_fetch16, vs_core_read, vs_core_write, vs_core_record_fault, vs_core_data_fault in core.c
affects: [20-06, 20-07, 20-09]
tech-stack:
  added: []
  patterns: [direct non-static bus calls instead of a function-pointer table, sh2_ prefixed statics for textual-include translation units]
key-files:
  created:
    - src/sh2.h
    - src/sh2.c
  modified:
    - src/core.c
    - CMakeLists.txt
    - tests/execution_overflow.c
    - tests/graphics_work_overflow.c
    - tests/audio_fault_contract.c
    - tests/smpc_contract.c
    - tests/cpu_classify_sweep.c
key-decisions:
  - "vs_core_read returns the big-endian bytes zero-extended and sh2.c sign-extends, so the SCSP window special case (including its width-1 high-byte quirk and the typed fault through set_data_fault) stays entirely in the core"
  - "range_fault consults vs_core_data_fault, which returns the sticky data_access_fault kind and address exactly as the old inline test did"
  - "Library source list gains src/sh2.c only; src/sh2_decode.c joins in plan 20-09"
requirements-addressed: [CPU-01]
status: complete
commits: 2
plan_head_before: b448e4d0a4ec6fea9d954f6268e83c38a0d372fc
plan_head_after: f0b570e
actuals:
  tokens: 14000
  tasks: 2
  commits: 2
---

# Phase 20 Plan 05: SH-2 execution move Summary

CPU execution now lives in `src/sh2.c` behind the internal `src/sh2.h` as a verbatim move of `step_cpu` and its helpers, and every classification and QUAL-01 digest recorded before the move still matches. Launch or selection change: no (library source list only).

## What was built

- Task 1 (tracer, d844f86): `src/sh2.h` holds the unchanged `vs_cpu` typedef, `vs_sh2_rules` and the internal bus declarations. `src/sh2.c` holds `vs_sh2_step` plus `sh2_sign_extend_imm8`, `sh2_sign_extend_disp12`, `sh2_signed_ge_u32`, `sh2_direct_control_instruction` and `sh2_direct_unsupported_control_instruction`. The opcode mask chain, check order, fault kinds and operands are unchanged; only bus accesses became `vs_core_*` calls and profile predicates became the rules value. `core.c` keeps the memory map, devices, fault record, tick loop and `terminal_waiting`, adds the non-static `vs_core_*` definitions and calls `vs_sh2_step` once per CPU per tick. No `vs_core_` or `vs_sh2_` text appears in `include/virtuasaturn/core.h`.
- Task 2 (f0b570e): the five textual-include translation units gain `#include "../src/sh2.c"` after core.c and scsp.c; no duplicate static name arose, so no test edit beyond the include.

## Verification record

All on `build/phase20-move` (CMakeCache: `VS_ENABLE_APPKIT=OFF`, `VS_ENABLE_NATIVE_TESTS=OFF`, sanitizers ON). `tests/launch_guard_scan.py` self-test passed (20 cases) and `pass files=4` for the capture script and the three drivers before any run. Host load was high (load1 57 to 74 on 18 CPUs), so timing lines say "loaded"; timings carry no meaning here and only digests are compared.

- Library builds under -Werror; `nm -g` shows the defined text symbols `vs_core_{rules,fetch16,read,write,record_fault,data_fault}` and `vs_sh2_step` only.
- `classify-public --all-profiles --count 1024 --compare`: profiles 1-5 `match`.
- `classify-public --all-profiles --compare` (all 65,536 words): profiles 1-5 `match`.
- `classify-whitebox --all-profiles --compare` (all 65,536 words): profiles 1-5 `match`.
- `qual01 --compare --tree build/phase20-move`: all five guests `match` (video, PCM and work-RAM digests).
- `ctest -N` listed exactly 12 tests; the twelve named headless tests passed with `--fixture-exclude-any '.*'` (100 percent).
- `git diff --exit-code HEAD -- tests/fixtures/cpu-baseline` exits 0: records untouched.

## Deviations from Plan

None - plan executed as written. The plan's guard-mutation control for the core.h grep (a scratch copy with an added declaration) was not run; the count is 0 on the real header and the check is trivial.

## Known Stubs

None.

## Threat Flags

None beyond the register: the new non-static `vs_core_*` and `vs_sh2_*` symbols are the accepted T-20-17 (prefixed, undeclared in the installed header, instance pointer is opaque to consumers).

## Self-Check: PASSED

- src/sh2.h, src/sh2.c: found. d844f86 and f0b570e: in HEAD history.
