# Phase 19: Safe verification floor - Research

**Researched:** 2026-12-01 at HEAD `7422120`
**Domain:** CMake/CTest and Python verification harness, sanitizers, installed-route safety, VDP2 source recheck, retroactive security audit
**Confidence:** HIGH for repository facts and macOS observations; LOW for Linux behavior and no-native timings (not observed)

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Ordering and safety
- Land the allowlist gate and the `--native` refusal first, then move `workflow.test_command` to the new headless check, only after the new path has been reviewed for native launches.
- No new check or consumer path is first executed before that review. No `scripts/check.sh` without headless mode and no `ctest` on an AppKit-ON tree. Inspect any new selection with `ctest -N` first.
- Restore size headroom before any copied file or image grows.

#### Decided autonomously
- [Headless check] Q: "How is the headless check invoked?" → Selected: "scripts/check.sh --headless, with --sanitize as the variant" — flag handling is local to check.sh and check.py.
- [Headless check] Q: "What does a bare command do on macOS?" → Selected: "Exit non-zero before configuring, naming both --headless and --native; Linux unchanged (VER-02 and roadmap criterion 1)" — a few lines to change if the owner would rather a bare command ran headless, which the 2026-12-01 option label 'Headless default' could also suggest.
- [Headless check] Q: "How is the selection defined?" → Selected: "Explicit HEADLESS set; assert it and NATIVE are disjoint and together equal REQUIRED; require the ctest json-v1 selection to equal HEADLESS before running; keep automatic fixtures excluded" — local check logic.
- [Headless check] Q: "Where does its evidence go?" → Selected: "Separate build trees with AppKit forced OFF, a distinct mode name and evidence file, native tests listed as not_run, rejected by canonical validation" — internal record shape with no external consumer.
- [Headless check] Q: "What happens under high load?" → Selected: "Headless falls back to serial when 1-minute load exceeds CPU count; native may refuse before configuring if that is cheap" — one threshold.
- [Sanitizers] Q: "How does a sanitizer report fail a run?" → Selected: "No-recover flags in both CMake files, a failure pattern on output-matched tests, runner gates, and one must-fail undefined-behavior control" — build and test settings only.
- [Sanitizers] Q: "What if halting sanitizers expose existing undefined behavior?" → Selected: "Fix in this phase preserving profile 1–5 results; stop and ask the owner if a fix would change guest-visible behavior" — a behavior-preserving fix is ordinary code.
- [Host record] Q: "How are WR-02, WR-03 and the headless part of P18 IN-04 closed?" → Selected: "Assert input-touch and configuration-change counters with failing mutations; register the runner self-test as a headless test; update REQUIRED and HEADLESS counts from HEAD" — test-only edits; do not touch src/host/macos or appkit smoke sources.
- [Size headroom] Q: "How is installed-copy headroom restored?" → Selected: "Split the two helpers the copied wrappers use out of interaction_record.py; raise no bound" — internal file layout.
- [Size headroom] Q: "How is builder-script headroom restored?" → Selected: "Move per-fixture dispatch into admission modules (folds P17 IN-06); raise no bound" — internal file layout.
- [Installed route] Q: "How does the installed consumer run without native targets?" → Selected: "A no-native mode of installed_consumer.py taking the existing non-Darwin branches, evidence marked non-canonical; register it in the headless set only if measured time fits" — an additive script mode.
- [Audits] Q: "How are the Phase 15–18 audits done?" → Selected: "Run /gsd-secure-phase 15..18 from the orchestrator so an independent gsd-security-auditor reads HEAD even when the register shows nothing open; confirm the resolved archive directory first; write SECURITY.md only, no edits to archived PLAN, SUMMARY or VERIFICATION; an open high threat is fixed before Phase 20" — additive records.
- [VDP2 recheck] Q: "What does the cycle-pattern recheck change?" → Selected: "Re-read the best reachable primary source, record result and limits, correct any wrong 'source-backed' wording, and keep profiles 3–5 behavior; a compliant tuple is applied only to profile 6 in Phase 20" — documentation and a recorded finding.

### Claude's Discretion
None: no question was delegated by the owner in this phase.

### Deferred Ideas (OUT OF SCOPE)
- Native authority: not granted; ask only in Phase 23.
- Accepted debt with triggers stays open (WR-04, P18 IN-01/02/03/05/06/07 and others listed in DEBT-VERIFICATION.md section 3).
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Short form (full text in REQUIREMENTS.md:13-20) | Research support |
|----|-----------|------------------|
| VER-01 | Headless check, sanitizer variant, explicit allowlist, non-canonical record, serial under load | Patterns 1, pins A, deadline finding |
| VER-02 | `--native` required on macOS; docs and test_command agree | Pattern 1, native-path table |
| VER-03 | Any ASan/UBSan report fails; must-fail control | Sanitizers section |
| VER-04 | Restore copy and builder headroom, no bound raised | Pins C, D |
| VER-05 | Assert two audio counters; register runner self-test | Pins B, G |
| VER-06 | Independent audits of Phases 15-18 | Audit section |
| VER-07 | Recheck VDP2 cycle claim, record limits | VDP2 section (finding confirmed) |
| VER-08 | No-native installed consumer, non-canonical, reviewed first | Pattern 3, native-path table |
</phase_requirements>

