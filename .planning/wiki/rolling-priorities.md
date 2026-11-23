# Rolling priorities (recommendations, not commitments)

**Status:** v1.3 audio is the only owner-approved milestone. Everything below is a researched recommendation; each future milestone still gets a fresh scope per the [protocol](milestone-scoping-protocol.md) and owner approval. Ratings are 1-5 (risk: 5 = highest) from the v1.3 route reports, MEDIUM confidence, sources read via summarizing fetch tools.

| Horizon | Candidate | Value / Verif. / Risk / Fit | Why this slot | Change trigger |
|---|---|---|---|---|
| **Now (v1.3)** | SCSP PCM audio, no 68K (profile 5) | 4 / 3 / 3 / 4 | First audible output and first raw-audio contract; no new dependency | Done when Phases 15-18 verified |
| **Near (v1.4)** | Machine fidelity thin slice: SH-2 ISA completeness (objdump sweep oracle), exceptions/interrupts, minimal SCU interrupt controller, interrupt-driven original game | 2 / 3 / 4 / 3 | Everything later depends on it: delay-slot branches (BT/S, BF/S, JMP, BRAF, BSRF, RTE) are refused today, SLEEP is terminal, and audio cadence is only a policy constant | Promote earlier if audio work shows the tick model blocks correctness; demote if owner wants visible features first |
| **Near (v1.5)** | Indexed-color graphics: VDP2 CRAM + VDP1 4/8bpp palette sprites, per-dot priority, command-list jump/call/return/clip (new profile) | 3 / 4 / 2 / 4 | Lowest risk, strongest oracles; good visible-value breather. May swap with v1.4 | Swap forward if fidelity route stalls on oracles |
| **Mid** | 68000 sound CPU + SNDON + driver-style audio, SCSP DSP/FM/LFO | not rated | Needs the fidelity/timing foundation and an m68k toolchain + core decision (SingleStepTests 68000 vectors reported MIT, LICENSE unchecked) | After v1.4 and a rights/provenance review |
| **Mid** | VDP2 second plane (cell-mode NBG), rotation; SCU DMA; timing model beyond one-tick-per-dispatch | not rated | Follows indexed-color and interrupts | After v1.4/v1.5 |
| **Mid** | Boot & media Tier 0: authored disc generator, area code in SMPC INTBACK, open HLE boot from original disc sectors | 2 / 2 / 4 / 3 | Cheap half-milestone hedge, but not real Saturn boot | Needs owner calls: cross-checking against other emulators' register facts; hardware-ID string in fixtures |
| **Long** | Guest-visible CD block (Tier 1/2), backup memory, CD-DA/XA | 2 / 2 / 4 / 3 | No wire-level oracle in primary sources reached; CD-block firmware is protected so only HLE is lawful | A primary-source register/command reference or owner-provided lawful material |
| **Long (owner-gated)** | Retail/normal boot (protected BIOS plus Sega security/area-code objects), retail compatibility, other hosts/platforms, hardware timing, LibFuturo adoption review, license/visibility/first publication/release, paid services | n/a | Explicit owner stops in [AUTONOMY.md](../AUTONOMY.md); no autonomous path | Owner supplies authority, hardware or files |
| **Standing** | Performance on named correct workloads; canonical-check budget (sanitizer 50.4 s of a 58 s bound after v1.2) | n/a | Any new fixture family competes for this budget; consolidate before raising a bound | Every milestone closeout |

## Ordering rationale [I]
Audio first because it is the largest visible gap with a no-dependency slice. Fidelity next because audio, boot and retail all inherit its unqualified tick model, and its biggest oracle (decode sweep against the pinned `objdump -m sh2`) is strong even though user value is low. Indexed-color graphics is the safest "visible win" and may swap earlier. Boot and CD stay late because their independent oracles are weakest and the real payoff is behind a rights wall.

Provenance: [research/v1.3-scope/](../research/v1.3-scope/) (AUDIO, GRAPHICS, FIDELITY, BOOT-MEDIA) read 2026-11-23; ordering and horizons are this agent's synthesis for the owner (session 2026-11-23). Not independently verified; no builds or tests were run.
