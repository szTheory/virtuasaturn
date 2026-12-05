---
phase: "22"
slug: "branches-and-exceptions"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-05"
---

# Phase 22 — Validation Strategy

> Validation is limited to the profile-6 software behavior covered by the
> headless contracts, kernel runner, and reports. No hardware or native claim
> is made.

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Existing CMake/CTest suite, C17 contracts, Python kernel tooling |
| **Config file** | `CMakeLists.txt`, `scripts/check.py` |
| **Quick run command** | `./scripts/check.sh --headless` |
| **Full suite command** | `./scripts/check.sh --headless` |
| **Sanitizer command** | `./scripts/check.sh --headless --sanitize` |
| **Feedback bound** | Existing 300-second headless check limit per mode |

## Sampling Rate

- Run the focused contract or builder check after each task, using the exact
  fixture-free headless selection.
- Run `./scripts/check.sh --headless` after each plan wave.
- Run `./scripts/check.sh --headless --sanitize` for memory and arithmetic
  coverage and at the phase gate.
- Keep AppKit and native tests OFF. Exclude automatic fixture setup with
  `--fixture-exclude-any '.*'`, inspect `ctest -N`, and omit installed
  validators from headless selections.
- Never use `--native`, an AppKit runner, or CTest on an AppKit-ON tree.

## Per-Task and Requirement Verification Map

| Task | Requirement | Behavioral observation | Recorded result |
|---|---|---|---|
| 22-01 T1 | EXC-01, EXC-03 | `sh2nc_run_trapa_exceptions`: literal TRAPA frame/vector, alias case, handler marker, dispatch tick and refusal behavior | PASS in the plain and sanitized `sh2_noncontrol_contract` target |
| 22-01 T2 | EXC-01 | `sh2nc_run_illegal_exceptions`: vector 4/6, saved PC, branch/control/trap slot cases, no forbidden slot effects | PASS in the plain and sanitized `sh2_noncontrol_contract` target |
| 22-01 T3 | EXC-03 | `sh2nc_run_exception_refusals` and `sh2nc_run_scsp_tick_cap`: exact typed refusal, unchanged snapshots/bytes, repeated terminal result, max/max+1 and `UINT64_MAX` | PASS in the sanitized `sh2_noncontrol_contract` target |
| 22-02 T1 | ISA-06 | `sh2nc_run_conditional_branches`: taken/false BT/S and BF/S across instruction boundaries, plus legacy refusal | PASS in the plain and sanitized contract target |
| 22-02 T2 | ISA-06 | `sh2nc_run_register_branches`: literal branch/call/return targets, link values, source mutation and fetch-boundary behavior | PASS in the plain and sanitized contract target |
| 22-02 T3 | ISA-06 | `sh2nc_run_pc_relative_slots` and `sh2nc_check_partition_equivalence`: target-relative MOV.W/MOV.L, bounded refusals and split/combined advances | PASS in the sanitized contract target |
| 22-03 T1 | EXC-02, EXC-03 | `sh2nc_run_rte_cases`: trap/handler/RTE/slot/continuation, restored SR and separate first/second read refusals | PASS in the plain and sanitized contract target |
| 22-03 T2 | EXC-04 | `sh2nc_run_interrupt_entry`, refusal, fault and waiting observations: injected entry, mask/range/health gates, sticky wait and public unavailability | PASS in the plain and sanitized contract target |
| 22-03 T3 | ISA-06, EXC-04 | `sh2nc_run_interrupt_inhibit_cases`: delayed branches, false conditionals, transfer families, chaining, refusal, and release | PASS in the sanitized contract target |
| 22-04 T1 | EXC-01, EXC-03 | `sh2nc_run_word_sweep`: every 16-bit word dispatched once; valid behavior, exact invalid/TRAPA vector and frame, guards, counters; separate decoder and profile 1–5 checks | PASS in plain and sanitized headless records: 53,752 valid + 11,784 invalid = 65,536; decoder and legacy checks passed |
| 22-04 T2 | ORC-03 | Successful literal/manual assertions produce the exact canonical form list; `--report-forms` is consumed by the oracle builder | PASS: 142/142 forms in both generated reports; no missing semantic form |
| 22-05 T1 | ORC-04 | `sh2_kernel_oracle` compares every admitted kernel against fresh sanitized host expectations; negative controls check wrong words and withheld results | PASS: all 8 kernels × 17 words; builder self-test reports 40 passing controls |
| 22-05 T2 | ORC-03, ORC-04 | Trace is tied to consumed guest dispatches; report checks exact form/kernel sets, malformed/duplicate IDs and semantic inventory | PASS: 8 `KernelResultSetTests`, 40 builder controls, both oracle targets and reports |
| 22-05 T3 | Phase security and final evidence | Independent launch review and threat audit; paired headless checks and report evidence | WARNING: plain suite PASS and sanitizer SH-2 targets PASS; full sanitizer wrapper has one unrelated graphics timeout, detailed below |

