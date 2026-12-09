# v1.6 route comparison — which milestone next?

**Prepared:** 2026-12-09. **Basis:** repo at HEAD `448f2a0` (v1.5 archived), read-only; no build, test, app, manual re-read or hardware run. Labels: [S] primary-source fact as recorded in project research (manuals not re-read this session), [O] repo observation, [I] inference/recommendation, [U] unknown. Scores 1-5; risk 5 = highest. Deps 1 = unblocked now, 5 = deepest prerequisite chain.

## What changed since the v1.5 scoping

- [O] v1.5 delivered the synthetic raster, SCU sources, acceptance/frame/RTE and SLEEP wake; profile 6 reports `interrupts_available=1`, `hardware_timing_qualified=0`, name unchanged (`direct-load-sh2-provisional`).
- [O] Profile 6 already composes a frame headlessly: `tests/profile6_contract.c` `p6_compose` writes the VDP2 bitmap tuple plus one VDP1 sprite and reads the composed 320x224 frame through `vs_instance_copy_video_frame`. Profile 6 inherits the graphics path via `is_graphics_profile` (`src/core.c:117-120`).
- [O] The AppKit host admits profiles 3/4/5 only (`src/host/macos/appkit_host.m:361-363`), so any profile-6 graphics is a headless frame dump. Native authority was declined on 2026-12-09 and is a settled owner answer.
- [O] VDP2 admission is an exact per-profile tuple list; there is no CRAM storage and no CRAM bus window (`src/core.c:341-383`; no `25F0xxxx` window anywhere in `src/`).
- [O] VDP1 admits normal RGB sprites only: CMDCTRL 0000/8000, JP=0, CMDPMOD=0028; "no palette, blending or color calculation is admitted" (`docs/graphics-profile.md:249-251`).
- [O] No 68000, no SCU DMA, no address-error exception, no cache model, no guest CD. SCU DMA, slave CPU, NMI, SMPC and sprite-end are named in the raster not-modelled mask (`include/virtuasaturn/core.h:232`); the SCSP unavailable mask includes sound CPU, DSP, FM, LFO, noise and DMA (`src/core.c:766-772`).
- [O] Budgets are healthy: headless gate 46 tests, 300 s; Phase 27 headless 7.471 s; installed copy 221,024 of 262,144 B (41,120 free); 58 s canonical deadline untouched and not remeasured. v1.5 was 4 phases / 13 plans.

## Ranked routes

| Route | Value | Headless verif. | Risk | Deps | Rights | Cost | Verdict |
|---|---|---|---|---|---|---|---|
| **(a1) CRAM + 16-colour cell NBG0** (+ scroll) | 4 | 4 | 3 | 1 | Low | M-L: 3-4 ph, ~10 plans | **Recommend as v1.6** |
| (a2) Indexed-colour sprites, per-dot priority, command-list control | 3 | 4 | 3 | 2 (needs a1 CRAM) | Low | M-L: 3 ph | Defer to v1.7; do not combine with a1 |
| (b) 68000 sound CPU + driver-style audio (SCSP DSP/FM/LFO) | 3 now / 4 long | 2 | 5 | 4 | Med-High | L: 2+ milestones | Not next |
| (c) Boot/media Tier 0 (authored disc, area code, open HLE boot) | 2 | 2 | 4 | 5 | High | L | Not next; owner-gated |
| (d) Machine fidelity bundle (SCU DMA, address errors, on-chip peripherals, cache, cycle timing) | 3 | 2-3 | 4 | 3 | Low-Med | L | Split; only DMA is a credible slice, and it is not next |
| (e) Qualification/product (native authority, canonical evidence, adopter value) | 3 but 0 capability | 5 (it is evidence) | 4 | blocked by an owner stop | none new | S if granted | Not a route while the 2026-12-09 answer stands |
| (f) Debt-only (WARNING-1, WARNING-2, WR-01) | 2 | 5 | 1 | 1 | none | S: 1 ph, 2-3 plans | Fold as phase 0, not a milestone |

**Column notes.** Value is contribution to the core value and to unblocking later routes, not end-user value alone. Verifiability is "can an independent oracle exist without hardware or protected assets". Cost is agent/phase effort, not calendar time.

## Strongest case against each route

