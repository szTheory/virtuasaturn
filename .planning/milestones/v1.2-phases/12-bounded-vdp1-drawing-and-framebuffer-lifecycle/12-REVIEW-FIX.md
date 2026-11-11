---
phase: 12
fixed_at: 2026-11-11T03:38:13Z
review_path: .planning/phases/12-bounded-vdp1-drawing-and-framebuffer-lifecycle/12-REVIEW.md
iteration: 1
findings_in_scope: 2
fixed: 2
skipped: 0
additional_integration_fixes: 1
status: all_fixed
---
# Phase 12: Code Review Fix Report

Both original warnings are fixed; focused independent re-review remains with the
parent. The original findings are retained in [12-REVIEW.md](12-REVIEW.md).

## Fixed issues

### WR-01: Overlap provenance

**Commit:** `f42dcc7`  
**Files:** `tests/fixtures/vdp1-diagnostic/expected-vectors.json`,
`tests/vdp1_diagnostic_contract.c`, `tests/vdp1_diagnostic_contract_runner.py`

The active sequence now names sources `05c00240`, then `05c00220`, at `(3,3)`.
A specific public observation reads guest-copied commands, their live source
words, and the corresponding framebuffer pixels before ownership changes. The
runner compares that record with the vector and requires its named assertion.
C correctness literals remain independent of JSON. Both metadata mutations and
real guest command source/position mutations are rejected.

### WR-02: Recorded measurements

**Commit:** `014cdbd`  
**Files:** `scripts/build_sh2_tracer.py`,
`tests/vdp1_diagnostic_contract_runner.py`, `CMakeLists.txt`

Fixture admission requires the approved dispatch count, device-unit count and
behavior text, including exact types. The runner reads the manifest with bounded
strict JSON handling and compares each partition's actual CPU/tick/device record
with its measurement claims. Controls reject missing/changed/wrong-type recorded
measurements and behavior, changed measurements in each individual partition,
duplicate keys, invalid encoding, malformed/oversized JSON and nonfinite numbers.
The admitted manifest, guest source, and binary identities remain unchanged.

### Additional integration defect: Headless graphics fault names

**Commit:** `e387844`  
**File:** `src/headless.c`

The full headless build exposed an incomplete fault-name switch after Phase 12
appended five graphics fault kinds. Parent authorized this additional narrow fix.
All five now have truthful names, restoring the strict-warning build. No core
behavior changed.

## Verification

Checks ran in the **main checkout**, `build/graphics-headless`, with
`VS_ENABLE_APPKIT=OFF`; worktrees are disabled by project configuration. Modified
sections were reread, Python parsed, JSON parsed, and `git diff --check` passed.
Both warning fixes passed the baseline/drawing/runner checks before their
individual commits. Fixture rebuild admission passed its retained negative
controls. After the headless integration fix, the full AppKit-off build and 19
selected fixture-free tests passed, including direct original-game, legacy
profile, graphics, VDP2, CPU, SMPC, media and persistence checks.

Reproduce the final selection with the following suffix on **both**
`ctest --test-dir build/graphics-headless -N` (inspect first) and
`ctest --test-dir build/graphics-headless --output-on-failure`:

```sh
--fixture-exclude-any '.*' -R '^(vdp1_diagnostic_(baseline|drawing|contract)|graphics_profile_contract|graphics_work_overflow|graphics_legacy_game|vdp2_frame_contract|profile_contract|output_capabilities|execution_contract|execution_overflow|shared_machine_contract|direct_load_contract|smpc_contract|direct_load_assembled|sh2_tracer_fixture_contract|headless_tracer_record|media_contract|persistence_contract)$'
```

## Execution-boundary mistake

An earlier broader CTest selection mistakenly included `original_game_contract`,
which is an installed-route validator. CTest automatically added
`installed_consumer`; it launched an out-of-scope installed/AppKit attempt and
failed `appkit_observation`. The run was interrupted when its output revealed
the inserted fixture. No retry occurred; no success, activation or focus is
claimed, and no closed allowance was renewed. Subsequent process inspection
found no attributable test/application process remaining. Parent preserved the
stop and recorded the prevention rule in `AGENTS.md` and `.planning/AUTONOMY.md`.

Local incident evidence remains in
`build/graphics-headless/Testing/Temporary/LastTest.log.tmp394d3`,
`build/graphics-headless/installed-consumer.json`, and
`build/graphics-headless/appkit-evidence.json` (run
`795757f178c643bdbbfbd7dc8ea20133`). These failed records are outside this fix
pass's qualification evidence. Future headless checks must omit installed
validators, exclude automatic fixtures, and inspect the exact dry-run first.

No skipped source fix. No owner action is needed; parent owns focused independent
re-review and phase verification. Composition/hardware/publication claims and
historical native/installed stops remain unchanged.