## Summary

All work is local harness code, records and one doc correction; no new package or product behavior. Halting ASan/UBSan exposed **no** existing undefined behavior in the C code exercised headlessly (31 CTests plus three consumer binaries run directly), so no UB fix plan is needed unless the unobserved paths report one.

Four findings change the plan. (1) `--fixture-exclude-any '.*'` does not make an unfiltered AppKit-OFF selection safe: `installed_consumer` is still listed, and on macOS it builds and launches AppKit targets. (2) The earlier G1b note (non-Darwin branches in Python) is incomplete: the copied `tests/installed/CMakeLists.txt` has its own `if(APPLE)`. (3) Serial headless sanitize can exceed 58 s (54.4 s ctest plus 9.5 s configure and build at load about 15, two tests not included), so headless needs its own deadline. (4) Inherited `ASAN_OPTIONS`/`UBSAN_OPTIONS` can turn a halting report into exit 0 with empty stderr.

**Primary recommendation:** order the work as gate, review, config switch, splits, sanitizer gates, no-native mode, then records and audits; make every native-capable path require an explicit flag; define HEADLESS as a literal set and compare the unfiltered registry to REQUIRED.

Labels: [VERIFIED] file read this session; [OBSERVED] run or listing in a scratch copy of HEAD, AppKit OFF; [INFERENCE]; [ASSUMED]; [UNKNOWN].

## Project Constraints (from CLAUDE.md, AGENTS.md, AUTONOMY.md)

- Read AGENTS.md and AUTONOMY.md first; project GSD decisions are authoritative; recheck dated research. No project skills directory exists.
- No `scripts/check.sh`/`check.py` in any form and no `ctest` on AppKit-ON trees until this phase lands the flags; use `workflow.test_command`; inspect `ctest -N` first. No native authority; a selection mistake permits no retry.
- No private paths, names or protected content in project files. Small dependency tree. Background-only automation.
- Concise additive records; preserve completed milestone tables and artifacts; separate facts, observations, inference and unknowns.

## Architectural Responsibility Map

| Capability | Primary owner | Secondary | Rationale |
|---|---|---|---|
| Mode selection and refusal | `scripts/check.py` | `check.sh` | Must refuse before any side effect |
| Test classification | `check.py` sets | CTest registry | Registry is the truth to compare against |
| Native-launch prevention | The launching script and copied CMake (default off) | selection logic | Selection alone can be bypassed by bare `ctest` |
| Sanitizer halting | CMake compile flags | `collect` and runner gates, CTest FAIL regex | Three different exit/output paths |
| Archived audits | GSD orchestrator | gsd-security-auditor | Executors do not spawn the auditor |
| VDP2 correction | `docs/` delta | none | Archived records and fixtures stay unchanged |

## Standard Stack

No new libraries. CMake/CTest 4.4.3 (project minimum 3.21), Python 3 standard library, AppleClang 21 sanitizers [OBSERVED].
**Package Legitimacy Audit:** not applicable; the phase installs nothing. Removed: none. Flagged: none.

## Architecture Patterns

```
check.sh [--headless|--native] [--sanitize]
  -> check.py: parse -> Darwin and no mode? exit non-zero (no mkdir, no spawn)
       |headless: tree build/headless[-sanitize], AppKit OFF, scrubbed sanitizer env
       |   configure -> build -> `ctest -N` (all) == REQUIRED - appkit
       |   -> json-v1 (filtered) == HEADLESS, no FIXTURES_* props, commands vetted
       |   -> ctest same argv, -j (1 if load > cpus) -> headless-evidence.json, not_run
       |native: existing canonical flow, 58 s, check-evidence.json
installed_consumer.py: --native (builds+launches AppKit) | --no-native (headless) | neither on Darwin -> refuse
```

