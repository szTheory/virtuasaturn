# Route A memo — indexed-colour sprites, per-dot priority, command-list control (v1.7)

**Prepared:** 2026-12-09 | **Status:** decision-grade scoping research; no milestone started, no source/build/test/app run. Labels: **[S]** primary-source fact, **[O]** repo observation, **[I]** inference/recommendation, **[U]** unknown.

**Bottom line [I]:** Keep Route A, but narrow it. v1.7 should add **profile 8 built on profile 7**: 4bpp/16-colour **colour-bank** sprites with a pinned `CMDCOLR` palette bank and CRAM lookup, plus **per-dot (per-pixel) priority** against NBG0 using `PRINA` 0–7 and fixed `PRISA=2`. Treat 8bpp/256-colour, per-sprite priority-register selection, and full command-list call/return as **conditional or deferred**. Limit command-list control to `JP` next/assign/skip-next and system clipping to the 512x256 surface. One milestone, four phases; split if the research gate cannot pin the `CMDCOLR`/PR split.

## 1. VDP1 indexed-colour modes — exact facts

| Field | Fact | Label / citation |
|---|---|---|
| `CMDPMOD` offset | +04H, 16-bit | [S] VDP1 manual p06_30 |
| Colour mode | bits **5–3**: `000` mode 0 = 16-colour colour bank, 4bpp; `001` mode 1 = 16-colour lookup table, 4bpp; `010` mode 2 = 64-colour bank, 8bpp; `011` mode 3 = 128-colour bank, 8bpp; `100` mode 4 = 256-colour bank, 8bpp; `101` mode 5 = RGB, 16bpp; other values prohibited | [S] p06_36 |
| Other `CMDPMOD` bits | 15 MON, 14–13 unused, 12 HSS, 11 Pclp, 10 Clip, 9 Cmod, 8 Mesh, 7 ECD, 6 SPD, 2–0 colour calculation. **There is no priority field.** | [S] p06_30 |
| `CMDCOLR` offset | +06H, 16-bit; colour bank in bank modes, LUT address/8 in mode 1, non-texture colour otherwise | [S] p06_40 |
| Bank width | 16-colour: bank bits 15–4 (12 bits; low 4 bits fixed 0); 64-colour: 15–6; 128-colour: 15–7; 256-colour: 15–8. **[I]** The project cannot represent the full 12-bit bank in 2048-entry CRAM (128 palettes of 16); admit a pinned 7-bit palette subset and fault out-of-range values as model policy. | [S] p06_40 |
| `CMDSRCA` | +08H; VRAM address / 8; 0x20-aligned; low 2 bits fixed 0 | [S] p06_50 |
| `CMDSIZE` | +0AH; X 5 bits, 1–63 in 8-pixel units (8–504 px); Y 8 bits, 1–255; zero prohibited; unused bits 0 | [S] p06_60 |
| Transparency | code `0` in 4-bit modes (`0x0`), `0x00` in 8-bit modes, `0x0000` in RGB; `SPD=1` disables transparency | [S] p06_35 |
| End code | `0xF` (modes 0/1), `0xFF` (modes 2/3/4), `0x7FFF` (mode 5); the **second** occurrence in a row ends that row; the end code is not drawn; `ECD=1` disables it; `ECD=0` with `SPD=1` is prohibited | [S] p06_34 |
| 4bpp packing | 2 pixels/byte; high nibble is the left pixel; a 16-bit word holds 4 pixels (bits 15–12, 11–8, 7–4, 3–0) | [S]/[I] manual §5–6; consistent with the project’s tile decode |
| 8bpp packing | 1 pixel/byte; a 16-bit word holds 2 pixels (high byte left) | [S]/[I] manual §5–6 |
| Sprite data / framebuffer | VDP1 writes a 16-bit colour-bank word; VDP2 interprets it through `SPCTL`/`SPTYPE`. `SPCLMD=0` = all palette, `1` = mixed palette/RGB; `SPCLMD=1` is prohibited with 8-bit/dot data. `SPTYPE` 0–7 = 16-bit/dot, 8–F = 8-bit/dot | [S] VDP2 p09_21, p09_10 |

**Correction to the prompt’s premise [S]:** `CMDPMOD` bits 2–0 are **colour calculation**, not priority. Sprite priority is carried in the sprite data/colour-bank word and selects one of eight VDP2 sprite registers (`p09_20`). The project’s current `CMDPMOD=0x0028` is mode 5 RGB with `ECD=0`, `SPD=0`, no clipping and no colour calculation.

## 2. Per-dot priority — what it should mean here

