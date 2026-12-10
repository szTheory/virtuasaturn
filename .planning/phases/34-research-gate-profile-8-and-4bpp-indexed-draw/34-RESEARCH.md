# Phase 34: Research gate, profile 8 and 4bpp indexed draw — Research

**Researched:** 2026-12-10 | **Domain:** Sega VDP1 indexed-sprite draw, VDP2 sprite format/priority, CRAM composition | **Confidence:** HIGH for the manual facts; MEDIUM for the model-policy choices.

Label key: **[S]** primary-source fact (Sega manual page quoted); **[O]** repo observation (file:line read this session); **[I]** inference or model policy; **[U]** unknown / not observed.

## Summary

The seven gate items are settled from the Sega VDP1/VDP2 manual pages on the infochunk archive, not from training memory. The decisive chain is: VDP1 colour-bank mode 0 writes a 16-bit word with bank bits 15–4 and pattern code 3–0 (`p06_40`, `p02_11`); VDP2 interprets that same word under `SPTYPE=0` as PR bits 15–14, CC bits 13–11, and 11-bit dot-colour data 10–0 (`p09_10`); and 16-colour dot-colour data is a 7-bit palette number (bits 10–4) plus a 4-bit code (bits 3–0) forming an 11-bit colour-RAM address (`p10_10`). That chain pins the raw-word surface, the bank subset, the PR positions and the CRAM index together.

**Primary recommendation:** profile 8 stores the **raw 16-bit colour-bank word** in the drawing surface; composition decodes code≠0 as opaque and resolves `CRAM[palette*16+code]` live per composition unit. Pin `SPCTL=0x0000` (`SPCLMD=0`, `SPTYPE=0`), require the bank's PR/CC bits zero, and add an internal bit-15 opacity marker to the trigger-latched tile frame (masked before publication).

## Phase Requirements

| ID | Description | Research support |
|----|-------------|------------------|
| SPR-01 | Profile 8 enum/name/query, inherits 7, preserves 1–7 | Integration notes; predicates at `src/core.c:117-140`; deliberate profile-6 literal |
| SPR-02 | `CMDPMOD` mode 0 only, other modes fault | Fact table; `CMDPMOD={0x0000,0x0080}` |
| SPR-03 | `CMDCOLR` bank, `bank*16+code`, out-of-range fault | Decisions 4/5; `p06_40`, `p09_10`, `p10_10` |
| SPR-04 | 4bpp 2 px/byte high-nibble-left, address/span | Fact table; `p05_10`, `p06_50`, `p06_60` |
| SPR-05 | code 0 transparent, 0xF second occurrence, ECD/SPD | Fact table; `p06_34`, `p06_35` |
| SPR-06 | Surface encoding pinned; CRAM lookup; profile-8 raw contract | Decision 1; integration surface contract |

## Gate decision table

