---
phase: "39"
slug: "command-list-control"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-10"
---

# Phase 39 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + Python 3 `unittest` |
| **Config file** | `CMakeLists.txt` (test registration), `scripts/check.py` (headless/sanitizer selection) |
| **Quick run command** | `ctest --test-dir build/headless -R '^(command_profile_contract|profile6_contract|sprite_profile_contract|qualification_evidence_contract|process_brakes_contract)$' --output-on-failure` |
| **Full suite command** | `./scripts/check.sh --headless` |
| **Sanitizer command** | `./scripts/check.sh --headless --sanitize` |
| **Estimated runtime** | ~60 s focused/full headless; up to 300 s headless deadline (`HEADLESS_DEADLINE`); 58 s canonical non-headless bound |

---

## Sampling Rate

- **After every task commit:** Run the quick run command (focused CTest selection)
- **After every plan wave:** Run the full suite command
- **Before `/gsd-verify-work`:** Full suite must be green
- **Max feedback latency:** ~60 s focused CTest; up to 300 s for the full headless/sanitizer gate

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 39-01-01 | 01 | 1 | CMD-02, CMD-03, CMD-04 | T-39-01..T-39-05 | Jump assign, invalid link, max valid target and sequential overflow at decode; CMDLINK /8 and 0x20 alignment; decode-time next address; fetch-site bounds guard; enum ordinals 22/23/24 | unit | `cmake --build build/headless --target command_profile_contract && ctest --test-dir build/headless -R '^command_profile_contract$' --output-on-failure` | ✅ | ✅ green |
| 39-01-02 | 01 | 1 | CMD-02, CMD-03 | T-39-04..T-39-06 | Skip-next/skip-assign do not draw; END checked before JP; CMDLINK admitted only for profile 9; profile-8 preservation | unit | `cmake --build build/headless --target command_profile_contract && ctest --test-dir build/headless -R '^command_profile_contract$' --output-on-failure` | ✅ | ✅ green |
| 39-02-01 | 02 | 2 | CMD-03, CMD-04 | T-39-07, T-39-08, T-39-10 | Cap split raises LIST_EXHAUSTED for a profile-9 FETCH and GRAPHICS_LIMIT elsewhere; no `command_records` bound; profile-8 cap preservation | unit + source assertion | build+ctest as above plus `python3 -I -c "…no-command-records-bound…"` | ✅ | ✅ green |
| 39-02-02 | 02 | 2 | CMD-03, CMD-04 | T-39-09 | Docs state implemented Phase 39 behavior and the sole bound; full headless gate; focused sanitizer | docs assertion + full suite | docs `python3 -I -c "…docs-truth-up-ok…"`; `./scripts/check.sh --headless`; `./scripts/check.sh --headless --sanitize` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] Extend `tests/command_profile_contract.c` with the JP modes, target validation, decode-time advance, fault kinds and preservation cases (preferred — avoids a count cascade)
- [x] If a new test file is chosen instead: register it in `CMakeLists.txt`, add it to `scripts/check.py` `REQUIRED`/`HEADLESS`, and update the 62→63 literals in `README.md`, `tests/qualification_evidence_contract.py`, `docs/qualification.md` and `STATE.md` (not needed — the existing test was extended)

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| None | — | Every Phase 39 behavior is observable through CTest and the public fault/work-info queries | — |

*All phase behaviors have automated verification.*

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