### Pattern 1: the gate (VER-01, VER-02)
- Current state [VERIFIED: scripts/check.sh:7-9] accepts only `[ "$1" != "--sanitize" ]`, at most one argument. [VERIFIED: scripts/check.py:97-99] `mode="sanitize" if args.sanitize else "native"` then `build.mkdir(...)`; AppKit forced at :137-140 `if platform.system()=="Darwin":` / `configure.append("-DVS_ENABLE_APPKIT=ON")`.
- Use `argparse.ArgumentParser(allow_abbrev=False)` (otherwise `--nat` is accepted), a mutually exclusive group, and a pure `select_mode(system, args)`. Refuse before line 99. Linux bare stays canonical.
- NATIVE [VERIFIED: CMakeLists.txt:101,116,445,486,528,536,553]: `installed_consumer`, `installed_copy_contract`, `installed_graphics_contract`, `installed_audio_contract`, `original_game_contract`, and on Darwin `appkit_background_smoke`, `appkit_audio_smoke`.
- HEADLESS must be a **literal** set. Deriving it as `REQUIRED - NATIVE` makes the disjoint/union assertion tautological and silently classifies a new test as headless.
- Compare the **unfiltered** registry (names from `ctest -N`) with `REQUIRED - {two appkit tests}`; a filtered selection alone hides an unclassified test.
- Select with one anchored `-R '^(a|b|...)$'` built from HEADLESS plus `--fixture-exclude-any '.*'`, same argv for listing and running [OBSERVED: 31-name regex lists exactly 31].
- Vet selected commands: `installed_consumer.py` only with `--graphics-public-only` (or `--no-native`); `appkit_audio_runner.py` only with `--self-test`.
- Build trees must sit under the repository: `headless_tracer_record` failed `admission_failure` in an out-of-tree build and passed in-tree [OBSERVED; tests/tracer_record.py:246-248 `resolved.relative_to(ROOT)`].
- Headless skips everything after check.py:178 that reads installed, original-game and appkit records (:179-228); keep identities and fixture hashes. Unlink its own junit and evidence first.
- No code validates `check-evidence.json` today (grep: only check.py writes it, docs cite it). Add a small `require_canonical(record)` (mode in `native`/`sanitize`, no `not_run`) with a rejecting test.
- Registry JSON was 48 KB at a long scratch path (about 37 KB at repo path); `collect` caps streams at `STREAM_LIMIT = 65536` [VERIFIED: tests/interaction_record.py:16]. Use `ctest -N` text or a file read for unfiltered listings.

### Deadline and load (decision needed)

| Headless, 31 tests, 18 CPUs, load 7-18 [OBSERVED] | configure | cold build | ctest -j1 | ctest -j4 |
|---|---|---|---|---|
| plain | 0.6 s | 5.0 s | 12.9 s | 3.6 s |
| ASan+UBSan no-recover | 1.0 s | 8.5 s | 40.4 and 54.4 s | 13.2 s |

Not in these runs: `installed_graphics_public` (retained 4.5 s sanitize) and `qualification_evidence_contract` (1.0 s) [VERIFIED: build/sanitize/check-ctest.xml]. [INFERENCE] With those two, a cold serial sanitize run is about 55-75 s at loads 7-18 and longer under real overload, so check.py's `58-(time.monotonic()-start)` (:111, :260) cannot apply. Give headless its own overall deadline (recommend 300 s, under the 600 s GSD gate) and leave 58 s and all per-test TIMEOUTs unchanged. This is a new bound, not a raised one; record it as a choice. Phase 18 audit saw serial pass at load 133-165 and a 10 s child time out at `-j 4` [CITED: DEBT-VERIFICATION.md section 5].

### Pattern 2: headroom (VER-04)
- Copy payload measured from file sizes: **260,278 of 262,144, 1,866 B free** [OBSERVED]. [VERIFIED: tests/installed_consumer.py:25-26] `FILE_CAP = 65536`, `TOTAL_CAP = 262144`.
- New `tests/bounded_process.py`: `STREAM_LIMIT`, `collect` (interaction_record.py:73-137, 2,844 B), a local `require`, `bounded_read` (:140-149). Copied wrappers import only those two [VERIFIED: tests/original_game_record.py:14, tests/appkit_host_runner.py:14] `from interaction_record import bounded_read, collect`. Keep `excerpt` in interaction_record and re-import the rest there, so other importers are untouched. Projected headroom about 47 KB [INFERENCE].
- Builder: **63,003 of 65,536** [VERIFIED: scripts/build_sh2_tracer.py:76] `INPUT_LIMIT = 64 * 1024`. Move VDP1 constants, validators (:430-536, 7,147 B) and self-tests (:919-993, 4,283 B) to `scripts/sh2_vdp1_admission.py`: about 14 KB free [INFERENCE]. Add an explicit `"admission"` key to `FIXTURE_SPECS` (:31-64), dispatch on it at :546-563, :683-690, :1055-1064, replacing `fixture.endswith("game")` (:543), and key `builder_sources` with `Path(module.__file__).resolve().relative_to(ROOT).as_posix()` (:1131). Follow the existing `sys.modules.setdefault("scripts.build_sh2_tracer", ...)` pattern (:541).

