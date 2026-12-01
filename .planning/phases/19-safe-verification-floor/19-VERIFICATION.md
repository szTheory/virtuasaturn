---
phase: 19-safe-verification-floor
verified: 2026-12-01T00:00:00Z
status: passed
score: 4/4 roadmap success criteria and 8/8 requirements verified
covered_files:
  - .planning/config.json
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
  - AGENTS.md
  - CMakeLists.txt
  - README.md
  - docs/qualification.md
  - scripts/build_sh2_tracer.py
  - scripts/check.py
  - scripts/check.sh
  - scripts/sh2_vdp1_admission.py
  - tests/appkit_audio_runner.py
  - tests/bounded_process.py
  - tests/installed/CMakeLists.txt
  - tests/installed_consumer.py
  - tests/qualification_evidence_contract.py
  - tests/sanitizer_halt_contract.py
  - tests/sanitizer_halt_control.c
covered_digest: "v4:sha256:0301ac129b6c57ef90ac08abaee473e58e676ae19abfeb558c9cc9b3383c70bb"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 19: Safe verification floor - Verification Report

**Phase Goal:** A developer can verify the project without launching native targets by accident, and a passing check can no longer hide a sanitizer report, an unclassified test or an unaudited threat.
**Verified:** 2026-12-01
**Status:** passed (with open warnings and a stated list of unobserved items, below)
**Re-verification:** No, initial verification

Method: source, git, committed records, the two existing headless evidence records and listing-only `ctest -N` / `--show-only` on `build/headless*`. No check script, native command, installed-consumer command, appkit runner or AppKit-ON ctest was run, and no host load was generated. I did not re-run the headless check either; its pass is taken from the retained records, which I read.

## Roadmap success criteria

| # | Criterion | Status | Evidence |
|---|-----------|--------|----------|
| 1 | One headless check with a sanitizer variant, explicit allowlist, fails on unclassified or unexpected selection, native not run, non-canonical record, serial under load; bare macOS command refuses before configuring; README, AGENTS.md and the automatic test command agree | VERIFIED | See below |
| 2 | Sanitizer report fails a run including output-matched tests (must-fail control); audio host record fails under input-touch and config-change mutations; runner self-test is a headless test | VERIFIED | See below |
| 3 | Headroom restored by splitting, no bound raised; installed, relocated consumer runs without native targets, evidence non-canonical | VERIFIED | See below |
| 4 | Phases 15-18 independently audited with file-and-line evidence, no open high threat; VDP2 recheck states result and limits; profiles 3-5 unchanged | VERIFIED | See below |

### Criterion 1 evidence

- `scripts/check.sh` accepts only `--headless|--native|--sanitize`. `check.py` `select_mode` (scripts/check.py:140-147) raises `native_flag_required` on Darwin with neither flag; `main()` returns 2 (:270-276) before the scrub, `build.mkdir` and any child. `--headless` and `--native` are mutually exclusive (argparse group, `allow_abbrev=False`).
- HEADLESS is a 35-name literal (scripts/check.py:45-58), NATIVE a literal of 5 plus the AppKit tests on Darwin; `check_selection_sets` (:159-165) fails on empty, overlap or a union different from REQUIRED, so a new test must be classified. `check_registry` and `check_headless_selection` verify the registry and the filtered json-v1 selection (exact name equality, no `FIXTURES_` property, no appkit command) before the run. The run argv is one `-R ^(...)$` allowlist plus `--fixture-exclude-any .*`.
- The record carries `canonical: false` and `not_run` (7 names). `require_canonical` (:228-231) rejects it and is called in the canonical path (:461). Both stored records (`build/headless`, `build/headless-sanitize`): status pass, canonical false, 35 tests, 7 not_run, `scrubbed_environment` empty.
- Serial under load: `parallel_level` (:149-153) returns 1 when load is unknown or above the CPU count; the pure tests use a simulated load value. The phase-end runs also happened to record level 1 under real incidental load (24-25 on 18 CPUs).
- Headless uses a separate 300 s deadline (`HEADLESS_DEADLINE`), canonical 58 s unchanged.
- Docs boundary: README.md, AGENTS.md and the two fixture READMEs contain only `--headless` / `--native` forms of the command (README line 32 is the Linux-only statement); `.planning/config.json` `workflow.test_command` is `./scripts/check.sh --headless` and `git diff --numstat` shows exactly one line changed there (the old name-based exclusion list is gone). `docs/qualification.md` shows 124 additions and 2 deletions; the 2 deleted lines are the single wrong VDP2 sentence, replaced in place as the context clarification allowed. The carried 19-02 Task 3 negative check holds on my read: no live instruction runs the check without a mode flag.
- Native opt-in: `VS_ENABLE_NATIVE_TESTS` defaults OFF (CMakeLists.txt:13); AppKit tests register only under `APPLE AND VS_ENABLE_APPKIT AND VS_ENABLE_NATIVE_TESTS` (:105, :546). `ctest -N` on `build/headless` lists 40 tests and no `appkit_*` smoke test; the 35 selected plus the 5 NATIVE names that do register (installed_consumer, installed_copy_contract, installed_graphics_contract, installed_audio_contract, original_game_contract) make 40.

