# v1.8 adversarial review of the draft synthesis

**Prepared:** 2026-12-10. Read-only: no build, test, source edit or commit. Labels: [S] explicit in a cited source, [O] repo observation, [I] inference/model policy, [U] unknown.

## 1. Is A-minus-8bpp one capability or two?

**Objection.** Command-list control is VDP1 control flow; per-sprite priority is VDP2 compositing. They share no seam of the kind that justified v1.6→v1.7 (CRAM→tile→priority). The only shared artifacts are a profile-9 identity and one guest/oracle phase. On that reading A is two slices bundled to fill a slot, and B is the only single-theme graphics option.

**Counter and amendment.** Both halves are fields of the same 16-word VDP1 command record. The engine reads the record today only to accept `0x0000`/`0x8000` [O: `src/core.c:1670`], and reads `CMDCOLR` only to validate palette bits [O: `src/core.c:1684`]. Command-list control teaches it to read the JP field; per-sprite priority teaches it to honour the `CMDCOLR` PR field. That is one theme — "decode the command record" — but it holds only if PR is in `CMDCOLR`. The memo says sprite-data `PR2-PR0` selects one of eight registers [S: `p09_20` per Route A]; the repo's frozen profile-8 gate forces `CMDCOLR` bits 15-14 (PR) to zero [O: `src/core.c:1684`], and the docs say "RGB selects sprite priority register zero" [O: `docs/graphics-profile.md:275`]. The carrier and width of PR are unresolved, and the draft advertises eight registers without pinning them. If PR is a 2-bit `CMDCOLR` field (the repo's reading), only S0-S3 are reachable in 4bpp [I]; if it is sprite data, it is not a command-record field and A is not one theme. This is a gate item, not a settled [S]. Counter to the split: two milestones mean two profile churns and two preservation digests; the bundle's only honest justification is one gate and one profile 9. State that trade rather than leaving it implicit.

## 2. Is the [U] call-return detail a freeze blocker?

**Yes, and the draft applies a double standard.** It cuts 8bpp because the sprite→CRAM mapping is [U] [S: Route A §2], yet ships call/return whose return-address storage, unmatched-return behaviour and depth>1 are also [U] [S: Route A §2]. The gap is larger than admitted: skip-call and skip-return have unstated stack effects too, and the manual only says nesting is one level and calls in subroutines are prohibited [S: `p06_10`].

A one-level call model *can* be honest without the [U] — define the return target as "the record after the call" and label it model policy — but then the oracle's call/return cases verify model policy, not hardware, exactly the objection that killed 8bpp. The consistent move is to cut call/return and skip-call/skip-return from the hardware claim: JP next/assign/skip-next/skip-assign are fully [S] and still deliver "tables anywhere, skip an entry, shared list". If the owner wants call/return, keep it as a labelled model-policy sub-feature and exclude it from the frozen oracle.

## 3. Loop and exhaustion

**Premise correction: jump loops cannot defeat the caps.** The enforced fetch cap is `VS_GRAPHICS_COMMAND_WORDS_PER_LIST` = 4096 [O: `include/virtuasaturn/core.h:33`, `src/core.c:1589`]; every record costs 16 words, so a loop faults after 256 records regardless of revisits. The 256-record cap is not independently enforced — it is the same bound stated twice [O: `src/core.c:1667` increments `command_records`, but only the word cap is checked]. The real hazards are different:

- **Target validation is mandatory.** `CMDLINK` is a 16-bit VRAM address/8 [S: Route A §2]. `command_address + vdp1_word*2` is read from `vdp1_vram` with no range check [O: `src/core.c:1665`]; the array is `0x80000` [O: `src/core.c:56`]. An unvalidated link can address `0x7FFF8`, and a 16-word fetch there reads 24 bytes past the array. Rule: link*8 must be 32-byte aligned (low 2 bits zero [S: Route A §2]) and ≤ `0x7FFE0`; otherwise a typed fault.
- **The word cap is model policy.** Hardware has no per-list cap; a shared subroutine called 300 times would fault. Label it, and give a bad target and exhaustion distinct fault stages so the oracle can tell them apart.
- **The advance rule must move.** `finish_sprite_pixel` advances `command_address += 32` unconditionally [O: `src/core.c:1564`]; jumps require the next address to be computed at record decode, not at pixel finish.
- **Drop the "ring list the CPU need not rewrite" claim** [S: Route A §1]: a self-looping ring faults by design; re-entry needs END or a change command, not a JP back-edge.

