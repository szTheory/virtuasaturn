# Requirements: VirtuaSaturn v1.6

**Defined:** 2026-12-09
**Core Value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Milestone:** v1.6 Colour RAM and tile background plane (headless-only)

## v1 Requirements

### Colour RAM

- [x] **CRAM-01**: Profile 7 maps colour RAM at `0x05F00000`/`0x25F00000`; word and longword access are admitted, and a byte or misaligned access is a typed fault that changes no state.
- [x] **CRAM-02**: Colour RAM is 2048 x 16-bit, zero after reset and direct load; in mode 0 a first-half write is mirrored into the second half and the mirror is visible on read-back.
- [x] **CRAM-03**: A colour-RAM entry decodes as CC/B/G/R and palette lookup is `palette * 16 + dot` with a 7-bit palette and 4-bit dot; dot 0 is transparent when `N0TPON` is 0.

### Tile background plane

- [x] **TILE-01**: Profile 7 admits only the CHCTLA cell/16-colour/1x1 value; any other active value is a `GRAPHICS_CONFIGURATION` fault before frame publication.
- [x] **TILE-02**: Profile 7 admits only the pinned PLSZ, MPOFN, MPABN0, PNCN0 and CRAOFA values; an unsupported value is refused atomically with no partial commit.
- [x] **TILE-03**: A 4bpp cell decodes as 32 bytes, 16 words, row-major, with the high nibble leftmost, and the character address is character number x 0x20.
- [x] **TILE-04**: The pattern-name-table fetch uses the form pinned in Phase 28 (default one-word, PNCN0 polarity verified) with the pinned palette, flip and character fields; an inconsistent form fails its owning contract.
- [x] **TILE-05**: Integer SCX/SCY scroll and 1x1 plane wrap produce the literal scrolled pixels at the tested values.

### Composition

- [x] **COMP-01**: The tile plane composes beneath sprites at the pinned PRINA=1/PRISA=2 tuple; TVMD=0 is black and BGON bit 0 clear is transparent.
- [x] **COMP-02**: Frame publication is atomic; an unsupported tuple or out-of-range access retains the last good frame and reports the typed fault.

### Profile

- [x] **PROF-01**: Profile 7 has a public enum and a one-way name, and a `vs_vdp2_tile_profile_info`/`get` query reports its tile features and unavailable-feature mask without changing any existing struct, enum or function.
- [x] **PROF-02**: Profiles 1-6 keep their behavior; the colour-RAM window and every new register offset are refused on them; the profile-6 test that asserts profile 7 is unsupported is deliberately updated.

### Guest and oracles

- [x] **GUEST-01**: An original assembly guest writes colour RAM, character data, the pattern-name table and the register tuple, triggers FBCR 1->2->3, and reaches the literal frame through the public C contract in at most 4096-tick chunks.
- [x] **GUEST-02**: The guest advances scroll once per VBlank-IN through the production interrupt path, and two consecutive frames show the literal scroll step.
- [x] **QUAL-01**: An independent Python cell-plane oracle computes the frame from the same register and VRAM data with its own address arithmetic, and a self-check mutates one table row and requires disagreement.

### Qualification and debt

- [x] **QUAL-02**: A copy-tree mutant ladder falsifies each named tile rule with an owning assertion, and a compile failure never counts as a passing mutant.
- [x] **QUAL-03**: The installed graphics consumer gains a tile branch with a positive and a wrong-pixel control, or records an explicit de-scope if it does not fit the copy or installed-time budget.
- [x] **QUAL-04**: The final headless and focused sanitizer gates pass on the frozen source, preservation digests are recorded, and the qualification record states the unobserved boundaries.
- [x] **DEBT-01**: v1.5 WARNING-2 closes through a headless negative-control class covering all seven expected fields; WARNING-1 is mitigated by registering the new tests without UNIX/TARGET guards and is explicitly left open.

## v2 Requirements

Deferred to a later release.

- Indexed-colour sprites, per-dot priority (PRINA 0-7) and VDP1 command-list control.
- 8bpp/256-colour, 16bpp palette, 16bpp RGB and 32bpp tile modes; 2x2 cells; two-word pattern names.
- VDP2 rotation, line scroll, special priority, colour calculation, colour offset and windowing.
- Colour-RAM modes 1-3.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Per-dot priority in v1.6 | The composition path ignores priority today; deferred to v1.7 to keep the slice small |
| Native/AppKit observation | Native authority was declined on 2026-12-09; profile 7 is not host-admitted |
| Audio in profile 7 | The SCSP path is profile 5 only; adding it would enlarge the preservation matrix |
| Saturn hardware timing claims | No hardware evidence; the raster and cycle tuple are labelled model policy |
| Retail/firmware/disc boot | Rights-bearing and outside the delegated scope |
| New dependencies or protected assets | Project constraints and explicit owner stops |

## Traceability

Mapped 2026-12-09 during v1.6 roadmap creation.

| Requirement | Phase | Status |
|-------------|-------|--------|
| CRAM-01 | Phase 28 | Complete |
| CRAM-02 | Phase 28 | Complete |
| CRAM-03 | Phase 28 | Complete |
| TILE-01 | Phase 29 | Complete |
| TILE-02 | Phase 29 | Complete |
| TILE-03 | Phase 29 | Complete |
| TILE-04 | Phase 29 | Complete |
| TILE-05 | Phase 29 | Complete |
| COMP-01 | Phase 29 | Complete |
| COMP-02 | Phase 29 | Complete |
| PROF-01 | Phase 28 | Complete |
| PROF-02 | Phase 28 | Complete |
| GUEST-01 | Phase 30 | Complete |
| GUEST-02 | Phase 30 | Complete |
| QUAL-01 | Phase 30 | Complete |
| QUAL-02 | Phase 31 | Complete |
| QUAL-03 | Phase 31 | Complete |
| QUAL-04 | Phase 31 | Complete |
| DEBT-01 | Phase 28 | Complete |

**Coverage:**
- v1 requirements: 19 total
- Mapped to phases: 19
- Unmapped: 0

---
*Requirements defined: 2026-12-09*
*Last updated: 2026-12-09 after v1.6 roadmap creation (all 19 requirements mapped)*
