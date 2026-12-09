---
phase: "27"
slug: "proof-and-closure"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-09"
---

# Phase 27 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + CMake; C17 contracts; Python 3.14.4 check scripts |
| **Config file** | `CMakeLists.txt`; `scripts/check.py`; `tests/qualification_evidence_contract.py` |
| **Quick run command** | `ctest --test-dir build/headless -R '^(profile6_interrupt_guest\|profile6_mutant_contract\|scu_raster_contract)$' --output-on-failure --no-tests=error` |
| **Full suite command** | `./scripts/check.sh --headless` |
| **Estimated runtime** | ~20 seconds targeted; ~10 seconds full headless (count 46) |

---

## Sampling Rate

- **After every task commit:** Run the quick command above.
- **After every plan wave:** Run `./scripts/check.sh --headless`.
- **Before `/gsd-verify-work`:** Full headless suite must be green; focused sanitizer reported.
- **Max feedback latency:** 60 seconds.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 27-01-T1 | 01 | 1 | GAME-01 | T-27-01 | The original assembly guest sleeps, wakes, counts HBlanks, marks a Timer 0 line and completes with literal counters through the public API in <=4096-tick chunks | integration | `ctest --test-dir build/headless -R '^profile6_interrupt_guest$' --output-on-failure --no-tests=error` | ✅ | ✅ green |
| 27-02-T1 | 02 | 2 | API-01 | T-27-02 | The interrupt profile reports the named source policy, `interrupts_available=1`, `hardware_timing_qualified=0`, the not-modelled mask and the work query fields; no new stop reason | unit | `ctest --test-dir build/headless -R '^(profile6_contract\|profile6_interrupt_guest)$' --output-on-failure --no-tests=error` | ✅ | ✅ green |
| 27-02-T2 | 02 | 2 | QUAL-01 | T-27-03 | Profiles 1-5 digests and profile-6 exception words byte-identical; the installed profile-6 observation is unchanged and its bound header/archive identities are re-recorded | regression | `./scripts/check.sh --headless` + the installed `--no-native` route | ✅ | ✅ green |
| 27-03-T1 | 03 | 3 | QUAL-02 | T-27-04 | Each of the twelve mutants fails its owning test; a simultaneous-source test shows HBlank accepted while Timer 0 remains pending | integration | `ctest --test-dir build/headless -R '^profile6_mutant_contract$' --output-on-failure --no-tests=error` | ✅ | ✅ green |
| 27-04-T1 | 04 | 4 | QUAL-03 | T-27-05 | Five-guest throughput before/after on the final source with identical output digests; no speed claim | measurement | `python3 scripts/capture_cpu_baseline.py qual01 --tree build/headless --runs 5 --deadline-s 120` | ✅ | ✅ green |
| 27-04-T2 | 04 | 4 | Preservation | — | Headless count 46; profiles 1-5 and profile-6 exception words byte-identical; W4 bound; docs updated | regression | `./scripts/check.sh --headless` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [x] `tests/fixtures/profile6-interrupt/` — original `program.s` and `expected.json` with literal counters.
- [x] `scripts/build_sh2_kernels.py` — a new guest-build mode; the 55,000 B tracer builder was not extended.
- [x] `tests/profile6_interrupt_contract.c` — the public-API two-frame guest contract in <=4096-tick chunks.
- [x] `tests/profile6_mutant_contract` — the copy-tree 12-mutant harness.
- [x] `tests/installed/consumer.c` and the installed runner — exercise the profile-6 interrupt path and re-record the bound identities.
- [x] `scripts/check.py` — add the new tests to `REQUIRED`/`HEADLESS` (44 -> 46) and bind the oracle-coverage artifact (W4).
- [x] `tests/qualification_evidence_contract.py`, `README.md`, `docs/qualification.md` — deliberate count/prose updates.
- [x] `docs/api-contract.md` — the named source policy, the final profile contract and the Phase 27 delta.
- [x] No time, size or tick-cap bound raised; no native/AppKit authority.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Saturn hardware interrupt timing, latency and production delivery | API-01 | No hardware access; synthetic policy only | Not a phase behavior; labelled unobservable in the qualification record. |
| Native/AppKit and canonical evidence | QUAL-01 | Native authority declined | The qualification stays headless-only; the installed `--no-native` route is the only installed observation. |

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
- [x] Feedback latency < 60s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** validated 2026-12-09
