# Route B — VDP2 second plane and rotation vs indexed sprites (v1.7)

**Prepared:** 2026-12-09 | **Status:** scoping research only; no build, test, app, manual PDF or hardware ran. | **Labels:** [S] primary-source fact (archived VDP2 manual page cited), [O] repo observation, [I] inference/recommendation, [U] unknown. V2 = archived English HTML of Sega VDP2 User's Manual ST-058-R2-060194 (infochunk mirror); page indicators are the HTML pages.

## Verdict

**Do not move the route as scoped.** The candidate conflates two different features. **NBG1** is a normal scroll plane that reuses the NBG0 cell/PNT/CRAM decode almost unchanged. **Rotation is not an NBG1 mode**: it belongs to the separate **RBG0/RBG1 rotation scroll screen** class (Chapter 6), with a 60H VRAM parameter table, 16 map registers, VRAM bank-purpose bits and coefficient tables [S V2 ch.5-6, p04_50, p04_10]. NBG1 is cheaper now because the tile plane exists; that is a cost change, not a value change, and it does not supply the missing source for rotation quantization. **Keep indexed sprites + per-dot priority at v1.7.** Split rotation out of the NBG1 route and defer it until a source or authorized hardware pins its sampling/rounding and out-of-range rules. The one variant that could legitimately flip the ranking is a narrowed **NBG1 + priority comparator** slice: it is lower device risk than touching VDP1 and builds the shared priority seam, but it is an explicit owner choice, not an automatic jump.

## 1. What NBG1 minimally requires

| Register / offset | Minimal admitted value | Meaning | Source |
|---|---|---|---|
| CHCTLA `180028H` bits 13-12, 9, 8 | `N1CHCN=00`, `N1BMEN=0`, `N1CHSZ=0` | 16-colour cell, 1x1 (8x8) | [S] V2 p04_50 |
| PNCN1 `180032H` | `8000H` | one-word PNT, auxiliary mode 0 | [S] V2 p04_62 |
| PLSZ `18003AH` bits 3-2 | `00` | 1x1 page (64x64 cells) | [S] V2 p04_70 |
| MPOFN `18003CH` bits 6-4 | `000` | NBG1 map offset 0 | [S] V2 p04_82 |
| MPABN1 `180044H` / MPCDN1 `180046H` | `0000H` (or a distinct map) | NBG1 plane A/B and C/D map registers | [S] V2 p16_10 |
| SCXIN1/SCXDN1/SCYIN1/SCYDN1 `180080H-180086H` | `0000H` | integer + fraction scroll | [S] V2 p05_10, p16_10 |
| ZMXIN1/ZMXDN1/ZMYIN1/ZMYDN1 `180088H-18008EH` | `0001H/0000H` | coordinate increment 1.0 | [S] V2 p16_10 |
| CRAOFA `1800E4H` bits 6-4 | `000` | NBG1 colour-RAM offset 0 | [S] V2 p10_10 |
| PRINA `1800F8H` bits 10-8 | `0-7` (0 = transparent) | NBG1 priority number; **PRINB `1800FAH` is NBG2/NBG3, not NBG1** | [S] V2 p11_10, p16_10 |
| BGON `180020H` bit 1 / bit 9 | `N1ON=1`, `N1TPON=0` | enable NBG1; dot 0 transparent | [S] V2 p04_10 |

**Addressing.** Same rules as NBG0: a 1x1 plane with one-word PNT uses the 9-bit map value × `2000H` for the PNT start [S V2 p04_80]; a 4bpp cell is 32 bytes / 16 words on a `20H` boundary, row-major, high nibble leftmost [S V2 §4.3 p04_30/Fig. 4.5 p04_31, carried from the v1.6 record]; character address is character number × `20H` [I, v1.6 record]; palette index is 11 bits (`palette*16 + dot`) [S V2 p10_10]. NBG0 and NBG1 share VRAM and character patterns; they need **distinct PNT map bases** to have distinct pattern-name tables, otherwise they address the same PNT with only scroll separating them [I]. The existing CHCTLA `0000H` already admits NBG1's 16-colour cell fields, so the register delta is small [O `src/core.c:400-432`].

