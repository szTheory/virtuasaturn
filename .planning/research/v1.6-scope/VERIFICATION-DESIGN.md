# v1.6 verification design — tile background plane

**Researched:** 2026-12-09 | **Scope:** what would prove CRAM plus a 16-colour cell NBG0 under the existing RGB sprites, headless only. Read-only: nothing built, run or committed.
**Labels:** [S] manual source fact | [O] repo observation | [I] inference/recommendation | [U] unknown. All evidence below is headless and non-canonical; native authority is declined.
**Assumption [I]:** the plane is a new **profile 7** built on profile 4. "Profiles 1-6 byte-identical" forces a new id: extending 4/5 would change their reported fields, `graphics_profile_contract` literals and the installed graphics record.

**Bottom line [I]:** the pixel rules are the strongest oracles this project has had — cell addressing, palette, priority and scroll are timing-independent manual tables. The design below pins them in a literal table that no guest computes, exercises them through the public API in one contract, and falsifies each rule with a copy-tree mutant. The unresolved risks are the two values the manual translation contradicts itself on (CRAM offset arithmetic, 16-colour cycle tuple), not the pixels.

## 1. Oracles — pinned literal table

One scene, authored from the manual before the renderer exists. Every row is a value, not a computation; the guest writes the same data at absolute literal addresses but never derives an expected pixel.

| # | Literal | Pins | Falsified by |
|---|---|---|---|
| O1 | CRAM mode 0 (RAMCTL[13:12]=00); CRAM[0x001]=0x7C00, [0x002]=0x03E0, [0x003]=0x001F, [0x010]=0x7FFF, [0x011]=0x7C1F, [0x012]=0x03FF | palette lookup; 15-bit CC,B,G,R order [S p03_40] | M1, M2 |
| O2 | write CRAM[0x005]=0x03FF, read back 0x205 | mode-0 first-half mirror [S p03_40] | M3 |
| O3 | CRAOFA=1: entry = index + 0x100 (bytes 0x05F00000 + 0x200 + 2i). Competing reading: 0x200 entries per step [S p10_10, self-contradictory figure] | offset arithmetic; chosen value labelled policy if [U] persists | M4 |
| O4 | char 1 at 0x05E00020, word0=0x0123 → codes 0,1,2,3 left to right | nibble order; code 0 transparent (re-cite p04_6x/p14_10 before it is a requirement) | M5, M8 |
| O5 | char 2 at 0x05E00040 word0=0xFEDC → 15,14,13,12; char 3 at 0x05E00060 all 0x1111 | character stride 0x20; 8x8 cell; fill | M6, M7 |
| O6 | name table at 0x05E10000 (MPABN0=4 → 4*0x4000 [S p04_80]); names 0x00000001, 0x00010002, 0x00020003, 0x40000001 (H), 0x80000001 (V), 0xC0000001 | palette 22-16, char 14-0, flip 31/30 [S p04_61/62] | M9, M14 |
| O7 | row 0: x0-3 = 0000,7C00,03E0,001F; x24-27 = 001F,03E0,7C00,0000; x32-35 = char-1 row 7 | exact pixels, flips, transparency | all pixel mutants |
| O8 | PRINA=2 vs sprite SP0=2 → sprite wins; PRINA=3 → NBG0 wins; PRINA=0 → NBG0 hidden [S p11_10] | priority tie, zero | M10, M11 |
| O9 | SCX=SCY=8 → output (0,0)=plane (8,8); SCX=504 → x=8 wraps to plane x=0 | integer scroll, 1x1 plane wrap [S p05_10] | M12, M13 |
| O10 | tuple: TVMD, RAMCTL=0, CYCA0L/U, CYCB0L/U, BGON=0x0101, CHCTLA 16-colour/1x1/1x1, PLSZ, PNCN0=0, MPOFN/MPABN0/MPCDN0, CRAOFA, scroll/increment, PRINA | admission; everything else faults before publication | tuple rows |

**Avoiding a same-team guest encoding the same assumption [I].** (a) The guest writes constants only — no colour arithmetic, no expected pixels, no marker derived from output; expected pixels live in the runner/manifest with the page row that implies each one. (b) A second, independent cell-plane oracle in Python (`tests/fixtures/tile-plane/oracle.py`) computes the frame from the same register/VRAM data with its own address arithmetic, shares no helper with the core, and is cross-checked against the C table; a self-check mutates one table row and requires disagreement, so the cross-check cannot be vacuous. (c) Every field is asymmetric (0x0123 not 0x1111; palettes 0/1/2; both flips; equal and unequal priorities) so a one-bit error changes a distinct pixel. (d) Another emulator's output is a cross-check, never an oracle.

## 2. Fixtures

