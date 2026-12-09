# v1.6 scope synthesis — Colour RAM and tile background plane

**Prepared:** 2026-12-09 | **Status:** owner-approved scope (2026-12-09); roadmap approval is separate. Headless-only. Labels [S] source fact, [O] repo observation, [I] inference, [U] unknown. No build, test or app ran during scoping.

## Owner decisions (2026-12-09)

1. **Route:** tile background plane (CRAM + 16-colour cell NBG0 + scroll).
2. **Profile:** new profile 7 built on profile 6 (full CPU, interrupts, raster, graphics bitmap path, plus the tile plane). New one-way name accepted with the milestone.
3. **Priority:** deferred to v1.7. The tile plane stays strictly under sprites at the pinned PRINA=1/PRISA=2 tuple; per-dot priority and PRINA 0-7 admission are out of scope.
4. **Cycle tuple fallback:** if Phase 28 cannot pin the 16-colour cell tuple from the manual, use 04EF/FFFF as labelled model policy; 44EF is never a fallback for tile mode.

## Goal

Add colour RAM and a 16-colour cell-mode NBG0 background plane beneath the existing RGB sprites, headless, with literal-table oracles, and use the v1.5 raster to advance scroll once per VBlank-IN. Profiles 1-6 keep their behavior; profile 7 is the new capability profile.

## What changes in the machine

- [O] No CRAM state or bus window exists today. Add 2048 x 16-bit CRAM at `0x05F00000`/`0x25F00000`, zero on reset/load, word/long only, mode-0 first-half write mirror.
- [O] VDP2 admission is an exact per-profile tuple list (`src/core.c`). Profile 7 gets its own tuple; profiles 1-6 keep theirs.
- [O] NBG0 is bitmap-only today (CHCTLA=0032, BGON=0101). Profile 7 admits the cell tuple (CHCTLA=0000, PLSZ=0000, MPOFN=0000, MPABN0=0000, PNCN0 per the pinned form, CRAOFA=0, PRINA=0001) and a cell renderer.
- [I] New `src/vdp2.c`/`.h` seam owns CRAM, latched tile configuration, admission helpers and a pure tile sampler; `core.c` keeps VRAM, registers, windows and composition. CMake plus the white-box test includes change mechanically.
- [O] Profile 7 is built on profile 6 by extending the profile predicates and the `vs_profile_get` name/machine ternaries; `tests/profile6_contract.c` asserts profile 7 is unsupported today and must be deliberately updated. This is not free inheritance.
- [I] Public API: append enum 7 and a new `vs_vdp2_tile_profile_info`/`get` query with an unavailable-feature mask; no existing struct, enum or function changes.

## Source facts to carry

- [S] CHCTLA `N0CHCN` bits 6-4 = 000 (16 colours), `N0BMEN` bit 1 = 0 (cell), `N0CHSZ` bit 0 = 0 (1x1 cell, 8x8 dots).
- [S] CRAM 4 KB = 2048 x 16-bit; mode 0 = 1024 colours; entry bit 15=CC, 14-10=B, 9-5=G, 4-0=R; mode 0 mirrors the first half.
- [S] 4bpp cell = 32 bytes, 16 words, row-major, high nibble leftmost (MEDIUM: converted figure).
- [S] CRAM index = 7-bit palette (PNT P[3:0] + PNCN0 P[6:4]) + 4-bit dot; CRAOFA adds a 3-bit offset x 200H.
- [S] Dot code 0 / palette entry 0 transparent when BGON `N0TPON`=0; PRINA 0 = transparent; larger wins (priority itself deferred).
- [S] 16-colour at 1x = 1 character read; PN read = 1 at 1x. Candidate cycle tuple 04EF/FFFF (T0 PN, T1 CG, T2 CPU, T3 NA). 44EF has no PN read and is wrong for tile.
- [U] Table 3.4 timing limits, character-number x20H unit, PNT base formula, CRAM mirror on hardware, VRAM-B relevance, PNCN0 polarity, PNT 1-word vs 2-word layout.

## Phase shape (4 phases, 28-31)

- **Phase 28 — Boundary, research gate and CRAM seam.** Close WARNING-2 headlessly; mitigate WARNING-1 without claiming closure; pin the cycle tuple, PNT form and register values from the PDF scan or label them model policy; add the CRAM window/state/admission with refusal assertions on profiles 1-6.
- **Phase 29 — Cell plane decode and composition.** CHCTLA/PLSZ/MPOFN/MPABN0/PNCN0/CRAOFA admission, 4bpp cell decode, palette lookup, transparency, integer scroll/wrap, composition under sprites, atomic publication and last-good retention.
- **Phase 30 — Original guest and literal oracles.** Original assembly guest writes CRAM, characters, PNT and the register tuple, advances scroll once per VBlank-IN through the production interrupt path, and reaches the literal frame through a public-API C contract in <=4096-tick chunks; independent Python oracle with a mutating self-check.
- **Phase 31 — Proof and closure.** Copy-tree mutant ladder, installed graphics consumer tile branch (if it fits), preservation digests, final headless and focused sanitizer gates, qualification record.

## Requirements (atomic, to be written into REQUIREMENTS.md)