### Pattern 3: no-native installed consumer (VER-08)
- Darwin branches [VERIFIED: tests/installed_consumer.py] at :488, :492, :525, :746 (copy controls, builds `appkit_background_smoke`), :795 (executables and sources), :883-885 (appkit wrapper). Also gate the copied CMake [VERIFIED: tests/installed/CMakeLists.txt:39-54] `if(APPLE)` builds `virtuasaturn-appkit-host`, `virtuasaturn-appkit`, `appkit_background_smoke`.
- Use `option(VS_CONSUMER_APPKIT ... OFF)` and `if(APPLE AND VS_CONSUMER_APPKIT)`. Pass ON only from the native path, inside the shared `configure()` helper (:737-744) so every probe and the restored-package build inherit it. Default OFF fails closed: native then fails `compile_inputs` (:799-800) instead of silently launching.
- One predicate `native = darwin and args.native` replaces the run-path platform tests. Leave `validate_evidence` platform logic alone.
- Distinct mode (`headless`/`headless-sanitize`), distinct report, marker and artifact directory names; never unlink or write the canonical files (:685-687) or `installed-artifacts` (:853-862). Refuse a build dir whose cache says `VS_ENABLE_APPKIT:BOOL=ON`. Canonical rejection already exists: [VERIFIED: :462-463] `mode in ("native","sanitize"),"evidence_schema"`; add that mutation to qualification_evidence_contract.
- Before the first built binary runs (:875), assert no `.m` in compile commands and no AppKit/AVFAudio in any link line.
- **Recommended hardening (closes the bare-ctest hole):** on Darwin require exactly one of `--native`/`--no-native` for the run path, and have CMake pass `--native` only under `APPLE AND VS_ENABLE_APPKIT`. A bare `ctest` on an AppKit-OFF tree then refuses instead of launching. Non-Darwin unchanged.
- Do **not** register it in CTest by default. Retained stages minus AppKit work suggest about 11 s plain, 22 s sanitize [INFERENCE]; it would share `vs_build_tree` and lengthen the canonical sanitizer chain (35.8 s ctest, 43.4 of 58 s). Run it as a documented separate command, measure once against the 40 s internal deadline (above 36 s goes to the owner), record "not registered".

## Pins disturbed by planned edits (Q1)

| Edit | What asserts it | Companion change |
|---|---|---|
| A. check.py names/lists | qualification_evidence_contract.py:27 imports `REQUIRED, validate_required_tests`; installed_copy_contract.py:28 imports the latter | Keep both names and signature (`required=` already parametric) |
| A. identity list check.py:229-247 | `sha(ROOT/name)` raises on a missing file (`check_exception`) | Add helper, new admission module, new control runner; list `appkit_audio_runner.py`, smoke and host source for all platforms; `tests/*.c` is globbed |
| B. any new CTest | `validate_required_tests` exact set (:86-88); headless registry compare; CMakeLists.txt:440 comment | Register and update REQUIRED + HEADLESS in one commit |
| B. new RESOURCE_LOCK | `check_lock_groups` rejects unknown or missing (qualification :36-77) | New tests write nothing: no lock |
| C. split | `COPY_MANIFEST` installed_consumer.py:35 lists `"tests/interaction_record.py"` | Replace with helper; add interaction_record to `source_identities` extras (:283-293) and check.py list; qualification :515, :574 use `collect` (keep re-export) |
| D. builder | tracer_record.py:256-265, :287-288 require `builder_sources` == builder + `sh2_admission.py` for sh2-tracer | Do not move tracer logic |
| D. builder | CMake DEPENDS lists (vdp1 :235-237) | Add the new module, or incremental trees keep stale fixtures with nothing failing |
| D. builder | exact/subset `negative_admission_tests` pins: original_audio_game_runner.py:65,249; original_graphics_game_runner.py:200-202; audio_profile runner :104 | Keep control names and order |
| E. CMake flags | substring checks `-fsanitize=address,undefined` (installed_consumer :507, :803, :822-833; qualification :236) still match | If validation also requires no-recover, update synthetic flags at qualification :524 |
| F. copied CMake | counted in copy cap; compiled-source closure :792-800 | Edit only after C |
| G. appkit_audio_runner | [VERIFIED :571-573] `total == 16.5` and exact `CHILD_DEADLINES` names; :553 mutation codes == `CODES`; :488-508 anchor strings in host and smoke sources | Add no synthetic child; add mutations using existing code `background_safety` |
| H. fixtures | `original-four-cell-graphics/manifest.json` bytes pinned in sh2_audio_game_admission.py (`BASELINE_MANIFEST_SHA256`) | Do not edit fixtures |

No tracked script, runner or CMake file has its content hash pinned as a literal elsewhere [OBSERVED: hash scan of tracked files]. The archived Phase 18 preflight binding goes stale (expected; Phase 23 needs a fresh one).

**Counts after VER-03 and VER-05 (two new tests):** now Darwin REQUIRED 40, HEADLESS 33, NATIVE 7 [OBSERVED]; after: 42, 35, 7. Linux 38 becomes 40 (NATIVE 5).

### Safe edit order
1. check.py/check.sh flags, sets, headless flow, `require_canonical`, CMake `--native` hardening. Tests must be hermetic (see adversarial 3).
2. **Review gate** (read source; `ctest -N` on a freshly configured AppKit-OFF tree). Then first `--headless`, `--headless --sanitize`.
3. Switch config.json:57 `test_command` to `./scripts/check.sh --headless`; update AGENTS.md:63-79, README.md:20,30 (and surrounding prose, :90-100), tests/fixtures/sh2-diagnostic/README.md:23-24 and sh2-tracer/README.md:10-14. Do not rewrite historical qualification rows.
4. VER-04 splits. 5. VER-03 and VER-05. 6. VER-08, review, first run (this run also first proves the copied wrappers find the new helper). 7. VER-07 delta, then audits on final code.

