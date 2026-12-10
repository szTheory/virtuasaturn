# v1.7 adversarial review of DRAFT-SYNTHESIS.md

2026-12-09. Read-only: no build, test, app, source edit or owner question. Re-checked repo claims at HEAD `34ae71f` and read the draft, five route memos, `PROJECT.md`, `AUTONOMY.md`, the two wiki notes, `docs/graphics-profile.md`, `docs/tile-profile.md`, `docs/qualification.md`, `docs/api-contract.md`, `src/core.c`, `src/vdp2.c`, `include/virtuasaturn/core.h`, `tests/profile6_contract.c`, `tests/graphics_profile_contract.c`, `tests/tile_plane_contract.c`, `scripts/check.py`. Labels: [S] source fact, [O] repo observation, [I] inference, [U] unknown.

**Verdict: REVISE — do not proceed as-is, do not replace outright.** [I] Route A is defensible on device-coverage grounds, but the draft contains two BLOCK-level internal contradictions (surface encoding; NBG0 opacity), a decision-matrix inversion that favours Route C, and several unpinned facts presented as settled. Fix these before owner review.

## Ranked material objections

1. **The route ranking contradicts its own matrix, and the Route C counter is weak. [BLOCK/FIX]**
   [O] The draft rates A `4/4/3` and C `4/4-5/2` (draft:15-17), so C is equal value, better verifiability and lower risk — then recommends A. The project's recorded rating is A `3/4/3` and C `4/3/2` (`.planning/wiki/rolling-priorities.md:8,10`; `ROUTE-C-HOST-ADMISSION.md:69`). The draft raises A's value from 3 to 4 with no stated reason.
   [O] The counter (draft:74) says C "adds zero machine capability" — a value choice, not a refutation — and "creates a public CLI surface," but the CLI already has three modes (`src/headless.c:1064-1079`); adding a run mode is a bounded extension. "Answered by a PPM artifact in Phase 35" is not equivalent: a test-produced artifact is not a developer-runnable mode, arrives at milestone end, and does not by itself close the profile-7 contract drift (Route C memo §1-2). Steelmanned, C is the cheapest honest answer to the owner's repeated "headless byte array" criticism and to the core value's "host integration can be independently verified" (`PROJECT.md:82`).
   **Verdict:** FIX. Either choose C, or justify A's value on device-coverage grounds and reconcile the ratings; if A stands, fold a real minimal C (CLI run mode + profile-7 contract fix) into Phase 32, not only a PPM at the end.

2. **SPR-06 directly contradicts decision point 1 on the surface contract. [BLOCK]**
   [O] Draft:32 recommends "expand the palette to RGB555 at VDP1 draw time (keeps the existing 16-bit surface contract; CRAM frozen at draw)"; draft:49 (SPR-06) says "VDP1 writes the raw colour-bank word and composition decodes it through CRAM." These are different designs, not two phrasings.
   [O] The drawing surface at `0x05C80000` is guest-visible and contract-tested as RGB555 words (`docs/graphics-profile.md:46-50`; `tests/graphics_profile_contract.c:240,495-500`). Raw bank words change that contract; bit 15 becomes bank data, so the existing opaque test (`src/core.c:1376-1383`) and the `0x0000` transparency rule collide (bank 0/code 0 is also `0x0000`).
   **Verdict:** BLOCK until the gate chooses one. Rewrite SPR-06 to state the surface encoding, opacity rule and CRAM sampling point. Expand-at-draw is the lower-risk default; raw-word requires a new opacity rule and profile-8-only surface tests.

3. **Per-dot priority has no per-pixel NBG0 opacity source in the trigger-latched tile frame. [BLOCK]**
   [O] `vs_vdp2_tile_render` writes `0` for dot 0 and `cram[...] & 0x7fff` for opaque dots (`src/vdp2.c:143-175`); composition reads that pre-rendered frame as the background (`src/core.c:1379-1383`). An opaque CRAM entry `0x0000` (black) is written as `0`, indistinguishable from transparent. Draft:33 (P3) recommends keeping the trigger-latched path for profile 8.
   [I] PRI-02's "transparent pixels fall through" (draft:51) is then unimplementable correctly: with `PRINA=3`, an opaque black NBG0 dot would wrongly let the sprite show. The draft never names an opacity/priority plane.
   **Verdict:** BLOCK. The gate must add a per-pixel opacity/priority plane (e.g., bit 15 set for opaque tile dots), sample the tile plane live per composition unit, or explicitly de-scope opaque black. Do not freeze a priority oracle before this.

