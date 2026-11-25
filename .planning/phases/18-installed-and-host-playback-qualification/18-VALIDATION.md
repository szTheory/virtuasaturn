---
phase: "18"
slug: "installed-and-host-playback-qualification"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-25"
---

# Phase 18 — Validation Strategy

> Per-phase validation contract. Detail and the requirement-to-test map live in `18-RESEARCH.md` § Validation Architecture; this file is the sampling contract.

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 4.4.3 + C17 contracts (`host_audio_sink_contract`, `tests/installed/audio_consumer.c`) + Python 3.14 stdlib runners + one ObjC background smoke (`appkit_audio_smoke`, native) |
| **Config file** | `CMakeLists.txt` (targets, CTests, RESOURCE_LOCK groups); `tests/installed/CMakeLists.txt`; `scripts/check.py` `REQUIRED` (exact set, edited only in 18-07; amended D-12 adds host_audio_sink_contract, installed_audio_contract and appkit_audio_smoke: 40 names on Darwin, 38 elsewhere; none removed) |
| **Configure (headless)** | `cmake -S . -B build/audio-headless -DVS_ENABLE_APPKIT=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build/audio-headless` (sanitizer twin `build/audio-headless-san` with `-DVS_ENABLE_SANITIZERS=ON`) |
| **Configure (AppKit-ON, compile-only until a native step)** | `cmake -G "Unix Makefiles" -S . -B build/native -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DVS_ENABLE_SANITIZERS=OFF -DVS_ENABLE_APPKIT=ON` (sanitize twin `build/sanitize`), i.e. scripts/check.py's own arguments; first configured in 18-04; never measured or tested outside N-a..N-d (registry reads with `-N`/`--show-only=json-v1` only) |
| **Quick run command** | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -R '^(host_audio_sink_contract\|qualification_evidence_contract\|audio_profile_contract)$' --output-on-failure --no-tests=error` (inspect with `-N` first) |
| **Full suite command** | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*\|original_game_contract\|appkit_.*)$' --output-on-failure --no-tests=error` (inspect with `-N` first; 31 tests at 60c80f8, 32 from 18-01) |
| **Estimated runtime** | quick under 15 s; full headless about 10-12 s native serial (Phase 17: 31 tests); sanitizer full selection about 32-42 s serial (17-VERIFICATION, 17-05), less with `-j N` (measured in 18-02); canonical checks bounded by the unchanged 58 s each |

## Sampling Rate

- **After every task commit:** that task's `<automated>` command (a quick subset)
- **After every plan wave:** full headless suite in `build/audio-headless` (`-N` inspection first)
- **Before `/gsd-verify-work`:** 18-07 gates (registry sync `[]` for both trees, full headless non-sanitizer and sanitizer selections with `-j N`, protected-path diff, N-c and N-d once each) and 18-08 gates (retained copies equal the 18-07 records, qualification additions-only check, record re-parse)
- **Max feedback latency:** 60 seconds for per-task quick samples. Labeled one-time gates outside that budget: 18-02 Task 2 (nine AppKit-OFF headless suite runs plus a 4 s CTest lock probe), 18-04 Tasks 1-2 (first AppKit-ON configure/builds), and the native stages N-a, N-b, N-c, N-d.

## Per-Task Verification Map

