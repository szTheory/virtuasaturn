# v1.7 Route D — determinism/time-model hardening vs a graphics slice

**Prepared:** 2026-12-09 | **Status:** read-only scoping research; no build, test, app, source edit, protected fetch or owner question. **Basis:** repo HEAD `34ae71f`, clean tree, v1.6 archived. Labels: [S] primary-source fact as recorded in project research (not re-fetched), [O] repo observation, [I] inference/recommendation, [U] unknown.

## Verdict

- [I] **Not a standalone milestone.** Fold as v1.7 **Phase 0 (2 plans)** plus three tasks inside the priority phase. Two of the three "prerequisites" (priority tie order, CRAM write-effective point) are feature decisions that cannot be made outside the graphics slice; a milestone that made them would *be* the graphics slice.
- [I] Keep the two genuinely new evidence items — two-process digest replay + mutation twin, and per-row audit digests with a completeness flip — but land them in Phase 0 so v1.7's new priority/palette tests are measured under them, not retrofitted.
- [I] Promotion trigger: if the Phase 0 replay diverges, or the sample-point decision cannot be expressed without restructuring `graphics_step`, promote the remaining contract work to a standalone milestone. Nothing observed today predicts that. Converges with [ROUTE-E](ROUTE-E-DEFERRED.md) §3 ("do the event-order contract inside v1.7, not as a milestone").

## 1. Actual determinism / time-model gaps

| # | Gap | Evidence | Severity |
|---|---|---|---|
| G1 | **Unit conflation.** One `diagnostic_ticks` counter is simultaneously dispatch tick, raster tick, audio tick and device-tick budget. Raster reports 269,312 ticks/frame; audio reports 512 ticks/frame; both fields are named `ticks_per_frame`. | `src/core.c:716-738`; `include/virtuasaturn/core.h:38`; raster constants in the same header | Med — same name, two frame mappings |
| G2 | **No versioned time identity.** Three `*_TIME_SYNTHETIC = 0` enums, no version or policy id, so a future model cannot be an opt-in that preserves old results. | `core.h:191,236,310` | Med |
| G3 | **Same-tick order is per-profile prose, not one published order.** Profile 5 and profile 6 orders are stated; the graphics device step's position is stated only for the bitmap path. No single order covers raster → SCU source → delivery → CPU → graphics → audio → publication. | `docs/api-contract.md:691-694,951-957`; `docs/graphics-profile.md:226-227` | High for v1.7 |
| G4 | **Two background sample points.** Bitmap NBG0 is sampled live per composition unit and a same-tick CPU store is visible for that pixel; tile NBG0 is rasterized wholesale at the FBCR=3 trigger inside the CPU store handler, so a later same-transaction CRAM/VRAM store is invisible to it. The "live sampling" sentence covers both paths; it is true for one. | `docs/graphics-profile.md:317-320` vs `src/core.c:1314-1325` → `src/vdp2.c:147-175` | **High** |
| G5 | **CRAM write-effective point unstated.** A store commits at the store; tile render reads `cram_state->cram` at trigger. No test writes CRAM mid-transaction. | `src/vdp2.c:50-54,170` | **High** |
| G6 | **Unbounded per-tick device work in one instruction.** One FBCR=3 store executes 71,680 cell/palette reads synchronously and charges zero device units, against `DEVICE_UNITS_PER_TICK = 1`. Bounded, but undeclared. | `src/vdp2.c:147-175`; `core.h:26` | Med |
| G7 | **Two frame clocks.** `video_frame_id` = `diagnostic_ticks / 1024` for profile 3 and `++` per completed composition for profiles 4-7. Same public field, two meanings. | `src/core.c:439` vs `1384-1389` | Med |
| G8 | **Publication is atomic — no gap.** Double buffer, flip only on the 71,680th pixel, last-good retained, copy reads the published slot only. | `src/core.c:1369-1390,788-790` | None found |
| G9 | **No mutable globals — no gap.** Zero file-scope non-const statics in `src/*.c`; core includes only `stddef/stdlib/string`; no clock/rand/env/thread/float/atomics. | `src/core.c:1-9`; `src/vdp2.c:1-3` | None found (audit passes today) |
| G10 | **Determinism assumed, not proven.** No two-process replay. Chunk invariance is proven in-process for profile 6 (PART-01) and profile 4; the tile+interrupt path uses fixed 4096 chunks only, with no irregular partition. | `tests/original_tile_game_contract.c:26`; `tests/scu_raster_contract.c` PART-01 | **High** |
| G11 | **Gate outcome depends on host load.** Parallel level and native refusal read 1-min load; the v1.6 audit already records a load-sensitive sanitizer child. This is evidence determinism, not machine determinism. | `scripts/check.py:161-170`; `v1.6-MILESTONE-AUDIT.md` tech_debt | Low (accepted) |

