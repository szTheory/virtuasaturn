# v1.7 scope synthesis — indexed-colour sprites, priority, and a visible frame

**Prepared:** 2026-12-09 | **Status:** revised after adversarial review and owner-supplied cross-project advice; owner approval pending. No milestone started. Headless-only. Labels: [S] source fact, [O] repo observation, [I] inference/recommendation, [U] unknown.

## Recommendation

**v1.7 = Indexed-colour sprites, sprite-vs-background priority, and a visible frame** (Phases 32–37, six phases). Add **profile 8** (`direct-load-sh2-indexed-provisional`) built on profile 7: 4bpp/16-colour colour-bank sprites with a pinned `CMDCOLR` bank and CRAM lookup, a real per-pixel priority comparator against NBG0 (`PRINA` 0–7, fixed `PRISA=2`), and system clipping to the 512x256 surface. Profiles 1–7 keep their behavior and digests except deliberate identity/test-literal updates.

The milestone also adopts the owner's cross-project advice where it is verified and bounded: an **earliest human-visible result** (a build-tree headless PPM/WAV artifact from an existing original guest), a **LibFuturo fit refresh** (docs-only, no adapter code), **process brakes** (STATE split, planning-prose digests, diagnosis-bounded retries, run IDs), and the **determinism floor** (two-process replay, time-unit versioning, fault stage/history).

**"Per-dot priority" here means** a per-pixel comparison of a **per-character** sprite priority against NBG0's `PRINA`. It does not include per-sprite priority-register selection (`PRISB`–`PRISD`), sprite-vs-sprite priority, or per-pixel sprite PR bits; those are deferred and must not be claimed.

Command-list control (JP next/assign/skip-next) is **cut to v1.8**. It is infrastructure with no standalone picture and would push the milestone past a coherent slice.

## Route comparison (owner gate)

Ratings separate **machine capability** (does it advance Saturn device fidelity?) from **developer observability** (can a person see the existing work?). They are not a single value axis; the choice is a value judgment for the owner.

| Route | Machine capability | Observability / verifiability | Risk | Verdict |
|---|---|---|---|---|
| **A. Indexed sprites + sprite-vs-NBG0 priority + clipping** | **4** | 4 | 3 | **Recommend** — the only near-term route whose dependency (CRAM + tile plane) just landed; builds the shared priority comparator; palette/priority/clipping rules are timing-independent |
| C. Headless observability (CLI run mode, PPM/PNG, example, contract fixes) | 0 | **5** | 2 | **Fold the smallest part into A as Phase 33** — cheapest answer to the "headless byte array" criticism and closes real contract drift; the full CLI/example route stays a v1.8 alternative |
| B. NBG1 second plane + priority comparator | 3 | 4 | 2 | Defer — a second copy of an existing capability, not a new class; two-plane cycle tuple is a fresh gate; rotation is a separate RBG class with no quantization source |
| D. Determinism/timing hardening | 0 | 5 | 1 | **Fold, not a milestone** — its prerequisites are feature decisions inside A; a standalone version adds no capability |
| E. 68K audio / boot-media / timing model / host breadth | low now | low | high | Defer — no trigger fired; oracles weak or rights/authority gated |

**Why A over C [I]:** the milestone slot should advance the machine, and A is the last near-term graphics slice whose dependency just landed. C's visibility benefit is captured by a bounded PPM/WAV phase without a new installed CLI surface. If the owner values visibility over Saturn coverage, C is the honest alternative and A moves to v1.8.

## What changes in the machine

