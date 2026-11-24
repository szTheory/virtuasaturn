---
phase: "16"
slug: "scsp-pcm-slot-engine"
status: complete
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-24"
---

# Phase 16 — Validation Strategy

> Per-phase validation contract. Detail and the requirement-to-test map live in `16-RESEARCH.md` § Validation Architecture; this file is the sampling contract.

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + C17 contract binaries + Python 3.14 stdlib runners |
| **Config file** | `CMakeLists.txt`; `scripts/check.py` `REQUIRED` (exact set, edited only in 16-07) |
| **Configure** | `cmake -S . -B build/audio-headless -DVS_ENABLE_APPKIT=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build/audio-headless` |
| **Quick run command** | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -R '^audio_(profile\|access\|fault\|slot)_contract$' --output-on-failure --no-tests=error` (inspect with `-N` first) |
| **Full suite command** | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*\|original_game_contract\|appkit_.*)$' --output-on-failure --no-tests=error` (inspect with `-N` first) |
| **Estimated runtime** | quick under 5 s; headless full about 8-11 s native (Phase 15: 7.61 s for 26 tests; target +3 s); sanitizer subsets after 16-01 and 16-03 (plan gates); full sanitizer pass once at phase end, ctest run stage threshold 45 s wall |

## Sampling Rate

- **After every task commit:** that task's `<automated>` command (a quick subset)
- **After every plan wave:** full headless suite in `build/audio-headless`
- **Before `/gsd-verify-work`:** full headless suite green, registry sync `[]` and one timed sanitizer pass (16-07)
- **Max feedback latency:** 60 seconds for per-task quick samples. Gates outside that budget are labeled and run once: the 16-04-01 `audio_diagnostic_fixture` rebuild (builder self-test, Phase 15 budget 60 s; a phase gate because the manifest it depends on changes once), the 16-01 and 16-03 sanitizer subsets (plan gates in `S`) and the 16-07 phase gates.

## Per-Task Verification Map

