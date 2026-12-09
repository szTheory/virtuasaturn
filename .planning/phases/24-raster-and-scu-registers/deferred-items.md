# Phase 24 Deferred Items

**Status: resolved.** The three failures logged during plan 24-01 execution were pre-existing working-tree/environment issues, not Phase 24 regressions. They were repaired during the Phase 24 closeout and the final tree passes the full headless gate (46 tests).

## Resolved failures

| Test | Original symptom | Resolution |
|------|------------------|------------|
| `qualification_evidence_contract` | `FileNotFoundError: .planning/phases/21-non-control-instructions/21-RESEARCH.md` after the v1.4 archive move | The test now falls back to `.planning/milestones/v1.4-phases/21-non-control-instructions/` when the live path is absent (commit `659d9d1`). |
| `direct_load_contract` | `illegal_slot_mutation_contract: mutant_compile_failed` after `src/scu.c` was added to the core | The mutant compile command now includes `src/scu.c` (commit `659d9d1`); the test passes. |
| `sh2_kernel_oracle` | `build_sh2_kernels: fail first_failure_record_missing` after the v1.4 archive move | The first-failure record path now resolves to `.planning/milestones/v1.4-phases/20-cpu-seam-and-oracles/` (commit `659d9d1`); the test passes. |

## Final state

`./scripts/check.sh --headless` passes 46 tests, 0 failed, including `scu_raster_contract`, `profile6_contract`, `sh2_noncontrol_contract`, `direct_load_contract`, `sh2_kernel_oracle` and `qualification_evidence_contract`.
