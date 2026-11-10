---
phase: 02-bounded-sh-2-diagnostic-execution
reviewed: 2026-11-10T03:27:42Z
depth: deep
partial_scope: false
reviewed_commit: e1d98778cbb7293050f059af16462bf7b5d5f7be
files_reviewed: 8
files_reviewed_list:
  - src/headless.c
  - tests/headless_record.py
  - tests/fixtures/sh2-diagnostic/program.s
  - tests/fixtures/sh2-diagnostic/encode.py
  - tests/fixtures/sh2-diagnostic/manifest.json
  - CMakeLists.txt
  - README.md
  - tests/fixtures/sh2-diagnostic/README.md
findings:
  critical: 1
  warning: 4
  info: 0
  total: 5
status: issues_found
---

# Phase 2 Code Review — Combined Scoped Evidence

**Reviewed:** 2026-11-10T03:27:42Z  
**Depth:** deep within the assigned runner/fixture and integration scope  
**Files Reviewed:** 8  
**Status:** issues_found

## Summary

Reviewed the public headless runner, authored source/encoder/manifest, host record validator, and the now-written CMake and reproduction documentation against Plan 02-02 and its threat model. The fixture words and expected values are separately pinned in the test harness, manifest, and manual listing; I found no encoder/decoder code sharing or false semantic oracle in the current fixture. The runner bounds its image reads and dispatch work. One output-delivery failure can still return success, and four robustness defects affect input limits, numeric parsing, record validation, or default CMake configurations.

This is static review only. I did not build or run tests; the parent reports the canonical native check passed, which I have not independently verified. The runner/fixture changes are from `1501ca7c02c325292077386b50bac4ea60d8a73d`; CMake, README, fixture README, and the harness validation addition are committed at `e1d98778cbb7293050f059af16462bf7b5d5f7be`. This remains a partial report until the rest of the phase review and fresh verification are complete.

## Critical Issues

### CR-01: BLOCKER — failed JSON output can still return success

**File:** `src/headless.c:366-416,539-554`  
**Classification:** BLOCKER  
**Issue:** Every JSON write in `print_record` ignores the `fputs`/`printf`/`putchar` result, and `diagnostic_main` sets a zero exit code solely from guest semantics and waiting. If stdout is redirected to a failing destination such as a full filesystem, the record can be truncated while the process exits successfully. This runner is the evidence-producing command, so its success status can claim completion without delivering the required record.
**Fix:** Have record emission report write failures, explicitly `fflush(stdout)` before selecting the final exit code, and return nonzero if a write or flush fails.

## Warnings

### WR-01: WARNING — numeric range check can wrap before validation

**File:** `src/headless.c:177-182`  
**Classification:** WARNING  
**Issue:** The parser narrows `strtoull`'s `unsigned long long` result to `uint64_t` before checking `maximum`. C permits `unsigned long long` to be wider than 64 bits even when `uint64_t` exists. On such a target, an input like `18446744073709551616` narrows to zero and is accepted as a valid zero budget instead of being rejected as out of range.
**Fix:** Compare `value` against `(unsigned long long)maximum` before converting to `uint64_t` (or reject values above `UINT64_MAX` first).

### WR-02: WARNING — host fixture tooling reads caller-selected files without a size bound

**File:** `tests/headless_record.py:116-119`; `tests/fixtures/sh2-diagnostic/encode.py:54-59,87-90`  
**Classification:** WARNING  
**Issue:** The harness reads an explicitly supplied `--fixture` completely into memory before checking its 38-byte expected length. The encoder likewise reads the complete `--source` before enforcing its 4096-byte encoded-image limit, and `--check` reads its candidate output completely. Large files can exhaust memory despite the image-size limit; the limit currently applies only after the unbounded reads/parsing.
**Fix:** Apply explicit source/candidate byte limits before allocation or use bounded streaming reads. Add over-limit controls for the CLI paths.

### WR-03: WARNING — CTest rejects a valid unspecified single-config build

**File:** `CMakeLists.txt:33-37`; `tests/headless_record.py:67-72`  
**Classification:** WARNING  
**Issue:** For a single-configuration CMake generator with no `CMAKE_BUILD_TYPE`, `$<CONFIG>` expands to an empty string. The C runner records that empty configuration, but the harness now requires every build field except `c_standard` to be nonempty. A plain `cmake -S . -B build` followed by build and CTest therefore fails even though CMake permits that configuration. The canonical script sets `Debug`, so it does not exercise this valid configuration.
**Fix:** Encode an explicit `unspecified` configuration when `$<CONFIG>` is empty, or let the validator accept an empty configuration as the CMake no-build-type case.

### WR-04: WARNING — optimization disables the complete-record assertions

**File:** `tests/headless_record.py:61-96`  
**Classification:** WARNING  
**Issue:** `validate_raw_record` uses bare Python `assert` statements for schema, identity, semantics, timing, and output checks. Python removes these statements under `-O` or `PYTHONOPTIMIZE`, so the test can accept a structurally wrong or semantically false successful record in those environments. CMake inherits the caller's environment, so this can affect the canonical CTest run as well.
**Fix:** Replace bare assertions with `unittest.TestCase` assertions or explicit checks that raise `AssertionError` regardless of optimization mode. Add an optimized-interpreter control if the harness supports that environment.

## Revision Identity

Reviewed `HEAD` was `e1d98778cbb7293050f059af16462bf7b5d5f7be`; the runner/fixture slice first landed in `1501ca7c02c325292077386b50bac4ea60d8a73d`. All reviewed files were clean at the final fingerprint check. SHA-256 fingerprints:

| File | SHA-256 |
|---|---|
| `src/headless.c` | `d0c61bd4d552f547d8866fedd6cfd1eb6f4601b1be9c8c1931ccf5eb64b289bd` |
| `tests/headless_record.py` | `b78c075d667cc395c0ec994f5c0b4a332c762e29d204f41f2dd84e2b57bd1cde` |
| `tests/fixtures/sh2-diagnostic/program.s` | `758e7648c50a42bdbe3d682834e026017cd5a0ac11ce05e2a27b050e83f76163` |
| `tests/fixtures/sh2-diagnostic/encode.py` | `960342d3b4b10f3ff19a2859db9120e50ce2b4962ff03f08bf1b4f8a01d79832` |
| `tests/fixtures/sh2-diagnostic/manifest.json` | `cf164d370b9c619142ffd4b86415d9853c43531ec4004b4e17829fc6da76be16` |
| `CMakeLists.txt` | `450e3d5a8702823243c427b9fa561345aa5180d5965264499f4ecc53a1753760` |
| `README.md` | `c644c3e1ff40b8ef3ecc3bf753278777a4d86dadb4931cacae689880ae99ba28` |
| `tests/fixtures/sh2-diagnostic/README.md` | `19fb5d39082dba766d528894698641d5509daf96f0eda0d0a408a20a9f9957c2` |

The unchanged public header and core implementation retain the fingerprints recorded in [the core review](02-CORE-REVIEW.md).

---

_Reviewed: 2026-11-10T03:27:42Z_  
_Reviewer: gsd-code-reviewer (partial runner/fixture review)_  
_Depth: deep within assigned scope_

## Combined review disposition

The unchanged core/header and contract tests were independently reviewed in `02-CORE-REVIEW.md`; recorded identities are reused. Its odd-PC-guard observation is retained as a defensive invariant check: no erroneous behavior, missing requirement, new test or guest-control-flow feature follows. The five runner/tooling findings remain open and require fixes before phase verification. Final fresh combined build and bounded changed-file re-review remain pending.
