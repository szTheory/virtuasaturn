---
phase: 36-original-guest-and-independent-oracle
verified: 2026-12-10T11:59:16Z
status: passed
score: 9/9 must-haves verified
covered_files:
  - .planning/phases/36-original-guest-and-independent-oracle/36-01-PLAN.md
  - .planning/phases/36-original-guest-and-independent-oracle/36-01-SUMMARY.md
  - .planning/phases/36-original-guest-and-independent-oracle/36-02-PLAN.md
  - .planning/phases/36-original-guest-and-independent-oracle/36-02-SUMMARY.md
  - CMakeLists.txt
  - docs/qualification.md
  - scripts/build_sh2_kernels.py
  - scripts/check.py
  - tests/fixtures/original-indexed-game/expected-vectors.json
  - tests/fixtures/original-indexed-game/expected.json
  - tests/fixtures/original-indexed-game/manifest.json
  - tests/fixtures/original-indexed-game/oracle.py
  - tests/fixtures/original-indexed-game/program.s
  - tests/indexed_oracle_self_check.py
  - tests/original_indexed_game_contract.c
  - tests/original_indexed_game_runner.py
  - tests/qualification_evidence_contract.py
covered_digest: "v4:sha256:1cbfdf95b2dbbd7797b8d64dd3cffdc85b05446e0262910e8dd0b9151e41779b"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: none
  previous_score: 0/0
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 36: Original guest and independent oracle Verification Report