## Every route to a native launch (Q2)

| Route | Mechanism [VERIFIED/OBSERVED] | Closure |
|---|---|---|
| Fixture auto-insertion | Four validators have `FIXTURES_REQUIRED installed_route` (CMakeLists.txt:119,448,489,531), registered even with AppKit OFF; `ctest -N -R '^original_game_contract$'` lists `installed_consumer` too | Exclude fixtures and reject FIXTURES_* in selection |
| Setup test itself | `ctest --fixture-exclude-any '.*'` unfiltered still lists all 38, including `installed_consumer` | Explicit HEADLESS regex; script flag hardening |
| Bare `ctest`, `cmake --build <tree> --target test` | Any tree; `build/gate-headless` and `audio-headless` are AppKit OFF yet register the route | Script flag hardening; docs |
| AppKit-ON trees | `build/native`, `build/sanitize` cache `VS_ENABLE_APPKIT:BOOL=ON` and register the appkit tests | Never run `ctest` there; headless uses its own trees and checks cache says OFF |
| Copied consumer | Python Darwin branches plus copied `if(APPLE)` | Pattern 3 |
| Appkit runners | `appkit_audio_runner.py` without `--self-test` launches smoke and app (:600-633) | Vet command; `--self-test` returns before `run` (:662-663) |
| Self-test | spawns only `[sys.executable,"-I","-B","-c",body]` (:334-343); reads host and smoke sources | Safe to register outside the AppKit CMake block (:533-563) [source review] |
| Headless-registered scripts | `installed_graphics_public` runs `--graphics-public-only` (:435-437), no platform branch (installed_consumer.py:654-662); `qualification_evidence_contract` calls `main()` only with `--validate` and runs `ctest --show-only` | Keep as is |
| Other runners | `collect`, headless_record and smpc `subprocess.run` start in-tree headless binaries or Python; in my AppKit-OFF build no executable linked a framework | none |
| GSD agents | post-merge gate runs `test_command`; verifier, auditor (has Bash), audit-fix may run commands from docs. No build command is auto-detected at repo root | State the boundary in each spawn prompt; fix docs early |

## Sanitizers (VER-03, Q3)

[VERIFIED: CMakeLists.txt:22-23] `add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)` / `add_link_options(-fsanitize=address,undefined)`; copied CMake :11-12 the same. Add `-fno-sanitize-recover=all` to both compile lines.

Observed on macOS with a toy project:

| Case | Direct exit | CTest exit-code test | CTest PASS regex | WILL_FAIL |
|---|---|---|---|---|
| UBSan recover (today) | 0, continues | pass (**false**) | pass (**false**) | fail |
| UBSan no-recover, macOS default | SIGABRT | fail | fail | fail |
| No-recover with `abort_on_error=0` (stands in for Linux default [ASSUMED]) | non-zero | fail | **pass** | pass |
| Same plus FAIL regex | | | fail | |
| Inherited `exitcode=0:abort_on_error=0:log_path=...` | **0, empty stderr** | pass [INFERENCE from exit 0] | | |

CTest docs: PASS regex ignores exit code, signals may still fail; FAIL regex fails regardless of exit code [CITED: cmake.org prop_test pages]. Clang documents default recovery [CITED: clang.llvm.org/docs/UndefinedBehaviorSanitizer.html].

| Test kind | Gate |
|---|---|
| Exit-code C tests | no-recover flag |
| 13 PASS-regex tests (AppKit OFF) + appkit_audio_smoke + new ones | flag + one loop applying FAIL regex to **all** tests [OBSERVED to work] |
| `collect` runners (including copied wrappers, appkit runners) | detector in `collect` sets `error="sanitizer_report"`; every consumer already rejects a non-None error |
| `classify_attempt` | give it a distinct classification: control `validator_exception` (interaction_record.py:449-451) expects `harness_failure` and would mask it |
| headless_record.py | `subprocess.run` (:60-61, :308, :338); negatives accept any non-zero (:264, :273, :319), so even SIGABRT passes: check stderr for the pattern |
| smpc_contract_runner.py:7-9 | checks exit code only: same stderr check |
| Child with stderr to DEVNULL (interaction_record :390, :659) | return code already asserted; no change |
| check.py / direct runs | remove `ASAN_OPTIONS`, `UBSAN_OPTIONS`, `LSAN_OPTIONS` from the child environment; the control also fails if suppressed |

```cmake
# end of if(BUILD_TESTING); verified shape
get_property(VS_ALL_TESTS DIRECTORY PROPERTY TESTS)
set_tests_properties(${VS_ALL_TESTS} PROPERTIES FAIL_REGULAR_EXPRESSION
  ":[0-9]+:[0-9]+: runtime error: ;==[0-9]+==ERROR: [A-Za-z]*Sanitizer;SUMMARY: [A-Za-z]*Sanitizer:")
```
```python
# detector; matched real UBSan and ASan output, not clean output or the regex text in registry JSON
SANITIZER = re.compile(rb":[0-9]+:[0-9]+: runtime error: |==[0-9]+==ERROR: [A-Za-z]*Sanitizer|SUMMARY: [A-Za-z]*Sanitizer:")
```
A looser literal such as `runtime error: ` would match the json-v1 listing that `collect` reads once the property exists.

