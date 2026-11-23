---
phase: "15"
slug: "audio-profile-stream-seam-and-oracle-provenance"
status: draft
nyquist_compliant: false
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

## Wave 0 Requirements

- [ ] `tests/audio_profile_contract.c` and runner — AUD-01, AUD-02, AUD-03
- [ ] `tests/fixtures/audio-diagnostic/` (program.s, manifest.json, oracle, expected vectors) — AUD-03
- [ ] `docs/audio-profile.md` — AUD-15
- [ ] `scripts/check.py` REQUIRED and source-identity updates

## Manual-Only Verifications

All phase behaviors have automated verification. Speaker audibility and hardware accuracy are not claimed.

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 60s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
