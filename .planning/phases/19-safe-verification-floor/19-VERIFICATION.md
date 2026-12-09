---
phase: 19-safe-verification-floor
verified: 2026-12-09T03:06:15Z
status: passed
score: 4/4 roadmap success criteria and 8/8 requirements verified
covered_files:
  - .planning/config.json
  - .planning/milestones/v1.3-phases/15-audio-profile-stream-seam-and-oracle-provenance/15-SECURITY.md
  - .planning/milestones/v1.3-phases/16-scsp-pcm-slot-engine/16-SECURITY.md
  - .planning/milestones/v1.3-phases/17-original-audible-guest-and-headless-proof/17-SECURITY.md
  - .planning/milestones/v1.3-phases/18-installed-and-host-playback-qualification/18-SECURITY.md
  - .planning/phases/19-safe-verification-floor/19-01-PLAN.md
  - .planning/phases/19-safe-verification-floor/19-01-SUMMARY.md
  - .planning/phases/19-safe-verification-floor/19-02-PLAN.md
  - .planning/phases/19-safe-verification-floor/19-02-SUMMARY.md
  - .planning/phases/19-safe-verification-floor/19-03-PLAN.md
  - .planning/phases/19-safe-verification-floor/19-03-SUMMARY.md
  - .planning/phases/19-safe-verification-floor/19-04-PLAN.md
  - .planning/phases/19-safe-verification-floor/19-04-SUMMARY.md
  - .planning/phases/19-safe-verification-floor/19-05-PLAN.md
  - .planning/phases/19-safe-verification-floor/19-05-SUMMARY.md
  - .planning/phases/19-safe-verification-floor/19-06-PLAN.md
  - .planning/phases/19-safe-verification-floor/19-06-SUMMARY.md
  - .planning/phases/19-safe-verification-floor/19-07-PLAN.md
  - .planning/phases/19-safe-verification-floor/19-07-SUMMARY.md
  - .planning/phases/19-safe-verification-floor/19-LAUNCH-CHECK.md
  - .planning/phases/19-safe-verification-floor/19-REVIEW-DISPOSITION.md
  - .planning/phases/19-safe-verification-floor/19-REVIEW.md
  - .planning/phases/19-safe-verification-floor/19-SECURITY.md
  - AGENTS.md
  - CMakeLists.txt
  - README.md
  - docs/api-contract.md
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - scripts/build_sh2_tracer.py
  - scripts/check.py
  - scripts/check.sh
  - scripts/sh2_vdp1_admission.py
  - src/core.c
  - src/scsp.c
  - tests/appkit_audio_runner.py
  - tests/audio_fault_contract.c
  - tests/audio_profile_contract.c
  - tests/bounded_process.py
  - tests/graphics_profile_contract.c
  - tests/installed/CMakeLists.txt
  - tests/installed_consumer.py
  - tests/profile6_contract.c
  - tests/qualification_evidence_contract.py
  - tests/sanitizer_halt_contract.py
  - tests/sanitizer_halt_control.c
covered_digest: "v4:sha256:85b73ac7782110e8041128cd3254c4964631873c49243a59158086b51fe445a6"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 19: Safe verification floor - Verification Report

**Phase Goal:** A developer can verify the project without launching native targets by accident, and a passing check can no longer hide a sanitizer report, an unclassified test or an unaudited threat.
**Verified:** 2026-12-09
**Status:** passed (with a stated list of unobserved items and advisory findings, below)
**Re-verification:** No prior `gaps:`; this refresh re-evaluated the initial verdict against the current tree after Phase 23 changed shared files.

Method: current source inspection, the refreshed 24-file Phase 19 code review, the current-source security audit, the current headless record, and retained Phase 19 records. No check script, test, build, CTest command, native command, installed-consumer command, AppKit runner or host load was run during this refresh. The current headless record (`build/headless/headless-evidence.json`, produced 2026-12-08T21:30:03 from the Phase 23 frozen-source run at `cc87471`) passes 43/43 with `canonical: false`; its 137 recorded source-identity hashes match the current tree exactly (0 missing, 0 mismatched), so the record is bound to the current frozen source. The older sanitizer record (`build/headless-sanitize/headless-evidence.json`, 2026-12-05, 41 tests) fails at one guest graphics child timeout and is reported below.

## Roadmap success criteria

