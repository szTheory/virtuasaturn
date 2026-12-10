# Route A — VDP1 command-list control and sprite breadth

**Prepared:** 2026-12-10 | **Status:** candidate memo, no milestone started | **Mode:** ecosystem/feasibility | Headless-only.
Labels: **[S]** explicit in a cited source, **[O]** repo observation, **[I]** inference/model policy, **[U]** unknown.

## 1. Capability delta

Today the VDP1 path accepts exactly one sequential list: fetch starts at VRAM offset 0, each record advances `command_address += 32`, END is `0x8000`, and any `CMDCTRL` value other than `0x0000`/`0x8000` faults — so every JP mode is refused [O: `src/core.c:1664-1677,1564`; `docs/graphics-profile.md:249-259`]. The sprite layer has one priority for the whole surface: `S0PRIN` (`0x05F800F0` bits 2-0) fixed at 2, compared per pixel against NBG0's `PRINA` [O: `src/core.c:1619-1640`]. Only 4bpp colour-bank mode 0 and mode-5 RGB are admitted; 8bpp faults [O: `src/core.c:1679-1688`].

After this route:
- **Command-list control.** A guest can place tables anywhere on a 0x20 boundary, jump assign, skip an entry, call one subroutine and return, and build a ring/shared list that the CPU need not rewrite each frame. Still bounded by the existing 256-record/4096-word caps; a new visited/exhaustion rule must stop jump loops [S: JP modes below; I: bounds].
- **Per-sprite priority-register selection.** Each 16-bit palette sprite carries `PR2-PR0` and selects one of eight VDP2 sprite registers, so different sprites on one VDP1 surface can sit above *and* below NBG0 in the same frame. This is the real compositing delta [S: `p09_20`; O: today one register only].
- **8bpp/256-colour indexed sprites.** A frame can use colour mode 4, 8 bits/dot, 256 codes, end code `0xFF`, transparent `0x00`, `CMDCOLR` bank bits 15-8. It requires `SPTYPE` 8-F and `SPCLMD=0`; `SPTYPE` is a *global* VDP2 field, so a frame is all 16-bit/dot or all 8-bit/dot, never mixed [S: `p06_36`, `p06_34`, `p06_35`, `p09_21`].
- **Sprite-vs-sprite priority: no new capability.** VDP1 has no per-command priority field; overlap is resolved by command order, later overwrites earlier, which the engine already does [S: `p06_10`, `p06_30`, `p06_40`; O: `docs/graphics-profile.md:267-268`]. "Sprite-vs-sprite priority" as a priority-number comparator would be a non-hardware model, not fidelity.

## 2. Primary-source contract (must be pinned before any oracle freezes)

