# Route B — NBG1 second plane and cross-plane priority (v1.8)

**Prepared:** 2026-12-10 | **Status:** scoping research only; no build, test, app, PDF or hardware ran. **Labels:** [S] primary-source fact (archived Sega VDP2 manual, infochunk HTML, page cited), [O] repo observation, [I] inference/recommendation, [U] unknown. **Verdict [I]:** technically the cheapest credible second plane and highly verifiable, but the weakest v1.8 value case; do not make it v1.8 unless the owner explicitly wants a richer visible frame over new capability.

## 1. Capability delta

A second 16-colour cell plane adds, concretely:

- **Parallax.** Two independently scrolled 512x512 tile maps at different rates — the first real depth cue the machine can produce. One plane can only translate the whole background.
- **Inter-plane occlusion.** A sprite can sit *between* two backgrounds (NBG0 above, NBG1 below), which one plane cannot express at all: today every background pixel is either behind or in front of every sprite.
- **Distinct content.** Two independent PNTs (map 0 and map 1) instead of one 64x64 cell grid repeated over the screen.
- **A multi-screen priority comparator and multi-screen cycle allocation** — the structural prerequisite for NBG2/NBG3/RBG0, and the first time the machine resolves more than two layers.

It does **not** add: rotation/line scroll, 2x2 cells, 256/2048/32768 colours, colour calculation, windows, mosaic, or the PNT special-priority (PR) bit. It is a second copy of the existing plane class, not a new class [I].

## 2. Primary-source contract (pin before any oracle freezes)

| Fact | Value | Label |
|---|---|---|
| CHCTLA NBG1 fields | bits 13-12 `N1CHCN=00` (16 colours), 11-10 `N1BMSZ`, bit 9 `N1BMEN=0` (cell), bit 8 `N1CHSZ=0` (1x1); CHCTLB is NBG2/3+RBG0, not NBG1 | [S] p04_50 |
| Display-conflict refusals | NBG1 cannot display if NBG0 is 2048/32768/16.77M colours; NBG3 cannot display if NBG1 is 2048/32768 | [S] p04_50 |
| PNCN1 `0x032` | `0x8000` (1 word, aux mode 0, supplements 0); layout identical to PNCN0 bit-for-bit | [S] p04_62 |
| PNT base | MPABN1 `0x044` (A low byte, B high byte), MPCDN1 `0x046`; MPOFN bits 6-4 = NBG1 map offset; 1x1 page/1 word/1x1 cell address = bits 6-0 x `2000H` | [S] p04_82, p04_83, p04_80 Table 4.8 |
| Character base | character number x `0x20`; shared with NBG0, no per-plane character base | [I] carried from v1.6 |
| Scroll | SCXIN1 `0x080`/SCXDN1 `0x082`/SCYIN1 `0x084`/SCYDN1 `0x086`; 11-bit integer + 8-bit fraction, fraction truncated (not rounded); values past the plane repeat it | [S] p05_10 |
| Priority registers | PRINA `0x0F8` bits 10-8 = NBG1, bits 2-0 = NBG0. **PRINB `0x0FA` is NBG2 (2-0)/NBG3 (10-8); PRIR `0x0FC` is RBG0 — neither is needed for NBG0-vs-NBG1** | [S] p11_10 |
| Tie order | Sprite > RBG0 > NBG0 > NBG1 > NBG2 > NBG3; larger 3-bit value wins; 0 is transparent | [S] p11_10 Table 11.1 |
| Enable/transparency | BGON bit 1 `N1ON`; bit 9 `N1TPON=0` makes dot 0 transparent; a screen whose ON bit is 0 is skipped even if its slot is in the cycle pattern | [S] p04_10 |
| VRAM allocation | both planes read the same 256 KiB window at `0x05E00000`/`0x25E00000`; RAMCTL `CRMD=00` undivided is admitted; distinct PNT bases (map 0 vs map 1) are required for distinct content, shared characters are fine | [S] p03_40; [I] layout policy |
| Cycle tuple | 1 PN + 1 CG read per cycle at 16 colours 1x; codes `0000`/`0001` PN NBG0/NBG1, `0100`/`0101` CG NBG0/NBG1, `1110` CPU, `1111` NA; after PN at T0 a CG may take T0-T2, after PN at T2 a CG may take T0-T3/T6-T7 | [S] Tables 3.2/3.3/3.4/3.5 |
| Candidate tuple | CYCA0L `0415`, CYCA0U `EFFF` (T0 NBG0 PN, T1 NBG0 CG, T2 NBG1 PN, T3 NBG1 CG), CYCB0L/U `FFFF` | [I] placement; codes [S] |
| Summing rule | the manual gives none beyond "in just proportion"; the A1/B1 half of the cycle registers is ignored when VRAM is not split | [S] p03_31, p03_35 |
| Hardware behaviour of the tuple / undivided-VRAM scheduling | unobserved | [U] |