- **F1 original assembly guest (primary, required).** ~40-60 instructions, ~0.3-0.6 KB image: writes CRAM, the five characters, the name table, the full register tuple, a completion marker, then FBCR 1→2→3 and a terminal branch loop. Image cap 65,536 is irrelevant at this size. Built by the existing `build_sh2_tracer.py` fixture path (51,459 of 65,536 B, 14,077 free) or a kernels-builder mode; no new tool.
- **F2 C contract (public API only, required).** Creates profile 7, loads F1, advances in 1/8/4096/irregular chunks, copies the frame, and asserts O1-O10 plus faults, partitions and last-good retention. This is the **only** execution path: `virtuasaturn-sh2-run` hard-codes profile 6 and its record asserts `profile == 6` [O `src/sh2_run.c:368,310`, `tests/profile6_runner_contract.py:46`], so using it would edit a preservation owner. The 200,000-tick caps stay untouched; the public per-call limit is 4096 [O `core.h:12`].
- **F3 compiled-C guest — not warranted as a gate [I].** F1 is data, not arithmetic; a C compilation adds a builder mode and fixture bytes without an independent expectation the Python oracle does not already give. Keep it additive and non-gating only if budget remains.
- **Runner fragment — possible but not worth it [I].** The first tile frame publishes at ~72k device units (71,680 composition units + config), under 200,000, so a fragment would fit *if* the runner gained `--profile`; that edits `profile6_runner_contract` and the profile-6 record literal. Decline.

## 3. Mutants — copy-tree harness, 14 required failures

`tests/tile_plane_mutant_contract.py` copies the contract and the five production sources, applies one literal replacement per row, recompiles under `-Werror`, and requires the owning CHECK text — a compile failure never counts [O pattern `tests/profile6_mutant_contract.py`]. The contract is public-API, so compile contract + copied sources (the `illegal_slot_mutation_contract.py` pattern) rather than textual-include.

| # | Mutation | Owning assertion |
|---|---|---|
| M1 | CRAM index `palette*16+code` → `+1` | O7 x=1 is 0x7C00 |
| M2 | palette field `(name>>16)&0x7F` → `>>15` | O7 palette-1 cell |
| M3 | drop mode-0 mirror on CRAM write | O2 read-back 0x205 |
| M4 | ignore CRAOFA term | O3 offset vector |
| M5 | low nibble first | O4 x=0/x=1 |
| M6 | character stride 0x20 → 0x10 | O5 char-2 pixel |
| M7 | 8x8 cell → 16x16 (or 8bpp decode) | O5 cell boundary |
| M8 | code 0 → CRAM[palette*16] (opaque) | O7 x=0 is 0000 |
| M9 | map page `value*0x4000` → `*0x2000` | O6 name fetch |
| M10 | equal priority `>=` → `>` (sprite loses tie) | O8 PRINA=2 |
| M11 | PRINA=0 still drawn | O8 hidden row |
| M12 | scroll `+1` | O9 SCX=8 |
| M13 | plane wrap at 1024 instead of 512 | O9 SCX=504 |
| M14 | V-flip row `7-y` → `y` | O7 V-flip cell |

Cost scales ~0.45 s/mutant plain and ~0.85 s sanitized [O profile6: 12 mutants 5.40/10.21 s].

## 4. Integration checks

- **Public API:** F2 links only `virtuasaturn` and includes only `include/virtuasaturn/core.h`; no private seam. A new `vs_tile_profile_info` query (profile-7 only, like `vs_raster_profile_info`) keeps `vs_graphics_profile_info` untouched.
- **Installed consumer (gated):** one tile branch (positive + wrong-pixel + wrong-priority controls) in `tests/installed/graphics_consumer.c`, extending `installed_graphics_public`; no new test name. Adds ~10-13 KB to the 221,024/262,144 copy payload (manifest ~8 KB, image ~1 KB, source ~2-3 KB); measure before committing and drop the branch if it does not fit.
- **Relocated package (not gateable):** the relocated route is `installed_consumer` in `NATIVE`; `--no-native` is manual and unregistered [O `AGENTS.md`]. Optionally run it once as non-canonical evidence; never register it.
- **Preservation:** every new offset (CRAM 0x05F00000; 0x0018/0x001A; 0x0030, 0x003A, 0x0040, 0x0042, 0x00E4) and profile 7 itself must be refused by profiles 1-6 exactly as today; the tile branch is gated on `profile_id == 7` before any shared helper. Existing owners (`profile_contract`, `direct_load_contract`, `graphics_profile_contract`, `vdp2_frame_contract`, `profile6_contract`, `scu_raster_contract`) stay unchanged and must stay green.

## 5. Gate and budget impact

