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
- The registered commands were read with `ctest --test-dir build/headless -N -V -R '<five names>'` (listing only). On this host `${Python3_EXECUTABLE}` resolves to `~/.venvs/internetarchive/bin/python3` (the first `python3` on PATH); `${CMAKE_C_COMPILER}` is `/usr/bin/cc`.
- `SKIP_RETURN_CODE 77` is set on `sh2_decode_oracle` and `sh2_kernel_oracle` only, neither with PASS_REGULAR_EXPRESSION. All five TIMEOUTs are 10 s.
- The record path used by `sh2_kernel_oracle` is built from `${CMAKE_CURRENT_SOURCE_DIR}`; no absolute home path is in any committed file.

## Review record

- Reviewed commit: `5987498e663afa1cd190bb6c45a2e5d7d72d7e40`
- Reviewer role: separate read-only agent that did not write plans 20-01 to 20-10, spawned by the orchestrator. Commands: git read commands and `ctest -N` listings on `build/headless` only.
- Verdict: `approved`. HEAD matched the reviewed commit.
- Findings: items 1 to 10 all confirmed. Item 10: no pre-review run's evidence is discarded.
- Precondition re-checked by the executor after the verdict: `git diff --exit-code 5987498 -- scripts tests src include CMakeLists.txt` shows only the three pre-existing staged `.DS_Store` files (not part of any commit); `20-FIRST-FAILING-RUNS.json` is absent in the tree and at the reviewed commit.

### Approved record-writing command (plan 20-08, run once)

Run after `cmake --build build/headless --target kernel_runner` and after the classification equality run exits 0, with `git diff 5987498e663afa1cd190bb6c45a2e5d7d72d7e40 HEAD -- scripts tests src include CMakeLists.txt` empty:

`python3 -B scripts/build_sh2_kernels.py --output-dir build/phase20-kernels/ffr --record-first-failure --runner build/headless/kernel_runner --profile 6 --classification-sha256 <profile 6 digest from the equality run> --commit 5987498e663afa1cd190bb6c45a2e5d7d72d7e40 --host-cc /usr/bin/cc`

The literal `/usr/bin/cc` and the literal reviewed commit are used, not `command -v cc`.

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
