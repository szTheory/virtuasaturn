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