| # | Gate item | Chosen value | Label / citation | Rationale | What would falsify it |
|---|-----------|--------------|------------------|-----------|------------------------|
| 1 | Surface encoding | Raw 16-bit colour-bank word in the drawing surface; composition decodes through CRAM to RGB555 | [S] VDP1 `p02_11`: 16-colour "bank 15–4, code 3–0"; `p06_40`: bank 15–4, low 4 bits fixed 0; VDP2 `p09_10`: `SPTYPE=0` PR 15–14, CC 13–11, DC 10–0; `p10_10`: palette 7 bits + code 4 bits = 11-bit CRAM address. [O] profiles 1–7 surface is RGB555 (`docs/graphics-profile.md:46-50`) | The hardware frame buffer holds the bank word; VDP2 resolves it through CRAM at display. Expanding to RGB555 at draw would destroy the code≠0 opacity test and the PR bits. | A primary source or hardware test showing VDP1 expands to RGB in the buffer, or that `SPTYPE=0` does not match the bank word. |
| 2 | Per-pixel opacity/priority source | Sprite: code≠0 is opaque (raw word). Tile: internal bit-15 marker = opaque, `&0x7fff` on publication; NBG0 priority is the per-layer `PRINA` register | [S] transparent code 0 (`p06_35`); [O] `src/vdp2.c:170-178` writes `0x0000` for both transparent and opaque-black CRAM 0; [O] compositor `src/core.c:1457-1464` uses bit15 for RGB sprites | The tile path collapses opaque black to transparent today. Bit 15 is free in the internal tile frame because the published tile RGB555 clears it. No new buffer. | A test where opaque black still falls through, or bit15 leaks into a published frame. |
| 3 | Priority tie order | Sprite > RBG0 > NBG0 > NBG1 > EXBG > NBG2 > NBG3; sprite wins a tie with NBG0; priority 0 = transparent | [S] Table 11.1 `p11_10`; [S] `p09_21`/`p11_10`: "value 0 … considered transparent" | Re-read confirms the synthesis's tie claim. The only profile-8 tie in scope is sprite vs NBG0. | A primary source contradicting Table 11.1. Unstated ties (sprite-vs-sprite, same layer) stay model policy [I]/[U]. |
| 4 | `CMDCOLR` bank subset | Admit palette bits 10–4 (0–127); require bits 15–14 (PR) = 0, 13–11 (CC) = 0, 3–0 = 0; index = `palette*16+code` | [S] `p06_40` bank 15–4; `p09_10` `SPTYPE=0`; `p10_10` Fig 10.2. [S] mode-0 mirror (`docs/tile-profile.md:108-112`; [O] `src/vdp2.c:50-54`) | The 12-bit bank splits into PR(2)+CC(3)+palette(7). PR registers 1–3 and colour calculation are deferred, so nonzero PR/CC faults. Palettes 0–127 are all valid 11-bit CRAM addresses; 64–127 alias 0–63 under the mode-0 mirror. | A source showing a different bank/DC split, or CRAM larger than 2048 entries. |
| 5 | `SPCTL`/`SPCLMD`/`SPTYPE` | `SPCTL=0x0000` (`SPCLMD=0` all-palette, `SPTYPE=0` 16-bit/dot); PR bits 15–14; require PR=0 → sprite register 0 (`PRISA`) | [S] `p09_10` SPTYPE 0–7 = 16-bit/dot, type 0 = PR1–0/CC2–0/DC10–0; [S] `p09_21`: `SPCLMD=1` mixed is permitted with 16-bit/dot, prohibited with 8-bit/dot; [S] `p09_20`: RGB selects register 0, missing PR bits read 0 | Profile 8 draws palette-only sprites, so all-palette is the faithful tuple. `SPCLMD=1` is legal at 16-bit/dot but forces the palette MSB (bit15) to 0; not chosen. PR=0 keeps the fixed `PRISA=2` model and the PRISB–D deferral honest. | A source showing SPTYPE 0 is not the 4bpp/16-colour type, or that `SPCLMD=0` forbids indexed data. |
| 6 | CRAM write-effective point | Indexed sprite pixels decode CRAM live at each composition unit; a same-timestamp CPU store is visible to that pixel; already composed pixels keep the old value. Tile pixels stay trigger-latched | [S] `p10_10` (VDP2 forms the CRAM address per dot); [O] existing live-sampling policy `docs/graphics-profile.md:317-321`; [I] model policy for the tile/sprite asymmetry | The raw-word surface makes per-pixel decode natural. Live decode gives a testable before/on/after split; the tile path is inherited and must not change. | A hardware observation showing CRAM is latched per frame, or a test that cannot distinguish before/on/after. |
| 7 | Raster sample point | Tile plane trigger-latched at `FBCR=3`; bitmap path live per composition unit; profile 8 declares the tile plane trigger-latched | [O] `src/core.c:1395-1406` pre-renders the tile at trigger; [O] `docs/graphics-profile.md:317-321` describes only the bitmap live path; [I] model policy | Preserves profile 7 byte-identically and keeps tile range faults atomic at trigger. Correct the doc sentence rather than change behavior. | A test showing the tile plane re-samples per unit, or a doc sentence that cannot be reconciled. |

## Additional concrete facts

