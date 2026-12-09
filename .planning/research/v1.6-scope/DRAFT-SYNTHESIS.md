# v1.6 draft synthesis — tile background plane (for adversarial review)

**Prepared:** 2026-12-09. Inputs: ROUTE-COMPARISON.md, VDP2-TILE-SOURCE.md, INTEGRATION.md, VERIFICATION-DESIGN.md, ROADMAP-HORIZONS.md. Labels [S]/[O]/[I]/[U]. Read-only; no build, test or app ran. This is a draft, not an owner-approved scope.

## Recommendation

[I] **v1.6 = Colour RAM and 16-colour tile background plane**, headless-only, Phases 28-31.

- Phase 28 — Boundary, research gate and debt. Close v1.5 WARNING-2 (installed interrupt validator synthetic negative control). Mitigate WARNING-1 by registering new tests without UNIX/TARGET guards; do not claim it closed. Pin the 16-colour cell-mode cycle tuple and the exact pattern-name-table (PNT) bit layout from the PDF scan; if unresolved, record the chosen values as model policy with citations. Stand up the CRAM window (0x05F00000/0x25F00000), CRAM state and admission matrix, with refusal assertions on all existing profiles.
- Phase 29 — Cell plane decode and composition. CHCTLA cell/16-colour/1x1, PLSZ 1x1, MPOFN/MPABN0 minimal, PNCN0, CRAOFA=0, PRINA, scroll/increments, N0TPON=0 transparency, 4bpp 8x8 cell, palette*16+dot, mode-0 mirror, priority against the existing sprite path, atomic frame publication and last-good retention.
- Phase 30 — Original guest and literal oracles. Original assembly guest writes CRAM, characters, PNT and the register tuple, then FBCR 1->2->3; a public-API C contract advances in <=4096-tick chunks and asserts the literal pixel/priority/scroll table; an independent Python cell-plane oracle with a mutating self-check.
- Phase 31 — Proof and closure. Copy-tree mutant ladder (14 mutants), installed graphics consumer tile branch with positive/wrong-pixel/wrong-priority controls, preservation of profiles 1-6, final headless and focused sanitizer gates, qualification record.

## The two unresolved material choices

### A. Profile shape

| Option | What | Pros | Cons |
|---|---|---|---|
| A1 (route researcher) | Admit the tile tuple inside profile 6 | No new profile/name; VBlank pacing; smallest id surface | Turns profile 6's exact-match admission into a mode-keyed matrix; profile 6 becomes the everything-profile; its metadata grows |
| A2 (integration researcher) | New profile 7 built on profile 4 | Smallest preservation matrix; clean separation | Ignores the just-delivered interrupt/raster seam; scroll paces on counted delays and is likely repaced |
| A3 (synthesis candidate) | New profile 7 built on profile 6 | Preserves 1-6 byte-identical; keeps one profile per capability bundle; VBlank-paced scroll; no restructuring of profile-6 admission | New one-way name needs owner acceptance; profile-7 preservation matrix includes SCU/raster/interrupt paths |

[I] Recommend **A3**. It is the only option that satisfies all three constraints at once: preserve 1-6, use the raster for pacing, and avoid rewriting profile-6 admission. The one-way name is a recorded owner decision, not an implementation detail.

### B. PNT bit layout

[O] INTEGRATION and VERIFICATION assume palette at bits 22-16, character at 14-0, V-flip at 31 and H-flip at 30 of a 32-bit two-word name. [S] VDP2-TILE-SOURCE reads the 16-colour 1-word form as bits 15-12 = P[3:0], bit 11 = V, bit 10 = H, bits 9-0 = C[9:0], with an auxiliary word holding PR, CC, P[6:4], C[14:10]. These cannot both be right. [I] The oracle table must not be written until Phase 28 re-reads the PDF scan (Table 4.6 / Fig. 4.5) and records one cited layout. The minimal scene should use the 1-word form (PNCN0 selects it) to avoid the two-word ambiguity entirely; two-word names become an explicit exclusion.

## Source facts to carry (R5, HIGH unless noted)

