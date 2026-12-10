# v1.7 Route E — deferred-route trigger recheck and debt fold-in

**Prepared:** 2026-12-09 | **Status:** read-only scoping research; no build, test, app, source edit, protected fetch or owner question. **Basis:** repo HEAD `34ae71f`, clean tree, v1.6 archived. Labels: [S] primary-source fact as recorded in project research, [O] repo observation, [I] inference/recommendation, [U] unknown.

## Verdict

- [I] **Promote nothing.** No deferred route's trigger has fired; v1.7 remains indexed-colour sprites + per-dot priority.
- [O] v1.6 scoping, completion and this recheck all fall on 2026-12-09. The only commits since v1.6 scoping are v1.6 implementation, its archive and docs. No trigger is time-based, so elapsed time alone cannot promote a route.
- [I] Fold six cheap debt tasks into phase 0; keep five items accepted with their recorded triggers.

## 1. Trigger recheck

| Route | Recorded trigger [S] | What was checked [O] | Finding |
|---|---|---|---|
| 68K sound CPU + driver audio | Primary driver protocol; licensed hardware-referenced 68K suite | `src/` tree (no m68k module), `docs/audio-profile.md` unknowns, v1.3 audit, git log | No 68K core, no driver protocol, no 68K compiled-C oracle. SCSP remains main-side PCM only. **Not promoted.** |
| Boot/media Tier 0 | Owner call on hardware-ID string; lawful firmware-free boot route | `PROJECT.md` out-of-scope, `AUTONOMY.md`, v1.6 audit, `src/` (no CD block) | No owner call; media still bounded authored sectors; rights stops unchanged. **Not promoted.** |
| Deterministic timing model | Primary cycle table or authorized hardware evidence | Phase 24–28 records, `docs/qualification.md`, profile flags, `src/` | Raster is synthetic; `hardware_timing_qualified=0`; no cycle/cache model; native authority still declined. **Not promoted.** |
| Host breadth + performance | Owner provides a second host; canonical bound pressure | Qualification host table, `scripts/check.py` bounds, STATE budgets | Only Darwin 25.6.0 arm64 observed; v1.6 headless 16.36 s of 300, sanitizer 32.14 s of 300; no pressure. **Not promoted.** |

- [O] No external fetch was run. Every recorded trigger names an artifact the project must obtain (cycle table, driver protocol, licensed 68K suite, second host) or an owner decision — not public availability. A web search could not satisfy any of them.
- [O] The one real movement is v1.6 itself: the CRAM seam and tile plane now exist, satisfying indexed sprites' dependency, and v1.6 closed with `tech_debt` (audit `nyquist: not_validated`).
- [U] Priority tie order and the sprite flip anchor remain unrecorded in project research; v1.7 must pin or label them, exactly as Phase 28 did for the cell cycle tuple.

## 2. Debt inventory

| Item | Exact owner file / ID | Status | Disposition |
|---|---|---|---|
| No security audit, Phases 28–31 | `.planning/milestones/v1.6-phases/{28,29,30,31}-*/` (no `*-SECURITY.md`) | **Owed** | Fold: one `/gsd-secure-phase` pass; open-high blocks. |
| No Nyquist validation, Phases 28–31 | `28-VALIDATION.md` draft; 29–31 missing (audit action list) | **Owed** | Fold: validate 28, create 29–31 from existing VERIFICATION/SUMMARY. |
| WARNING-1 non-UNIX SH-2 proof registration | `CMakeLists.txt:71,719–738` (`if(UNIX)` + `if(TARGET virtuasaturn-sh2-run)`) vs `scripts/check.py:35–39` | Accepted, open | Keep. Trigger: non-UNIX host or guard change. Closing needs a portable runner, not a guard edit. |
| WR-01 headless-only tests in canonical set | `scripts/check.py` `REQUIRED` lines 35–39 vs `CMakeLists.txt:708–713,853–858`; harness `check_headless_cache` | Accepted | Keep; trigger native authority. Mitigate cheaply below (task 3). |
| Sanitizer load sensitivity on `original_graphics_game_contract` | `tests/original_graphics_game_runner.py:156,205` (child deadline 10) + `CMakeLists.txt:486` (TIMEOUT 30) | Accepted | Keep. Trigger: idle-host re-run fails, or recurrence. One idle-host record in phase 0; no bound raise. |
| Installed tile branch de-scope | `tests/qualification_evidence_contract.py:621` (40,000 B guard); `tests/installed_consumer.py` `TOTAL_CAP`/`COPY_MANIFEST`; measured 221,037/262,144 B, projection 229,509 B, 32,635 free | Accepted | Keep as QUAL-03 de-scope. Headroom recovery is a **v1.7 precondition** for any installed sprite evidence. |
| P18 IN-01/02, WR-04 audio reload | `src/host/macos/appkit_host.m:167–186,189–192,216–241` | Accepted | Keep; trigger any `appkit_host.m` change. |
| P18 IN-03/05/06/07; P15 IN-02/04; P17 IN-07 | Owners in `research/v1.4-scope/DEBT-VERIFICATION.md` §3 | Accepted | Keep; triggers unchanged. |
| Unknown `preferences` key in config | `.planning/config.json` | Acknowledged | No action; file preserved. |