| Fact | Value | Label / citation |
|------|-------|------------------|
| `CMDPMOD` offset / fields | +04H, 16-bit; 15 MON, 14–13 unused, 12 HSS, 11 Pclp, 10 Clip, 9 Cmod, 8 Mesh, 7 ECD, 6 SPD, 5–3 colour mode, 2–0 colour calculation; **no priority field** | [S] `p06_30` |
| Mode 0 | bits 5–3 = `000`: 16-colour colour bank, 4-bit/pixel; `101` = mode 5 RGB; other values prohibited | [S] `p06_36` |
| Profile-8 `CMDPMOD` admission | `{0x0000, 0x0080}` (mode 0, ECD=0 or 1, SPD=0, all else 0) | [I] from [S] `p06_30`/`p06_34`/`p06_36` |
| 4bpp packing | 2 pixels/byte; high nibble left pixel, low nibble right; 16-bit word = pixels at bits 15–12, 11–8, 7–4, 3–0; horizontal flip reverses | [S] VDP1 "Character Patterns in Each Mode" ("upper 4 bits represent the left pixel"); `p05_10` Figure 5.1 |
| Transparency code | `0x0` (4bpp); SPD=1 draws it as a colour | [S] `p06_35` |
| End code | `0xF` (mode 0); **second** occurrence in a row ends the row; the end code is not drawn; ECD=1 disables; ECD=0 with SPD=1 prohibited | [S] `p06_34` |
| ECD/SPD admission | Admit `{ECD=0,SPD=0}` and `{ECD=1,SPD=0}`; refuse SPD=1 | [S] prohibition `p06_34`; [I] refusing the legal ECD=1/SPD=1 pair is model policy (keeps code 0 always transparent) |
| `CMDSRCA` | +08H; VRAM address / 8; 0x20-byte boundary; low 2 bits of the field fixed 0 | [S] `p06_50`, `p05_10` |
| `CMDSIZE` | +0AH; X bits 13–9 = width/8, 1–63 → 8–504 px; Y bits 8–0 = 1–255; zero prohibited; bits 15–14 zero | [S] `p06_60` |
| `CMDCOLR` | +06H; colour bank bits 15–4 for 16-colour; low 4 bits fixed 0 | [S] `p06_40` |
| CRAM index | 11-bit address = palette 7 bits (10–4) + code 4 bits (3–0); `SPCAOS` offset (1800E6 bits 6–4) is pinned 0 | [S] `p10_10` §10.1/Fig 10.2; [I] pin SPCAOS=0 |
| Sprite registers | `PRISA` 1800F0 bits 2–0 (register 0); `PRINA` 1800F8; 3-bit priority; 0 transparent; selected by PR bits; missing PR bits read 0; RGB selects register 0 | [S] `p09_20`, `p15_30`; [O] `src/core.c:1168` |
| Sprite data word | `SPTYPE=0`: PR1–0 bits 15–14, CC2–0 bits 13–11, DC10–0 bits 10–0; **carries PR bits** | [S] `p09_10` |
| Direct RGB | bit15=1, B 14–10, G 9–5, R 4–0; all-zero word is transparent | [S] `p02_11` |
| Mode-0 CRAM mirror | a first-half write is mirrored into the second half; 1024 distinct colours | [S] `docs/tile-profile.md:108-112`; [O] `src/vdp2.c:50-54` |
| 8bpp (deferred) | types 8–F; `SPCLMD=1` prohibited with 8-bit/dot | [S] `p09_21` |

## Verification design

**Literal oracles (asymmetric colours, not black/white):**
- **Palette bank:** `CRAM[1]=0x001F` (red), `CRAM[17]=0x03E0` (green); word bank=0/code=1 → red, bank=1/code=1 → green. Proves `palette*16+code`.
- **4bpp order:** source word `0x1234` → codes 1,2,3,4 left-to-right; a horizontally flipped source reverses them.
- **Transparency / opaque black:** code 0 shows the background; code 1 with `CRAM[1]=0x0000` publishes `0x0000` as an opaque black pixel, not background.
- **End code:** a row with `0xF` at pixels 3 and 5 draws pixels 3–4 normally, leaves the first `0xF` undrawn, and skips the tail after the second `0xF`; with ECD=1 the `0xF` is `CRAM[palette*16+15]`.
- **ECD/SPD:** `CMDPMOD=0x0080` (ECD=1) draws the end code; `SPD=1` is a typed fault before publication.
- **Bank fault:** `CMDCOLR` with bit 15 or bit 11 set faults `GRAPHICS_COMMAND` with no pixel written.
- **Priority (Phase 35 design):** `PRINA=0/1/2/3` with fixed `PRISA=2` at the same coordinates → transparent / sprite above / tie (sprite wins) / NBG0 above; include an opaque-black case.
- **CRAM write-effective:** a 2-pixel sprite; a CRAM store between the two composition units leaves pixel 0 old and pixel 1 new; a store before the trigger and after the last pixel bracket the policy.
- **Raster sample point:** a VRAM/CRAM write after `FBCR=3` leaves the trigger-latched tile pixel unchanged while the live bitmap path changes; pins the corrected doc sentence.

**Mutants / negative controls (one owning assertion each; a compile failure or timeout never counts):** nibble order swapped; bank shift `*16` → `*1`; transparency code 0 → 15; second-end-code off-by-one; ECD/SPD wrong admission; PR/CC bank bits ignored; source span `width*height` instead of `/2`; raw word treated as RGB; opaque black collapsed to transparent; CRAM before/on/after off-by-one; tile live vs latched. Add a preservation digest for profiles 1–7 and a wrong-pixel control.

**Cannot be verified headlessly:** exact VDP1/VDP2 bus and scanout timing; the physical CRAM read point; hardware clipping registers; per-pixel PR behaviour under mixed mode; 8bpp sprite-to-CRAM mapping; retail/firmware boot.