### Criterion 2 evidence

- `-fno-sanitize-recover=all` is in both CMake files (CMakeLists.txt:25, tests/installed/CMakeLists.txt:12).
- Report text fails a run: `tests/bounded_process.py` classifies a report in output as `sanitizer_report` (:17-29), `stage_failure_code` gives it precedence (check.py:76-83), and `--show-only=json-v1` on `build/headless-sanitize` shows every one of the 40 registered tests, including all 14 `PASS_REGULAR_EXPRESSION` tests, with a `FAIL_REGULAR_EXPRESSION` (CMakeLists.txt:646).
- Must-fail control: `tests/sanitizer_halt_control.c` plus `tests/sanitizer_halt_contract.py` registered as `sanitizer_halt_contract`. The recorded failing observation (19-LAUNCH-CHECK.md) is the recover-mode control printing `halt_not_observed` with exit 1, and a scratch CTest whose output-matched test carried a report failed with "Error regular expression found in output". No WILL_FAIL and no permanently red registered test.
- Sanitizer option variables ASAN/UBSAN/LSAN_OPTIONS are scrubbed after mode selection (check.py:67-74, :283) and recorded by name.
- Host record: `tests/appkit_audio_runner.py` asserts `input_touches` and `config_changes` are 0 (:244-245) and carries mutation entries (:487-488) and a per-counter rejects loop (:555-558). `appkit_audio_runner_self_test` is registered outside any AppKit block (CMakeLists.txt:636) and is in HEADLESS and REQUIRED.

### Criterion 3 evidence

- Copied installed payload: I summed the 15 text files and 5 generated images in `COPY_MANIFEST` and got 215,271 bytes against the 262,144 cap (46,873 free; the test requires at least 40,000). Builder `scripts/build_sh2_tracer.py` is 51,459 bytes against 65,536 (14,077 free; the test requires at most 55,000). `FILE_CAP`, `TOTAL_CAP` (installed_consumer.py:25-26) and `INPUT_LIMIT` are unchanged, and the contract asserts them. Helpers live in `tests/bounded_process.py` and `scripts/sh2_vdp1_admission.py`.
- Carried 19-03 launch-call gate, including `run_bounded`: I parsed the base (cc7c018) and HEAD sources with `ast` and compared every `run_bounded`, `Popen`, `run`, `collect` and similar call dump. `scripts/build_sh2_tracer.py`: 9 call sites each side, identical dumps. `tests/interaction_record.py`: the one `Popen` call left the file because the helper moved to `bounded_process.py`, which is the intended split. `tests/installed_consumer.py` differs only in the configure-call sites changed by plan 19-06 (native predicate). No builder launch argv or deadline changed.
- No-native installed route: `route_selection` (tests/installed_consumer.py:649-656) refuses on macOS without `--native` or `--no-native` and forbids both; copied AppKit targets build only under `if(APPLE AND VS_CONSUMER_APPKIT)` (OFF by default); the no-native route writes `installed-headless*` names, `canonical: False`, and mode `headless` or `headless-sanitize`. Launch review at addc747 approved before the first run and the code is unchanged since (`git diff addc747 HEAD` over scripts, tests, src, include, CMakeLists.txt is empty). Recorded runs: 5.463 s plain, 15.539 s sanitize, both pass, non-canonical. Not registered in CTest because the sanitize time is 0.94 s above the recorded fit bound; the criterion does not require registration.

### Criterion 4 evidence

