---
phase: 20-cpu-seam-and-oracles
plan: 02
subsystem: cpu-baseline-evidence
tags: [CPU-01, baseline, classification, QUAL-01, launch-guard]
requires: []
provides:
  - tests/fixtures/cpu-baseline/classification.json (per-profile every-word digests, profiles 1-5)
  - tests/fixtures/cpu-baseline/qual01-baseline.json (QUAL-01 before-records, five original guests)
  - scripts/capture_cpu_baseline.py (classify-public, classify-whitebox, record-classification, qual01)
  - tests/launch_guard_scan.py (pure no-launch source scan with self-test)
affects: [20-03, 20-05, 20-07, 20-09]
tech-stack:
  added: []
  patterns: [digest-only committed records, public sweep with proven-equal white-box proxy]
key-files:
  created:
    - tests/launch_guard_scan.py
    - tests/cpu_classify_public.c
    - tests/cpu_classify_sweep.c
    - tests/cpu_throughput_public.c
    - scripts/capture_cpu_baseline.py
    - tests/fixtures/cpu-baseline/README.md
    - tests/fixtures/cpu-baseline/classification.json
    - tests/fixtures/cpu-baseline/qual01-baseline.json
    - .planning/phases/20-cpu-seam-and-oracles/20-BASELINE.md
  modified: []
key-decisions:
  - "White-box proxy restores every byte outside the large arrays plus the image word and top 4 KiB of direct RAM, with a full pristine comparison every 4,096 words, and is proven byte-equal to the public sweep"
  - "Public sweep costs about 2 s per profile, so the TIMEOUT input for plan 20-07 is small and the public sweep itself is a gated-oracle candidate"
  - "qual01 --compare compares digests only; wall time is never compared"
requirements-completed: [CPU-01]
status: complete
commits: 3
plan_head_before: 42071678ec345364631eeb47329e080e51e02cdf
plan_head_after: 8d79b8e8c9e1d4297cb67e91694d412bb222151d
actuals:
  tokens: 21000
  tasks: 3
  commits: 3
completed: 2026-12-01
---

# Phase 20 Plan 02: CPU baseline capture Summary

Pre-move evidence for CPU-01: a per-profile every-word classification record (profiles 1-5, all 65,536 words) and QUAL-01 output digests and idle-run timing for the five original guests, captured from the unmoved tree.

Launch or selection change: no. Nothing is registered in CTest and no check.py, CMake or src/include edit was made. New process-launching code exists (the capture script), outside any gate, and is named in the plan 20-07 review list (item g).

## What was built

- `tests/launch_guard_scan.py`: ast and text scan that starts no process. Codes launch_call, launch_shell, launch_argv, launch_token, launch_c_call. `--self-test` passes (20 cases).
- `tests/cpu_classify_public.c`, `tests/cpu_classify_sweep.c` (white-box, `cs_` helpers), `tests/cpu_throughput_public.c`.
- `scripts/capture_cpu_baseline.py` with classify-public (probe, compare, deadline), classify-whitebox (equality, sanitize, compare), record-classification, qual01 (write, compare).
- `classification.json` (3,274 bytes): per profile loader, line count, text SHA-256, class histogram, prefix_1024_sha256. `qual01-baseline.json` (6,609 bytes). README and `20-BASELINE.md`.

## Results

- Probe (profile 3, 1,024 words): 0.034 s, estimate 2.2 s per full profile, deterministic across two runs, load1=11.10 cpus=18.
- Public sweeps 1.8 to 2.4 s per profile; white-box 0.04 s; sanitized white-box 0.16 s (every figure with its load line in 20-BASELINE.md; none loaded).
- White-box text is byte-identical to public text for all five profiles (the sanitized digest matches too). Public and white-box compare runs against the committed JSON report match for all five profiles; the 1,024-line prefix compare matches for profile 3; `--count 500 --compare` is refused.
- QUAL-01: five guests, digests identical across 5 runs each; compare reports match for all. Budgets 1M (sh2-tracer, ends at 94 ticks), 64M (vdp2-frame, original-game), 256M (original-four-cell-graphics, audio-four-cell-game).
- Guard: self-test passes; `launch_guard_scan: pass files=1` for the script alone and `pass files=4` for the script and the three drivers, run before the first run of each tool and after each edit.
- `git diff --exit-code HEAD -- src include CMakeLists.txt scripts/check.py` exits 0.

## Deviations from Plan

**1. [Rule 3 - Blocking] Guard rejected a string-building argv in the capture script.** `launch_guard_scan` reported launch_argv for `[git, "-C", ROOT] + list(args)`; the script was restructured to build the list first (the banned lists were not edited). Found during Task 1, before any run.

**2. [Scope note] Guest images built by target.** Task 3 built the five fixture targets (`cmake --build ... --target ...`) instead of a full `cmake --build`, avoiding compilation of unrelated test executables. Both CMakeCache values (VS_ENABLE_APPKIT, VS_ENABLE_NATIVE_TESTS) were confirmed OFF first; no ctest was run.

**3. [Process] Public text lives in build/.** Capture runs write `build/phase20-baseline/pre-change/`; compare runs write `build/phase20-baseline/current/` so the pre-change text is never overwritten.

Otherwise the plan was executed as written. The sub-second sweep cost means `--deadline-s 1800` was never near binding; it is recorded as the stated one-off limit.

## Known limits

Idle runs only (no scheduled input); profile 2 is master-only; classification covers the four-word image, not multi-instruction behavior; no canonical or native timing. The sh2-tracer wall time (about 2 microseconds) is noise.

## Stubs and threat flags

No stubs. No new threat surface beyond the capture script launching `cc`, `cmake`, `git` and just-built binaries by absolute path through argv lists, covered by T-20-04, T-20-05 and T-20-06 mitigations (fixed iteration counts, unmoved-tree refusal, output-path confinement, static guard).

## Self-Check: PASSED

- All nine created files exist.
- Commits 91a5c72, 87a2920 and 8d79b8e are ancestors of HEAD.