`B` = `build/audio-headless` (every plan; 16-04 and 16-05 run in separate waves, so the tree, worktree and HEAD are never shared concurrently); `S` = `build/audio-headless-san` (sanitizer tree, Phase 15's, reused); `HX` = `--fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'`. Every ctest run is preceded by the same selection with `-N`. `R` = `tests/audio_profile_contract_runner.py --vectors-only` with the five fixture paths and `--record docs/audio-profile.md`.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command (abridged) | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|------------------------------|-------------|--------|
| 16-01-01 | 01 | 1 | AUD-04, AUD-05 | T-16-01, T-16-02 | window-bounded indices; renderer masks RAM offsets | C public API (tracer) | configure + build `B`; ctest `-R '^(audio_access_contract\|smpc_contract\|graphics_work_overflow\|execution_overflow\|graphics_profile_contract)$'`; `B/audio_profile_contract_tests` | ❌ W0 (audio_access_contract.c created here) | ✅ green |
| 16-01-02 | 01 | 1 | AUD-04 | T-16-01, T-16-03, T-16-05 | every refusal commits nothing; host read guest view only; no stack-resident instance copy | C public API | build; ctest `-R` seven-test selection adding profile_contract, output_capabilities; `B/audio_profile_contract_tests`; plan gate: sanitizer subset in `S` (audio_access_contract, execution_overflow, graphics_work_overflow, smpc_contract) | ✅ after 16-01-01 | ✅ green |
| 16-02-01 | 02 | 1 | AUD-04, AUD-07 | T-16-06, T-16-07 | provenance labels exact; bounded record read | Python static | `python3 R` | ✅ | ✅ green |
| 16-02-02 | 02 | 1 | AUD-04, AUD-07, AUD-08 | T-16-06, T-16-08 | fault table order machine-checked; paraphrase only | Python static | `python3 R` | ✅ | ✅ green |
| 16-03-01 | 03 | 2 | AUD-05, AUD-06, AUD-08 | T-16-11, T-16-12 | all-or-nothing KYONEX; mask cleared by reset | C textual include | build; ctest `-R '^(audio_fault_contract\|audio_access_contract\|smpc_contract\|graphics_work_overflow\|execution_overflow)$'` | ❌ W0 (audio_fault_contract.c created here) | ✅ green |
| 16-03-02 | 03 | 2 | AUD-05, AUD-06, AUD-07 | T-16-09, T-16-10, T-16-13 | bounded shifts and positions; single clamp | C public API | build; ctest nine-test selection incl. audio_profile_contract, profile_contract, output_capabilities; plan gate: sanitizer subset in `S` adding audio_fault_contract | ✅ | ✅ green |
| 16-04-01 | 04 | 3 | AUD-05, AUD-07 | T-16-16 | vectors from the oracle only, frames equal the Phase 15 vectors | Python static + builder | oracle `--check-vectors`, `--self-check`; inline frame-equality vs `git show 2af5861:`; phase gate: `--target audio_diagnostic_fixture` rebuild (builder self-test, up to 60 s, once); `python3 R` | ✅ | ✅ green |
| 16-04-02 | 04 | 3 | AUD-05, AUD-07 | T-16-14, T-16-15, T-16-17 | bounded child output; strict parse | runner + player | build `B`; ctest `-R '^(audio_profile_contract\|audio_access_contract)$'` | ❌ W0 (audio_slot_player.c created here) | ✅ green |
| 16-05-01 | 05 | 4 | AUD-04, AUD-08 | T-16-18 | heap memcmp snapshots around refusals; mid-frame (1600) and boundary (2048) fault ticks | C textual include | build `B`; ctest `-R '^(audio_fault_contract\|audio_access_contract\|audio_profile_contract\|graphics_work_overflow\|execution_overflow)$'` | ✅ | ✅ green |
| 16-05-02 | 05 | 4 | AUD-08 | T-16-19, T-16-20 | each check detects its own target | C textual include | build `B`; ctest same five in `B` | ✅ | ✅ green |
| 16-06-01 | 06 | 5 | AUD-05, AUD-06, AUD-07 | T-16-23, T-16-24 | oracle independence lint | Python static | slot oracle `--self-check`, `--check-vectors`; `check_oracle_source` import | ❌ W0 (audio-slot-cases/ created here) | ✅ green |
| 16-06-02 | 06 | 5 | AUD-05, AUD-06, AUD-07 | T-16-21, T-16-22 | bounded script parse and runtime | runner + player | build `B`; ctest `-R '^audio_(slot\|profile\|access\|fault)_contract$'` | ❌ W0 (audio_slot_contract_runner.py created here) | ✅ green |
| 16-07-01 | 07 | 6 | AUD-04..AUD-08 | T-16-26 | REQUIRED matches registry | Python + grep | REQUIRED subset check; grep chain over docs; `python3 R` | ✅ | ✅ green |
| 16-07-02 | 07 | 6 | AUD-04..AUD-08 | T-16-25, T-16-27 | headless boundary; no bound raised | CTest gates | build `B`; full `HX` suite; registry sync prints `[]` | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

Wave and phase gates (not per-task commands):
- End of each wave: full headless `HX` selection in `B` (inspect `-N` first). Waves: 1 = 16-01 and 16-02 (disjoint files); 2 = 16-03; 3 = 16-04; 4 = 16-05; 5 = 16-06; 6 = 16-07. 16-04 and 16-05 are serialized because they share one worktree and HEAD.
- Phase end (16-07 Task 2, recorded in 16-07-SUMMARY.md): full headless `HX`; registry sync vs `check.REQUIRED` printing `[]`; one sanitizer build + `HX` in `build/audio-headless-san` with each stage timed by `/usr/bin/time -p`, failing if the ctest run stage exceeds 45 s wall (investigate, record, stop; no bound raised); native per-test times of the four audio tests against the +3 s target; `git diff --quiet 2af5861 -- .planning/REQUIREMENTS.md src/host scripts/build_sh2_tracer.py`.
- Out of scope: the canonical native `./scripts/check.sh` / `scripts/check.py` run, installed_* and AppKit. Phase 18 owns them, with the 58 s canonical deadline as its stop condition.

Sampling continuity: every task has an automated command; no three consecutive tasks lack one.

## Wave 0 Requirements

- [x] `tests/audio_access_contract.c` and the `audio_access_contract` CTest — AUD-04, AUD-05 (16-01)
- [x] Literal fault table and Phase 16 rows in `docs/audio-profile.md`, runner re-read label — AUD-04, AUD-07, AUD-08 (16-02)
- [x] `tests/audio_fault_contract.c` and the `audio_fault_contract` CTest — AUD-08 (16-03)
- [x] `tests/audio_slot_player.c` — AUD-05, AUD-07 (16-04)
- [x] `tests/fixtures/audio-slot-cases/` oracle and vectors, `tests/audio_slot_contract_runner.py`, the `audio_slot_contract` CTest — AUD-05, AUD-06, AUD-07 (16-06)
- [x] `scripts/check.py` REQUIRED and identity updates (16-07 only)

## Manual-Only Verifications

All phase behaviors have automated verification. Speaker audibility, absolute level, hardware timing and sound-CPU behavior are not claimed.

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 60s (per-task commands are quick subsets; full suites are wave/phase gates)
- [x] `nyquist_compliant: true` set in frontmatter
- [x] Per-task map rows match the commands run (16-07 Task 2; no row's command changed during execution)
- [x] Phase gates green: headless, registry sync `[]`, sanitizer ctest stage at most 45 s wall (16-07 Task 2)

**Approval:** signed off 2026-11-24 UTC after the 16-07 phase gates: headless `HX` 29/29 in `B` (8.20 s, rerun 8.98 s), registry sync `[]`, sanitizer `HX` 29/29 in `S` with a ctest run stage of 34.42 s wall (threshold 45 s; no `ERROR: AddressSanitizer` or `runtime error:` line), and `git diff --quiet 2af5861 -- .planning/REQUIREMENTS.md src/host scripts/build_sh2_tracer.py` exit 0. No bound, deadline or TIMEOUT was raised. Stage costs are in 16-07-SUMMARY.md.
