---
phase: "19"
slug: "safe-verification-floor"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
# audit-milestone §5.5 distinguishes NOT-VALIDATED (draft) from PARTIAL (validated + nyquist_compliant: false) (#2117)
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-01"
---

# Phase 19 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest plus Python `unittest` (`tests/qualification_evidence_contract.py`, 51 cases) and script self-tests |
| **Config file** | CMakeLists.txt |
| **Quick run command** | list first, then run the same selection: `ctest --test-dir build/gate-headless -N -R '<regex>' --fixture-exclude-any '.*'`, then `ctest --test-dir build/gate-headless -R '<regex>' --fixture-exclude-any '.*' --no-tests=error --output-on-failure` (AppKit-OFF tree, HEADLESS-classified names only) |
| **Full suite command** | `workflow.test_command` = `./scripts/check.sh --headless` (35 tests, 7 native names recorded as not run); phase end adds `./scripts/check.sh --headless --sanitize` |
| **Estimated runtime** | targeted selection about 3 s (measured: 6 tests, 2.88 s); full headless 21.54 s and 53.18 s sanitized at the phase end (serial, host load above the CPU count; recorded in 19-07-SUMMARY.md) |

---

## Sampling Rate

- **After every task commit:** targeted headless tests
- **After every plan wave:** the configured headless gate
- **Before `/gsd-verify-work`:** Full suite must be green
- **Max feedback latency:** 300 seconds (`HEADLESS_DEADLINE`; observed 53.18 s worst case)

---

## Per-Task Verification Map

Conventions. `CONTRACT` is `ctest --test-dir build/gate-headless -R '^qualification_evidence_contract$' --fixture-exclude-any '.*' --no-tests=error --output-on-failure` (the same command with `-N` and without `--no-tests=error` lists it first). The contract's cases are named by class in the cells. `GATE` is `./scripts/check.sh --headless` and `./scripts/check.sh --headless --sanitize`: they are the orchestrator's standing gate and are never run by an audit under the headless-only boundary. A `git diff` precondition is the read-only form of the "reviewed commit equals executed code" rule. Unfiltered `ctest`, any `--native` form, `tests/installed_consumer.py` and the appkit runners are outside every command below.

