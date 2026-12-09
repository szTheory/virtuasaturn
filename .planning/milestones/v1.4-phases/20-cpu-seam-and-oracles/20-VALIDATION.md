---
phase: "20"
slug: "cpu-seam-and-oracles"
status: validated
nyquist_compliant: true
wave_0_complete: true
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
| **Estimated runtime** | headless-sanitize stage about 51 s at load 25; keep new gated tests to about 8 s total; the binding cap is the 14.6 s sum of the five new sanitized tests (plan 20-08) |

---

## Sampling Rate

- **After every task commit:** run only that task's executable or script directly
- **After every plan wave:** `ctest --test-dir build/headless --fixture-exclude-any '.*' -R '<new names>'` only after the recorded independent launch review (inspect `ctest -N` first)
- **Before `/gsd-verify-work`:** `check.sh --headless` and `--headless --sanitize`, once each
- **Max feedback latency:** 60 seconds

---

## Per-Task Verification Map

Filled in by the planner (plans 20-01 to 20-10; waves: 1 = 01, 02; 2 = 03, 04; 3 = 05, 10; 4 = 09; 5 = 06; 6 = 07; 7 = 08).

| Plan / Task | Requirement | Behavior | Check (automated) | Negative control |
|-------------|-------------|----------|-------------------|------------------|
| 20-01 T1-T2 | VER-01 (WR-01) | per-argv native-name rule, `--native` anywhere, native-test cache assertion | pure `HeadlessGate` unittest methods (no main, no ctest) | mutation rows: native name in a later slot, `--native`, cache ON |
| 20-02 T1-T3 | CPU-01 | pre-change 65,536-word table for profiles 1-5, white-box proxy equal to public sweep, QUAL-01 digests, measured sweep times with load lines; static no-launch guard `tests/launch_guard_scan.py` (run before each new tool's first run in 20-02/03/04/06/10) | `launch_guard_scan.py --self-test` and on each tool; `capture_cpu_baseline.py classify-whitebox/classify-public/qual01 --compare` (public sweep an ungated one-off) | flipped digest, mutated gating in 20-09, guard self-test per banned form |
| 20-04 T1-T2 | ORC-01, ORC-02 | tracer kernel: reproducible image, host sanitized vector, exit 77 incomplete, unexecuted-form tripwire, profile runner | `build_sh2_kernels.py --verify`, `--self-test`, runner smoke on profile 4 | bogus gcc root exits 77, altered vector exits 1, mnemonic tripwire on synthetic text |
| 20-03 T1-T3 | CPU-02 | pure decoder (include-guarded header) agrees with pinned objdump for all 65,536 words (53,752 / 11,784) | `sh2_decode_oracle.py --mode full` with real and mutant dumper; double-inclusion compile under -Werror | generated one-row mutant must exit 1 `decode_mismatch`; header without its guard fails the double-inclusion compile |
| 20-10 T1-T2 | ORC-01, ORC-02 | seven kernels, UB probe halts, -O0 equals -O2 words, image bound 4,096 B, complete provenance | `build_sh2_kernels.py --host-only`, `--verify`, `--self-test` | altered vector exits 1, edited kernel source exits 1, oversize image and `.data` section codes |
| 20-05 T1-T2 | CPU-01 | CPU moved verbatim to src/sh2.c; 1,024-word public prefix and full white-box table equal; 12 existing headless ctest names | `classify-public --count 1024 --compare`, `classify-whitebox --compare`, `ctest -R` of 12 names | duplicate static name would fail the four textual-include tests |
| 20-09 T1-T3 | CPU-01, CPU-02 | decode-and-switch with the 23-form gating; source-list sites; full public and QUAL-01 equality; CPU-02 stated as decoder-level proof plus execution gating | white-box and public `--compare`, 12 ctest names, QUAL-01 `--compare` | mutated gating rule in a scratch copy changes the digest |
| 20-06 T1-T4 | CPU-01 | tuple decision record (Result A or B; unreadable source is B; B ends Task 1 in the Task 2 owner checkpoint with a recommendation); profile 6 name, fields, graphics paths, audio refusal, tuple rule; docs | `profile6_contract` (direct compile), white-box profile 6 equals profile 4, 7 existing ctest names | 44EF refused on 6 and admitted on 3-5; reverted predicate fails |
| 20-07 T1-T2 | ORC-02, VER-01 | first-failing-run record machinery (pure, not executed; one phase-directory record `20-FIRST-FAILING-RUNS.json` with per-kernel stop reason, fault tuple, runner exit status, image and source digests); five registrations classified (explicit `--mutant-dumper`, `--output-dir`, `--record-path`); registry 45; README count equals len(HEADLESS)=40; skip rejected; TIMEOUTs derived from measurements; pre-run budget projection | `build_sh2_kernels.py --self-test`, pure `check_registry`/`check_headless_selection` over the real listing | skipped row gives `required_tests_not_passed`; unclassified name gives `registry_unclassified`; clean-running kernel rejected |
| 20-07 T3 | VER-01 (D-15) | independent launch review before first run (batched; deviation recorded), including retroactive review of every pre-review tool run | checkpoint verdict recorded in 20-LAUNCH-CHECK.md | changes-required blocks 20-08 and discards dependent pre-review evidence |
| 20-08 T1 | ORC-02, all | first-failing-run record (phase directory) on profile 6 after the verdict, first gated runs and SKIP observation | `--record-first-failure`, `check.sh --headless`, `check.sh --headless --sanitize` | second record write refused; scratch ctest skip probe |
| 20-08 T2 | all | measured go/no-go against unchanged bounds, exact `Verdict: GO` line | docs/qualification.md record check | no-go stops before Phase 21 |
| 20-08 T3 | all | independent security audit of plans 20-01 to 20-10, no open high (T-20-01 to T-20-31, T-20-12 once) | checkpoint verdict and 20-SECURITY.md | changes-required blocks Phase 21 |


---

## Wave 0 Requirements

- [x] Pre-change capture scripts and classification driver (before any CPU code moves), and the static no-launch guard for the new tools: plan 20-02
- [x] Kernel recipe skeleton and compiler-incomplete exit (77) path: plan 20-04 (completed for all seven kernels in plan 20-10)
- [x] Independent launch review of WR-01 and the new CTest registrations before first run: plan 20-07 Task 3 (single batched review, recorded deviation from D-15 timing)

---

## Manual-Only Verifications

All phase behaviors have automated verification. Native evidence is not authorized and is not claimed.

---

## Validation Sign-Off

- [x] All tasks have automated verify steps or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references; no requirement-to-test gaps were found
- [x] No watch-mode flags
- [x] Feedback latency < 60s for the mapped task checks
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** validated 2026-12-04; no validation gaps found and no additional test files were needed.

## Validation Audit 2026-12-04

| Metric | Count |
|---|---|
| Gaps found | 0 |
| Resolved | 0 |
| Escalated | 0 |
