# Rolling priorities (recommendations, not commitments)

**Status:** updated 2026-12-01. v1.4 is the only owner-approved milestone. Everything after it is a researched recommendation; each future milestone gets a fresh scope per the [protocol](milestone-scoping-protocol.md) and owner approval. Ratings are 1-5 (risk: 5 = highest), each given by a different researcher and not calibrated against each other.

| Horizon | Candidate | Value / Verif. / Risk | Why this slot | Change trigger |
|---|---|---|---|---|
| **Now (v1.4)** | SH-2 instruction set, profile 6 (provisional), compiled-C oracle | 2-3 / 4 / 3 | The core admitted 23 of 142 forms; later work depends on the rest | Phase 20 budget go/no-go |
| **Near (intended v1.5)** | Interrupts: SCU interrupt controller, free-running synthetic raster, VBlank, Timer 0, SLEEP wake | 2 / 4 / 3 | Extends provisional profile 6 without cycle timing; needs v1.4's seam | A source contradicting clear-on-acceptance; owner wants visible progress first |
| **Near** | Tile background plane: colour RAM plus 16-colour cell NBG0 under RGB sprites | 4 / 4 / 2 | Best visible slice found; replaces indexed sprites as the first graphics candidate | May move ahead of interrupts |
| **Mid** | Indexed-color sprites, per-dot priority, command-list control | 3 / 4 / 2-3 | Shares the tile plane's colour RAM seam | After the tile plane |
| **Mid** | 68000 sound CPU and driver-style audio; SCSP DSP/FM/LFO | not rated | Needs interrupts and timing, plus a rights review for tools and vectors | After v1.5 |
| **Mid** | Rotation, SCU DMA, address errors, on-chip peripherals, cache, cycle timing | not rated | No checkable contention model reached | A primary source or owner-authorized hardware evidence |
| **Mid** | Boot and media Tier 0 (authored disc, area code, open HLE boot) | 2 / 2 / 4 | Weak oracle; not real Saturn boot | Owner call on hardware-ID string in fixtures |
| **Parked** | Outside SH-2 test programs; second local platform; performance baseline | n/a | J-core tests: partial coverage, report port needed, possible licence lineage | A clearly licensed, hardware-referenced suite; a licence decision |
| **Long (owner-gated)** | CD block and backup memory, retail boot, compatibility, hardware timing, LibFuturo adoption, license/publication/release, paid services | n/a | Explicit stops in [AUTONOMY.md](../AUTONOMY.md) | Owner supplies authority, hardware or files |
| **Standing** | Check budgets: sanitizer 43.38 of 58 s, installed consumer 32.26 of 40 s, copy headroom 1,866 B (before v1.4) | n/a | Consolidate before raising a bound | Every milestone closeout |

## Ordering rationale [I]
CPU first because every guest was hand-written around a small instruction subset, and a locally built compiler gives a code generator the project did not write. Interrupts next because they need the exception seam and make pacing real. The tile plane is the strongest visible alternative and may swap earlier. Boot and CD stay late: weakest oracles and a rights wall.

Provenance: [research/v1.4-scope/](../research/v1.4-scope/) and [v1.3-scope/](../research/v1.3-scope/); horizons are this agent's synthesis after an adversarial review (2026-12-01). Budget figures are from the v1.3 audit.