Status key: ✅ re-run green in the 2026-12-01 validation audit; ✅ᴿ recorded green at the cited commit, not re-run (boundary or manual); ✅ᴹ manual or checkpoint task whose automated adjunct was re-run.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 19-01-01 | 01 | 1 | VER-01, VER-02 | T-19-01, T-19-02, T-19-03, T-19-05 | Bare, `--sanitize`-only, shortened or both mode flags on macOS exit 2 before any mkdir, collect or Popen; the literal HEADLESS set (now 35) is disjoint from NATIVE and together equals REQUIRED; extra, missing, unclassified, fixture-bearing or AppKit-launching selections and malformed listings are rejected before any test runs; the headless record is `canonical: false` with `not_run` and `require_canonical` rejects it; argv is `-j 1` above CPU count (simulated load) | unit, hermetic `main()` with launch points patched to raise, read-only registry listing | `CONTRACT` (HeadlessGate, LaunchRefusals); `GATE` | ✅ tests/qualification_evidence_contract.py, scripts/check.py, scripts/check.sh | ✅ |
| 19-01-02 | 01 | 1 | VER-02 (groundwork for VER-08) | T-19-04, T-19-26 | The installed route refuses its macOS run path without `--native` before any write or child; `VS_ENABLE_NATIVE_TESTS` defaults OFF and, with AppKit and the option, gates both AppKit registrations and the `--native` argument; the option alone on an AppKit-OFF tree registers nothing native | unit, source-structure check with 7 mutations, registry expectation on synthetic and real listings | `CONTRACT` (NativeOptIn); `ctest --test-dir build/gate-headless --show-only=json-v1` (listing only) | ✅ CMakeLists.txt, tests/installed_consumer.py | ✅ (AppKit-ON registration is source-checked only) |
| 19-02-01 | 02 | 2 | VER-01, VER-02 | T-19-06, T-19-07 | An independent read-only reviewer approves a named commit before the headless check first executes; code is unchanged since the reviewed commit | manual checkpoint plus read-only precondition | `git diff --exit-code addc747 -- scripts tests src include CMakeLists.txt` (latest reviewed commit; exit 0 re-run); original precondition `git diff --exit-code cc7c018 -- scripts tests src include CMakeLists.txt` | ✅ 19-LAUNCH-CHECK.md | ✅ᴹ |
| 19-02-02 | 02 | 2 | VER-01 | T-19-06 | First runs: both headless modes pass once on reviewed code with every native name recorded not run and `canonical: false` (33 tests then, 9.55 s and 22.14 s) | smoke (gate) | `GATE`, then the record assertion in 19-02-PLAN.md Task 2 (status, mode, canonical false, test and not-run counts) | ✅ scripts/check.sh, scripts/check.py | ✅ᴿ |
| 19-02-03 | 02 | 2 | VER-02 | T-19-08 | `workflow.test_command` switches only after both runs pass; README, AGENTS.md, both fixture READMEs and docs/qualification.md state one headless/native boundary | doc and config check | `python3 -B -c "import json; assert json.load(open('.planning/config.json'))['workflow']['test_command']=='./scripts/check.sh --headless'"` and the `grep -q` chain in 19-02-PLAN.md Task 3 | ✅ .planning/config.json, README.md, AGENTS.md | ✅ (read-only greps re-run; no committed drift test, see W3) |
| 19-03-01 | 03 | 3 | VER-04 | T-19-09, T-19-SC | The copied helpers split into tests/bounded_process.py; the no-follow reader, closed manifest and caps stay 262,144, 65,536 and 65,536; every copied Python import resolves to the manifest; payload is at most cap minus 40,000 bytes (215,271 measured, 46,873 free) | unit, boundary values on the real reader and manifest | `CONTRACT` (QualificationEvidence copy-payload cap boundaries, CopyImportClosure) | ✅ tests/bounded_process.py, tests/qualification_evidence_contract.py | ✅ |
| 19-03-02 | 03 | 3 | VER-04 | T-19-10, T-19-11, T-19-SC | VDP1 admission moved to scripts/sh2_vdp1_admission.py with data-keyed dispatch; builder at most 55,000 bytes under the unchanged 65,536 limit (51,459, 14,077 free); fixture digests and negative-control counts equal to the pre-change capture | unit plus one-shot build comparison | `CONTRACT` (builder input-limit boundary and headroom); one-shot `cmake --build build/gate-builder` digest comparison in 19-03-PLAN.md Task 2 | ✅ scripts/sh2_vdp1_admission.py, scripts/build_sh2_tracer.py | ✅ (headroom) / ✅ᴿ (digest equality) |
| 19-04-01 | 04 | 4 | VER-03 | T-19-12, T-19-15 | A sanitizer report line in a child's output fails its run in the collector (`sanitizer_report`), the classifier and both direct-subprocess runners before any exit-code assertion; registry text is never a report | unit on synthetic bytes | `CONTRACT` (SanitizerReportDetector) | ✅ tests/bounded_process.py, tests/headless_record.py, tests/smpc_contract_runner.py | ✅ |
| 19-04-02 | 04 | 4 | VER-03 | T-19-12 | Sanitized builds compile with `-fno-sanitize-recover=all`; every registered test carries the three-pattern `FAIL_REGULAR_EXPRESSION`, a removed or narrowed property is rejected, and the json-v1 listing stays within 60,000 bytes | registry integration (read-only listing) | `CONTRACT` (SanitizerRegexRegistry); `ctest --test-dir build/gate-headless --show-only=json-v1` | ✅ CMakeLists.txt, tests/installed/CMakeLists.txt | ✅ |
| 19-04-03 | 04 | 4 | VER-03, VER-05 | T-19-12 | Identity and stream comparisons that could not fail now can: graphics public identities come from digests computed before the children run (a patched `sha` raises `evidence_graphics_identity`); the host sink contract checks an untouched last frame | unit with stub runner, C contract | `CONTRACT` (PublicIdentityControls); `ctest --test-dir build/gate-headless -R '^host_audio_sink_contract$' --fixture-exclude-any '.*' --no-tests=error --output-on-failure` | ✅ tests/host_audio_sink_contract.c, tests/installed_consumer.py | ✅ (graphics side only; audio side see W5) |
| 19-05-01 | 05 | 5 | VER-03, VER-05 | T-19-13, T-19-14, T-19-16, T-19-17 | The control halts at a signed overflow in sanitize mode (codes `halt_not_observed`, `report_missing`, `wrong_failure`) and runs clean in plain mode; the scrub removes exactly ASAN, UBSAN and LSAN option variables after mode selection and before any child; a report classifies as `<stage>_sanitizer_report` first; both audio host records reject `input_touches` and `config_changes` of 1; the runner self-test is HEADLESS and starts only isolated Python children | unit, CTest control, script self-test with mutations | `CONTRACT` (SanitizerEnvironmentAndStageCodes); `ctest --test-dir build/gate-headless -R '^sanitizer_halt_contract$' --fixture-exclude-any '.*' --no-tests=error --output-on-failure`; `ctest --test-dir build/gate-headless -R '^appkit_audio_runner_self_test$' --fixture-exclude-any '.*' --no-tests=error --output-on-failure` | ✅ tests/sanitizer_halt_control.c, tests/sanitizer_halt_contract.py, tests/appkit_audio_runner.py | ✅ (plain mode: the halting half is vacuous, see W4) |
| 19-05-02 | 05 | 5 | VER-03, VER-05 | T-19-17, T-19-27 | An independent read-only review approves the new check paths at 0a1e2ce before their first run; no later launch or selection change | manual checkpoint plus read-only precondition | `git diff --exit-code addc747 -- scripts tests src include CMakeLists.txt` | ✅ 19-LAUNCH-CHECK.md | ✅ᴹ |
| 19-05-03 | 05 | 5 | VER-03, VER-05 | T-19-13, T-19-14, T-19-27 | Must-fail observation: the recover-mode build of the control fails with `halt_not_observed`; an output-matched CTest carrying the three patterns fails on a report while the plain twin passes; `--headless --sanitize` passes 35 tests with the halting control green | control (must fail), smoke (gate) | Recover-mode compile and contract run, scratch CTest project and `GATE` (sanitize) exactly as in 19-05-PLAN.md Task 3 | ✅ build/phase19-recover-control (ignored), scripts/check.py | ✅ᴿ (one-shot, W4) |
| 19-06-01 | 06 | 6 | VER-08 | T-19-19, T-19-20, T-19-21 | The no-native route has one native predicate, a default-off copied `VS_CONSUMER_APPKIT`, a cache assertion (AppKit OFF) before the first write and a product assertion (no Objective-C, AppKit or AVFAudio) before the first built-binary execution, distinct non-canonical output names and a validator that rejects its mode as canonical | unit, static source checks with mutations | `CONTRACT` (NoNativeRoute, QualificationEvidence headless-modes-never-canonical) | ✅ tests/installed_consumer.py, tests/installed/CMakeLists.txt | ✅ |
| 19-06-02 | 06 | 6 | VER-08 | T-19-19, T-19-27 | An independent read-only review approves the route at addc747 before its first execution | manual checkpoint plus read-only precondition | `git diff --exit-code addc747 -- scripts tests src include CMakeLists.txt` | ✅ 19-LAUNCH-CHECK.md | ✅ᴹ |
| 19-06-03 | 06 | 6 | VER-08 | T-19-19, T-19-20 | The reviewed route runs green on AppKit-OFF plain and sanitize trees (5.463 s and 15.539 s, both under 36 s of the 40 s limit) with `canonical: false` evidence and no `installed-consumer.json`; README and AGENTS.md document it; not registered in CTest (D-14) | smoke (end to end, outside CTest) | `python3 -B tests/installed_consumer.py --build-dir build/headless --consumer-source tests/installed --fixture build/headless/fixtures/vdp2-frame/program.bin --original-image build/headless/fixtures/original-game/program.bin --original-manifest tests/fixtures/original-game/manifest.json --no-native` (and `--sanitize` on build/headless-sanitize), then the record assertion in 19-06-PLAN.md Task 3; `grep -q -e "--no-native" README.md AGENTS.md` | ✅ tests/installed_consumer.py | ✅ᴿ (route runs not re-run, W8); docs grep ✅ |
| 19-07-01 | 07 | 7 | VER-06 | T-19-22, T-19-23, T-19-25 | Four independent audits (not the authoring executor) wrote 15-, 16-, 17- and 18-SECURITY.md under the v1.3 archive, read-only, at commit c25f87d | manual checkpoint plus presence and count check | `grep -cE '^\| *T-[0-9]{2}-' .planning/milestones/v1.3-phases/*/1[5-8]-SECURITY.md` (19, 28, 28, 36 rows) | ✅ four SECURITY.md files | ✅ᴹ |
| 19-07-02 | 07 | 7 | VER-06 | T-19-22, T-19-24, T-19-25 | Every plan threat ID is a register row, no row rated high or critical is open, no plan-rated high is recorded lower, `threats_open: 0` in every record, only SECURITY.md files were added to the archive, and no private path or name appears | doc-integrity check | The `python3 -B -c` record check in 19-07-PLAN.md Task 2 (printed OK in the plan run); re-checked here with `grep` row and status counts (0 non-closed rows, `threats_open: 0` x4) and `git diff --name-only 7c80d5c..HEAD -- .planning/milestones` (SECURITY.md only) | ✅ four SECURITY.md files | ✅ (counts re-run) / ✅ᴿ (plan script) |
| 19-07-03 | 07 | 7 | VER-07 (and VER-01 at phase end) | T-19-18, T-19-23 | Both headless modes pass on final code (21.54 s and 53.18 s, 35 tests); the VDP2 recheck states pages read, pages not read, the two-versus-four result and the unknowns; only the one wrong Phase 7 sentence was replaced; profiles 3-5 are unchanged (no `src/` or `include/` change since 7c80d5c; graphics and frame contracts green) | smoke (gate), doc diff gate, regression | `GATE` and the `phase_end_record` assertion in 19-07-PLAN.md Task 3; `ctest --test-dir build/gate-headless -R '^vdp2_frame_contract$' --fixture-exclude-any '.*' --no-tests=error --output-on-failure`; `ctest --test-dir build/gate-headless -R '^graphics_profile_contract$' --fixture-exclude-any '.*' --no-tests=error --output-on-failure`; `git diff --stat 7c80d5c..HEAD -- src include` (empty) | ✅ docs/qualification.md, docs/api-contract.md | ✅ (profile contracts, src diff, headings) / ✅ᴿ (gate, diff-gate script) |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