**Cheap folds (S, no bound raised):**

1. `check_profiles_refuse_tile_offsets` tests only PNCN0 — `tests/tile_plane_contract.c:450`; extend to all five profile-7 offsets (PNCN0/PLSZ/MPABN0/MPCDN0/CRAOFA).
2. `vs_vdp2_tile_render` hardcodes PNCN0 supplements `0x0000` — `src/vdp2.c:160`, relying on admission at `src/core.c:414,1221`; assert the coupling or pass the field.
3. `vs_vdp2_cram_decode` has no production caller — `src/vdp2.c:105`; wire it into the v1.7 palette-sprite path or mark it test-only.
4. Tile fixture recipe is descriptive — `tests/fixtures/original-tile-game/manifest.json:47,81`; builder checks source/linker digests and repeat-build, not recipe/executable identities.
5. Preservation digests still name frozen HEAD `0e6efd6` — `docs/qualification.md:2289`; record the v1.7 baseline HEAD and 51-headless/7-native counts.
6. Canonical-route inconsistency is latent — add an explicit `HEADLESS_ONLY` set in `scripts/check.py` (containing `tile_mutant_contract`, `profile6_mutant_contract`), assert it disjoint from `NATIVE` and inside `REQUIRED`. Makes WR-01 machine-checked without changing what runs.

## 3. Is any deferred route now better than indexed sprites + priority?

- **Indexed sprites + priority — still best.** For: only route whose dependency just landed (CRAM + tile plane); per-dot priority became observable only in v1.6; literal-table oracle and seam tests are feasible; shares `src/vdp2.c`. Against: installed evidence is blocked by the 32,635 B headroom; tie order/flip anchor are [U]; it is another headless-only slice. Verdict: proceed, with the priority contract as a research gate.
- **Timing model.** For: strengthens every later device claim, and the wiki says pin same-tick order before priority. Against: no oracle (`V/H/R = 4/2/4`); would delay the only route that adds observable content. Verdict: do the event-order contract inside v1.7, not as a milestone.
- **68K audio.** For: long-term value 4. Against: weakest oracle, rights review, no 68K compiled-C path, depends on timing. Not better.
- **Boot/media.** For: product progress. Against: rights-exposed, weak oracle, owner-gated. Not better.
- **Host breadth.** Orthogonal; no second host. Not a route now.

## 4. Recommended v1.7 fold-in list

Phase 0 (bounded, ~2 plans): security audit 28–31; Nyquist 28–31; idle-host sanitizer record; explicit `HEADLESS_ONLY` classification; five-offset refusal test; PNCN0 render/admission assertion; fixture recipe validation; baseline HEAD/count record; installed-payload measurement and compaction plan. Phase 1 research gate: pin or label the per-dot priority tie order, flip anchor, CRAM/VRAM write-effective point and raster sample point before any oracle freezes.

**Must stay accepted debt:** WARNING-1; WR-01; installed tile de-scope (unless compaction recovers the 40,000 B guard, which is optional evidence); P18 IN-01/02 and WR-04; P18 IN-03/05/06/07, P15 IN-02/04, P17 IN-07; the `config.json` note.

## 5. What would change the ranking

- Owner grants native authority → profile-6/7 host admission becomes the best visible move; WR-01 and the mutant canonical residual become closable.
- A primary cycle table or authorized hardware evidence appears → timing model rises.
- A primary driver protocol or licensed 68K suite appears → 68K audio rises.
- Owner calls the hardware-ID string or a lawful firmware-free boot route → boot/media rises.
- Owner provides a second host or a canonical bound is pressured → host breadth rises.
- A source contradicts the priority tie order or flip anchor → re-scope v1.7 Phase 1 before implementation.
- Installed headroom cannot recover the 40,000 B guard → v1.7 installed evidence de-scopes again; compaction or an owner cap decision comes first.

## Provenance

Read-only, 2026-12-09: `.planning/PROJECT.md`, `ROADMAP.md`, `STATE.md`, `AUTONOMY.md`, `RETROSPECTIVE.md`, `wiki/rolling-priorities.md`, `wiki/emulator-lessons-2026-12.md`, `research/v1.6-scope/{SUMMARY,ROUTE-COMPARISON,ROADMAP-HORIZONS}.md`, `research/v1.4-scope/DEBT-VERIFICATION.md`, `milestones/v1.6-MILESTONE-AUDIT.md`, `docs/qualification.md` (Phases 28/31 deltas), `docs/audio-profile.md`; plus `git log`/`git status` at HEAD `34ae71f`, `src/` listing, `CMakeLists.txt`, `scripts/check.py`, `tests/tile_plane_contract.c`, `tests/qualification_evidence_contract.py`, `tests/original_graphics_game_runner.py`, `tests/fixtures/original-tile-game/manifest.json`. No build, test, app, hardware, protected asset or external fetch ran. Confidence HIGH for repo observations; MEDIUM for route judgements.
