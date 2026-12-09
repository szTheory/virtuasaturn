# Phase 20 Launch Check

Plan 20-07 (batched independent review of WR-01, the first-failing-run record writer and the five registrations). Nothing registered here, no changed selection logic and no record-writing code has been executed as a launch or selection path. The verdict sections below are filled in by the continuation after the independent review.

## Pre-run budget projection

Rule applied (plan 20-07, TIMEOUT rule): each TIMEOUT is 3 times the slowest recorded sanitized or plain measurement of that test's workload, rounded up to a multiple of 5 s, never below 10 s. The plan 20-08 sum cap is 14.6 s. The host was heavily loaded for every measurement (18 CPUs, load averages 10 to 31 depending on the run), so each figure is an upper-ish bound on a quiet host and was not re-measured.

| Term (test it feeds) | Measured | Source | Load line | 3x rule | TIMEOUT set |
|---|---|---|---|---|---|
| `profile6_contract`, sanitized direct run | 0.644 s (repeat 0.103 s) | 20-06 summary | host load 25 to 31 on 18 CPUs (deferred-items.md) | 1.93 s | 10 s (minimum) |
| `cpu_classification_sweep`, sanitized white-box sweep, five profiles | 0.159 to 0.165 s per profile, 0.81 s for five | 20-BASELINE.md, 20-02 summary (the orchestrator brief quotes 0.16 s, the per-profile figure) | load1 9.91 on 18 CPUs | 2.43 s | 10 s (minimum) |
| `sh2_decode_oracle`, full mode, sanitized build tree dumper plus mutant control | 0.93 s | 20-03 summary | not recorded in the summary | 2.79 s | 10 s (minimum) |
| `sh2_kernel_incomplete_control`, `build_sh2_kernels.py --self-test` including the new pure controls | 1.35 s wall (user 1.43 s, system 1.86 s) | measured in Task 1 of this plan, `time python3 -B scripts/build_sh2_kernels.py --output-dir build/phase20-kernels/self3 --self-test`, 26 controls | load averages 24.32 27.80 23.81 | 4.05 s | 10 s (minimum) |
| `sh2_kernel_oracle`, kernel `--verify` (two builds per kernel, host build and run, no runner form) | 1.51 s and 1.60 s | 20-10 summary | not recorded in the summary | 4.80 s | 10 s (minimum) |

Sum of the five measured terms: 0.644 + 0.81 + 0.93 + 1.35 + 1.60 = 5.33 s (with the single 0.16 s figure for the sweep the sum would be 4.68 s; the larger five-profile figure is used).

Projection: within 14.6 s

The planned re-slice (`--skip-reproducibility`) was therefore not applied; the registration of `sh2_kernel_oracle` carries no such option and no TIMEOUT, cap or other bound was raised. Every TIMEOUT is the 10 s minimum because 3 times the slowest measurement is below 10 s for all five tests.

Not covered by the projection: the registered `sh2_kernel_oracle` also runs the runner seven times (not measured, the runner form first executes in plan 20-08) and each of the seven runs is far shorter than the build, so it is expected to be small against the 10 s ceiling; plan 20-08 measures it.

### Flag for plan 20-08: `host_audio_sink_contract` timeout under load

`host_audio_sink_contract` (an existing, already reviewed registration, not changed here) timed out at its 10 s CTest limit on the sanitized tree under host load 25 to 31, while passing when run directly (about 11 s user, 37 s wall; see `deferred-items.md`). This plan does not change that registration. Plan 20-08 should rerun it on a quieter host before relying on a sanitized headless result.

## Registration facts for the reviewer

