---
phase: 21
slug: non-control-instructions
status: secured
asvs_level: 1
block_on: high
threats_open: 0
threats_closed: 17
register_rows: 23
audited_at: 2026-12-05
---

# Phase 21 Security Verification

The declared STRIDE mitigations were checked against implementation and test
evidence at ASVS level 1. All 17 distinct threats across 23 plan register rows
are closed; there are no open threats at or above the high blocking threshold.
The final plain and sanitizer headless gates passed 41 selected tests with zero
failures and zero skips. Their evidence invocations are
`949f5bf316ac444ebcb0fb93532ed719` and
`ec885168f0574e46aa4283318b507199`. This is source and software test evidence,
not a hardware security claim.

| Threat | Category | Severity | Result | Evidence |
|---|---|---:|---|---|
| T-21-01 | Denial of service | High | Closed | Width/alignment checks and full-span WorkRAM admission precede bounded bus access; edge, unmapped and wrapping cases are covered. `src/sh2.c:901,1077`; `src/core.c:855,952`; `tests/fixtures/sh2-noncontrol/vectors.h:1485,1597`. |
| T-21-02 | Denial of service | High | Closed | Wrap, carry/borrow, signed comparison and shift bounds have boundary vectors under halting sanitizers. `src/sh2.c:80,612,683,801`; `tests/fixtures/sh2-noncontrol/vectors.h:1043,1199`; `CMakeLists.txt:25`. |
| T-21-03 | Tampering | High | Closed | MAC stages architectural updates until both reads succeed; first/second refusal cases assert CPU state, memory and typed fault. `src/sh2.c:544,561,595`; `tests/fixtures/sh2-noncontrol/vectors.h:876`; `tests/sh2_noncontrol_contract.c:397`. |
| T-21-04 | Tampering | High | Closed | Masked SR/T helpers and profile-6-only MOVT are checked by profile-6 behavior and profile-4 refusal. `src/sh2.h:26`; `src/sh2.c:86,206,422`; `src/core.c:1424`; `tests/profile6_contract.c:161`. |
| T-21-05 | Repudiation | Medium | Closed | Historical record content is pinned except the permitted outcome flag; digest checks and mutation controls remain active. `.planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json:143`; `scripts/build_sh2_kernels.py:841,1584`. |
| T-21-06 | Tampering | High | Closed | New CTest is fixture-free and classified headless; the check verifies both native switches, exact selection and source identities. `CMakeLists.txt:698`; `scripts/check.py:36,59,198,346,367,463`. |
| T-21-07 | Tampering | High | Closed | All SR write paths use masking; readback vectors cover zero, all-ones and reserved-only values. `src/sh2.c:91,139,443,927`; `tests/sh2_noncontrol_contract.c:893`. |
| T-21-08 | Tampering | High | Closed | Special-register memory forms validate alignment and commit register state only after successful bus access; refusal cases cover both directions. `src/sh2.c:927,941`; `tests/fixtures/sh2-noncontrol/vectors.h:1421`. |
| T-21-09 | Tampering | High | Closed | Auto-update and indexed forms snapshot operands, preserve aliases and defer base updates until access success. `src/sh2.c:898,911,1032,1077`; `tests/fixtures/sh2-noncontrol/vectors.h:1437,1564`. |
| T-21-10 | Denial of service | High | Closed | MAC uses defined widened products, unsigned accumulator wrap and bounded saturation; boundary cases pass under sanitizers. `src/sh2.c:21,572`; `tests/fixtures/sh2-noncontrol/vectors.h:821,848`; `CMakeLists.txt:25`. |
| T-21-11 | Denial of service | High | Closed | Guest DIV1 uses a bounded unsigned recurrence; host quotient oracles exclude zero divisors and signed overflow. `src/sh2.c:48,525`; `tests/sh2_noncontrol_contract.c:787,805`. |
| T-21-12 | Tampering | High | Closed | Byte reads are bounded and read-only; write admission precedes mutation and TAS publishes T only on success. Read/final-write refusal and rollback cases are covered. `src/core.c:964,974,1220`; `src/sh2.c:767,789`; `tests/fixtures/sh2-noncontrol/vectors.h:777`; `tests/sh2_noncontrol_contract.c:1061`. |
| T-21-13 | Repudiation | Medium | Closed | Form coverage is credited after successful checked execution and decoder agreement, then compared to the full form list with documented exclusions. `tests/sh2_noncontrol_contract.c:420,446,720`; `docs/api-contract.md:815`. |
| T-21-14 | Tampering | High | Closed | Tool admission pins inputs; target images are rebuilt twice, sized and identity-checked, then compared against host-generated results. `scripts/build_sh2_kernels.py:342,541,968,1012,1074`; `tests/kernels/expected-vectors.json:147`. |
| T-21-15 | Elevation of privilege | High | Closed | Oracle launch is restricted to the headless runner with native switches off, bounded children/JSON/ticks, and refusal controls. `scripts/build_sh2_kernels.py:261,871,931,1377,1598`; `tests/kernel_runner.c:148`; `CMakeLists.txt:710`. |
| T-21-16 | Repudiation | Medium | Closed | The result record is emitted only after validation, separates current words from historical digests, and preserves branch/exception limits. `scripts/build_sh2_kernels.py:1069`; `tests/kernels/README.md:3`; `docs/api-contract.md:825`; both retained CTest reports record the current oracle pass. |
| T-21-SC | Tampering | High | Closed | The seven repeated rows describe a scope boundary. Phase 21 adds no package-install behavior; review of its CMake/check-wrapper changes found no install-path edits. Existing install declarations remain at `CMakeLists.txt:50`; new test registration is at `CMakeLists.txt:698`. |

## Threat Flags

The only summary threat flag is in `21-01-SUMMARY.md:157-159`. It maps to
T-21-06: the new test is fixture-free, headless-classified and included with
its source identities. No unregistered flags remain.

## Audit Limits

This audit verifies the phase's declared software mitigations and bounded
headless test evidence at ASVS level 1. It does not establish hardware behavior,
native behavior, or security of unmodeled firmware, discs, peripherals, hosts,
or instruction families outside this phase.