- [O] VDP1 today admits only `CMDPMOD=0x0028` (mode 5 RGB, `ECD=0`, `SPD=0`), sequential `JP=0`, and faults on out-of-surface coordinates (`docs/graphics-profile.md:249-258`; `src/core.c:1404-1413`). VDP2 never compares priority: it validates `PRINA=1`/`PRISA=2` and applies a fixed sprite-over-background order (`src/core.c:1215-1237,1369-1383`).
- [S] `CMDPMOD` colour mode is bits 5–3: `000` = mode 0, 16-colour colour bank, 4bpp; `101` = mode 5 RGB. `CMDPMOD` has **no priority field**; bits 2–0 are colour calculation (`p06_30`). Sprite priority selects one of eight VDP2 sprite registers (`p09_20`).
- [S] `CMDCOLR` at +06H supplies the colour bank; 16-colour bank bits are 15–4. `CMDSRCA` = address/8 on a 0x20 boundary; `CMDSIZE` X is 5 bits of 8-pixel units (8–504 px), Y is 8 bits (1–255). Code 0 is transparent; end code `0xF` (4bpp) ends a row on its second occurrence; `ECD=0` with `SPD=1` is prohibited (`p06_34`, `p06_35`, `p06_40`, `p06_50`, `p06_60`).
- [S] VDP2 resolves priority per dot; larger 3-bit number wins; 0 is transparent. At equal priority Table 11.1 orders **Sprite → RBG0 → NBG0 → …**, so a sprite wins a tie with NBG0 (`p11_10`; re-verify in the gate).
- [O] The tile renderer writes `0` for transparent and `cram[...] & 0x7fff` for opaque (`src/vdp2.c:143-175`), so an opaque black CRAM entry `0x0000` is indistinguishable from transparent. Composition reads that pre-rendered frame and the sprite surface without any priority comparison (`src/core.c:1369-1383`). **A per-pixel opacity/priority source is required before PRI-02 can be implemented.**
- [O] The public drawing surface `[0x05C80000,0x05CC0000)` is contract-tested as RGB555 words for RGB profiles (`docs/graphics-profile.md:46-50`; `tests/graphics_profile_contract.c:240,495-500`). Indexed profile 8 needs a stated surface encoding; it must not silently change profiles 1–7.
- [O] `vs_instance_copy_video_frame` already works for profiles 6/7 (`src/core.c:757-793`), but no headless CLI or installed example emits a frame (`src/headless.c:1066-1082`; only test-only producers exist). A bounded PPM/WAV path is the visible-result addition.

## Research gate — no oracle freezes before these are cited or labelled model policy

1. **Surface encoding (SPR-06).** Choose one: (a) VDP1 writes the raw 16-bit colour-bank word and composition decodes through CRAM, preserving hardware fidelity but changing the profile-8 raw-surface contract and requiring a per-pixel priority/opacity representation; or (b) VDP1 expands the palette to RGB555 at draw time, preserving the current surface contract but freezing CRAM at draw and still requiring a priority source. **Recommendation [I]: (a) raw word + composition decode**, with the profile-8 surface contract documented; (b) is the fallback if the gate cannot pin the bank/PR layout.
2. **Per-pixel opacity/priority source (PRI-02).** The tile plane must expose opacity (including opaque black) and its `PRINA` value to composition. Options: set a marker bit in the internal tile frame (mask before public publication), or add a side opacity/priority plane. **Recommendation [I]:** marker bit plus an opaque-black test; no new public buffer.
3. **Priority tie order.** Re-read Table 11.1 and pin "sprite wins a tie with NBG0"; label any unstated tie as model policy. Flip anchor: pin or label model policy [U].
4. **`CMDCOLR` bank subset.** The manual's 16-colour bank is 12 bits; CRAM has 2048 entries (128 palettes of 16). Admit a pinned 7-bit palette subset and fault out-of-range banks as model policy, or cite a narrower mapping.
5. **`SPCTL`/`SPCLMD`/`SPTYPE` for indexed mode.** Pin the admitted tuple and the 16-bit/dot vs 8-bit/dot rule; `SPCLMD=1` mixed palette/RGB is prohibited with 8-bit/dot data (`p09_21`). Do not inherit the RGB tuple by accident.
6. **CRAM write-effective point.** State whether composition reads CRAM live or at draw, and test before/on/after a CRAM store.
7. **Raster sample point.** Keep the tile plane trigger-latched for profile 8 or move to per-unit sampling; correct the doc sentence that currently describes only the bitmap path (`docs/graphics-profile.md:317-320` vs `src/vdp2.c:147-175`).

## Phase shape (6 phases, 32–37)

