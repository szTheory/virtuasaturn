# Phase 24 Deferred Items

Out-of-scope failures discovered during plan 24-01 execution. None are caused by the
Phase 24 changes; they are pre-existing in the working tree or environment. Per the
executor scope boundary they are logged here, not fixed.

## Pre-existing headless gate failures

| Test | Symptom | Cause | Disposition |
|------|---------|-------|-------------|
| `qualification_evidence_contract` | `FileNotFoundError: .planning/phases/21-non-control-instructions/21-RESEARCH.md` | v1.4 milestone archive commit `128aa65` moved Phase 21 to `.planning/milestones/v1.4-phases/21-non-control-instructions/`; the contract still reads the old path (line 1667) | Out of scope for 24-01. The archived directory contains all four required files, so a one-line path update restores the test. |
| `direct_load_contract` | `illegal_slot_mutation_contract: mutant_compile_failed` | No `sh-elf-gcc` SH-2 toolchain on PATH; the trial compiler lives in an ignored `build/` tree that was cleaned | Out of scope: plan 24-01 forbids a compiler run or new dependency. |
| `sh2_kernel_oracle` | `build_sh2_kernels: fail first_failure_record_missing` | Same missing SH-2 toolchain | Same as above. |

## Not affected

`scu_raster_contract`, `profile6_contract` and `sh2_noncontrol_contract` all pass, and the
full-tree headless build succeeds, including the seven textual-`core.c` tests that now
include `../src/scu.c`.
