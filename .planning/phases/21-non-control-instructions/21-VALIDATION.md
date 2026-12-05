---
phase: "21"
slug: "non-control-instructions"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-04"
---

# Phase 21 — Validation Strategy and Execution Record

> Execution observations and the completed independent Nyquist audit are
> recorded below. Compliance is limited to the headless software behavior
> covered by the mapped tests.

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Existing CMake/CTest suite; C17; ASan/UBSan sanitizer variant |
| **Config file** | `CMakeLists.txt`, `scripts/check.py` |
| **Quick run command** | `./scripts/check.sh --headless` |
| **Full suite command** | `./scripts/check.sh --headless --sanitize` |
| **Measured runtime** | Plan 21-07 plain headless: 5.16 s; headless sanitizer: 19.38 s; tracer feedback gate: 5.18 s |

Native checks remain unauthorized and excluded. The wrapper configures AppKit
and native tests OFF, excludes automatic fixture setup, and verifies the exact
fixture-free headless selection before running it. The canonical 58-second
bound remains unchanged and does not apply to the headless checks.

## Sampling Rate

- Each plan task ran its prescribed command against the completed task changes.
- The Plan 21-07 tracer gate was also rerun after its task commit.
- Plan 21-07 Task 1 uses the existing `sh2_kernel_oracle` test; it adds no CTest
  registration or selection change.
- Plan 21-07 Task 2 runs both headless modes after its commit.
- The final plain and sanitizer gates use the same exact headless selection.
- Per-gate feedback remains bounded by 300 seconds. The registered kernel
  oracle keeps its existing 10-second CTest timeout.

## Per-Task Verification Map

Each historical row records the result already captured by that plan summary.
Plan 21-07 rows are updated from this execution's check reports after both
tasks finish.