`B` = `build/audio-headless`; `S` = `build/audio-headless-san`; `NB` = `build/native`; `SB` = `build/sanitize`; `HX` = `--fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'`. Plans run in eight sequential waves (shared worktree, build trees and HEAD). Every ctest run is preceded by the same selection with `-N`. Native rows are the only commands that launch AppKit or installed native code; each runs once.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command (abridged) | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|------------------------------|-------------|--------|
| 18-01-01 | 01 | 1 | AUD-13 | T-18-01, T-18-03, T-18-04 | ring/index bounds; scratch sized from profile info; headless only | tracer: header + C contract + CTest | configure + build `B` target; ctest `-R '^host_audio_sink_contract$'` | ❌ W0 (audio_sink.h, contract created here) | ✅ green |
| 18-01-02 | 01 | 1 | AUD-13 | T-18-01..03 | overrun/underrun controls; NOT_READY retry; float round trip; text pins | C contract (TDD) + sanitizer binary | ctest `-R '^host_audio_sink_contract$'` in `B`; `S` binary under `/usr/bin/time -p` without sanitizer lines | ✅ after 18-01-01 | ✅ green |
| 18-02-01 | 02 | 2 | AUD-14 | T-18-05, T-18-06, T-18-07 | three lock groups (vs_build_tree, vs_sh2_tracer, vs_appkit_process); strict registry decode | CTest registry + Python | json-v1 lock-set check in `B`; ctest `-R '^qualification_evidence_contract$'` | ✅ (existing test, new method) | ✅ green |
| 18-02-02 | 02 | 2 | AUD-14 | T-18-05, T-18-08 | lock probe proves serialization; random-order runs detect missing locks; AppKit-OFF trees only; no canonical run | measurement record | scratch CTest lock probe (`-j2`); HX serial, `-j2`, `-j3`, `-j4`, 2x `-j4 --schedule-random` in `S`; serial, `-j2`, `-j3` in `B`; projection from measured `-j(N-1)` walls plus read-only v1.2 evidence; record check of evidence/headless-parallel.json | ❌ W0 (record created here) | ✅ green |
| 18-03-01 | 03 | 3 | AUD-12 | T-18-09..11 | bounded image read; O_EXCL output; strict child decode | tracer: dev consumer + harness | build `B` target installed_audio_consumer; `installed_consumer.py --audio-public-only` pcm sha256 == Phase 17 literal | ❌ W0 (audio_consumer.c created here) | ✅ green |
| 18-03-02 | 03 | 3 | AUD-12 | T-18-11, T-18-12 | exact control codes; literal drift control with mutations | consumer + harness + Python | `--audio-public-only` five codes in `B`; ctest `-R '^qualification_evidence_contract$'`; same harness in `S` | ✅ after 18-03-01 | ✅ green |
| 18-04-01 | 04 | 4 | AUD-13 | T-18-13, T-18-14 | fixed manual-mode order; no microphone-side node | compile-only AppKit-ON + source order check | configure `NB` (check.py args); build 3 AppKit targets; order check; input-node count 0 over comment-stripped code | ✅ | ✅ green |
| 18-04-02 | 04 | 4 | AUD-13 | T-18-15, T-18-16 | live refused before image read and NSApplication with a unique stderr marker; bounded render/capture | compile-only + source order check | build `NB` and `SB` AppKit targets; main.m refusal-order and `audio_live_refused` marker check | ✅ | ✅ green |
| 18-04-03 | 04 | 4 | AUD-12, AUD-13 | T-18-17 | closed copy list; over-cap payload reportable; cap raised only by measured need; above 262,144 stops for the owner | reader-only inventory + HX | in-process over-cap control (`inventory_report` with TOTAL_CAP 1); `--inventory-only` cap rule; py_compile; full HX in `B` | ✅ | ✅ green |
| 18-05-01 | 05 | 5 | AUD-13 | T-18-18..21 | policy postcondition before observation; swizzles refuse; probe offset/error recorded, not gated | headless sanitizer + compile-only + runner self-test | `host_audio_sink_contract` (with `reference_helper`) in `B` via ctest and `S` binary direct; build smoke in `NB`/`SB`; `appkit_audio_runner.py --self-test` (no AppKit child) | ❌ W0 (smoke, runner, audio_reference.h created here) | ✅ green |
| 18-05-02 | 05 | 5 | AUD-13 | T-18-20..22 | refusals carry `--image` and a background flag and need the refusal marker; child deadlines 16.5 s < overall 18 s < TIMEOUT 20; atomic record | registry + self-test | `ctest -N -R '^appkit_audio_smoke$'` in `NB`; json-v1 shows no fixture, TIMEOUT 20, lock exactly vs_appkit_process and installed_consumer holding vs_build_tree + vs_appkit_process; self-test | ✅ after 18-05-01 | ✅ green |
| 18-05-03 | 05 | 5 | AUD-13 | T-18-18, T-18-19, T-18-23 | **native N-a**, once, background-only; approval basis and observation coverage documented | AppKit offline-render host test | freshness `--check`; `-N`; `pgrep -x` checks; `ctest --test-dir NB -R '^appkit_audio_smoke$'` once, then once more on the owner-approved renewal after the first run failed on a test defect (18-08: row amended); retained-record check | ❌ W0 (preflight, freshness script created here) | ✅ green (renewed run; first run ❌ red, retained in evidence/N-a/run-1-failed/) |
| 18-06-01 | 06 | 6 | AUD-12 | T-18-24..26 | closed copy; digest tie fails closed | reader-only + registry | py_compile; `--inventory-only`; json-v1 shows DEPENDS containing original_audio_game_contract, FIXTURES_REQUIRED containing installed_route, lock vs_build_tree on installed_audio_contract | ✅ | ✅ green |
| 18-06-02 | 06 | 6 | AUD-12 | T-18-24, T-18-25 | synthetic audio evidence mutations; digest-tie unit | Python offline + HX | `python3 -B tests/installed_copy_contract.py`; full HX in `B` (32) | ✅ | ✅ green |
| 18-06-03 | 06 | 6 | AUD-12 | T-18-27 | **native N-b**, once, serial, background-only; 40 s deadline headroom recorded | installed/relocated route | freshness `--check`; `-N` (7 tests); `pgrep -x`; `ctest --test-dir NB -j1 -R <7 names>` once; normalized summary check | ✅ | ✅ green |
| 18-07-01 | 07 | 7 | AUD-12..AUD-14 | T-18-28, T-18-29 | REQUIRED equals registry (40 on Darwin, additions only); deadline unchanged | Python + record re-parse | registry sync `[]` for `B` and `NB`; cost_record unit; installed_graphics_public guard; ctest `-R '^(audio_profile_contract\|audio_oracle_self_check)$'` | ✅ | ✅ green |
| 18-07-02 | 07 | 7 | AUD-14 | T-18-30..32 | **native N-c then N-d**, once each, sequential; over 58 s = AUD-14 unmet, stop for owner | canonical checks | HX `-j N` in `B` and `S` (timed); protected-path diff; freshness; `-N`; `pgrep -x`; `./scripts/check.sh`; `./scripts/check.sh --sanitize`; evidence/N-c and evidence/N-d record check | ✅ | ✅ green |
| 18-08-01 | 08 | 8 | AUD-14 | T-18-34, T-18-35 | retained copies byte-identical; no private paths | records gate | sha256 equality vs evidence/N-c, N-d; README present; path gate | ❌ W0 (v1.3-evidence created here) | ✅ green |
| 18-08-02 | 08 | 8 | AUD-12..AUD-14 | T-18-33 | additions-only qualification; unobserved list stated | docs gate | heading present; numstat additions-only; `## For verification` present; record re-parse | ✅ | ✅ green |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

