---
phase: 36-original-guest-and-independent-oracle
reviewed: 2026-12-10T12:15:21Z
depth: standard
files_reviewed: 13
files_reviewed_list:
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
findings:
  critical: 0
  warning: 1
  info: 4
  total: 5
  necessity: 1
status: findings
---

# Phase 36: Code Review Report

**Reviewed:** 2026-12-10T12:15:21Z
**Depth:** standard
**Files Reviewed:** 13
**Status:** findings

## Summary

The Phase 36 guest, contract, runner, builder registration and independent oracle
were read end to end and exercised against the existing `build/headless` tree.

Observed evidence (not merely inferred):

- `ctest --test-dir build/headless -R '^(original_indexed_game_contract|indexed_oracle_self_check)$'`
  passed both tests (0.39 s, 0.65 s).
- `python3 -I tests/fixtures/original-indexed-game/oracle.py --self-check` printed
  TAP `ok 1..6` and `# indexed oracle self-check: PASS` (exit 0);
  `--check-vectors expected-vectors.json` exited 0 (byte-for-byte reproducible).
- `program.s` SHA-256 (`4be75a4d…`) and the linker SHA-256 (`099d8a88…`) match
  `manifest.json`/`expected.json`; the built `program.bin` (1612 B) and
  `program.elf` match `memory_contract.image_identity`; builder `primary` and
  `repeat` are identical and the contract run in `build-evidence.json` matches
  the pinned frames and ticks.
- `len(HEADLESS) == 60`, `len(REQUIRED.update(...))` includes both new names, and
  the count assertion in `qualification_evidence_contract.py` is 60 — consistent
  with the 59→60 delta. `git diff cd034a9..HEAD -- src include` is empty, so
  profiles 1–7 are untouched and no product bound changed.
- The 64 KiB→72 KiB registry-listing change is a test-harness content cap on the
  normalized CTest json-v1 listing. The raw listing is still collected under the
  separate unchanged `REGISTRY_STREAM_LIMIT = 128*1024` (`qualification_evidence_contract.py:202`),
  and `check_sanitizer_regex`/registry decode are unaffected. **It does not
  weaken a product or collector gate.**

The implementation is otherwise sound: the guest writes constants only, the
profile-8 tuple/CRAM/cell/PNT/sprite/erase encoding matches `src/core.c`, the
comparator matches `vs_vdp2_priority_sprite_wins`, the oracle is stdlib-only
with its own arithmetic, and the mutation/stale-vector controls genuinely fail
closed. The one substantive gap is that the oracle's priority comparator is only
partially falsifiable by this fixture (WR-01).

## Warnings

### WR-01: Priority tie and zero-priority branches of the oracle comparator are not falsifiable

**File:** `tests/fixtures/original-indexed-game/oracle.py:235-242` (also
`tests/fixtures/original-indexed-game/program.s:85,87,146`,
`tests/original_indexed_game_contract.c:204-205`,
`tests/original_indexed_game_runner.py:95-96`)
**Issue:** The frozen gate rule (34-GATE item 3) says a sprite wins an equal
priority and priority 0 is transparent. The scene uses `PRISA=2` and
`PRINA ∈ {1,3}`, so the comparator never sees a tie and never sees a zero
priority. Three branches of `compute_frame` are therefore unreachable for the
committed `INPUT`:

```python
sprite_visible = sprite_opaque != 0 and registers["prisa"] != 0   # prisa=0 branch dead
tile_visible = tile_opaque != 0 and prina != 0                    # prina=0 branch dead
if sprite_visible and (not tile_visible or registers["prisa"] >= prina):  # == (tie) dead
```

I verified this adversarially against the real tree:

- Changing the tie-break `>=` to `>` in a copy of the oracle still passes
  `--self-check`, `--check-vectors`, and the full registered
  `indexed_oracle_self_check` cross-check (the mutated oracle's PRINA=2 row is
  never computed).
- Deleting the `registers["prisa"] != 0` and `prina != 0` guards also passes
  `--self-check`, `--check-vectors`, and the registered cross-check.

