# v1.3 route candidate: Graphics breadth (VDP1/VDP2 beyond v1.2)

**Researched:** 2026-11-23. **Status:** scoping input only; no milestone started, nothing authorized.
**Labels:** [SF] source fact (archived Sega manual); [PO] project observation (repo read, nothing run);
[INF] inference/recommendation. V1/V2 = `https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/` and `.../vdp2/hon/`.
Manual pages were read via a summarizing fetch tool; figures/bit diagrams were often not captured (see section 4).

## 1. Smallest credible slice: "indexed-color VDP1 lists"

**Pick = palette sprites through VDP2 Color RAM (CRAM) + VDP1 list control.** Everything else in the
route is deferred or excluded. Ranking (value to real Saturn software vs. ability to get an independent oracle):

| Sub-feature | Value | Oracle quality | Verdict |
|---|---|---|---|
| CRAM mode 0 + VDP1 4bpp/8bpp bank sprites + VDP2 palette-dot resolve + per-dot priority bit | High (palette art is ubiquitous) | Good: table lookups; manual worked example | **In** |
| List control: CMDLINK jump/call/return/skip, system/user clip, local coordinate, flip | Med-High (every real command table starts with clip/local) | Good: draw order and clip edges are literal pixels | **In** |
| VDP2 cell-mode NBG (pattern names, tiles, palette, 2nd plane) | Very high | Medium: many registers; cycle-pattern gaps | Defer: natural v1.4 follow-on |
| RBG0 rotation | Medium | Medium-low (fixed-point rounding) | Defer |
| Scaled sprite, polygon, line, distorted sprite | High visually | **Poor**: no pixel-exact rule in manual | Exclude |
| Color calc/blend, shadow, Gouraud, mesh | Medium | **Poor**: no arithmetic/rounding in manual | Exclude |

- [SF] V2 p09_10: 16-bit sprite type 0 = PR1-0, CC2-0, DC10-0; MSB 1 = RGB, 0 = palette; palette dots force the top
  field (PR1) to 0; RGB dots use priority register 0 (V2 p09_20). Palette dot + sprite offset (CRAOFB) addresses CRAM (V2 p10_10).
- [SF] V1 p06_36/p06_40: color modes 000 4bpp bank, 001 4bpp LUT, 010-100 8bpp banks, 101 RGB; bank is added to the
  pixel code and written as-is (manual example: bank 1230H + pixel DH = 123DH). End code F/FF/7FFF; second end code ends a row (V1 p06_34).
- [SF] V2 p03_40/p01_20: CRAM is 2K words; mode 0 = RGB555/1024 colors with writes mirrored to the second half; CPU access
  word/long only, no byte. V2 p10_10: offset = reg x 200H in modes 0/1.
- [SF] V1 p06_10/p06_20/p09_10: JP modes jump/skip x next/assign/call/return; CMDLINK = address/8; one call level; call
  inside a subroutine and return in the main list are prohibited; no loop-protection text.
- [SF] V1 p07_10/20/30/p06_70: system clip code 1001 (lower-right only, upper-left fixed 0,0, edge inclusive), user clip 1000
  (inside/outside, within system clip), local coordinate 1010; coordinates 16-bit signed, -1024..1023, sign-extended from bit 10.
- [SF, negative] V1 p07_50/60/70: scaled/distorted/polygon pages give only qualitative text and degenerate cases (A=C = 1 pixel);
  no texel-to-pixel or edge rule. V2 p12_11 gives ratio steps (31:1..0:32) but no formula/rounding. V2 p03_35 is silent on
  unallocated VRAM cycle slots. [INF] These three gaps make the excluded rows unverifiable from primary sources alone.
- [PO] Profile 4 admits only CMDCTRL 0000/8000, JP=0, CMDPMOD=0028 (RGB mode 5), nonnegative in-surface coordinates,
  SPCTL=0020 (type 0, mixed RGB/palette), PRISA=0002, PRINA=0001, CCCTL=0; a nonzero sprite word without bit 15 faults.
  There is no CRAM storage, no CRAM bus window, and the VDP2 register write list is an exact allow-list.
