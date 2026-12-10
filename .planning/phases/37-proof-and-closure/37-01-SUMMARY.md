---
phase: 37-proof-and-closure
plan: 01
subsystem: verification
tags: [mutant-ladder, indexed-sprites, priority, clipping, headless]
dependency-graph:
  requires: [phase-34, phase-35, phase-36]
  provides: [indexed-mutant-ladder, qual-03]
  affects: [qualification-record]
tech-stack:
  added: []
  patterns: [copy-tree-mutant-ladder, compile-failure-control, owning-tap-assertion]
key-files:
  created:
    - tests/indexed_mutant_contract.py
  modified:
    - CMakeLists.txt
    - scripts/check.py
    - tests/qualification_evidence_contract.py
decisions:
  - "Sixteen literal-replacement rows cover the eleven named rules; the three-site PRINA admission anchor is patched at all three occurrences."
  - "CTest TIMEOUT is 65 s = ceil(3 * 21.28 s / 5) * 5, from the measured sanitized run; the plain run is 11.35 s."
  - "A hardcoded PASS line is guarded by a mutant-count assertion so the required literal cannot drift from the row count."
metrics:
  duration: "~1h"
  completed: "2026-12-10"
  tasks: 2
  commits: 2
  plan_head_before: f6e8f4f
  plan_head_after: fd35850
actuals:
  tokens: 4767
  tasks: 2
  commits: 2
status: complete
---

# Phase 37 Plan 01: Indexed Mutant Ladder Summary

## One-liner

A permanent headless copy-tree mutant ladder falsifies all eleven named profile-8 indexed/priority/clipping rules through sixteen one-literal mutants, each requiring its owning TAP case to fail, with a compile-failure control and a deliberate 60 -> 61 headless count.

## What Changed

- **`tests/indexed_mutant_contract.py` (new):** Copies `tests/sprite_profile_contract.c`, the six library sources, their private headers and `include/` into a scratch tree under the confined build path, applies exactly one literal replacement per row, recompiles under `-Werror`, runs the contract, and requires a nonzero exit plus `not ok N - <owning case>`. A compile failure (`:compile_failed`) or child timeout (`:child_timeout`) raises a ladder failure and is never counted as a kill. The baseline copy must print `sprite_profile_contract: PASS` before any mutant runs.
- **`CMakeLists.txt`:** Registers `indexed_mutant_contract` beside `tile_mutant_contract` with `RESOURCE_LOCK vs_build_tree` and `TIMEOUT 65`; adds the harness to the `launch_guard_self_test` file list.
- **`scripts/check.py`:** Adds `indexed_mutant_contract` to both `REQUIRED` and `HEADLESS` and adds `tests/indexed_mutant_contract.py` to the identity list.
- **`tests/qualification_evidence_contract.py`:** Adds `indexed_mutant_contract` to `LOCK_GROUPS["vs_build_tree"]` and the real-set subset, and moves the deliberate headless count `len(HEADLESS),60` -> `61`.

## Tasks

| Task | Name | Commit |
| ---- | ---- | ------ |
| 1 | Copy-tree ladder end-to-end: one mutant plus the compile-failure control | `31bdd3d` |
| 2 | All named-rule mutants, registration, 60 -> 61 count, lock group and measured 3x timeout | `fd35850` |

## Named-Rule Coverage (11 rules -> 16 rows)

| Named rule | Mutant row(s) | Owning case |
| ---------- | ------------- | ----------- |
| CMDPMOD mode-0 admission | `cmdmod_mode_admission` | `indexed_cmdmod_fault` |
| CMDCOLR 0xF80F mask | `cmdcolr_mask` | `indexed_cmdcolr_fault` |
| 4bpp high-nibble order | `nibble_order` | `indexed_literal_pixel` |
| code-0 transparency / opaque black | `sprite_code0_opacity` | `indexed_transparency` |
| end code 0xF second occurrence | `end_code_literal`, `end_code_second` | `indexed_end_code` |
| ECD / SPD admission | `ecd_extraction`, `spd_admission` | `indexed_ecd`, `indexed_spd_fault` |
| raw-word surface / CRAM lookup | `cram_index_stride` | `indexed_literal_pixel` |
| priority comparator tie / zero-priority | `priority_zero`, `priority_tie` | `priority_helper_truth_table` |
| PRINA 0-7 admission / latch | `prina_admission`, `prina_latch` | `indexed_priority_reserved_prina_fault`, `indexed_priority_literals` |
| profile-8 clipping | `clip_x_bound` | `indexed_clip_oversurface` |
| tile bit-15 marker | `tile_marker_not_set`, `tile_marker_mask_removed` | `tile_marker_leak`, `indexed_priority_literals` |

## Verification Evidence

- Tracer harness (task 1): `python3 tests/indexed_mutant_contract.py --work-dir build/headless --compiler /usr/bin/cc` -> PASS with one mutant.
- Full ladder, plain: PASS baseline, 16 mutants and compile-failure control; measured **11.35 s**.
- Full ladder, sanitizer (`--sanitize`, `build/headless-sanitize`): PASS; measured **21.28 s**.
- CTest `TIMEOUT` = **65 s** = `ceil(3 * 21.28 / 5) * 5`, at least 3x the slowest measured run.
- Focused CTest: `ctest --test-dir build/headless -R '^indexed_mutant_contract$'` -> 1/1 passed in 12.74 s.
- `./scripts/check.sh --headless` -> **pass**, 61 tests all `run` (ctest stage 30.78 s); the non-canonical record is `build/headless/headless-evidence.json`.
- Acceptance greps: `CMakeLists.txt` (4), `scripts/check.py` (3 / 1 file entry), `len(HEADLESS),61` (1), qualification (2), `CMakeLists.txt` harness path (2), PASS literal (1); launch-guard scan passes.
- The registry listing stayed under the 73,728 B harness cap (the qualification contract passed in the headless gate).

## Deviations from Plan

None functional. One implementation detail: the required PASS line is a hardcoded literal guarded by `if len(MUTANTS) != 16: raise ContractFailure("mutant_count")`, rather than an f-string, so the exact acceptance-criteria text is present in the source and cannot silently drift.

## Residual Risk

- The ladder re-proves the contract's owning assertions against copied sources only; it does not exercise native/AppKit, Saturn hardware timing or retail boot, which remain outside headless observation.
- Mutant kills are asserted on the owning TAP case name; a future contract rename must update the row's owning field in lockstep.
- Profiles 1-7 behavior is untouched: the harness compiles only copied files under the build tree and never edits `src/`, `tests/` or `include/` in place. No product time, size or tick bound was raised; the only count movement is the deliberate headless 60 -> 61.

## Self-Check: PASSED
