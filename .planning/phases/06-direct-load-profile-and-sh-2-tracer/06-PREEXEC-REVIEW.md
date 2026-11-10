# Phase 6 Plan Review — Revision 1

## VERIFICATION PASSED

**Phase:** Direct-load Profile and SH-2 Tracer  
**Plans:** 3; six tasks total  
**Review type:** Pre-execution plan review only. No implementation tests were run.

The roadmap still assigns Phase 6 `PROF-03`, `LOAD-01`, `CORE-05`, and `CORE-06`, and all three plans claim those requirements. The split preserves the goal and acceptance scope: 06-01 establishes the profile, literal public path, and pinned-tool fixture admission; 06-02 implements and tests the full generic CPU/bus, delay-slot, refusal, and time contract; 06-03 adds headless evidence, failure controls, and canonical native/sanitizer qualification. The requirements, original guest flow, source/map admission, and legacy behavior checks remain covered.

The plans retain the researched boundaries: a single 1 MiB WorkRAM-H backing with only canonical and cache-through 1 MiB spans, a 64 KiB image cap, top 64 KiB stack, and entry `0x06004000`; no 32 MiB mirroring guess. PC-relative loads and SLEEP in delay slots are typed unsupported, distinct from the illegal branch-in-slot fault. Guest results go through the generic decoder; time remains synthetic. Firmware, protected content, owner hardware/files, publication, and hardware-accuracy claims remain outside scope.

## Structure and scope

| Plan | Wave / dependency | Tasks | Files | Estimate / budget |
|---|---|---:|---:|---|
| 06-01 | 1 / none | 2 | 9 | 22,000 / 100,000 tokens |
| 06-02 | 2 / 06-01 | 1 | 5 | 14,000 / 100,000 tokens |
| 06-03 | 3 / 06-02 | 3 | 8 | 18,000 / 100,000 tokens |

All three plan-structure queries returned valid with no errors or warnings; each task has files, action, verify, and done fields. Dependencies are sequential and acyclic. The split closes the previous scope warning: no plan reaches the 10-file warning threshold. Estimates remain low confidence, but each is below budget and the task/file counts are within their targets.

## Prior findings and supplied probes

- **Missing selected CTest names — closed.** Each multi-name batch now first runs bounded Python standard-library code that obtains `ctest --show-only=json-v1`, parses the registered names, asserts every command-line required name exists exactly once, then runs the matching CTest selection. Its required-name arguments match the subsequent regex. This catches a missing single registration even when other selected tests exist. The validation artifact also records positive and missing-one guard controls; the assertion's set-difference and uniqueness checks independently establish the relevant property. The prior warning is withdrawn.
- **Plan scope — closed.** The revised file counts are 9, 5, and 8; the prior 12-file warning no longer applies.
- **Path probe:** all six commands are `not_applicable`, with no analyzer verdict. This is not treated as path resolution.
- **Failing-direction probe:** all six commands are `ok`, severity `none`.

No remaining blocker, warning, or advisory was found in this focused revision check. Implementation, CTest execution, and independent implementation/security review remain future planned work; this result establishes plan coverage only.