**Phase Goal:** An original assembly guest reaches literal indexed and priority frames through the public C contract, and an independent Python oracle recomputes them with its own address arithmetic and a mutating self-check.
**Verified:** 2026-12-10T11:59:16Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
| --- | ----- | ------ | -------- |
| 1 | An original SH-2 assembly guest writes the pinned profile-8 indexed/priority scene and publishes two literal frames through the public C contract in chunks of at most 4096 ticks. | ✓ VERIFIED | `tests/fixtures/original-indexed-game/program.s` writes the tuple/CRAM/cell/PNT/sprite/erase constants and drives FBCR 1→2→3 twice. `tests/original_indexed_game_contract.c` loads via `vs_instance_load_direct`, advances with `CHUNK_TICKS=4096` (irregular partition cycles 1,17,211,997,4096), captures both frames. `ctest -R '^original_indexed_game_contract$'` passes (0.40 s). |
| 2 | The guest writes constants only and computes no expected pixel; every expected value lives in the C contract and fixture manifest with the rule that implies it. | ✓ VERIFIED | `program.s` contains only literal register/data stores and bounded counters — no colour or pixel arithmetic. `authored_pixel()` in the C contract, `literal_pixel()` in the runner, and `expected.json` `source_references` carry every literal with the 34-GATE rule. |
| 3 | Frame 0 pins sprite-above at PRINA=1 (x0 blue, x1 red, x2 blue, x3 blue) and frame 1 pins NBG0-above at PRINA=3 (x0 opaque black, x1 red, x2 blue, x3 green) at identical coordinates, exercising the indexed bank lookup and per-pixel comparator. | ✓ VERIFIED | Contract checks all 320 pixels of rows 0/1/100/223 for both frames against `authored_pixel`; frame0 row0 = 7c00,001f,7c00,7c00 and frame1 row0 = 0000,001f,7c00,03e0. x2 (transparent tile → sprite blue) and x0 (opaque black beats sprite) confirm the rules. `indexed_oracle_self_check` cross-check passes. |
| 4 | The guest is profile-8-gated and additive: profiles 1–7 behavior/digests are untouched, no product time/size/tick bound is raised, and the only count change is the deliberate 58→59→60 headless literals for the two new tests. | ✓ VERIFIED | `git diff cd034a9..HEAD -- src include` is empty. `scripts/check.py` diff adds only the two test names; `CANONICAL_DEADLINE=58`, `HEADLESS_DEADLINE=300` unchanged. Only new CTest `TIMEOUT 30` bounds were added (test bounds, not product bounds). Count is 60 in `HEADLESS`, `qualification_evidence_contract.py`, and the evidence file. |
| 5 | The fixture is original and rights-clean, carries a provenance manifest, and assembles reproducibly (two builds have identical ELF and raw-image digests). | ✓ VERIFIED | `manifest.json` records project-authored original source, toolchain provenance, recipe and memory contract; source is self-authored assembly with no SDK/firmware/retail/third-party assets. `build-evidence.json` shows `primary` == `repeat`: binary 1612 B, SHA-256 `3d820a65…`; ELF SHA-256 `65ac6116…`. (Legal clearance is explicitly disclaimed in the manifest — see residual risks.) |
| 6 | An independent Python oracle (stdlib only) recomputes the profile-8 indexed/priority frame with its own address arithmetic; it imports no emulator, runner or C helper and reads only files named on its command line. | ✓ VERIFIED | `oracle.py` imports only `argparse, hashlib, json, pathlib, sys`; implements `tile_pixel` (PNT `(cy*64+cx)*2`, cell `character*0x20 + dy*4 + (dx>>2)*2`, high-nibble dot, `palette*16+dot`), `sprite_pixel` (`cmdsrca*8 + sy*(w//2) + sx//2`, bank `*16+code`) and its own comparator. No project module import. |
| 7 | The oracle self-check mutates one PNT row word and one sprite source row word and requires the recomputed frame to disagree, so a stale or copied expectation fails. | ✓ VERIFIED | `check_mutation()` flips PNT cell 16 `0x0100→0x0101` (x1 `0x001F→0x0000`) and sprite source word 0 `0x1011→0x1111` (x1 `0x001F→0x7C00`), requiring `changed != baseline` for each. `python3 -I oracle.py --self-check` prints TAP `ok 1..6` and `# indexed oracle self-check: PASS` (exit 0). The registered test also flips one committed literal and requires `check_vectors_file` to report a difference. |
| 8 | The oracle's frame 0 and frame 1 are byte-identical to the frames the guest contract captures, and the two frames differ only at row 0 x=0 and x=3. | ✓ VERIFIED | `cross_check()` runs the contract CLI, then requires `oracle.frame_bytes(oracle.compute_frame(prina)) == capture[index]` for both priorities and checks the full-frame relation. `indexed_oracle_self_check` passes (0.64 s). Expected-vector digests `3469f5d9…`/`0e16da3b…` equal the contract's published digests. |
| 9 | The oracle is registered as a headless test; the count moves deliberately 59→60, no product bound is raised, and profiles 1–7 are untouched. | ✓ VERIFIED | `CMakeLists.txt` registers `indexed_oracle_self_check` with `TIMEOUT 30`; `scripts/check.py` adds it to `REQUIRED` and `HEADLESS`; `qualification_evidence_contract.py` asserts `len(HEADLESS)==60`; `docs/qualification.md` records `Headless count: 60`. Headless evidence has 60 tests and `src/` is unchanged. |

