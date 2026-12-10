# v1.8 draft synthesis (for adversarial review)

**Prepared:** 2026-12-10. Inputs: ROUTE-A/B/C/D/E memos in this directory. No build or test ran.

## Ratings as reported

| Route | Value | Verif. | Risk | Cost |
|---|---:|---:|---:|---|
| A — VDP1 command-list control + per-sprite priority (+ conditional 8bpp) | 3 | 3 | 4 | 5–6 phases, ~1,000–1,500 LOC |
| B — NBG1 second plane + cross-plane priority | 2 | 4 | 2 | 5 phases, ~100 LOC core + oracle extension |
| C — Observability/developer route | 3 | 5 | 2 | 4 phases, no core change |
| D — Timing model | 4 | 2 | 4 | 5–6 phases, ~1,200–2,000 LOC |
| E — Boundary/alternatives (default) | 3 | 4 | 3 | — |

## Draft recommendation [I]

**v1.8 = "VDP1 command-list control and per-sprite priority" (profile 9), with a boundary/contract-truth opening phase.**

Rationale:
1. Command-list control is the mechanism every real Saturn program uses to issue VDP1 commands; the engine today accepts exactly one flat list ending in END. It is documented [S] except the call-return storage detail [U].
2. Per-sprite priority (sprite-data PR2-PR0 selecting S0PRIN-S7PRIN) is the real compositing delta: sprites above *and* below NBG0 in one frame, literal-pixel checkable [S].
3. Both are timing-independent rules that survive any later timing model, and both reuse the existing oracle/mutant pattern.
4. **8bpp is cut** unless the research gate pins the sprite-to-CRAM index from a primary source; the v1.7 gate already records it unobservable [U]. A model-policy oracle would verify the model, not hardware.
5. **"Sprite-vs-sprite priority" is dropped**: VDP1 overlap is command order (later wins), already implemented; a comparator there would be a non-hardware model.
6. Boundary phase folds the cheap, real items: doc truth-up (61 tests, profile 7/8 in header comments, CLI profile list), sanitizer isolation record for the load-sensitive child, installed/builder budget plan. The 142-commit push stays an owner decision.

Draft phase shape (5):
1. Boundary, contract truth and profile 9 identity.
2. Command-list control (JP modes, CMDLINK, one-level call/return, loop bounds).
3. Per-sprite priority (SxPRIN admission, per-pixel selected priority vs NBG0, literal frames).
4. Original guest + independent Python oracle + mutant ladder.
5. Proof and closure.

Explicitly deferred: NBG1, timing model, observability route (only its ~4-line contract truth folds in), boot Tier 0, LibFuturo spike, host breadth.

## Alternatives to present to the owner

- **B — NBG1 second plane:** cheaper and more visible (parallax, sprite between planes), but value 2: a second copy of an existing plane class; invites NBG2/3 creep.
- **C — Observability/developer route:** no machine capability, but high verifiability and it makes every later graphics claim visible; thin for a milestone slot.

## Questions the adversarial pass must answer

1. Is A-minus-8bpp coherent, or is it two unrelated capabilities bundled (infrastructure + compositing)?
2. Is the [U] call-return storage detail a freeze blocker of the same severity as the 8bpp mapping?
3. Does command-list control create an unbounded loop/exhaustion hazard the current 256-record cap does not cover?
4. Is per-sprite priority enough of a visible delta to justify a milestone, or should B's picture win?
5. Is the boundary phase real work or bookkeeping padding?
6. What is the strongest alternative the draft ignores?
