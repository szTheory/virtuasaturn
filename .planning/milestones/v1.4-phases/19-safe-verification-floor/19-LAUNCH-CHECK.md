# Phase 19 Launch Check

## Headless gate

- Reviewed commit: `cc7c018b120e697dd92e58c266730232c95a426b`
- Reviewer role: separate read-only agent that did not write plan 19-01
- Verdict: approved (Task 1 of plan 19-02, resolved by the orchestrator)
- Precondition re-checked by the executor before the first run: `git diff --exit-code cc7c018 -- scripts tests src include CMakeLists.txt` exited 0, HEAD equal to the reviewed commit, branch main.
- Reviewer commands: git read commands and `ctest -N` listings on `build/gate-headless` only; no check script, build or test execution.

### Findings (all eight plan items confirmed)

1. A bare or `--sanitize`-only macOS call is refused before any mkdir or spawn (`scripts/check.sh:8-16`, `scripts/check.py:118-125`, `:248-254`; first mkdir `:263`). Abbreviations and both mode flags are rejected (`:240-245`).
2. `--headless` forces AppKit OFF (`scripts/check.py:211-220`), the cache is verified (`:315-316`), the trees are `build/headless` and `build/headless-sanitize`, registry and selection are verified (`:332-337`) before the run (`:341`), one shared argv builder (`:170-177`).
3. HEADLESS is a 33-name literal, disjoint from NATIVE (7), the union equals REQUIRED (40). Selected commands launch no AppKit or audio-device program. `--fixture-exclude-any '.*'` is in the argv (`:173`).
4. The AppKit-OFF configure compiles no Objective-C (`CMakeLists.txt:72-97` gated). Custom commands run only the SH builder and encoders. An APPLE-only `ranlib -D` post-build step exists (`:35-37`) and launches no app.
5. The refusal tests are hermetic (`tests/qualification_evidence_contract.py:866-901`, `:916-936`).
6. `tests/installed_consumer.py` refuses its macOS run path without `--native` before any write or child (`:639-643`, `:690`). The four read-only or public-only modes launch nothing native.
7. The plan 19-01 pre-review exception is true: no `build/headless` directories existed and no appkit process of ours was running.
8. `VS_ENABLE_NATIVE_TESTS` defaults OFF (`CMakeLists.txt:13`). Both AppKit registrations and the installed route's `--native` sit under `APPLE AND VS_ENABLE_APPKIT AND VS_ENABLE_NATIVE_TESTS` (`:104-107`, `:545-573`).

### Reviewer notes

- (a) `build/native` and `build/sanitize` still carry old generated CTest registrations that would launch the app, so the AGENTS.md ban on ctest in those trees stays necessary.
- (b) Tools are found via PATH.
- (c) Selection stages fail closed over the 64 KiB collector cap.
- (d) The headless check runs `qualification_evidence_contract` in-process under mkdir and Popen patches and writes a temp dir inside its own build tree only.

### Plan 19-01 pre-review exception

Plan 19-01 recorded an exception for calls that ran before review: (a) importing check.py and installed_consumer.py and calling pure functions or listing-only ctest forms; (b) `check.main()` in-process with no flag, only `--sanitize` or parser-rejected arguments, with Darwin patched and `collect`, `Popen` and `Path.mkdir` patched to raise; (c) `installed_consumer.main()` in-process with a new empty `--build-dir` and collect, Popen and TemporaryDirectory patched to raise; (d) the contract's existing `--validate` calls. The reviewer confirmed this exception true (item 7): none of those calls can launch anything even if a refusal were broken, and no other check or installed-route entry point had run.

## First-run observations (executed once each at the reviewed commit)

Commands: `./scripts/check.sh --headless`, then (only after it passed) `./scripts/check.sh --headless --sanitize`. Neither was repeated. Both printed `VirtuaSaturn <mode>: pass` and the line that the record is non-canonical. A following read-only python check confirmed status pass, canonical false, 33 tests and 7 not-run names in both records.