## Integration notes

- **Profile 8 identity:** append `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8`, name `direct-load-sh2-indexed-provisional`; extend `is_sh2_profile` and `is_tile_profile` to include 8 (`src/core.c:117-128`), and accept 8 in `vs_vdp2_tile_profile_get` (`src/core.c:922-944`) and the `vs_profile_get` name branch (`src/core.c:678-692`).
- **Preservation:** profiles 1–7 keep behavior/digests except the deliberate `tests/profile6_contract.c:84` unknown-id literal `8 → 9` (and 99 stays), identity lists, and the headless count literal. `is_tile_profile` including 8 must not change profile-7 paths.
- **Call sites:** predicates `src/core.c:117-140`; CRAM reset `src/core.c:541`; register masks `src/core.c:1134-1169` (add `SPCAOS` refusal or leave 0x0e6 unwritable); composition tuple `src/core.c:1296-1319` (profile-8 `SPCTL=0x0000` branch); trigger latch `src/core.c:1382-1387`; compositor `src/core.c:1452-1466` (profile-8 raw-word decode); command admission `src/core.c:1487`; read/write loop `src/core.c:1507-1519`.
- **Surface contract:** profile 8's public drawing surface `[0x05C80000,0x05CC0000)` holds raw 16-bit colour-bank words; the published video frame is RGB555 decoded through CRAM. Profiles 1–7 keep RGB555 surfaces. Document this in `docs/graphics-profile.md` and in the new query.
- **New query:** add `vs_vdp1_sprite_profile_info` + `vs_vdp1_sprite_profile_get` (profile 8 only), reporting indexed mode, bank bits, transparent/end codes, ECD/SPD, priority range/tie, clipping, surface encoding and an `unavailable_features` mask. No existing struct, enum or signature changes except the appended enum value.
- **VDP1 draw details:** source span `width*height/2` bytes; one charged source read per pixel is [I] model policy that keeps the existing caps; `CMDSRCA` must be 0x20-aligned; `CMDCOLR` admitted `0x0000–0x07F0` with low 4 bits zero; `CMDPMOD` `{0x0000,0x0080}`. Pin `EWDR=0x0000` for profile 8 or document it as a raw indexed word.
- **Composition:** sprite opacity is `(word & 0x000F) != 0`; decode `CRAM[(word >> 4 & 0x7F) * 16 + (word & 0xF)]` live; tile opacity is the internal bit-15 marker, masked `&0x7fff` on publication. `PRINA` supplies the NBG0 priority (Phase 35).

## Risks and strongest case against

- **Raw surface changes the profile-8 public contract.** A guest reading the drawing buffer sees bank words, not RGB555; mitigate with the documented contract and the new query.
- **Marker-bit leak.** The tile opacity marker is internal; one publication mask plus a leak test is mandatory.
- **Asymmetric CRAM sampling.** Sprite pixels are live, tile pixels are trigger-latched; hardware likely samples both per scanline. This is a labelled model simplification, not hardware truth.
- **Narrowed real-game surface.** PR/CC-nonzero banks and SPD=1 fault, so a real game using per-sprite PR registers or SPD=1 will not run. That is the deliberate PRISB–D deferral and must be stated.
- **One-read-per-pixel overcharges 4bpp** (four pixels share a word). It preserves the caps but is not hardware-faithful; label it model policy.
- **Mode-0 mirror aliasing.** Palettes 64–127 read palettes 0–63; a test that writes palette 100 independently would be surprised.
- **Strongest case against the chosen design:** raw-word + live CRAM is more complex than expanding to RGB555 at draw. It needs a profile-8 compositor branch, a new surface contract and a marker bit, and its priority/opacity payoff only lands in Phase 35. If the PR/CC split were unpinned, the fallback would be draw-time RGB555 expansion plus a separate opacity marker, with CRAM frozen at draw. The split is pinned by `p09_10` + `p10_10`, so the raw-word design is justified.
- **Security (ASVS V5 input validation):** every new guest field (`CMDPMOD`, `CMDCOLR`, `CMDSRCA`, `CMDSIZE`, source span, nibble/end code) is untrusted input and must be validated before effects, with typed faults and atomic publication; no access outside VDP1 VRAM/CRAM. No authentication, session, access-control or cryptography category applies to this phase.

## Open questions / unpinned (RESOLVED)

