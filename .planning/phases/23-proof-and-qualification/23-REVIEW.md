---
phase: 23-proof-and-qualification
reviewed: 2026-12-09T02:14:53Z
depth: standard
files_reviewed: 18
files_reviewed_list:
  - CMakeLists.txt
  - README.md
  - docs/api-contract.md
  - include/virtuasaturn/core.h
  - scripts/build_sh2_kernels.py
  - scripts/capture_cpu_baseline.py
  - scripts/check.py
  - src/core.c
  - src/sh2_run.c
  - tests/fixtures/profile6-exception/expected.json
  - tests/fixtures/profile6-exception/program.s
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/kernels/README.md
  - tests/profile6_contract.c
  - tests/profile6_runner_contract.py
  - tests/qualification_evidence_contract.py
  - tests/test_cpu_baseline_measurement.py
findings:
  critical: 0
  warning: 2
  info: 5
  total: 7
  necessity: 0
status: issues_found
---

# Phase 23: Code Review Report

**Reviewed:** 2026-12-09T02:14:53Z
**Depth:** standard
**Files Reviewed:** 18
**Status:** issues_found

## Summary

Reviewed the integrated Phase 23 path at the review base `4658d3f`: the new public
`vs_instance_get_cpu_state`, `src/sh2_run.c`, the profile-6 exception guest and its
expectations, the kernel/proof modes of `scripts/build_sh2_kernels.py`, the
final-source measurement additions in `scripts/capture_cpu_baseline.py`, the
relocated profile-6 consumer probe, and the headless/native gate wiring.

Static verification performed (no source modified):

- `tests/fixtures/profile6-exception/program.s` hashes to
  `60a9fd6f…700d91`, matching `expected.json.guest_source_sha256`.
- `tests/fixtures/cpu-baseline/qual01-baseline.json` and
  `.planning/phases/20-cpu-seam-and-oracles/20-QUAL01-RECHECK.json` hash to the
  pinned `QUAL01_BASELINE_SHA256` / `QUAL01_RECHECK_SHA256`.
- The committed first-failing-run record canonicalizes (with
  `outcome_pinned:false`) to `387d5415…dfbb`, matching
  `FIRST_FAILURE_RECORD_BODY_SHA256`.
- The selection sets are internally consistent: `HEADLESS` 43, `NATIVE` 7
  (Darwin), `REQUIRED` 50, disjoint union, and the headless tree registers 48
  unfiltered tests (43 headless + 5 non-Darwin native).
- A fresh native configure (`-DVS_ENABLE_APPKIT=ON
  -DVS_ENABLE_NATIVE_TESTS=ON`) was generated in `/tmp` to inspect registrations;
  it registers `profile6_runner_contract` and `profile6_guest_proof` with both
  switches `ON`.
- The baseline-measurement cache control was reproduced directly and shown to
  pass for the wrong reason (WR-02).

The headless route itself is coherent, and the profile-6 fixture/model
expectations (exception frame order, saved PC/SR, delay-slot illegality, VDP2
profile-6 tuple, relocated state probe) are consistent with the core and the
public runner. The defects found are gate/qualification-integrity issues rather
than guest-execution correctness issues.

No necessity findings were classified (`necessity: 0`); the
`necessity-review.md` rubric was read before classification.

## Warnings

### WR-01: Phase-23 profile-6 tests are registered and required in every tree but hard-require a headless cache

**File:** `CMakeLists.txt:696-708` (registration), `tests/profile6_runner_contract.py:21-24` (cache rule), `scripts/build_sh2_kernels.py:253-257,1096-1137` (runner-path rule), `scripts/check.py:35-36,135-140,299` (required set and native selection)
**Issue:** `profile6_runner_contract` and `profile6_guest_proof` are registered inside `if(TARGET virtuasaturn-sh2-run)` with no headless/native guard. The runner contract requires `VS_ENABLE_APPKIT:BOOL=OFF` and `VS_ENABLE_NATIVE_TESTS:BOOL=OFF` in the tree cache; the proof admits only `build/headless*/virtuasaturn-sh2-run` and also requires both switches `OFF`. Both names are added to `REQUIRED`, and native/sanitize mode runs `selected=REQUIRED` and requires every test to run and pass. A fresh `-DVS_ENABLE_APPKIT=ON -DVS_ENABLE_NATIVE_TESTS=ON` configure registers them (verified) with both switches `ON`, so the documented canonical `./scripts/check.sh --native` (and `--sanitize`) cannot pass: the runner contract fails at `cache_not_headless` and the proof fails at `profile6_proof_runner_path`. The same headless-only runner rule already affects `sh2_kernel_oracle` (`scripts/build_sh2_kernels.py:1036-1093`), so the native gate was already inconsistent before Phase 23. Phase 23 context says the native stop must not block headless closure, so this is reported as a gate-integrity warning, not a headless blocker.
**Fix:** Give the native/sanitize gate a required set that excludes headless-only tests (or gate the two registrations on the headless configuration and teach `check.py` not to require them in native mode). Do not add a test to `REQUIRED` that its own code refuses to run outside a headless cache.