- Unfiltered registry: 45 tests (40 plus the five new names). HEADLESS: 40 names. README sentence reads 40.
- The unfiltered `ctest --show-only=json-v1` listing of `build/headless` is 52,713 bytes against the 60,000-byte bound (margin 7,287). The five new entries add about 3,700 bytes in total (profile6_contract 492, cpu_classification_sweep 748, sh2_decode_oracle 794, sh2_kernel_incomplete_control 701, sh2_kernel_oracle 957, as serialized by `json.dumps(indent=1)`).
- The registered commands were read with `ctest --test-dir build/headless -N -V -R '<five names>'` (listing only). On this host `${Python3_EXECUTABLE}` resolves to the PATH-selected `python3`; `${CMAKE_C_COMPILER}` is `/usr/bin/cc`.
- `SKIP_RETURN_CODE 77` is set on `sh2_decode_oracle` and `sh2_kernel_oracle` only, neither with PASS_REGULAR_EXPRESSION. All five TIMEOUTs are 10 s.
- The record path used by `sh2_kernel_oracle` is built from `${CMAKE_CURRENT_SOURCE_DIR}`; no absolute home path is in any committed file.

## Review record

- Reviewed commit: `5987498e663afa1cd190bb6c45a2e5d7d72d7e40`
- Reviewer role: separate read-only agent that did not write plans 20-01 to 20-10, spawned by the orchestrator. Commands: git read commands and `ctest -N` listings on `build/headless` only.
- Verdict: `approved`. HEAD matched the reviewed commit.
- Findings: items 1 to 10 all confirmed. Item 10: no pre-review run's evidence is discarded.
- Precondition re-checked by the executor after the verdict: `git diff --exit-code 5987498 -- scripts tests src include CMakeLists.txt` shows only the three pre-existing staged `.DS_Store` files (not part of any commit); `20-FIRST-FAILING-RUNS.json` is absent in the tree and at the reviewed commit.

## Security remediation review

- Reviewed commit: `2603bc6e8d251dbaff6f520714fb80595ab1317f`.
- Reviewer role: independent read-only launch-path reviewer, not an author of the remediation. It reviewed the three-file delta from `e0fd5be4f5d4c786a2792ad88478146a9a46fd0d` and ran no tests, builds, CMake commands, launch scripts or project binaries.
- Verdict: `APPROVE`. The fixes preserve existing bounded process execution, executable admission and path checks.
- The reviewed changes add the absolute `src` include directory for the mutation build, accept the actual `cpu_classification_sweep` CMake target name, index the assembler path in its admitted tuple, and make the host-compiler self-test expect the production `Failure` type.
- Precondition: `git diff --exit-code 2603bc6e8d251dbaff6f520714fb80595ab1317f -- scripts tests src include CMakeLists.txt` is empty. Owner-staged `.DS_Store` files and uncommitted planning settings remain outside the commit.

### Final source review after bounded test fixes

- Reviewed source state: `fccc1fd` (`fccc1fd` is the current code commit for the remediation recheck).
- The launch reviewer approved the complete source delta from `2603bc6`: the reader-helper scope fix in `87c3090` and the mutation assertion fix in `fccc1fd`. It confirmed there is no change to process launches, executable or path admission, deadlines, cleanup, CTest selection or native reachability. No code was run by the reviewer.
- The security reviewer independently confirmed that the negative control removes BT handling used by the `BRA` then `BT` delay-slot contract and requires exit 1 plus the specific `branch_in_slot` assertion diagnostic. It ran no code.
- `git diff --exit-code fccc1fd -- scripts tests src include CMakeLists.txt` is empty. The exact source state for the remaining Phase 20 recheck is approved.

### Final tool-path and evidence review

- Reviewed source commit: `7ef8ba1bd279a0dba9ea2141b984fc6b9862e05c`.
- The independent launch reviewer approved the complete delta from `fccc1fd`: full path-component symlink checks for the assembler and objdump, refusal of noncanonical provenance/vector inputs in verify and record modes, ancestor symlink checks for baseline outputs, minimal child environments, and the added mutation-wrapper identity hash. No tests, builds, scripts, CMake commands or project binaries were run by the reviewer.
- The reviewed code keeps the same fixed tools, executable paths, child deadlines and CTest selection. `git diff --exit-code 7ef8ba1 -- scripts tests/cpu_classification_contract.py tests/illegal_slot_mutation_contract.py tests/sh2_decode_oracle.py tests/kernels/README.md src include CMakeLists.txt` is empty. A staged owner `.DS_Store` file remains outside this source comparison and outside the commit.

