---
phase: 19-safe-verification-floor
plan: 01
subsystem: verification-gate
status: complete
tags: [check, headless, native-opt-in, ctest-selection, refusal, installed-consumer, ver-01, ver-02, ver-08]
requires:
  - phase: 18
    provides: REQUIRED test set, lock groups, check.py canonical flow (read and extended)
provides:
  - scripts/check.sh and scripts/check.py with --headless or --native (mutually exclusive, no abbreviations) and --sanitize; a bare macOS command exits 2 before any side effect
  - literal HEADLESS (33) and NATIVE sets, check_selection_sets, parse_listing, check_registry, headless_ctest_argv, headless_run_argv, check_headless_selection, require_canonical, appkit_configure_arguments, fixture_identities, select_mode, parallel_level, native_load_refused
  - non-canonical build/headless{,-sanitize}/headless-evidence.json with canonical false and not_run
  - tests/installed_consumer.py route_selection and --native; CMake option VS_ENABLE_NATIVE_TESTS (default OFF) and VS_INSTALLED_NATIVE_ARGUMENT
  - contract classes HeadlessGate, LaunchRefusals, NativeOptIn and gates check_native_gating, check_native_registry
affects: [19-02, 19-03, 19-04, 19-05, 19-06, 19-07]
tech-stack:
  added: []
  patterns: [literal allowlist verified against the CTest registry, refusal before any side effect, hermetic main() tests with collect/Popen/mkdir patched to raise, default-off CMake option gating native registration]
key-files:
  created: []
  modified:
    - scripts/check.sh
    - scripts/check.py
    - tests/installed_consumer.py
    - tests/qualification_evidence_contract.py
    - CMakeLists.txt
key-decisions:
  - "19-01: refusal order in check.py main() is parse, select_mode, native load refusal, then build.mkdir; mkdir stays outside the guarded body so a broken refusal fails loudly in the hermetic test"
  - "19-01: check_headless_selection and headless_ctest_argv take an optional set argument defaulting to HEADLESS so tests can pass mutated sets without patching"
  - "19-01: the registry and selection stages fail with registry_listing or selection_listing if a listing exceeds the 64 KiB collector cap, rather than reading a truncated list"
  - "19-01: requirements VER-01, VER-02 and VER-08 are not marked complete: docs agreement, the first reviewed run and the no-native installed mode land in 19-02 and 19-06"
requirements-completed: []
duration: "about 25 min (start time not captured; estimated from commit times)"
completed: 2026-12-01
actuals:
  tokens: 15000
  tasks: 2
  commits: 2
commits: 2
plan_head_before: 392415e040bc7477d4819622533ac34843f031b5
plan_head_after: 10e458329f7aa75abe3bed42ec1c7dec0200069f
---

# Phase 19 Plan 01: Safe verification gate Summary

**check.py and check.sh take `--headless` or `--native` (with `--sanitize`), refuse a bare or shortened macOS command before creating a directory or starting a process, verify a literal 33-test HEADLESS allowlist against the CTest registry before running it, and write a non-canonical `headless-evidence.json`. The installed route refuses its macOS run path without `--native`, and CMake registers AppKit tests and passes `--native` only when `VS_ENABLE_NATIVE_TESTS` (default OFF) is set on an AppKit-ON tree. The new check itself has not been executed; that waits for the 19-02 review.**

## Tasks

| Task | Name | Commit | Files |
| ---- | ---- | ------ | ----- |
| 1 | One headless path end to end: flags, classification, selection verification, non-canonical record | 3e1df73 | scripts/check.sh, scripts/check.py, tests/qualification_evidence_contract.py |
| 2 | Native work only on explicit request: installed --native and default-off native-tests option | 10e4583 | tests/installed_consumer.py, CMakeLists.txt, tests/qualification_evidence_contract.py |

## What was built

