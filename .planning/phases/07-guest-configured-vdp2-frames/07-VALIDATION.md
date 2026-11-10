---
phase: "07"
slug: "guest-configured-vdp2-frames"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-11-10"
---

# Phase 7 — Validation Strategy

## Test Infrastructure

Existing C17 CTest contracts, Python standard-library fixture/package checks,
and `./scripts/check.sh`; sanitizer command `./scripts/check.sh --sanitize`.
Recent pre-phase observations were about 6 and 12 seconds respectively; these
are observations of the old suite, not predictions for the new renderer.

## Sampling Rate

After each code task run its focused CTest contract; after each implementation
wave run the canonical native command. Run the supported sanitizer command
after final phase code fixes. Reuse those observations through prose-only edits.

## Per-Task Verification Map

| Plan task | Wave | Automated command | Required failure signal |
|---|---|---|---|
| 07-01 task 1 | 1 | `./scripts/check.sh` | Missing guest-produced frame, wrong literal/metadata, absent CTest, legacy regression |
| 07-01 task 2 | 1 | `python3 scripts/build_sh2_tracer.py --output-dir build/native/fixtures/sh2-tracer --verify --self-test && ./scripts/check.sh` | Existing tracer admission broken, bounded guest incomplete, wrong crop/color accepted |
| 07-01 task 3 | 1 | `./scripts/check.sh && ./scripts/check.sh --sanitize` | Partial bus/copy mutation, executable device memory, chunk mismatch, unsupported stale output |
| 07-02 task 1 | 2 | `./scripts/check.sh && ./scripts/check.sh --sanitize` | Installed isolation/real pixel/negative-control regression |
| 07-02 task 2 | 2 | `git diff --check HEAD -- docs/api-contract.md docs/qualification.md` | Patch whitespace error; exact API/provenance claims additionally receive semantic review |

Each implementation task has sibling `fails_when` criteria in its plan.
The existing canonical exact registration gate must include the one new
`vdp2_frame_contract` name; the installed path retains `installed_consumer`.
Native/sanitizer observations are reused through subsequent prose-only edits.

| Requirement | Required observation | Secure behavior |
|---|---|---|
| VIDEO-02 | Original guest configures MMIO/VRAM and visible source-derived pixels | Complete aligned spans, allowlisted values, bounded backing |
| VIDEO-03 | Public copied frame metadata/payload and sentinels on refusals | Pointer/capacity admission before writes, no machine mutation |
| VIDEO-04 | Independent colors, geometry, byte order, blank/reset, unsupported modes and chunk invariance | Unsupported guest actions are explicit, old profiles unchanged |

## Wave 0 Requirements

First tracer creates `tests/vdp2_frame_contract.c` and its bounded CTest in the
same task as the public/core path; the assembled expansion reuses the existing
offline GNU builder with closed fixture selection. Keep the prior tracer's
admission/self-tests. Source-gate precondition requires the retained focused
adversarial disposition before device constants are implemented. No separate
test-only wave or human UAT is required.

## Manual-Only Verifications

Exact primary-source register/pixel admission and provenance review remain
manual semantic reasoning. Automated tests observe this implementation, not
hardware accuracy. No human UAT is needed for the raw public API.

## Validation Sign-Off

Pending executable plan and observed phase checks; independent coverage audit
will update this contract rather than adding a duplicate evidence narrative.