**Must-fail control:** `tests/sanitizer_halt_control.c` (volatile operands; prints `before`, performs signed overflow only when asked, prints `after`; no per-target flags) plus `tests/sanitizer_halt_contract.py`, registered in both modes with the mode passed from CMake. Sanitize mode requires: `before` present, `after` absent, non-zero exit, `error == "sanitizer_report"`, and the overflow message. A missing binary or unrelated crash must fail it. Plain mode runs only the clean path and says so (vacuous there by design). RED evidence: one recover-mode build in which the control fails. Do not use WILL_FAIL. Add a registry check (beside the lock-group test) that every test carries the FAIL regex, with a removal mutation.

**UB exposure result [OBSERVED]:** 31 headless CTests (all HEADLESS except the two that run installed_consumer.py code) passed with `-fno-sanitize-recover=all` (added via `CMAKE_C_FLAGS`), no report in LastTest.log. `installed_graphics_consumer`, `installed_audio_consumer` and a directly compiled `tests/installed/consumer.c` with their controls: expected exit codes, empty stderr. **[UNKNOWN]:** the two excluded tests' Python paths, copied-consumer build of `original_game_contract.c` in Release (its in-tree Debug build passed), Objective-C and AppKit, Linux/LeakSanitizer.

## Host record items (VER-05)

- [VERIFIED: tests/appkit_audio_runner.py:232-238] `safety_ok` gates `realtime_starts`, `touched_before_enable`, `live_engine_constructed` only. Add `input_touches == 0` and `config_changes == 0` (smoke emits both, appkit_audio_smoke.m:169-170) with one `main_mutations` entry each and a probe mutation.
- Register `--self-test --vectors <expected-vectors.json> --host-source <appkit_host.m>` as `appkit_audio_runner_self_test`, PASS regex `appkit audio runner self-test passed`, TIMEOUT 10, outside the AppKit block. The `appkit_` prefix keeps it out of the interim name-based gate before review. [INFERENCE] its 0.5 s Python child deadlines may flake under heavy load.
- P18 IN-04 headless: :295 `bound = max(1, probe["max_error_lsb"])` becomes the probe value (add a 1 LSB mutation); installed_consumer.py:174 compare against identities computed independently (same self-compare at :125); host_audio_sink_contract.c:722-734 drop the self-compare half or add a last-frame sentinel around the short-capacity refusal. Smoke offset search stays deferred.
- Native effect of both counter gates remains unobserved.

## VDP2 cycle-pattern recheck (VER-07, Q4)

**Read:** Sega VDP2 User's Manual scan ST-58-R2-060194 (third-party mirror), section 3.3, printed pages 31-38 (selected pages), register layout p.39, Table 3.5 p.40, viewed as page images; HTML conversion pages p03_31 and p03_35 as cross-check. **Not read:** other chapters, other editions, errata or technical bulletins; no hardware or emulator observation. The scan carries confidentiality marks and a no-copy flag; a local text extraction was used once to locate pages and deleted. Nothing is reproduced beyond references and register values.

**Result: finding confirmed** [CITED: ST-58-R2 section 3.3].
- Table 3.3 (p.34): a 32,768-colour normal screen at 1x needs **4** character or bitmap data reads per cycle; p.33 requires the selected count to equal it.
- p.39 and Table 3.5 (p.40): T0 is the top nibble; `4` = NBG0 pattern data read, `E` = CPU, `F` = no access, `0` = NBG0 pattern name read. [VERIFIED: src/core.c:363-364] `{0x010U, UINT16_C(0x44ef)}` / `{0x012U, UINT16_C(0xffff)}` therefore selects **2**. The Phase 7 statement "requires two" (07-ADVERSARIAL.md:8) is wrong.
- p.32 asks for "no access" in unneeded timings; p.39 says cycle registers reset to 0. The core admits no write to CYCB0L/U (`default: return 0;`, src/core.c:938) and reset zeroes registers (:464), so bank B holds code 0. [UNKNOWN] whether that matters for an unused bank, and what hardware would display for either point.

**Correction to dated research:** the `04EF` candidate in GRAPHICS.md:45 was for a cell-format tile plane. Profile 6 builds on the bitmap profile, where it is not compliant. [INFERENCE, decide in Phase 20] four `4` codes in CYCA0 (for example `4444` with `EEEE` or `FFFF`) and `FFFF` for CYCB0L/U, which needs new writable offsets for profile 6 only; Table 3.4 limits are keyed to pattern name timing, which bitmap format does not use.

**Edits:** dated delta in docs/qualification.md (qualifies the "Manual semantic source review supports the chosen tuple" wording at :302) and a short note at docs/api-contract.md:240-244. No change to core, fixtures, tests or archived v1.1 records. Profiles 3-5 behavior unchanged.

