---
phase: "17"
slug: "original-audible-guest-and-headless-proof"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-25"
---

# Phase 17 — Validation Strategy

> Per-phase validation contract. Detail and the requirement-to-test map live in `17-RESEARCH.md` § Validation Architecture; this file is the sampling contract.

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + a C17 public-API consumer + Python 3.14 stdlib runners and oracles |
| **Config file** | `CMakeLists.txt` (`audio_game_fixture`, `original_audio_game_consumer`, `original_audio_game_contract`, `audio_oracle_self_check`); `scripts/check.py` `REQUIRED` (exact set, edited only in 17-05) |
| **Configure** | `cmake -S . -B build/audio-headless -DVS_ENABLE_APPKIT=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build/audio-headless` |
| **Quick run command** | `python3 -I tests/fixtures/audio-four-cell-game/oracle.py --self-check`, then `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -R '^(original_audio_game_contract\|audio_oracle_self_check)$' --output-on-failure --no-tests=error` (inspect with `-N` first) |
| **Full suite command** | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*\|original_game_contract\|appkit_.*)$' --output-on-failure --no-tests=error` (inspect with `-N` first; 29 tests at 6a970eb, 30 after 17-01, 31 from 17-02) |
| **Estimated runtime** | quick under 15 s native; full headless about 9-12 s native (Phase 16: 8.20 s for 29 tests); one sanitizer pass at phase end, ctest run stage threshold 45 s wall (Phase 16: 34.42 s; research estimate +4.9 s for three lifecycle cases, updated to about +5.2 s for the four planned cases) |

## Sampling Rate

- **After every task commit:** that task's `<automated>` command (a quick subset)
- **After every plan wave:** full headless suite in `build/audio-headless` (`-N` inspection first)
- **Before `/gsd-verify-work`:** full headless suite green, registry sync `[]`, one timed sanitizer pass and the protected-path diff (17-05)
- **Max feedback latency:** 60 seconds for per-task quick samples. Gates outside that budget are labeled and run once: 17-01 Task 1 (the builder edit rebuilds every fixture target with its admission self-tests), 17-02 Task 1 (one `audio_game_fixture` rebuild after the manifest change) and the 17-05 phase gates.

## Per-Task Verification Map