## 2. Check-by-check: what each proves, what it cannot

| Check | Proves | Cannot prove | Verdict |
|---|---|---|---|
| Two-process digest replay + one-byte mutation twin | Full-frame/PCM/CPU-state/interrupt-work digests are identical across two fresh OS processes; the twin shows the comparison can fail | Correctness, hardware truth; a defect both processes share | **Accept** — only check that turns G10 from assumption into evidence; reuses existing digests |
| No-mutable-globals + host-symbol lint | No writable file-scope state; no host clock/entropy/thread symbols in the core | Per-instance state is complete (aliasing, uninitialized padding, pointer-dependent iteration) | **Accept** — passes today, so value is regression prevention; 1 task |
| Versioned time unit + explicit tick→frame table | Each profile's mapping is explicit; a new model is opt-in | That the mapping is correct | **Accept** — docs+enum only, fold into Phase 0 |
| Pin same-tick event order as a *test* | Published order equals the loop, with forced same-tick ties | That the order is hardware-correct | **Accept, inside the priority phase** — it is the tie contract's foundation |
| CRAM/VRAM/PNT write before/on/after boundary tests | Which tick a store affects, for each path | Hardware behaviour | **Accept, prerequisite** (G4/G5) |
| Per-row audit digests | Which evidence member changed | That the member is sufficient | **Accept** — audit-side only |
| Completeness flip test | A dropped evidence row fails | A wrong-but-present row | **Accept** — audit-side only |
| Count compile failures/timeouts as not-detected in mutant ladders | — | — | **Reject as new work: already implemented.** `tile_mutant_contract.py` raises `compile_failed` as a ladder failure and has a dedicated compile-failure control; timeouts likewise. Verify profile-6 parity only. |
| Snapshot/serialization determinism | — | — | **Reject** — snapshots return `VS_UNSUPPORTED`; no state to serialize |
| Full cycle/state timing model | — | — | **Reject for v1.7** — no oracle (V/H/R 4/2/4); delays the only route whose dependency just landed |
| Extra float/atomics/TLS lint | — | — | **Reject** unless free in the same lint file; none present and no plausible path in the core |
| Cross-platform replay | — | — | **Reject** — one host exists; a second host is its own deferred route |

## 3. Standalone vs folded

- **Standalone (4 phases).** Cost: research gate, audit, qualification record, one milestone slot; **zero new capability**; the project's own efficiency correction warns paperwork has dominated elapsed time before. Benefit: the model is fixed before a priority table multiplies the write-effective-point question. [I]
- **Folded (Phase 0, 2 plans + 3 tasks).** Cost ~2 plans. Benefit: v1.7's new tests are born under replay, partition invariance and per-row digests; no separate gate/audit/qualification. [I]
- **Verdict: folded.** The decisive argument is that P1-P3 below are *decisions inside the feature*, not a separable workstream; a standalone milestone would either defer them (then it is not a prerequisite) or make them out of context (then it is the same work). Confidence HIGH. [I]

## 4. Prerequisites for indexed sprites + per-dot priority

- **P1 Priority tie contract.** Today PRISA=2 > PRINA=1 only, so no tie is possible. A table with 8 PRINA values makes ties routine; sprite-vs-sprite ties are equally unpinned. Must be [S] or labelled model policy before any oracle freezes. [U] today (`docs/graphics-profile.md:270-276`; `docs/tile-profile.md:126`).
- **P2 CRAM write-effective point for indexed sprite pixels.** Fork: expand palette at VDP1 draw time into RGB555 (surface encoding survives; CRAM frozen at draw) vs store index+priority and expand at composition (CRAM live; changes the raw drawing-framebuffer contract and its existing tests). This is both a determinism decision and an API-contract change; it must precede the surface encoding.
- **P3 Raster sample point for the plane.** Tile plane is trigger-latched (G4) while per-dot priority compares at composition. Declare trigger-latched for the whole frame (cheap, consistent with today) or move to per-unit sampling (restructures `graphics_step`, changes bitmap-path behaviour and its tests). Pin before implementing.
- **P4 Same-tick order covering the graphics step** (G3), so a CRAM store and the composition unit in the same tick have a declared winner.
- **P5 Two-process replay.** Not required for correctness, but the only check that would catch a palette lookup reading uninitialized surface bytes; land it in Phase 0 so the new path is covered from its first commit.
- **Not prerequisites:** globals audit, per-row digests, completeness flip (hygiene); cycle model (out of scope).

## 5. If standalone (not recommended)

