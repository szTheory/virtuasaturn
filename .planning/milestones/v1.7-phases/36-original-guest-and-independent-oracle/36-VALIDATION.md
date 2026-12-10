---
phase: 36-original-guest-and-independent-oracle
validated: 2026-12-10
status: validated
score: 5/5 requirements and success criteria covered
requirements: [QUAL-01, QUAL-02]
criteria:
  - "SC1 original assembly guest reaches literal indexed/priority frames through the public C contract in <=4096-tick chunks"
  - "SC2 independent Python oracle recomputes the frame with its own address arithmetic"
  - "SC3 oracle self-check mutates one row and requires disagreement; a stale or copied expectation fails"
behavior_unverified: 0
tests_added:
  - tests/fixtures/original-indexed-game/oracle.py: check_tile_palette (new TAP self-check point 5)
---

# Phase 36: Validation Audit

**Phase goal:** An original assembly guest reaches literal indexed and priority
frames through the public C contract, and an independent Python oracle recomputes
them with its own address arithmetic and a mutating self-check.

**Method:** Each requirement and ROADMAP success criterion was mapped to its
observing test, then tested adversarially: a real behavioral mutation was applied
to a copy (guest source, contract copy, oracle copy, committed vectors, or a fake
contract child) and the observing test was required to fail. Baseline first:
`ctest -R '^(original_indexed_game_contract|indexed_oracle_self_check)$'` was
2/2 green (0.39 s, 0.75 s) before any mutation.

**Scope respected:** headless only, no native/AppKit, no product bound raised, no
`src/` or `include/` change (`git diff cd034a9..HEAD -- src include` is empty),
and profiles 1-7 are untouched. The only source-tree edit made by this audit is a
test-only self-check point in `tests/fixtures/original-indexed-game/oracle.py`.

## Requirement-to-evidence