4. **"Per-dot priority" overclaims what is built. [FIX]**
   [O] `PRISA` is fixed at 2 and per-sprite register selection (`PRISB`-`PRISD`) is excluded (draft:7,51,59; `ROUTE-A-INDEXED-SPRITES.md:30-33`). Sprite priority is therefore a per-character constant; only NBG0's `PRINA` and per-dot opacity vary.
   [I] The genuinely new observables are `PRINA` 3-7 (NBG0 above sprites), `PRINA=0` (NBG0 hidden), the `PRINA=2` tie (sprite wins), clipping edges and indexed palette. Sprite-vs-sprite and per-pixel sprite priority are not built.
   **Verdict:** FIX. Rename to "indexed-colour sprites and an NBG0 priority comparator" or state the limitation in the milestone goal. The draft's own "strongest case against" (draft:72) already concedes the visible delta is mostly the tie and clipping.

5. **The milestone is over-packed: 21 requirements, 4 phases, two overloaded phases. [FIX]**
   [O] Phase 32 (draft:40) carries v1.6 security/Nyquist debt, profile-7 contract corrections, five cheap folds, the replay/lint/time-unit/irregular-partition work and the P1-P5 gate; Phase 34 (draft:42) carries PRI-01..04 plus CMD-01..03 (7 requirements). The route memo calls command-list control the de-scope candidate and says "if the budget is tight, split command-list control into v1.8" (`ROUTE-A-INDEXED-SPRITES.md:49,97`). Route D scopes the determinism fold at two plans plus three tasks, not a full phase (`ROUTE-D-DETERMINISM.md:66-80`).
   [I] Load-bearing: SPR-01..06, PRI-01..04, QUAL-01..04. De-scope candidate: CMD-01..03. BOUND-03 (replay/lint) is load-bearing for the new path; BOUND-04 (gate) is load-bearing; BOUND-01/02 are owed/cheap debt but not graphics capability.
   **Verdict:** FIX. Cut CMD-01..03 to v1.8 (18 requirements), or split Phase 32 into a debt phase and a gate phase. Pre-de-scope the installed clause (objection 11).

6. **The JP value table is unpinned; CMD oracles would be model policy presented as source. [FIX]**
   [O] The route memo says the fetched page lists fields but not the value table and must be re-read (`ROUTE-A-INDEXED-SPRITES.md:37`); its provenance rates the JP table MEDIUM from a web-search summary (`:100`). Draft:36 repeats "re-read it in the gate" but CMD-01..03 (draft:53) are written as settled.
   **Verdict:** FIX. The gate must fetch and quote the table or label CMD-01..03 model policy. Refusing call/return is safe either way; the admitted `000`/`001`/`100` values need a pinned source.

7. **The `CMDCOLR` bank mapping is a model-policy 7-bit subset, not a source fact. [FIX]**
   [O] The 16-colour bank is 12 bits while CRAM has 2048 entries (128 palettes of 16); the route memo calls the 7-bit subset an inference and says "fault out-of-range values as model policy" (`ROUTE-A-INDEXED-SPRITES.md:15`). Draft:49 states "CRAM index is `bank*16+code`" as if source.
   **Verdict:** FIX. The gate must pin which 7 bits are used (bits 15-9 or 10-4), the fault boundary (bank 127 vs 128), and the code-0 opacity rule in whichever surface design is chosen. Label SPR-03 model policy where it is not source.

8. **Tie order is promoted from [U] to [S] without re-fetching the source. [FIX]**
   [O] Route D records the priority tie order as `[U]` in project research (`ROUTE-D-DETERMINISM.md:52`); `docs/graphics-profile.md:270-276` and `docs/tile-profile.md:126` record only `PRINA=1`/`PRISA=2`, no tie. Draft:26,34 label Table 11.1's sprite-wins-tie claim `[S]`, but draft:78 says primary claims were "not re-fetched."
   **Verdict:** FIX. The gate must re-read `p11_10` and quote the table direction (front-to-back vs back-to-front). Do not freeze PRI-02 before this; the direction is the load-bearing fact, not the register offsets.

9. **The profile-8 rationale misstates the project's recorded rule, and the call-site list is missing. [FIX]**
   [O] The recorded rule is shipped-profile preservation plus profile 6's one-way name (`docs/api-contract.md:806,1012`) — profile 6 kept its name and gained interrupts. Profile 7 was added for a new device seam (`docs/qualification.md:2154`). "One new profile per capability" is not a recorded rule.
   [O] Extending profile 7 would change its capability record and v1.6 preservation digests; that is the real reason for profile 8, not a name contract. The draft's SPR-01 (draft:49) also omits the call sites the v1.6 review demanded: `is_sh2_profile`/`is_tile_profile` (`src/core.c:115-125`), `vs_vdp2_tile_profile_get` (`:860`), the profile-6 unknown-id edit (`tests/profile6_contract.c:84`), and the create/load/capability/copy gates.
   **Verdict:** FIX the rationale and enumerate the call sites; keep profile 8. Flag the new enum value and name as a one-way owner decision, as the v1.6 review did.