The registered CTest target `sh2_noncontrol_contract` runs the above SH-2
behavior cases from `main`; the separate `--report-forms` invocation runs the
same literal semantic assertions before emitting JSON. Plan 22-05's
`sh2_kernel_oracle` runs the comparison, trace, and report gates. The
implementation and public API were not changed during this audit, and no new
test file was needed because each planned behavior already has a failing
behavioral assertion.

### Recorded headless evidence and caveat

- `./scripts/check.sh --headless` passed the 41-test headless allowlist. The
  actual SH-2 contract and kernel-oracle entries passed in
  `build/headless/Testing/Temporary/LastTest.log`.
- Both build caches record `VS_ENABLE_APPKIT=OFF` and
  `VS_ENABLE_NATIVE_TESTS=OFF`. `scripts/check.py` verifies the filtered CTest
  registry against its literal allowlist and uses
  `--fixture-exclude-any '.*'`; installed validators remain excluded.
- `./scripts/check.sh --headless --sanitize` did **not** pass as an aggregate:
  `original_graphics_game_contract` hit its existing child timeout at 10.12 s.
  In that same run, `sh2_noncontrol_contract` passed (0.34 s) and
  `sh2_kernel_oracle` passed (3.61 s), comparing all eight kernels and emitting
  the 142-form report. The isolated graphics pass and the timeout are retained
  in the existing Phase 22 deferred record and security audit. This audit did
  not rerun the failed full sanitizer suite or change its timeout.

The aggregate sanitizer caveat is outside Phase 22's SH-2 behavior targets;
the requirement map is Nyquist-complete because each in-scope behavior target
passed. It is not evidence that the full sanitizer suite is green.

## Multi-source coverage audit

| Source | Item | Plans | Status |
|--------|------|-------|--------|
| GOAL | Every valid integer encoding executes and every invalid one vectors on profile 6; semantic and compiled-C evidence agree | 22-01 through 22-05 | Covered |
| GOAL | Delayed slots, latched target, partition equivalence, typed failure, RTE, limited interrupt seam and independent security audit | 22-01 through 22-03, 22-05 T3 | Covered |
| REQ | ISA-06 | 22-02, 22-03 T1/T3 | Covered |
| REQ | EXC-01 | 22-01, 22-02, 22-04 T1 | Covered |
| REQ | EXC-02 | 22-03 T1 | Covered |
| REQ | EXC-03 | 22-01, 22-03 T1, 22-04 T1 | Covered |
| REQ | EXC-04 | 22-03 T2/T3 | Covered |
| REQ | ORC-03 | 22-04 T2, 22-05 T2/T3 | Covered |
| REQ | ORC-04 | 22-05 T1–T3 | Covered |
| RESEARCH | Canonical decode, unsigned/PC-coordinate arithmetic, proper slot legality and independent acceptance state | 22-01 through 22-04 | Covered |
| RESEARCH | Private bounded shared admission, transactional stack/vector read/write and operand refusal, correct access order and aliasing | 22-01, 22-03 T1/T2 | Covered |
| RESEARCH | Typed faults, dispatch budget guard, profile 1–5 fidelity, unchanged public ABI and headless-only validation | 22-01 through 22-05 | Covered |
| RESEARCH | Full-word sweep under safe deterministic setup, separate per-form postconditions, and manual/host identities | 22-04 | Covered |
| RESEARCH | All-kernel closure, two failure controls, provenance, incomplete states, original data, phase budgets and source limits | 22-05 | Covered |
| CONTEXT | D-01 | 22-02 T1, 22-03 T3 | Covered |
| CONTEXT | D-02 | 22-01 T1/T3 | Covered |
| CONTEXT | D-03 | 22-01 T1–T3 | Covered |
| CONTEXT | D-04 | 22-03 T2/T3 | Covered |
| CONTEXT | D-05 | 22-04 T2, 22-05 T1/T2 | Covered |
| CONTEXT | D-06 | 22-02 T3 | Covered |
| CONTEXT | D-07 | 22-01 T1/T2 | Covered |
| CONTEXT | D-08 | 22-03 T1 | Covered |
| CONTEXT | D-09 | 22-03 T3 | Covered |