**Score:** 9/9 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `tests/fixtures/original-indexed-game/program.s` | Original profile-8 guest | ✓ VERIFIED | 174 lines; `_start` at 0x06004000; writes constants, drives FBCR twice, terminal masked SLEEP. Wired by the builder/CMake. |
| `tests/fixtures/original-indexed-game/manifest.json` | Provenance, toolchain, recipe, memory contract, measurements | ✓ VERIFIED | `fixture_name`, source/linker SHA-256, toolchain identity, recipe, tuple/scene, `observed_measurements` (401408/471816). |
| `tests/fixtures/original-indexed-game/expected.json` | Pinned tuple/layout/literal frames with rules | ✓ VERIFIED | `indexed_tuple`, CRAM/tile/sprite, `source_references`, two frames, measurements. |
| `tests/original_indexed_game_contract.c` | Public-API contract + authored literals | ✓ VERIFIED | Uses only `vs_instance_create/load_direct/advance/copy_video_frame/destroy`; `authored_pixel`, relation, bit-15, geometry, capture, one JSON line. |
| `tests/original_indexed_game_runner.py` | Bounded runner, admission, controls | ✓ VERIFIED | Independent `literal_pixel`, admission/source/fixture checks, regular+irregular, negative controls. |
| `tests/fixtures/original-indexed-game/oracle.py` | Independent oracle + mutating self-check | ✓ VERIFIED | 527 lines; stdlib-only; own arithmetic; `compute_frame`, `build_vectors`, `check_vectors_file`, `check_mutation`, TAP `self_check`. |
| `tests/fixtures/original-indexed-game/expected-vectors.json` | Pinned input, digests, literal rows, mutations | ✓ VERIFIED | Byte-for-byte reproducible: `--check-vectors` exits 0. Carries `mutation_control`. |
| `tests/indexed_oracle_self_check.py` | Bounded self-check runner + guest cross-check | ✓ VERIFIED | Lints oracle, bounded `python3 -I` child, fresh-module load, vectors, cross-check, mutation + stale-vector controls. |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `program.s` | `src/core.c` | Guest writes profile-8 VDP1/VDP2/CRAM registers over the public bus | ✓ WIRED | Contract run captures both frames; no fault. |
| `original_indexed_game_contract.c` | `include/virtuasaturn/core.h` | `load_direct`/`advance`/`copy_video_frame` are the only observation path | ✓ WIRED | grep shows exactly the public `vs_*` API. |
| `scripts/build_sh2_kernels.py` | `manifest.json` | Builder validates tuple/recipe/measurements and assembles twice | ✓ WIRED | `build-evidence.json` records primary==repeat and 7 negative controls. |
| `CMakeLists.txt` | `original_indexed_game_runner.py` | Registered CTest runs the runner against the fixture/contract | ✓ WIRED | CTest #57 passes. |
| `oracle.py` | `expected-vectors.json` | `check_vectors_file` regenerates and compares byte-for-byte | ✓ WIRED | `--check-vectors` exit 0. |
| `indexed_oracle_self_check.py` | `original_indexed_game_contract.c` | Contract CLI writes frame captures the oracle recomputes | ✓ WIRED | `cross_check()` byte-equal for both frames. |
| `indexed_oracle_self_check.py` | `oracle.py` | `check_oracle_source` lints then executes the checked tree in a fresh module | ✓ WIRED | CTest #58 passes. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `original_indexed_game_contract.c` | captured RGB555 frames | Guest register/VRAM/CRAM writes composed by `src/core.c` through the public API | Yes — 143360-byte frames with pinned literals | ✓ FLOWING |
| `oracle.py` | recomputed frame words | Pinned `INPUT` record decoded by the oracle's own PNT/cell/CRAM/sprite arithmetic | Yes — byte-identical to the guest captures | ✓ FLOWING |
| `original_indexed_game_runner.py` | literal expectations | Hand-authored `literal_pixel` from the 34-GATE rules | Yes — checked against captures | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Full headless gate | `./scripts/check.sh --headless` | pass; 60 tests; ctest 13.99 s | ✓ PASS |
| Both Phase 36 tests | `ctest --test-dir build/headless -R '^(original_indexed_game_contract|indexed_oracle_self_check)$'` | 2/2 passed (0.40 s, 0.64 s) | ✓ PASS |
| Oracle self-check (mutation disagreement) | `python3 -I tests/fixtures/original-indexed-game/oracle.py --self-check` | TAP `ok 1..6`; `# indexed oracle self-check: PASS`; exit 0 | ✓ PASS |
| Vectors byte-for-byte reproducible | `python3 -I …/oracle.py --check-vectors …/expected-vectors.json` | exit 0 | ✓ PASS |
| Full sanitizer gate | `./scripts/check.sh --headless --sanitize` | pass; 60 tests; ctest 30.75 s; both Phase 36 tests pass; `original_graphics_game_contract` 11.58 s, failed=false | ✓ PASS |

### Probe Execution