- **Phase 32 — Boundary, process brakes and determinism floor.** Run the owed v1.6 security/Nyquist passes; correct the profile-7 public-contract rows; close the cheap v1.6 folds (five-offset refusal test, PNCN0 render/admission assertion, orphan `vs_vdp2_cram_decode`, fixture recipe, baseline HEAD/counts, installed-payload measurement); land the two-process digest replay with a mutation twin, the no-mutable-globals lint, the versioned time-unit record, the irregular-partition test, the fault-stage/event ring and the harness self-tests; split `STATE.md`, exclude planning prose from `covered_digest`, replace numeric retry quotas with a diagnosis-bounded stop, record run IDs, and prune stale `build/` trees. No graphics behavior change.
- **Phase 33 — Visible frame artifact.** A build-tree-only headless `--frame` path (or tiny example consumer) runs one existing original guest on profile 7 and writes a PPM under `build/`, <=215,040 B, with metadata, a wrong-pixel and a truncated-frame control; optional profile-5 WAV. Not installed, not committed, no AppKit, no release claim. This is the earliest human-visible result.
- **Phase 34 — Research gate, profile 8 and 4bpp indexed draw.** Settle gate items 1–7; add profile-8 enum/name/query, inheritance and preservation; `CMDPMOD` mode-0 admission; `CMDCOLR` bank; CRAM lookup; 4bpp source decode and span; transparency/end codes/`ECD`/`SPD`; the surface encoding and per-pixel priority/opacity representation.
- **Phase 35 — Sprite-vs-background priority and clipping.** Real per-pixel comparator; `PRINA` 0–7; tie order; opaque-black/transparent distinction; system clipping edges; profiles 1–7 keep faulting.
- **Phase 36 — Original guest and independent oracle.** Original assembly guest exercising an indexed sprite, a bank, a priority tie and a clipped edge; independent Python oracle with a mutating self-check.
- **Phase 37 — Proof and closure.** Copy-tree mutant ladder; installed branch fit-or-de-scope; final headless/sanitizer gates; preservation digests; a final indexed-frame PPM artifact; LibFuturo fit refresh and extension requests (docs-only, no adapter code); qualification record.

## Requirement candidates (22)

**BOUND** — BOUND-01: v1.6 security/Nyquist debt is closed or explicitly re-dispositioned. BOUND-02: the profile-7 public contract and the cheap v1.6 folds are corrected with no behavior change. BOUND-03: two fresh processes produce identical frame/PCM/CPU/interrupt digests, a one-byte mutation twin fails, the no-mutable-globals lint passes, and the time units are named/versioned. BOUND-04: the baseline HEAD/counts and installed payload are recorded; no bound is raised. BOUND-05: process brakes land (STATE split, planning-prose digest exclusion, diagnosis-bounded retry policy, run IDs) and bookkeeping falls below 45% of commits in this milestone. BOUND-06: `docs/libfuturo-fit.md` is refreshed from the current pinned header and the extension requests are recorded; no dependency or adapter is added.

**OBS** — OBS-01: a build-tree headless frame path runs one existing original guest on profile 7 and writes a bounded PPM (<=215,040 B) with profile/tick/frame-id/geometry/stride metadata; optional profile-5 WAV. OBS-02: the PPM equals the `vs_instance_copy_video_frame` bytes under a pinned RGB555→8-bit rule; a wrong-pixel and a truncated-frame control fail closed.

**SPR** — SPR-01: profile 8 is a public enum/name/query, inherits profile 7, and preserves profiles 1–7 behavior/digests except the deliberate identity/test-literal updates. SPR-02: `CMDPMOD` admits mode 0 only; other modes fault before publication. SPR-03: `CMDCOLR` supplies a pinned palette bank; CRAM index is `bank*16+code`; out-of-range faults atomically. SPR-04: 4bpp decode is 2 pixels/byte, high nibble left; source span and address rules are pinned. SPR-05: code 0 is transparent; end code `0xF` ends a row on its second occurrence; `ECD`/`SPD` combinations are admitted only as pinned. SPR-06: the profile-8 surface encoding is pinned in the gate and documented; indexed pixels reach RGB555 through the pinned CRAM lookup, and the public raw-surface contract is profile-8-specific.

**PRI** — PRI-01: `PRINA` admits 0–7; `PRISA=2` stays fixed; 0 is transparent. PRI-02: priority is compared per pixel; larger wins; equal priority gives the sprite the tie; transparent pixels fall through, and opaque black is distinguishable from transparent. PRI-03: literal `PRINA=0/1/2/3` frames pin transparent/above/tie/below at the same coordinates, including an opaque-black case. PRI-04: out-of-surface coordinates clip to 0..511/0..255 for profile 8; profiles 1–7 keep faulting.

**QUAL** — QUAL-01: an original assembly guest reaches literal indexed/priority frames through the public C contract in <=4096-tick chunks. QUAL-02: an independent Python oracle recomputes the frame with its own address arithmetic; its self-check mutates one row and requires disagreement. QUAL-03: a copy-tree mutant ladder falsifies each named rule with an owning assertion; compile failures/timeouts never count. QUAL-04: final headless and focused sanitizer gates pass on frozen source, preservation digests are recorded, installed evidence fits or records a measured de-scope, the final PPM artifact is produced, and the unobserved boundary is stated.

## Exclusions

