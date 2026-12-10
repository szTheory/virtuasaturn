# v1.7 scope draft synthesis — indexed-colour sprites and per-dot priority

**Prepared:** 2026-12-09 | **Status:** DRAFT for adversarial review; not owner-approved, no milestone started. Headless-only. Labels: [S] source fact, [O] repo observation, [I] inference/recommendation, [U] unknown.

## Recommendation

**v1.7 = Indexed-colour sprites and per-dot priority** (Phases 32–35, four phases). Add **profile 8** (`direct-load-sh2-indexed-provisional`) built on profile 7: 4bpp/16-colour colour-bank sprites with a pinned `CMDCOLR` bank and CRAM lookup, a real per-pixel priority comparator against NBG0 (`PRINA` 0–7, fixed `PRISA=2`), a bounded command-list subset (JP next/assign/skip-next), and system clipping to the 512x256 surface. Profiles 1–7 stay byte-identical.

This is the route whose dependency (CRAM + tile plane) just landed, and per-dot priority only became observable once v1.6 gave it a second layer. It is also the last near-term graphics slice in the current ladder.

## Ranked alternatives

| Route | V/H/R | Verdict | Why not now |
|---|---|---|---|
| **A. Indexed sprites + per-dot priority + bounded command list** | 4/4/3 | **Recommend** | — |
| B. NBG1 second plane (+ priority comparator) | 3/4/2 | Defer; explicit owner alternative | A second copy of an existing capability, not a new class; two-plane cycle tuple is a fresh gate; rotation is a separate RBG class with no quantization source |
| C. Headless observability (CLI run mode, PPM/PNG, example) | 4/4-5/2 | Defer most; fold a minimal artifact | Adds zero machine capability; creates a public CLI surface; strongest point (visibility) is answered cheaply by a frame artifact in the proof phase |
| D. Determinism/timing hardening | 3/5/2 | Fold, not milestone | Its three "prerequisites" are feature decisions inside A; a standalone milestone adds no capability and repeats the debt-only objection |
| E. 68K audio / boot-media / timing model / host breadth | low now | Defer | No trigger fired; oracles weak or rights/authority gated |

## What changes in the machine

- [O] VDP1 today admits only `CMDPMOD=0x0028` (mode 5 RGB, `ECD=0`, `SPD=0`), sequential `JP=0`, and faults on out-of-surface coordinates (`docs/graphics-profile.md:249-258`; `src/core.c:1404-1413`). VDP2 never compares priority: it validates `PRINA=1`/`PRISA=2` and applies a fixed sprite-over-background order (`src/core.c:1215-1237,1369-1383`).
- [S] `CMDPMOD` colour mode is bits 5–3: `000` = mode 0, 16-colour colour bank, 4bpp; `101` = mode 5 RGB. `CMDPMOD` has **no priority field**; bits 2–0 are colour calculation, and sprite priority selects one of eight VDP2 sprite registers (`p06_30`, `p09_20`).
- [S] `CMDCOLR` at +06H supplies the colour bank; 16-colour bank bits are 15–4. `CMDSRCA` = address/8 on a 0x20 boundary; `CMDSIZE` X is 5 bits of 8-pixel units (8–504 px), Y is 8 bits (1–255). Code 0 is transparent; end code `0xF` (4bpp) ends a row on its second occurrence; `ECD=0` with `SPD=1` is prohibited (`p06_34`, `p06_35`, `p06_40`, `p06_50`, `p06_60`).
- [S] VDP2 resolves priority per dot; larger 3-bit number wins; 0 is transparent. At equal priority Table 11.1 orders **Sprite → RBG0 → NBG0 → …**, so a sprite wins a tie with NBG0 (`p11_10`). `PRISA` is sprite register 0; `PRINA` is NBG0 priority.
- [S] `CMDCTRL` JP values: `000` next, `001` assign, `010` call, `011` return, `100` skip next, `101` skip assign, `110` skip call, `111` skip return; `CMDLINK` is the target/8. System clipping is the model-policy 512x256 drawing area; user clipping (`Clip=1`/`Cmod`) is deferred (`p06_30`, `p06_32`).
- [O] New seam work stays in the existing `src/vdp1`-in-`core.c` + `src/vdp2.c` split: profile-8 gated admission, a palette lookup helper, and a composition comparator. No new subsystem.