- **[S]** VDP2 resolves priority **per dot** among non-transparent screens; the larger 3-bit priority number wins; `0` is transparent (`p11_10`).
- **[S]** At equal priority, Table 11.1 orders **Sprite → RBG0 → NBG0 → NBG1 → EXBG → NBG2 → NBG3**. A sprite therefore **wins a tie with NBG0**. This is the only tie-order claim that is source-backed.
- **[S]** Sprite registers 0–7 are at `1800F0H`/`F2H`/`F4H`/`F6H`, bits 2–0 and 10–8; a sprite selects one per character via its PR bits; missing bits read 0; RGB-format sprite data selects register 0 (`p09_20`). The project calls register 0 `PRISA` (offset `0x00F0`).
- **[O]** Current tuple: `SPCTL=0x20` (`SPCLMD=1`, `SPTYPE=0`), `PRISA=2`, `PRINA=1` (`src/core.c:1215-1237`; `docs/graphics-profile.md:270-281`). The tile plane is strictly beneath sprites.
- **[I] Recommendation:** “per-dot priority” = a **per-pixel comparison** of a **per-character** sprite priority against NBG0’s `PRINA`; it does **not** require per-pixel priority values. Admit `PRINA` 0–7, keep `PRISA=2`, and test the literal values `PRINA=0` (NBG0 transparent), `1` (sprite above), `2` (tie; sprite wins), `3` (NBG0 above). This is the minimal sufficient set.
- **[I]/[U]** Per-sprite register selection (`PRISB`–`PRISD`, PR bits in the sprite data) is a second, harder slice: the PR bit positions depend on `SPTYPE` and on whether `SPCLMD=0` or mixed mode is admitted. Pin them in the research gate or defer; do not claim them from the current `SPTYPE=0` mixed-mode path.

## 3. Command-list control — coherent subset and destabilisers

- **[S]** `CMDCTRL` +00H: bit 15 END; JP bits 14–12. Manual §6.1 values: `000` next, `001` assign, `010` call, `011` return, `100` skip next, `101` skip assign, `110` skip call, `111` skip return. `CMDLINK` +02H supplies the target/8; 0x20-aligned; low 2 bits 0. (The fetched HTML page lists the fields but not the value table; re-read the table in the phase gate.)
- **[S]** Clipping: `Pclp` bit 11, `Clip` bit 10, `Cmod` bit 9. `Clip=0` uses system clipping; `Clip=1` uses user clipping and `Cmod` (inside/outside); system clipping still applies; clipping coordinates are undefined at reset (`p06_32`).
- **[S]/[O]** Hardware clips to the drawing area. The project currently **faults** on negative or over-surface coordinates rather than clipping (`docs/graphics-profile.md:255-258`; `src/core.c:1407-1413`).
- **[I] Coherent subset:** JP `000` (next), `001` (assign), `100` (skip next); `CMDLINK` admitted only for assign; END; `ECD` 0/1 with the SPD constraint; system clipping to `0..511`/`0..255` with out-of-surface coordinates **clipped, not faulted**. The system clipping registers themselves are not modeled; the 512x256 surface is the model-policy drawing area. Defer `010`/`011`/`101`/`110`/`111` (call/return stack), user clipping (`Clip=1`/`Cmod`), `Pclp=1`, mesh, HSS and colour calculation.
- **[O]/[I] Destabilisers:** changing the shared exact-match `CMDPMOD==0x0028`, the 16-bit source read, the RGB555 surface convention, the composition loop, the work counters, or the out-of-surface fault for profiles 1–7; changing profile 7’s `PRINA=1` pin; changing `sizeof(vs_instance)` without updating snapshot tests. **Gate every new path on profile 8** and keep profiles 1–7 byte-identical.

## 4. Profile strategy — add profile 8, do not extend 7

- **[I]** Add `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8`, name `direct-load-sh2-indexed-provisional`, built on profile 7. Profiles 1–7 keep their exact behavior and v1.6 evidence.
- **[O]/[I]** Extending profile 7 would change its reported capability fields, its one-way name contract and the v1.6 preservation digests (`docs/qualification.md:2243-2360`); the project’s pattern is a new one-way profile per capability (`profile 7` was added for exactly this reason).
- **[O] Deliberate updates:** `tests/profile6_contract.c` unknown-id list `(vs_profile_id)8` → `9`/`99`; `is_sh2_profile` and `is_tile_profile` include 8; `vs_vdp2_tile_profile_get` accepts 8; the headless count literal and identity lists move with the new tests.
- **[I] Public API:** append enum 8 and add one new query, `vs_vdp1_sprite_profile_info` + `vs_vdp1_sprite_profile_get` (profile 8 only), reporting indexed modes, bank bits, transparent/end codes, priority range/tie policy, command-list modes, clipping and an `unavailable_features` mask. No existing struct, enum or function signature changes.
- **[I] One milestone or split:** one milestone, four phases. Indexed 4bpp + priority are one coherent slice because priority is only observable against the tile plane and both share the CRAM/VDP1 path. Command-list control is the last phase and is the de-scope candidate; call/return and user clipping are already deferred.