Discovery used existing Phase 22 research and the tracked pattern analogs. No
new tool, dependency, external API, database or UI surface is needed. The
research sketch's reversed frame offsets are superseded by D-07 and the CPU
manual. The target-relative load fields remain unsigned even though the branch
displacements are signed. These corrections are stated in the relevant plans.
Actual interrupt sources, controller, wake/resume, address-error delivery and
hardware qualification are outside the phase boundary.

Five execution waves follow source dependencies. Exception-entry tests establish
the common bus and invalid-slot path, then branch and slot tests establish the
latched transition. RTE and acceptance build on those CPU paths. The complete
execution sweep produces the exact manual inventory used by the final report.
The shared CPU and test files and fixed check trees also require serialization.

### Spec-less probe reconciliation

All 23 unresolved edge items appear as flagged rows in 22-01 (8), 22-02 (5),
22-03 (3, including EXC-04's unclassified row), and 22-05 (7). The probe
resolved zero items. These generic prompts grant no additional product behavior.

Prohibition recall considered unintended fixture sources and evidence claims,
public interrupt behavior, native launch, ordering/aliasing, arithmetic and
partial state, malformed outputs and path handling. Precision dropped routine
correctness (ordering, bounds, representation, atomicity and schema hygiene).
Canonical launch confinement and input validation are referred to the independent
phase security audit. The retained items are the project's original-fixture
rights boundary in 22-01, the internal-only interrupt boundary in 22-03, and
the software-evidence and explicit native-authority boundaries in 22-05.
Each is flagged without a fabricated check descriptor. Retained bespoke
prohibitions for ISA-06, EXC-02 and EXC-03 are empty.

## Wave 0 Requirements

Existing CMake/CTest and kernel infrastructure covers the phase. No framework
installation or dependency is required. The contract vectors, opcode sweep,
coverage report, and kernel controls are implementation deliverables, not
separate test-infrastructure setup.

## Manual-Only Verifications

Manual sections provide the semantic source for vectors but are not runtime
observations. All phase behaviors must have automated checks; no manual-only
verification substitutes for a contract or kernel observation.

## Validation Sign-Off

- [x] Every plan task maps to an automated check or an explicit Wave 0 dependency.
- [x] Sampling continuity has no three consecutive tasks without automated verification.
- [x] The check path validates the literal fixture-free headless selection before execution.
- [x] No native or hardware behavior is claimed.
- [x] Independent security and launch-safety dispositions are recorded in `22-SECURITY.md`.

**Audit result:** Nyquist-compliant for Phase 22 requirements. All in-scope SH-2
contract and kernel-oracle targets passed in the recorded plain and sanitized
runs. The sanitized aggregate remains warning-only because the unrelated
`original_graphics_game_contract` child exceeded its existing 10-second limit;
see “Recorded headless evidence and caveat.” No new tests or implementation
changes were needed, and no user action is required for this phase validation.

## Validation Audit 2026-12-05

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