Shape: D1 replay + globals lint + unit naming (2 plans); D2 order/write-effective boundary contract + tests (2 plans); D3 priority tie + sample point contract, no renderer (2 plans); D4 proof/closure (1 plan).
Requirement candidates: DET-01 two-process replay equality; DET-02 mutation twin; DET-03 no-mutable-globals lint in the headless gate; DET-04 core host-symbol ban; DET-05 versioned time-policy identity per profile; DET-06 explicit tick→frame table; DET-07 published per-tick order covering raster/SCU/CPU/graphics/audio/publication; DET-08 same-tick tie test; DET-09 CRAM write before/on/after boundary; DET-10 VRAM/PNT write before/on/after boundary; DET-11 irregular-partition invariance on the tile+interrupt path; DET-12 per-row audit digests + completeness flip.
Exclusions: cycle/cache model, SCU DMA, address errors, snapshots, cross-platform replay, native authority, any behaviour change to profiles 1-7, any new dependency.
No-bound conditions: 300 s headless and 58 s canonical unchanged; headless count literal updated deliberately (51→51+n) in `check.py` and `qualification_evidence_contract.py:867`; replay is one CTest with its own timeout (≤3× slowest observed), not a second `check.sh`; copy cap 262,144 unchanged; no new native test.

## 6. Folded carry-forward (recommended)

**Phase 0, 2 plans:**
1. `tests/determinism_replay.py`: same fixture in two fresh processes, compare full frame + PCM + CPU-state + interrupt-work digests; one-byte mutation twin must fail. Register in HEADLESS; update the count literal and ladder.
2. `tests/core_determinism_lint.py`: fail on file-scope non-const statics and on clock/rand/env/thread/float/atomics includes in `src/*.c` excluding `src/host/`. One CTest, no bound.
3. Version the time units: a `time_model_version`/policy id beside the three `*_TIME_SYNTHETIC` enums; publish the per-profile tick→frame table (512 vs 269,312) in `docs/api-contract.md`. Docs+enum only.
4. Per-row digests in the phase/milestone audit + a completeness flip test (drop one row → validator fails). Audit-side only.
5. Irregular-partition test (1/17/211/997/4096) on the tile+interrupt path, mirroring PART-01.

**Priority phase, 3 tasks:**
6. Research gate: write P1 (tie) and P3 (plane sample point) before any oracle freezes; label model policy where [U].
7. Before/on/after CRAM and PNT/VRAM boundary tests at the seam once P2/P4 choose the write-effective point.
8. Extend `tile_mutant_contract` with one mutant per new priority/palette rule, keeping the compile-failure control.

ROUTE-E's six cheap folds remain as listed there; not duplicated here.

## 7. Strongest case for / against

- **For a standalone milestone.** Every later device claim rests on "a tick is a tick" and on same-tick order being what the docs say, and the docs are already inconsistent in two places (G4 tile vs bitmap sampling; G7 two frame clocks) with a third latent (G1 unit conflation). Per-dot priority multiplies the write-effective-point question by the number of layers; fixing the model before a table with 8 PRINA values is cheaper than fixing it after. Replay is the only check that can falsify the assumption the project is built on.
- **Against.** It adds no capability, needs its own gate/audit/qualification, and its three prerequisites are feature decisions a standalone milestone would either defer or make out of context. v1.4-v1.6 were already headless foundations, and the owner declined the native evidence that would make any of it visible; a fourth invisible milestone is the weakest use of a slot.
- **Conditions that flip the ranking.** Replay diverges → promote D1-D2. A source or owner requires a cycle/state model → the timing route rises above both. Native authority granted → host admission outranks both. The sample-point choice forces a `graphics_step` restructure → promote the contract work.

## Provenance

Read-only, 2026-12-09: `.planning/PROJECT.md`, `ROADMAP.md`, `STATE.md`, `AUTONOMY.md`, `wiki/rolling-priorities.md`, `wiki/emulator-lessons-2026-12.md`, `research/v1.6-scope/{SUMMARY,ROUTE-COMPARISON,ROADMAP-HORIZONS}.md`, `milestones/v1.6-MILESTONE-AUDIT.md`, `docs/qualification.md` (Phases 24-31 deltas), `docs/api-contract.md`, `docs/graphics-profile.md`, `docs/tile-profile.md`, `src/core.c`, `src/vdp2.c`, `src/scu.c`, `include/virtuasaturn/core.h`, `scripts/check.py`, `CMakeLists.txt`, `tests/{tile_plane_contract.c,tile_mutant_contract.py,profile6_interrupt_contract.c,scu_raster_contract.c,original_tile_game_contract.c,qualification_evidence_contract.py}`, and sibling [ROUTE-E](ROUTE-E-DEFERRED.md). No build, test, app, hardware, protected asset or external fetch ran. Confidence HIGH for repo observations; MEDIUM for check-value and route judgements; [U] priority tie order and flip anchor remain unrecorded in project research.
