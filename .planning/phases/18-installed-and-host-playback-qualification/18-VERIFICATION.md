---
phase: 18-installed-and-host-playback-qualification
verified: 2026-11-25T22:30:00Z
status: human_needed
score: 5/5 roadmap truths verified; 35/35 plan must-have truths verified (2 with disclosed, owner-visible narrowing)
covered_files:
  - .planning/AUTONOMY.md
  - .planning/milestones/v1.3-evidence/README.md
  - .planning/milestones/v1.3-evidence/native.json
  - .planning/milestones/v1.3-evidence/sanitize.json
  - .planning/phases/18-installed-and-host-playback-qualification/18-01-PLAN.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-01-SUMMARY.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-02-PLAN.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-02-SUMMARY.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-03-PLAN.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-03-SUMMARY.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-04-PLAN.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-04-SUMMARY.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-05-PLAN.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-05-SUMMARY.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-06-PLAN.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-06-SUMMARY.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-07-PLAN.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-07-SUMMARY.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-08-PLAN.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-08-SUMMARY.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-BACKGROUND-PREFLIGHT.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-REVIEW-FIX.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-REVIEW.md
  - .planning/phases/18-installed-and-host-playback-qualification/18-VALIDATION.md
  - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-a/appkit-audio-evidence.json
  - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-a/run-1-failed/appkit-audio-evidence.json
  - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-b/installed-summary.json
  - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-c/check-summary.json
  - .planning/phases/18-installed-and-host-playback-qualification/evidence/N-d/check-summary.json
  - .planning/phases/18-installed-and-host-playback-qualification/evidence/headless-parallel.json
  - CMakeLists.txt
  - docs/audio-profile.md
  - docs/original-audio-game.md
  - docs/qualification.md
  - scripts/check.py
  - src/host/macos/appkit_host.h
  - src/host/macos/appkit_host.m
  - src/host/macos/audio_sink.h
  - src/host/macos/main.m
  - tests/appkit_audio_runner.py
  - tests/appkit_audio_smoke.m
  - tests/audio_reference.h
  - tests/host_audio_sink_contract.c
  - tests/installed/CMakeLists.txt
  - tests/installed/audio_consumer.c
  - tests/installed_consumer.py
  - tests/installed_copy_contract.py
  - tests/qualification_evidence_contract.py
covered_digest: "v4:sha256:babb5a8cd8c4e7194012255edb10ca2ed8fe44a49b825f39e8597fb3f5641f3a"
behavior_unverified: 0
overrides_applied: 0
human_verification:
  - test: "Owner accepts the 14 Phase 18 requirement readings that docs/qualification.md (Phase 18 delta, 'Requirement readings') surfaces 'for owner acceptance at phase verification'. Three of them narrow what the requirements claim: (1) AUD-13 'no speaker output' rests on the documented AVAudioEngine manual-offline contract, the start-order proof and 0 realtime starts, not on observation; device or coreaudiod contact below AVFAudio is unobserved. (4) AUD-12 installed partition invariance covers a prefix only, through 1,835,008 ticks or 3,584 frames; the full schedule is proven by original_audio_game_contract on the byte-identical archive 450508ea. (6) The copy cap rose from 196,608 to 262,144 on a measured 229,097-byte payload, and 1,866 B of headroom is left."
    expected: "Owner accepts these readings, or names the one that must be strengthened"
    why_human: "These are claim-boundary and tradeoff decisions recorded as owner-visible. The code and evidence match them, but only the owner can accept the narrowed reading."
  - test: "Owner confirms that N-d (./scripts/check.sh --sanitize) was inside the 2026-11-25 approval. The original approval (commit 44510c2) says 'the native canonical check'. The words saying the sanitizer canonical run is covered were added at plan-check (e651cc6), on the basis of the wording of the question the owner answered, and that question text is not kept in the repo."
    expected: "Owner confirms that the sanitizer canonical run was authorized. N-d has already run once and passed."
    why_human: "This is about how far the owner's authority reaches. A verifier cannot settle it from the code."
  - test: "Owner accepts deferring all five review warnings in 18-REVIEW-FIX.md. Two of them weaken future gates. WR-01: UBSan runs in recover mode and the runner never gates the sanitizer flags, so a future UB report would not fail a run. WR-04: the profile-5 reloadImage/resetWithRingFrames/resume path ships untested; main.m does not reach it today."
    expected: "Owner accepts the deferral, with fixes tied to the next native authority, or asks for the headless-only fixes (WR-01 runner gate, WR-02, WR-03, WR-05) now. A headless fix would make the retained records describe untested sources."
    why_human: "Any fix changes sources that the spent native evidence is bound to, so this is a tradeoff decision."