| Requirement / criterion | Classification | Observing test / evidence |
|---|---|---|
| **QUAL-01** original assembly guest reaches literal indexed/priority frames through the public C contract in <=4096-tick chunks | **COVERED** | `original_indexed_game_contract` (CTest #57) loads `tests/fixtures/original-indexed-game/program.s` via `vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED)` / `vs_instance_load_direct`, advances with `CHUNK_TICKS=4096` (irregular cycle 1,17,211,997,4096), checks both literal frames, geometry, frame_id, bit-15, the two-frame relation, and captures both 143360-byte frames. `tests/original_indexed_game_runner.py` independently recomputes the literal rows, pins the exact regular ticks (401408/471816), requires irregular-frame equality, and runs admission and process controls. |
| **QUAL-02** independent Python oracle recomputes the frame with its own address arithmetic; its self-check mutates one row and requires disagreement | **COVERED** | `indexed_oracle_self_check` (CTest #58) lints the oracle, runs its bounded `--self-check`, verifies `expected-vectors.json` byte-for-byte, cross-checks the oracle's full 143360-byte frames against the guest captures, repeats both row mutations, and adds a stale-vector control. `tests/fixtures/original-indexed-game/oracle.py` imports only `argparse, hashlib, json, pathlib, sys` and implements its own PNT/cell/CRAM/sprite/comparator arithmetic. |
| **SC1** guest reaches literal frames through the public C contract in <=4096-tick chunks | **COVERED** | Same as QUAL-01. `tests/original_indexed_game_contract.c` includes only `virtuasaturn/core.h`; the 4096 cap is also enforced by the product API (`VS_DIRECT_LOAD_TICKS_PER_CALL=4096` returns `VS_LIMIT_EXCEEDED` above it). |
| **SC2** oracle recomputes the frame with its own address arithmetic | **COVERED** | `indexed_oracle_self_check` cross-check: `oracle.frame_bytes(oracle.compute_frame(prina)) == captures[index]` for both frames. Independence is enforced by `check_oracle_source` (import allow-list, path/attribute/literal rules). |
| **SC3** self-check mutates one row and requires disagreement; a stale/copied expectation fails | **COVERED** | `oracle.py check_mutation` flips PNT `row0[16]` and sprite `source[0]` and requires disagreement at x=1; `check_comparator` reaches the tie and both zero-priority branches; `check_vectors_file` requires byte-for-byte regeneration; `indexed_oracle_self_check.mutation_controls` repeats the row mutations and flips one committed literal. |

**Coverage score: 5/5 COVERED, 0 PARTIAL, 0 MISSING.**

## Adversarial mutation matrix

Each row mutates a property, then runs the observing test. "Caught" means the
observing test exited non-zero or reported the owning failure. No mutation was
applied to the real `src/` or `include/`.

### Guest literal frames (QUAL-01 / SC1)

Guest mutants were assembled with the pinned local toolchain from a copy of
`program.s`; the real contract binary was run against each image.

| Property violated | Mutation | Observed |
|---|---|---|
| indexed bank lookup | CRAM[17] blue `0x7c00` -> green `0x03e0` | contract fails `literal_rows` at x=0 y=0 (actual 03e0, expected 7c00) |
| opaque black distinguishable | CRAM[1] `0x0000` -> red `0x001f` | contract fails `literal_rows_next` at x=0 y=0 (actual 001f, expected 0000) |
| NBG0-above frame | second-frame PRINA `3` -> `1` | contract fails `literal_rows_next` at x=0 y=0 (actual 7c00, expected 0000) |
| sprite source decode | source word `0x1011` -> `0x1111` | contract fails `literal_rows` at x=1 y=0 (actual 7c00, expected 001f) |

### <=4096-tick chunks and partition invariance (QUAL-01 / SC1)

| Property violated | Mutation | Observed |
|---|---|---|
| chunk size <=4096 | contract copy with `CHUNK_TICKS` 4097, 4100, 5000, 6000, 8192 | each contract returns `{"status":"fail","detail":"frames_unavailable"}`; the API returns `VS_LIMIT_EXCEEDED` above 4096 |
| partition invariance | fake contract child emits the real frames for `regular` and flips one pixel in row 2 (a non-literal row) for `irregular` | `original_indexed_game_runner.py` fails `partition_invariance`; all literal rows and digests still pass, so only the equality predicate can catch it |
| measured ticks exact | real contract run | runner pins `first_frame_tick=401408`, `second_frame_tick=471816`; a changed measurement is a typed failure |

### Oracle independence (QUAL-02 / SC2)

| Property violated | Mutation to oracle copy | Observed |
|---|---|---|
| stdlib-only | `import subprocess` | registered test fails `oracle_forbidden_import:subprocess` |
| no project helper | `import original_indexed_game_runner` | registered test fails `oracle_forbidden_import:original_indexed_game_runner` |
| no core-source read | `pathlib.Path('src/core.c').open('rb')` | registered test fails `oracle_path_literal` |
| no parent escape | `pathlib.Path(__file__).resolve().parent.parent` | registered test fails `oracle_forbidden_attribute:parent` |

### Mutating self-check (QUAL-02 / SC3)

| Property violated | Mutation to oracle copy | `--self-check` observed |
|---|---|---|
| PNT row mutation is load-bearing | mutated word set back to `0x0100` | `not ok 6 - mutation` |
| sprite source row mutation is load-bearing | mutated word set back to `0x1011` | `not ok 6 - mutation` |
| priority tie goes to the sprite | `prisa >= prina` -> `>` | `not ok 4 - comparator` (`comparator_tie_sprite_wins`) |
| PRISA=0 is transparent | `prisa != 0` guard removed | `not ok 4 - comparator` (`comparator_prisa_zero_transparent`) |
| PRINA=0 is transparent | `prina != 0` guard removed | `not ok 4 - comparator` (`comparator_prina_zero_transparent`) |
| tile `palette*16+dot` | `palette * 16 + dot` -> `palette * 17 + dot` | `not ok 5 - tile_palette` (after the test added by this audit; previously escaped) |
| sprite `bank*16+code` | `palette * 16 + code` -> `palette * 17 + code` | `not ok 1 - literals` |
| 4bpp nibble order (sprite) | even/odd nibble selection swapped | `not ok 1 - literals` |
| 4bpp nibble order (tile) | high-nibble-left -> low-nibble-left | `not ok 1 - literals` |
| comparator ownership | sprite/tile win condition inverted | `not ok 1 - literals` |
| wrong hand-authored literal | `frame0[0][1]` expected `0x001F` -> `0x0000` | `not ok 1 - literals` |

### Stale-vector control (QUAL-02 / SC3)

| Property violated | Mutation | Observed |
|---|---|---|
| committed vectors are load-bearing | flip one committed literal row value, pass as `--vectors` | registered test fails `vectors_mismatch:document.frames.0.literal_rows.0.1` |
| stale-vector control is load-bearing | oracle copy's `check_vectors_file` returns `None` | registered test fails `control_stale_vectors` |

## Gap found and disposition

### GAP-36-01 (closed): tile `palette*16+dot` multiplier was not falsifiable

**Finding:** The committed scene's PNT cell 16 is `0x0100` (palette 0), so the
tile CRAM index is `0*16+dot == dot`. A `palette*17+dot` mutation in
`oracle.py tile_pixel` produced a byte-identical frame and passed both
`--self-check` and the full registered `indexed_oracle_self_check`. The gate's
tile palette rule was therefore dead arithmetic in this oracle (the core's own
tile palette path is covered separately by `tests/tile_plane_contract.c
check_palette_index`, PNT `0x1100` -> `CRAM[17]=0x041f`).

**Disposition:** Closed with a test-only self-check point
`check_tile_palette` (`oracle.py:457`). It uses a copied input with PNT cell 16
`0x1100` (palette 1) and hand-derived CRAM entries, asserting PRINA=3 row 0
`[0x041F, 0x07FF, 0x041F, 0x7FFF]`. Re-running the mutation matrix now yields
`not ok 5 - tile_palette`; the committed vectors are unchanged
(`--check-vectors` exit 0) and the registered test still passes. The TAP point
count moved 7 -> 8; the registered test parses TAP dynamically, so no count pin
changed.

### Recorded, non-blocking coverage limitations

1. **Scene-dead structural terms.** Because only PNT row 0, cell word 0 and an
   8x1 sprite are populated, the oracle's PNT row stride (`*64`), tile `dy*4`,
   tile `(dx>>2)*2` and sprite `sy*(width//2)` terms are not distinguishable by
   this fixture. They are not QUAL-02's named rules; the core equivalents are
   covered by `tile_plane_contract`/`sprite_profile_contract`. Closing them
   would require a new populated row/height and a re-pin of the frozen ticks and
   digests, which is out of this audit's scope.
2. **Tie/zero-priority are oracle-only end-to-end.** The guest publishes only
   PRINA=1 and PRINA=3, so the comparator tie and zero-priority branches are
   falsified by `check_comparator` but not by a guest frame. The core's tie and
   zero-priority behavior is covered by Phase 35 `sprite_profile_contract`.
3. **Shared scene literals.** The oracle and the guest use the same authored
   scene. Independence is at the address-arithmetic/helper level, not a second
   source of truth for the scene; a wrong scene literal would be reproduced by
   both. This matches the 36-02 residual-risk record.
4. **Software-model ticks.** 401408/471816 are quantized by 4096-tick
   observation boundaries, not hardware timing; the irregular partition's
   observation tick may differ by chunk quantization.

## Tests added

- `tests/fixtures/original-indexed-game/oracle.py` — new `check_tile_palette`
  self-check point (registered in the existing `self_check` list, TAP point 5).
  No new CTest registration; the headless count stays 60.

## Gate results after the change

| Gate | Result |
|---|---|
| `ctest -R '^(original_indexed_game_contract|indexed_oracle_self_check)$'` | 2/2 pass (0.39 s, 0.75 s) |
| `python3 -I tests/fixtures/original-indexed-game/oracle.py --self-check` | `TAP version 13`, `1..8`, all `ok`, `# indexed oracle self-check: PASS` |
| `python3 -I .../oracle.py --check-vectors .../expected-vectors.json` | exit 0 (byte-for-byte) |
| `./scripts/check.sh --headless` | pass, 60 tests, ctest 14.02 s; both Phase 36 tests green |
| `./scripts/check.sh --headless --sanitize` | pass, 60 tests, ctest 31.40 s; both Phase 36 tests green |

## Constraints and unobserved boundary

Headless only; no native/AppKit run; no product time/size/tick bound raised; no
`src/` or `include/` change. Native/AppKit, Saturn hardware timing and the
physical CRAM read point, retail/firmware/disc boot, 8bpp sprites, per-sprite
priority registers, command-list control, sprite-vs-sprite priority and user
clipping remain unobserved by this phase.

---

_Validated: 2026-12-10_
_Validator: Claude (gsd-nyquist-auditor)_
