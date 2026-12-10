---
phase: "40"
slug: "per-sprite-priority"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-10"
---

# Phase 40 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + Python 3 `unittest` |
| **Config file** | `CMakeLists.txt`, `scripts/check.py` |
| **Quick run command** | `ctest --test-dir build/headless -R '^(command_profile_contract|sprite_profile_contract|profile6_contract|qualification_evidence_contract|process_brakes_contract)$' --output-on-failure` |
| **Full suite command** | `./scripts/check.sh --headless` |
| **Sanitizer command** | `./scripts/check.sh --headless --sanitize` |
| **Estimated runtime** | ~60 s focused/full headless; up to 300 s `HEADLESS_DEADLINE`; 58 s canonical non-headless |

---

## Sampling Rate

- **After every task commit:** Run the quick run command
- **After every plan wave:** Run the full suite command
- **Before `/gsd-verify-work`:** Full suite must be green
- **Max feedback latency:** ~60 s focused CTest

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 40-01-01 | 01 | 1 | PRS-01, PRS-02 | T-40-01..T-40-04 | SPTYPE 0/1 admitted, 2-F fault; PR bits extracted per type; PRISA-PRISD fields admitted; profiles 1-8 keep SPCTL/masks | unit | focused ctest as above | ✅ | ⬜ pending |
| 40-01-02 | 01 | 1 | PRS-03, PRS-04 | T-40-05..T-40-08 | Per-pixel selected priority vs NBG0; larger wins; tie to sprite; 0 transparent; literal above/below/tie/zero frames | unit | `ctest --test-dir build/headless -R '^command_profile_contract$' --output-on-failure` | ✅ | ⬜ pending |
| 40-02-01 | 02 | 2 | PRS-01..04 | T-40-09 | Docs state the implemented priority contract and the model-policy PR carrier; query comment updated | docs assertion + full suite | `./scripts/check.sh --headless` | ✅ | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] Extend `tests/command_profile_contract.c` with the priority cases (preferred — avoids a count cascade)
- [ ] If a new test is chosen: register it, add it to `scripts/check.py`, and update the 62→63 literals

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| None | — | Every Phase 40 behavior is observable through CTest and the public query | — |

*All phase behaviors have automated verification.*

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 60s
- [ ] `nyquist_compliant: true` set after validate-phase

**Approval:** pending