| # | Criterion | Status | Evidence |
|---|-----------|--------|----------|
| 1 | One headless check with a sanitizer variant, explicit allowlist, fails on unclassified or unexpected selection, native not run, non-canonical record, serial under load; bare macOS command refuses before configuring; README, AGENTS.md and the automatic test command agree | VERIFIED | See below |
| 2 | Sanitizer report fails a run including output-matched tests (must-fail control); audio host record fails under input-touch and config-change mutations; runner self-test is a headless test | VERIFIED | See below |
| 3 | Headroom restored by splitting, no bound raised; installed, relocated consumer runs without native targets, evidence non-canonical | VERIFIED | See below |
| 4 | Phases 15-18 independently audited with file-and-line evidence, no open high threat; VDP2 recheck states result and limits; profiles 3-5 unchanged | VERIFIED | See below |

### Criterion 1 evidence

- `scripts/check.sh` accepts only `--headless|--native|--sanitize`. `check.py` `select_mode` (scripts/check.py:146-153) raises `native_flag_required` on Darwin with neither flag; `main()` returns 2 (:275-281) before the scrub (:288), `build.mkdir` (:293) and any child. `--headless` and `--native` are mutually exclusive (argparse group, `allow_abbrev=False`).
- HEADLESS is a 43-name literal (scripts/check.py:47-59), NATIVE a literal of 5 plus the 2 AppKit tests on Darwin; `check_selection_sets` (:165-171) fails on empty, overlap or a union different from REQUIRED, so a new test must be classified. Current sets: HEADLESS 43, NATIVE 5 (7 on Darwin), REQUIRED 48 (50 on Darwin); disjoint and complete, confirmed by AST evaluation and by the passing run. `check_registry` and `check_headless_selection` (:190-231) verify the registry and filtered json-v1 selection (exact name equality, no `FIXTURES_` property, no native command or `--native`) before the run. The run argv is one `-R ^(...)$` allowlist plus `--fixture-exclude-any .*`.
- The Phase 19 original phase-end records show both modes passed with 35 selected tests, `canonical: false`, and 7 native names not run (19-07-SUMMARY.md). The current plain record (`build/headless/headless-evidence.json`) passes with 43 tests, `canonical: false`, and the same 7 names not run; its recorded test set equals the current HEADLESS literal exactly. The older sanitizer record is `fail`, correctly identifying `original_graphics_game_contract` as `child_timeout`; no sanitizer report is recorded. This later failure is an unrelated graphics observation and does not erase the historical Phase 19 sanitizer pass.
- Serial under load: `parallel_level` (:155-159) returns 1 when load is unknown or above the CPU count; the pure tests use a simulated load value (owner decision, 19-CONTEXT.md). The phase-end runs also happened to record level 1 under real incidental load (24-25 on 18 CPUs); the current Phase 23 record ran at level 4 with load 3.17 on 18 CPUs.
- Headless uses a separate 300 s deadline (`HEADLESS_DEADLINE`, :63), canonical 58 s unchanged.
- Docs boundary: README.md, AGENTS.md and the two fixture READMEs contain only `--headless` / `--native` forms of the command (README lines 22-37; AGENTS.md lines 79-96); `.planning/config.json` `workflow.test_command` is `./scripts/check.sh --headless`; `docs/qualification.md` carries the Phase 19 delta. The carried 19-02 Task 3 negative check holds: no live instruction runs the check without a mode flag.
- Native opt-in: `VS_ENABLE_NATIVE_TESTS` defaults OFF (CMakeLists.txt:13); AppKit tests register only under `APPLE AND VS_ENABLE_APPKIT AND VS_ENABLE_NATIVE_TESTS` (:111, :561). Current source selection checks both cache values are OFF and rejects native command basenames before any selected tests run (`scripts/check.py:207-231, 266-373`). A current CTest listing was not run during this refresh.

### Criterion 2 evidence

