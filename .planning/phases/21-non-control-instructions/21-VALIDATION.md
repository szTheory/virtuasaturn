---
phase: "21"
slug: "non-control-instructions"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-04"
---

# Phase 21 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Existing CMake/CTest suite; C17; ASan/UBSan sanitizer variant |
| **Config file** | `CMakeLists.txt`, `scripts/check.py` |
| **Quick run command** | `./scripts/check.sh --headless` |
| **Full suite command** | `./scripts/check.sh --headless --sanitize` |
| **Estimated runtime** | ~29 seconds for both headless gates, based on Phase 20; each headless gate keeps the existing 300-second deadline |

Native checks remain unauthorized and are excluded. Keep AppKit OFF, exclude automatic fixture setup, inspect the exact selection before execution, and omit installed validators from headless-only selections as `AGENTS.md` requires. The separate 58-second canonical check bound remains unchanged; it does not apply to the headless check.

---

## Sampling Rate

- **After every task commit:** Run the relevant CPU contract and kernel-oracle checks through the explicitly classified headless route.
- **After every plan wave:** Run `./scripts/check.sh --headless` and `./scripts/check.sh --headless --sanitize`.
- **Before `$gsd-verify-work`:** Both headless gates must pass on the integrated phase.
- **Max feedback latency:** 300 seconds per headless gate, using the current project bound.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| W0-ISA-01 | Wave 0 | 0 | ISA-01 | T-21-01, T-21-03 | Width/address checks; source and base aliases are staged; refused transfers leave state unchanged | CPU contract + manual vectors + useful kernel | `./scripts/check.sh --headless` | ❌ W0 | ⬜ pending |
| W0-ISA-02 | Wave 0 | 0 | ISA-02 | T-21-02 | Defined 32-bit bit-vector arithmetic; guarded shift counts; exact SR flag results | CPU contract + host-sanitized kernel + vectors | `./scripts/check.sh --headless --sanitize` | ❌ W0 | ⬜ pending |
| W0-ISA-03 | Wave 0 | 0 | ISA-03 | T-21-04 | One canonical SR/T state; writable mask and zero profile defaults are explicit | CPU contract + vectors | `./scripts/check.sh --headless` | ❌ W0 | ⬜ pending |
| W0-ISA-04 | Wave 0 | 0 | ISA-04 | T-21-02, T-21-03 | Defined multiply, saturation and DIV1 arithmetic; staged accumulator and register updates | CPU contract + kernel comparisons + vectors | `./scripts/check.sh --headless --sanitize` | ❌ W0 | ⬜ pending |
| W0-ISA-05 | Wave 0 | 0 | ISA-05 | T-21-01, T-21-03 | Successful RMW is bounded to suitable mappings; any refused access leaves CPU and guest memory unchanged | CPU contract with state/memory snapshots and refusal controls | `./scripts/check.sh --headless --sanitize` | ❌ W0 | ⬜ pending |

*Threat references are proposed for the planner to carry into unique Phase 21 `<threat_model>` entries: T-21-01 bounds guest operands and address spans; T-21-02 prevents undefined host arithmetic; T-21-03 prevents partial architectural or memory effects; T-21-04 preserves SR field invariants under guest writes.*

---

## Wave 0 Requirements

- [ ] Add manual-derived vectors for Phase 21 forms the compiler does not emit, including same-register transfer/MAC behavior and SR flag cases.
- [ ] Add a contract for reset/load special-register defaults, SR writable-bit masking, and canonical T behavior.
- [ ] Add successful and refused RMW cases, including write refusal, second-read MAC refusal, and register/memory/flag snapshots.
- [ ] State and pin the host-quotient vector set; keep host signed division free of zero divisors and `INT32_MIN / -1`.
- [ ] Classify new tests in CMake, the `REQUIRED`/`HEADLESS` sets, and source identity lists before execution.

---

## Manual-Only Verifications

All Phase 21 guest behavior should have automated verification. Review that each public-manual claim applies to base SH-2 and not SH-DSP; record the source sections alongside vectors. This is source provenance, not a hardware observation.

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all missing verification references
- [ ] No watch-mode flags
- [ ] Feedback latency stays within 300 seconds per headless gate
- [ ] Set `nyquist_compliant: true` in frontmatter after the validation audit

**Approval:** pending
