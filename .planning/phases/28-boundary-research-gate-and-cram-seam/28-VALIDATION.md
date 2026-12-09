---
phase: "28"
slug: "boundary-research-gate-and-cram-seam"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
# audit-milestone §5.5 distinguishes NOT-VALIDATED (draft) from PARTIAL (validated + nyquist_compliant: false) (#2117)
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-09"
---

# Phase 28 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest via CMake; `scripts/check.py` orchestrates the headless gate |
| **Config file** | `CMakeLists.txt`, `scripts/check.py` |
| **Quick run command** | `ctest --test-dir build/headless -R '^(tile_profile_cram_contract\|qualification_evidence_contract\|profile6_contract)$' --output-on-failure` |
| **Full suite command** | `./scripts/check.sh --headless` then `./scripts/check.sh --headless --sanitize` |
| **Estimated runtime** | ~30 s headless; ~58 s sanitizer |

---

## Sampling Rate

- **After every task commit:** Run the focused `ctest -R` line
- **After every plan wave:** Run `./scripts/check.sh --headless`
- **Before `/gsd-verify-work`:** Full suite must be green
- **Max feedback latency:** 300 s (headless deadline unchanged)

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 28-01-01 | 01 | 1 | PROF-01, PROF-02 | T-28-01 | Enum 7 append-only; no existing struct/signature change | unit/public | `ctest -R '^tile_profile_cram_contract$'` | ❌ W0 | ⬜ pending |
| 28-01-02 | 01 | 1 | CRAM-01, CRAM-02, CRAM-03 | T-28-02 / T-28-03 | Full-span validation before mutation; typed faults; zero on reset/load | unit/public | `ctest -R '^tile_profile_cram_contract$'` | ❌ W0 | ⬜ pending |
| 28-02-01 | 02 | 2 | DEBT-01 | T-28-04 | Negative control per expected field; no-guard registration | unit | `ctest -R '^qualification_evidence_contract$'` | ✅ update | ⬜ pending |
| 28-02-02 | 02 | 2 | DEBT-01 | — | Profiles 1-6 refusal unchanged; profile-6 test deliberate update | unit/public | `ctest -R '^profile6_contract$'` | ✅ update | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `tests/tile_profile_cram_contract.c` — public-API contract for CRAM-01/02/03 and PROF-01/02
- [ ] Register the test in `CMakeLists.txt` inside `if(BUILD_TESTING)` with no UNIX/TARGET guard
- [ ] Add the name to `scripts/check.py` REQUIRED and HEADLESS; update the `len(HEADLESS)` literal 46 -> 47
- [ ] Update prose counts (README.md, docs/qualification.md) 46 -> 47
- [ ] Add `#include "../src/vdp2.c"` to the eight white-box tests that include `../src/core.c`

*Wave 0 covers the missing test file and registration; existing infrastructure covers the rest.*

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Saturn hardware behaviour of the pinned cycle tuple and CRAM mirror | CRAM-01..03 | No hardware evidence; the contract is model policy | N/A — unobserved boundary recorded in qualification |

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 300 s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