| Item | headless | headless-sanitize |
|---|---|---|
| Tests run | 33 | 33 |
| Not run | appkit_audio_smoke, appkit_background_smoke, installed_audio_contract, installed_consumer, installed_copy_contract, installed_graphics_contract, original_game_contract | same 7 |
| Elapsed seconds | 9.55 | 22.14 |
| Configure seconds | 0.50 | 0.49 |
| Build seconds | 4.67 | 5.58 |
| ctest seconds | 4.31 | 16.01 |
| Load before | 10.69 9.61 10.22 | 11.81 9.94 10.33 |
| Load after | 12.88 10.08 10.38 | 12.66 10.22 10.42 |
| Parallel level | 4 (CPU count 18; load below CPU count, so no serial fallback) | 4 |
| Record SHA-256 | 1ee3e6fe0519131eaa03fa165501131c3bdcfea8660dc38a2f2ef4198dfc3ed7 | d6fdfcbf4b24ea5cefe0719679c66510796c75229960b54a9062238b12b30313 |

Records: `build/headless/headless-evidence.json`, `build/headless-sanitize/headless-evidence.json`. Both runs finished far inside the 300 s bound. Only `build/headless` and `build/headless-sanitize` were written; `build/native` and `build/sanitize` were not touched. No diagnosis or edit was needed. The serial fallback under real load remains unobserved (D-08, D-21).

## New check paths (plan 19-05)

Reviewed commit: 0a1e2cec0ca02f9a978ab1814af35c3621b09d56. Reviewer role: a separate read-only agent that did not write the code, resolved through the orchestrator. Verdict: `approved`. Before the first run `git diff --exit-code 0a1e2ce -- scripts tests src include CMakeLists.txt` exited 0 (checked by the orchestrator and again by the executor).

Reviewer commands: git read commands, an AST comparison of the launch call sites at cc7c018 and HEAD, and `ctest -N` listings of `build/gate-headless`. Nothing was built or executed.

### Findings (all eight plan items confirmed)

1. From cc7c018 to HEAD only the described launch and selection changes exist. The collector moved with exactly one added line (report classification, `tests/bounded_process.py` about :80). `build_sh2_tracer.py` `admission()` uses `import_module("scripts."+entry[0])` over `FIXTURE_SPECS` literals (:433-442), repo-local modules. The CMake diff is only the halting flag (:24), DEPENDS (:242) and the new block (:626-648).
2. The control (`tests/sanitizer_halt_control.c`) includes only limits.h, stdio.h and string.h. Its contract starts only the `--runner` binary through collect (`tests/sanitizer_halt_contract.py:42`, deadline 5).
3. Both registrations (`CMakeLists.txt:628-641`) are inside BUILD_TESTING only, outside any AppKit block, with no RESOURCE_LOCK, FIXTURES, DEPENDS or WILL_FAIL. The self-test command has `--self-test` and no `--runner` or `--app`. `main()` returns `self_test` at `tests/appkit_audio_runner.py:683-684` before the run path; only isolated python children start (:61-63).
4. `SELF_TEST_COMPLETING_DEADLINE` 3.0 (:52) reaches only the two completing synthetic children (:346-347); `run()` calls `synthetic_children(budget)` without it (:654). CHILD_DEADLINES, OVERALL_DEADLINE, CTEST_TIMEOUT and the 16.5 total are unchanged.
5. REQUIRED and HEADLESS gain exactly the two names. HEADLESS is a literal with 35 names, none native. Selection verification is untouched and `--fixture-exclude-any '.*'` remains (`scripts/check.py:177`).
6. The scrub removes exactly ASAN_OPTIONS, UBSAN_OPTIONS and LSAN_OPTIONS (`scripts/check.py:67-74`) and runs after `select_mode` and both refusal returns, before `build.mkdir` (:269-287). `stage_failure_code` tests sanitizer_report first (:76-83) and is used at :316-317. The added `scrubbed_environment` record field holds names only.
7. `--audio-public-only` starts only the headless `installed_audio_consumer` (`tests/installed_consumer.py:681-682`) and returns before the native run path.
8. The scratch CTest command was read in full: it reads the AppKit-OFF registry listing, configures a `project(... NONE)` scratch project and runs only `build/phase19-recover-control --overflow`. No WILL_FAIL, fixture or AppKit target.