### Original approved record-writing command (run once at the initial reviewed commit)

This command was run once with the initial reviewed commit. The exclusive phase-directory JSON already exists, so do not run this command again. The current remediation verification rechecks the existing record without replacing its original commit or outcomes.

`python3 -B scripts/build_sh2_kernels.py --output-dir build/phase20-kernels/ffr --record-first-failure --runner build/headless/kernel_runner --profile 6 --classification-sha256 <profile 6 digest from the equality run> --commit 5987498e663afa1cd190bb6c45a2e5d7d72d7e40 --host-cc /usr/bin/cc`

The literal `/usr/bin/cc` and the literal reviewed commit are used, not `command -v cc`.

The plan's source-history precondition is satisfied: the 20-09 decoder-dispatch rewrite (`94819f7`) is an ancestor of the profile 6 implementation commit (`2b8f5a9`), and `git log 2b8f5a9..HEAD -- src/sh2.c` is empty. The independent security reviewer found this does not invalidate D-13. The current equality recheck produced the same profile 6/profile 4 digest; treat current kernel outcomes as a recheck and retain the original record.

### Approved plan 20-08 scratch SKIP command

Scratch CMake project under `build/phase20-skip-scratch` with `project(... NONE)`, one test running `python3 scripts/build_sh2_kernels.py --output-dir <scratch>/out --verify --gcc-root <scratch>/missing --host-cc <cc>` with SKIP_RETURN_CODE 77; `ctest -N` first, then `ctest --test-dir <scratch tree> --output-junit <file>`. Required amendment: use absolute paths for both the interpreter and the script (or set WORKING_DIRECTORY to the repository root), otherwise the relative `scripts/` path exits 2 instead of 77. No AppKit target, no fixture.

### Corrections to the exception list

Exception (g): `scripts/capture_cpu_baseline.py` starts `git -C ROOT diff --quiet HEAD -- src include` (read-only), the host `cc` and the drivers it built; it never starts `cmake`. `cc` and `git` are resolved with `shutil.which` on PATH.

### Deferred items (not blockers for plan 20-08, which is headless only)

- A: `sh2_kernel_oracle` and `sh2_kernel_incomplete_control` fail in the canonical `build/native` and `build/sanitize` trees, because `runner_path_allowed` rejects those paths and the self-test scratch paths contain `build/native/`. Fix in a later reviewed change before any canonical native or sanitize run.
- C: `sh2_decode_oracle.build_path` and `cpu_classification_contract.check_runner` accept wider paths than registered; the registered argv is fixed by CMake.
- D: guard gaps (`--opt=appkit_x`, uppercase, `os.fork`, `posix_spawn`, `subprocess.getoutput`, `runpy` not banned); manual argv reading is the control.
- E: the `sh2_decode_oracle` default work directory resolves under the test cwd (still under ROOT/build).
- F: the record must exist before `sh2_kernel_oracle` runs (plan 20-08 writes it first).

### Flags carried to plan 20-08

- `host_audio_sink_contract` timeout under heavy load (see above): rerun on a quieter host.
- The `sh2_kernel_oracle` 10 s TIMEOUT is tight under heavy host load, and the runner form is unmeasured until plan 20-08.

## Phase 20 first runs (plan 20-08, authoritative record of gate first runs)

Reviewed commit `5987498e663afa1cd190bb6c45a2e5d7d72d7e40`; `git diff --exit-code` over `scripts tests src include CMakeLists.txt` was empty before every run. All headless, non-canonical proxies. No window, dock icon or focus change appeared.

