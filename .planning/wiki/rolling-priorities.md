# Rolling priorities (recommendations, not commitments)

**Status:** updated 2026-12-08. v1.5 is the owner-approved milestone. Everything after it is a researched recommendation; each future milestone gets a fresh scope per the [protocol](milestone-scoping-protocol.md) and owner approval. Ratings are 1-5 (risk: 5 = highest), each given by a different researcher and not calibrated against each other.

| Horizon | Candidate | Value / Verif. / Risk | Why this slot | Change trigger |
|---|---|---|---|---|
| **Now (v1.5)** | Interrupts: synthetic raster, SCU IMS/IST, VBlank/HBlank/Timer 0, acceptance, SLEEP wake | 4 / 4 / 2 | v1.4 delivered the ISA, exceptions and seam; v1.4's approval conditioned interrupts next | A source contradicting clear-on-acceptance; owner wants visible progress first |
| **Next** | Tile background plane: colour RAM plus 16-colour cell NBG0 under RGB sprites | 4 / 3 / 3 | Most visible headless route; literal-pixel oracles; would be repaced once interrupts arrive | Owner wants app-visible progress and grants native authority |
| **Near** | Indexed-colour sprites, per-dot priority, command-list control | 3 / 4 / 3 | Shares the tile plane's colour RAM seam; smallest visible delta | After the tile plane |
| **Mid** | 68000 sound CPU and driver-style audio; SCSP DSP/FM/LFO | 3 now / 4 long / 2 / 5 | Needs interrupts and timing, plus a rights review for tools and vectors | After v1.5 |
| **Mid** | Rotation, SCU DMA, address errors, on-chip peripherals, cache, cycle timing | not rated | No checkable contention model reached | A primary source or owner-authorized hardware evidence |
| **Mid** | Boot and media Tier 0 (authored disc, area code, open HLE boot) | 2 / 2 / 4 | Weak oracle; not real Saturn boot | Owner call on hardware-ID string in fixtures |
| **Parked** | Outside SH-2 test programs; second local platform; performance baseline | n/a | J-core tests: partial coverage, report port needed, possible licence lineage | A clearly licensed, hardware-referenced suite; a licence decision |
| **Long (owner-gated)** | CD block and backup memory, retail boot, compatibility, hardware timing, LibFuturo adoption, license/publication/release, paid services | n/a | Explicit stops in [AUTONOMY.md](../AUTONOMY.md) | Owner supplies authority, hardware or files |
| **Standing** | Check budgets: plain headless 6.039 of 300 s, focused sanitizer 7.18 s, installed 16.434 of 40 s, copy 219,609 of 262,144 B, tracer builder 51,459 of 65,536 B | n/a | Consolidate before raising a bound | Every milestone closeout |

## Ordering rationale [I]

v1.5 interrupts because v1.4 delivered the ISA, exception frame and test seam, and the v1.4 approval was conditioned on interrupts following. The tile plane is the strongest visible alternative and is rated higher headless visibility, but it would likely be repaced once interrupts arrive and it leaves profile 6's provisional feature condition open. Indexed sprites follow the tile plane because they share its colour RAM seam. Audio and boot stay later: weakest oracles, timing dependency and rights exposure.

## Provenance

[v1.5 scope synthesis](../research/v1.5-scope/SUMMARY.md), [route comparison](../research/v1.5-scope/ROUTE-COMPARISON.md), [adversarial review](../research/v1.5-scope/ADVERSARIAL.md), [source recheck](../research/v1.5-scope/SOURCE-RECHECK.md), [takeaways](route-takeaways-2026-12-v1.5.md) (2026-12-08). Budget figures are from the v1.4 closeout. MEDIUM-HIGH confidence; no build or test ran during scoping.