Existing infrastructure covers all phase requirements. Everything Wave 0 named in 19-RESEARCH.md exists and passes:

- [x] `tests/qualification_evidence_contract.py` — new classes HeadlessGate, LaunchRefusals, NativeOptIn, NoNativeRoute, SanitizerRegexRegistry, SanitizerEnvironmentAndStageCodes, SanitizerReportDetector, CopyImportClosure, PublicIdentityControls (VER-01, VER-02, VER-03, VER-04, VER-08)
- [x] `tests/sanitizer_halt_control.c` and `tests/sanitizer_halt_contract.py` — registered as CTest `sanitizer_halt_contract` (VER-03)
- [x] `tests/appkit_audio_runner.py --self-test` — registered as CTest `appkit_audio_runner_self_test`, HEADLESS (VER-05)
- [x] No framework install; T-19-SC holds (the changed-file list since 7c80d5c contains no package manifest or lockfile)

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Independence of each auditor and the accuracy of file:line citations, severities and the retained-record labels on native and focus rows | VER-06 | A script can check format, counts and statuses; only a reader can judge whether evidence supports a "closed" verdict and whether the auditor was not the author | For each of 15-, 16-, 17- and 18-SECURITY.md, confirm the named auditor and audited commit c25f87d, open at least one cited high-threat line per phase in the source (the 19-07 executor sampled T-15-02, T-16-02, T-17-03, T-18-03), and check that rows resting on retained records say so |
| Correctness of the VDP2 recheck result (Table 3.3 gives four reads per cycle for the 32,768-colour normal screen at 1x; page 33 requires the selected count to equal it; CYCA0L 44EF and CYCA0U FFFF select two) | VER-07 | Needs the primary manual (third-party mirror scan); no headless test reads it. Profiles 3-5 being unchanged is automated; the reading is not | Open ST-58-R2-060194 section 3.3 pages 31-40 and compare with the "VDP2 cycle-pattern recheck" section in docs/qualification.md. The record already states what was not read |
| Native observation: `scripts/check.sh --native`, AppKit-ON registrations under `VS_ENABLE_NATIVE_TESTS`, the failure pattern on the two AppKit tests, the tightened `input_touches` and `config_changes` assertions on a real audio run, the unchanged native installed route (`VS_CONSUMER_APPKIT=ON`) | VER-02, VER-03, VER-05, VER-08 | No current native authority; AGENTS.md forbids any AppKit-ON configure, `--native`, appkit runner or `ctest` on an AppKit-ON tree | None until the owner grants native authority. Then run `./scripts/check.sh --native` and its `--sanitize` form once on a quiet desktop and list the AppKit-ON registry for the pattern and `--native` argument |
| Behavior and timing margins under real host load: the serial fallback, the 3.0 s completing-child deadline of the runner self-test, the 300 s bound | VER-01 | Host load must not be generated. The fallback argv is proven from simulated load values; both phase-end runs began above the CPU count and recorded parallel level 1, which is incidental evidence from two samples | Read `costs` in `build/headless/headless-evidence.json` after a run made under naturally high load; do not create load |
| Linux behavior: bare `./scripts/check.sh` stays canonical, sanitizer exit behavior, LeakSanitizer report text against the failure patterns | VER-01, VER-02, VER-03 | No Linux host (assumptions A1, A2) | On Linux run the headless check, then the sanitize variant; confirm a LeakSanitizer report fails a test |
| Hardware behavior of the admitted VDP2 tuple and of the unused bank B cycle registers | VER-07 | Needs console hardware | Out of scope; the record says it is unknown |

