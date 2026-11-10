---
phase: 02-bounded-sh-2-diagnostic-execution
reviewed: 2026-11-10T03:50:27Z
depth: deep
partial_scope: true
reviewed_commit: b905f3843515936c141550da947f9949505192f6
files_reviewed: 12
files_reviewed_list:
  - include/virtuasaturn/core.h
  - src/core.c
  - tests/execution_contract.c
  - tests/execution_overflow.c
  - src/headless.c
  - tests/headless_record.py
  - tests/fixtures/sh2-diagnostic/program.s
  - tests/fixtures/sh2-diagnostic/encode.py
  - tests/fixtures/sh2-diagnostic/manifest.json
  - CMakeLists.txt
  - README.md
  - tests/fixtures/sh2-diagnostic/README.md
findings:
  critical: 0
  warning: 0
  info: 0
  total: 0
  necessity: 0
status: clean
---

# Phase 2 Code Review — Combined Re-review

**Reviewed:** 2026-11-10T03:50:27Z  
**Depth:** deep within the reviewed core and runner scope  
**Files Reviewed:** 12  
**Status:** clean for this scope

## Summary

The five runner/tooling findings from the prior review were independently checked against the named fix commits and current source. All five are addressed; no unresolved findings remain in this combined review scope. The public header and core implementation match their previously recorded fingerprints. The prior odd-PC guard observation is explicitly closed as a defensive invariant check with no demonstrated correctness defect; no synthetic unreachable-state test is needed.

This report re-reviews the authorized core and runner slices and their listed integration files. It does not claim that unlisted phase artifacts were independently reviewed. The canonical native, sanitizer, unspecified-build-type, optimized-Python, and negative-control results are recorded in `02-REVIEW-FIX.md`; I did not rerun builds or tests in this bounded re-review.

## Narrative Findings (AI reviewer)

No unresolved findings in the reviewed scope.

## Historical Findings and Dispositions

These identifiers preserve the original review history; the entries below are closed after current-source inspection.

| Prior finding | Fix and current evidence | Disposition |
|---|---|---|
| Runner `CR-01` — stdout failure could return success | `207217f` makes `print_record` return the result of `fflush`/`ferror` checks and makes `diagnostic_main` return failure when record delivery fails. `cd2589b` adds the closed-stdout negative control. | Fixed; verified in `src/headless.c:416,540-558` and the test at `tests/headless_record.py:304-323`. |
| Runner `WR-01` — numeric range check narrowed before validation | `72aaeeb` compares `strtoull`'s value to the maximum before conversion. | Fixed; verified in `src/headless.c:177-182`. |
| Runner `WR-02` — host fixture reads lacked bounds | `cd0f284` bounds source, manifest, candidate, generated-image, and fixture reads and adds over-limit controls. | Fixed; verified in `tests/headless_record.py:52-57,138-140,178-179,222-248` and `tests/fixtures/sh2-diagnostic/encode.py:55-60,91-99`. |
| Runner `WR-03` — empty CMake build configuration failed validation | `3d98145` records `unspecified` when `$<CONFIG>` is empty. | Fixed; verified in `CMakeLists.txt:33-37`. |
| Runner `WR-04` — optimized Python disabled record assertions | `1ae96bd` replaces bare asserts with explicit `require` checks and adds a `python -O` false-pass control. | Fixed; verified in `tests/headless_record.py:74-123,325-347`. |

The earlier core report's `WR-01` noted that the odd-PC check is unreachable through current public PC mutations. On combined disposition, this is retained as a defensive invariant guard, not a correctness or security defect. It is not counted as a finding, and no test should bypass the public boundary to manufacture that state.

## Verification Evidence

Per `02-REVIEW-FIX.md`, the fix workflow reports passing native and ASan/UBSan canonical checks, a fresh no-build-type configure/build/CTest run, an optimized Python validator run, and negative controls for output failure and over-limit inputs. This re-review inspected the implementation and controls but did not independently execute those commands.

## Revision Fingerprints

The reviewed head is `b905f3843515936c141550da947f9949505192f6`. The header/core SHA-256 values are unchanged from `02-CORE-REVIEW.md`; current fingerprints for the combined reviewed files are:

| File | SHA-256 |
|---|---|
| `include/virtuasaturn/core.h` | `2a48a9228e01021509dcc9f5d5d22d0e4ca74ad89978d366fa3e1aa51f1c59e8` |
| `src/core.c` | `0e4e545cb34a130b83892abd9abaacb06d554d4903ff55651f3bb9f24b813e73` |
| `tests/execution_contract.c` | `3634f4b38758b51d1110603c959e5f3997bef8515c1fd9e7fb507c42ac1682b7` |
| `tests/execution_overflow.c` | `c07c725122dd2f32a25d4a0d39c340a3cb8480ce82dcb14531c59b9dae48e37e` |
| `src/headless.c` | `0e89c6450057eff90f4eba742b8ab77bb9a980cee1ec81c41f15164e45164f41` |
| `tests/headless_record.py` | `4745729794a99b547bc9528b754dac378c41f8a4328ca12e044f0a0451dc746f` |
| `tests/fixtures/sh2-diagnostic/program.s` | `758e7648c50a42bdbe3d682834e026017cd5a0ac11ce05e2a27b050e83f76163` |
| `tests/fixtures/sh2-diagnostic/encode.py` | `0db3b5c0d8d089d2c8815485a332bc4a1e8a86596fd0e5eb23aff6ccecd35c9f` |
| `tests/fixtures/sh2-diagnostic/manifest.json` | `cf164d370b9c619142ffd4b86415d9853c43531ec4004b4e17829fc6da76be16` |
| `CMakeLists.txt` | `bc2ea19bf6c6e1a7271ac4b6405baff4148d9a419ea750f0d2c0eeb1f2724c40` |
| `README.md` | `c644c3e1ff40b8ef3ecc3bf753278777a4d86dadb4931cacae689880ae99ba28` |
| `tests/fixtures/sh2-diagnostic/README.md` | `19fb5d39082dba766d528894698641d5509daf96f0eda0d0a408a20a9f9957c2` |

---

_Reviewed: 2026-11-10T03:50:27Z_  
_Reviewer: gsd-code-reviewer (bounded combined re-review)_  
_Depth: deep within reviewed scope_