| Run | Command | Result | Tests run | Not run | Elapsed total / ctest | Configure / build | Parallel | Load before -> after (1m) |
|---|---|---|---|---|---|---|---|---|
| Direct ctest | five new tests, `--fixture-exclude-any '.*'` | pass 5/5, 5.19 s | 5 | n/a | n/a | n/a | n/a | 13.7 -> 14.0 |
| Plain 1 | `./scripts/check.sh --headless` | FAIL `required_tests_not_passed` | 40 | seven native names | 17.77 s / 14.26 s | 0.76 s / 2.63 s | 4 | 16.33 -> 14.2 |
| Plain 2 (user-authorized rerun) | `./scripts/check.sh --headless` | pass | 40 | seven native names | 11.38 s / 6.84 s | 0.73 s / 2.57 s | 4 | 12.36 -> 13.0 |
| Sanitize 1 | `./scripts/check.sh --headless --sanitize` | FAIL `required_tests_not_passed` | 40 | seven native names | 23.20 s / 16.66 s | 0.34 s / 6.16 s | 4 | 12.46 -> 12.05 |

Failures, all timeouts or deadlines under load, none a test assertion:
- Plain 1: `qualification_evidence_contract` 10.44 s (TIMEOUT 10 s), `sh2_kernel_oracle` 10.44 s (TIMEOUT 10 s), `headless_interaction_record` 8.40 s (`harness_error` stage `admission_controls`, `host_stage_failed`). Isolated ctest rerun of the three: pass at 9.56 s, 2.28 s, 3.67 s. `qualification_evidence_contract` has about 0.44 s margin even alone.
- Sanitize 1: `original_graphics_game_contract` 10.13 s with empty output (existing test, 7.73 s at the Phase 19 baseline). Not rerun: the authorization covered one plain rerun and one sanitize run, and a repeat failure needs a reviewed change, not a bound change.

Five new tests' elapsed times: plain 1 (0.01, 0.63, 0.67, 2.04, 10.44 s timeout), plain 2 (0.01, 0.42, 0.57, 1.72, 2.34 s, sum 5.06 s), sanitize 1 (profile6_contract 0.14, cpu_classification_sweep 1.41, sh2_decode_oracle 0.78, sh2_kernel_incomplete_control 1.46, sh2_kernel_oracle 2.40 s, sum 6.19 s). Projection recorded earlier: 5.33 s.

Record: `20-FIRST-FAILING-RUNS.json` SHA-256 `3dd3e1940f6eb8d9885c769237926cf9814650e0056326e87500e059cad57ede`.

SKIP observation (scratch project, absolute interpreter and script paths, SKIP_RETURN_CODE 77): `ctest -N` listed one test; the junit testcase is `notrun` with a `skipped` child, suite `skipped=1`; ctest's exit status was 0. Matches the gate's skipped-row handling (A2 settled).

Second `--record-first-failure` was not run; the refusal is covered by the plan 20-07 self-test control.

At this point, behavior on a quiet host, native timing and canonical sanitizer wall were unobserved; the sanitize gate had not passed and no go/no-go had been recorded. The later quiet-host completion is below.

### Sanitize 2 (user-authorized second sanitize run, unchanged reviewed code)

`./scripts/check.sh --headless --sanitize`: FAIL `required_tests_not_passed`, 40 tests selected, seven native names not run. Load before 15.94 18.30 17.84 (the host was not quiet; load rose to 31.64 21.75 19.09 after, by the end of the run). Configure 0.72 s, build 2.14 s, ctest 23.28 s. Failing tests: `original_graphics_game_contract` 10.13 s and `host_audio_sink_contract` 10.10 s (both existing, both at the 10 s TIMEOUT). The five new tests passed: 0.16, 1.77, 0.99, 1.66 and 3.05 s, sum 7.63 s. No rerun, no timeout or registration change; a reviewed change is required. No go/no-go recorded.

### Quiet-host completion (plan 20-08)