---

# Phase 18: Installed and host playback qualification - Verification Report

**Phase goal:** Independent packaged consumers reproduce the audio expectations, the native host plays the FIFO through a background-safe offline path, and canonical checks accept the new route without weakening prior coverage.
**Verified:** 2026-11-25
**Status:** human_needed. Every truth is verified. Three owner acceptance or decision items remain, and none of them is a code gap.
**Re-verification:** No. This is the initial verification.

**Native boundary.** No AppKit or native binary, `installed_*`, `original_game_contract`, `appkit_*` test or `check.sh`/`check.py` was launched. Native behavior was judged only from the retained records. Those records are bound to HEAD as follows:
- All 92 source identities in N-c and N-d equal the sha256 of the HEAD files.
- The v1.3-evidence `native.json` and `sanitize.json` are byte-identical to N-c and N-d (`cb1dcaf8…` and `1dfd9e6f…`).
- The build-tree `check-evidence.json` (`c4a30934…` and `4edb2116…`) and `appkit-audio-evidence.json` (`35a10d2e…` and `5f529961…`) equal the digests recorded in N-c and N-d. The invocation ids match.
- The `virtuasaturn-appkit` and `appkit_audio_smoke` binaries in `build/native` and `build/sanitize` hash to the recorded identities. The N-a renewed run, N-c and N-d used the same host source, runner and binaries.
- CTestCostData corroborates the once-only discipline:
  - `build/native` `appkit_audio_smoke` has 2 passing runs, averaging 2.377 s. That equals (3.02 + 1.737)/2, which is the renewed N-a plus N-c. The failed first run is listed only in LastTestsFailed, dated 15:02.
  - `build/sanitize` shows each new test once (N-d).

## Goal Achievement