- `-fno-sanitize-recover=all` is in both CMake files (CMakeLists.txt:25, tests/installed/CMakeLists.txt:12).
- Report text fails a run: `tests/bounded_process.py` classifies a report in output as `sanitizer_report` (:20-30); `stage_failure_code` gives it precedence (scripts/check.py:82-89); and CMake applies `FAIL_REGULAR_EXPRESSION` to all registered tests after the registration block (CMakeLists.txt:748-750). The historical Phase 19 control observation shows a recover-mode overflow failing with `halt_not_observed`, while the output-matched scratch test failed on a sanitizer report (19-05-SUMMARY.md, 19-LAUNCH-CHECK.md). The older sanitizer record's graphics timeout surfaced as failure rather than being hidden.
- Must-fail control: `tests/sanitizer_halt_control.c` plus `tests/sanitizer_halt_contract.py` registered as `sanitizer_halt_contract` (CMakeLists.txt:643-647). The recorded failing observation (19-LAUNCH-CHECK.md) is the recover-mode control printing `halt_not_observed` with exit 1, and a scratch CTest whose output-matched test carried a report failed with "Error regular expression found in output". No WILL_FAIL and no permanently red registered test.
- Sanitizer option variables ASAN/UBSAN/LSAN_OPTIONS are scrubbed after mode selection (check.py:75-80, :288) and recorded by name.
- Host record: `tests/appkit_audio_runner.py` asserts `input_touches` and `config_changes` are 0 (:238-245) and carries mutation entries plus a per-counter rejection loop (:487-488, :555-558). `appkit_audio_runner_self_test` is registered outside any AppKit block (CMakeLists.txt:651-655) and is in HEADLESS and REQUIRED. This proves record validation only; real host counters remain unobserved.

### Criterion 3 evidence

- Copied installed payload: the retained Phase 19 report records 215,271 bytes against the 262,144 cap (46,873 free; minimum 40,000). Builder `scripts/build_sh2_tracer.py` was 51,459 bytes against 65,536 (14,077 free; maximum 55,000). A current-tree manifest estimate (COPY_MANIFEST sources plus the current generated images) is 219,609 bytes against 262,144 (42,535 free), largest single input 33,049 under the 65,536 per-file cap; the builder is unchanged at 51,459. `FILE_CAP`, `TOTAL_CAP` and `INPUT_LIMIT` are asserted by the contract (tests/installed_consumer.py:25-26, :120-132); the current review found the split helpers in `tests/bounded_process.py` and `scripts/sh2_vdp1_admission.py`.
- Carried 19-03 launch-call gate, including `run_bounded`: the prior verification parsed the base (cc7c018) and HEAD sources with `ast` and compared every `run_bounded`, `Popen`, `run`, `collect` and similar call dump. `scripts/build_sh2_tracer.py`: 9 call sites each side, identical dumps. `tests/interaction_record.py`: the one `Popen` call left the file because the helper moved to `bounded_process.py`, which is the intended split. `tests/installed_consumer.py` differs only in the configure-call sites changed by plan 19-06 (native predicate). No builder launch argv or deadline changed. (Retained Phase 19 evidence; source still frozen at `cc87471`.)
- No-native installed route: `route_selection` (tests/installed_consumer.py:688-696) refuses on macOS without `--native` or `--no-native` and forbids both; copied AppKit targets build only under `if(APPLE AND VS_CONSUMER_APPKIT)` (tests/installed/CMakeLists.txt:10, :40-55; OFF by default); the no-native route writes `installed-headless*` names, `canonical: False`, and mode `headless` or `headless-sanitize` (:703-712). Its launch review predates the first run (19-LAUNCH-CHECK.md). The refreshed Phase 19 review found the route unchanged in the later source-identity additions. Retained runs were 5.463 s plain and 15.539 s sanitize, both pass and non-canonical. It stays outside CTest because the sanitize time exceeded the recorded fit bound; registration is not required by this criterion.

### Criterion 4 evidence

- Four SECURITY.md records exist under `.planning/milestones/v1.3-phases/15..18-*/`: status verified, `threats_open: 0`, 19/28/28/36 register rows, each naming an independent audit and audited commit c25f87d. The current-source Phase 19 audit was refreshed at `4658d3f`; all 29 rows are closed or accepted and `threats_open: 0`. Its scope records the later Phase 20-22 launch-surface reviews rather than claiming later source is unchanged (19-SECURITY.md).
- VDP2 recheck: docs/qualification.md "VDP2 cycle-pattern recheck" (lines 1325-1359) gives source, pages, what was not read, the result (the Phase 7 "two reads required" claim is wrong against Table 3.3), the limits (third-party mirror scan, no hardware or emulator, attributed to the research reading) and what is unknown. The wrong sentence was replaced in place (qualification.md) with the dated delta quoting it; docs/api-contract.md:251-254 carries the pointer. No live doc still says the tuple is manual-supported (grep).
- Profiles 3-5 remain covered by the current CPU and media contracts. Later CPU work did modify `src/core.c`, `src/scsp.c`, and the public header, so the historical pre-Phase-19 source-diff claim is not used here. The current passing 43-test headless record includes `graphics_profile_contract`, `audio_profile_contract`, `audio_fault_contract`, `profile6_contract`, `cpu_classification_sweep`, and the profiles 1-5 classification sweep. Those contracts preserve profile metadata and refusal behavior, and compare the newly added profile 6 against profile 4 where intended. These are software-contract observations, not hardware evidence.

