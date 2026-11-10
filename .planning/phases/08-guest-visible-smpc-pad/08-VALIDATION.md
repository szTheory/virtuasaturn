---
phase: "08"
slug: "guest-visible-smpc-pad"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-10"
---

# Phase 8 — Validation Strategy

Use existing C17 CTest/Python infrastructure with `./scripts/check.sh` and
`./scripts/check.sh --sanitize`. The single cohesive plan has three sequential
observable slices and starts only after completed Phase 7 frame support. Run
the mapped command after each slice; reuse observations through prose-only edits.

| Requirement | Required independent observation |
|---|---|
| INPUT-02 | Guest-issued INTBACK, SF/SR/OREG protocol, all active-low pad bits |
| INPUT-03 | Same cumulative input events produce equal guest state/frames across fresh instances/chunks |
| INPUT-04 | Guest-only press/hold/release memory/pixel causality; reset/no-input/unsupported/busy paths |

## Exact task map

| Task | Requirement | Automated command | Independent observation / fails when | Status |
|---|---|---|---|---|
| 08-01 Task 1 | INPUT-02, INPUT-03, INPUT-04 | `./scripts/check.sh` | Literal guest issues byte SMPC command and causes report-derived memory/pixel result; fail missing/skipped test, wrong report/pixel accepted, partial malformed write or diagnostic regression. | green |
| 08-01 Task 2 | INPUT-02, INPUT-03, INPUT-04 | `python3 scripts/build_sh2_tracer.py --output-dir build/native/fixtures/sh2-tracer --verify --self-test && ./scripts/check.sh` | Original assembled fixture, all 13 independent bit vectors, press/hold/release/no-input, full-frame/guest-state equality across fresh/uneven chunks, issue/completion edges, queue/MMIO/lifecycle refusals; fail absent input effect, accepted changed expectations or lost issue snapshot. | green; CR-01 independently confirmed |
| 08-01 Task 3 | INPUT-02, INPUT-03, INPUT-04 | `./scripts/check.sh && ./scripts/check.sh --sanitize` | Installed relocated public input-to-guest-to-pixel path, negative outcomes and profile contract; fail private/source fallback, absent observation, accepted wrong result or sanitizer error. | green |

## First-slice scaffold and continuous checks

Task 1 adds `tests/smpc_contract.c`, a bounded CTest registration and the matching
required name in `scripts/check.py`; its first public causal assertions fail
before production support. Task 2 supplies the original source-built fixture
using the existing closed offline builder selector and linker script. All new
contract assertions execute inside the canonical required test, not an optional
standalone run. Installed smoke is completed in this phase before game/native
host qualification. Existing fixture self-tests remain required.

Security coverage: complete MMIO spans/access masks, atomic invalid/busy command
handling, immutable command snapshot, bounded copied queue, overflow and refusal
sentinels, reset/reload cancellation and installed isolation. Source/manual and
provenance comparison is manual semantic review; software checks do not prove
hardware timing or content rights. No owner UAT is needed for observable software.

No frontend is added: `hasFrontendEvidence=false`, UI gate `block=false`.
No dependency/package installation is planned. Preserve completed qualification
tables; record only this phase's current observed delta. The plan's four-source
audit covers all assigned requirements and unnumbered locked context decisions.

## Sign-off

The pre-fix native/sanitizer observations were 13.949 / 34.068 seconds, with
offline fixture builder verification/self-tests passed. After the CR-01 guard
and boundary regression, canonical native and sanitizer checks passed in
11.364947 / 23.539194 seconds in the main checkout. Both ran all 18 required
tests without failure or skip, including `smpc_contract` and the relocated
`installed_consumer`, under the unchanged 58-second deadlines without retries.

The [fix report](08-REVIEW-FIX.md#cr-01-intback-can-remain-busy-at-terminal-guest-time)
records RED/GREEN evidence, atomic refusal at `UINT64_MAX-1`, the real guest
fault, last-safe completion and whole/split equality. The tested implementation
closes the missing boundary observation; the independent narrow
[code review](08-REVIEW.md) confirms the guard, complete refusal state and
last-safe whole/split observations. All mapped coverage is now closed.
Source/manual semantics remain review evidence;
no hardware timing or owner UAT is claimed.