### Observable Truths (ROADMAP success criteria)

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | SC1 / AUD-12. One installed and relocated public consumer reproduces the stream and game-audio expectations against the packaged canonical core. It reuses the existing package and process controls with no duplicate setup. | VERIFIED (prefix-only partition, disclosed) | **The consumer.** `tests/installed/audio_consumer.c` includes only `core.h` and libc. With literals it checks: profile-5 metadata, profiles 1-4 unavailable, four refusal checks covering null, overlap, unsupported profile, short capacity and the 33rd-advance overflow, `frames == ticks/512`, 17 checkpoints, cue windows, 544 nonzero frames and peak 16,256. **The route.** `audio_public` runs through the shared `run()`. N-b counts are installs 1, relocations 1, primary configure 1, primary build 1 and audio consumers 5. In N-b, N-c and N-d the five children are exact, and the PCM sha256 `12e55fe4…997b` equals Phase 17. The installed archive `450508ea` equals the in-tree `core_archive`, so the full-schedule invariance in `original_audio_game_contract` applies to the same bytes. **My headless reruns.** The positive run and all 4 control codes passed, and the PCM sha256 matched, in both `build/audio-headless` and `-san` (`UBSAN_OPTIONS=halt_on_error=1`). |
| 2 | SC2 / AUD-13. Automated AppKit runs drain the FIFO into offline rendering with no speaker output and no focus change. Rendered frames equal produced frames, underrun and overrun are counted, and live playback stays owner-optional. | VERIFIED (by documented contract for "no speaker output") | **Code.** `appkit_host.m`: pace drains after every advance through `vs_host_audio_advance`, with one NOT_READY retry leading to "Audio drain stalled". `renderPending` makes renders of at most 512 frames and requires Success and an exact frameLength. The engine order is init, enable offline, attach, mainMixer, connect, start. There is no `inputNode`. The smoke swizzle refuses any start outside offline manual mode. **Records (N-a renewed, N-c, N-d).** produced, enqueued, pulled, source frames, engine frames, sample time and the core frame id are all 10,240. Overrun, underrun, NOT_READY and pending are 0. The pulled bytes equal a reference instance on a different partition. Engine against pulled is offset 0 with 0 LSB error. The underrun control (16 frames) and the overrun control (128 frames) both move. Policy is 2 before, after and at the end. All 9 unsafe counters are 0, every safety sample has windows 0 and active false, realtime_starts is 0 and live_engine_constructed is 0. **Live path.** In `main.m`, `--audio-live` is accepted only with `--profile audio` and no background flag. It is refused with the `audio_live_refused` marker before the image is read or NSApplication exists, and the 3 launched refusals passed. |
| 3 | SC3 / AUD-14. Native and sanitizer canonical checks pass under unchanged time limits, consolidating where needed and never raising a bound without a measured reason. Stage costs and coverage dispositions are retained. | VERIFIED | **Runs.** N-c passed 40/40 in 21.31 s and N-d passed 40/40 in 43.38 s, against 58 s. Both 58 s expressions in `check.py` are byte-unchanged, and `git diff 60c80f8` shows no edit to an existing TIMEOUT or to the 40 s, 45 s or 14 s bounds. **Bound raised.** The one raised bound is the copy aggregate cap, 196,608 to 262,144. The payload was measured at 229,097 bytes, and the current reader-only inventory gives 260,278. **Costs.** Stage tables, N=4 on 18 CPUs, load averages, the critical path and lever dispositions are retained in v1.3-evidence and docs/qualification.md, and they match the records. |
| 4 | SC4. Qualification records state that speaker audibility, hardware accuracy and sound-CPU behavior remain unobserved. | VERIFIED | The docs/qualification.md Phase 18 "Unobserved" list (lines 1292-1307) and the v1.3-evidence README "Claim boundary" both state this. They also list device contact below AVFAudio, the live path, the profile-only refusal branch and foreground behavior. |
| 5 | Goal clause: "without weakening prior coverage". | VERIFIED | **REQUIRED.** It goes from 37 to 40 names, all added and none removed; `installed_graphics_public` is kept. **Registry.** N-c and N-d test sets equal REQUIRED. The AppKit-OFF registry sync is `[]` (38). **Tests.** Edits to existing tests only widen assertions (AVFAudio added to the AppKit link check, the cap read from `installed_consumer`). The protected paths (core, scsp, include, fixtures, Phase 17 runner and consumer, `appkit_background_smoke.m`, `appkit_host_runner.py`) are unchanged since 60c80f8. **Status text.** The profile 3/4 strings are byte-identical to 60c80f8, and the host still refuses profiles 1-2. |

**Score:** 5/5 roadmap truths, plus 35/35 plan must-have truths across 18-01 to 18-08. No truth is present-but-behavior-unverified. The behavioral truths are backed by retained native test runs bound to HEAD, and by the headless sink tests I ran.

### Plan must-haves: notes on truths that deviate from their literal wording

- **18-05 T4, "N-a ran exactly once … never a rerun".** It ran twice. The first run failed on two test defects: smoke input pre-fill overflowed the 16-slot queue, and a boxed boolean serialized as `1`. It got one bounded diagnosis and stopped. The owner then approved exactly one renewed run (AUTONOMY.md, 2026-11-25), and that run passed.
  - The owner's terms were met. The fix 835a535 touches only test files (`appkit_audio_smoke.m`, `appkit_audio_runner.py`, `host_audio_sink_contract.c`). The host source `6a6ef75b` and app binary `7ba3121c` are the same in both records. The `host_input_order` headless replica passes, and I reran it under ASan/UBSan.
  - The intent holds: there was no unauthorized rerun.
- **AUD-13 identities were observed in the smoke's host configuration, not the production one.** The smoke uses uneven chunks {997,4096,211,17} at 1 ms and a reference at a regular 4,096-tick partition. The production setting (4,096 ticks, 1/60 s) was only launched for 0.2 s with exit 0, and gates no counters. The headless sink contract covers both partitions.

### Required Artifacts

