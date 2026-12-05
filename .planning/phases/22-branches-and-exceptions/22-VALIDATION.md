---
phase: "22"
slug: "branches-and-exceptions"
status: draft
nyquist_compliant: false
wave_0_complete: false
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

## Per-Requirement Verification Map

| Task | Requirement | Observation surface and failure signal | Automated command |
|---|---|---|---|
| 22-01 T1 | EXC-01, EXC-03 | TRAPA program reaches the handler with the correct frame, vector alias and one tick | `./scripts/check.sh --headless` |
| 22-01 T2 | EXC-01 | General and slot illegal select distinct literal vectors/saved PC; each PC-writing slot encoding is covered | `./scripts/check.sh --headless` |
| 22-01 T3 | EXC-03 | Vector and either frame-write refusal preserve full CPU/frame state and repeat the terminal fault; carried tick-cap guard tested | `./scripts/check.sh --headless --sanitize` |
| 22-02 T1 | ISA-06 | BT, BF, BT/S and BF/S partition observations and obsolete profile-6 refusal replacement | `./scripts/check.sh --headless` |
| 22-02 T2 | ISA-06 | Relative, register and link latching with slot mutations and wrap/fetch boundaries | `./scripts/check.sh --headless` |
| 22-02 T3 | ISA-06 | PC-relative load decoys, typed refusal and split versus combined advance | `./scripts/check.sh --headless --sanitize` |
| 22-03 T1 | ISA-06, EXC-02, EXC-03 | RTE round-trip, restored SR in slot and complete snapshots for both refused reads | `./scripts/check.sh --headless` |
| 22-03 T2 | EXC-04 | Injected maskable entry/refusal, waiting eligibility and unchanged public availability | `./scripts/check.sh --headless` |
| 22-03 T3 | ISA-06, EXC-04 | Every no-accept family, false delayed conditional with no architectural slot, and latch lifecycle | `./scripts/check.sh --headless --sanitize` |
| 22-04 T1 | EXC-01, EXC-03 | Each 16-bit word dispatches under controlled state, and the independent decoder/legacy gates still pass | `./scripts/check.sh --headless` |
| 22-04 T2 | ORC-03 | Exact manual-vector form set with missing ID diagnostics, consumed by 22-05 T2 | `./scripts/check.sh --headless --sanitize` |
| 22-05 T1 | ORC-04 | Entire comparison set passes, and wrong/withheld controls reject through production gates | `./scripts/check.sh --headless` |
| 22-05 T2 | ORC-03, ORC-04 | Dispatch-bound form matrix, exact set and malformed/missing records, reviewed launch route | `./scripts/check.sh --headless --sanitize` |
| 22-05 T3 | ORC-03, ORC-04 | Settled paired evidence and a separately recorded independent audit disposition for every threat | `./scripts/check.sh --headless`, `./scripts/check.sh --headless --sanitize` |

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

- [ ] Every plan task maps to an automated check or an explicit Wave 0 dependency.
- [ ] Sampling continuity has no three consecutive tasks without automated verification.
- [ ] The exact fixture-free headless selection is inspected before execution.
- [ ] No native or hardware behavior is claimed.
- [ ] `nyquist_compliant: true` is set only after the independent audit.

**Approval:** pending planning and execution.
