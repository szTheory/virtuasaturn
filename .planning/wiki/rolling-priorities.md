# Rolling priorities (recommendations, not commitments)

**Status:** updated 2026-12-10. v1.8 scope and roadmap are approved; the 142 local commits stay local. Everything after v1.8 is a researched recommendation; each future milestone gets a fresh scope per the [protocol](milestone-scoping-protocol.md) and owner approval. Ratings 1-5 (risk: 5 = highest), from the v1.8 research and not calibrated across agents.

| Horizon | Candidate | Value / Verif. / Risk | Why this slot | Change trigger |
|---|---|---|---|---|
| **Immediate (v1.8, approved 2026-12-10)** | VDP1 command record: JP next/assign/skip-next/skip-assign with validated `CMDLINK`; per-sprite priority (`SPTYPE` 0/1, `PRISA`-`PRISD`); profile 9 | 3-4 / 4 / 3 | The last fully source-pinned VDP1 gap; per-sprite priority gives the first frame with real depth ordering; shares one profile-9 identity and one guest/oracle phase | A source contradicts the PR bit positions; the gate finds the target rule unworkable; owner prefers NBG1 |
| **Near (v1.9)** | Call/return + 8bpp if their unknowns settle; or NBG1 second plane + cross-plane priority | 2-3 / 4 / 3 | Call/return needs the return-target storage; 8bpp needs the sprite-to-CRAM index; NBG1 reuses the plane decode and the comparator | A primary source or hardware test pins the return target or the 8bpp mapping; owner wants a richer picture |
| **Near alt (v1.9)** | Full headless observability route: installed CLI run mode, hand-rolled PNG, terminal preview, `examples/` consumer, contract truth-up | 3 / 5 / 2 | The v1.7 PPM seam and the v1.8 `--frame` profile-9 admission make this cheap; it makes every graphics claim visible | Owner values visibility over coverage; installed slack recovers above the 40,000 B guard |
| **Mid** | Deterministic timing model: cycle/state, cache, SCU DMA, address errors, same-cycle order | 4 / 2 / 4 | Strengthens every later device claim; no permitted oracle, so a labelled model only | A primary or authorized source pins wait states and cache-miss cost; a named consumer reads the new clock |
| **Mid** | 68000 sound CPU + driver-style audio; SCSP DSP/FM/LFO | 3 now / 4 long / 2 / 5 | Weakest oracle; needs timing, a rights review and a driver protocol | A primary driver protocol; a licensed hardware-referenced 68K suite |
| **Mid** | Boot/media Tier 0 (authored disc, area code, open HLE boot) | 2 / 2 / 4 | The only route that confronts "cannot run ordinary Saturn software"; weakest oracle and highest rights exposure | Owner call on the boot/HLE policy and the authored area/ID record |
| **Mid** | Host breadth and performance baseline | 3 / 3 / 3 | Orthogonal; needs a second host; real-time target only when host admission is scoped | Owner provides a second host or authorizes hosted CI |
| **Mid** | LibFuturo adapter spike on a public synthetic fixture | 2 / 3 / 2 | Cheap, but proves contract shape only; needs an owner integration direction | Owner chooses integration direction and licensing posture |
| **Long (owner-gated)** | CD block and backup memory; retail boot and compatibility; hardware timing qualification; LibFuturo adoption; license/visibility/publication/release; paid services/hosted CI | n/a | Explicit stops in [AUTONOMY.md](../AUTONOMY.md) | Owner supplies authority, hardware, files or budget |
| **Standing** | Check budgets: headless 61 tests, 300 s deadline; canonical 58 s; installed copy 221,037 of 262,144 B (1,107 B slack against the 40,000 B guard); tracer builder 51,459 of 65,536 B; `build/` ~2.2 GB | n/a | Consolidate before raising a bound; prune build trees | Every milestone closeout |

## Ordering rationale [I]

v1.8 closes the VDP1 command mechanism because it is the last VDP1 gap that is fully source-pinned; after it, the remaining VDP1 features are either unobservable (8bpp, call/return) or out of scope (Gouraud, HSS, mesh). Per-sprite priority is now source-pinned rather than guessed, and both rules are timing-independent. NBG1 follows if the owner wants a richer picture rather than broader control; call/return and 8bpp wait on their unknowns. The observability route is cheap and high-verifiability but adds no machine capability. The timing model waits because it has no permitted oracle; 68K audio and boot wait on oracles and rights. Long items need authority the project does not have.

## Verified cross-project advice [O]

The 2026-12-09 owner-supplied cross-project advice was checked by five read-only lenses. Adopted into v1.7: visible PPM/WAV artifact, fault stage + bounded event ring, harness self-tests, process brakes (STATE split, planning-prose digest exclusion, diagnosis-bounded retries, run IDs), LibFuturo fit refresh (docs-only), time-unit versioning, two-process replay, build hygiene. Rejected as stale/inapplicable: unmodified-program-in-week-one (rights/native blocked), state-format freeze (no format exists), real-time target (premature), branch/worktree advice (not applicable), 300-line real-host cap (already ~4.9k lines). See [cross-project advice](cross-project-advice-2026-12.md).

## Provenance

[v1.8 scope synthesis](../research/v1.8-scope/SUMMARY.md), [route memos](../research/v1.8-scope/), [adversarial review](../research/v1.8-scope/ADVERSARIAL.md), [v1.8 takeaways](route-takeaways-2026-12-v1.8.md), [cross-project advice](cross-project-advice-2026-12.md) (2026-12-10). Budget figures are from the local non-canonical headless records and the v1.7 closeout. MEDIUM-HIGH confidence; no build or test ran during scoping.
