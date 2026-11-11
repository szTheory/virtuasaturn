---
phase: 11-graphics-profile-and-diagnostic-seam
fixed_at: 2026-11-11T02:31:20Z
review_path: .planning/phases/11-graphics-profile-and-diagnostic-seam/11-REVIEW.md
iteration: 1
findings_in_scope: 2
fixed: 2
skipped: 0
status: all_fixed
---

# Phase 11 Code Review Fix Report

Both warnings fixed in automatic pass 1 of at most 3. Original findings remain in
[11-REVIEW.md](11-REVIEW.md); independent re-review remains pending.

## Fixed Issues

### WR-01: Malformed nested manifest objects

**Files modified:** `scripts/build_sh2_tracer.py`
**Commit:** `c3bd464`
**Status:** fixed
**Applied fix:** Require objects before accessing source identity, toolchain
provenance, signature trust and execution contract. Malformed values raise
`AdmissionError` naming the field. Controls cover null, array, string, integer
and boolean values for each of these four paths. Before the fix the new control
reproduced `AttributeError`; afterward all controls and valid repeated-build
admission passed.

### WR-02: Duplicate manifest/vector JSON keys

**Files modified:** `scripts/build_sh2_tracer.py`, `tests/vdp1_diagnostic_contract_runner.py`
**Commit:** `99c791b`
**Status:** fixed
**Applied fix:** Use duplicate-rejecting `object_pairs_hook` parsing in both
readers, retaining existing size bounds and controlled error types. Controls
exercise root and nested keys with contradictory and identical duplicate values.
Each control confirms that default last-value-wins parsing would reproduce the
valid record, then requires rejection by the actual reader. Vector controls read
temporary JSON files. No fixture or core changes and no new dependencies.

## Verification

All checks ran in the **main checkout**, using `build/graphics-headless` with
`VS_ENABLE_APPKIT=OFF`; `workflow.use_worktrees=false` was honored. No AppKit,
native qualification, canonical scripts or closed historical budgets were used.

- Re-read both edited sections; Python AST parsing and `git diff --check` passed.
- `python3 scripts/build_sh2_tracer.py --fixture vdp1-diagnostic --output-dir build/graphics-headless/fixtures/vdp1-diagnostic --verify --self-test`
  passed: 15 named admission/tool controls, including the new shape and duplicate
  families. Raw/ELF identities matched the unchanged fixture and repeated build.
- The diagnostic Python runner passed against the real headless public consumer,
  including correct baseline, wrong marker, malformed input and duplicate controls.
- `cmake --build build/graphics-headless --parallel 2` passed; all five GNU-built
  fixtures remained admitted.
- The selected CTest route passed all 16 tests in 4.61 seconds:

```sh
ctest --test-dir build/graphics-headless --output-on-failure -R '^(graphics_profile_contract|graphics_work_overflow|vdp1_diagnostic_baseline|vdp1_diagnostic_contract|profile_contract|output_capabilities|execution_contract|execution_overflow|shared_machine_contract|direct_load_contract|graphics_legacy_game|smpc_contract|vdp2_frame_contract|direct_load_assembled|sh2_tracer_fixture_contract|headless_tracer_record)$'
```

No finding skipped. These checks establish bounded fixture/parser behavior and
preserved local headless paths; drawing/composition remain pending their planned
phases. The parent owns independent re-review and phase verification. This report
and the disposition update are left uncommitted for the orchestrator.