`B` = `build/audio-headless` (every plan; plans run in five sequential waves because they share one worktree, build tree and HEAD); `S` = `build/audio-headless-san`; `HX` = `--fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'`. Every ctest run is preceded by the same selection with `-N`. `OAG` = `original_audio_game_contract`; `OSC` = `audio_oracle_self_check`.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command (abridged) | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|------------------------------|-------------|--------|
| 17-01-01 | 01 | 1 | AUD-09 | T-17-01, T-17-06, T-17-07 | anchored AUDIO marker grammar; oracle file-I/O idiom passes the unchanged lint; net-zero builder gate stops and reports | tracer part 1: fork + oracle + admission + builder | configure + build `B`; builder bytes `<= 63088`; oracle lint; oracle `--check-program`; direct builder `--fixture audio-four-cell-game --verify --self-test` into `B/tracer-build-check`; ctest `-R '^(audio_profile_contract\|sh2_tracer_fixture_contract\|headless_tracer_record\|original_graphics_game_contract)$'` | ❌ W0 (fixture, oracle, admission created here) | ✅ green |
| 17-01-02 | 01 | 1 | AUD-09, AUD-11 | T-17-02..05 | bounded image read; O_NOFOLLOW outputs; parse_wav sole owner of wav_truncated | tracer part 2: consumer + runner + CMake (tracer gate) | configure + build `B`; ctest `-R '^(OAG\|audio_profile_contract\|sh2_tracer_fixture_contract\|headless_tracer_record\|original_graphics_game_contract)$'` | ❌ W0 (consumer, runner, fixture target, CTest created here) | ✅ green |
| 17-01-03 | 01 | 1 | AUD-09 | T-17-05 | load_json_record bounds; vectors byte-equal to oracle | oracle + runner | oracle `--check-vectors`; build `B`; ctest `-R '^OAG$'` | ✅ after 17-01-02 | ✅ green |
| 17-02-01 | 02 | 2 | AUD-09 | T-17-08 | marker grammar, hunk pins, register lint | builder self-test + runner | `cmake --build B --target audio_game_fixture`; ctest `-R '^OAG$'` | ✅ | ✅ green |
| 17-02-02 | 02 | 2 | AUD-09 | T-17-09..11 | hand literals in CTest; bounded children; record classes | Python | oracle `--self-check`; configure `B`; ctest `-R '^(OSC\|OAG\|audio_slot_contract)$'` | ❌ W0 (audio_oracle_self_check.py created here) | ✅ green |
| 17-03-01 | 03 | 3 | AUD-10, AUD-11 | T-17-12..15 | bounded loops and sizes; digest recomputed independently | consumer + runner | build `B`; ctest `-R '^OAG$'` | ✅ | ✅ green |
| 17-03-02 | 03 | 3 | AUD-10, AUD-11 | T-17-14 | exact-code controls with wrong-code rejection | runner | build `B`; ctest `-R '^(OAG\|original_graphics_game_contract)$'` | ✅ | ✅ green |
| 17-04-01 | 04 | 4 | AUD-10 | T-17-17, T-17-18 | heap snapshots; bounded lifecycle ticks | consumer + runner | build `B`; ctest `-R '^(OAG\|audio_access_contract)$'` | ✅ | ✅ green |
| 17-04-02 | 04 | 4 | AUD-09 | T-17-16, T-17-19 | patched copy in temp dir; lint labeled | runner | build `B`; ctest `-R '^(OAG\|OSC\|audio_slot_contract\|audio_profile_contract)$'` | ✅ | ✅ green |
| 17-05-01 | 05 | 5 | AUD-09..AUD-11 | T-17-21 | REQUIRED matches registry; record re-validated | Python + grep | REQUIRED subset check; grep chain over docs; ctest `-R '^(audio_profile_contract\|OSC)$'` | ✅ | ✅ green |
| 17-05-02 | 05 | 5 | AUD-09..AUD-11 | T-17-20, T-17-22 | headless boundary; no bound raised | CTest gates | build `B`; full `HX`; registry sync prints `[]` | ✅ | ✅ green |
| 17-06-01 | 06 | 6 | AUD-10 | T-17-24, T-17-25, T-17-27 | heap scsp snapshots; nonzero precondition; 32 skip-clear controls; scratch-copy mutations never write src/ | C textual include (TAP case 14 `slot_state_cleared` in `audio_fault_contract`) + scratch mutation gate | `cmake --build B --target audio_fault_contract`; ctest `-R '^audio_fault_contract$'`; `ok 14` and the `4 cells, 32 skip-clear controls rejected` line; `mktemp -d` copies built none / ENDED-kept / all-kept: `ok 14`, `not ok 14` ×2, named cell lines 2 + 2; `git diff --quiet -- src include CMakeLists.txt scripts/check.py`; `S` binary without sanitizer lines, ≤ 1.0 s real | ✅ (existing CTest) | ⬜ pending |
| 17-06-02 | 06 | 6 | AUD-09, AUD-10 | T-17-23, T-17-26 | doc claims match what each check observes; qualification history before Phase 17 byte-equal; runner AST unchanged except docstrings | Python regex gate + CTest | false-cover regex count 0 (HEAD 7) and generated-program / `slot_state_cleared` / hand-written in all 3 files; qualification prefix equal to 01771b4; ctest `-R '^(OAG\|OSC\|audio_profile_contract\|audio_fault_contract)$'`; phase gates: full `HX` (31), registry sync `[]` | ✅ | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

