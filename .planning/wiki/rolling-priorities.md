# Rolling priorities (recommendations, not commitments)

**Status:** updated 2026-12-09. v1.6 scope is owner-approved; its roadmap is approved separately. Everything after v1.6 is a researched recommendation; each future milestone gets a fresh scope per the [protocol](milestone-scoping-protocol.md) and owner approval. Ratings 1-5 (risk: 5 = highest), from the v1.6 research and not calibrated across agents.

| Horizon | Candidate | Value / Verif. / Risk | Why this slot | Change trigger |
|---|---|---|---|---|
| **Immediate (v1.6)** | Colour RAM and tile background plane: CRAM + 16-colour cell NBG0 + scroll under RGB sprites, headless | 4 / 3 / 3 | Adds observable content with literal-table oracles and builds the CRAM seam indexed sprites need; uses the v1.5 raster for VBlank-paced scroll; folds v1.5 debt | A source contradicts the cell tuple or PNT form; owner wants visible progress first |
| **Near (v1.7)** | Indexed-colour sprites, per-dot priority, command-list control | 3 / 4 / 3 | Shares the CRAM seam; per-dot priority only becomes observable once the tile plane exists | After v1.6; a source contradicting tie order or flip anchor |
| **Near (v1.8)** | VDP2 second plane / rotation | 3 / 3 / 3 | Extends the same seam; medium timing risk | A primary source or authorized hardware evidence for rotation sampling |
| **Near alt (v1.8)** | Profile-6 host admission (headless/installed half) | 4 / 3 / 2 | Makes existing CPU/interrupt/graphics work observable; AppKit half owner-gated | Owner grants native authority |
| **Mid** | Deterministic timing model: cycle/state, cache, on-chip peripherals, address errors, SCU DMA | 4 / 2 / 4 | Strengthens every later device claim; no hardware oracle, so model-only | A primary cycle table or authorized hardware evidence |
| **Mid** | 68000 sound CPU + driver-style audio; SCSP DSP/FM/LFO | 3 now / 4 long / 2 / 5 | Weakest oracle; needs timing, a rights review and a driver protocol | A primary driver protocol; a licensed hardware-referenced 68K suite |
| **Mid** | Boot/media Tier 0 (authored disc, area code, open HLE boot) | 2 / 2 / 4 | Weak oracle on the most rights-exposed surface | Owner call on hardware-ID string; a lawful firmware-free boot route |
| **Mid** | Host breadth and performance baseline | 3 / 3 / 3 | Orthogonal; needs a second host | Owner provides a second host; canonical bound pressure |
| **Long (owner-gated)** | CD block and backup memory; retail boot and compatibility; hardware timing qualification; LibFuturo adoption; license/visibility/publication/release; paid services/hosted CI | n/a | Explicit stops in [AUTONOMY.md](../AUTONOMY.md) | Owner supplies authority, hardware, files or budget |
| **Standing** | Check budgets: plain headless 10.195 s / 46 tests (300 s deadline), headless sanitizer 17.936 s, installed copy 221,024 of 262,144 B, tracer builder 51,459 of 65,536 B | n/a | Consolidate before raising a bound | Every milestone closeout |

## Ordering rationale [I]

v1.6 is graphics because it is the most headless-visible slice, builds the CRAM seam the next two routes reuse, and finally spends the v1.5 raster on VBlank-paced scroll. Indexed sprites follow because they share CRAM. The second plane/rotation extends the seam. Timing and 68K audio wait because their oracles are weakest and they depend on the graphics/interrupt seams. Boot waits on rights and oracle strength. Long items need authority the project does not have.

## Provenance

[v1.6 scope synthesis](../research/v1.6-scope/SUMMARY.md), [route comparison](../research/v1.6-scope/ROUTE-COMPARISON.md), [adversarial review](../research/v1.6-scope/ADVERSARIAL.md), [horizons](../research/v1.6-scope/ROADMAP-HORIZONS.md), [takeaways](route-takeaways-2026-12-v1.6.md) (2026-12-09). Budget figures are from the local non-canonical headless records and the Phase 27 closeout. MEDIUM-HIGH confidence; no build or test ran during scoping.