**(a1) Tile plane.** [I/O] The payoff is a headless byte array: profile 6 is not host-admitted and native authority is declined, so a scrolling plane is a frame dump like every other recent deliverable. It is a third synthetic device slice on a machine that still cannot run ordinary Saturn software (no boot, no 68000, no CD, no cycle timing), and its cell-mode cycle tuple needs fresh manual work right after the project had to correct its bitmap tuple (Phase 19 recheck -> Phase 20 Result A). If that tuple later needs another correction, the admission matrix is repaced twice. Counter: it is the only route that adds observable content with literal-table oracles, it shares the CRAM seam with a2, and the v1.5 objection ("interrupts will repace it") is now obsolete because interrupts exist.

**(a2) Indexed sprites / priority / list control.** [I/O] Palette sprites look like today's RGB sprites, so the visible delta over a1 is small; the real differentiator (per-dot priority) only became observable because a1 gives it a second plane. It touches the VDP1 command list, the most complex bounded device, and replaces the current negative/out-of-surface coordinate fault with clipping in some profile, risking the existing sprite/erase/compose evidence. Equal-priority tie order and the flip anchor remain [U] in the project's own research.

**(b) 68000 + driver audio.** [I/O] It is a second CPU core, a new toolchain target, a rights review, and a driver protocol with no primary-source oracle, on top of a cadence model the project does not have. The SH-2 compiled-C oracle path does not exist for 68k, so expectations would be same-team. The SCSP already produces deterministic PCM; DSP/FM/LFO arithmetic is absent from the fetched manual text and would be model policy. It improves no existing claim and adds the largest weakly-oracled surface in the project.

**(c) Boot/media Tier 0.** [I/O] Tier 0 is an authored disc plus an HLE boot stub, not Saturn boot: the project's own research says the CD-block wire protocol has no reachable primary oracle and the IP/area/security flow comes from rights-bearing Sega material. It needs the CD block, area-code handling and a rights review, and retail media stays an explicit stop. The weakest oracle would sit on the most legally exposed surface, and the result would be labelled "open boot", not compatibility.

**(d) Machine fidelity bundle.** [I/O] Address-error delivery would reinterpret the typed-fault contract that roughly twenty existing fault tables assert, across every profile; cycle timing has no oracle and hardware is declined, so it can only ever be a labelled model; cache has almost no functional effect at this level; DMA arbitration rules are described qualitatively only. The one checkable piece (DMA bytes + IST completion) is smaller than a1 and invisible, and the rest is unfalsifiable engineering.

**(e) Qualification/product.** [I/O] The owner declined native authority on 2026-12-09; re-asking hours later without materially new evidence contradicts the standing "do not re-ask settled choices" rule. Canonical evidence is bound to a historical v1.3 source and cannot be regenerated on macOS without `--native`. The actual adopter blocker is license/visibility/publication, which is an owner stop, not an engineering route; no adopter has demonstrated demand.

**(f) Debt-only.** [I/O] No deferred item is shown to have produced a false pass; it is harness robustness and one stale portability guard. Harness edits unbind retained evidence, and qualification paperwork has dominated elapsed time before. WR-01 cannot be closed without native authority, so the milestone would end with the same accepted residual. It advances nothing in the core value.

## Recommendation

[I] **v1.6 = (a1) tile background plane: CRAM + 16-colour cell NBG0 + scroll, proven by a profile-6 original guest that dumps literal pixels, with debt as phase 0.** Phases: (0) debt fold, (1) CRAM window + admission matrix + independent CRAM/cell vectors, (2) cell plane decode, scroll and composition beside the unchanged bitmap and sprite paths, (3) original profile-6 guest, installed/headless qualification, preservation and closure.

**Why.** It is the only candidate that adds new observable content with table-literal oracles at low rights exposure; it is unblocked now; it finally makes profile 6 produce something a person can look at (headless), and it builds the CRAM seam that a2 needs. It also spends the v1.5 raster: a guest can pace its scroll on VBlank, which was impossible before.

**Debt: fold, do not milestone.** [I] Phase 0 closes WARNING-1 (SH-2 proof CTests registered only under `if(UNIX)` + `if(TARGET virtuasaturn-sh2-run)` while `scripts/check.py` names them unconditionally in REQUIRED/HEADLESS — `CMakeLists.txt:71,719-738`) and WARNING-2 (add one synthetic negative-control class to the installed interrupt validator). WR-01 stays accepted with its native-authority trigger; it cannot be fixed headless. This is 2-3 plans, not a milestone.