10. **The `SPCTL`/`SPCLMD`/`SPTYPE` tuple for indexed mode is never stated. [FIX]**
    [O] The route memo records `SPCLMD=0` (all palette) vs `1` (mixed), and `SPCLMD=1` is prohibited with 8-bit/dot data (`ROUTE-A-INDEXED-SPRITES.md:22`). The current composition gate requires `SPCTL=0x20` (`SPCLMD=1`) (`src/core.c:1222`). The draft's "what changes" (draft:23) lists the current tuple but never states profile 8's value; P1-P5 do not include it.
    **Verdict:** FIX. If indexed sprites need `SPCLMD=0`, the admission gate changes; add this to the gate's P-list.

11. **Installed evidence is near-impossible and QUAL-04's "fits or de-scopes" is not a meaningful acceptance criterion. [FIX]**
    [O] Measured payload is 221,037 B of 262,144 B; the 40,000 B guard caps at 222,144 B, leaving 1,107 B (`docs/qualification.md:2251-2276`; `ROUTE-C-HOST-ADMISSION.md:20`). The tile image alone is 8,472 B; a new sprite guest cannot fit without compaction, and Phase 32 mentions "installed-payload measurement" but no compaction plan.
    **Verdict:** FIX. Either add a concrete compaction task with a measured target, or pre-de-scope the installed branch and drop it from QUAL-04. Do not count a predetermined de-scope as evidence.

12. **The PPM artifact has no named size bound and is a weak substitute for Route C. [FIX]**
    [O] A 320x224 RGB555 PPM is about 215 KB; Route C notes that artifact-size bounds are new named limits, not raises of existing caps (`ROUTE-C-HOST-ADMISSION.md:47`). Draft:43,55 adds the artifact without a bound or storage rule.
    **Verdict:** FIX. Store in `build/`, name a size bound, state it is not installed or committed, and do not present it as equivalent to the Route C run mode.

13. **"Profiles 1-7 byte-identical" is overclaimed. [FIX]**
    [O] Appending enum value 8 changes `include/virtuasaturn/core.h:169-181`; the profile-6 unknown-id literal moves 8→9 (`tests/profile6_contract.c:84`); `is_sh2_profile`/`is_tile_profile` gain 8; the headless count literal moves (`tests/qualification_evidence_contract.py:867`). The draft's condition (draft:64) says "byte-identical except" the test edit, which is self-contradictory.
    **Verdict:** FIX. Say "profile behavior and preservation digests unchanged; the enum gains value 8 and the listed test/doc literals move deliberately."

14. **New-test runtime is unmeasured. [ACCEPT with measurement]**
    [O] The current headless run is 16.36 s of 300 s (`ROUTE-E-DEFERRED.md:18`), so headroom is large, but the tile mutant ladder alone measured 8.22 s plain / 14.01 s sanitized (`docs/qualification.md:2283-2285`). A replay, lint, irregular-partition test and a new mutant ladder add real time.
    **Verdict:** ACCEPT, but require a measured post-change headless time and test count in QUAL-04.

## Attacks that fail / what is sound

- **New dependency:** fails. The PPM writer and lint are dependency-free; the Python oracle already exists. No new dependency is proposed.
- **Native authority / hidden bound raise:** fails for the named caps. `appkit_host.m` is untouched, no native test is added, and the 300 s/58 s/200,000-tick/40,000 B bounds are not raised. The only unnamed new limit is the PPM artifact size (objection 12).
- **"Profile 8 is unnecessary":** fails as a rejection. Shipped-profile preservation and the new capability class justify a new profile; the rationale needs correction, not the choice.
- **"The mutant ladder proves correctness":** the draft already concedes it proves sensitivity, not correctness (draft:72). The independent oracle, literal frames and gate-before-oracle discipline are the right structure.
- **Headless-only scope:** consistent with the owner's 2026-12-09 native decline and the `appkit_host.m` boundary. No objection.
- **The v1.6 debt folds** (five-offset refusal, PNCN0 render/admission assertion, orphan `vs_vdp2_cram_decode`, fixture recipe, baseline HEAD/counts) are cheap, real and correctly identified.

## Bottom line

[I] **REVISE.** Do not proceed as-is: objections 2 and 3 are BLOCK-level internal contradictions that make the core design unimplementable as written, and objection 1 means the draft's own decision matrix favours Route C while the draft recommends A. Objections 5-13 are fixable before owner review.

[I] **The strongest single argument that v1.7 should be something else is Route C**, not because A is worthless but because the project has spent v1.4-v1.6 on headless foundations, the owner has repeatedly criticised headless byte arrays, and C is the cheapest honest answer that also closes the profile-7 public-contract drift. A short consolidation (v1.6 debt + observability) is the fallback. NBG1+priority is a legitimate owner choice but not clearly better than A.

[I] If A proceeds, the minimum revisions are: resolve the surface/opacity design (2,3); reconcile the ratings and state the value tradeoff (1); cut CMD to v1.8 and split Phase 32 (5); pin the JP table, bank bits and tie direction in the gate (6-8); add the SPCTL/SPCLMD decision and the profile-8 call-site list (9-10); pre-de-scope installed evidence (11); and fix the "byte-identical" language (13).