Reviewer operational notes: run every command from the repository root; a halting or recover sanitizer run may invoke the macOS `atos` symbolizer or the system crash reporter (command-line tools, not apps); `build/native` and `build/sanitize` are touched by no listed command; no further launch route was found.

## First-run observations (plan 19-05, executed once each at the reviewed commit)

| Command | Result |
|---|---|
| Recover-mode control (`cc ... -fsanitize-recover=all`, then `tests/sanitizer_halt_contract.py --runner build/phase19-recover-control --sanitize`) | exit 1, printed `sanitizer halt contract: halt_not_observed` (this is the required failing observation; the binary is under ignored `build/` and is no check input) |
| Scratch CTest project `build/phase19-ctest-scratch` (two tests, recover-mode binary with `--overflow`, PASS_REGULAR_EXPRESSION `after`) | `recover_plain`: `Passed 0.07 sec`. `recover_pattern` (with the three project failure patterns read from the registry listing): `***Failed  Error regular expression found in output. Regex=[:[0-9]+:[0-9]+: runtime error: ]  0.07 sec`. No WILL_FAIL, nothing registered in the repository registry or any check. |
| Targeted plain tests (3 selected) | `qualification_evidence_contract` 1.52 s, `sanitizer_halt_contract` 0.06 s, `appkit_audio_runner_self_test` 0.63 s, all passed |
| json-v1 listing size | 48180 bytes (bound 60000) |
| `installed_consumer.py --audio-public-only` | status pass, component audio-public-evidence |
| `./scripts/check.sh --headless --sanitize` | `VirtuaSaturn headless-sanitize: pass`; 35 tests, 7 not run (the native names), canonical false, `scrubbed_environment` empty (no option variables were set) |

Sanitize record: `build/headless-sanitize/headless-evidence.json`, SHA-256 `ff2380972ee0a0abaad08978fd8ec43762621d4891c9927030996c30557b3716`. Elapsed 17.30 s (configure 0.25, build 5.33, ctest 11.62; summed test time 44.85 s at parallel level 4, CPU count 18; critical path `original_graphics_game_contract` 8.56 s). Load before 10.34 10.85 10.86, after 10.86 10.92 10.88. Selection stayed below the 300 s bound. The sanitizer run exposed no undefined behavior, so no fix and no diagnosis were needed. The plain headless mode was not run here; the wave gate runs it. `build/native` and `build/sanitize` were not written.