Command-list control (JP modes, `CMDLINK`, call/return) — v1.8; 8bpp/256-colour unless the gate pins its mapping; per-sprite priority-register selection (`PRISB`–`PRISD`); sprite-vs-sprite priority; user clipping (`Clip=1`/`Cmod`); `Pclp=1`; mesh, HSS, Gouraud, colour calculation; CRAM modes 1–3; NBG1/RBG rotation; the full installed CLI/preview/example route; a LibFuturo adapter or dependency; native/AppKit; audio in profile 8; hardware timing; retail/firmware/disc boot; any new dependency or protected asset.

## Conditions

1. No time, size or tick bound raised. Headless count literal updated deliberately; 300 s headless and 58 s canonical deadlines unchanged; 200,000-tick caps unchanged.
2. Profiles 1–7 behavior and digests preserved except the deliberate profile-6 unknown-id update (8→9), the profile-7 contract-doc corrections, and identity/test-literal updates required by the new profile.
3. `appkit_host.m` untouched; no native authority requested.
4. Phase 34 is a research gate: no oracle or requirement freezes before gate items 1–7 are cited or labelled model policy.
5. Installed evidence is **pre-de-scoped**: only 1,107 B of slack remains against the 40,000 B guard, so an installed branch is not planned unless a bounded compaction recovers the guard; record exact numbers either way.
6. New tests register without `UNIX`/`TARGET` guards; no fourth WARNING-1 instance.
7. The visible artifact is build-local, <=215,040 B, not installed or committed; it proves presentation, not correctness.
8. Pushing the unpushed docs commit or any new commit requires owner approval; no tag or release is created.
9. No LibFuturo adapter, vendoring or shared-API change in v1.7; the fit refresh is docs-only and the extension requests are proposals.

## Strongest case against

[I] This is another headless-only graphics slice on a machine that still cannot run ordinary Saturn software; profile 8 is not host-admitted, so the payoff is a frame dump. Indexed sprites look like today's RGB sprites at a glance; the visible delta is mostly the priority tie, opaque-black correctness and clipping edges. The `SPTYPE`/PR bit layout and the 8bpp sprite-to-CRAM mapping are the least-documented parts of the route, and clipping changes the existing fault contract. The mutant ladder proves sensitivity to imagined mutations, not correctness. The cross-project advice's strongest point is that a visible result should come first; this scope answers it with one PPM/WAV phase, but the milestone still ends as a headless device slice rather than a program a person can play.

**Counter [I]:** the PPM/WAV phase is the earliest lawful visible result under the rights and native-authority stops, and it becomes the acceptance surface for every later graphics phase. The indexed-sprite slice is the only remaining near-term route whose dependency just landed, it builds the shared priority comparator that NBG1 would otherwise build first, and its palette/priority/clipping rules are timing-independent and survive any later timing model. The alternative — a whole observability milestone — adds no machine capability and can be revisited at v1.8.

## Dispositions

- **Adversarial review** ([ADVERSARIAL.md](ADVERSARIAL.md)): route ranking reconciled by separating machine capability from observability; surface-encoding contradiction fixed by making SPR-06 gate-decided; missing per-pixel opacity fixed by gate item 2 and PRI-02/PRI-03; "per-dot priority" overclaim fixed by the explicit definition; over-packed scope fixed by cutting command-list to v1.8 and splitting boundary from the gate.
- **Cross-project advice** ([wiki page](../../wiki/cross-project-advice-2026-12.md)): adopted the visible artifact, fault stage/ring, harness self-tests, process brakes, LibFuturo fit refresh, time-unit versioning, replay and build hygiene; rejected the unmodified-program-in-week-one, state-format freeze, real-time target, branch/worktree and 300-line-cap advice as inapplicable or premature.

## Provenance

[ROUTE-A-INDEXED-SPRITES.md](ROUTE-A-INDEXED-SPRITES.md), [ROUTE-B-SECOND-PLANE.md](ROUTE-B-SECOND-PLANE.md), [ROUTE-C-HOST-ADMISSION.md](ROUTE-C-HOST-ADMISSION.md), [ROUTE-D-DETERMINISM.md](ROUTE-D-DETERMINISM.md), [ROUTE-E-DEFERRED.md](ROUTE-E-DEFERRED.md), [ADVERSARIAL.md](ADVERSARIAL.md), [advice lenses](advice/), [cross-project advice wiki](../../wiki/cross-project-advice-2026-12.md). Repo at HEAD `34ae71f`; owner standing scoping protocol in `.planning/AUTONOMY.md` and `.planning/wiki/milestone-scoping-protocol.md`. Primary-source claims are as recorded by the route memos (infochunk VDP1/VDP2 manual pages), not re-fetched by this synthesis. No build, test or app ran. Confidence MEDIUM-HIGH.
