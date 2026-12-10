# Phase 32: Review disposition

**Dispositioned:** 2026-12-10
**Source review:** `32-REVIEW.md`
**Scope:** every Critical and Warning finding; Info findings only where cheap,
safe and non-widening.

## Critical and Warning findings

| Finding | Outcome | Commit(s) | Note |
|---|---|---|---|
| CR-01 | Fixed | `a3abacd` | Narrow generated-symbol filter (`l___unnamed_*`, `ltmpN`, `___asan_*`, `_.str*`, ...) plus a self-test; lint passes on both the plain and sanitizer archives. |
| WR-01 | Fixed | `7767a74`, `48555cc` | `record_fault` takes an explicit `pc_valid`; device faults pass 0 and CPU faults keep 1. Device-fault contract case added. |
| WR-02 | Fixed | `984288f` | Getter local zero-initialized; contract test asserts the empty copy and unused tail are zero. |
| WR-03 | Fixed | `9677f7b` | `C`, `G`/`g`, `V`/`v` treated as writable. `S`/`s` are writable only under GNU nm semantics: Mach-O uses them for the read-only `__const` section, so including them on Darwin would false-positive on `static const` arrays. |
| WR-04 | Fixed | `9294d34` | Scans the five `src/*.h` headers and `include/virtuasaturn/core.h`; adds `random(`, `arc4random(`, `getentropy(`, `localtime(`, `mktime(`, `strftime(`. |
| WR-05 | Fixed | `0ba17cb` | Declaration row and a Typed fault history section (capacity, order, oldest-overwrite, validity, tail zeroing, refusal preservation). |
| WR-06 | Fixed | `a63642d` | Git identity resolved with `git -C ROOT`; `source_dirty` and `source_status_sha256` recorded for tracked changes. |
| WR-07 | Fixed | `bec6758` | Both validators require `fault_history`; removed/malformed mutation controls added; tracer guest-fault history asserted. |

## Info findings

| Finding | Outcome | Note |
|---|---|---|
| IN-01 | Not fixed | Restoring a filtered-listing assertion risks the 64 KiB collector cap that the phase's own auto-fix removed; the gate still validates the real filtered selection. |
| IN-02 | Addressed by docs | `0ba17cb` documents `EXCEPTION` and `INTERRUPT` as reserved stages the model does not yet produce. |
| IN-03 | Not fixed | The contract test invokes both self-tests without `-O`; converting bare asserts is test-strength cleanup outside the Critical/Warning scope. |
| IN-04 | Addressed by docs | `c118d48` states the digest comparison is determinism-only with no independent expected digest. |
| IN-05 | Addressed by docs | `c118d48` narrows the recipe comment to the three derived build steps; inspection objdump argv stays fixed. |
| IN-06 | Not fixed | Latent native-tree headroom; scoping the bound would change a test bound and native behavior is unobserved. |
| IN-07 | Addressed by docs | `c118d48` states the "interrupt" case covers a short `DATA_RANGE` fault path, not interrupt acceptance or sleep. |

## Verification evidence

- `./scripts/check.sh --headless` -> `pass`, 56 tests; final record `build/headless/headless-evidence.json` names `commit_sha` `0d8fd57`, `source_dirty` false.
- Focused sanitizer selection on `build/headless-sanitize`, inspected with `ctest -N` first: `core_determinism_lint`, `fault_history_contract`, `headless_diagnostic_record`, `headless_tracer_record`, `process_brakes_contract`, `scu_raster_contract`, `graphics_profile_contract` -> 7/7 pass.
- Focused headless regression: `graphics_profile_contract`, `execution_overflow`, `tile_plane_contract`, `profile_contract`, `profile6_contract`, `headless_tracer_record`, `headless_diagnostic_record` -> 7/7 pass; `scu_raster_contract` and `determinism_replay` pass.
- No `--native` run; no product bound raised; profiles 1-7 behavior unchanged.