| Artifact | Status | Details |
|---|---|---|
| `src/host/macos/audio_sink.h` | VERIFIED | SPSC ring, counters, drain/advance with retry, pull/pull_f32, scope text table; wired into `appkit_host.m` and the headless contract |
| `tests/host_audio_sink_contract.c` | VERIFIED | 12 TAP cases pass in my headless and ASan/UBSan runs |
| `tests/installed/audio_consumer.c` + `installed_consumer.py` audio wiring | VERIFIED | in COPY_MANIFEST; built in the relocated tree; `validate_audio` + `--validate audio` digest tie |
| `src/host/macos/appkit_host.m`, `main.m` | VERIFIED | VSAudioOutput, profile-5 drain/render, label 5 from `vs_host_scope_text`, `--profile audio`, live refusal |
| `tests/appkit_audio_smoke.m`, `tests/appkit_audio_runner.py` | VERIFIED | hard identity gates (runner lines 267-303); `--self-test` passes (Python-only children) |
| `scripts/check.py` | VERIFIED | REQUIRED +3, `-j min(4,cpu)`, appkit-audio unlink + invocation check, cost record |
| `evidence/N-a..N-d`, `headless-parallel.json`, `v1.3-evidence/` | VERIFIED | internally consistent; identities equal HEAD |

### Key Link Verification

| From | To | Status |
|---|---|---|
| `appkit_host.m` pace | `vs_host_audio_advance` / `renderPending` | WIRED (lines 548-562) |
| `appkit_host.m` source block | `vs_host_audio_pull_f32` via `VSAudioSourceRender` | WIRED |
| `prepareView` label 5 | `vs_host_scope_text` | WIRED (line 437) |
| `installed_audio_contract` | `installed_consumer.py --validate audio`, DEPENDS `original_audio_game_contract` | WIRED (CMakeLists 486-490) |
| `appkit_audio_smoke` CTest | runner, TIMEOUT 20, `RESOURCE_LOCK vs_appkit_process` | WIRED; installed_consumer holds `vs_build_tree;vs_appkit_process` |
| `check.py` | `build/<mode>/appkit-audio/appkit-audio-evidence.json` (status pass, same invocation) | WIRED; the invocation ids match in both trees |
| `native.json`/`sanitize.json` | N-c/N-d | byte-identical (sha256) |

### Behavioral Spot-Checks (headless only)

| Behavior | Command | Result |
|---|---|---|
| Headless selection | `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*\|original_game_contract\|appkit_.*)$' -j 4` (after `-N`: 32 tests, none excluded-class) | PASS 32/32 in 2.99 s |
| Sink contract under sanitizers | `UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/audio-headless-san -R '^host_audio_sink_contract$'` | PASS 12/12, no runtime error |
| Installed audio consumer (dev twin) | `installed_consumer.py --build-dir build/audio-headless[-san] --audio-public-only` | pass, five exact codes, sha256 `12e55fe4…997b` in both trees |
| Copy inventory (reader-only) | `installed_consumer.py --build-dir build/native --inventory-only` | pass 260,278 / 262,144 |
| Runner self-test (Python children only) | `appkit_audio_runner.py --self-test …` | passed (14 main, 5 serialization and 3 lint mutations rejected) |
| Preflight binding | `preflight_fresh.py --check` | fresh: 16 files |
| AppKit-OFF registry sync | `ctest -N` vs REQUIRED minus 2 Darwin names | `[]` (38) |

**Probe execution.** No `scripts/*/tests/probe-*.sh` exists, and this phase declares none. The native probe is the `--control probe` child of `appkit_audio_smoke`, which is spent. In every native record it passed: 343 renders, 32,768 frames for each of the three counters, offset 0, 0 LSB, and every call on the main thread.

### Requirements Coverage

| Requirement | Plans | Status | Evidence |
|---|---|---|---|
| AUD-12 | 03, 04, 06, 07, 08 | SATISFIED (prefix-only partition disclosed) | Truth 1 |
| AUD-13 | 01, 04, 05, 07, 08 | SATISFIED ("no speaker output" by contract plus 0 realtime starts) | Truth 2 |
| AUD-14 | 02, 07, 08 | SATISFIED | Truths 3 and 4 |