---

## Validation Sign-Off

- [x] All tasks have `<automated>` verify or Wave 0 dependencies (15 of 19 tasks carry an automated command; the 4 blocking independent-review checkpoints 19-02-01, 19-05-02, 19-06-02 and 19-07-01 are manual by design and carry a re-runnable git precondition or count check)
- [x] Sampling continuity: no 3 consecutive tasks without automated verify (at most one checkpoint in a row)
- [x] Wave 0 covers all MISSING references
- [x] No watch-mode flags
- [x] Feedback latency < 300s (targeted 2.88 s; full 21.54 s plain, 53.18 s sanitized)
- [x] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-12-01 with warnings W1-W9 below (0 blockers). Open at phase close: Phase 19's own `19-SECURITY.md` from an independent auditor (T-19-28), a verify-time step the phase is not verified without.

---

## Validation Audit 2026-12-01

Stance: each requirement was assumed uncovered until a test that can fail was found and run. All six re-run tests passed, so no requirement is unmet and no escalation arises.

| Metric | Count |
|--------|-------|
| Tasks mapped | 19 (7 plans, 7 waves) |
| Requirements with a failing-capable automated check | 8 of 8 (VER-06 and the VER-07 reading also need manual judgment, listed above) |
| Gaps found | 9 warnings (W1-W9) |
| Blockers / escalated | 0 |
| Tests added | 0 (each candidate needs CMake registration or an edit to an existing test file) |

