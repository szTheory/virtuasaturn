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

Filled in by the planner (plans 20-01 to 20-08).

| Plan / Task | Requirement | Behavior | Check (automated) | Negative control |
|-------------|-------------|----------|-------------------|------------------|
| 20-01 T1-T2 | VER-01 (WR-01) | per-argv native-name rule, `--native` anywhere, native-test cache assertion | pure `HeadlessGate` unittest methods (no main, no ctest) | mutation rows: native name in a later slot, `--native`, cache ON |
| 20-02 T1-T3 | CPU-01 | pre-change 65,536-word table for profiles 1-5, white-box proxy equal to public sweep, QUAL-01 digests | `capture_cpu_baseline.py classify-whitebox/classify-public/qual01 --compare` | flipped digest, mutated gating in 20-05 |
| 20-03 T1-T3 | CPU-02 | pure decoder agrees with pinned objdump for all 65,536 words (53,752 / 11,784) | `sh2_decode_oracle.py --mode full` with real and mutant dumper | generated one-row mutant must exit 1 `decode_mismatch` |
| 20-04 T1-T3 | ORC-01, ORC-02 | reproducible kernels, host sanitized vectors, exit 77 incomplete, runner | `build_sh2_kernels.py --verify`, `--self-test`, runner smoke | bogus gcc root exits 77, altered vector exits 1, UB probe halts |
| 20-05 T1-T3 | CPU-01, CPU-02 | CPU in src/sh2.c, decode-and-switch, profiles 1-5 equal | white-box and public `--compare`, 12 existing headless ctest names, QUAL-01 `--compare` | mutated gating rule in a scratch copy changes the digest |
| 20-06 T1-T3 | CPU-01 | tuple decision record; profile 6 name, fields, graphics paths, audio refusal, tuple rule; docs | `profile6_contract` (direct compile), white-box profile 6 equals profile 4, 7 existing ctest names | 44EF refused on 6 and admitted on 3-5; reverted predicate fails |
| 20-07 T1-T2 | ORC-02, VER-01 | first-failing-run record; five registrations classified; skip rejected | `build_sh2_kernels.py --verify --runner`, pure `check_registry`/`check_headless_selection` over the real listing | skipped row gives `required_tests_not_passed`; unclassified name gives `registry_unclassified` |
| 20-07 T3 | VER-01 (D-15) | independent launch review before first run | checkpoint verdict recorded in 20-LAUNCH-CHECK.md | changes-required blocks 20-08 |
| 20-08 T1 | all | first gated runs and SKIP observation | `check.sh --headless`, `check.sh --headless --sanitize` | scratch ctest skip probe |
| 20-08 T2 | all | measured go/no-go against unchanged bounds | docs/qualification.md record check | no-go stops before Phase 21 |
| 20-08 T3 | all | independent security audit, no open high | checkpoint verdict and 20-SECURITY.md | changes-required blocks Phase 21 |

---

## Wave 0 Requirements

- [ ] Pre-change capture scripts and classification driver (before any CPU code moves): plan 20-02
- [ ] Kernel recipe skeleton and compiler-incomplete exit (77) path: plan 20-04
- [ ] Independent launch review of WR-01 and the new CTest registrations before first run: plan 20-07 Task 3 (single batched review)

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
