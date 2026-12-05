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

| Requirement | Observable behavior | Test surface | Automated command | Status |
|-------------|---------------------|--------------|-------------------|--------|
| ISA-06 | Delayed/taken and not-taken branches, slot PC-relative loads, interrupt no-accept separation, and advance partition equivalence | SH-2 contract vectors | `./scripts/check.sh --headless` | Planned |
| EXC-01 | TRAPA/general-illegal/slot-illegal vector, frame, saved PC/SR and synthetic tick; valid/invalid opcode-word coverage | SH-2 contract vectors and validity sweep | `./scripts/check.sh --headless` | Planned |
| EXC-02 | RTE restores PC/SR and exposes restored SR in the slot; refused reads preserve state | SH-2 contract vectors | `./scripts/check.sh --headless` | Planned |
| EXC-03 | Refused vector/frame access produces one typed stop without partial CPU or stack mutation | SH-2 contract vectors | `./scripts/check.sh --headless --sanitize` | Planned |
| EXC-04 | Internal acceptance refusal, documented no-accept points, and injected pending-source waiting check | Internal SH-2 contract vectors | `./scripts/check.sh --headless` | Planned |
| ORC-03 | Per-form semantic/kernel coverage report names forms without a semantic check | Contract and coverage report | `./scripts/check.sh --headless` | Planned |
| ORC-04 | Every comparison kernel agrees natively and on profile 6; wrong-expectation and withheld-kernel controls fail | Kernel builder/runner integration | `./scripts/check.sh --headless --sanitize` | Planned |

The planner must map each implementation task to these requirements and
replace the planned rows with the concrete plan task identifiers and
observation surfaces once the plan is finalized.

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