## Retroactive audits (VER-06, Q5)

- Lookup confirmed by running `gsd query init.phase-op 15..18` (read-only; tree unchanged): each resolves to `.planning/milestones/v1.3-phases/<NN-slug>/`, `commit_docs: true` [OBSERVED]. Fallback code: GSD:bin/lib/phase-locator.cjs `findPhaseInternal`, archive loop at :587.
- All have PLAN and SUMMARY files (State B), no SECURITY.md, no "Threat Flags" section.

| Phase | Plans | Rows / unique IDs | High | High IDs (T-NN-xx) | Coverage themes |
|---|---|---|---|---|---|
| 15 | 5 | 23 / 19 | 9 | 01,02,03,06,09,10,12,14,15 | audio read destination and overlap bounds, FIFO growth, oracle independence, provenance, protected content, headless selection |
| 16 | 7 | 34 / 28 | 11 | 01,02,09,10,11,16,18,20,21,24,25 | slot/RAM indexing, loop wrap, gain arithmetic, partial state on refusal, player parsing, headless selection |
| 17 | 6 | 33 / 28 | 10 | 02,03,05,08,09,12,13,14,20,26 | consumer I/O and parsing, admission hunks, oracle expectations, bounded loops, writers, headless selection |
| 18 | 8 | 43 / 36 | 13 | 01,03,04,05,08,13,15,18,19,23,27,29,32 | ring and buffer bounds, render race, selection and locks, live-playback and focus safety, speaker contact, retry hygiene, deadline integrity |

(Repeated IDs are the per-plan `T-NN-SC` install row.) Accept rows also include T-16-04 and T-16-13.

- ASVS level 1 short-circuits to no auditor when nothing is open [VERIFIED: GSD:workflows/secure-phase.md:87-89]; the orchestrator must spawn it anyway and record the deviation.
- Prompt the auditor: read-only; no builds, tests, check scripts, `ctest`, installed or appkit runners; file:line at HEAD; supply a moved-symbol map (helper split, VDP1 module) so greps do not report false OPEN; native and focus threats judged from retained records and labelled so; unregistered surface as warnings; SECURITY.md written from the template by the orchestrator; no PLAN, SUMMARY or VERIFICATION edits. An open high threat gets a gap plan before Phase 20.
- Schedule after code plans so line evidence stays valid.

## Don't Hand-Roll

| Problem | Use instead |
|---|---|
| Child launch, bounds, reaping | existing `collect` |
| Halting | compiler `-fno-sanitize-recover=all`, not output scraping alone |
| Selection | CTest `-R`, `--fixture-exclude-any`, `--show-only=json-v1` |
| Registry assertions | the `check_lock_groups` pattern (pure function plus mutations) |
| Audit | `/gsd-secure-phase` and its auditor |

## Runtime State Inventory (file splits and gate change)

| Category | Finding | Action |
|---|---|---|
| Stored data | None: no datastore | none |
| Live service config | `.planning/config.json` `test_command` | edit after review |
| OS-registered state | None found in the repo | none |
| Secrets/env vars | None; sanitizer option variables can suppress reports | scrub in check.py |
| Build artifacts | Stale trees with AppKit ON/OFF caches; retained evidence binds v1.3 sources | new headless trees; never overwrite canonical records |

## Adversarial pass

False pass:
1. New test registered, not classified, filtered out. Counter: unfiltered registry equality.
2. HEADLESS derived from REQUIRED. Counter: literal set.
3. A refusal test calls `check.main()` unstubbed: if refusal breaks, the **automatic gate** (which runs qualification_evidence_contract) executes the AppKit-ON flow. Counter: test pure functions; if calling `main`, patch `collect`, `subprocess.Popen` and `Path.mkdir` to raise. Never run bare `check.sh` in the real tree to demonstrate refusal; use a scratch copy, absolute Python and an empty `PATH`.
4. Sanitizer report swallowed by environment, any-nonzero negatives, `harness_failure` controls, or PASS regex. Counters above.
5. Control "fails" for the wrong reason. Counter: marker, message and classification checks.
6. Headless record read as canonical, or it overwrites canonical files. Counter: distinct names and rejection test. State that headless closes no native claim.
7. Split module missing from CMake DEPENDS: stale fixture passes.
8. Auditor rubber-stamp (L1 skip) or an audit of pre-split lines.

Accidental launch:
9. Interim gate is name-based (`-E '^(installed_.*|original_game_contract|appkit_.*)$'`): a new native-capable test with another name runs after the next wave. Keep such names under `installed_`/`appkit_`; interim selection is 32 now [OBSERVED].
10. A verify block naming bare `check.sh`, `ctest` without `-R`, or `installed_consumer.py` without `--no-native`. Plan verify blocks must use only listed headless commands, and none before the review gate.
11. Forgotten flag in a copied configure probe. Counter: default-OFF option.

## Open Questions (RESOLVED)