**Conditions.**
1. Owner approves v1.6 scope and roadmap separately, per the scoping protocol; this document starts nothing.
2. Implement in the shared VDP2 path but admit the cell tuple on **profile 6 only** in v1.6. Profiles 1-5 stay byte-identical; do not touch `appkit_host.m`, so no native authority is needed.
3. Phase 1 is a research gate on the cell-mode cycle tuple: re-read the VDP2 tables, record a compliant tuple with its citation, and if none can be established keep 44EF/FFFF and label the cycle claim model policy. Do not invent a tuple (the bitmap-tuple correction is the precedent).
4. CRAM power-on contents and mode-0 write mirroring are model policy ([S] recorded: 2K words, word/long access only, writes mirrored to the second half); reset to zero and document.
5. No bound raised: headless count literal updated deliberately, 300 s headless and 58 s canonical untouched, installed 40 s untouched, copy cap 262,144 with 41,120 B free. A new guest/consumer must fit by compaction, not by raising the cap.
6. The demo is headless and labelled so; no audio in profile 6, no hardware timing, no native/AppKit claim, no new dependency or protected asset.
7. a2 (indexed sprites, priority, list control) is planned as v1.7 and only after a1's CRAM window and admission matrix exist.

**What would change the ranking.**
- [I] Owner grants native authority -> add profile-6 host admission and an app-visible pace; (e) rises to a bounded question, not a milestone.
- [I] A primary source contradicts CRAM size/access or the cell tuple -> rescope phase 1 before implementation.
- [I] Phase 1 shows the exact-match admission extension changes any profile 1-5 digest -> stop; make admission a per-profile matrix in its own phase first.
- [I] Copy headroom falls below ~8 KB when the new guest/consumer lands -> compact or ask before raising the cap.
- [I] Owner wants a short milestone instead -> run (f) as one phase, then a1; do not let debt become a habit milestone.
- [I] An adopter, release or publication decision appears -> (e) rises; (b)/(c) stay gated behind rights and cadence.
- [I] A licensed, hardware-referenced test suite appears -> (d) rises and cycle timing becomes arguable.

**Strongest case against this recommendation.** [I] It is another invisible milestone on a machine that cannot run ordinary Saturn software: a fourth synthetic device slice whose only observer is a test harness, while the project has already spent v1.4 and v1.5 on headless foundations and the owner has declined the native evidence that would make any of it visible. If the owner values demonstrated machine truth over visible content, the honest alternative is (d) SCU DMA (guest-visible bytes plus a real IST source) or (f) as a short consolidation; if the owner values product progress, the honest alternative is to reopen (e) with a real adopter or release decision. The counter is that a1 is the cheapest credible step that both adds content and builds the seam the next two graphics routes need, and that (d)'s checkable part is smaller while its unverifiable part is larger.

---
**Provenance:** Read on 2026-12-09: `AGENTS.md`, `.planning/AUTONOMY.md`, `.planning/PROJECT.md`, `.planning/ROADMAP.md`, `.planning/STATE.md`, `.planning/wiki/rolling-priorities.md`, `.planning/wiki/route-takeaways-2026-12-v1.5.md`, `.planning/milestones/v1.5-MILESTONE-AUDIT.md`, `docs/qualification.md` (v1.5 sections), `docs/graphics-profile.md`, `src/core.c`, `src/scu.h`, `include/virtuasaturn/core.h`, `tests/profile6_contract.c`, `CMakeLists.txt`, `scripts/check.py`, `src/host/macos/appkit_host.m`, and prior research `.planning/research/v1.5-scope/ROUTE-COMPARISON.md`, `v1.3-scope/GRAPHICS.md`, `v1.3-scope/AUDIO.md`, `v1.3-scope/BOOT-MEDIA.md`, `v1.3-scope/FIDELITY.md`, `v1.4-scope/DEBT-VERIFICATION.md`. Confidence MEDIUM-HIGH: route and preservation facts are repo-observed; primary-source claims are as recorded by earlier research and were not re-read; no build, test or app ran.