## 5. Verification design

- **Literal oracles:** asymmetric CRAM entries (not black/white); 4bpp nibble order (`0x0123` → codes 0,1,2,3); `CMDCOLR` bank (bank 0 vs bank 1 → different CRAM entries); transparent code 0; end code `0xF` first/second occurrence; `ECD=1` draws it as colour; `SPD=1` disables transparency; 8bpp byte order (conditional); `PRINA` 0/1/2/3 with fixed `PRISA=2`; clipping edges at x=-4 and x=508; JP skip/assign/END.
- **Negative controls / mutants:** one owning mutant per rule (nibble order, bank shift, CRAM index, transparent code, end code, ECD, SPD, priority `>` vs `>=`, `PRINA=0`, clipping edge, JP skip/assign, `CMDLINK` alignment, source span). A compile failure or timeout never counts as a pass. Wrong-pixel controls and preservation digests for profiles 1–7 are required.
- **Cannot be verified without hardware:** exact VDP1/VDP2 bus timing; system clipping register behaviour; per-pixel PR bit behaviour under mixed mode; 8bpp CRAM mapping if unpinned; colour calculation; mesh/HSS/Gouraud; interlace/scanout; retail boot.
- **Bounds:** headless 51 → about 55 tests; 300 s headless deadline unchanged; no time, size or tick-cap raised. Installed payload is 221,037 of 262,144 B (41,107 free) with the unchanged 40,000 B headroom guard (`docs/qualification.md:2251-2274`); a new guest/consumer must fit by compaction, not a raised cap.

## 6. Proposed phases and requirement candidates (17)

**Phase 32 — Research gate, profile 8, 4bpp indexed draw.**
- `SPR-01`: Profile 8 exists as a public enum/name, inherits profile 7, adds the new query, and preserves profiles 1–7 byte-identically.
- `SPR-02`: `CMDPMOD` admits mode 0 (16-colour colour bank, 4bpp), requires colour calculation 0, and refuses prohibited/other modes with a typed fault.
- `SPR-03`: `CMDCOLR` supplies a pinned 7-bit palette bank; CRAM index is `bank*16+code`; out-of-range bank or code faults without publication.
- `SPR-04`: 4bpp source is 2 pixels/byte, high nibble left; source address is `CMDSRCA*8` on a 0x20 boundary; the model-policy span is `width*height/2` bytes; one charged source read per pixel keeps the existing caps meaningful.
- `SPR-05`: Code 0 is transparent; `SPD` and `ECD` are admitted only in the pinned combinations; end code `0xF` ends a row on its second occurrence; `ECD=0`/`SPD=1` is refused.
- `SPR-06`: VDP1 writes the raw colour-bank word and composition decodes it through CRAM to RGB555; 8bpp/256-colour is conditional and de-scoped if its mapping is not pinned.

**Phase 33 — Per-dot priority and clipping.**
- `PRI-01`: `PRINA` admits 0–7; `PRISA=2` stays fixed; `PRINA=0` is transparent.
- `PRI-02`: Priority is compared per pixel; larger wins; equal priority gives the sprite the tie; transparent pixels fall through.
- `PRI-03`: Literal `PRINA=0/1/2/3` frames pin transparent, above, tie and below cases at the same coordinates.
- `PRI-04`: Out-of-surface coordinates clip to `0..511`/`0..255`; edge literals and no out-of-bounds writes; the old profiles keep faulting.

**Phase 34 — Command-list control.**
- `CMD-01`: JP next (`000`) and skip next (`100`) are admitted; a skipped command draws nothing and advances.
- `CMD-02`: JP assign (`001`) uses `CMDLINK*8`, requires 0x20 alignment and an in-VRAM target, and remains bounded by the existing record/word caps.
- `CMD-03`: Call/return and skip assign/call/return (`010`/`011`/`101`/`110`/`111`) are refused as unsupported; `CMDLINK` is zero for non-assign commands.

