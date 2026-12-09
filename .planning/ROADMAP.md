# Roadmap: VirtuaSaturn

## Completed local engineering milestones

- **v1.5 Interrupts and synthetic raster** — Phases 24–27, complete 2026-12-09 (headless-only; profile 6's provisional feature condition resolved). [Archive](milestones/v1.5-ROADMAP.md) · [Requirements](milestones/v1.5-REQUIREMENTS.md) · [Audit](milestones/v1.5-MILESTONE-AUDIT.md)
- **v1.4 SH-2 instruction set** — Phases 19–23, complete 2026-12-09 (headless-only qualification; the owner declined native authority). [Archive](milestones/v1.4-ROADMAP.md) · [Requirements](milestones/v1.4-REQUIREMENTS.md) · [Audit](milestones/v1.4-MILESTONE-AUDIT.md)
- **v1.3 Guest-driven SCSP audio** — Phases 15–18, complete 2026-11-25 (closed with recorded tech debt). [Archive](milestones/v1.3-ROADMAP.md) · [Audit](milestones/v1.3-MILESTONE-AUDIT.md)
- **v1.2 Guest-driven VDP1 graphics and play** — Phases 11–14, complete 2026-11-11. [Archive](milestones/v1.2-ROADMAP.md) · [Audit](milestones/v1.2-MILESTONE-AUDIT.md)
- **v1.1 Rights-cleared playable Saturn route** — Phases 6–10, complete 2026-11-10. [Archive](milestones/v1.1-ROADMAP.md)
- **v1.0 Diagnostic Proof** — Phases 1–5, complete 2026-11-10. [Archive](milestones/v1.0-ROADMAP.md)

Broader goals remain in [PROJECT.md](PROJECT.md); existing authority and qualification stops remain in [AUTONOMY.md](AUTONOMY.md). Local completion is not a software release or publication.

## Phases

<details>
<summary>✅ v1.5 Interrupts and synthetic raster (Phases 24–27) — complete 2026-12-09</summary>

- [x] Phase 24: Raster and SCU registers (3/3 plans) — completed 2026-12-09
- [x] Phase 25: Acceptance and frame (3/3 plans) — completed 2026-12-09
- [x] Phase 26: Wake and terminal policy (3/3 plans) — completed 2026-12-09
- [x] Phase 27: Proof and closure (4/4 plans) — completed 2026-12-09

Full phase detail: [archive](milestones/v1.5-ROADMAP.md). The 16 requirements are archived in [v1.5-REQUIREMENTS.md](milestones/v1.5-REQUIREMENTS.md); all were satisfied. The milestone audit records `tech_debt` with no critical gap and two non-blocking warnings. Evidence is headless and non-canonical; Saturn hardware timing, production interrupt delivery and native/AppKit behavior remain unobserved.

</details>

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
- Preserve profiles 1–5. Profile 6 keeps its one-way name `direct-load-sh2-provisional`; its provisional feature condition (interrupts unavailable) is resolved, while the hardware-unqualified caveat is permanent.
- All v1.5 evidence is headless and non-canonical; no native/AppKit authority, audio in profile 6, cycle/state timing, or retail/firmware boot.
- No time, size or tick-cap bound is raised. The headless test-count literal is 46 and may be updated deliberately; the three 200,000-tick caps stay unchanged.
- The compiler is test-only, uncommitted and built in ignored trees. No new runtime dependency or third-party test program.
- Existing rights, hardware, paid-service, license/visibility/publication/release and exhausted-budget stops remain in [AUTONOMY.md](AUTONOMY.md).

## Rolling priorities

Researched recommendations, not commitments; each milestone is rescoped per the [scoping protocol](wiki/milestone-scoping-protocol.md) and needs owner approval. Earlier horizon detail, predating this scope: [wiki/rolling-priorities.md](wiki/rolling-priorities.md).

- **Last:** v1.5 interrupts and synthetic raster (Phases 24–27) — complete 2026-12-09, headless-only.
- **Next:** tile background plane (colour RAM and 16-colour cell NBG0), then indexed-color sprites.
- **Mid:** 68000 sound CPU and driver-style audio; VDP2 second plane/rotation, SCU DMA, timing model; boot/media Tier 0 (authored disc, area code, open HLE boot); address-error delivery, on-chip peripherals, cache and cycle timing.
- **Long / owner-gated:** guest-visible CD block and backup memory; retail boot, compatibility, other hosts, hardware timing, LibFuturo adoption, license/publication/release.
- **Accepted debt:** the v1.5 audit records WARNING-1 (non-UNIX SH-2 proof registration), WARNING-2 (installed interrupt validator negative control) and WR-01 (headless-only canonical tests); earlier debt keeps its triggers in [DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md) section 3.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 24. Raster and SCU registers | 3/3 | Complete | 2026-12-09 |
| 25. Acceptance and frame | 3/3 | Complete | 2026-12-09 |
| 26. Wake and terminal policy | 3/3 | Complete | 2026-12-09 |
| 27. Proof and closure | 4/4 | Complete | 2026-12-09 |

**Coverage:** 16/16 v1.5 requirements satisfied; milestone audit status `tech_debt` with no critical gap.