`36-CONTEXT.md` explicitly asks the guest/oracle to make "the indexed lookup,
transparency/opaque black and priority tie independently falsifiable". The tie
is not. A regression in the oracle's tie/zero-priority rule would ship
undetected by Phase 36. (The *core's* tie and zero-priority behaviour is covered
separately by Phase 35 `sprite_profile_contract`, which is why this is a
verification-robustness warning rather than a product blocker.)
**Fix:** Add comparator branches to the oracle self-check that the fixture's
`INPUT` can reach cheaply:

```python
def check_comparator_branches():
    tie = compute_frame(2)                       # sprite 2 == NBG0 2
    require(tie[0][0] == 0x7C00 and tie[0][3] == 0x7C00, "tie_sprite_wins")
    no_sprite = compute_frame(1, {**copy_input(), "registers": {
        **INPUT["registers"], "prisa": 0}})      # priority 0 is transparent
    require(no_sprite[0][0] == 0x0000, "sprite_zero_priority_transparent")
    no_nbg0 = compute_frame(0)
    require(no_nbg0[0][0] == 0x7C00, "nbg0_zero_priority_transparent")
```

and add the same `PRINA=2` tie row to `authored_pixel`/`literal_pixel` (or, if
end-to-end coverage is wanted, a third guest composition at `PRINA=2`).

## Info

### IN-01: Unused module constants in the oracle

**File:** `tests/fixtures/original-indexed-game/oracle.py:28,30`
**Issue:** `HERE` and `VECTORS` are defined but never referenced; the oracle
resolves every path from its command line.
**Fix:** Delete both, or use `VECTORS` as the default `--check-vectors` path.

### IN-02: Stale content-bound comment

**File:** `tests/qualification_evidence_contract.py:201`
**Issue:** The comment still says "its own path-independent 60000-byte content
bound", but the bound raised by this phase is `73728` (line 788). The comment is
now misleading about the enforced value.
**Fix:** Update the comment to name the 72 KiB / 73728 bound.

### IN-03: Command record relies on implicit zero-initialized VDP1 VRAM

**File:** `tests/fixtures/original-indexed-game/program.s:104-111`
**Issue:** The guest writes `CMDPMOD/CMDCOLR/CMDSRCA/CMDSIZE/CMDXA/CMDYA` for
command 0 and the end code at command 1, but never writes `CMDCTRL`/`CMDLINK`
for command 0. It works only because `vs_instance_create`/load zero VDP1 VRAM
(`src/core.c:534`, `calloc`). The tile fixture writes its list terminator
explicitly; this record is not self-contained.
**Fix:** Add `write_word 0x05c00000,0x0000 /* CMDCTRL: normal sprite */` before
the command fields so the record does not depend on initial VRAM contents.

### IN-04: Redundant constant-truthiness guard around the tick pin

**File:** `scripts/build_sh2_kernels.py:2982-2987`
**Category:** necessity
**Issue:** `if ORIGINAL_INDEXED_GAME_MEASUREMENTS and result[...] != ...` guards
a module-level dict literal (`scripts/build_sh2_kernels.py:448-451`) that is
always non-empty and never mutated, so the false branch cannot occur and the
`and` is dead. This is an impossible-state guard rather than a real check.
**Fix:** Drop the `ORIGINAL_INDEXED_GAME_MEASUREMENTS and` term and compare
directly, or delete the guard if an empty-measurements staged build is no longer
supported.

## Re-review (iteration 2)

**Reviewed:** 2026-12-10
**Scope:** Fix commits `ae12933`, `8e94871`, `68fad2e`, `561fe3e` (base `2416d68`); depth quick.
**Result:** No new Critical or Warning findings. All four dispositions verified;
IN-03's deferral is honest.

### Disposition verification

| Finding | Disposition | Verified |
|---------|-------------|----------|
| WR-01 | Fixed (`ae12933`) | **Closed** — see below |
| IN-01 | Fixed (`8e94871`) | **Closed** — `HERE`/`VECTORS` gone; no remaining references; `pathlib` still used by `read_bounded`/`main` |
| IN-02 | Fixed (`68fad2e`) | **Closed** — comment now names `73728`, matching `self.assertLessEqual(len(normalized),73728)` at line 787 |
| IN-03 | Not fixed | **Honest deferral** — see below |
| IN-04 | Fixed (`561fe3e`) | **Closed** — behavior-preserving; see below |

