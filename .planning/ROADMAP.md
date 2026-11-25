# Roadmap: VirtuaSaturn

## Completed local engineering milestones

- **v1.3 Guest-driven SCSP audio** — Phases 15–18, complete 2026-11-25 (closed with recorded tech debt). [Archive](milestones/v1.3-ROADMAP.md) · [Audit](milestones/v1.3-MILESTONE-AUDIT.md)
- **v1.2 Guest-driven VDP1 graphics and play** — Phases 11–14, complete 2026-11-11. [Archive](milestones/v1.2-ROADMAP.md) · [Audit](milestones/v1.2-MILESTONE-AUDIT.md)
- **v1.1 Rights-cleared playable Saturn route** — Phases 6–10, complete 2026-11-10. [Archive](milestones/v1.1-ROADMAP.md)
- **v1.0 Diagnostic Proof** — Phases 1–5, complete 2026-11-10. [Archive](milestones/v1.0-ROADMAP.md)

Broader goals remain in [PROJECT.md](PROJECT.md); existing authority and qualification stops remain in [AUTONOMY.md](AUTONOMY.md). Local completion is not a software release or publication. No milestone is active.

## Rolling priorities

Researched recommendations, not commitments; each milestone is rescoped per the [scoping protocol](wiki/milestone-scoping-protocol.md) and needs owner approval. Detail, ratings and change triggers: [wiki/rolling-priorities.md](wiki/rolling-priorities.md).

- **Near:** v1.4 machine fidelity thin slice (SH-2 ISA completeness, interrupts/exceptions, minimal SCU interrupt controller); v1.5 indexed-color graphics (CRAM, palette sprites, command-list control). May swap.
- **Carried debt:** deferred v1.3 review items (sanitizer reports never fail a run, unchecked counters, unregistered runner self-test, untested profile-5 reload path, small copy-cap headroom) and no per-phase security audit for Phases 15–18; see the v1.3 audit.
- **Mid:** 68000 sound CPU and driver-style audio; VDP2 second plane/rotation, SCU DMA, timing model; boot/media Tier 0 (authored disc, area code, open HLE boot).
- **Long / owner-gated:** guest-visible CD block and backup memory; retail boot, compatibility, other hosts, hardware timing, LibFuturo adoption, license/publication/release.