- [S] CHCTLA N0CHCN bits 6-4 = 000 for 16 colours; N0BMEN bit 1 = 0 for cell; N0CHSZ bit 0 = 0 for 1x1 cell (8x8 dots).
- [S] CRAM 4 KB = 2048 x 16-bit at 0x05F00000; mode 0 = 1024 colours, entry bit 15=CC, 14-10=B, 9-5=G, 4-0=R; mode 0 mirrors the first half.
- [S] 4bpp cell = 32 bytes, 16 words, row-major, high nibble leftmost (MEDIUM: converted figure).
- [S] 4bpp CRAM index = 7-bit palette (PNT P[3:0] + PNCN0 P[6:4]) + 4-bit dot; CRAOFA adds 3-bit offset x 200H.
- [S] Dot code 0 transparent when BGON N0TPON=0; PRINA 0 = transparent, larger wins.
- [S] Cycle counts: 16-colour at 1x = 1 character read; PN read = 1 at 1x. Candidate tuple 04EF/FFFF (T0 PN, T1 CG, T2 CPU, T3 NA); 44EF has no PN read and is wrong for tile.
- [U] Table 3.4 timing limits, character-number x20H unit, PNT base formula, CRAM mirror on hardware, VRAM-B relevance.

## Requirements sketch (to be made atomic)

CRAM-01..03: CRAM window/state/mode-0 mirror; word/long only, byte refused; power-on zero.
TILE-01..04: cell-mode admission (CHCTLA/PLSZ/PNCN0/MPOFN/MPABN0/CRAOFA); 4bpp cell decode; palette lookup and transparency; integer scroll and 1x1 wrap.
COMP-01..02: priority against sprites (tie/zero); atomic frame publication and last-good retention.
PROF-01..02: profile 7 metadata/feature query; profiles 1-6 byte-identical and new offsets refused.
GUEST-01..02: original assembly guest reaches the literal frame; additive compiled-C guest optional.
QUAL-01..03: independent Python oracle; 14-mutant ladder; installed consumer tile branch; final gates and qualification.
DEBT-01: WARNING-2 closed; WARNING-1 mitigated only.

## Exclusions (explicit)

Indexed-colour sprites and VDP1 command-list changes (v1.7); 8bpp/256-colour, 16bpp/2048-colour, 16bpp RGB, 32bpp; 2x2 cell; 2-word PNT names; rotation, line scroll, special priority, colour calculation, colour offset, windowing; CRAM modes 1-3; VBlank/hardware timing claims; native/AppKit; audio in profile 7; retail/firmware boot; any new dependency or protected asset.

## Conditions

1. No time, size or tick bound raised. Headless 300 s deadline; copy 262,144 B with ~41 KB free; 46 -> ~50 test literal updated deliberately.
2. Profiles 1-6 byte-identical; every new offset and branch gated on profile 7.
3. `appkit_host.m` untouched; no native authority requested.
4. Phase 28 is a research gate: no oracle or requirement freezes before the cycle tuple and PNT layout are cited, or explicitly labelled model policy.
5. The cell/palette/priority/scroll rules are timing-independent and survive any later timing model; that is the milestone's durable value.

## Strongest case against

[I] This is a third synthetic graphics slice on a machine that still cannot run ordinary Saturn software; profile 7 is not host-admitted, so the payoff is a headless frame dump; the PNT layout is already contested between two researchers; and the mutant ladder proves sensitivity to imagined mutations, not correctness. Counter: it is the cheapest credible step that adds observable content with literal-table oracles, builds the CRAM seam that indexed sprites need, and uses the interrupt/raster seam just delivered.

## Questions for the adversarial reviewer

1. Is A3 (profile 7 on 6) actually better than A1 (extend 6) and A2 (profile 7 on 4)? Check the preservation and admission claims against the source.
2. Does the PNT contradiction invalidate the oracle design, or is the 1-word minimal scene enough to sidestep it?
3. Are the requirement sketches atomic and each owned by a mutant/oracle?
4. Is WARNING-1 correctly left open, and WARNING-2 correctly closed here?
5. Are the budget projections (50 tests, ~15-18 s plain, ~30-36 s sanitized, ~232 KB copy) plausible and inside bounds?
6. What owner decisions are genuinely open versus decidable now?
