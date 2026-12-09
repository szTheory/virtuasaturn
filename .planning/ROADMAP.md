# Roadmap: VirtuaSaturn

## Completed local engineering milestones

- **v1.4 SH-2 instruction set** — Phases 19–23, complete 2026-12-09 (headless-only qualification; the owner declined native authority). [Archive](milestones/v1.4-ROADMAP.md) · [Requirements](milestones/v1.4-REQUIREMENTS.md) · [Audit](milestones/v1.4-MILESTONE-AUDIT.md)
- **v1.3 Guest-driven SCSP audio** — Phases 15–18, complete 2026-11-25 (closed with recorded tech debt). [Archive](milestones/v1.3-ROADMAP.md) · [Audit](milestones/v1.3-MILESTONE-AUDIT.md)
- **v1.2 Guest-driven VDP1 graphics and play** — Phases 11–14, complete 2026-11-11. [Archive](milestones/v1.2-ROADMAP.md) · [Audit](milestones/v1.2-MILESTONE-AUDIT.md)
- **v1.1 Rights-cleared playable Saturn route** — Phases 6–10, complete 2026-11-10. [Archive](milestones/v1.1-ROADMAP.md)
- **v1.0 Diagnostic Proof** — Phases 1–5, complete 2026-11-10. [Archive](milestones/v1.0-ROADMAP.md)

Broader goals remain in [PROJECT.md](PROJECT.md); existing authority and qualification stops remain in [AUTONOMY.md](AUTONOMY.md). Local completion is not a software release or publication.

## Phases

<details>
<summary>✅ v1.4 SH-2 instruction set (Phases 19–23) — complete 2026-12-09</summary>

- [x] Phase 19: Safe verification floor (7/7 plans) — completed 2026-12-01
- [x] Phase 20: CPU seam and oracles (10/10 plans) — completed 2026-12-04
- [x] Phase 21: Non-control instructions (7/7 plans) — completed 2026-12-05
- [x] Phase 22: Branches and exceptions (5/5 plans) — completed 2026-12-05
- [x] Phase 23: Proof and qualification (5/5 plans) — completed 2026-12-09

Full phase detail: [archive](milestones/v1.4-ROADMAP.md). The 30 requirements are archived in [v1.4-REQUIREMENTS.md](milestones/v1.4-REQUIREMENTS.md); all were satisfied. The milestone audit records no critical gap and the accepted tech debt. Evidence is headless and non-canonical; native/AppKit behavior, Saturn hardware timing and production interrupts remain unobserved.

</details>

## Execution and Verification Constraints

- No plan runs `scripts/check.sh` without its headless mode, or `ctest` on an AppKit-ON build tree. Inspect any new selection with `ctest -N` first.
- Ladder: targeted headless per task, headless check per wave, headless sanitizer check also at each phase end. A headless pass is never reported as canonical evidence.
- Each phase has an explicit security audit step; autonomous execution does not run one by itself.
- Preserve profiles 1–5. Profile 6 stays provisional until the planned interrupt milestone closes.
- The compiler is test-only, uncommitted and built in ignored trees. No new runtime dependency or third-party test program.
- Size and time bounds stay unchanged; installed consumer time above 36 s of its 40 s limit goes to the owner.
- Existing rights, hardware, paid-service, license/visibility/publication/release and exhausted-budget stops remain in [AUTONOMY.md](AUTONOMY.md).

## Rolling priorities

Researched recommendations, not commitments; each milestone is rescoped per the [scoping protocol](wiki/milestone-scoping-protocol.md) and needs owner approval. Earlier horizon detail, predating this scope: [wiki/rolling-priorities.md](wiki/rolling-priorities.md).

- **Last:** v1.4 SH-2 instruction set (Phases 19–23) — complete 2026-12-09, headless-only.
- **Next (intended, not approved):** interrupts — sources, SCU interrupt controller, raster timeline and SLEEP wake.
- **After:** tile background plane (colour RAM and 16-colour cell NBG0), then indexed-color sprites.
- **Mid:** 68000 sound CPU and driver-style audio; VDP2 second plane/rotation, SCU DMA, timing model; boot/media Tier 0 (authored disc, area code, open HLE boot); address-error delivery, on-chip peripherals, cache and cycle timing.
- **Long / owner-gated:** guest-visible CD block and backup memory; retail boot, compatibility, other hosts, hardware timing, LibFuturo adoption, license/publication/release.
- **Accepted debt:** items not taken into v1.4 stay open with the triggers listed in [DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md) section 3 (including the untested profile-5 reload path, which needs native observation).

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 19. Safe verification floor | 7/7 | Complete | 2026-12-01 |
| 20. CPU seam and oracles | 10/10 | Complete | 2026-12-04 |
| 21. Non-control instructions | 7/7 | Complete | 2026-12-05 |
| 22. Branches and exceptions | 5/5 | Complete | 2026-12-05 |
| 23. Proof and qualification | 5/5 | Complete | 2026-12-09 |

**Coverage:** 30/30 v1.4 requirements satisfied; milestone audit status `tech_debt` with no critical gap.