## 4. Is per-sprite priority enough of a visible delta?

It is a real new picture: two sprites at different depths around NBG0 in one frame, literal-checkable. It is narrower than advertised — 2-bit PR gives S0-S3, not eight registers (see §1) — and it is not currently visible through the documented CLI: `--frame` admits `--profile 5|6|7` only [O: `src/headless.c:1163,1957`], and profile 8 already has no CLI path. Without extending `--frame`, the v1.8 delta is a test artifact, not a PPM the owner can look at. B's picture (parallax plus a sprite between two planes) is richer at lower risk. The draft's 3-vs-2 value gap is a judgement, not a measurement; present both pictures and let the owner choose.

## 5. Is the boundary phase real work?

**About 60% padding as scoped.** Doc truth-up is ~4 lines and real [S: Route C §4]; sanitizer isolation is real only if it actually isolates the load-sensitive child (the gate is 50.9-53.0 s of 58 s [S: Route E §1]) — a "record" is not work; the installed-budget plan is irrelevant to A, which adds no installed fixture [S: Route A §4]. Fold the truth-up and a *measured* sanitizer isolation into the research-gate phase, drop the installed plan, and keep profile-9 identity plus preservation digests as that phase's real content. That yields four phases, not five. Phase 32 was a *real* boundary phase — two-process replay, no-mutable-globals lint, versioned time units, a fault ring, harness self-tests [S: `PROJECT.md` Phase 32] — and v1.8 proposes none of that, so the precedent does not carry.

## 6. Are the exclusions right?

**8bpp cut: correct, but state the consequence** — it also removes the 256-colour picture and (on the repo's reading) any path to S4-S7, so the milestone's visible delta is priority only. **Timing defer: correct despite D's value 4**, because D's central artifact cannot be falsified by any evidence the project may obtain [S: Route D §5]; note that D's 4 is explicitly uncalibrated against A's 3 [S: `rolling-priorities.md:3`]. The draft misses D's cheap fold: write the same-cycle ordering contract and the timing questions as docs inside a route that has an oracle [S: Route D §5]. That is a real, low-risk addition.

## 7. Ignored routes

- **The split A1/A2.** The draft never offers "per-sprite priority only" as a milestone. It is the low-risk, visible, single-theme half (~1 field, reuses the comparator and CRAM), while command-list is the [U]-bearing half. This is the strongest omission.
- **`--frame` profile 9 admission** (above): a missing deliverable, not an alternative.
- **A showcase guest on existing capability** — no new machine capability, richer authored scene; thin, but cheaper than B and C and it uses the v1.7 PPM seam. Mention and reject.
- Boot Tier 0, 68K audio, host breadth and LibFuturo are correctly deferred; the draft's reasons match Route E.

## Dispositions

1. **ADOPT:** re-theme A as "the VDP1 command record" only if the gate pins PR in `CMDCOLR`; otherwise split and recommend priority-only.
2. **ADOPT:** cut call/return and skip-call/skip-return from the hardware claim, or label the return target model policy and exclude it from the frozen oracle. Do not ship an unlabelled [U] after cutting 8bpp for the same class of gap.
3. **ADOPT:** add jump-target validation (32-byte alignment, ≤ `0x7FFE0`); state that the 4096-word cap is the sole enforced bound and is model policy; give bad-target and exhaustion distinct fault stages; move the advance rule to decode time.
4. **ADOPT:** fold the boundary phase into the research gate; drop the installed-budget plan; make sanitizer isolation measured or drop it.
5. **ADOPT:** add `--frame` profile 9 admission to closure, or state the artifact is harness-only.
6. **ADOPT:** fold D's docs-only same-cycle order contract and timing questions.
7. **AMEND:** present A's and B's pictures side by side; retract the claim that A's value 3 vs B's 2 is settled; note D's rating is uncalibrated.
8. **AMEND:** state the 8bpp cut's consequence (S4-S7 and 256-colour lost); correct "eight registers" to the pinned width.
9. **REJECT:** keep the 256-record counter as reported work info, but stop calling it an independent bound.

## Verdict

The draft recommendation is directionally right but not ready for the owner as written. Keep A, but amend it: re-theme it around the command record, cut or label call/return, add the target-validation and single-bound rules, fold the boundary phase, add the `--frame` admission and the docs-only timing fold, and present B's richer picture honestly rather than behind a 3-vs-2 rating. If the gate cannot pin PR's carrier in `CMDCOLR`, the honest recommendation is the split — per-sprite priority now, command-list in v1.9 — not the bundle.
