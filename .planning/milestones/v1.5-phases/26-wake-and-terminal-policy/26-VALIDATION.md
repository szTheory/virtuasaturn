---
phase: "26"
slug: "wake-and-terminal-policy"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-09"
---

# Phase 26 — Validation Strategy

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
| 26-01-T1 | 01 | 1 | INT-03 | T-26-01 | `vs_scu_wakeable_level` returns 0 at mask 15 and the highest possible source above the mask otherwise | unit | `ctest --test-dir build/headless -R '^scu_raster_contract$' --output-on-failure --no-tests=error` | ✅ | ✅ green |
| 26-01-T2 | 01 | 1 | INT-03 | T-26-02 | `terminal_waiting` passes the wakeable level for profile 6 and 0 for profiles 1-5; the mid-phase gate passes | unit/regression | same + `./scripts/check.sh --headless` | ✅ | ✅ green |
| 26-02-T1 | 02 | 2 | INT-03 | T-26-03 | A sleeping CPU wakes on the next eligible source; saved PC is after SLEEP; a masked source does not wake | unit | same | ✅ | ✅ green |
| 26-02-T2 | 02 | 2 | INT-03 | T-26-04 | `sleep_ticks` counts waiting ticks only; wake adds zero ticks; the disjoint invariant holds | unit | same | ✅ | ✅ green |
| 26-03-T1 | 03 | 3 | PART-01 | T-26-06 | Schedules 1/17/211/997/4096 with cuts at event ticks, branch/slot, post-LDC, entry, sleep and RTE produce identical state | unit | same | ✅ | ✅ green |
| 26-03-T2 | 03 | 3 | Preservation | — | Profiles 1-5 digests and profile-6 exception words byte-identical; headless count stays 44 | regression | `./scripts/check.sh --headless` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `src/scu.c`/`src/scu.h` — add `vs_scu_wakeable_level`; keep the existing selection and tick behavior.
- [x] `src/sh2.c`/`src/sh2.h` — add the additive wake-capable entry helper; keep `vs_sh2_enter_interrupt` unchanged.
- [x] `src/core.c` — pass the wakeable level at both `terminal_waiting` call sites for profile 6; count `sleep_ticks` with the disjoint invariant.
- [x] `tests/scu_raster_contract.c` — add the wake/terminal/accounting/partition rows; register from `main`; keep the headless count at 44.
- [x] `docs/api-contract.md` and `docs/qualification.md` — document wake/terminal policy and the Phase 26 delta.
- [x] No CMake/check.py change; no framework install, fixture builder, compiler run or bound raise.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Hardware wake latency and hardware SLEEP behavior | INT-03 | No hardware access; synthetic policy only | Not a phase behavior; labelled unobservable in the qualification record. |
| Frame-scoped predicate edge cases | INT-03 | Model policy; the frame boundary is synthetic | The contract pins the chosen predicate; hardware remains unobserved. |

---

## Validation Audit

| Audit Date | Gaps Found | Resolved | Escalated |
|------------|------------|----------|-----------|
| 2026-12-09 | 0 | 0 | 0 |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 30s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** validated 2026-12-09
