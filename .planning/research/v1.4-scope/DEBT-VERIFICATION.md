# v1.4 scope: carried debt and verification limits

2026-12-01, HEAD `e3d0769`. Read-only: no build, test, check script or app was run. [S] source fact, [O] repo observation, [I] inference or recommendation, [U] unknown. `GSD:` is installed GSD core 1.24.0 (agent files from the matching install). Sizes: S = part of one plan, M = one to two plans.

## Verdict

- [I] No dedicated debt phase. Change the automatic test gate before any v1.4 execution (G0). Open Phase 19 with a bounded verification floor (G1-G5, about three plans) before feature code. Everything else is folded or accepted with a trigger.

## 1. GSD would run native work automatically

- [O] `workflow.test_command` is `./scripts/check.sh` (.planning/config.json:57). It accepts only `--sanitize` (scripts/check.sh:7). On Darwin, check.py forces AppKit ON (scripts/check.py:137-140), requires both AppKit tests (:34-36) and runs all 40 (:164-166), including the installed route's copied AppKit wrapper.
- [S] execute-phase runs that command in the post-merge gate of each wave (GSD:workflows/execute-phase.md:545,937-948; steps/post-merge-gate.md:96; 600 s limit :146). gsd-autonomous calls execute-phase (GSD:workflows/autonomous.md:402).
- [S] The regression gate runs it again once a prior VERIFICATION exists in `.planning/phases/` (steps/regression-gate.md:6,14; regression-gate-run.md:25): from Phase 20, since archives do not count. audit-fix runs it after each fix (workflows/audit-fix.md:124). The verifier may run a full suite once (agents/gsd-verifier.md:478).
- [I] A failing gate leads into fix-and-rerun handling, so one breach can become several. All Phase 18 allowances are spent (v1.3-MILESTONE-AUDIT.md:127).
- [O] I found no v1.3 record of an override or of how the gate was held back, and project `.claude/settings.json` has no check.sh rule. `build/native` and `build/sanitize` caches are AppKit ON, so bare `ctest` there is native too. [I] Treat past protection as procedural; the runtime has since changed.

## 2. Make headless the safe default

**G0, now, config only (S).** Set `workflow.test_command` to the literal command below [I, untested]. Its selection is the one Phase 18 verified at 32 tests (18-VERIFICATION.md:135); list it with `-N` once before first use (AGENTS.md boundary).

`cmake -S . -B build/gate-headless -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug -DVS_ENABLE_APPKIT=OFF && cmake --build build/gate-headless && ctest --test-dir build/gate-headless --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$' -j 4 --no-tests=error --output-on-failure`

**G1, first plan (S-M).** Add `check.sh --headless [--sanitize]`, then point the config at it.

- Separate build trees, AppKit forced OFF. NATIVE is seven named tests: `installed_consumer`, `installed_copy_contract`, `installed_graphics_contract`, `installed_audio_contract`, `original_game_contract`, `appkit_background_smoke`, `appkit_audio_smoke`.
- HEADLESS is an explicit set; assert it and NATIVE are disjoint and together equal REQUIRED, so a new test must be classified. Require the `ctest --show-only=json-v1` selection to equal HEADLESS before running.
- [O] HEADLESS is 33 today: `installed_graphics_public` runs only an in-tree headless consumer (CMakeLists.txt:435-438; tests/installed_consumer.py:654-663); the `installed_.*` regex drops it needlessly. Also run `--audio-public-only` and `--inventory-only` (:654-666).
- Distinct evidence file and mode name, the seven listed as `not_run`, never accepted as canonical evidence.
- "Canonical" keeps its set, bounds and evidence. On Darwin it additionally requires `--native`; without it the command exits non-zero and never downgrades. Linux unchanged. Update README.md:20,30 and AGENTS.md (decision D2).
- Load preflight: headless falls back to `-j 1` when 1-minute load exceeds CPU count; native refuses before configure. [I] threshold.

