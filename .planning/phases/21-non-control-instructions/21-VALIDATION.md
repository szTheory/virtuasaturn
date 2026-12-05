---
phase: "21"
slug: "non-control-instructions"
status: pending-audit
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-04"
---

# Phase 21 — Validation Strategy and Execution Record

> Execution observations are recorded below. The independent Nyquist audit owns
> the compliance decision and may update the audit fields after reviewing the
> completed phase evidence.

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
- [ ] Independent Nyquist audit determines compliance; `nyquist_compliant`
  remains false until that audit is complete.

**Execution status:** historical task results are recorded in their summaries.
Plan 21-07's launch review is clean. Its plain and sanitizer reports both pass;
the current source identity is present and the registered oracle compared all
17 words while the historical seven digests remained unchanged. The latest
reports each contain 41 selected tests with no skips or failures. Results are
headless observations only; native and hardware behavior are not claimed.