**Colour modes.** Only 16-colour (4bpp) is admitted; 256/2048/32768 are refused, matching v1.6's exclusion [S V2 p04_50].

**Transparency.** Dot 0 is transparent when `N1TPON=0`; clearing `BGON` bit 1 makes the whole plane transparent; `TVMD=0` is black [S V2 p04_10, p04_30].

**Composition.** Priority numbers are 3-bit; larger wins; equal values use the fixed order **Sprite > RBG0 > NBG0 > NBG1 > NBG2 > NBG3**; 0 is transparent [S V2 p11_10]. The current model validates PRINA/PRISA but applies a fixed sprite-over-background order; it never compares priority values [O `src/core.c:1215-1237,1369-1383`]. A two-plane slice must add a real comparator or the priority registers stay decorative.

## 2. Rotation: what the source actually specifies

**Not a register file.** The rotation coefficients are a **60H VRAM table**, not CPU registers: set A starts at the table base, set B at base + `80H`, with a `20H` invalid gap; `RPTAU` `1800BCH` bits 2-0 and `RPTAL` `1800BEH` bits 15-1 address it, A = upper 12 bits × `100H` + lower 5 bits × `4H`, B = A + `80H`; RPTA6 is fixed 0 for A and 1 for B [S V2 p06_32]. CPU-side control registers are `RPRCTL` `1800B2H` (per-line Xst/Yst/KAst read), `KTCTL` `1800B4H` (coefficient table enable/mode/size/line-colour), `KTAOF` `1800B6H` (coefficient table address offset), `RAMCTL` `18000EH` (VRAM bank purposes, CRKTE, CRMD), `MPOFR` `18003EH` (rotation map offset) and 16 map registers `MPABRA..MPOPRA` / `MPABRB..MPOPRB` [S V2 p06_20, p06_31, p06_42, p06_43, p04_84].

| Parameter group (table offsets) | Format | Source |
|---|---|---|
| Xst/Yst/Zst `+00H..+06H`; ΔXst/ΔYst/ΔX/ΔY `+0CH..+1AH` | sign + 12-bit integer, 10-bit fraction (some deltas smaller) | [S] V2 p06_30 |
| Matrix A-F `+1CH..+32H` | sign + integer, 10-bit fraction | [S] V2 p06_30 |
| Px/Py/Pz, Cx/Cy/Cz `+34H..+40H` | sign + 13-bit integer, no fraction | [S] V2 p06_30 |
| Mx/My `+44H..+4AH` | sign + 13-bit integer, 10-bit fraction | [S] V2 p06_30 |
| kx/ky `+4CH..+52H` | sign + 7-bit integer, 16-bit fraction | [S] V2 p06_30 |
| KAst `+54H`, ΔKAst/ΔKAx `+58H..+5EH` | KAst 16-bit integer + 10-bit fraction; deltas sign + 9-bit integer + 10-bit fraction | [S] V2 p06_30 |

**Formula.** `X = kx(Xsp + dX·Hcnt) + Xp`, `Y = ky(Ysp + dY·Hcnt) + Yp`, with Xsp/Ysp from the 3x3 matrix, viewpoint, centre and translation; the perspective factor is `k = -Zp/(Zs-Zp)` [S V2 p06_10].

**Sampling/rounding.** The manual states fraction bits are **truncated, not rounded**, in the final display coordinate for normal scroll [S V2 p05_10] and in the rotational frame-buffer readout (20-bit left-end coordinate and 12-bit increment, low bits truncated) [S V2 p06_33]. The pages read do **not** state the rotation-screen render path's exact per-dot quantization, the perspective-division precision, or out-of-range behaviour when the sampled coordinate leaves the PNT [U]. A deterministic integer model is feasible, but it would be **labelled model policy** for those points, not a source-backed literal. That is the decisive verification weakness: the project's bar is literal oracles, and rotation cannot meet it headlessly today.

## 3. Value vs indexed sprites

