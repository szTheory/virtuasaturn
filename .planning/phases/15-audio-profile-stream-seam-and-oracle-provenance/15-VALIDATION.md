---
phase: "15"
slug: "audio-profile-stream-seam-and-oracle-provenance"
status: draft
nyquist_compliant: true
wave_0_complete: false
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
| **Estimated runtime** | quick ~2 s, headless full ~40 s; sanitizer pass once at phase end |

## Sampling Rate

- **After every task commit:** quick run command
- **After every plan wave:** full headless suite
- **Before `/gsd-verify-work`:** full headless suite green plus one sanitizer pass; native/AppKit stays out of scope (AGENTS.md headless boundary)
- **Max feedback latency:** 60 seconds

## Per-Task Verification Map

Filled by the planner from the plans' `<automated>` commands; requirement map: AUD-01, AUD-02 → `audio_profile_contract`; AUD-03 → provenance/oracle runner and builder `--self-test`; AUD-15 → record check in the runner.

`B` = `build/audio-headless` (configured `-DVS_ENABLE_APPKIT=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug`); `HX` = `--fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'`. Every ctest run is preceded by the same selection with `-N`.

| Task | Wave | Req | Automated command (abridged) | Fails when |
|---|---|---|---|---|
| 15-01 T1 tracer | 1 | AUD-01, AUD-02 | configure + build `B`; ctest `-R '^(audio_profile_contract\|smpc_contract\|graphics_work_overflow\|execution_overflow\|graphics_profile_contract\|profile_contract\|output_capabilities)$'` | build error, "***Failed", no tests found |
| 15-01 T2 contract matrix | 1 | AUD-01, AUD-02 | build; ctest `-R '^(audio_profile_contract\|qualification_evidence_contract)$'`; `! audio_profile_contract_tests --wrong-cadence`; `! ... --wrong-total` | failure, or a control exiting 0 |
| 15-01 T3 predicate | 1 | AUD-01 | build; full headless ctest `HX` | any failure; excluded name in `-N` |
| 15-02 T1 AUD-15 record | 2 | AUD-15 | inline `python3 -I` table check of `docs/audio-profile.md` | unclassified row, missing key, < 35 rows, no "not consulted" |
| 15-02 T2 doc deltas | 2 | AUD-01, AUD-02, AUD-15 | grep chain over api-contract/qualification/libfuturo-fit | any grep 0 |
| 15-03 T1 oracle | 2 | AUD-03 | `oracle.py --check-vectors`, `--check-program`, `! --cadence 513 --check-vectors` | mismatch, or cadence control exiting 0 |
| 15-03 T2 builder/manifest | 2 | AUD-03 | `build_sh2_tracer.py --fixture audio-diagnostic --verify --self-test`; build; ctest builder-fed fixtures | admission failure, "***Failed" |
| 15-04 T1 runner | 3 | AUD-01, AUD-02, AUD-03 | build; runner `--vectors-only`; ctest `-R '^audio_profile_contract$'` | "audio profile contract failed: <code>", regex not found |
| 15-04 T2 record + gates | 3 | all | full headless `HX`; registry sync vs `check.REQUIRED`; sanitizer build + `HX` in `build/audio-headless-san` | any failure, sanitizer error, non-empty sync diff |

Sampling continuity: every task has an automated command; no three consecutive tasks lack one.

## Wave 0 Requirements

- [ ] `tests/audio_profile_contract.c` and runner — AUD-01, AUD-02, AUD-03
- [ ] `tests/fixtures/audio-diagnostic/` (program.s, manifest.json, oracle, expected vectors) — AUD-03
- [ ] `docs/audio-profile.md` — AUD-15
- [ ] `scripts/check.py` REQUIRED and source-identity updates

## Manual-Only Verifications

All phase behaviors have automated verification. Speaker audibility and hardware accuracy are not claimed.

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [ ] Feedback latency < 60s
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
