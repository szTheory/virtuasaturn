# Rolling priorities (recommendations, not commitments)

**Status:** updated 2026-12-09. v1.7 scope is proposed; owner approval and roadmap approval are separate. Everything after v1.7 is a researched recommendation; each future milestone gets a fresh scope per the [protocol](milestone-scoping-protocol.md) and owner approval. Ratings 1-5 (risk: 5 = highest), from the v1.7 research and not calibrated across agents.

| Horizon | Candidate | Value / Verif. / Risk | Why this slot | Change trigger |
|---|---|---|---|---|
| **Immediate (v1.7)** | Indexed-colour sprites, sprite-vs-NBG0 priority, clipping, plus a bounded headless PPM/WAV visible artifact; profile 8 built on profile 7; process brakes and determinism floor | 4 / 4 / 3 | Shares the v1.6 CRAM seam; per-dot priority only became observable with the tile plane; the PPM phase is the earliest lawful visible result under the native-authority decline; folds v1.6 debt and the verified cross-project advice | A source contradicts the priority tie order or surface encoding; owner prefers a full observability milestone; native authority granted |
| **Near (v1.8)** | Command-list control (JP next/assign/skip-next) + 8bpp/256-colour if pinned; or NBG1 second plane + priority comparator | 3 / 4 / 3 | Command-list was cut from v1.7; NBG1 reuses the tile decode and the priority comparator | A source pins the 8bpp sprite-to-CRAM mapping or the two-plane cycle tuple; owner prefers parallax over VDP1 breadth |
| **Near alt (v1.8)** | Full headless observability route: installed CLI run mode, PNG/terminal preview, `examples/` consumer, profile-7 contract fixes | 3-4 / 5 / 2 | The v1.7 PPM phase proves the seam; the full route makes it a developer tool | Owner values visibility over coverage; v1.7 PPM lands cleanly |
| **Mid** | Deterministic timing model: cycle/state, cache, on-chip peripherals, address errors, SCU DMA | 4 / 2 / 4 | Strengthens every later device claim; no hardware oracle, so model-only | A primary cycle table or authorized hardware evidence; v1.7's time-unit/same-tick work lands |
| **Mid** | 68000 sound CPU + driver-style audio; SCSP DSP/FM/LFO | 3 now / 4 long / 2 / 5 | Weakest oracle; needs timing, a rights review and a driver protocol | A primary driver protocol; a licensed hardware-referenced 68K suite |
| **Mid** | Boot/media Tier 0 (authored disc, area code, open HLE boot) | 2 / 2 / 4 | Weak oracle on the most rights-exposed surface | Owner call on hardware-ID string; a lawful firmware-free boot route |
| **Mid** | Host breadth and performance baseline | 3 / 3 / 3 | Orthogonal; needs a second host; real-time target only when host admission is scoped | Owner provides a second host; canonical bound pressure |
| **Mid** | LibFuturo adapter spike on a public synthetic fixture | 3 / 3 / 3 | The fit refresh lands in v1.7; an adapter proves contract expressiveness, not play | Owner chooses integration direction and licensing posture |
| **Long (owner-gated)** | CD block and backup memory; retail boot and compatibility; hardware timing qualification; LibFuturo adoption; license/visibility/publication/release; paid services/hosted CI | n/a | Explicit stops in [AUTONOMY.md](../AUTONOMY.md) | Owner supplies authority, hardware, files or budget |
| **Standing** | Check budgets: headless 51 tests, 300 s deadline; sanitizer headless 300 s; installed copy 221,037 of 262,144 B (1,107 B slack against the 40,000 B guard); tracer builder 51,459 of 65,536 B; `build/` ~2.5 GB with ~2.1 GB stale | n/a | Consolidate before raising a bound; prune build trees | Every milestone closeout |

## Ordering rationale [I]

v1.7 is the last near-term graphics slice whose dependency just landed, and it carries the visible PPM/WAV result the owner asked for. Command-list and NBG1 follow because they reuse the same seams. The timing model waits because it has no oracle; the v1.7 time-unit/replay work is the cheap prerequisite. 68K audio and boot wait on oracles and rights. The full observability route and the LibFuturo adapter are strong alternatives once the PPM seam and fit refresh exist. Long items need authority the project does not have.

## Verified cross-project advice [O]

The 2026-12-09 owner-supplied cross-project advice was checked by five read-only lenses. Adopted into v1.7: visible PPM/WAV artifact, fault stage + bounded event ring, harness self-tests, process brakes (STATE split, planning-prose digest exclusion, diagnosis-bounded retries, run IDs), LibFuturo fit refresh (docs-only), time-unit versioning, two-process replay, build hygiene. Rejected as stale/inapplicable: unmodified-program-in-week-one (rights/native blocked), state-format freeze (no format exists), real-time target (premature), branch/worktree advice (not applicable), 300-line real-host cap (already ~4.9k lines). See [cross-project advice](cross-project-advice-2026-12.md).

## Provenance

[v1.7 scope synthesis](../research/v1.7-scope/SUMMARY.md), [route memos](../research/v1.7-scope/), [adversarial review](../research/v1.7-scope/ADVERSARIAL.md), [advice lenses](../research/v1.7-scope/advice/), [cross-project advice](cross-project-advice-2026-12.md), [v1.6 scope](../research/v1.6-scope/SUMMARY.md) (2026-12-09). Budget figures are from the local non-canonical headless records and the v1.6 closeout. MEDIUM-HIGH confidence; no build or test ran during scoping.