No requirement is orphaned: REQUIREMENTS.md maps only AUD-12, AUD-13 and AUD-14 to Phase 18. Their rows still read "Pending" because the orchestrator forbade the edit (18-08 deviation 3). Marking them is a post-verification state step.

### Disclosed items, evaluated

1. **N-a failure and renewal.** Both records are retained, and each is internally consistent: the run-1 failure is `audio_main_child:fail:guest_time_or_fault` at tick 0 with safety held. The renewal stayed within the owner's terms (see the plan notes above).
2. **Owner decisions.** The background-only approval (44510c2) and the renewal (43ed3eb) are recorded. The sanitizer-path coverage was added by the agent at plan-check (e651cc6) and needs owner confirmation (human item 2).
3. **Prefix-only installed partition.** Judged against AUD-12's wording, which asks the consumer to reproduce the expectations. The full PCM is reproduced exactly. Partition invariance is shown on the prefix, and in full in-tree on the byte-identical archive. Accepted as satisfying, and surfaced for the owner (human item 1).
4. **Cap raise.** It has a measured reason, it is a size bound and not a time limit, and it is consistent with AUD-14. Compacting `audio_consumer.c` changed only comments and whitespace (per 18-06), and the consumer still passes every check. The 1,866 B of headroom is fragile (WR-05).
5. **D-11 margins.** These are observed, not failures:
   - `ctest -j 4` is capacity, guarded by the lock groups.
   - The sanitizer `installed_consumer` used 32.26 s of its 40 s internal deadline (81 %).
   - The sanitizer build took 7.22 s against the 8 s trigger.
   - The `$TMPDIR` churn risk is about 0.2 % per run. It would cause a false failure, not a false pass.

   The next canonical run should watch these.
6. **AUD-13 unobserved items.** Correctly stated in the docs and README: audibility, device contact, the live path, foreground behavior and the profile-5 reload path (WR-04). None of these is required by the AUD-13 wording.
7. **Review warnings.**
   - **WR-01.** The retained sanitize record (the build-tree file whose hash matches N-d) shows stderr_bytes 0 and both sanitizer flags false for the probe, main and production children. The N-d `build/sanitize/Testing/Temporary/LastTest.log` (40 tests, 0 failed) has no `runtime error:` or `AddressSanitizer` text. The claim is confirmed, and this run's sanitizer pass is not hollow. The gate weakness stays for future runs.
   - **WR-02.** `input_touches` and `config_changes` are 0 in all four records.
   - **None of WR-01 to WR-05 undermines a must-have.** They weaken future gating or robustness (human item 3).
8. **Phase 15-17 overrides.** Not re-raised.

### Anti-Patterns Found

No TBD, FIXME, XXX, TODO, HACK or placeholder markers appear in the 17 phase-modified source and doc files. The review's IN-04 notes several sub-gates that cannot fail (offset search ≤16 against OFFSET_LIMIT, the `max(1,…)` bound, self-compared identities). These are Info. The exact frame-count gates that carry AUD-13 are real and independent.

### Human Verification Required

1. **Owner acceptance of the requirement readings.** Especially readings 1, 4 and 6: the offline claim boundary, the prefix-only installed partition, and the cap raise with its 1,866 B headroom. Expected: accepted, or the one to strengthen is named.
2. **Owner confirmation that N-d was authorized.** The sanitizer wording was added at plan-check, and the question text is not retained. Expected: confirmed.
3. **Owner acceptance of the deferred review warnings,** WR-01 and WR-04 in particular. Expected: deferral accepted, or the headless fixes requested, knowing they unbind the retained records.

Optional, and not required by AUD-13: a foreground `--profile audio --audio-live` listen on the owner's machine. It needs new native authority.

### Gaps Summary

None found. Each roadmap success criterion and plan must-have is backed by code and by retained native records that hash to HEAD. Where I was allowed to run the checks headlessly, I re-ran them and they passed. The status is human_needed only because the project's own qualification record defers owner acceptance of its readings to this verification, and because two decisions about authority and deferral belong to the owner.

---

_Verified: 2026-11-25_
_Verifier: Claude (gsd-verifier)_
