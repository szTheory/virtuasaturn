---
phase: "20"
slug: "cpu-seam-and-oracles"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-01"
---

# Phase 20 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution. Headless only: never run bare `check.sh`, `ctest` on an AppKit-ON tree, or `--native`.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest on AppKit-OFF headless trees, C contract executables, Python runners (stdlib `unittest`) |
| **Config file** | `CMakeLists.txt`, `scripts/check.py` (`HEADLESS`/`REQUIRED` classification) |
| **Quick run command** | the task's own executable or script run directly (no ctest on non-headless trees) |
| **Full suite command** | `./scripts/check.sh --headless` then `./scripts/check.sh --headless --sanitize` |
| **Estimated runtime** | headless-sanitize stage about 51 s at load 25; keep new gated tests to about 8 s total |

---

## Sampling Rate

- **After every task commit:** run only that task's executable or script directly
- **After every plan wave:** `ctest --test-dir build/headless --fixture-exclude-any '.*' -R '<new names>'` only after the recorded independent launch review (inspect `ctest -N` first)
- **Before `/gsd-verify-work`:** `check.sh --headless` and `--headless --sanitize`, once each
- **Max feedback latency:** 60 seconds

---

## Per-Task Verification Map

Filled in by the planner from the research Validation Architecture table.

| Requirement | Behavior | Check | Negative control |
|-------------|----------|-------|------------------|
| CPU-01 | profile 6 enum, provisional strings, interrupts/timing/audio unavailable, builds on 4 | profile 6 contract C test | unknown id refuses; audio APIs refuse 6 |
| CPU-01 | compliant VDP2 tuple only | profile-6 composition test | 44EF/FFFF refused on 6, still admitted on 3-5 |
| CPU-01 | profiles 1-5 classification equals pre-change table | white-box sweep vs committed digests; one-off public sweep before/after | flipped digest; mutated gating condition |
| CPU-02 | own translation unit, pure decoder | build-structure check, decoder dumper links without core.c | decoder compiled alone |
| CPU-02 | 65,536-word objdump agreement | `sh2_decode_oracle` Python test | generated mutant decoder must fail |
| ORC-01 | reproducible kernel build, incomplete without compiler | `sh2_kernel_build` test | bad compiler path exits 77, never 0 |
| ORC-02 | native sanitized expectations | host sanitized build equals committed vectors | edited vector fails; UB probe halts |
| ORC-02 | first failing run recorded | committed record; re-run asserts fault and digest match | withheld kernel fails |
| VER-01 (carry) | new tests classified | `REQUIRED`/`HEADLESS` updated, pin at `qualification_evidence_contract.py` updated | unclassified name fails `registry_unclassified` |

---

## Wave 0 Requirements

- [ ] Pre-change capture scripts and classification driver (before any CPU code moves)
- [ ] Kernel recipe skeleton and compiler-incomplete exit (77) path
- [ ] Independent launch review of the new CTest registrations and classification edits before first run

---

## Manual-Only Verifications

All phase behaviors have automated verification. Native evidence is not authorized and is not claimed.

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 60s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