Unobserved: behavior and timing margins under real host load (the self-test's 3.0 s completing-child deadline, the serial fallback, the 300 s bound) and any native-device behavior of the new input_touches and config_changes assertions (D-21). The counters validate records only.

## No-native installed route

Plan 19-06. Reviewed commit `addc747ef165b9a704492519f457e6b2979f6f09`. Reviewer role: a separate read-only reviewer, not the author, using `git` read commands and `ctest -N` listings only. Verdict: `approved`. The orchestrator confirmed `git diff --exit-code addc747 -- scripts tests src include CMakeLists.txt` exits 0, and the executor re-checked it before the first run.

### Review findings (9 items, all confirmed)

1. One predicate `native = route_selection(...)` (`tests/installed_consumer.py:760`; returns darwin and `--native` at :656) gates every native-only branch: missing-copy controls :827, configure helper :825, compile sources and executables :876-879, appkit wrapper entry :969-970. With `--no-native` it is always False. Processes the route can start, in order: :812 `cmake --install` (installs only target `virtuasaturn` plus an APPLE ranlib -D), :825/:860 configure, :866 `cmake --build` (C targets only), :919 `nm -u` on the archive, :1039-1057 configure/build of destination copies, :960 `installed_graphics_consumer` x6, :965 `installed_audio_consumer` x5, :979 `original_game_record.py` wrapper, :997-1053 installed-consumer, :1058/:1061 `python -c`, :1064 a nonexistent path. The consumer CMake defines AppKit executables only inside `if(APPLE AND VS_CONSUMER_APPKIT)` (`tests/installed/CMakeLists.txt:40-55`); the export holds only `virtuasaturn`; the copied CMakeLists bytes must equal the repo's (:805) before install.
2. `option(VS_CONSUMER_APPKIT ... OFF)` (CMakeLists:10); `configure_arguments` (:701-711) passes ON only if native; all four configure sites use it; destination directories are fresh, no stale cache.
3. Cache assertion :761-762 precedes the first write (unlink :772-773, marker :774); product assertion :914-916 precedes the first built-binary execution (`graphics_public` :960); the build compiles and links but runs no product; both fail closed on empty inputs.
4. Only `original_game_record.py` runs in the wrapper loop; its children are the `--runner` binary, `python -c` children and a nonexistent path; C sources include libc and `virtuasaturn/core.h` only.
5. `route_outputs` (:667-671) names `installed-headless.json`, `installed-headless-run.json`, `original-game-headless-evidence.json`, `installed-headless-artifacts`; canonical names are written or removed only on the native branch. `cmake --install` also writes `install_manifest.txt` into the build tree (existing behavior, not a canonical name).
6. `scripts/check.py:217-219` admits `installed_consumer.py` in a headless selection only with `--graphics-public-only` or `--no-native`, never with `--native`.
7. A bare macOS invocation and `--native` with `--no-native` refuse before any write or child (:654-655, :653, :763-765).
8. `--validate` with `--no-native` is read-only and fails `evidence_schema`.
9. The sanitize variant changes only `-DVS_CONSUMER_SANITIZERS` (:706); the AppKit argument depends only on native. Task 3 commands use `build/headless` and `build/headless-sanitize`, both cached AppKit OFF.

Reviewer operational notes: the `--inventory-only`, `--graphics-public-only` and `--audio-public-only` branches run before route selection and launch only headless C consumers; the root `cmake -S . -B build/headless ... -DVS_ENABLE_APPKIT=OFF` step is a root build, not the installed route; a halting sanitizer run may invoke the macOS symbolizer or crash reporter (command-line tools, not apps).

### First runs (executed once each at addc747, sanitizer option variables unset)

| Command | Result | Wall (configure + build + route) | Route elapsed (report) |
|---|---|---|---|
| Plain: `build/headless`, `--no-native` | exit 0, status pass, mode headless, canonical false | 6 s | 5.463 s |
| Sanitize: `build/headless-sanitize`, `--sanitize --no-native` | exit 0, status pass, mode headless-sanitize, canonical false | 16 s | 15.539 s |

Report digests (SHA-256): `build/headless/installed-headless.json` `6c0efe263c3e3fb860add22eb8f88471ba4c4b0fe1a85e5a9aadde632db6f394`; `build/headless-sanitize/installed-headless.json` `a52127e0cd771080cd13376b07f81d444f267e1398bc124dbd68a5b393894397`. The record assertion passed: neither tree holds `installed-consumer.json`; both route reports, markers, observations and artifact directories carry the headless names. Both runs are below 36 s of the 40 s internal limit; no deadline failure; no sanitizer report.

### Registration decision (D-14)

Not registered. The fit rule needs the sanitize elapsed time at most 14.6 s (58 s canonical deadline minus the retained 43.38 s sanitizer wall) and both runs at most 36 s. Plain 5.463 s passes; sanitize 15.539 s exceeds 14.6 s by 0.94 s. So `installed_no_native` is not added to CTest, REQUIRED, HEADLESS or LOCK_GROUPS, and no selection change needs a further review.

Unobserved: behavior under real host load or with a different CPU count; the canonical native route (never run here); repeated-run variance (each run was executed once, and the sanitize time sits close to the fit bound).