**G1b (M, decision D3).** `installed_consumer.py --no-native` takes the non-Darwin branches (:488-495,525,746,795,885), so install, relocation and package consumers run headlessly; marked evidence, rejected by canonical validation. [I] Do it if v1.4 changes the public header, a profile or the installed route; otherwise installed regressions first surface inside a counted native run.

## 3. Debt, checked at HEAD

| Item | Check | Disposition, size |
|---|---|---|
| WR-01 sanitizer never fails | [O] Recover mode (CMakeLists.txt:22-23); no `UBSAN_OPTIONS`, no-recover or FAIL regex; flags recorded (tests/appkit_audio_runner.py:202-205), never required (:600-633). Wider than the review: 14 PASS-regex tests ignore exit code ([S] [CMake](https://cmake.org/cmake/help/latest/prop_test/PASS_REGULAR_EXPRESSION.html)); plain C tests exit 0 after a UBSan report. Some runners do reject stderr (installed_consumer.py:158-160). Retained sanitize LastTest.log shows no report | **Fix first, G2.** `-fno-sanitize-recover=all` there and in tests/installed/CMakeLists.txt:11, FAIL regex, runner gate, one must-fail UB control. S; M if existing UB surfaces [U] |
| WR-05 copy cap | [O] 262,144 (installed_consumer.py:26,82,479); my size sum at HEAD is 260,278, so 1,866 B free | **Fix first, G3**, before any copied file or image changes. The copied wrappers use only `collect` and `bounded_read` (original_game_record.py:14, appkit_host_runner.py:14) from the 49,491 B interaction_record.py: split out a small helper, about 45 KB freed [I], no bound raised. S |
| Builder self-read | [O] 63,003 of 65,536 (scripts/build_sh2_tracer.py:76,1132; tests/tracer_record.py:256-260) | **Fold** into the first fixture task: per-fixture dispatch moves to admission modules, closing P17 IN-06 (:539-544,1131). No raise. S-M |
| WR-02 counters | [O] `safety_ok` gates three engine counters, not `input_touches`/`config_changes` (appkit_audio_runner.py:232-238) | **Fix, G4**, with mutations. S. A real device change would then fail a counted run |
| WR-03 self-test | [O] CTest registers only the run (CMakeLists.txt:553-560); self-test is headless (runner :483-579,662) | **Fix, G4**: register on all platforms; REQUIRED 41, HEADLESS 34. S |
| WR-04 audio reload | [O] appkit_host.m:167-186,499-509; no caller in main.m, no audio reload test | **Accept**; trigger: edit to this path or a reload caller; needs native. M |
| P18 IN-01, IN-02 | [O] appkit_host.m:216-241, :189-192 | **Accept** until the next appkit_host.m change (native). S |
| P18 IN-04 | [O] runner :294-296; installed_consumer.py:174; host_audio_sink_contract.c:722-734; appkit_audio_smoke.m:494 | **Fold** headless parts into G4; smoke part waits for a native change. S |
| P18 IN-03, 05, 06, 07 | [O] audio_sink.h:143-160; qualification_evidence_contract.py:572-575; CMakeLists.txt:489-490; audio_sink.h:100,177 | **Accept**; triggers: live identities; LastTest.log becomes a gate input; partial runs accepted; constants vary |
| P15 IN-01 | [O] scsp.c:221-226 relies on the core.c:1639 cap | **Fold** a guard into the first tick or timing change (CPU route); else accept. S |
| P17 IN-05 | [O] original_audio_game_consumer.c:288-296 | **Fold** when advance semantics change. S |
| P15 IN-02, IN-04; P17 IN-07 | [O] core.c:783-788; oracle docstring :8-15; dead constants and duplicate loader | **Accept** until that API or file is next edited; check digest pins then |
| Closed or non-actionable | P15 IN-03 closed (core.c:1623); P16 IN-04 closed; stale 15-17 digests owner-accepted; SUMMARY metadata; REQUIREMENTS footer | **No action** |

## 4. Security audit, Phases 15-18 (G5, before feature code, S)

- [O] All 26 plans carry threat models (133 rows, 43 rated high); none of the four phases has a SECURITY.md (Phases 1-14 do) or a SUMMARY "Threat Flags" section. Blocking level is high (config.json:52).
- [S] Phase lookup falls back to `milestones/*-phases/` (GSD:bin/lib/phase-locator.cjs:566-595) and init.phase-op keeps that hit while the current ROADMAP has no entry for the phase. So `/gsd-secure-phase 15`..`18` should write beside the archived plans and commit. [U] Not executed; confirm the resolved directory first.
- [S] At ASVS level 1 the workflow skips the auditor when the register shows no open threat (workflows/secure-phase.md:88-89). [I] Require an auditor anyway: audit HEAD (later phases edited covered files), file:line evidence, read-only and headless, process and native threats judged from retained records and labelled so, unregistered surface listed as warnings, no edits to PLAN, SUMMARY or VERIFICATION. An open high threat is fixed first.
- [S] autonomous.md never mentions secure-phase, and execute verification only prints a reminder (steps/verify-phase-goal.md:44-71). [I] Likely cause of the gap; make it an explicit step in every v1.4 phase.

## 5. Timing, load and the verification ladder

- [O] Retained runs at load 9-14: native 21.31 s; sanitizer 43.38 of 58 s (check.py:111,260), build 7.22 s (trigger 8), installed_consumer 32.26 of 40 s (installed_consumer.py:692,987; trigger above 36; CTest 45). **Accept** with those triggers; raise nothing; measure any added work headlessly. Cold-build cost [U].
- [O] At load about 120, headless `-j 4` timed out a 10 s child; serial passed at 133-165 (audit; original_graphics_game_runner.py:156,205). Handled by the G1 preflight. The 0.2% `$TMPDIR` false failure is accepted.
- Ladder: task = targeted headless after `-N`; wave (automatic) = `--headless`; phase = also `--headless --sanitize`. No plan verify block names bare check.sh. Each requirement states headless or native evidence, so a headless pass is never reported as canonical.
- With no native grant, v1.4 can close on headless evidence only and must say so: canonical and native results stay bound to v1.3 sources; WR-04 and the AppKit side of WR-01/02 stay unobserved.

## 6. Native authority to request (final phase only)

- Terms: background only, Prohibited/windowless postcondition verified, no speaker output or focus change, existing bounds.
- Uncounted: AppKit-ON configure and compile, with no ctest and no built binary executed; headless native and sanitizer passes on frozen sources; load check.
- Counted unit: one canonical invocation (native or sanitizer) that reaches its ctest stage.
- Allowance: one pair (native, then sanitizer only if it passed) plus at most one contingency pair, usable after one bounded diagnosis, headless reproduction, fix and headless pass. Maximum four counted runs; a second failed pair stops with the requirement unmet. Installed and AppKit tests run only inside these.
- Only if `src/host/macos/` or `tests/appkit_*.m` change (possible on the graphics route, not expected on CPU): one extra counted AppKit host-test run before the pair, no automatic renewal.
- Excludes foreground, live audio and other phases; expires at milestone close; renews nothing.

## 7. Against spending milestone time on debt

- [I] Strongest case: no deferred item is shown to have produced a false pass or product defect (0 critical; retained sanitizer stderr and counters clean); it is mostly harness robustness; harness edits unbind retained evidence; fidelity is the roadmap value; qualification paperwork has dominated elapsed time before (AUTONOMY.md:208-222).
- [I] That case carries the accept rows. It fails for G0/G1 (unauthorized native work on the first wave), G2 (new CPU or graphics code can hit UB without failing), G3 (small copied-file growth breaks the installed route) and G5 (an enabled gate never ran). G4 is cheap and shares the same edit and native observation.
- Make the floor its own phase only if halting sanitizers expose real UB, the audit finds an open high threat, or G1b pushes it past three plans.

## Owner decisions

- D1: grant section 6 (recommended), grant strict once-only, or no native (headless-only claims).
- D2: require `--native` for canonical on Darwin (recommended).
- D3: build the G1b headless installed route and reword the AGENTS.md boundary for it (recommended if the installed route changes).
- A cap raise needs a decision only if the G3 split is rejected.