## Decision points the research gate must settle before any oracle freezes

1. **CRAM write-effective point (P2).** Expand the palette to RGB555 at VDP1 draw time (keeps the existing 16-bit surface contract; CRAM frozen at draw) or store index+priority and expand at composition (CRAM live; changes the raw drawing-framebuffer contract and its tests). **Recommendation [I]:** expand at draw time for v1.7, preserving the surface contract; label the sampling point model policy and test before/on/after CRAM writes.
2. **Plane raster sample point (P3).** Tile NBG0 is trigger-latched at FBCR=3 (`src/vdp2.c:147-175`), while bitmap NBG0 is sampled live per composition unit (`docs/graphics-profile.md:317-320`). Declare one rule for the whole frame; recommendation: keep trigger-latched for profile 8 and correct the doc sentence, deferring per-unit sampling.
3. **Priority tie order and flip anchor.** Pin Table 11.1's sprite-wins-tie claim [S]; pin the sprite H/V flip anchor or label it model policy [U]. Do not freeze a priority oracle before this.
4. **`CMDCOLR` bank subset.** The manual's 16-colour bank is 12 bits; CRAM has 2048 entries (128 palettes of 16). Admit a pinned 7-bit palette subset and fault out-of-range banks as model policy, or cite a narrower mapping.
5. **Command-list JP value table.** The fetched page lists the fields but not the full value table; re-read it in the gate. Admit next/assign/skip-next only.

## Phase shape (4 phases, 32–35)

- **Phase 32 — Boundary, determinism floor and research gate.** Run the owed v1.6 security/Nyquist passes; correct the profile-7 public-contract rows; close the cheap v1.6 folds (five-offset refusal test, PNCN0 render/admission assertion, orphan `vs_vdp2_cram_decode`, fixture recipe, baseline HEAD/counts, installed-payload measurement); land the two-process digest replay with a mutation twin, the no-mutable-globals lint, the versioned time-unit record and the irregular-partition test; pin P1–P5 above or label them model policy.
- **Phase 33 — Profile 8 and 4bpp indexed draw.** Profile-8 enum/name/query, inheritance and preservation; `CMDPMOD` mode-0 admission; `CMDCOLR` bank; CRAM lookup; 4bpp source decode and span; transparency/end codes/`ECD`/`SPD`; raw word vs expanded surface per the gate.
- **Phase 34 — Per-dot priority, clipping and command list.** Real per-pixel comparator; `PRINA` 0–7; tie order; system clipping edges; JP next/assign/skip-next; `CMDLINK` alignment; call/return refused.
- **Phase 35 — Guest, oracle and proof.** Original assembly guest exercising an indexed sprite, a bank, a priority tie and one command-list mode; independent Python oracle with a mutating self-check; copy-tree mutant ladder; installed branch fit-or-de-scope; final headless/sanitizer gates; qualification record and a PPM frame artifact for visibility.

## Requirement candidates (21)

**BOUND** — BOUND-01: v1.6 security/Nyquist debt is closed or explicitly re-dispositioned. BOUND-02: the profile-7 public contract and the cheap v1.6 folds are corrected with no behavior change. BOUND-03: two fresh processes produce identical frame/PCM/CPU/interrupt digests, a one-byte mutation twin fails, the no-mutable-globals lint passes, and the time units are named/versioned. BOUND-04: P1–P5 are cited or labelled model policy before any oracle freezes.

**SPR** — SPR-01: profile 8 is a public enum/name/query, inherits profile 7, and preserves profiles 1–7 byte-identically. SPR-02: `CMDPMOD` admits mode 0 only; other modes fault before publication. SPR-03: `CMDCOLR` supplies a pinned palette bank; CRAM index is `bank*16+code`; out-of-range faults atomically. SPR-04: 4bpp decode is 2 pixels/byte, high nibble left; source span and address rules are pinned. SPR-05: code 0 is transparent; end code `0xF` ends a row on its second occurrence; `ECD`/`SPD` combinations are admitted only as pinned. SPR-06: indexed pixels reach RGB555 through the pinned CRAM lookup and the surface contract is stated.

