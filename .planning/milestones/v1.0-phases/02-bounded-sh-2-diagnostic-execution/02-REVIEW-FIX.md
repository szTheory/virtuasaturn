---
phase: 02-bounded-sh-2-diagnostic-execution
fixed_at: 2026-11-10T03:45:53Z
review_path: .planning/phases/02-bounded-sh-2-diagnostic-execution/02-REVIEW.md
iteration: 1
findings_in_scope: 5
fixed: 5
skipped: 0
status: all_fixed
---

# Phase 02: Code Review Fix Report

**Fixed at:** 2026-11-10T03:45:53Z  
**Source review:** `.planning/phases/02-bounded-sh-2-diagnostic-execution/02-REVIEW.md`  
**Iteration:** 1

**Summary:**
- Findings in scope: 5
- Fixed: 5
- Skipped: 0

## Fixed Issues

### CR-01: Failed JSON output can still return success

**Files modified:** `src/headless.c`, `tests/headless_record.py`  
**Commits:** `207217f`, `cd2589b`  
**Applied fix:** Record emission now flushes stdout and reports failure if a write or flush failed, so diagnostic execution returns nonzero when it cannot deliver its record. Added a POSIX closed-stdout negative control; it passed on this host.

### WR-01: Numeric range check can wrap before validation

**Files modified:** `src/headless.c`  
**Commit:** `72aaeeb`  
**Applied fix:** Compare `strtoull`'s value to the maximum while it is still `unsigned long long`, then narrow only after validation.

### WR-02: Host fixture tooling reads caller-selected files without a size bound

**Files modified:** `tests/headless_record.py`, `tests/fixtures/sh2-diagnostic/encode.py`  
**Commit:** `cd0f284`  
**Applied fix:** Bound encoder source and candidate reads to 64 KiB and 4 KiB, and harness source, manifest, generated image, and fixture reads before allocating more data. Added over-limit source, candidate, and fixture controls. Existing independently pinned fixture bytes, results, and digest remain unchanged; the manifest does not record an encoder digest.

### WR-03: CTest rejects a valid unspecified single-config build

**Files modified:** `CMakeLists.txt`  
**Commit:** `3d98145`  
**Applied fix:** CMake now records `unspecified` when the single-config generator has no build type, preserving a nonempty build identity.

### WR-04: Optimization disables the complete-record assertions

**Files modified:** `tests/headless_record.py`  
**Commit:** `1ae96bd`  
**Applied fix:** Replaced bare `assert` statements with explicit checks that raise `AssertionError`, including the final record guard. Added a `python -O` control that rejects a false semantic pass.

## Verification

All checks ran in the main checkout because `.planning/config.json` sets `workflow.use_worktrees` to `false`.

- `./scripts/check.sh`: build succeeded; all 7 CTests passed.
- `./scripts/check.sh --sanitize`: ASan/UBSan build succeeded; all 7 CTests passed.
- Fresh CMake configure without `CMAKE_BUILD_TYPE`, build, and CTest: all 7 tests passed; the harness accepted the `unspecified` build identity.
- `python3 -O tests/headless_record.py --runner build/native/virtuasaturn-headless`: passed, including the false-pass rejection control.
- Over-limit source, encoder candidate, and harness fixture controls rejected their inputs. The closed-stdout control returned nonzero as required.

---

_Fixed: 2026-11-10T03:45:53Z_  
_Fixer: the agent (gsd-code-fixer)_  
_Iteration: 1_
