---
phase: "24"
slug: "raster-and-scu-registers"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-08"
---

# Phase 24 — Validation Strategy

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
| 24-01-T1 | 01 | 1 | TIM-02 | T-24-01 | One frame raises 263 HBlank-IN, 1 VBlank-IN at line 224 and 1 VBlank-OUT at the boundary, at literal ticks; TVSTAT bits 3/2 agree; DISP=0 forces VBLANK=1 | unit | `ctest --test-dir build/headless -R '^scu_raster_contract$' --output-on-failure --no-tests=error` | ✅ | ✅ green |
| 24-01-T2 | 01 | 1 | TIM-03 | T-24-02 | Timer 0 raises only at T0C 0/1/2/224/225/263; 264/1023 and TENB=0 never; counter clears at VBlank-OUT | unit | same | ✅ | ✅ green |
| 24-02-T1 | 02 | 2 | TIM-01 | T-24-06 | Public raster/work query refuses null/other profiles and leaves output unchanged | unit | same | ✅ | ✅ green |
| 24-02-T2 | 02 | 2 | SCU-01 | T-24-04 | Wrong width/address/IST write or an unimplemented-bit IMS write faults with no partial commit | unit | same | ✅ | ✅ green |
| 24-03-T1 | 03 | 3 | SCU-02 | T-24-08 | Mask-change clear (ist &= ims) and clear-one-bit acceptance leave a simultaneous pending source pending | unit | same | ✅ | ✅ green |
| 24-03-T2 | 03 | 3 | SCU-03 | T-24-08 | Same-tick HBlank-before-Timer-0 order is observable; IMS write defers to the next tick | unit | same | ✅ | ✅ green |
| 24-03-T3 | 03 | 3 | Metadata | — | `interrupts_available=1`, `hardware_timing_qualified=0`, name unchanged | unit | `ctest --test-dir build/headless -R '^profile6_contract$' --output-on-failure --no-tests=error` | ✅ | ✅ green |
| 24-03-T3 | 03 | 3 | Preservation | — | Profiles 1-5 digests and profile-6 exception words byte-identical | regression | `./scripts/check.sh --headless` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `tests/scu_raster_contract.c` — new white-box contract covering TIM-01/02/03 and SCU-01/02/03.
- [x] `CMakeLists.txt` — add `src/scu.c` to the library; register `scu_raster_contract` with `TIMEOUT 10`.
- [x] `scripts/check.py` — add `scu_raster_contract` to `REQUIRED`/`HEADLESS`; add `src/scu.c`, `src/scu.h` to `files`.
- [x] `tests/qualification_evidence_contract.py:853` — `len(HEADLESS)` 43 -> 44; add the new name to the subset at `:855`.
- [x] `README.md:23`, `docs/qualification.md:1623/1625` — prose counts 43 -> 44.
- [x] Seven textual-`core.c` tests — `#include "../src/scu.c"`.
- [x] `tests/profile6_contract.c` — machine string, `interrupts_available=1`, `loaded.sr == 0xF0`.
- [x] `tests/sh2_noncontrol_contract.c` — `interrupts_available=1`; reset SR `0xF0`; include `scu.c`.
- [x] `tests/installed/consumer.c` — `g.interrupts_available` assertion.
- [x] `docs/api-contract.md` — profile-6 section, CPU defaults, raster/SCU window, public queries.
- [x] `docs/qualification.md` — W5 correction, Phase 24 delta, cost row; W6/W7 notes.
- [x] No framework install needed; no new fixture builder.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Hardware raster event timing | TIM-02/03 | No hardware access; synthetic policy only | Not a phase behavior; labelled unobservable in the qualification record. |
| IST clear/drop on acceptance | SCU-02 | Model policy; no primary source | Phase 25 owns the policy and mutant; Phase 24 tests only the internal clear path. |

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