| Fact | Value | Label / source |
|---|---|---|
| JP field | `CMDCTRL` bits 14-12: 000 next, 001 assign, 010 call, 011 return, 100 skip-next, 101 skip-assign, 110 skip-call, 111 skip-return | [S] `p06_10`, `p06_20` |
| Jump next | advance to table at +0x20; `CMDLINK` ignored | [S] `p06_10` |
| Skip | "the command table read ends there and the table is not processed"; `CMDLINK` ignored for skip-next/skip-return | [S] `p06_10` |
| `CMDLINK` | 16-bit at +0x02; value = VRAM address / 8; table is 0x20-aligned so low 2 bits are 00 | [S] `p06_20` |
| Call/return depth | "Nesting by jump call is 1st level"; "Jump calls in subroutines are prohibited" | [S] `p06_10` |
| Return-address storage, unmatched return, depth >1 | not stated on the fetched pages | [U] — settle with a hardware test or a documented stack/return register |
| Per-sprite priority | eight `S0PRIN`-`S7PRIN` at `0x05F800F0`-`F6`, 3 bits each (even bits 2-0, odd 10-8), selected by sprite-data `PR2-PR0`; missing bits = 0; RGB selects S0 | [S] `p09_20`; route's "PRISB-PRISD" maps to S1PRIN-S3PRIN [I] |
| `SPTYPE` | 0-7 = 16-bit/dot, 8-F = 8-bit/dot; priority bits per type; `SPCLMD=1` prohibited with 8-bit/dot | [S] `p09_10`, `p09_21` |
| Priority tie order | Sprite > RBG0 > NBG0 > NBG1 > NBG2 > NBG3; equal priority uses table order; priority 0 transparent | [S] `p11_10` |
| Colour modes | 000=16-colour 4bpp, 010=64, 011=128, 100=256 8bpp, 101=RGB 16bpp; all others prohibited | [S] `p06_36` |
| 8bpp codes | transparent `00H`; end code `FFH`; row ends on second end code; ECD=0 makes it undrawn, ECD=1 draws it; ECD=0 with SPD=1 prohibited | [S] `p06_35`, `p06_34` |
| 8bpp `CMDCOLR` | colour bank occupies bits 15-8; low 8 bits of the 16-bit result are written | [S] `p06_40` |
| 8bpp -> CRAM index | how the 16-bit bank word maps to the 2048-entry CRAM is not on the fetched pages; the v1.7 gate already lists it unobservable | [U] — settle with the VDP2 CRAM address map (`p10_10`) or a hardware test; this is the freeze blocker |
| `SPCTL` tuple | profile 8 pins `SPCTL=0x0000` (`SPCLMD=0`, `SPTYPE=0`); 8bpp needs an `SPTYPE` 8-F tuple | [O] `src/core.c:1376-1379`; [I] exact tuple is gate-decided |

## 3. Payoff

**Most observable:** per-sprite priority. A literal frame with one sprite above NBG0 and another below it at the same time is a genuinely new compositing picture, checkable by literal pixels and an independent oracle. 8bpp is visibly richer (256 vs 16 colours) and checkable by CRAM lookup and literal pixels, but its mapping may be model policy, not hardware truth. Command-list control is infrastructure: it makes authored lists smaller/reusable and enables ring-buffer animation, observable through `command_records`/`command_words`, fault stage and an oracle, but it produces no new picture by itself. Sprite-vs-sprite adds nothing beyond the existing later-wins order.

**To whom:** the owner, reviewers and future implementers. A headless PPM artifact can show the frames (v1.7 Phase 33 seam), but this remains headless-only: no retail boot, no hardware timing, no native host, no program a person can play.

## 4. Cost and risk

- **Code surface:** `src/core.c` command fetch/validate (`1664-1704`) plus jump state, call slot and loop/exhaustion bounds (~150-250 lines); priority extraction and `SxPRIN` admission (~100); 8bpp source decode, end code, span and surface encoding (~100-150); profile plumbing in `core.h`/`core.c`/`vdp2.c` (~50-100); docs (`graphics-profile.md`, `api-contract.md`); tests (~500-1,000). Total roughly 1,000-1,500 lines, ~15-20% of `src/`.
- **New profile likely required:** the project uses one-way profiles (8 built on 7), so v1.8 likely adds profile 9 built on 8, with enum/name/inheritance/query, reset/load and preservation digests. Extending profile 8 in place would break the preservation rule.
- **Oracle:** the Python oracle/mutant pattern already exists (`tests/indexed_oracle_self_check.py`, `tests/indexed_mutant_contract.py`, `tests/fixtures/original-indexed-game/oracle.py`) and can be extended. Command-list and priority frames are oracle-friendly; 8bpp cannot be frozen until the gate pins the mapping, and a model-policy oracle would verify the model, not hardware.
- **Rights:** no new exposure; cite manual pages, do not copy. No protected asset, dependency or SDK material.
- **Budget:** headless gate is 61 tests / 300 s; new tests must fit. Installed copy has 1,107 B slack against the 40,000 B guard, so no installed branch — pre-de-scope. Build tree ~2.5 GB.
- **Phase count:** 5-6 (6 if 8bpp survives the gate; 5 if it is cut).