| Item | Now [O] | Projection | Bound |
|---|---|---|---|
| Headless tests | 46 | +4 → 50 (`tile_plane_contract`, `tile_plane_mutant_contract`, `original_tile_plane_game_contract`, `tile_plane_oracle_self_check`) | literal `len(HEADLESS)` 46→50, a deliberate count update, not a bound |
| Plain headless | 10.195 s total / 8.932 CTest (-j4) | ~15-18 s | 300 s `HEADLESS_DEADLINE` |
| Headless sanitizer | 17.936 s total / 16.824 CTest | ~30-36 s (two ~10 s mutants serialize on `vs_build_tree`) | **300 s, not 58 s** — `check.py:292` selects `HEADLESS_DEADLINE` for every headless mode; the v1.5 design's 58 s framing was the native-only deadline [O correction] |
| Registry listing | 54,801 / 56,161 normalized | ~55,081 / 56,441 | 60,000 |
| Copy payload | 221,024 / 262,144 | ~232,000 (30 KB free) | 262,144 aggregate, 65,536/file |
| Tracer builder | 51,459 / 65,536 | ~53,000 | 65,536 |
| Tick caps, per-test TIMEOUT | 200,000; 10/30 s | unchanged | no raise |

No time, size or tick bound is raised. The mutant harness needs `TIMEOUT 30` (3x its ~10 s sanitized run, the Phase 27 rule) and `RESOURCE_LOCK vs_build_tree`.

## 6. Debt disposition

- **WARNING-1 (non-UNIX SH-2 proof registration): do not close here [I].** Closing it needs a portable runner or a second literal headless set, and there is no non-UNIX host to observe either. Mitigate instead: register the four new tests with no `UNIX`/`TARGET` guard so the milestone adds no fourth instance of the defect; keep the trigger unchanged.
- **WARNING-2 (installed interrupt validator negative control): close here [I].** The milestone edits `installed_consumer.py` anyway; add a synthetic negative-control class that mutates one field of `profile6_interrupt_expected()` (sleep_ticks, ticks, handler_count, accepted_hblank) and requires `evidence_profile6_interrupt_state_*` rejection, plus the unchanged positive. `installed_consumer.py` is not copied, so payload and time are unaffected.
- **WR-01:** unchanged and deepened by four headless-only tests; record it, do not fix.

## 7. Weakest claim and strongest case against

**Weakest claim [I]:** "the pixel table is manual-derived." It is derived from a machine-translated HTML manual; O3's offset arithmetic is contradictory in the source, the 16-colour cycle tuple is still [U] after the profile-3 bitmap tuple was found to be a misread [O Phase 19 recheck], and O4's code-0 transparency needs a page citation. If any chosen resolution is wrong, guest, renderer and table agree and every test passes.

**Strongest case against [I]:** this is a third synthetic graphics slice. It adds a permanent admission surface (CRAM window, six registers, cycle tuple, profile 7) and ~10 s plain / ~20 s sanitized plus ~11 KB of copy, to produce pixels no real program can consume — no boot, no VBlank, no retail software — and that will be re-derived when a timing model arrives. The mutant ladder proves sensitivity to imagined mutations, not correctness; the relocated package stays ungated; and the milestone touches the same `installed_consumer.py` that still carries WARNING-2 while WARNING-1 remains open.

**Counter [I]:** unlike the v1.5 raster constants, cell addressing, palette, priority and scroll survive any later timing model, and CRAM is the shared seam that indexed sprites and all palette art need next. The cost is bounded, no bound rises, and one debt item closes.

## Provenance

[v1.4 GRAPHICS](../v1.4-scope/GRAPHICS.md) (manual pages V2 p03_40, p04_20/61/62/80/81, p05_10, p10_10, p11_10; MEDIUM-HIGH, machine-translated), [v1.5 VERIFICATION-DESIGN](../v1.5-scope/VERIFICATION-DESIGN.md) and [ADVERSARIAL](../v1.5-scope/ADVERSARIAL.md), [v1.5 audit](../../milestones/v1.5-MILESTONE-AUDIT.md), [rolling priorities](../../wiki/rolling-priorities.md). Repo observations at HEAD 448f2a0: `scripts/check.py`, `CMakeLists.txt`, `tests/graphics_profile_contract.c`, `tests/original_graphics_game_contract.c`, `tests/original_graphics_game_runner.py`, `tests/installed_consumer.py`, `tests/installed/graphics_consumer.c`, `tests/profile6_mutant_contract.py`, `src/sh2_run.c`, `include/virtuasaturn/core.h`, `docs/qualification.md`, and the local non-canonical records `build/headless/headless-evidence.json` (10.195 s, 46 tests) and `build/headless-sanitize/headless-evidence.json` (17.936 s). No build, test or manual reread occurred during this design.