Resolved by the orchestrator on 2026-12-01 under delegated reversible decisions (see CONTEXT.md): 1 adopt 300 s as a new headless-only bound; 2 pass check.py's interpreter to CMake; 3 adopt the stricter flag requirement and state it in the plan; 4 no CLAUDE.md change.

1. Headless overall deadline. Recommend 300 s; record it. Owner not required under existing delegation unless treated as a bound change.
2. Interpreter mismatch [OBSERVED]: this shell's `python3` is 3.15.2 while CMake selects 3.14.4; `validate_evidence` compares `tools.python` (installed_consumer.py:500, :625), so a future canonical run launched this way would likely fail `evidence_tools` [INFERENCE]. Not exercised headlessly. Option: configure with `-DPython3_EXECUTABLE` set to check.py's interpreter, or record for Phase 23.
3. `installed_consumer` flag hardening goes beyond the locked "additive mode" wording while serving the phase goal. Recommend adopting; planner to state it.
4. `.claude/CLAUDE.md` needs no change; AGENTS.md wording change is owner-approved (AUTONOMY.md, 2026-12-01).

## Assumptions Log

| # | Claim | Risk if wrong |
|---|---|---|
| A1 | Linux sanitizer default exits non-zero without SIGABRT; LeakSanitizer text matches the pattern | Linux PASS-regex gate incomplete; no Linux host here |
| A2 | `abort_on_error=0` faithfully stands in for Linux | same |
| A3 | `--target test` runs the full registry | table row only |
| A4 | No-native route timing and the 300 s figure | registration or deadline choice |

## Environment Availability

| Dependency | Available | Note |
|---|---|---|
| CMake/CTest 4.4.3, AppleClang 21 arm64 | yes | 18 CPUs |
| Python 3.14.4 (CMake) / 3.15.2 (shell) | yes | see question 2 |
| Pinned SH binutils under ignored `build/research-sh2-toolchain` | yes | required for fixtures; a cleanup removes it |
| Linux host | no | Linux claims stay unobserved |
| Native desktop authority | no | none requested |

## Validation Architecture

| Property | Value |
|---|---|
| Framework | CTest plus Python `unittest` and script self-tests |
| Config | CMakeLists.txt |
| Quick (until review) | `workflow.test_command`; targeted `ctest -R` on an AppKit-OFF tree after `-N` |
| Full (after review) | `./scripts/check.sh --headless`; phase gate adds `--headless --sanitize` |

| Req | Behavior to prove | Test (headless) | Exists |
|---|---|---|---|
| VER-01 | set invariants; unclassified, extra, missing, fixture-bearing selection rejected; record rejected as canonical; load fallback | new cases in qualification_evidence_contract with synthetic registry and load | Wave 0 |
| VER-02 | Darwin bare refuses with both flag names, no side effect; abbreviations rejected; Linux unchanged | same file, hermetic; one scratch-copy observation | Wave 0 |
| VER-03 | control halts; FAIL regex on all; detector cases (match, registry text, clean) | `sanitizer_halt_contract`, registry check; `--headless --sanitize` | Wave 0 |
| VER-04 | payload and builder sizes under unchanged bounds with recorded headroom | existing inventory test, builder self-read, no-native run | partly |
| VER-05 | counter mutations fail; self-test registered | `appkit_audio_runner_self_test` | register |
| VER-06 | four SECURITY.md files, 43 high rows dispositioned | manual: auditor evidence review | manual |
| VER-07 | delta recorded; profiles unchanged | `vdp2_frame_contract`, `graphics_profile_contract`; doc review | yes |
| VER-08 | no `.m`/framework before execution; mode rejected by validation; canonical files untouched; timing recorded | evidence_schema mutation; reviewed `--no-native` run | Wave 0 |

Sampling: per task, targeted headless; per wave, the gate; phase end, headless plus headless sanitize. Wave 0: the new cases above, control C file and runner. No framework install.

## Security Domain

ASVS L1, block on high. V5 input validation applies (strict argument parsing, bounded JSON and file reads: reuse existing readers). V1/V14 configuration: sanitizer flags and environment. V2, V3, V4, V6: not applicable (local offline tooling).

| Threat | STRIDE | Mitigation |
|---|---|---|
| Unauthorized native launch / focus theft | Elevation, Denial | explicit flags, default-off copied build, literal allowlist |
| Report suppression via environment | Tampering | scrub, must-fail control |
| Headless evidence passed off as canonical | Spoofing, Repudiation | distinct mode and rejection |
| Weakened copy admission during split | Tampering | keep no-follow reader, closed manifest, caps |

## Sources

- Primary: repository files at HEAD (cited above); scratch-copy builds and listings; CMake property help and [PASS_REGULAR_EXPRESSION](https://cmake.org/cmake/help/latest/prop_test/PASS_REGULAR_EXPRESSION.html); [Clang UBSan](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html); [VDP2 manual scan](https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf).
- Secondary: [p03_31](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p03_31.htm), [p03_35](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p03_35.htm); `.planning/research/v1.4-scope/DEBT-VERIFICATION.md`, GRAPHICS.md.
- **Valid until:** the next change to the cited files; re-read line numbers after each edit.