Not applicable — the phase declares no probes and `scripts/*/tests/probe-*.sh` is not part of this phase.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| QUAL-01 | 36-01 | Original assembly guest reaches literal indexed/priority frames through the public C contract in <=4096-tick chunks. | ✓ SATISFIED | `original_indexed_game_contract` passes; frames 0/1 literals match; regular/irregular partitions agree. |
| QUAL-02 | 36-02 | Independent Python oracle recomputes the frame with its own address arithmetic; its self-check mutates one row and requires disagreement. | ✓ SATISFIED | `indexed_oracle_self_check` passes; stdlib-only oracle; PNT and sprite-source mutations require disagreement; stale-vector control fails closed. |

No orphaned requirements: REQUIREMENTS.md maps only QUAL-01 and QUAL-02 to Phase 36, both claimed by the plans.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | No `TBD`/`FIXME`/`XXX`, placeholder, empty-return or hardcoded-empty stub found in any phase file. | — | None |

### Human Verification Required

None. Every behavior-dependent truth (guest advancement/frames, mutation disagreement, capture cross-check) is exercised by a passing behavioral test; no visual, real-time or external-service behavior is in scope for this software-model phase.

### Deviations

1. **Registry-listing harness cap 64 KiB → 72 KiB** (`tests/qualification_evidence_contract.py`). The new registration pushed the normalized `ctest` json-v1 listing past 65,536 bytes. This is a test-harness content cap under the 128 KiB collector stream cap, not a product time/size/tick bound. Authorized as a Rule 3 blocking auto-fix in the 36-01 summary.
2. **Count net 58 → 60 via 59.** Plan 36-01 moved the deliberate literal 58→59; plan 36-02 moved 59→60. The final diff from the pre-phase commit shows 58→60 (two new tests). Consistent with both summaries and `docs/qualification.md`.
3. **Mutation granularity.** The self-check mutates one word in the PNT row (`row0[16]`) and one word in the sprite source row (`source[0]`), matching the plan's "one PNT row word and one sprite source row word" wording. It targets the PNT row and the sprite source row and requires disagreement, satisfying the intent.
4. **Sanitizer retry.** The 36-02 summary records that the first `--headless --sanitize` run failed only in the pre-existing load-sensitive `original_graphics_game_contract` 10 s child (10.09 s) and that an authorized single retry passed all 60. This pass independently reproduced a passing sanitizer gate (30.75 s, 60 tests, `original_graphics_game_contract` 11.58 s, `failed=false`), consistent with a near-10 s load-sensitive child.
5. **Roadmap bookkeeping (informational).** The uncommitted `.planning/ROADMAP.md` working-tree change marks Phase 35 complete but leaves Phase 36 as `0/2 Planned` with unchecked plan boxes; the phase source and summaries are complete. This is orchestrator-owned metadata, not a goal failure.

### Residual Risks

- The oracle and the guest share the same authored scene literals; independence is at the address-arithmetic and helper level, not a second source of truth for the scene. A wrong scene literal would be reproduced by both.
- The oracle models the same software policy as the core (trigger-latched tile, live sprite CRAM decode). It is not Saturn hardware evidence.
- The pinned ticks (401408/471816) are software-model observations quantized by 4096-tick boundaries; the irregular partition may observe a different tick by chunk quantization.
- "Rights-clean" is a provenance statement, not legal clearance; the manifest explicitly disclaims legal clearance and public redistribution.
- The mutant ladder and final proof are Phase 37.

### Unobserved Boundary

Native/AppKit and installed routes, Saturn hardware timing and the physical CRAM read point, retail/firmware/disc boot, 8bpp sprites, per-sprite priority registers, command-list control, NBG1/rotation, sprite-vs-sprite priority, and user clipping remain unqualified by this phase.

### Gaps Summary

No gaps. All nine must-have truths are verified against the codebase and passing behavioral tests; no artifact is missing or a stub, every key link is wired, and no blocker anti-pattern was found.

---

_Verified: 2026-12-10T11:59:16Z_
_Verifier: Claude (gsd-verifier)_
