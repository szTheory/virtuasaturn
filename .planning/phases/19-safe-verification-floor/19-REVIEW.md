---
phase: 19-safe-verification-floor
reviewed: 2026-12-01T00:00:00Z
depth: standard
files_reviewed: 20
files_reviewed_list:
  - scripts/check.py
  - scripts/check.sh
  - scripts/build_sh2_tracer.py
  - scripts/sh2_vdp1_admission.py
  - tests/bounded_process.py
  - tests/interaction_record.py
  - tests/installed_consumer.py
  - tests/installed/CMakeLists.txt
  - tests/qualification_evidence_contract.py
  - tests/appkit_audio_runner.py
  - tests/appkit_host_runner.py
  - tests/original_game_record.py
  - tests/sanitizer_halt_control.c
  - tests/sanitizer_halt_contract.py
  - tests/headless_record.py
  - tests/smpc_contract_runner.py
  - tests/host_audio_sink_contract.c
  - CMakeLists.txt
  - tests/fixtures/sh2-diagnostic/README.md
  - tests/fixtures/sh2-tracer/README.md
findings:
  critical: 0
  warning: 3
  info: 3
  total: 6
  necessity: 1
status: issues_found
---

# Phase 19: Code Review Report

**Reviewed:** 2026-12-01
**Depth:** standard
**Files Reviewed:** 20 (the two README files were skimmed only)
**Status:** issues_found

## Summary

I read the changes statically. I ran no builds, tests, check scripts or binaries, so every claim below comes from reading the code.

The core design holds up:

- Mode selection refuses a bare macOS run before any mkdir or child.
- The headless set, the native set and the required set are literal and checked against each other.
- The same `-R` argument is used for listing and running.
- The sanitizer scrub runs before the first child.
- Sanitizer reports are detected both in the collector (`report_error`) and through the CTest `FAIL_REGULAR_EXPRESSION` property.
- The report regexes were checked against their own listing text and do not self-match.
- I traced every `collect()` caller that accepts a non-zero exit as expected. All of them either require `error is None` or classify `sanitizer_report` as a distinct failure. I found no path where a sanitizer abort is absorbed as an "expected failure".

I found no blocker. The remaining issues are a gap in the headless native-launch predicate, a default-configuration regression on macOS, and an installed-route mode that nothing runs.

## Warnings

### WR-01: Headless selection check only inspects argv[0] and a few basenames

**File:** `scripts/check.py:216-226`
**Issue:** `check_headless_selection` is the gate predicate that is meant to prove no native target can start. It rejects a test only when:

- `command[0]` is `virtuasaturn-appkit` or starts with `appkit_`, or
- the literal basename `appkit_host_runner.py` appears anywhere in the command.

A native executable named in a later argument is not checked. A registration such as `python some_runner.py --runner .../appkit_background_smoke --app .../virtuasaturn-appkit` passes, because the Python script basename is not in the denylist and the other basenames are never compared. The mutation controls in `tests/qualification_evidence_contract.py` (test_selection_mutations) only exercise argv[0] and the two named scripts, so the gap is not covered.

Today the real protection is the configure step: `VS_ENABLE_APPKIT=OFF` is cache-asserted at line 342, and `VS_ENABLE_NATIVE_TESTS=OFF` is passed by `-D` but never cache-asserted. The command check is the second layer, and as written it is weaker than its docstring ("no command that could start a native target").

**Fix:**
```python
NATIVE_BASENAME=re.compile(r"^(virtuasaturn-appkit|appkit_[a-z_]*smoke|appkit_host_runner\.py)$")
...
for arg in command:
    base=os.path.basename(arg)
    # appkit_host.m (a --host-source input of the self-test) is data, not a program
    _fail(NATIVE_BASENAME.match(base) is None,"selection_command")
```
Add mutation controls with the native executable in a `--runner` or `--app` position. Also assert `VS_ENABLE_NATIVE_TESTS:BOOL=OFF` in the headless cache check next to `headless_appkit_cache` (line 342).

### WR-02: A plain macOS configure registers a test that always fails

**File:** `CMakeLists.txt:104-115`
**Issue:** `installed_consumer` is registered unconditionally. On macOS, `VS_ENABLE_NATIVE_TESTS` defaults to OFF, so `VS_INSTALLED_NATIVE_ARGUMENT` is empty. The script then refuses with `native_flag_required` (exit 2, `tests/installed_consumer.py` `route_selection`).

