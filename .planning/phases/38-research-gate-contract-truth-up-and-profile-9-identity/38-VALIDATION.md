---
phase: "38"
slug: "research-gate-contract-truth-up-and-profile-9-identity"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
# audit-milestone §5.5 distinguishes NOT-VALIDATED (draft) from PARTIAL (validated + nyquist_compliant: false) (#2117)
status: validated
nyquist_compliant: true
wave_0_complete: true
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
| 38-01-01 | 01 | 1 | BND-01 | T-38-01 | Gate record labels every fact `[S]/[O]/[I]/[U]`; policy bounds marked model policy; 8bpp and call/return out with named blockers | doc assertion (inline Python) | `python3 -I -c "…38-GATE.md token set…"` | ✅ | ✅ green |
| 38-01-02 | 01 | 1 | BND-01 | T-38-03 | Token-level assertion fails if a fact, label, citation or blocker disappears | unit | `ctest --test-dir build/headless -R '^qualification_evidence_contract$' --output-on-failure` | ✅ | ✅ green |
| 38-02-01 | 02 | 1 | BND-03 | T-38-04 | Load sensitivity measured; no time/size/tick bound raised; isolation only if reproducible | measurement + read-only assertion | `python3 -I -c "…sanitizer-record…"` (after `./scripts/check.sh --headless --sanitize`) | ✅ | ✅ green |
| 38-02-02 | 02 | 1 | BND-04 | T-38-06 | Same-cycle ordering contract is docs-only model policy with `[U]` cross-device questions | doc assertion | `python3 -I -c "…ordering-record…"` | ✅ | ✅ green |
| 38-03-01 | 03 | 2 | CMD-01 | T-38-07, T-38-08, T-38-10, T-38-11, T-38-12 | Profile 9 enum/name/query append-only; profiles 1-8 preserved; selection and evidence count cascade atomic | unit | `ctest --test-dir build/headless -R '^(command_profile_contract\|profile6_contract\|sprite_profile_contract\|qualification_evidence_contract)$' --output-on-failure` | ✅ | ✅ green |
| 38-03-02 | 03 | 2 | CMD-01, BND-02 | T-38-10 | Profiles 1-7 keep `0x13d34bad`; README, qualification delta and STATE counts match the 62-test gate | unit + doc assertion | build/run `command_profile_contract` plus `python3 -I -c "…count-literals…"` | ✅ | ✅ green |
| 38-04-01 | 04 | 3 | BND-02 | T-38-13 | Header comments name profiles 6-9 where admitted; sprite query stays profile 8 only; comments only | doc assertion | `python3 -I -c "…header-truthup…"` | ✅ | ✅ green |
| 38-04-02 | 04 | 3 | BND-02 | T-38-14, T-38-15 | Qualification `--frame` list matches the CLI; API/graphics docs additive; `process_brakes_contract` api-contract rows carry the extended profile ranges; truth-up assertions guard stale text | unit + doc assertion | `ctest --test-dir build/headless -R '^(qualification_evidence_contract\|process_brakes_contract)$' --output-on-failure && ./scripts/check.sh --headless` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `tests/command_profile_contract.c` — profile-9 enum/name/query, refusal contract and preservation assertions
- [x] `CMakeLists.txt` — register `command_profile_contract` with its own timeout
- [x] `scripts/check.py` — add the new test to `REQUIRED` and `HEADLESS` sets
- [x] `tests/qualification_evidence_contract.py` — update `len(HEADLESS)` to the new count
- [x] `.planning/phases/38-*/38-GATE.md` — the pinned fact table
- [x] `docs/qualification.md` — Phase 38 delta section

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Manual page re-read | BND-01 | Source citations must be re-read before a requirement freezes; the gate record is a planning artifact, not a runtime behavior | Re-read `p06_10`, `p06_20`, `p06_40`, `p09_10`, `p09_20`, `p09_21`, `p11_10`; record exact page/table references in `38-GATE.md` |

*The gate record's manual re-read is the only manual step; every product behavior is automated.*

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 60s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-12-10

## Validation Audit 2026-12-10

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