The one remaining sanitized check was run after the 1-minute host load was measured below the checkpoint threshold of about 8 (7.75 before, 8.18 after). The reviewed-code precondition remained true: `git diff --exit-code 5987498e663afa1cd190bb6c45a2e5d7d72d7e40 HEAD -- scripts tests src include CMakeLists.txt` was empty. `build/headless-sanitize` was AppKit OFF and the exact filtered CTest listing contained the 40 literal HEADLESS tests, excluded fixture setup, and omitted the installed validators and native names.

`./scripts/check.sh --headless --sanitize` passed once: 40 tests selected, seven native/installed names not run, total 17.628 s, configure 0.251 s, build 4.407 s, CTest 12.925 s, parallel level 4. The five new tests took 0.113, 1.121, 0.589, 1.148 and 1.757 s (sum 4.729 s). No timeout or bound changed. This completes the authorized sanitized run; it was not repeated.

The run is recorded in `build/headless-sanitize/headless-evidence.json` and `build/headless-sanitize/headless-ctest.xml`. It remains a headless, non-canonical observation; behavior under varying host load and canonical native timing remain unobserved.

### Security-remediation recheck (source commit 7ef8ba1)

The final reviewed source commit is `7ef8ba1bd279a0dba9ea2141b984fc6b9862e05c`. The launch review approved the complete source delta, and the final headless records hash `tests/illegal_slot_mutation_contract.py` alongside the other launch and evidence files. The owner-staged `.DS_Store` files and local planning settings are outside the source commit.

The original D-13 record remains authoritative and unchanged: it names reviewed commit `5987498e663afa1cd190bb6c45a2e5d7d72d7e40` and has SHA-256 `3dd3e1940f6eb8d9885c769237926cf9814650e0056326e87500e059cad57ede`. At the final source state, the profile 6 white-box equality recheck covered 65,536 words and matched profile 4 with SHA-256 `a721588e846f5c6abbd4fca66cd8838acf383136ab5dc762a67fe6ab44b5f0ff`. The decoder-dispatch commit `94819f7` precedes the profile 6 implementation commit `2b8f5a9`, and no later commit changes `src/sh2.c`. The current `sh2_kernel_oracle` runs passed and matched the original recorded outcomes; the record was not overwritten.

| Final recheck | Result | Test selection | Total / CTest | Configure / build | Parallel | Load before → after (1m) |
|---|---|---|---|---|---|---|
| Focused CTest | pass 7/7, 3.91 s | 7 headless contracts, fixtures excluded | n/a / 3.91 s | n/a | default | n/a |
| Plain | `./scripts/check.sh --headless`: pass | 40; seven names below not run | 5.401 / 4.233 s | 0.245 / 0.884 s | 4 | 3.75 → 3.93 |
| Sanitized | `./scripts/check.sh --headless --sanitize`: pass | 40; seven names below not run | 13.584 / 12.301 s | 0.254 / 0.983 s | 4 | 4.58 → 5.55 |

The exact not-run names were `appkit_audio_smoke`, `appkit_background_smoke`, `installed_audio_contract`, `installed_consumer`, `installed_copy_contract`, `installed_graphics_contract` and `original_game_contract`. Both runs used the literal 40-name HEADLESS selection, with fixture setup excluded; both build trees were AppKit OFF and native tests OFF. The evidence records are non-canonical.

| Test | Plain (s) | Sanitized (s) |
|---|---:|---:|
| `profile6_contract` | 0.006 | 0.108 |
| `cpu_classification_sweep` | 0.298 | 1.031 |
| `sh2_decode_oracle` | 0.397 | 0.530 |
| `sh2_kernel_incomplete_control` | 1.116 | 1.078 |
| `sh2_kernel_oracle` | 1.356 | 1.653 |
| **Five-test sum** | **3.173** | **4.400** |
| `direct_load_contract` with the BT mutation control | 0.340 | 0.667 |

The new sanitized work including the mutation control totals 5.067 s, below the unchanged 14.6 s fit limit. Adding it to the retained 43.38 s canonical sanitizer observation projects 48.447 s against the unchanged 58 s deadline. No bound or CTest timeout changed.

