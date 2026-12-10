# v1.8 scope synthesis

**Prepared:** 2026-12-10. Inputs: ROUTE-A/B/C/D/E memos, ADVERSARIAL.md, and a primary-source
re-check of the disputed VDP1 priority field. No build, test or app ran. Labels: [S] explicit in a
cited source, [O] repo observation, [I] inference/model policy, [U] unknown.

## Recommendation [I]

**v1.8 = "VDP1 command record and per-sprite priority" (profile 9), five phases.**

The milestone decodes two field groups of the same 16-word VDP1 command record that the engine
currently validates but does not honour:

1. **Command-list control** — `CMDCTRL` JP bits 14-12: next, assign, skip-next, skip-assign, with
   `CMDLINK` as a VRAM address/8. This is how real Saturn software builds shared and reusable
   lists; today exactly one flat list ending in END is admitted [O `src/core.c:1670`].
2. **Per-sprite priority** — the sprite data's PR bits, defined by `SPTYPE`, select one of eight
   VDP2 sprite priority registers, so sprites can sit above *and* below NBG0 in one frame [S].

The two are one theme ("the command record") and share one profile-9 identity, one guest/oracle
phase and one preservation set. Two milestones would mean two profile churns.

## Primary-source resolution of the disputed priority carrier

Route A placed the priority field ambiguously and the adversarial review suspected a 2-bit
`CMDCOLR` field. A direct read of the archived manual resolves it [S]:

- `CMDCOLR` (`p06_40`) carries **no field named priority**; it is the colour bank (16 bits, lower
  4 fixed to 0; 12/10/9/8 bits by mode). The repo's profile-8 mask that forces `CMDCOLR` bits 15-14
  to zero [O `src/core.c:1684`] is therefore correct for profile 8, not a misreading.
- Priority lives in the **sprite data** (the 16-bit words VDP1 writes): `SPTYPE` (`SPCTL` bits 3-0)
  sets how many PR bits exist — Type 0 = PR1-PR0 at bits 15-14, Type 1 = PR2-PR0 at bits 15-13;
  missing bits read as 0 [S `p09_10`, Figure 9.1].
- The PR value selects one of **eight** VDP2 sprite priority registers: PRISA `1800F0H`,
  PRISB `F2`, PRISC `F4`, PRISD `F6`, each holding two 3-bit values (bits 2-0 and 10-8)
  [S `p09_21`]. Value 0 is transparent; larger wins; a tie goes to the sprite [S `p11_10`].
- `SPCLMD=1` is prohibited with 8-bit/dot data [S `p09_21`].

Consequence: per-sprite priority is source-pinned and implementable. Profile 9 changes the
profile-8 surface reading (PR bits are now honoured) while profile 8 keeps its frozen contract.

## Ratings after the re-check

| Route | Value | Verif. | Risk | Note |
|---|---:|---:|---:|---|
| **A — VDP1 command record + per-sprite priority** | **3-4** | **4** | **3** | PR carrier now [S]; call/return cut; 8bpp cut |
| B — NBG1 second plane | 2 | 4 | 2 | second copy of an existing plane class |
| C — Observability/developer route | 3 | 5 | 2 | no machine capability |
| D — Timing model | 4 | 2 | 4 | central artifact unfalsifiable without hardware |
| E — boot Tier 0 / LibFuturo / host breadth | 2-3 | 2-3 | 2-4 | owner-gated or blocked |

D's 4 and A's 3 are not calibrated against each other; the value gap is a judgement, not a
measurement. B's picture (parallax plus a sprite between two planes) is richer than A's, and is
presented to the owner as a real alternative rather than hidden behind a rating.

## Phase shape (5)

1. **Research gate, contract truth and profile 9 identity.** Pin `SPTYPE` types/PR positions,
   PRISA-D fields, JP/link semantics and target rules; decide 8bpp out and call/return out; label
   every remaining `[U]`. Fold the ~4-line contract truth-up (`core.h` profiles 7/8, README test
   count, qualification `--frame` profile list), a *measured* sanitizer isolation for the
   load-sensitive `original_graphics_game_contract` child, and the docs-only same-cycle ordering
   contract from Route D. Add profile 9 enum/name/query/inheritance and preservation digests.
2. **Command-list control.** JP next/assign/skip-next/skip-assign; `CMDLINK` = VRAM address/8 on a
   32-byte boundary; mandatory target validation (32-byte aligned, ≤ `0x7FFE0`) before any fetch;
   next address computed at record decode, not at pixel finish; distinct typed faults for a bad
   target and for exhaustion; the 4,096-fetched-word cap stated as the sole enforced bound and as
   model policy.
3. **Per-sprite priority.** `SPTYPE` types 0 and 1; PR bits read from the surface word; PRISA-D
   admission; per-pixel selected priority vs NBG0; priority-0 transparency; sprite-wins tie;
   literal frames with one sprite above and one below NBG0 in the same frame.
4. **Original guest and independent oracle.** A jump/skip list driving two sprites at different
   priorities through the public C contract; an independent Python oracle with its own address
   arithmetic and a mutating self-check; a copy-tree mutant ladder counting compile failures and
   timeouts as not detected.
5. **Proof and closure.** Final headless and focused sanitizer gates on frozen source; preservation
   digests; `--frame` admits profile 9 and writes a PPM; installed evidence fits or records a
   measured de-scope; qualification record and unobserved boundary.

## Requirement candidates (~15)