Wave and phase gates (not per-task commands):
- End of each wave: full headless `HX` selection in `B` (inspect `-N` first). Waves: 1 = 17-01; 2 = 17-02; 3 = 17-03; 4 = 17-04; 5 = 17-05; 6 = 17-06 (gap closure from 17-VERIFICATION.md).
- Gap closure (17-06 Task 2, recorded in 17-06-SUMMARY.md): full headless `HX` (31, no new CTest name); registry sync `[]`; `audio_fault_contract` alone in `S` (binary log without `ERROR: AddressSanitizer` or `runtime error:`, at most 1.0 s real against a 0.13 s baseline). The full sanitizer stage is not rerun: no guest run is added, and the verifier's stage was 33.90 s against 45 s. `git diff --quiet 01771b4 -- src include CMakeLists.txt scripts/check.py tests/fixtures .planning/REQUIREMENTS.md`.
- Phase end (17-05 Task 2, recorded in 17-05-SUMMARY.md): full headless `HX`; registry sync vs `check.REQUIRED` printing `[]`; one sanitizer build + `HX` in `S` with each stage timed by `/usr/bin/time -p`, failing if the ctest run stage exceeds 45 s wall (consolidation rule in 17-05; no bound raised); native per-test times of the two new tests; `git diff --quiet 6a970eb -- .planning/REQUIREMENTS.md src include tests/fixtures/original-four-cell-graphics tests/original_graphics_game_runner.py tests/original_graphics_game_contract.c tests/fixtures/audio-diagnostic tests/fixtures/audio-slot-cases`.
- Out of scope: the canonical native `./scripts/check.sh` / `scripts/check.py` run, installed_* and AppKit (Phase 18, 58 s canonical deadline).

Sampling continuity: every task has an automated command; no three consecutive tasks lack one.

## Wave 0 Requirements

- [x] `tests/fixtures/audio-four-cell-game/` (program.s, oracle.py, manifest.json, expected-vectors.json), `scripts/sh2_audio_game_admission.py`, the builder registry/dispatch edit and the `audio_game_fixture` target — AUD-09 (17-01)
- [x] `tests/original_audio_game_consumer.c`, `tests/original_audio_game_runner.py` and the `original_audio_game_contract` CTest — AUD-09, AUD-10, AUD-11 (17-01, extended in 17-03 and 17-04)
- [x] `tests/audio_oracle_self_check.py` and the `audio_oracle_self_check` CTest — AUD-09, Phase 16 IN-04 (17-02)
- [x] `scripts/check.py` REQUIRED and identity updates (17-05 only)

No framework install: CTest, Python 3 stdlib and the existing SH-2 binutils tree are present.

## Manual-Only Verifications

All phase behaviors have automated verification. Speaker audibility, absolute level, hardware timing, 44.1 kHz output timing and sound-CPU behavior are not claimed. Requirement readings the verifier must accept are listed in 17-05-PLAN.md and surfaced under `## For verification` in 17-05-SUMMARY.md.

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 60s (per-task commands are quick subsets; one-time fixture rebuilds and phase gates are labeled)
- [x] `nyquist_compliant: true` set in frontmatter
- [x] Per-task map rows match the commands run (17-05 Task 2; no command changed during execution)
- [x] Phase gates green: headless, registry sync `[]`, sanitizer ctest stage at most 45 s wall, protected paths unchanged (17-05 Task 2). The first sanitizer ctest stage measured 50.12 s under host load (load average about 12). The D-11 lever dropped the `reload_ended` lifecycle case, and the one permitted rerun measured 41.63 s. Both runs are recorded in 17-05-SUMMARY.md; no bound was raised.

- [ ] Gap closure 17-06 green: `slot_state_cleared` passes with 32 controls, and both scratch mutations are caught. The docs regex gate shows 0 false covers. Headless 31/31, registry sync `[]` and a clean `audio_fault_contract` sanitizer binary are recorded in 17-06-SUMMARY.md.

**Approval:** validated 2026-11-25 by the 17-05 phase gates (headless 31/31, registry sync `[]`, sanitizer 31/31 with ctest stage 41.63 s on the D-11 rerun, protected-path diff exit 0)
