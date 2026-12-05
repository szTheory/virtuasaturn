---
phase: 22
slug: branches-and-exceptions
status: secured
asvs_level: 1
block_on: high
threats_open: 0
threats_closed: 4
register_rows: 4
audited_at: 2026-12-05
---

# Phase 22 Security Verification

The four declared threats were checked against the implementation at ASVS
level 1. Three mitigations are present; the low-severity toolchain risk is
accepted and recorded below. There are no open threats at or above the high
blocking threshold.

The reviewed trace/companion route ran in the fixture-free sanitized headless
selection. `sh2_kernel_oracle` passed and produced `oracle-coverage.json` with
142 forms, 142 manual vectors, 90 dispatched forms, and no forms without
semantic checks. The plain headless check passed. The full sanitized headless
check failed only because the existing `original_graphics_game_contract`
exceeded its 10-second timeout at 10.12 seconds; all other selected tests
passed. These are noncanonical software results, not hardware or timing
qualification.

| Threat ID | Category | Severity | Disposition | Evidence |
|---|---|---:|---|---|
| T-22-12 | Tampering / repudiation | High | Mitigate — closed | The builder enforces exact kernel sets, typed results, trace IDs, semantic inventory, and batch/trace agreement (`scripts/build_sh2_kernels.py:106-188, 1105-1186, 1208-1224, 1309-1360`). Negative controls cover missing kernels, changed words, malformed results, and trace IDs (`scripts/build_sh2_kernels.py:1648-1714`). The runner records forms only when a one-tick slice consumed an instruction (`tests/kernel_runner.c:170-196`). The headless report records 142 manual vectors, 90 dispatched forms, and zero missing forms. |
| T-22-13 | Denial of service / tampering | High | Mitigate — closed | The runner must resolve to an approved headless executable with native switches off, and the companion must be its exact sibling (`scripts/build_sh2_kernels.py:1007-1057, 1067-1102`). Children use fixed argv, `shell=False`, bounded output, dedicated process groups, and cleanup (`scripts/build_sh2_kernels.py:393-455, 1130-1145`). The registered verify route sets a shared 7-second child deadline inside the unchanged 10-second CTest timeout (`scripts/build_sh2_kernels.py:100-103, 2058-2077`; `CMakeLists.txt:718-724`). The final code review also confirmed that both executable paths are admitted before the previous report can be cleared (`scripts/build_sh2_kernels.py:2058-2067`). The headless selector uses its literal allowlist and excludes fixtures (`scripts/check.py:47-59, 198-205`). |
| T-22-14 | Information disclosure | Medium | Mitigate — closed | The comparison kernels are project-authored sources; their source and image identities are checked during rebuilds (`scripts/build_sh2_kernels.py:1260-1305`; `tests/kernels/provenance.json`). GCC archive identity and signing-key details are recorded in `tests/kernels/provenance.json:5-21`; the compiler trial records the signature check (`.planning/research/v1.4-scope/COMPILER-TRIAL.md:7-9`). Build products are confined to ignored `build/` (`.gitignore:1`; `scripts/build_sh2_kernels.py:341-359, 638-675`), and the recipe excludes linked binaries and archives from committed artifacts (`tests/kernels/README.md:94-118`). |
| T-22-SC | Toolchain | Low | Accept | The accepted policy uses the existing pinned local GCC/binutils and host sanitizer recipe, and reports missing prerequisites as incomplete (`22-05-PLAN.md:145`; `scripts/build_sh2_kernels.py:470-535, 2060-2062`). The residual is explicit: GMP/MPFR/MPC provenance is unknown and recorded as such (`tests/kernels/provenance.json:18, 336`; `.planning/research/v1.4-scope/COMPILER-TRIAL.md:9`). This is accepted for the bounded local software oracle; the record does not claim complete supply-chain authentication or permit redistribution of generated binaries. |

## Cross-cutting source checks

- Guest memory spans use bounded full-range checks; instruction and tick
  arithmetic uses defined unsigned wrap and counter-overflow preflight
  (`src/core.c:264-270, 855-859, 1220-1246, 1645-1665`; `src/sh2.c:984-1025`).
- Exception entry preflights both frame writes and the vector read before
  committing memory or CPU state (`src/core.c:1529-1593`; `src/sh2.c:416-436`).
  `RTE` stages both reads before changing PC, SR, or R15 (`src/sh2.c:1030-1046`).
  Refusals become typed terminal faults (`src/sh2.c:1280-1291`).
- Execution uses the canonical decoder (`src/sh2.c:490`); unmatched words map to
  `VS_SH2_FORM_INVALID` (`src/sh2_decode.c:451-454`).
- The interrupt-entry seam is private and test-injected
  (`src/sh2.h:61-65`; `src/sh2.c:439-457`). Production waiting passes injected
  level zero and has no production interrupt source or wake path
  (`src/core.c:1641-1643, 1675-1677`). Profile 6 remains publicly unavailable
  for interrupts and unqualified for hardware timing (`include/virtuasaturn/core.h:144-146`;
  `tests/profile6_contract.c:45-47`).

## Threat Flags

The 22-05 implementation adds no unregistered threat surface: its trace child,
companion launch, bounded receipts, and build-only report are covered by
T-22-12 and T-22-13 above. No new network, native application, installed
consumer, or rights-bearing input path was added.

## Audit Limits

The headless runs and report establish software behavior only. They do not
establish Saturn hardware behavior or timing. The sanitized full-suite timeout
is the previously documented load-sensitive
`original_graphics_game_contract` timeout; it did not cause a failure in the
SH-2 oracle or the other selected tests. No timeout was changed and no full
sanitizer suite was repeated.