| Plan task | Requirement | Threat ref | Observation surface | Automated command | Result |
|-----------|-------------|------------|---------------------|-------------------|--------|
| 21-01 T1: MOVT and canonical SR | ISA-03 | T-21-04, T-21-05 | `profile6_contract`, `cpu_classification_sweep` | `./scripts/check.sh --headless` | Recorded pass in [21-01-SUMMARY.md](21-01-SUMMARY.md) |
| 21-01 T2: vector harness and reset/load | ISA-01, ISA-03 | T-21-04, T-21-06 | `sh2_noncontrol_contract`, lifecycle checks | `./scripts/check.sh --headless` | Recorded pass in [21-01-SUMMARY.md](21-01-SUMMARY.md) |
| 21-02 T1: special registers and T | ISA-03 | T-21-07 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless` | Recorded pass in [21-02-SUMMARY.md](21-02-SUMMARY.md) |
| 21-02 T2: bounded special-register memory forms | ISA-03 | T-21-08 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless --sanitize` | Recorded pass in [21-02-SUMMARY.md](21-02-SUMMARY.md) |
| 21-03 T1: predecrement/post-increment transfers | ISA-01 | T-21-01, T-21-09 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless` | Recorded pass in [21-03-SUMMARY.md](21-03-SUMMARY.md) |
| 21-03 T2: displaced/indexed/GBR transfers and MOVA | ISA-01 | T-21-01, T-21-09 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless --sanitize` | Recorded pass in [21-03-SUMMARY.md](21-03-SUMMARY.md) |
| 21-04 T1: wrapping arithmetic and comparison flags | ISA-02 | T-21-02 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless --sanitize` | Recorded pass in [21-04-SUMMARY.md](21-04-SUMMARY.md) |
| 21-04 T2: logic, extension, shifts and rotates | ISA-02 | T-21-02 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless --sanitize` | Recorded pass in [21-04-SUMMARY.md](21-04-SUMMARY.md) |
| 21-05 T1: multiply forms | ISA-04 | T-21-10 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless --sanitize` | Recorded pass in [21-05-SUMMARY.md](21-05-SUMMARY.md) |
| 21-05 T2: MAC ordering and saturation | ISA-04 | T-21-03, T-21-10 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless --sanitize` | Recorded pass in [21-05-SUMMARY.md](21-05-SUMMARY.md) |
| 21-05 T3: DIV0/DIV1 steps and quotient domain | ISA-04 | T-21-11 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless --sanitize` | Recorded pass in [21-05-SUMMARY.md](21-05-SUMMARY.md) |
| 21-06 T1: byte RMW and refused writes | ISA-05 | T-21-12 | `sh2_noncontrol_contract` | `./scripts/check.sh --headless --sanitize` | Recorded pass in [21-06-SUMMARY.md](21-06-SUMMARY.md) |
| 21-06 T2: form coverage and current docs | ISA-01, ISA-02, ISA-03, ISA-04, ISA-05 | T-21-13 | `sh2_noncontrol_contract` and coverage assertions | Both headless commands | Recorded pass in [21-06-SUMMARY.md](21-06-SUMMARY.md) |
| 21-07 T1: current compiled result and historic digests | ISA-01, ISA-02, ISA-04 | T-21-14, T-21-16 | `sh2_kernel_oracle`; 17 current words; seven historic digests | `./scripts/check.sh --headless` | Pass; task gate 7.00 s, post-commit tracer gate 5.18 s; current oracle 1.14 s on tracer run |
| 21-07 T2: result failure controls and source identity | ISA-01, ISA-02, ISA-04 | T-21-14, T-21-15, T-21-16 | `sh2_kernel_incomplete_control`, `sh2_kernel_oracle`, source identity report | Both headless commands | Pass; plain 5.16 s and sanitizer 19.38 s, 41 selected tests each with zero skips/failures; source SHA-256 `87f1468fcd88462596169239f383749960479ec7b5b0b1b60a799a6433da550b`; self-test 38 controls; oracle 1.10 s plain and 1.30 s sanitized |

### Threat cross-reference

These IDs are unique within Phase 21 and refer to the threat register in the
plan that owns each mitigation: T-21-01 covers bounded transfer addresses;
T-21-02 covers defined arithmetic; T-21-04 covers canonical SR fields;
T-21-03 covers staged MAC state; and T-21-12 covers RMW refusal atomicity.
Plan 21-07 uses its separate T-21-14 (kernel/result integrity), T-21-15
(bounded admitted runner and result controls), and T-21-16 (evidence scope).
T-21-SC is the no-package-install gate, not a validation row.

## Phase Coverage Obligations

- [x] Manual-derived vectors cover Phase 21 forms that compiler output does not
  exercise, including aliases, SR flags, MAC and division-step behavior.
- [x] Public and internal contracts observe profile-6 reset/load policy and
  refused guest-state postconditions.
- [x] Successful and refused RMW paths are checked with register, flag and
  memory snapshots.
- [x] The host quotient set is fixed, uses nonzero divisors, and excludes
  `INT32_MIN / -1` from signed C division.
- [x] New contracts and sources are classified in the literal headless test
  sets and source-identity report.

The current compiled C case supplements the manual-derived coverage. Its
expected values come from the same original C source compiled on the host under
halting sanitizers. Its 308-byte target image is rebuilt twice and its emitted
mnemonics are recorded from the function body, excluding literal-pool words.
These observations do not establish hardware accuracy or native behavior.

## Manual-Only Verifications

Manual sections are the semantic source for the vectors; they are not hardware
observations. The independent audit should confirm that each cited Renesas
section applies to base SH-2 and not SH-DSP. Kernel output, deterministic image
digests and emulator comparisons establish only the exact inputs and outcomes
they observe.

## Validation Sign-Off

- [x] Every Phase 21 task has an automated check mapping.
- [x] The headless wrapper retains the exact fixture-free selection and both
  native-option OFF checks.
- [x] No watch-mode command is used.
- [x] Feedback latency remains bounded by the existing 300-second headless
  limit.
- [x] Independent Nyquist audit found every mapped ISA requirement covered by
  existing behavioral tests; `nyquist_compliant: true` is set in frontmatter.
- [x] Both post-review headless gates pass the exact 41-test selection with no
  failures or skips; no additional test files were needed.

**Audit decision:** validated 2026-12-05. ISA-01 through ISA-05 each map to
failing-capable behavioral checks. The contract runner verifies all 129
non-control forms against explicit state and memory expectations, and the
plain and sanitizer gates pass. These remain headless software observations;
they do not establish native or hardware behavior.

**Execution status:** historical task results are recorded in their summaries.
Plan 21-07's launch review is clean. Its plain and sanitizer reports both pass;
the current source identity is present and the registered oracle compared all
17 words while the historical seven digests remained unchanged. The latest
reports each contain 41 selected tests with no skips or failures. Results are
headless observations only; native and hardware behavior are not claimed.

### Post-review final gates before policy-contract closure

After review fixes WR-01..WR-03 and the clean incremental re-review, both
headless gates passed again on 2026-12-05. Each selected 41 tests, with zero
failures and zero skips. `sh2_noncontrol_contract` and `sh2_kernel_oracle`
passed in both runs.

| Mode | Overall elapsed | CTest wall | Evidence invocation |
|------|-----------------|------------|---------------------|
| Headless | 8.663764 s | 5.084338 s | `522f1677a8fe4987b8485affa7f866ce` |
| Headless sanitizer | 25.774652 s | 21.037134 s | `a3752b64dcdc4c8d829be3e2521a7c96` |
| Headless regression gate | 5.391946 s | 4.129879 s | `936e93fe7d5e4e15a52383da753248cb` |

The post-fix evidence pins `tests/kernels/noncontrol_results.c` to
`87f1468fcd88462596169239f383749960479ec7b5b0b1b60a799a6433da550b`,
`tests/sh2_noncontrol_contract.c` to
`7d2fd9afbfdce0b673174631479a8f80774edea9d47917c792e1a29d5c85bf40`, and
`tests/fixtures/sh2-noncontrol/vectors.h` to
`efa9cee55a7b72b8fbf4c0ef5d36e6d7f2efd17b53f368077ee3e7856b6af9ca` in both
modes. These are local, non-canonical headless observations; no native or
hardware behavior is claimed.

### Policy-contract gates before root-symlink closure

After adding fixture-admission and hardware-claim policy checks, plus a manual
section assertion for each executed vector, the final plain and sanitizer
headless gates passed on 2026-12-05. Both check records list 41 selected tests,
zero failures and zero skips. `sh2_noncontrol_contract` passed all 129 forms;
the kernel oracle passed for 17 current words and 116 instructions; its pure
failure self-test passed 39 controls.

| Mode | Overall elapsed | CTest wall | Evidence invocation |
|------|-----------------|------------|---------------------|
| Headless | 6.346247 s | 4.805642 s | `ec3bc97d7a884c67a21b943a736b4bb6` |
| Headless sanitizer | 21.168328 s | 19.489604 s | `953d10f276c64f0a8b5d2e1d36e774cf` |

Both non-canonical records pin `tests/kernels/noncontrol_results.c` to
`87f1468fcd88462596169239f383749960479ec7b5b0b1b60a799a6433da550b`,
`tests/sh2_noncontrol_contract.c` to
`e3ad77a23f1fce2e0b9f381a9e940a3949b048393c689001d85fa36300f2d9a8`,
`tests/qualification_evidence_contract.py` to
`f83f3748ccde79f543cd3b6c326b9247249881b6e8a9a52636aee2fdb334e923`, and
`tests/fixtures/sh2-noncontrol/vectors.h` to
`efa9cee55a7b72b8fbf4c0ef5d36e6d7f2efd17b53f368077ee3e7856b6af9ca`.
Native and installed tests were excluded; these records describe headless
software observations only and make no hardware claim.

### Final gates after root-symlink closure

After adding the root-symlink guard and regression control to fixture
admission, both authorized headless gates passed on 2026-12-05. Each final
record lists 41 selected tests, zero failures and zero skips. The
non-control contract passed all 129 forms in both modes.

| Mode | Overall elapsed | CTest wall | Evidence invocation |
|------|-----------------|------------|---------------------|
| Headless | 5.605575 s | 4.264707 s | `949f5bf316ac444ebcb0fb93532ed719` |
| Headless sanitizer | 17.757943 s | 16.469619 s | `ec885168f0574e46aa4283318b507199` |

Both final reports pin `tests/kernels/noncontrol_results.c` to
`87f1468fcd88462596169239f383749960479ec7b5b0b1b60a799a6433da550b`,
`tests/sh2_noncontrol_contract.c` to
`e3ad77a23f1fce2e0b9f381a9e940a3949b048393c689001d85fa36300f2d9a8`,
`tests/qualification_evidence_contract.py` to
`879ba74e587a6ef0eaadb0fc03a9e1189249573a5b4934b7ea96149d49ce740d`, and
`tests/fixtures/sh2-noncontrol/vectors.h` to
`efa9cee55a7b72b8fbf4c0ef5d36e6d7f2efd17b53f368077ee3e7856b6af9ca`.
The kernel oracle passed for 17 current words and 116 instructions, and its
failure self-test passed 39 controls. Native and installed tests were
excluded; these are headless software observations, not hardware evidence.

## Validation Audit 2026-12-05

| Metric | Count |
|---|---|
| Tasks mapped | 15 |
| Requirements with behavioral checks | 5 |
| Plan prohibition gaps found | 2 |
| Plan prohibition gaps resolved | 2 |
| Escalated | 0 |
| Python contract methods added inside the registered test | 4 |
| New CTest registrations | 0 |

### Final Nyquist re-audit

All five ISA requirements remain covered by the registered Phase 21 contracts.
The two plan prohibitions that previously lacked automated enforcement now map
to the already registered fixture-free headless tests:

| Obligation | Registered contract | Observable coverage | Final evidence |
|---|---|---|---|
| ISA-01: transfers | `sh2_noncontrol_contract` | Manual-derived vectors assert results, address scaling, aliases, and refusal postconditions. | Both headless modes passed; all 129 forms credited. |
| ISA-02: arithmetic and logic | `sh2_noncontrol_contract` | Boundary vectors assert results, flags, and shifts/rotates under sanitizers. | Both headless modes passed. |
| ISA-03: system registers | `sh2_noncontrol_contract`, `profile6_contract` | Vector metadata and state checks exercise SR, GBR, VBR, MACH, MACL, PR, reset, load, and MOVT. | Both headless modes passed. |
| ISA-04: multiply and divide | `sh2_noncontrol_contract`, `sh2_kernel_oracle`, `sh2_kernel_incomplete_control` | Manual vectors check arithmetic; compiled kernels and pure failure controls check current outputs and refusals. | Oracle compared 17 current words; failure self-test passed 39 controls in each mode. |
| ISA-05: read-modify-write | `sh2_noncontrol_contract` | Successful and refused byte operations check memory, registers, flags, and fault state. | Both headless modes passed. |
| Protected fixture admission | `qualification_evidence_contract` | Current Phase 21 vector and kernel trees must stay within bounded UTF-8 source/metadata types; controls reject a symlinked tree root, an unknown image suffix and an extensionless binary. | Test passed in both final headless modes. |
| Hardware-claim boundary | `qualification_evidence_contract`, `sh2_noncontrol_contract` | Known positive claim forms are rejected, direct negative wording is allowed, unrelated/double negation is controlled, and executed vectors require Renesas Rev. 5 section metadata. | Tests passed in both final headless modes. |

`qualification_evidence_contract` and `sh2_noncontrol_contract` were already
registered, included in the exact headless selection, and covered by the final
check records. The fixture check enforces root/entry symlink, file type and
bounded-text policy; it
does not establish authorship or rights. The claim scanner covers explicit
known forms and does not create hardware evidence. The existing native-launch
prohibition remains enforced by the check wrapper's fixture-free selection and
the Phase 21 launch review.