**BND** — BND-01: the gate pins SPTYPE/PR positions, PRISA-D fields, JP/link semantics and the
target rule, and labels every remaining unknown before any oracle freezes. BND-02: the public
contract truth-up lands with no behavior change. BND-03: the sanitizer load sensitivity is
measured and isolated or recorded with an exact trigger; no bound is raised. BND-04: the same-cycle
ordering contract and timing questions are recorded as docs only.

**CMD** — CMD-01: profile 9 is a public enum/name/query built on profile 8; profiles 1-8 preserve
behavior and digests except deliberate identity/test literals. CMD-02: JP next/assign/skip-next/
skip-assign execute from `CMDCTRL` bits 14-12; `CMDLINK` is a VRAM address/8 on a 32-byte
boundary. CMD-03: a jump target is validated before any fetch; an invalid target and exhaustion
are distinct typed faults. CMD-04: the 4,096-fetched-word cap is the sole enforced bound and is
documented as model policy; the next address is computed at decode.

**PRS** — PRS-01: `SPTYPE` admits types 0 and 1 with their documented PR bit positions; other
types fault. PRS-02: PRISA-PRISD admit their 3-bit fields; priority is read from the surface
word's PR bits. PRS-03: composition compares the selected sprite priority per pixel against NBG0;
larger wins, equal gives the sprite the tie, zero is transparent. PRS-04: literal frames pin one
sprite above and one below NBG0, a tie, and a priority-0 case.

**QUAL** — QUAL-01: an original guest drives a jump/skip list and two priority levels through the
public C contract. QUAL-02: an independent Python oracle recomputes the frames; its self-check
mutates one row and requires disagreement. QUAL-03: a copy-tree mutant ladder falsifies each named
rule; compile failures/timeouts never count. QUAL-04: final headless/sanitizer gates pass on frozen
source, preservation digests are recorded, `--frame` admits profile 9, installed evidence fits or
records a measured de-scope, and the unobserved boundary is stated.

## Exclusions

8bpp/256-colour sprites (sprite→CRAM mapping [U]); call/return and skip-call/skip-return
(return-target storage [U] — deferred to v1.9 with the unknown named); sprite-vs-sprite priority
(not a hardware field; overlap is command order, already implemented); NBG1/NBG2/NBG3/RBG0;
timing/cycle model; the observability route beyond the truth-up and `--frame` admission; boot Tier
0; LibFuturo adapter; host breadth; native/AppKit; audio in profile 9; any new dependency; any
bound raise.

## Conditions

1. No time, size or tick bound raised; the headless count literal is updated deliberately; 300 s
   headless and 58 s canonical deadlines unchanged.
2. Profiles 1-8 behavior and digests preserved except deliberate identity/test literals (the
   profile-6 unknown-id 9→10).
3. `appkit_host.m` untouched; no native authority requested.
4. Phase 1 is a research gate: no oracle or requirement freezes before the facts are cited or
   labelled model policy.
5. Installed evidence is pre-de-scoped (1,107 B slack against the 40,000 B guard).
6. The visible artifact is build-local, git-ignored, not installed or committed.
7. Pushing the 142 local commits, any tag, release or publication requires owner approval.
8. No new dependency; PPM stays canonical (no libpng/zlib/stb).

## Strongest case against

[I] This is another headless device slice on a machine that still cannot run ordinary Saturn
software. Command-list control produces no new picture by itself; per-sprite priority is one
compositing feature; the visible payoff is a PPM a reviewer can dismiss as a toy. NBG1 would give a
richer picture for less code, and the observability route would make every later claim visible.
The "ordinary software" objection is an authority and rights problem, not an engineering one, and
no milestone can answer it lawfully.

**Counter [I]:** the command record is the last structural VDP1 gap that is fully source-pinned;
after it, the remaining VDP1 features are either [U] (8bpp, call/return) or out of scope (Gouraud,
HSS, mesh). Per-sprite priority is now source-pinned rather than guessed, and it produces the first
frame with genuine depth ordering. Both rules are timing-independent and survive any later timing
model. The observability and NBG1 routes remain available at v1.9.

## Dispositions

- **Adversarial review** ([ADVERSARIAL.md](ADVERSARIAL.md)): adopted the jump-target validation,
  the single-enforced-bound statement, the decode-time advance, the boundary fold, the `--frame`
  admission, the docs-only timing fold and the side-by-side A/B presentation; cut call/return
  rather than ship an unlabelled [U]; amended the "eight registers" claim to be SPTYPE-dependent
  (Type 0 = four reachable, Type 1 = eight); corrected the PR carrier from `CMDCOLR` to the sprite
  data per the primary-source re-check.
- **Primary-source re-check** ([the disputed p06_40/p09_10/p09_21/p11_10 read]): `CMDCOLR` has no
  priority field; priority is in the sprite data and selects PRISA-PRISD. The repo's profile-8
  `CMDCOLR` mask is correct as written.

## Provenance

[ROUTE-A](ROUTE-A-VDP1-COMMAND-LIST.md), [ROUTE-B](ROUTE-B-NBG1-SECOND-PLANE.md),
[ROUTE-C](ROUTE-C-OBSERVABILITY-ROUTE.md), [ROUTE-D](ROUTE-D-TIMING-MODEL.md),
[ROUTE-E](ROUTE-E-BOUNDARY-AND-ALTERNATIVES.md), [ADVERSARIAL](ADVERSARIAL.md),
[DRAFT-SYNTHESIS](DRAFT-SYNTHESIS.md). Manual pages read 2026-12-10: VDP1 `p06_10`, `p06_40`;
VDP2 `p09_10`, `p09_20`, `p09_21`, `p11_10`. Repo at `48c2191`. No build, test or app ran.
Confidence MEDIUM-HIGH.