The plain evidence SHA-256 is `a5e8530d4c84dd7aa48212ba311dcfc4bc48733d2059d68d46e4c40ebcef7bfc`; the sanitized evidence SHA-256 is `cfc5acbec528fc5eba9ec96682b35e356f6c737bcd8ee7893892065cf645c1b3`. Both JUnit files contain no failed or skipped tests. The scratch SKIP observation remains the earlier one-time CTest observation recorded above; no second record write was attempted.

Initial post-audit failures were diagnosed and fixed before this recheck: the mutation build lacked the source include path, the sweep runner check used the source filename instead of the CMake target name, the kernel self-test had an out-of-scope helper, the assembler path used a tuple instead of its path member, and the illegal-slot mutation removed BRA although the contract varies BT in the slot. The final mutation now requires the baseline to pass and the mutant to exit 1 on the exact `branch_in_slot` assertion. Tool-path controls now reject intermediate symlinks, verified modes pin their committed inputs, output checks cover repository ancestors, and host-run wrappers pass only `LC_ALL=C`.

Still unobserved: behavior under real host-load variation, native timing, hardware behavior, and canonical sanitizer wall time. These checks establish only the named local headless observations.

### Post-review source recheck (`edc86ac`)

The code review fixes were committed as `de73f02` (validate the first-failure
classification claim), `8fa9f4b` (remove implementation-defined sign
conversion), and `edc86ac` (use branchless, bounded sign extension). The
post-fix code review is clean. The focused security recheck at `edc86ac`
confirmed zero open threats across all 32 rows.

The first portable decoder form used a conditional magnitude conversion. Its
sanitized `original_graphics_game_contract` crossed the existing 10-second
child deadline at 10.14 seconds, including one isolated run. To distinguish a
decoder cost from host variation, the same single headless-sanitized CTest was
built from pre-fix source `7ef8ba1` and run with the same generated fixture; it
passed in 9.92 seconds. No fixture, timeout, or budget was changed. Commit
`edc86ac` replaced the conditional with a defined, branchless subtraction over
the masked 8-bit and 12-bit fields. The final full sanitizer run passed the
graphics contract; no CTest timeout was changed.

| Final run | Result | Tests | Total / CTest | Configure / build | Parallel | Load before → after (1m) |
|---|---|---:|---|---|---:|---|
| Plain `./scripts/check.sh --headless` | pass, non-canonical | 40 | 8.465 / 5.049 s | 0.294 / 3.070 s | 4 | 12.39 → 13.80 |
| Sanitized `./scripts/check.sh --headless --sanitize` | pass, non-canonical | 40 | 20.611 / 16.662 s | 0.295 / 3.604 s | 4 | 12.97 → 17.19 |

Both CTest reports contain 40 tests with zero failures and zero skips. Both
records omit the seven native and installed names listed in the preceding
recheck; AppKit and native tests were OFF and fixture setup was excluded. The
final QUAL-01 comparison matched all five guests at `edc86ac` and is retained
in `20-QUAL01-RECHECK.json`. The final check evidence hashes are:

- Plain evidence `9860954e8947d42fb3cc5691ab96c3201ed8483688020a0ae97bb193710d387f`;
  JUnit `5d57cc289c01d5167e981be29ab273a21ba166b33cf110995a9b8e88699faa21`.
- Sanitized evidence `6f520301b6cc567c29697eea3a6380eeeef0b6803f3035e629045c37dc49c1bd`;
  JUnit `96b7bb16fcd9b55a8aaca3e1310b66418570506f96c3c636794f33bbaa8ed369`.
- QUAL-01 recheck `9f5a61d214c7b80ed6ee69e849253029dd402e1ef1a9511622334316d84ddd7d`.

The final five sanitized CPU checks total 6.544 seconds, or 7.577 seconds with
the wrapped direct-load contract. Their projection is 50.957 seconds against
the unchanged 58-second limit. The headless records are non-canonical; they do
not establish native, canonical sanitizer, hardware, or performance behavior.