**Phase 35 — Guest, oracle, proof.**
- `QUAL-01`: An original assembly guest exercises a 4bpp indexed sprite, a `CMDCOLR` bank, a priority tie and one command-list mode, reaching literal frames through the public C contract.
- `QUAL-02`: An independent Python oracle recomputes the indexed/priority frame with its own address arithmetic; its self-check mutates one table row and requires disagreement.
- `QUAL-03`: A copy-tree mutant ladder falsifies each named rule with an owning assertion; compile failures never count; profiles 1–7 preservation digests are recorded.
- `QUAL-04`: Final headless and focused sanitizer gates pass on frozen source; no bound raised; the qualification record states the unobserved boundaries.

**Exclusions:** 8bpp/256-colour unless pinned; per-sprite priority-register selection (`PRISB`–`PRISD`); JP call/return; user clipping (`Clip=1`/`Cmod`); `Pclp=1`; mesh, HSS, Gouraud, colour calculation; CRAM modes 1–3; native/AppKit; audio; hardware timing; retail/firmware/disc boot; any new dependency or protected asset.

**No-bound-raised conditions:** profiles 1–7 byte-identical except the deliberate profile-6 unknown-id update; `appkit_host.m` untouched; no new native authority; 300 s headless and 58 s canonical deadlines unchanged; 200,000-tick caps unchanged; installed copy cap unchanged with the 40,000 B headroom guard; new tests registered without `UNIX`/`TARGET` guards (do not add another WARNING-1 instance).

## 7. Strongest case against, and when another route wins

**Against [I/O]:** This is another headless-only graphics slice on a machine that still cannot run ordinary Saturn software; profile 8 is not host-admitted, so the payoff is a frame dump. Indexed sprites look like today’s RGB sprites at a glance; the visible delta is mostly the priority tie and clipping edges. Command-list control is infrastructure with no standalone picture. The `SPTYPE`/PR bit layout and the 8bpp sprite-to-CRAM mapping are the least-documented parts of the route, and clipping changes the existing fault contract. The mutant ladder proves sensitivity to imagined mutations, not correctness. The milestone adds a permanent admission surface and ~4 tests for no boot/retail capability.

**When a different route wins [I]:**
- If the research gate cannot pin the `CMDCOLR` bank/PR split or the 8bpp mapping, keep **4bpp + `PRINA` priority only** and defer the rest; do not invent the split.
- If native authority is granted, **profile 7/8 host admission** has a larger visible payoff than more headless graphics.
- If the owner values machine truth over visible content, **SCU DMA** (guest-visible bytes plus a real IST source) or the **deterministic timing model** is the honest alternative.
- If the budget is tight, split **command-list control** into v1.8; indexed sprites + priority remain a coherent milestone.
- If a primary source contradicts Table 11.1’s tie order or the colour-bank/CRAM mapping, rescope before implementation.

**Provenance.** Files read (2026-12-09): `.planning/PROJECT.md`, `.planning/ROADMAP.md`, `.planning/STATE.md`, `.planning/AUTONOMY.md`, `.planning/config.json`, `.planning/wiki/rolling-priorities.md`, `.planning/wiki/emulator-lessons-2026-12.md`, `.planning/research/v1.6-scope/{SUMMARY,ROUTE-COMPARISON,ROADMAP-HORIZONS,VERIFICATION-DESIGN}.md`, `docs/graphics-profile.md`, `docs/tile-profile.md`, `docs/qualification.md` (v1.6 delta), `src/core.c`, `src/vdp2.c`, `src/vdp2.h`, `include/virtuasaturn/core.h`, `tests/profile6_contract.c`, `tests/profile_contract.c`, `tests/graphics_profile_contract.c`, `tests/tile_plane_contract.c`, `tests/tile_profile_cram_contract.c`, `scripts/check.py`. URLs: VDP1 manual (infochunk archive) p06_10, p06_20, p06_30, p06_32, p06_34, p06_35, p06_36, p06_40, p06_50, p06_60; VDP2 manual p09_10, p09_20, p09_21, p11_10, p15_30 (negative); plus web-search summaries of the VDP1 §6.1 JP table and the VDP2 SPCTL/SPTYPE layout. The archival Sega documents are source evidence, not hardware observations or content-rights grants; other emulators were not used. Confidence: **MEDIUM-HIGH** for the fetched manual facts; **MEDIUM** for the JP value table and the sprite-data PR bit split (not directly quoted from a fetched page); **LOW/[U]** for 8bpp sprite-to-CRAM mapping and hardware clipping-register behaviour. No build, test, app, hardware or protected asset was used.