### WR-02: Baseline cache-flag control passes for the wrong reason; the cache guard is untested

**File:** `tests/test_cpu_baseline_measurement.py:234-255` (test), `scripts/capture_cpu_baseline.py:90` (`def has_symlink_component(path, root=ROOT)`), `scripts/capture_cpu_baseline.py:1022-1038` (`validate_headless_tree`)
**Issue:** `has_symlink_component` binds `ROOT` as a default argument at definition time. The test patches `capture.ROOT`/`capture.BUILD` to a `tempfile.mkdtemp()` tree, but the default remains the real project root, so the temp tree is outside the boundary and `has_symlink_component(tree)` returns `True`. `validate_headless_tree` therefore raises `measurement_requires_current_headless_tree` before it ever reads the cache. Reproduced directly: a patched tree with `VS_ENABLE_APPKIT:BOOL=OFF` and `VS_ENABLE_NATIVE_TESTS:BOOL=OFF` is still rejected with that message. The test's `assertRaises(capture.Failure)` passes for both the `ON` and `OFF` cases for the wrong reason, so the `values[key] != ["OFF"]` logic (the actual guard against a native/AppKit-enabled measurement tree) is never exercised.
**Fix:** Pass the boundary explicitly (`has_symlink_component(tree, root=ROOT)`) so the module global is read at call time, and assert the exact code (`measurement_headless_flags_invalid`) for a cache-`ON` tree. Alternatively, build the test tree under the real project `build/` and patch only `BUILD`.

## Info

### IN-01: Proof report records a normalized argv that differs from the executed argv

**File:** `scripts/build_sh2_kernels.py:1724-1725,1746-1747` (report), `scripts/build_sh2_kernels.py:1376-1379` (execution)
**Issue:** `start_profile6_public_runner` executes `[runner, "--image", str(image), …]` with an absolute image path, but the published report records `["--image", assembly_relative, …]` / `["--image", c_relative, …]`. The run `identity` hashes bind the image and runner bytes, so the claim is verifiable, but the recorded `argv` is not byte-accurate for reproduction.
**Fix:** Record the actual argv used, or label the field as a normalized/replay form.

### IN-02: Final-source measurement controls are outside the CTest/check gate

**File:** `tests/test_cpu_baseline_measurement.py` (whole file), `scripts/capture_cpu_baseline.py:1-8` (docstring)
**Issue:** `assemble_measurement_record`, `validate_headless_tree`, `measurement_output_path`, `prepare_measurement_output_parent`, and `write_measurement_report` are exercised only by the standalone `python3 -B tests/test_cpu_baseline_measurement.py` control (run manually by the Phase 23 validation). The script docstring states it is never registered with the project gate. A regression in artifact confinement or stale-data refusal would therefore not fail `scripts/check.py`.
**Fix:** Keep the manual control as documented, or register a cheap pure-function CTest for the path/report helpers and record its run in the evidence.

### IN-03: Profile-6 contract test has a dead assignment and an after-the-fact capacity check

**File:** `tests/profile6_contract.c:80,218,268`
**Issue:** `slot = (vs_instance *)(void *)&info;` is immediately overwritten by `slot = NULL;` and is dead. `p6_op` writes `p6_guest[p6_gp++]` with no bound, while the `CHECK(p6_gp <= sizeof p6_guest)` happens only after the builder has finished; a future builder change could overflow before the check runs.
**Fix:** Remove the dead assignment and check capacity inside `p6_op` (or size the buffer with a static assertion).

### IN-04: Registry-size assertion has little headroom

**File:** `tests/qualification_evidence_contract.py:766-768`
**Issue:** `self.assertLessEqual(len(raw), 60000)` is a fixed bound. The measured headless registry JSON is 56,300 bytes and headless-sanitize is 57,566 bytes. Adding a few registrations would fail this gate for a size reason rather than a sanitizer-pattern reason.
**Fix:** Raise the bound, or derive it from the registration count (e.g., a per-test allowance).