| Dimension | NBG1 + rotation (as scoped) | Indexed sprites + per-dot priority |
|---|---|---|
| New observable behaviour | second independently scrolling plane (parallax, occlusion); rotation only via RBG0/RBG1, a separate screen class | CRAM-bank palette sprites (palette animation without redraw), per-sprite PR bit, command-list control |
| New capability class | no for NBG1 (second copy of NBG0); yes for RBG0 rotation | yes for VDP1 palette and command-list control |
| Seam built | plane-parameterized renderer (NBG2/3, RBG later) + priority comparator | VDP1 palette decode + priority comparator |
| Literal oracle strength | high for NBG1; low for rotation (quantization [U]) | high (palette table + priority table) |
| Risk | NBG1 medium-low; rotation high (new screen class, VRAM banks, coefficient tables, unknown quantization) | medium (VDP1 command list, existing sprite/erase/compose evidence) |
| Cost | 4 phases; reuses `src/vdp2.c` | 3 phases; extends the VDP1 engine |
| Dependency | tile plane (done); rotation needs RBG0 parameter/bank work | CRAM (done); no NBG1 dependency |
| Main unknown | two-plane cycle tuple; rotation rounding/out-of-range | palette-mode command fields; per-dot PR source |

[I] The priority comparator is the shared seam; whichever route runs first should build it. NBG1 builds it with lower device risk; indexed sprites build it with a new sprite data path and also unlock VDP1 palette/command-list capability. Neither route is a prerequisite for the other. The tile plane's existence is the trigger for indexed sprites' priority (sprite PR vs tile priority), not for NBG1. Both payoffs are headless frame dumps because profile 7 is not host-admitted [O `src/host/macos/appkit_host.m` admits profiles 3-5 only].

## 4. Verification

**Literal oracles.** Two PNTs at distinct map bases, distinct scroll rates and distinct priorities; literal overlap pixels at the tested coordinates; the equal-priority tie case (NBG0 wins over NBG1); priority 0 hides a layer; `BGON` bit 1 off; `N1TPON`; wrap at 511/512; CRAM index collision; character-range refusal; unsupported CHCTLA/PLSZ/MPOFN values; CRAM mode-0 mirror. Indexed sprites: palette-bank table, 4bpp/8bpp nibble order, PR bit, priority tie, clipping.

**Mutants.** Plane-base swap, scroll offset/sign, priority compare `>` vs `>=`, tie order, palette offset, transparency, PNT word order, cycle-tuple admission; compile-failure control; compile failures and timeouts count as "not detected" [I, carried lesson]. Rotation: only a formula mutant if quantization is pinned; otherwise the oracle is model policy and the mutant proves model sensitivity, not correctness.

**Edge cases.** Two-plane wrap at 511/512; equal priority; priority 0; BGON bit combinations; character range; map base `0x2000` units; CRAM mirror/longword; rotation `Zs=Zp` division, out-of-PNT coordinates, negative coordinates, coefficient-table boundary, per-line parameter read, RBG1-requires-RBG0 and normal-scroll exclusion [S V2 p06_20].

## 5. Scope shape if NBG1 + priority were chosen

Four phases, new **profile 8** built on profile 7 (profiles 1-7 byte-identical; profile 8 unknown-id update deliberate), headless only:

- **Phase A — Research gate and NBG1 admission.** Pin the two-plane cycle tuple (2 PN + 2 CG reads per cycle at 16 colours 1x; candidate `0415/EFFF` or `0145/EFFF`, Table 3.4 order to be checked) or label it model policy; add the NBG1 register tuple and refusals; new profile identity/query.
- **Phase B — Parameterized plane renderer, two-plane composition and priority comparator.** Reuse the 4bpp/PNT decode with NBG1 map/scroll; render both planes; compare priority per dot with the tie order; atomic publication and last-good retention.
- **Phase C — Original guest and independent oracle.** Two planes with different PNTs/scroll, VBlank-paced independent scroll; independent Python oracle with a mutating self-check.
- **Phase D — Proof and closure.** Mutant ladder, preservation digests, conditional installed branch, headless and focused sanitizer gates, qualification record.