- [INF] Because the admitted SPCTL tuple is already type 0 mixed mode, palette decode extends the existing tuple rather than
  inventing one. Type 0 palette dots keep only PR0, so bit 14 picks PRISA register 0 vs 1: a per-dot sprite/NBG0 priority test.
- [INF] Output stays 320x224 RGB555 through `vs_instance_copy_video_frame`, so no public frame API or AppKit host change is needed.

## 2. Testable outcomes and independent oracles (IDs provisional)

| ID | Outcome | Independent oracle |
|---|---|---|
| IDX-01 | Guest word/long access to CRAM window; byte access refused; reset/reload clears; RAMCTL/CRAOFB admitted subset | Manual access rules; guest-report literals plus public memory reads |
| IDX-02 | 4bpp and 8bpp bank sprites write `bank|pixel` framebuffer words; code 0 transparent unless SPD; end codes per mode | Manual example 1230H+DH=123DH and hand-computed rows; no renderer-derived data |
| IDX-03 | VDP2 resolves palette sprite words via CRAM + sprite offset to RGB555 beside unchanged RGB sprites and NBG0 | Hand-authored CRAM table and expected 15-bit pixels |
| IDX-04 | Rewriting CRAM between transactions recolors without redrawing VDP1 (palette cycling) | Two literal frames; same VDP1 surface bytes |
| IDX-05 | Sprite-dot PR bit selects PRISA register 0/1 against NBG0 priority per pixel | Literal pixels at overlap coordinates |
| LIST-01 | Jump assign/call/return/skip traverse in documented order; prohibited call/return and link cycles fault within existing record caps | Draw-order via overlap pixels; record counters; typed fault |
| LIST-02 | System/user clip and local coordinate clip and offset later commands; edges inclusive; negative coordinates admitted | Row-end/edge pixel literals |
| LIST-03 | Normal-sprite flip bits mirror the pattern | Mirrored literal rows |
| PRES-01 | Profile 1-4 behavior unchanged; profile-4 palette-word fault retained | Existing preservation map (docs/graphics-profile.md) reused |
| PLAY-01 | Distinct original guest uses subroutine lists, clip, palette cycling, input, ending and replay; chunk/irregular-partition invariance | Literal state/pixel schedule as in `original_graphics_game` |
| QUAL-01 | Installed/relocated consumer reproduces diagnostic and guest; canonical native/sanitizer pass within deadline | Existing installed-consumer process controls |

## 3. Plausible phase sequence (15-18; 17 and 18 can merge for a 3-phase plan)

1. **15 Indexed profile + CRAM seam.** Admission matrix and preservation table; CRAM storage/bus; independent CRAM vectors; baseline diagnostic entry.
2. **16 VDP1 list control.** Link/skip/call/return, clips, local coordinates, signed coordinates, flips; typed faults and work accounting.
3. **17 Indexed sprites + composition.** Banked 4/8bpp decode, transparency/end codes, CRAM resolve, per-dot priority, palette animation, RGB regression.
4. **18 Play + qualification.** Original palette-cycling guest, installed consumer reuse, canonical budget rebalancing.

## 4. Prerequisites and unknowns (resolve in Phase 15 discussion; none blocks scoping)

- **Profile identity:** [INF] a new profile 5 (shared implementation) is safer than relaxing profile 4's documented fault; v1.2's own rule requires a preservation table.
- **Bit-exact fields not captured by the fetch:** CRAOFB sprite field position (bits 6-4 at 1800E6H reported), SPCTL layout, PRISA/PRISB register 1 position; re-read figures V2 p15_30/p09_21.
- **Equal-priority tie order** between sprite and NBG0; priority 0 meaning; CRAM mode-0 mirror/power-on contents (synthetic zero policy needed).
- **Coordinate policy:** v1.2 rejects negative/out-of-surface coordinates; clipping replaces that fault only in the new profile. The flip anchor corner is not stated (V1 p07_40) [INF: A stays upper-left, pattern read mirrored].
- **Scope of LUT mode (001) and 6/7-bit modes:** recommend 4bpp bank + 8bpp 256 bank first, LUT optional. 8bpp framebuffer (TVMR) stays excluded.
- **Clip modes:** user-clip outside mode and pre-clipping bits: recommend admitting inside mode only.

