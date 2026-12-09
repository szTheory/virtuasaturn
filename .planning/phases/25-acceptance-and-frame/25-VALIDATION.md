---
phase: "25"
slug: "acceptance-and-frame"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-09"
---

# Phase 25 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + CMake; C17 contracts; Python 3.14.4 check scripts |
| **Config file** | `CMakeLists.txt`; `scripts/check.py`; `tests/qualification_evidence_contract.py` |
| **Quick run command** | `ctest --test-dir build/headless -R '^(scu_raster_contract\|profile6_contract\|sh2_noncontrol_contract)$' --output-on-failure --no-tests=error` |
| **Full suite command** | `./scripts/check.sh --headless` |
| **Estimated runtime** | ~10 seconds targeted; ~8 seconds full headless |

---

## Sampling Rate

- **After every task commit:** Run the quick command above.
- **After every plan wave:** Run `./scripts/check.sh --headless`.
- **Before `/gsd-verify-work`:** Full headless suite must be green; focused sanitizer reported.
- **Max feedback latency:** 30 seconds.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 25-01-T1 | 01 | 1 | INT-01 | T-25-01 | Acceptance only when level > SR I3-I0; frame SR at SP+4, PC at SP; I=level; handler VBR+4n; no delay slot | unit | `ctest --test-dir build/headless -R '^scu_raster_contract$' --output-on-failure --no-tests=error` | ✅ extend | ⬜ pending |
| 25-01-T2 | 01 | 1 | INT-01 | T-25-02 | RTE resumes the exact saved PC and restores SR/SP | unit | same | ✅ extend | ⬜ pending |
| 25-02-T1 | 02 | 2 | INT-02 | T-25-03 | No acceptance in a delayed-branch slot or after LDC/STC/LDS/STS; not-taken BT/S/BF/S inhibit; next eligible accepts | unit | same | ✅ extend | ⬜ pending |
| 25-03-T1 | 03 | 3 | INT-04 | T-25-04 | Acceptance costs one tick and zero instructions; IST clear-one prevents re-entry; a simultaneous source survives | unit | same | ✅ extend | ⬜ pending |
| 25-03-T2 | 03 | 3 | Preservation | — | Profiles 1-5 digests and profile-6 exception words byte-identical; headless count stays 44 | regression | `./scripts/check.sh --headless` | ✅ existing | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `tests/scu_raster_contract.c` — add the acceptance/frame, inhibit/slot, accounting and IST-clear cases; register them from `main`.
- [ ] `docs/api-contract.md` — update the production-delivery sentences and add a "Profile 6 interrupt acceptance (Phase 25)" subsection.
- [ ] `docs/qualification.md` — add a Phase 25 delta; update the Phase 24 "Unobserved" bullet and the closing seam sentence; add a cost row.
- [ ] No CMake/check.py change: `scu_raster_contract` is already registered and in `REQUIRED`/`HEADLESS`; `len(HEADLESS) == 44` stays.
- [ ] No framework install, no fixture builder, no compiler run.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Hardware acceptance timing and priority | INT-01/02 | No hardware access; synthetic policy only | Not a phase behavior; labelled unobservable in the qualification record. |
| IST clear/drop on acceptance | INT-04 | Model policy; no primary source | The contract pins the policy and its mutant; hardware remains unobserved. |
| Not-taken BT/S and BF/S hardware rule | INT-02 | No hardware access; literal-reading policy | The contract pins the model policy; hardware remains unobserved. |

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 30s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
