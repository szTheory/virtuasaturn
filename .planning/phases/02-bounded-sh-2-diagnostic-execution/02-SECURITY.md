---
phase: "02"
slug: bounded-sh-2-diagnostic-execution
status: verified
threats_open: 0
asvs_level: 1
register_authored_at_plan_time: true
created: 2026-11-09
---
# Phase 2 Security Verification

Caller image/length/address/budget to serialized live core; guest instruction to bounded memory; host files to runner/tooling; evidence/provenance to reports are the trust boundaries. The source API is not a sandbox or dangling-pointer validator.

| Threat | Severity | Mitigation evidence | Disposition | Status |
|---|---|---|---|---|
| T-02-01 | high | `memory_range_valid` subtraction bounds, alignment validation before full longword access; public sentinel/refused-load tests and ASan/UBSan | mitigate | closed |
| T-02-02 | high | `vs_instance_advance` per-call4096 cap, checked total addition and sticky no-work stops; private running/wait/fault overflow test | mitigate | closed |
| T-02-03 | medium | calloc/per-instance RAM/registers; fresh load/reset clear execution; public peer isolation test | mitigate | closed |
| T-02-04 | medium | independent literal ISA/store tests plus manual-derived fixture listing; unknown opcode and atomic guest fault cases | mitigate | closed |
| T-02-01-SC | high | no packages installed; runtime libc, existing CMake/CTest and Python stdlib host tooling | mitigate | closed |
| T-02-05 | high | runner capacity+1 read, fixed finite chunk/total budgets, subprocess/CTest deadlines; source/candidate/fixture metadata reads capped with overlimit controls | mitigate | closed |
| T-02-06 | medium | independent pinned source/word/result literals, regenerated identity checks, wrong-expectation and optimized false-pass controls; no decoder helper reuse | mitigate | closed |
| T-02-07 | medium | JSON compiler/config and content hashes omit private absolute paths and personal identifiers; no protected inputs | mitigate | closed |
| T-02-08 | medium | manifest source/rebuild/toolchain/rights/expectation records; explicit local-only authority and no hardware/retail/A-V claims | mitigate | closed |
| T-02-02-SC | high | no new dependency/package installation or publication | mitigate | closed |

No accepted risks. All mitigations in the authored plan register are found in current implementation/tests. Fresh native and sanitizer canonical runs pass. Static code review found five runner/tooling defects; all were fixed and targeted controls retained before this classification. No blocking threat remains.

Installed secure-phase L1 short-circuit applies: authored plan register, all mitigations found, ASVS level1. No duplicate whole security review or deeper L2/L3 qualification is implied. Hardware/retail support, resource isolation, malicious live-pointer safety and other hosts remain outside evidence.