## 5. Rights, dependency and cost risks

- **Rights [PO/SF]:** no new protected input; palettes, patterns and guests are original. Sega pages stay cited, not reproduced; existing reproduction notice and no-grant stance unchanged.
  Community hardware test ROMs (e.g. "sstests" mentioned in Saturn FPGA changelogs) have unknown license/provenance: do not depend on them.
- **Dependency:** none added; C17 only. Emulator write-ups are non-authoritative; one developer note (segasaturnshiro.com, 2026-05-15) says quad rasterization still shows one-pixel edge differences between implementations, supporting exclusion of polygons/distorted sprites.
- **Cost [PO]:** canonical check has a 58 s deadline; last native/sanitizer runs were 37.7/50.4 s and a rebuild once hit the bound. Four new fixtures built twice plus contracts will not fit unchanged: budget consolidation (reuse one runner, drop duplicate builds) is a Phase 18 requirement, and raising the deadline would be a visible project-policy change.
- **Code fit [PO]:** `src/core.c` is one 1606-line translation unit; the VDP1 engine is one job state machine. List control adds return address, clip, and local-coordinate state; consider a bounded internal split of the graphics engine as part of Phase 15/16, not a rewrite.
- **Effort [INF]:** medium, smaller than v1.2 (no new lifecycle) but touches registers, bus, engine, composition, public info and every preservation test.

## 6. Strongest argument against choosing this route now

v1.2 just spent a whole milestone on the same two chips, and this slice is again synthetic breadth on a direct-load profile with a hand-picked register tuple. It moves no closer to running real Saturn software, which needs VBlank/interrupt timing, SCU behavior, boot media (rights-blocked) and audio; each of those will reshape the synthetic one-unit-per-tick device scheduler, so cadence and admission code written now may be partly rewritten. It adds more admitted-tuple tables, fixtures and test seconds to a check already near its deadline, while the visibly impressive features (scaling, polygons, blending) are exactly the ones primary sources cannot verify. Palette and list control are credible but low-glamour; if the owner wants visible progress, audio (the missing output channel) or an interrupt/timing route may deliver more per unit of risk. Counterpoint [INF]: this route is the lowest-risk way to keep adding verified device behavior with zero rights/hardware stops.

## 7. Ratings and confidence (1-5; risk: 5 = riskiest)

| Dimension | Recommended slice | Whole route as phrased (scaling/polygons/blend/rotation) |
|---|---|---|
| User value | 3 (moderate now; high for later real content) | 4 |
| Verifiability | 4 (lists 5; priority ties/CRAM details 3) | 2 |
| Risk | 2 | 4 |
| Fit with architecture | 4 (extends admitted tuple, same RGB555 API) | 3 |

**Confidence: MEDIUM.** HIGH that scaled/distorted/blend lack source oracles (three manual pages checked). MEDIUM-HIGH on slice contents (archived-manual text, figures partly unseen). MEDIUM on effort and CI-budget impact (no build run, per instruction).

## Sources

V1 p06_10, p06_20, p06_34, p06_36, p06_40, p06_70, p07_10, p07_20, p07_30, p07_40, p07_50, p07_60, p07_70, p09_10; V2 p01_20, p03_35, p03_40, p09_10, p09_20, p10_10, p12_11, p15_20
(archived Sega documents, historical, no rights grant). Repo: `docs/graphics-profile.md`, `include/virtuasaturn/core.h`, `src/core.c`, `scripts/check.py`, `.planning/RETROSPECTIVE.md`.
Non-authoritative: https://www.segasaturnshiro.com/2026/05/15/yaba-sanshiro-rewrites-vdp1-core-to-improve-rendering/