Executed in this audit (all on the AppKit-OFF tree `build/gate-headless`, listed with `-N` first, `--fixture-exclude-any '.*'`): `qualification_evidence_contract` 1.30 s, `graphics_profile_contract` 0.14 s, `host_audio_sink_contract` 0.68 s, `vdp2_frame_contract` 0.10 s, `sanitizer_halt_contract` 0.05 s, `appkit_audio_runner_self_test` 0.61 s; 6 of 6 passed. The listing showed no AppKit binary, no `--native`, no installed route and no fixture properties. Read-only: git diffs against 7c80d5c and addc747, config and document greps, SECURITY.md row counts. Not run: `scripts/check.sh` and `scripts/check.py`, `tests/installed_consumer.py` in any form, appkit runners, any other tree, builds, and the recover-mode control.

### Gaps (warnings)

| ID | Requirement | Gap | Closure needs |
|----|-------------|-----|---------------|
| W1 | VER-01 | `check.main()`'s headless branch that writes `canonical: false` and `not_run` has no committed test. `require_canonical` is tested on synthetic records only, and the real record was asserted by one-shot plan commands | A registered test or a new case in the contract that runs `main()` with launch points patched |
| W2 | VER-01 | The serial fallback under real load is proven only from simulated load values, plus two incidental phase-end observations (level 1 at load about 24 on 18 CPUs) | Not closable without generating load, which is forbidden |
| W3 | VER-02 | README, AGENTS.md, fixture READMEs and `workflow.test_command` agreement has no committed drift test; it rests on one-shot greps (re-run here, all pass) | A docs-agreement test registered in CTest |
| W4 | VER-03 | The must-fail evidence is a recorded one-shot (recover-mode control and scratch CTest, by design never registered). In plain `--headless`, which is `workflow.test_command`, the halting half of `sanitizer_halt_contract` is vacuous; it bites only in `--headless --sanitize`. The control exercises UBSan only: an AddressSanitizer or LeakSanitizer report is covered by synthetic bytes, not a real report | An ASan control and a sanitize-mode gate on every wave (a phase-end-only ladder today) |
| W5 | VER-03, VER-05 | `audio_public` identity comparison has no failing control (`evidence_audio_identity` is untested); only the graphics side has the stub test. `--audio-public-only` ran once | A stub-runner case for `audio_public` in the contract |
| W6 | VER-03 | `FAIL_REGULAR_EXPRESSION` on `appkit_background_smoke` and `appkit_audio_smoke` is source-ordered above the blanket statement but never listed on an AppKit-ON tree | Native authority |
| W7 | VER-05 | The counter assertions validate records and mutations only; their effect on a native run is unobserved, and a real configuration change would now fail such a run | Native authority |
| W8 | VER-08 | The end-to-end no-native route is not registered in CTest (sanitize 15.539 s exceeds the 14.6 s fit bound by 0.94 s), so its regression detection is the pure NoNativeRoute cases plus a manual re-run. It was run once per mode at addc747 and not re-run here | A reviewed registration if the route gets faster, or a periodic manual re-run |
| W9 | VER-06, VER-07 | The record checks in 19-07-PLAN.md (security records, diff gate) are plan commands, not committed tests; auditor independence and the manual reading are judgment | Manual-Only table above |