- **Modes (D-04, D-05).** `select_mode` returns headless, headless-sanitize, native or sanitize. Darwin with neither flag raises `native_flag_required`; main prints one stderr line naming `--headless (no native tests)` and `--native (full check; needs current native authority)` and returns 2. The parser uses `allow_abbrev=False` and a mutually exclusive group, so `--nat`, `--head` and both flags exit 2 through argparse. Linux bare stays canonical. check.sh accepts only the three flags.
- **Selection (D-06).** HEADLESS is a set literal of 33 names (a test asserts it is an `ast.Set`). `check_selection_sets` rejects empty, overlap and incomplete. `check_registry` compares the unfiltered `ctest -N` names with REQUIRED minus the two AppKit tests; `check_headless_selection` compares the filtered json-v1 registry, rejects any FIXTURES_ property and vets commands (AppKit binaries, `appkit_host_runner.py`, `installed_consumer.py` without `--graphics-public-only`/`--no-native` or with `--native`, `appkit_audio_runner.py` without `--self-test`). Listing and running use one `-R` argument built from the sorted names.
- **Load and deadline (D-08, D-18, D-21).** `parallel_level` runs serially for headless at unknown or strictly higher load than the CPU count; `native_load_refused` refuses the macOS `--native` mode at the same threshold before configuring. `CANONICAL_DEADLINE=58` replaces both literals; `HEADLESS_DEADLINE=300`. The serial fallback is proven by composing `headless_run_argv` from simulated load lists (`-j 1` above, `-j 4` at equal load); no host load was generated.
- **Record (D-07).** Headless writes `headless-evidence.json` (schema 2, `canonical: false`, `not_run: sorted(NATIVE)`) and `headless-ctest.xml` in its own tree, unlinking both first; canonical modes call `require_canonical(report)` immediately before setting pass. Every mode now passes `-DPython3_EXECUTABLE=<sys.executable>` (D-19) and the configure switches from `appkit_configure_arguments`; headless checks the cache says `VS_ENABLE_APPKIT:BOOL=OFF`.
- **Installed route (D-17, D-20).** `route_selection` runs after the inventory/graphics/audio/validate branches and before the timer, marker or any child; refusal prints `{"status":"fail","failure":"native_flag_required"}` and returns 2. CMake declares `VS_ENABLE_NATIVE_TESTS` (OFF), keeps the AppKit targets and `add_dependencies` unconditional on APPKIT, and moves both AppKit `add_test`/`set_tests_properties` plus the `appkit-audio` directory behind `APPLE AND VS_ENABLE_APPKIT AND VS_ENABLE_NATIVE_TESTS`; `--native` is appended to `installed_consumer` only under the same condition.
- **Tests.** 26 contract tests (22 after Task 1): HeadlessGate (invariants, set, listing and registry mutations, reversed order, selection mutations, mode matrix, load matrix, simulated-load argv, record and configure rules, real-registry listings), LaunchRefusals (collect, Popen and mkdir patched to raise; no flag, `--sanitize` only, `--nat`, `--head`, both flags, `--hea --sanitize`, `--nati`; source-order check that the refusals precede `build.mkdir`), NativeOptIn (route matrix, hermetic installed main, source gating with 7 mutations, registry expectation with synthetic cases). The three listing forms are collected once per process and shared (including the lock-group test).

## Verification

- `cmake` configure of `build/gate-headless` with `-DVS_ENABLE_APPKIT=OFF`, build, `ctest -N` of the contract alone (one test listed), then the contract by ctest with `-R` and `--fixture-exclude-any '.*'`: passed, 26 tests, about 1.0 s (inside the 10 s CTest timeout).
- Classification one-liner (33 headless, disjoint, union equals REQUIRED): passed.
- AppKit-OFF registry with the option at its default: cache `VS_ENABLE_NATIVE_TESTS:BOOL=OFF`, `installed_consumer` without `--native`, `installed_graphics_public` with `--graphics-public-only`, no AppKit test. A throwaway AppKit-OFF tree configured with `-DVS_ENABLE_NATIVE_TESTS=ON` (never built, never tested, removed) shows the same: the option alone does not bypass the AppKit condition.
- `.planning/config.json` unchanged. The AppKit-OFF registry is unchanged by the CMake edit, so the wave-1 interim gate selection is unaffected.

## Not observed (stated plainly)

- `check.sh` and `check.py` were never run from a command line, so no `--headless` flow, headless record, 300 s deadline or canonical-mode change has executed. First execution is plan 19-02 after the review.
- The macOS refusal was exercised only in-process through the recorded exception (b) and (c) with launch points patched to raise; a real macOS command line was not run.
- Registration with AppKit ON and the option ON (both smoke tests and `--native` on `installed_consumer`) is source-checked by `check_native_gating` and unobserved: it needs an AppKit-ON tree, which this plan must not configure.
- The serial fallback behavior under real host load is unobserved (D-21); only the composed argv was checked.

## Review and launch-logic statement (D-02)

This plan changed launch and selection logic (check.sh, check.py mode/selection/environment/stage launching, CTest registrations and the installed route's platform branch). Nothing beyond the recorded exception ran. The cumulative diff `392415e..10e4583` for scripts/, tests/ and CMakeLists.txt awaits the independent read-only review in plan 19-02 Task 1.

## Deviations from Plan

None - plan executed as written. Two small additions: `check_headless_selection` and `headless_ctest_argv` accept an optional set argument defaulting to HEADLESS, and the contract adds a source-order test that the refusal returns precede `build.mkdir`. The generic step that marks plan requirements complete was skipped deliberately (see key-decisions) because VER-01, VER-02 and VER-08 are only partly delivered by this plan.

Side effects to note for later plans: every canonical configure now also carries `-DPython3_EXECUTABLE=...` (D-19), and the canonical identity list now includes the AppKit host, smoke and runner source files on every platform (the plan asked for this move).

## Known Stubs

None.

## Threat Flags

None. The new surface (flag parsing, registry listing, headless record) is covered by T-19-01 through T-19-05 and T-19-26.

## Self-Check: PASSED

- FOUND: scripts/check.py, scripts/check.sh, tests/installed_consumer.py, tests/qualification_evidence_contract.py, CMakeLists.txt
- FOUND commits: 3e1df73, 10e4583
