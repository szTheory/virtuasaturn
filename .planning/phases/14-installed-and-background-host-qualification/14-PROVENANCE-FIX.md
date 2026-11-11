# Phase 14 provenance repair

The first canonical attempt correctly rejected the 70668-byte fixture builder
at `path_identity(builder, 65536)`. The separate historical capture-closure
failure remains recorded in [validation](14-VALIDATION.md).

Moved the cohesive bounded I/O, process and tool-identity helpers unchanged into
`scripts/sh2_admission.py`. The builder is now 61797 bytes; support is 9904 bytes.
One canonical module import shares `AdmissionError` across direct-script,
package and imported invocation, without a builder back-import or new dependency.
All 14 moved definitions retain identical ASTs. Fixture-specific validation and
admission controls remain in the builder.

Both source files are now measured in generated build evidence, checked exactly
by tracer provenance, listed in canonical source identities and declared as
dependencies of all six fixture recipes. Missing, stale and extra source
identities fail the intended provenance predicate, followed by valid recovery.
Existing binary/ELF identities, invocation errors and resource limits are
preserved. No installed copy inventory or copy caps changed.

Verification ran in the main checkout (`workflow.use_worktrees=false`):

- AppKit-OFF Debug configure and complete `build/graphics-headless` build passed.
  After inspecting `ctest -N`, the fixture-excluded selection below passed in
  7.78 seconds, including actual tracer/process and graphics negative controls.
- Complete `cmake --build build/background-preflight` passed, compile only.
- All six fixture binary/ELF digests, existing admission-control lists and limit
  fields matched the pre-edit observations. Tracer CTest additionally ran its
  seven existing admission controls. All six generated Make rules depend on
  the support module. Both source identities match exact byte lengths/digests.
- Package invocation built/admitted the tracer with unchanged product digests;
  direct invocation preserved the expected missing-tool exit 1 and message.
  Imported/run-path exception classes match. A 65537-byte provenance source
  still fails `file_limit`. Python parsing and whitespace checks passed.

```sh
ctest --test-dir build/graphics-headless --output-on-failure --fixture-exclude-any '.*' -R '^(direct_load_assembled|sh2_tracer_fixture_contract|headless_tracer_record|vdp2_frame_contract|smpc_contract|vdp1_diagnostic_baseline|vdp1_diagnostic_drawing|vdp1_diagnostic_contract|graphics_profile_contract|graphics_work_overflow|graphics_legacy_game|original_graphics_game|original_graphics_game_contract|installed_graphics_public|qualification_evidence_contract)$'
```

No native, installed fixture or canonical command ran during this repair.
Native/canonical acceptance remains pending the parent's renewed affected
source/invocation preflight and bounded qualification. All prior limits and
historical stops remain in force; no user action is needed for this repair.
