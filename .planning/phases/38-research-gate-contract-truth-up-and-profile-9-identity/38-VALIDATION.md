---
phase: "38"
slug: "research-gate-contract-truth-up-and-profile-9-identity"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
# audit-milestone §5.5 distinguishes NOT-VALIDATED (draft) from PARTIAL (validated + nyquist_compliant: false) (#2117)
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-10"
---

# Phase 38 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + Python 3 `unittest` |
| **Config file** | `CMakeLists.txt` (test registration), `scripts/check.py` (headless/sanitizer selection) |
| **Quick run command** | `ctest --test-dir build/headless -R '^(command_profile_contract|profile6_contract|sprite_profile_contract|qualification_evidence_contract)$' --output-on-failure` |
| **Full suite command** | `./scripts/check.sh --headless` |
| **Sanitizer command** | `./scripts/check.sh --headless --sanitize` |
| **Estimated runtime** | ~60 s headless; ~58 s canonical sanitizer deadline |

---

## Sampling Rate

- **After every task commit:** Run the quick run command (focused CTest selection)
- **After every plan wave:** Run the full suite command
- **Before `/gsd-verify-work`:** Full suite must be green
- **Max feedback latency:** ~60 seconds

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 38-01-01 | 01 | 1 | BND-01 | — | Gate record labels every fact `[S]/[O]/[I]/[U]`; no unlabelled unknown | doc assertion | `grep -E '^\\| .*\\| \\[(S/O/I/U)\\]' .planning/phases/38-*/38-GATE.md` | ❌ W0 | ⬜ pending |
| 38-02-01 | 02 | 1 | CMD-01 | — | Profile 9 enum/name/query append-only; profiles 1-8 preserved | unit | `ctest --test-dir build/headless -R '^(command_profile_contract|profile6_contract|sprite_profile_contract)$' --output-on-failure` | ❌ W0 | ⬜ pending |
| 38-02-02 | 02 | 1 | CMD-01 | — | Headless count literal matches the registered set | unit | `ctest --test-dir build/headless -R '^qualification_evidence_contract$' --output-on-failure` | ✅ | ⬜ pending |
| 38-03-01 | 03 | 2 | BND-02 | — | Truth-up is docs/comments only; no behavior change | unit | `./scripts/check.sh --headless` | ✅ | ⬜ pending |
| 38-04-01 | 04 | 2 | BND-03 | — | Sanitizer trigger measured; no bound raised; isolation only if reproducible | measurement | `./scripts/check.sh --headless --sanitize` | ✅ | ⬜ pending |
| 38-05-01 | 05 | 2 | BND-04 | — | Same-cycle ordering contract is docs-only | doc assertion | `grep -n 'same-cycle\\|model policy' docs/qualification.md` | ✅ | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `tests/command_profile_contract.c` — profile-9 enum/name/query, refusal contract and preservation assertions
- [ ] `CMakeLists.txt` — register `command_profile_contract` with its own timeout
- [ ] `scripts/check.py` — add the new test to `REQUIRED` and `HEADLESS` sets
- [ ] `tests/qualification_evidence_contract.py` — update `len(HEADLESS)` to the new count
- [ ] `.planning/phases/38-*/38-GATE.md` — the pinned fact table
- [ ] `docs/qualification.md` — Phase 38 delta section

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Manual page re-read | BND-01 | Source citations must be re-read before a requirement freezes; the gate record is a planning artifact, not a runtime behavior | Re-read `p06_10`, `p06_20`, `p09_10`, `p09_21`, `p11_10`; record exact page/table references in `38-GATE.md` |

*The gate record's manual re-read is the only manual step; every product behavior is automated.*

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 60s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