Wave and phase gates (not per-task commands):
- End of each wave: full headless HX selection in `B` (inspect `-N` first). Waves: 1 = 18-01; 2 = 18-02; 3 = 18-03; 4 = 18-04; 5 = 18-05; 6 = 18-06; 7 = 18-07; 8 = 18-08.
- Native order (dependency order, each at most once plus one bounded diagnosis): N-a (18-05) -> N-b (18-06, `-j1`) -> N-c -> N-d (18-07). No pre-consolidation canonical check is ever run, and no AppKit-ON tree is measured or tested outside these four stages. N-d runs only after N-c passes. A sanitizer wall above 58 s records AUD-14 unmet and stops for the owner (no bound edit, no coverage reduction).
- Phase end (18-07 then 18-08): registry sync `[]` for `B` (REQUIRED minus appkit_background_smoke and appkit_audio_smoke) and `NB` (REQUIRED); HX with `-j N` in `B` and `S`; `git diff --quiet 60c80f8 -- .planning/REQUIREMENTS.md src/core.c src/scsp.c src/scsp.h include tests/fixtures tests/original_audio_game_runner.py tests/original_audio_game_consumer.c tests/appkit_background_smoke.m tests/appkit_host_runner.py`; N-c and N-d; retained v1.3 copies; qualification additions-only.