- Four SECURITY.md records exist under `.planning/milestones/v1.3-phases/15..18-*/`: status verified, `threats_open: 0`, 19/28/28/36 register rows, each naming the independent gsd-security-auditor and audited commit c25f87d, and stating the level-1 skip was not taken. I spot-checked citations against HEAD (src/scsp.c:131-138 KYONEX validation, :270-272 classify checks, tests/bounded_process.py STREAM_LIMIT) and they match. Native and focus rows are labeled retained-record. Phase 19's own audit (19-SECURITY.md) is also `threats_open: 0`, covering the code approved at addc747 (unchanged to HEAD).
- VDP2 recheck: docs/qualification.md "VDP2 cycle-pattern recheck" gives source, pages, what was not read, the result (the Phase 7 "two reads required" claim is wrong against Table 3.3), the limits (third-party mirror scan, no hardware or emulator, attributed to the research reading) and what is unknown. The wrong sentence was replaced in place (qualification.md:306-308) with the dated delta quoting it; docs/api-contract.md:249-252 carries the pointer. No live doc still says the tuple is manual-supported (grep).
- Profiles 1-5 unchanged: `git diff --stat 392415e HEAD -- src include` is empty.

## Requirements coverage

All eight IDs appear in PLAN frontmatter and in REQUIREMENTS.md (VER-01 to VER-08 mapped to Phase 19, marked Complete); no orphans.

| Requirement | Status | Evidence |
|-------------|--------|----------|
| VER-01 headless check, allowlist, disjoint and complete classification, verified selection, native not run, non-canonical, serial under load | SATISFIED | Criterion 1; records in build/headless and build/headless-sanitize |
| VER-02 `--native` required on macOS, no silent downgrade, docs and workflow command aligned | SATISFIED | select_mode, main refusal, README/AGENTS.md/config.json, negative docs check |
| VER-03 sanitizer report fails run, including output-matched tests, with must-fail control | SATISFIED | no-recover flags, FAIL_REGULAR_EXPRESSION on all 40 tests, bounded_process classification, recover-mode control observation |
| VER-04 headroom restored by splitting, no bound raised | SATISFIED | 46,873 and 14,077 bytes free, bounds unchanged |
| VER-05 host counters asserted with failing mutations; self-test registered headless | SATISFIED for record validation | appkit_audio_runner.py:244, 487-488, 555-558; CMakeLists.txt:636 |
| VER-06 independent audits of 15-18, no open high threat | SATISFIED | four records plus 19-SECURITY.md |
| VER-07 VDP2 recheck with result and limits, profiles 3-5 unchanged | SATISFIED | qualification.md delta; src and include diff empty |
| VER-08 installed, relocated consumer without native target, non-canonical, reviewed before first run | SATISFIED | no-native route, launch review at addc747, two recorded runs |

## Anti-patterns

No debt-marker (TBD/FIXME/XXX) gate was run exhaustively; the review (19-REVIEW.md, 0 critical) found none blocking. No stubs found in the reviewed paths.

## Open code-review warnings (per 19-REVIEW-DISPOSITION.md)

These are advisory and not blockers; none contradicts a requirement.

- WR-01 (open, deferred to the first Phase 20 plan): `check_headless_selection` inspects only argv[0] and one basename. Real protection today is the AppKit-OFF and native-tests-OFF configure plus literal HEADLESS equality. Fix needs a new independent launch review before its first run; trigger is any change to check.py selection logic.
- WR-02 (accepted as designed): a bare macOS ctest of the installed route refuses and dependents show Not Run.
- WR-03 (accepted with trigger): the `--no-native` route is not invoked by the gate; about 80 lines are covered by pure-helper tests.
- IN-01 to IN-03 open, low value.

## Unobserved (stated, not passed)

- Every native and AppKit path, including native registration with `VS_ENABLE_NATIVE_TESTS=ON` and the new counter checks against a real host record. The counter assertions validate records only.
- Behavior and timing under real host load. The serial fallback is proven only with a simulated load value (owner decision), plus incidental level 1 in the phase-end records; the 300 s bound and the self-test's 3.0 s completing-child deadline are unmeasured under heavy load.
- The installed validators, `installed_copy_contract` controls and the canonical installed route; they run only in the native set.
- Linux and LeakSanitizer.
- The VDP2 result rests on a third-party mirror reading attributed to Phase 19 research on 2026-12-01; I did not re-read the source, and no hardware or emulator observation exists.
- The no-native route ran once per mode; repeat variance is unknown and the sanitize time is near the registration fit bound.
- Canonical evidence remains bound to the v1.3 sources; nothing here is canonical.
- I did not re-run the headless check or the pure-helper tests; their pass is from the retained records (final HEAD code equals the code those runs used).

## Human verification

None required for the phase goal. The owner may want to review the open WR-01 trigger and the VDP2 wording, but neither is a must-have gap.

---

_Verified: 2026-12-01_
_Verifier: Claude (gsd-verifier)_