## Requirements coverage

All eight IDs appear in PLAN frontmatter and in REQUIREMENTS.md (VER-01 to VER-08 mapped to Phase 19, marked Complete); no orphans.

| Requirement | Status | Evidence |
|-------------|--------|----------|
| VER-01 headless check, allowlist, disjoint and complete classification, verified selection, native not run, non-canonical, serial under load | SATISFIED | Criterion 1; current record `build/headless/headless-evidence.json` (43/43, canonical false, 7 not run) and the retained Phase 19 records |
| VER-02 `--native` required on macOS, no silent downgrade, docs and workflow command aligned | SATISFIED | select_mode, main refusal, README/AGENTS.md/config.json, negative docs check |
| VER-03 sanitizer report fails run, including output-matched tests, with must-fail control | SATISFIED | no-recover flags, `FAIL_REGULAR_EXPRESSION` on all registered tests, bounded-process classification, recover-mode control observation |
| VER-04 headroom restored by splitting, no bound raised | SATISFIED | retained 46,873 and 14,077 bytes free; current-tree estimate 42,535 free; bounds unchanged; split helpers present |
| VER-05 host counters asserted with failing mutations; self-test registered headless | SATISFIED for record validation | appkit_audio_runner.py:238-245, 487-488, 555-558; CMakeLists.txt:651-655 |
| VER-06 independent audits of 15-18, no open high threat | SATISFIED | four archived audit records with `threats_open: 0`; current Phase 19 audit refresh also reports 29/29 closed or accepted and zero open threats |
| VER-07 VDP2 recheck with result and limits, profiles 3-5 unchanged | SATISFIED | qualification.md delta; current profile contracts pass in the 43-test headless record |
| VER-08 installed, relocated consumer without native target, non-canonical, reviewed before first run | SATISFIED | no-native route, launch review at addc747, two recorded runs |

## Anti-patterns

A debt-marker (TBD/FIXME/XXX) scan of the covered implementation, test, script and CMake files found none. The refreshed review (19-REVIEW.md, 0 critical, 0 warning) found none blocking. No stubs found in the reviewed paths.

## Review findings and disposition (per 19-REVIEW-DISPOSITION.md)

The refreshed review found no Critical or active Warning findings. The previously actionable warning is resolved; the README count was corrected (it now states the current 43-test selection). The remaining info items are advisory.

- WR-01 (resolved): current source vets every selected command basename, rejects `--native`, and asserts both AppKit and native-test cache values are OFF before the registry stage.
- WR-02 (accepted as designed): a bare macOS ctest of the installed route refuses and dependents show Not Run.
- WR-03 (accepted/deferred): the no-native installed route stays outside CTest because its recorded sanitized runtime exceeded the registration fit bound; it is documented separately and was run once per mode.
- IN-01 through IN-03 remain low-priority info findings. IN-04, the stale README count, is fixed.

## Unobserved (stated, not passed)

- Every native and AppKit path, including native registration with `VS_ENABLE_NATIVE_TESTS=ON` and the new counter checks against a real host record. The counter assertions validate records only.
- Behavior and timing under real host load. The serial fallback is proven only with a simulated load value (owner decision), plus incidental level 1 in the phase-end records; the 300 s bound and the self-test's 3.0 s completing-child deadline are unmeasured under heavy load.
- The installed validators, `installed_copy_contract` controls and the canonical installed route; they run only in the native set.
- Linux and LeakSanitizer.
- The VDP2 result rests on a third-party mirror reading attributed to Phase 19 research on 2026-12-01; I did not re-read the source, and no hardware or emulator observation exists.
- The no-native route ran once per mode; repeat variance is unknown and the sanitize time is near the registration fit bound.
- Canonical evidence remains bound to the v1.3 sources; nothing here is canonical.
- I did not re-run the headless check or the pure-helper tests; their pass is from the recorded Phase 23 run, whose 137 source-identity hashes match the current frozen source exactly.

## Human verification

None required for the phase goal (infrastructure/verification-floor phase with no user-facing elements, and no behavior-unverified truth). Native and AppKit paths, Linux/LeakSanitizer behavior, real-host counter observation, real host-load timing, and the separate installed validators remain unobserved. The older sanitizer record's graphics timeout is disclosed above; it was not rerun.

---

_Verified: 2026-12-09_
_Verifier: the agent (gsd-verifier)_