## 5. Strongest case against

The route bundles three unrelated capabilities with different risk: infrastructure (command-list), a small compositing delta (per-sprite priority), and the least-documented piece (8bpp). The 8bpp sprite-to-CRAM mapping is explicitly unobservable in the v1.7 gate boundary; freezing it would turn a model policy into a hardware-fidelity claim, which this project's evidence discipline forbids. "Sprite-vs-sprite priority" is a category error — VDP1 has no comparator, overlap is command order, and the engine already does later-wins — so the route either delivers nothing new there or invents a non-hardware model. Meanwhile the machine still cannot run ordinary Saturn software; this is another headless device slice whose visible payoff is a frame dump, not a playable program. v1.7 already cut command-list to v1.8 to keep its slice coherent; re-adding it plus 8bpp plus per-sprite priority risks repeating the over-packing. Opportunity cost is real: NBG1, the full observability route, or the timing model may return more value and verifiability per unit of risk. The rolling priorities rated this near route 3/4/3, and the 8bpp half is gated on an unknown.

## 6. Ratings (1-5; risk 5 = highest)

| Axis | Rating | Why |
|---|---:|---|
| Value | **3** | Per-sprite priority is a real new picture; 8bpp is visible; command-list is infrastructure with no standalone picture; sprite-vs-sprite is a non-feature |
| Verifiability | **3** | Command-list and priority frames are literal/oracle-checkable; 8bpp is capped by the [U] mapping, and any 8bpp oracle may verify only model policy |
| Risk | **4** | Heterogeneous scope, one [U] freeze blocker, new profile-9 preservation burden, no installed headroom, 300 s deadline |

## 7. What would have to be true

- The owner values VDP1 command breadth over observability/NBG1 for this slot.
- The gate pins the 8bpp -> CRAM mapping and the `SPTYPE`/PR bit layout from a primary source, **or** 8bpp is explicitly scoped as model policy with a labelled unknown and no hardware claim.
- "Sprite-vs-sprite priority" is dropped or redefined as per-sprite VDP2 priority-register selection.
- The route is split so command-list and per-sprite priority land independently, and 8bpp is cut if the gate fails.
- A new profile 9 preserves profile 8, the headless gate stays within 300 s, and the installed branch remains de-scoped.
- An original guest + independent oracle + mutant ladder can demonstrate the control flow and priority frames within the existing caps.

## 8. Sketch phase shape

1. **Research gate + profile 9 skeleton** — freeze JP/`CMDLINK`/call depth, `SPTYPE`/PR layout and the 8bpp mapping; add profile 9 enum/name/inheritance/query; preserve profile 8.
2. **Command-list control** — JP next/assign/skip/call/return, `CMDLINK` address/8, one-level call, loop/exhaustion faults, work counters.
3. **Per-sprite priority** — admit `SPTYPE`/PR bits and `S0PRIN`-`S7PRIN`, per-pixel selected priority vs NBG0, literal frames; drop/redefine sprite-vs-sprite.
4. **8bpp/256-colour sprites (conditional)** — mode 4, 8bpp decode, `0xFF` end code, `0x00` transparent, surface encoding, `SPTYPE` 8-F/`SPCLMD=0`, literal CRAM frames.
5. **Original guest + oracle + mutant ladder** — a guest using a jump/call list and two sprites at different priorities; independent Python oracle with a mutating self-check.
6. **Proof and closure** — final headless/sanitizer gates, preservation digests, docs, installed fit-or-de-scope, boundary statement.

---
*Provenance: repo at `48c2191`; primary-source claims from infochunk's archived Sega VDP1/VDP2 manual pages (`p03_10`, `p06_10`, `p06_20`, `p06_30`, `p06_34`, `p06_35`, `p06_36`, `p06_40`, `p09_10`, `p09_20`, `p09_21`, `p11_10`); no build, test or app ran. Confidence MEDIUM.*