Requirement candidates (14): N1-01 profile-8 identity/query/preservation; N1-02 NBG1 register admission; N1-03 two-plane cycle tuple; N1-04 NBG1 4bpp/PNT decode with its own map base; N1-05 independent scroll/wrap; N1-06 transparency (dot 0, N1TPON, BGON bit 1, TVMD=0); N1-07 priority comparator (larger wins, tie order, 0 transparent); N1-08 NBG1 composes with NBG0 and sprites; N1-09 atomic publication/last-good retention; N1-10 public two-plane capability query; N1-11 original two-plane guest with VBlank-paced scroll; N1-12 independent two-plane/priority oracle with mutating self-check; N1-13 mutant ladder; N1-14 preservation/gates/qualification record.

**Budget.** No bound raised. Installed copy has 41,107 B free against the unchanged 40,000 B headroom guard; the v1.6 tile branch was de-scoped at 229,509 B / 32,635 B free [O `docs/qualification.md` §Installed tile branch de-scope]. Treat any installed branch as conditional/de-scoped. The headless test-count literal updates deliberately; the 300 s deadline and tick caps stay unchanged.

## 6. Strongest case for and against; flip conditions

**For.** [I] NBG1 is the cheapest credible second plane: it reuses the proven cell/PNT/CRAM decode, needs a small register delta, adds visible parallax/occlusion, and can carry the priority comparator with no VDP1 risk. The tile plane turns it from a new subsystem into a parameterization, so the marginal cost is genuinely lower than at v1.6 scoping.

**Against.** [I] It adds a second copy of an existing capability, not a new capability class; the priority comparator can be built on indexed sprites using the sprite PR bit, so NBG1 is not required for the seam; the two-plane cycle tuple is a fresh research gate; rotation is a different screen class and has no source for quantization; and both routes are headless frame dumps, so "visible content" is literal pixels, not an app. The prior ranking's change trigger for the rotation half was a rotation-sampling source, which still does not exist; the tile plane satisfies indexed sprites' dependency, not NBG1's.

**Flip to NBG1 + priority if:** the owner prioritizes visible parallax/occlusion and the priority comparator over VDP1 capability breadth; or indexed sprites' VDP1 changes are judged to threaten the existing sprite/erase/compose evidence; or a source pins the two-plane cycle tuple and the owner wants the lowest-risk priority seam. **Keep indexed sprites ahead if:** the goal is VDP1 capability breadth (palette animation, per-sprite PR, command-list control) or the VDP1 palette decode is judged the larger missing capability. **Defer rotation regardless** until a source or authorized hardware pins quantization/out-of-range; do not bundle it with NBG1.

## Provenance

Read 2026-12-09: `.planning/PROJECT.md`, `.planning/ROADMAP.md`, `.planning/wiki/rolling-priorities.md`, `.planning/wiki/emulator-lessons-2026-12.md`, `.planning/research/v1.6-scope/{SUMMARY,ROUTE-COMPARISON,ROADMAP-HORIZONS,VDP2-TILE-SOURCE}.md`, `.planning/research/v1.4-scope/GRAPHICS.md`, `docs/graphics-profile.md`, `docs/tile-profile.md`, `docs/qualification.md` (v1.6 sections), `src/core.c` (VDP2 admission `355-432`, composition `1215-1237,1369-1383`, register mask `1053-1090`), `src/vdp2.c/.h`, `include/virtuasaturn/core.h`. Manual pages fetched: V2 `p03_35`, `p04_10`, `p04_50`, `p04_62`, `p04_70`, `p04_80`, `p04_82`, `p04_84`, `p05_10`, `p06_10`, `p06_20`, `p06_30`, `p06_31`, `p06_32`, `p06_33`, `p06_40`, `p06_42`, `p06_43`, `p10_10`, `p11_10`, `p11_20`, `p16_10`. Cell packing and the `20H` character unit are carried from the v1.6 record, not re-fetched. Other emulators were not used. The HTML is a machine-assisted translation; register offsets are corroborated across the quick-reference and section pages. Confidence: HIGH for NBG1 register/priority facts; HIGH for rotation's existence as RBG0/RBG1 and its table format; MEDIUM for the two-plane cycle tuple; LOW/U for rotation render quantization and hardware behaviour. No build, test, app, hardware or protected asset was touched.