- **CRAM-01:** Profile 7 maps CRAM at `0x05F00000`/`0x25F00000`; word/long only; byte or misaligned access is a typed fault with no state change.
- **CRAM-02:** CRAM is 2048 x 16-bit, zero on reset and load; mode 0 mirrors a first-half write into the second half on read-back.
- **CRAM-03:** CRAM entries decode as CC/B/G/R and palette lookup is `palette * 16 + dot` with a 7-bit palette and 4-bit dot; dot 0 is transparent when N0TPON=0.
- **TILE-01:** CHCTLA admits only the cell/16-colour/1x1 value for profile 7; other values are `GRAPHICS_CONFIGURATION` faults before publication.
- **TILE-02:** PLSZ, MPOFN, MPABN0, PNCN0 and CRAOFA admit only the pinned minimal values; unsupported values are refused with no partial commit.
- **TILE-03:** A 4bpp cell decodes as 32 bytes, 16 words, row-major, high nibble leftmost; character address is character number x 0x20.
- **TILE-04:** The PNT fetch uses the form pinned in Phase 28 (default 1-word, PNCN0 polarity verified) with the pinned palette, flip and character fields; an inconsistent form fails its owning contract.
- **TILE-05:** Integer SCX/SCY scroll and 1x1 plane wrap produce the literal scrolled pixels at the tested values.
- **COMP-01:** The tile plane composes beneath sprites at PRINA=1/PRISA=2; TVMD=0 is black; BGON bit 0 clear is transparent.
- **COMP-02:** Frame publication is atomic; an unsupported tuple or out-of-range access retains the last good frame and reports the typed fault.
- **PROF-01:** Profile 7 has a public enum and one-way name, and a `vs_vdp2_tile_profile_info`/`get` query reports its tile features and unavailable mask without changing existing structs.
- **PROF-02:** Profiles 1-6 keep their behavior; the CRAM window and new offsets are refused on them; the profile-6 test that asserts profile 7 is unsupported is deliberately updated.
- **GUEST-01:** An original assembly guest writes CRAM, characters, PNT and the register tuple, triggers FBCR 1->2->3, and reaches the literal frame through the public C contract in <=4096-tick chunks.
- **GUEST-02:** The guest advances scroll once per VBlank-IN through the production interrupt path, and two consecutive frames show the literal scroll step.
- **QUAL-01:** An independent Python cell-plane oracle computes the frame from the same data with its own address arithmetic, and a self-check mutates one table row and requires disagreement.
- **QUAL-02:** A copy-tree mutant ladder falsifies each named rule with an owning assertion; a compile failure never counts.
- **QUAL-03:** The installed graphics consumer gains a tile branch with a positive and a wrong-pixel control, or records an explicit de-scope if it does not fit the copy or time budget.
- **QUAL-04:** The final headless and focused sanitizer gates pass on the frozen source, preservation digests are recorded, and the qualification record states the unobserved boundaries.
- **DEBT-01:** WARNING-2 closes through a headless negative-control class covering all seven expected fields; WARNING-1 is mitigated (new tests registered without UNIX/TARGET guards) and explicitly left open.

## Exclusions

Indexed-colour sprites, per-dot priority, PRINA 0-7 and VDP1 command-list changes (v1.7); 8bpp/256-colour, 16bpp palette, 16bpp RGB and 32bpp; 2x2 cells; 2-word PNT names; rotation, line scroll, special priority, colour calculation, colour offset and windowing; CRAM modes 1-3; native/AppKit; audio in profile 7; Saturn hardware timing; retail/firmware/disc boot; any new dependency or protected asset.

## Conditions

1. No time, size or tick-cap bound raised. The headless test-count literal is deliberately updated 46 -> 50 (four new tests); the 300 s headless deadline is unchanged.
2. Profiles 1-6 byte-identical except the deliberate `profile6_contract` update that makes profile 7 supported.
3. `appkit_host.m` untouched; no native authority requested.
4. Phase 28 is a research gate: no oracle or requirement freezes before the cycle tuple, PNT form and register values are cited or labelled model policy.
5. The installed tile branch is conditional: measure the copy payload (~28-30 KB projected free) and installed time before committing; de-scope with a record if it does not fit.
6. The cell/palette/scroll rules are timing-independent and survive any later timing model; that is the durable value.

## Strongest case against

[I] A third synthetic graphics slice on a machine that still cannot run ordinary Saturn software; profile 7 is not host-admitted, so the payoff is a headless frame dump; the PNT layout and cycle tuple are contested; and the mutant ladder proves sensitivity to imagined mutations, not correctness. Counter: it adds observable content with literal-table oracles, builds the CRAM seam indexed sprites need, and finally uses the interrupt/raster seam.

## Provenance

[ROUTE-COMPARISON.md](ROUTE-COMPARISON.md), [VDP2-TILE-SOURCE.md](VDP2-TILE-SOURCE.md), [INTEGRATION.md](INTEGRATION.md), [VERIFICATION-DESIGN.md](VERIFICATION-DESIGN.md), [ROADMAP-HORIZONS.md](ROADMAP-HORIZONS.md), [DRAFT-SYNTHESIS.md](DRAFT-SYNTHESIS.md), [ADVERSARIAL.md](ADVERSARIAL.md). Repo at HEAD `448f2a0`; owner answers 2026-12-09. Confidence MEDIUM-HIGH; primary-source claims are as recorded by the VDP2 HTML read and the Phase 19/20 PDF recheck, not re-fetched.