Sampling continuity: every task has an automated command; no three consecutive tasks lack one.

## Wave 0 Requirements

- [x] `src/host/macos/audio_sink.h`, `tests/host_audio_sink_contract.c` and the `host_audio_sink_contract` CTest — AUD-13 (18-01)
- [x] RESOURCE_LOCK groups, `test_resource_lock_groups`, `evidence/headless-parallel.json` — AUD-14 (18-02)
- [x] `tests/installed/audio_consumer.c`, dev target, `audio_public`/`validate_audio`, `test_audio_consumer_literal_drift` — AUD-12 (18-03)
- [x] `tests/appkit_audio_smoke.m`, `tests/appkit_audio_runner.py`, `tests/audio_reference.h` (+ `reference_helper` case), the `appkit_audio_smoke` CTest, `18-BACKGROUND-PREFLIGHT.md`, `preflight_fresh.py` — AUD-13 (18-05)
- [x] `installed_audio_contract` CTest and `--validate audio` digest tie — AUD-12 (18-06)
- [x] `scripts/check.py` REQUIRED (40 on Darwin), identities, `-j N` and cost-record updates (18-07 only)
- [x] `.planning/milestones/v1.3-evidence/` and the qualification delta (18-08)

No framework install: CTest, Python 3 stdlib, the system AppKit/AVFAudio frameworks and the existing SH-2 binutils tree are present.

## Manual-Only Verifications

No owner UAT is planned; every phase behavior has an automated owner. Unobserved by design (stated in docs/qualification.md by 18-08): speaker audibility; hardware accuracy (44.1 kHz output timing, the DAC); sound-CPU behavior; contact with system audio services or hardware below the framework; the live `--audio-live` playback path; the profile-only `--audio-live` refusal branch (source-order check only, never launched without a background flag).

For verification (surfaced in 18-08-SUMMARY.md `## For verification`): the native stages are N-a..N-d only; any stage the environment could not run (desktop-service access) is recorded unobserved, never worked around by foreground activation; `installed_audio_contract` is coupled to `original_audio_game_contract` by DEPENDS; installed partition invariance is a prefix only (through 1,835,008 ticks); the aggregate copy cap rises to 262,144 with its measured payload recorded; the sanitized AppKit audio smoke is first observed in N-d (its non-AppKit parts, audio_sink.h and tests/audio_reference.h, run headless under ASan/UBSan first; it also runs inside N-c); N-b runs serially and vs_appkit_process keeps the two AppKit process groups apart under `-j N`; the graphics-twin lever is rejected; `ctest -j N` is capacity, not consolidation, and serial remains the documented fallback.

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies
- [x] Sampling continuity: no 3 consecutive tasks without automated verify
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 60s (per-task commands are quick subsets; one-time gates and native stages are labeled)
- [x] `nyquist_compliant: true` set in frontmatter
- [x] Per-task map rows match the commands run (18-08 Task 2; one row amended, 18-05-03)
- [x] Phase gates green and native stages N-a..N-d passed or dispositioned (18-07 Task 2)

**Approval:** validated 2026-11-25 (18-08).

Basis: every gate passed and every native stage N-a..N-d passed. N-a passed on the one owner-approved renewed run: its first run failed on two defects in the test itself, got its one bounded diagnosis and stopped for the owner decision "Fix test, one more run" (AUTONOMY.md, 2026-11-25). Both N-a records are retained, and the failed run does not count as passing. N-b passed 7/7 serially in 16.38 s. N-c passed 40/40 in 21.31 s and N-d passed 40/40 in 43.38 s, once each under the unchanged 58 s deadline, so AUD-14 is observed met. No stage was recorded unobserved for desktop-service access. Every Phase 18 native allowance is consumed. Speaker audibility, hardware accuracy and sound-CPU behavior remain unobserved (docs/qualification.md, Phase 18 delta).