1. **Exact `PRINA` bit position.** The `p15_30` fetch gives N0PRIN at 1800F8 with a 13-bit range, a transcription artifact; the sprite registers are clearly 3-bit at bits 2–0 / 10–8 (`p09_20`). The project already pins `PRINA` at bits 2–0 (`src/core.c:1168`). Keep that as [I] consistent with the sprite pattern; Phase 35 re-verifies against the printed bit diagram. Does not block Phase 34. **RESOLVED:** keep PRINA bits 2–0 as pinned [I]; Phase 35 re-verifies against the printed diagram; does not block Phase 34.
2. **ECD=1 / SPD=1.** The manual permits it; the recommended model refuses all SPD=1 to keep code 0 always transparent. If the owner wants it, add an explicit `opaque = (code != 0) || SPD` rule and a literal. **RESOLVED:** SPD=1 is refused for profile 8 (CONTEXT.md implementation decisions); the ECD=1/SPD=1 pair stays deferred and documented as model policy.
3. **Per-sprite PR registers (`PRISB`–`PRISD`).** Deferred. Nonzero PR bits fault in profile 8. If admitted later, `SPTYPE=1` (PR bits 15–13, all eight registers) is the tuple to re-pin. **RESOLVED:** deferred; nonzero PR bits fault (CONTEXT.md Deferred Ideas).
4. **8bpp / 256-colour.** Deferred; `SPCLMD=1` is prohibited with 8-bit/dot [S] `p09_21`, and the sprite-to-CRAM mapping is unpinned. **RESOLVED:** deferred; 8bpp is out of scope (CONTEXT.md Deferred Ideas).
5. **Erase fill.** Profile 8's `EWDR` is a raw surface word; recommend admitting only `0x0000` (transparent) or documenting a nonzero fill as an indexed word. Needs a one-line pin in the plan. **RESOLVED:** EWDR is pinned to 0x0000 and a nonzero fill is refused in 34-03 Task 1.

## Environment availability

No new dependency or external tool. This phase is C source, headers, docs and headless tests; the existing `./scripts/check.sh --headless` gate and CTest tree are the only tools. No package install, so no package-legitimacy audit applies. No build, test or app was run for this research.

## Suggested plan split (matches ROADMAP 34-01/02/03)

- **34-01:** freeze this gate record and the `vs_vdp1_sprite_profile_info` contract (surface encoding, bank subset, tuple, ECD/SPD, sample point).
- **34-02:** profile 8 enum/name/query, predicate/call-site enumeration, and the deliberate profile-6/identity/headless-count updates; preservation digests.
- **34-03:** `CMDPMOD` mode-0 admission, `CMDCOLR` bank, 4bpp source decode/span, transparency/end-code/ECD/SPD, raw-word surface write and CRAM composition decode, with the literal oracles and mutants above.

## Provenance

**Files read this session:** `.planning/research/v1.7-scope/SUMMARY.md`, `.planning/research/v1.7-scope/ROUTE-A-INDEXED-SPRITES.md`, `.planning/ROADMAP.md`, `.planning/REQUIREMENTS.md`, `.planning/STATE.md`, `.planning/config.json`, `.planning/wiki/emulator-lessons-2026-12.md`, `docs/graphics-profile.md`, `docs/tile-profile.md`, `docs/qualification.md` (Phase 31 delta), `src/core.c` (1–140, 340–470, 479–560, 660–701, 900–944, 1130–1179, 1180–1540), `src/vdp2.c`, `src/vdp2.h`, `include/virtuasaturn/core.h` (195–265, 360–424), `tests/graphics_profile_contract.c`, `tests/tile_plane_contract.c`, `tests/profile6_contract.c` (unknown-id list).

**URLs fetched (Sega manual, infochunk archive):** VDP1 `p02_11`, `p05_10`, `p05_20`, `p06_10`, `p06_20`, `p06_30`, `p06_34`, `p06_35`, `p06_36`, `p06_40`, `p06_50`, `p06_60`; VDP2 `p09_10`, `p09_20`, `p09_21`, `p10_10`, `p11_10`, `p15_30`. One WebSearch surfaced the manual's "Character Patterns in Each Mode" sentence ("upper 4 bits represent the left pixel") and the segaretro PDF identity; the nibble rule is also implied by `p05_10` Figure 5.1.

**Label audit:** the seven decisions, the bank/PR/CRAM chain, the tie order and the code/end/ECD/SPD rules are [S]. The chosen `SPCTL=0x0000`, the PR/CC-zero admission, the tile marker bit, the live-sprite/trigger-tile sampling split, the SPD=1 refusal, the one-read-per-pixel charge and the `EWDR=0x0000` pin are [I] model policy. No build, test, app, hardware or protected asset was used. Confidence HIGH for the quoted manual facts; MEDIUM for the model-policy choices.