### IN-05: `profile6-proof.json` is not bound into check evidence

**File:** `scripts/check.py:472-482` (artifact identities), `tests/qualification_evidence_contract.py` (no reference)
**Issue:** The proof report is published under `build/<mode>/profile6-proof/` with source/expectation/image/run identities, but `check-evidence.json` records only the CTest outcome for `profile6_guest_proof`, not the report digest. A post-run edit to the report is not detected by the evidence contract.
**Fix:** Add the proof-report digest to `report["artifacts"]`/identities when the test ran, mirroring the tracer/vdp2/original-game artifacts.

## Dispositions

Re-review of the working tree after the orchestrator's fixes. Verified by reading
the current files and by the orchestrator's observed runs:
`python3 -B tests/test_cpu_baseline_measurement.py` → 12/12 OK;
`./scripts/check.sh --headless` → pass, 43 tests; and
`build/headless/headless-evidence.json` carries
`artifacts.profile6_proof_report` with a fresh digest.

| Finding | Outcome | Verification / trigger |
|---|---|---|
| WR-01 native-gate inconsistency | **Accepted residual** | The profile-6 test rules are unchanged; a fresh `VS_ENABLE_APPKIT=ON`/`VS_ENABLE_NATIVE_TESTS=ON` configure still registers both tests with the switches `ON`. Trigger to revisit: native authority is granted, or the canonical `--native`/`--sanitize` route is re-validated. Not a headless blocker per Phase 23 context. |
| WR-02 cache-flag control passed for the wrong reason | **Fixed** | `scripts/capture_cpu_baseline.py:90-92` now resolves `ROOT` at call time; `tests/test_cpu_baseline_measurement.py:241-254` uses a realpath temp root and asserts the exact `measurement_headless_flags_invalid` code. The cache guard is now exercised. |
| IN-01 proof report argv not byte-accurate | **Fixed** | Both guest sections now publish `argv_normalized` (`scripts/build_sh2_kernels.py:1724,1746`); no consumer of the old `argv` key was found in tests, scripts, or docs. |
| IN-02 measurement controls outside the gate | **Accepted residual** | The standalone control remains outside CTest/`check.py` by design (script docstring). Trigger: any change to `scripts/capture_cpu_baseline.py` measurement/path helpers. |
| IN-03 dead assignment / after-the-fact bounds check | **Fixed** | `tests/profile6_contract.c:82` initializes `slot = NULL`; `CHECK_VOID` (line 13, with `<stdlib.h>`) bounds-checks `p6_op` before writing (line 221) and aborts on a builder overflow, which fails the test rather than passing. |
| IN-04 registry-size assertion headroom | **Accepted residual** | Bound remains 60000 (measured 56,300 headless / 57,566 headless-sanitize). Trigger: registry growth, or a new test registration that pushes the JSON listing near the bound. |
| IN-05 proof report not bound into check evidence | **Fixed** | `scripts/check.py:483-487` requires `profile6-proof/profile6-proof.json` in headless mode and records `artifacts.profile6_proof_report`; the orchestrator observed the digest in the headless evidence. |
| QUAL-01 observation image digest (post-freeze executor finding; outside the original review counts) | **Fixed** | Commit `cc87471` (file SHA-256 `9eea2de4…a0e4`) adds `info["image_sha256"] = sha256_file(image)` in `run_throughput` (`scripts/capture_cpu_baseline.py:468`). `expected_observation_fields` (line 594) and `check_measurement_observation` (line 609) already required the field, so the QUAL-01 path in `qual01_measurement` (line 1150) and `assemble_measurement_record`/`validate_measurement_report` now see the input digest for every guest. No other observation field, schema, bound or evidence identity changed; the driver's other JSON fields are untouched. |

Open warnings: **WR-01** (accepted residual). Fixed: WR-02, IN-01, IN-03, IN-05,
and post-freeze QUAL-01. Accepted residuals: WR-01, IN-02, IN-04.

The frontmatter counts remain the original review findings (0 critical, 2
warnings, 5 info, total 7). The post-freeze QUAL-01 fix was found and fixed by
the 23-05 executor outside this review's finding count.

---

_Reviewed: 2026-12-09T02:14:53Z_
_Re-reviewed: 2026-12-09T02:14:53Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