**PRI** — PRI-01: `PRINA` admits 0–7; `PRISA=2` stays fixed; 0 is transparent. PRI-02: priority is compared per pixel; larger wins; equal priority gives the sprite the tie. PRI-03: literal `PRINA=0/1/2/3` frames pin transparent/above/tie/below at the same coordinates. PRI-04: out-of-surface coordinates clip to 0..511/0..255 for profile 8; profiles 1–7 keep faulting.

**CMD** — CMD-01: JP next and skip-next are admitted; a skipped command draws nothing and advances. CMD-02: JP assign uses `CMDLINK*8`, requires 0x20 alignment and an in-VRAM target, and stays inside the existing record/word caps. CMD-03: call/return and skip assign/call/return are refused; `CMDLINK` is zero for non-assign commands.

**QUAL** — QUAL-01: an original assembly guest reaches literal indexed/priority/command frames through the public C contract in <=4096-tick chunks. QUAL-02: an independent Python oracle recomputes the frame with its own address arithmetic; its self-check mutates one row and requires disagreement. QUAL-03: a copy-tree mutant ladder falsifies each named rule with an owning assertion; compile failures/timeouts never count. QUAL-04: final headless and focused sanitizer gates pass on frozen source, preservation digests are recorded, the installed branch fits or records a measured de-scope, a PPM artifact is produced, and the unobserved boundary is stated.

## Exclusions

8bpp/256-colour unless the gate pins its mapping; per-sprite priority-register selection (`PRISB`–`PRISD`); JP call/return; user clipping (`Clip=1`/`Cmod`); `Pclp=1`; mesh, HSS, Gouraud, colour calculation; CRAM modes 1–3; NBG1/RBG rotation; the full headless CLI/preview/example route; native/AppKit; audio; hardware timing; retail/firmware/disc boot; any new dependency or protected asset.

## Conditions

1. No time, size or tick bound raised. Headless count literal updated deliberately; 300 s headless and 58 s canonical deadlines unchanged; 200,000-tick caps unchanged.
2. Profiles 1–7 byte-identical except the deliberate profile-6 unknown-id update (8→9) and profile-7 contract-doc corrections.
3. `appkit_host.m` untouched; no native authority requested.
4. Phase 32 is a research gate: no oracle or requirement freezes before P1–P5 are cited or labelled model policy.
5. Installed evidence is conditional on recovering the 40,000 B headroom guard; de-scope with exact numbers if it does not fit.
6. New tests register without `UNIX`/`TARGET` guards; no fourth WARNING-1 instance.

## Strongest case against

[I] This is another headless-only graphics slice on a machine that still cannot run ordinary Saturn software; profile 8 is not host-admitted, so the payoff is a frame dump. Indexed sprites look like today's RGB sprites at a glance; the visible delta is mostly the priority tie and clipping edges. Command-list control is infrastructure with no standalone picture. The `SPTYPE`/PR bit layout and the 8bpp sprite-to-CRAM mapping are the least-documented parts of the route, and clipping changes the existing fault contract. The mutant ladder proves sensitivity to imagined mutations, not correctness. Route C is the honest alternative: a bounded observability milestone adds no capability but finally makes the work visible and closes a real contract drift.

**Counter [I]:** Route C adds no machine capability and creates a public CLI surface; its strongest point is answered by producing a PPM artifact in Phase 35 at a fraction of the scope. The indexed-sprite slice is the only remaining near-term route whose dependency just landed, it builds the shared priority comparator that NBG1 would otherwise build first, and its palette/priority/clipping rules are timing-independent and survive any later timing model.

## Provenance

[ROUTE-A-INDEXED-SPRITES.md](ROUTE-A-INDEXED-SPRITES.md), [ROUTE-B-SECOND-PLANE.md](ROUTE-B-SECOND-PLANE.md), [ROUTE-C-HOST-ADMISSION.md](ROUTE-C-HOST-ADMISSION.md), [ROUTE-D-DETERMINISM.md](ROUTE-D-DETERMINISM.md), [ROUTE-E-DEFERRED.md](ROUTE-E-DEFERRED.md). Repo at HEAD `34ae71f`; owner standing scoping protocol in `.planning/AUTONOMY.md` and `.planning/wiki/milestone-scoping-protocol.md`. Primary-source claims are as recorded by the route memos (infochunk VDP1/VDP2 manual pages), not re-fetched by this synthesis. No build, test or app ran. Confidence MEDIUM-HIGH.
