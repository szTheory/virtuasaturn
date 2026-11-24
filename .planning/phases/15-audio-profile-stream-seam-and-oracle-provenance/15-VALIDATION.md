---
phase: "15"
slug: "audio-profile-stream-seam-and-oracle-provenance"
status: complete
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-23"
---

# Phase 15 — Validation Strategy

> Per-phase validation contract. Detail and the requirement-to-test map live in `15-RESEARCH.md` § Validation Architecture; this file is the sampling contract.

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest + C contract binaries + Python stdlib runners |
| **Config file** | `CMakeLists.txt`, `scripts/check.py` (`REQUIRED` exact set) |
| **Configure** | `cmake -S . -B build/audio-headless -DVS_ENABLE_APPKIT=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build/audio-headless` |
| **Quick run command** | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -R '^audio_profile_contract$' --output-on-failure --no-tests=error` (inspect with `-N` first) |
| **Full suite command** | headless regex from `15-RESEARCH.md` (never `installed_*`, `original_game_contract`, `appkit_*`); inspect `ctest -N` first |
| **Estimated runtime** | quick ~2 s, headless full ~40 s; sanitizer pass once at phase end (ctest run stage threshold 45 s wall) |

## Sampling Rate

- **After every task commit:** quick run command
- **After every plan wave:** full headless suite
- **Before `/gsd-verify-work`:** full headless suite green plus one sanitizer pass; native/AppKit stays out of scope (AGENTS.md headless boundary)
- **Max feedback latency:** 60 seconds

## Per-Task Verification Map

Filled by the planner from the plans' `<automated>` commands; requirement map: AUD-01, AUD-02 → `audio_profile_contract`; AUD-03 → provenance/oracle runner and builder `--self-test`; AUD-15 → record check in the runner.

`B` = `build/audio-headless` (configured `-DVS_ENABLE_APPKIT=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug`); `HX` = `--fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'`. Every ctest run is preceded by the same selection with `-N`.

| Task | Wave | Req | Automated command (abridged) | Fails when | Latency |
|---|---|---|---|---|---|
| 15-01 T1 tracer | 1 | AUD-01, AUD-02 | configure + build `B`; ctest `-R '^(audio_profile_contract\|smpc_contract\|graphics_work_overflow\|execution_overflow\|graphics_profile_contract\|profile_contract\|output_capabilities)$'` | build error, "***Failed", no tests found | first configure+build is one-time; then seconds |
| 15-01 T2 contract matrix | 1 | AUD-01, AUD-02 | build; ctest `-R '^(audio_profile_contract\|qualification_evidence_contract)$'`; `! audio_profile_contract_tests --wrong-cadence`; `! ... --wrong-total`; `python3 -I` ast check of `source_identities` in tests/installed_consumer.py | failure, a control exiting 0, or a non-empty missing-identity list | < 60 s incremental |
| 15-05 T1 predicate | 2 | AUD-01 | build; ctest `-R '^(audio_profile_contract\|graphics_profile_contract\|graphics_work_overflow\|execution_overflow\|smpc_contract)$'` | build error (predicate used before definition), "***Failed" | < 60 s incremental |
| 15-05 T2 preservation edits | 2 | AUD-01 | build; ctest `-R '^(profile_contract\|graphics_profile_contract\|output_capabilities\|audio_profile_contract)$'` | "***Failed", no tests found | < 60 s incremental |
| 15-02 T1 AUD-15 record | 2 | AUD-15 | inline `python3 -I` table check of `docs/audio-profile.md` (classes, provenance labels, pinned classes, open item) | bad row, missing key, wrong class, < 35 rows, no "not consulted", no open item | < 1 s |
| 15-02 T2 doc deltas | 2 | AUD-01, AUD-02, AUD-15 | grep chain over api-contract/qualification/libfuturo-fit | any grep 0 | < 1 s |
| 15-03 T1 oracle | 3 | AUD-03 | `oracle.py --check-vectors`, `--check-program`, `! --cadence 513 --check-vectors` | mismatch, or cadence control exiting 0 | < 2 s |
| 15-03 T2 builder/manifest | 3 | AUD-03 | `build_sh2_tracer.py --fixture audio-diagnostic --verify --self-test`; build `--target audio_profile_contract_tests`; ctest `-R '^(audio_profile_contract\|vdp1_diagnostic_contract\|sh2_tracer_fixture_contract)$'` | admission failure, "***Failed" | builder-dominated, budget 60 s, measured in SUMMARY |
| 15-04 T1 runner | 4 | AUD-01, AUD-02, AUD-03 | build; runner `--vectors-only`; ctest `-R '^audio_profile_contract$'` | "audio profile contract failed: <code>", regex not found | < 5 s incremental |
| 15-04 T2 record controls | 4 | AUD-15 | build; runner `--vectors-only` (now with record checks); ctest `-R '^audio_profile_contract$'` | record control accepted, regex not found | < 5 s incremental |

Wave and phase gates (not per-task commands):
- End of each wave: full headless `HX` selection in `B` (inspect `-N` first).
- Phase end (15-04 T2, recorded in 15-04-SUMMARY.md): full headless `HX`; registry sync vs `check.REQUIRED` printing `[]`; one sanitizer build + `HX` in `build/audio-headless-san`, each stage timed with `/usr/bin/time -p`. The gate fails if the sanitizer ctest run stage exceeds 45 s wall (investigate, record, stop; no bound raised); then the D-25 diff check.
- Out of scope: the canonical native `./scripts/check.sh` / `scripts/check.py` run, installed_* and AppKit. Phase 18 owns them, with the 58 s canonical deadline as its stop condition.

Sampling continuity: every task has an automated command; no three consecutive tasks lack one.

## Wave 0 Requirements

- [x] `tests/audio_profile_contract.c` and runner — AUD-01, AUD-02, AUD-03
- [x] `tests/fixtures/audio-diagnostic/` (program.s, manifest.json, oracle, expected vectors) — AUD-03
- [x] `docs/audio-profile.md` — AUD-15
- [x] `scripts/check.py` REQUIRED and source-identity updates

## Manual-Only Verifications

All phase behaviors have automated verification. Speaker audibility and hardware accuracy are not claimed.

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 60s (per-task commands are quick subsets; full suites are wave/phase gates)
- [x] `nyquist_compliant: true` set in frontmatter
- [x] Per-task map rows match the commands run (15-04 T1/T2 unchanged)
- [x] Phase gates green: headless 26/26, registry sync `[]`, sanitizer 26/26 with the ctest stage at 26.15 s wall (under 45 s), D-25 diff empty. Timings are in 15-04-SUMMARY.md.

**Approval:** automated gates green 2026-11-24 (15-04). The AUD-15 scanned-figure clause remains open for owner disposition at verification.