**WR-01 is closed.** The new `check_comparator` (`oracle.py:430-454`) reaches
the previously dead branches and asserts hand-derived literals, not
function output:

- Tie: `compute_frame(2)` with `PRISA=2 == PRINA=2` → row 0
  `[0x7C00, 0x001F, 0x7C00, 0x7C00]`.
- `PRINA=0` transparency: `compute_frame(0)` → `[0x7C00, 0x0000, 0x7C00, 0x7C00]`.
- `PRISA=0` transparency: `compute_frame(0, no_sprite)` with a shallow-copied
  input and `prisa=0` → all transparent.

I independently reproduced the three adversarial mutations against a copy of
the current oracle (not the disposition's claim):

- tie `>=` → `>`: `not ok 4 - comparator` / `OracleError: comparator_tie_sprite_wins`, exit 1
- PRISA guard deleted: `not ok 4` / `OracleError: comparator_prisa_zero_transparent`, exit 1
- PRINA guard deleted: `not ok 4` / `OracleError: comparator_prina_zero_transparent`, exit 1

Unmutated: `--self-check` is `1..7`, all `ok`, `PASS` (exit 0); `--check-vectors`
exits 0. The registered `indexed_oracle_self_check` parses TAP dynamically
(`tests/indexed_oracle_self_check.py:47-53`) and asserts no `not ok` plus the
exact PASS line, so the 6→7 point count needs no fixture update; ctest still
passes. The comparator checks are order-independent (no mutation of `INPUT`
leaks; `copy_input` deep-copies the mutable members) and the emitted vectors are
unchanged, so no re-pin was required.

**IN-04 is closed without weakening the check.** `ORIGINAL_INDEXED_GAME_MEASUREMENTS`
(`build_sh2_kernels.py:448-451`) is a non-empty module literal containing both
`first_frame_tick` and `second_frame_tick`, and a grep shows only read sites
(2786, 2847, 2982, 2984) — never reassigned. Removing the truthiness term is
therefore behavior-preserving. If the constant were ever emptied, the new code
raises `KeyError` loudly rather than silently skipping the tick pin, which is a
stricter failure mode, not a regression.

**IN-03 deferral is honest.** Writing `CMDCTRL` for command 0 is
behavior-neutral against `calloc`-zeroed VDP1 VRAM, but it changes
`program.s`, hence the source digest and assembled image identity, and the
disposition states it shifts `second_frame_tick` `471816 → 471824` across
`build_sh2_kernels.py`, `original_indexed_game_runner.py`, `manifest.json` and
`expected.json`. That is a multi-file re-pin of a deliberately frozen
qualification measurement for an informational robustness nit; declining it is
defensible.

### Regression checks

- The fix commits touch only three files: `tests/fixtures/original-indexed-game/oracle.py`,
  `scripts/build_sh2_kernels.py`, `tests/qualification_evidence_contract.py`.
  `git diff 2416d68..HEAD -- src include program.s manifest.json expected.json
  original_indexed_game_runner.py original_indexed_game_contract.c` is empty, so
  the guest, contract, runner and pinned image/ticks are untouched and profiles
  1–7 / no product bound are unaffected.
- `ctest --test-dir build/headless -R '^(original_indexed_game_contract|indexed_oracle_self_check)$'`
  → 2/2 passed.
- `assertEqual(len(HEADLESS),60)` (`qualification_evidence_contract.py:872`) and
  the 60th registration are unchanged; the IN-02 edit is comment-only.
- Oracle vectors remain byte-for-byte reproducible, confirming the guest/oracle
  output did not move.

### New findings

None at Critical or Warning severity.

- **Info (observation, not a regression):** `docs/qualification.md:2574-2579`
  describes the `--self-check` PNT and sprite mutation controls but does not
  mention the new comparator point (TAP count moved 6→7). The prose is not
  false, only incomplete; updating it would keep the qualification narrative in
  step with the oracle.

---

_Reviewed: 2026-12-10T12:15:21Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
_Re-review: 2026-12-10 (iteration 2, depth quick)_