So a developer running `cmake -B build && ctest` on macOS gets a deterministic failure of `installed_consumer`. That test is `FIXTURES_SETUP installed_route`, so every `FIXTURES_REQUIRED installed_route` test (`installed_copy_contract`, `installed_graphics_contract`, `installed_audio_contract`, `original_game_contract`) is reported "Not Run".

The comment above the option says native tests are "registered ... only on request", but this test does not follow that rule. `check.py` hides the problem because it always passes `-DVS_ENABLE_NATIVE_TESTS=ON` on macOS. This is a quality regression for the raw configure path.

**Fix:** Register `installed_consumer` and the tests that require its fixture only when the route can run. That means non-APPLE, or APPLE with the native gate. Alternatively, on APPLE without the gate, pass `--no-native` so the route has a defined behavior (see WR-03).

### WR-03: The `--no-native` installed route is never invoked

**File:** `tests/installed_consumer.py:652-710, 759-775`; `scripts/check.py:222-224`
**Category:** necessity
**Issue:** A repo search finds no caller of `installed_consumer.py --no-native`:

- No CMake registration passes it.
- `check.py` never passes it.
- It appears only in the `check_headless_selection` allowance and in unit tests.

The contract test states "main() is never called with --no-native". That leaves `route_outputs(no_native=True)`, `require_appkit_off`, `require_no_native_products`, the `installed-headless*.json` outputs and `NO_NATIVE_NOT_RUN` as roughly 80 lines of untested-in-practice code. Only their pure helpers and source-text shape are checked. The headless gate therefore produces no installed-route observation at all, and the end-to-end ordering claims (assertions before the first write or binary) rest on `inspect.getsource` index comparisons, not on an execution.

**Fix:** Either register one headless test that runs `installed_consumer.py --no-native` and add it to `HEADLESS`, or drop the mode until a phase needs it. If it stays, note in the SUMMARY that the mode is unexercised.

## Info

### IN-01: `PASS_REGULAR_EXPRESSION` makes CTest ignore the exit code

**File:** `CMakeLists.txt:636-641`
**Issue:** CTest ignores the exit status of any test that has `PASS_REGULAR_EXPRESSION`. `appkit_audio_runner_self_test` therefore passes whenever the text "appkit audio runner self-test passed" appears, whatever the exit code. The runner prints that line last and returns 0 right after, so there is no known false pass. Any later edit that prints the line before a failing step would pass silently.
**Fix:** Drop `PASS_REGULAR_EXPRESSION` and rely on the exit code. If the text must be asserted, have the runner assert its own output.

### IN-02: The nested-ctest listing deadline cannot fire

**File:** `tests/qualification_evidence_contract.py:~205`; `CMakeLists.txt:128-130`
**Issue:** `qualification_evidence_contract` has `TIMEOUT 10`. It can collect up to three nested ctest listings, each with `deadline=10`, and the contract itself says its margin under host load is unobserved. CTest kills the test at 10 s before any 10 s collector deadline matters. Under `ctest -j4` on a loaded host the headless gate can fail closed with an opaque timeout. The unfiltered registry listing is also asserted at under 60000 bytes against the collector's 65536-byte cap, which leaves little headroom as tests are added.
**Fix:** Raise the test `TIMEOUT` to cover the listings, or give each listing a deadline of 3 s or less. Record the byte headroom the way the copy-cap test does.

### IN-03: Source-position tests are brittle

**File:** `tests/qualification_evidence_contract.py` (LaunchRefusals, NativeOptIn, NoNativeRoute, SanitizerEnvironmentAndStageCodes)
**Issue:** Many checks use `inspect.getsource(...).index(...)` ordering and `assertNotIn('+"_collection")', source)`. They catch a reorder, but a harmless refactor such as renaming a local variable or extracting a helper breaks them. A semantically wrong change can also keep the textual order. They do not replace behavior tests, and `scrub_sanitizer_environment(os.environ)` ordering is proven only textually, since `main()` is not run with a hostile environment.
**Fix:** Where practical, test `check.main` with the collector patched. Record the argv and `os.environ` seen at the first `collect` call, with `ASAN_OPTIONS` set beforehand.

---

_Reviewed: 2026-12-01_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