**What would settle the [U]s:** the same thing that would settle the existing profile-7 tuple — a cycle-accurate VRAM-bus source or authorized hardware. Neither exists, so the tuple stays a contract marker, exactly as v1.6 recorded.

## 3. Payoff

- **Observable:** a PPM through the existing `--frame` path showing two layers at different scroll rates, a sprite occluding the near plane while the far plane shows through, and a literal tie pixel. That is a visibly richer frame than today's single plane, and it is the first frame where depth ordering is legible.
- **Verifiable:** literal pixel tables at overlap, tie, `PRINA=0`, per-plane `BGON` clear, wrap at 511/512, and distinct map bases. Rules are timing-independent and survive any later timing model.
- **Playable:** nothing. The AppKit host admits profiles 3-5 only [O `src/host/macos/appkit_host.m:361-363`], so profile 9 is headless-only. The payoff is a better dump and a stronger oracle, not a program a person can play.
- **To whom:** the owner reviewing a PPM, and future phases that need a multi-layer comparator. No external adopter gains anything new.

## 4. Cost and risk

- **Genuinely reusable decode.** `vdp2_tile_render_internal` (41 lines) hardcodes map base 0 and one scroll pair. Parameterizing it over (PNT base, SCX/SCY, BGON bit, priority) is ~20-30 lines; the 4bpp nibble, PNT decode, CRAM index, flips and dot-0 rule need no change. This is a parameterization, not a copy [O `src/vdp2.c:164-204`].
- **Admission surface.** New write masks and readable set for `0x032`, `0x044`, `0x046`, `0x080`-`0x08E`; NBG1 fields inside CHCTLA/PLSZ/MPOFN/CRAOFA/BGON; a second exact tuple. ~40 lines in `src/core.c` [O `1209-1254`, `423-462`].
- **PRINA admission must split by field.** Today profile 8 validates the whole word `<= 7` and latches `word & 7` [O `core.c:404-406, 1472`]. Profile 9 must admit only bits 10-8 and 2-0 and latch both fields; keeping the whole-word rule would make NBG1 priority unsettable. Profile-8 literals stay valid (`0x0010` is a reserved bit 4) but the rule now differs per profile.
- **Composition.** A three-layer pick in tie order (iterate sprite, NBG0, NBG1; strictly-greater replaces) subsumes the current two-layer function; a second latched priority and a second marked tile frame (**+143,360 B heap**, calloc'd instance, no installed-copy impact) [O `core.c:35-95`, `1535-1653`].
- **Oracle cost: one extended oracle, not a second independent one.** The decode rule is identical; a second Python oracle would duplicate rather than triangulate. Extend `tests/original_tile_game_runner.py` (~300 lines today) with a two-plane path plus an independently written priority/tie literal table (~250-400 lines of change).
- **Budget pressure.** +1 profile, +1 fixture/guest, +1 mutant ladder, ~6-10 tests: headless 61 -> ~68-71 under the unchanged 300 s deadline. The uncharged tile pre-render doubles (71,680 samples per plane per trigger), so measure the gate before assuming the deadline holds.
- **Profile churn.** `profile6_contract` asserts id 9 is unknown [O `tests/profile6_contract.c:84`]; profile 9 moves it to 10, plus name/machine/query/predicate and preservation-digest updates. Build on 8 (recommended) or on 7 if indexed sprites should not be inherited.
- **Estimated phases:** 4-5.

## 5. Strongest case against

[I] **This buys the least new machine capability of any near-term route.** The v1.7 argument for NBG1 was that it would build the shared priority comparator with lower device risk than touching VDP1. That comparator now exists and is tested (Phase 35); extending it to a third layer is a generalization, not a seam. What remains is a second copy of a decode the project already owns, at the same 16 colours, same 8x8 cells, same CRAM — one more scroll plane out of four. The machine still cannot run ordinary Saturn software, still has no host admission, and still produces only a frame dump. The question's own framing ("PRINB/PRIR/PRINA fields") overstates the register work: NBG0-vs-NBG1 needs PRINA alone; PRINB is NBG2/3 and PRIR is RBG0, so building them would add dead surface with no consumer. The two-plane cycle tuple is a fresh research gate whose hardware behaviour is unobserved either way, and pinning it buys contract fidelity, not behaviour. Meanwhile the real v1.8 alternatives — command-list control with 8bpp, the full observability CLI, or the timing model — each add a *different* capability class, and the project has a measured history of bookkeeping cost for each new profile/fixture/oracle ladder. Choosing NBG1 also invites "why not NBG2/3 and RBG0" scope creep in the same milestone.

## 6. Ratings

| Axis | Score | Basis |
|---|---|---|
| Value | **2 / 5** | second instance of an existing class; comparator already landed; headless-only; prior v1.7 rating of 3 predates both the comparator and the PRINB correction |
| Verifiability | **4 / 5** | timing-independent literal tables; strong NBG1 source coverage; soft spots are VRAM layout policy and the unobserved tuple behaviour |
| Risk | **2 / 5** (5 = highest) | low device risk; real risks are profile churn, the PRINA field split, and doubling an uncharged pre-render |

## 7. What would have to be true

- The owner explicitly values a visibly richer frame (parallax + inter-plane occlusion) over VDP1 breadth or developer observability.
- The milestone goal is stated as "a better picture", with the existing PPM path as the acceptance surface — not "broader Saturn capability".
- The owner accepts a second copy of an existing plane class as the milestone's machine delta.
- The PRINA field split and `0415/EFFF` are accepted as the pinned contract (they can be: codes are [S]; placement is labelled [I]).
- The map/VRAM layout (PNT map 0 vs map 1, shared characters after `0x4000`) is accepted as model policy.
- Budget absorbs ~5 phases and ~8 tests without raising the 300 s deadline, measured at the gate.
- **Or:** the owner intends to continue to NBG2/NBG3/RBG0 and wants the plane-parameterized renderer and multi-layer comparator now as a platform.

## 8. Sketch phase shape (5 phases)

1. **Research gate and profile 9 identity** — pin CHCTLA/PNCN1/map/scroll/PRINA fields, the `0415/EFFF` tuple and the VRAM layout policy; add the profile enum/name/query, unknown-id literals 9->10, preservation digests.
2. **NBG1 admission and parameterized plane render** — new masks/readable set, second exact tuple, map-base and scroll parameters, NBG1 render, display-conflict refusals, atomic publication and last-good retention.
3. **Cross-plane priority** — three-layer pick with Sprite > NBG0 > NBG1, per-field PRINA validation, second latched priority, second marked frame, opaque-black per plane, literal three-layer frames.
4. **Original two-plane guest and independent oracle** — two PNTs, VBlank-paced independent scroll, parallax/occlusion/tie/`PRINA=0` cases; extended Python oracle with a mutating self-check.
5. **Proof and closure** — mutant ladder (plane-base swap, scroll sign, map unit, compare/tie, enable bit, PNCN1 polarity), preservation digests, headless/sanitizer gates, a two-plane PPM artifact, qualification record and the unobserved boundary.

**Provenance.** Re-read: `.planning/PROJECT.md`, `.planning/wiki/rolling-priorities.md`, `.planning/AUTONOMY.md`, `docs/tile-profile.md`, `docs/graphics-profile.md`, `docs/api-contract.md`, `src/vdp2.c/.h`, `src/core.c` (admission `353-462`, masks `1209-1254`, composition `1440-1662`), `tests/profile6_contract.c`, `.planning/research/v1.6-scope/SUMMARY.md`, `.planning/research/v1.7-scope/{SUMMARY,ROUTE-B-SECOND-PLANE}.md`. Manual pages fetched 2026-12-10: V2 `p03_31`, `p03_34`, `p03_35`, `p04_10`, `p04_50`, `p04_62`, `p04_70`, `p04_80`, `p04_82`, `p04_83`, `p05_10`, `p10_10`, `p11_10`, `p16_10`. Cell packing and the `0x20` character unit carried from the v1.6 record. Other emulators were not used. Confidence: HIGH for NBG1 registers/priority/cycle codes; MEDIUM-HIGH for the tuple placement and VRAM layout; LOW/[U] for tuple hardware behaviour.
