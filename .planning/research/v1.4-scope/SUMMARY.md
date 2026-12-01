# v1.4 scope synthesis (scope approved 2026-12-01)

**Owner approval:** all three decisions below were answered with the recommended option; wording in [AUTONOMY.md](../../AUTONOMY.md). The [compiler trial](COMPILER-TRIAL.md) then passed. Roadmap approval is separate.

**Date:** 2026-12-01. Revised after [adversarial review](ADVERSARIAL.md) (verdict: amend). The text below is the synthesis as presented, before the trial: no emulator build or test had run.
**Inputs:** [CPU-FIDELITY](CPU-FIDELITY.md), [INTERRUPTS-TIMING](INTERRUPTS-TIMING.md), [GRAPHICS](GRAPHICS.md), [DEBT-VERIFICATION](DEBT-VERIFICATION.md), [PRODUCT-ROUTES](PRODUCT-ROUTES.md), [v1.3 reports](../v1.3-scope/).
**Labels:** [S] source fact, [O] repo observation, [I] inference or recommendation, [U] unknown, [D] owner decision.

## Recommendation [I]
**v1.4 "SH-2 instruction set, checked against compiled C"**, with interrupts committed as the intended v1.5.
All SH-2 integer instruction forms, delayed branches and instruction exceptions (TRAPA, general illegal, slot illegal, RTE) in a new profile 6, after a small verification floor.

Why: [O] the core admits 23 of 142 forms (`src/core.c:1494-1594`), so every guest is hand-written around that subset. [I] Programs written elsewhere would stop early (not tried). A local SH-2 C compiler gives a code generator this project did not write: the same C kernels run on the host and on the core, and results must match.

Conditions, all required: interrupts follow as v1.5; a time-boxed compiler spike succeeds **before** the milestone is started; visible progress can wait one milestone. If any fails, take the tile graphics slice or return to the owner.

## After v1.4 you could / could not [I]
- Could: compile a small freestanding C program, run it headlessly, and read results and CPU state.
- Could not: see or hear anything new in the app; run games, homebrew that needs interrupts or peripherals, or firmware; rely on timing or hardware accuracy.

## Routes compared
Ratings are each researcher's own, not calibrated against each other (1-5; risk 5 = highest). On ratings alone the tile slice leads on value and risk; the recommendation rests on dependency order.

| Route | Value | Verif. | Risk | Disposition |
|---|---|---|---|---|
| SH-2 instruction set | 2-3 | 4 | 3 | **Recommend**, on the conditions above |
| Tile plane (colour RAM + 16-colour cell NBG0) | 4 | 4 | 2 | Strongest alternative; replaces indexed sprites as the graphics candidate |
| Indexed-colour sprites | 3 | 4 | 2-3 | Behind tile plane; shares its colour RAM seam |
| Thin interrupt slice (needed instructions only, VBlank, visible paced game) | 2-3 | 4 | 3 | Rejected for now: incomplete instruction set; the key interrupt-status clearing rule is inferred |
| All instructions plus interrupts | 2 | 3-4 | 4 | Too large for one milestone |
| J-core outside assembly tests | n/a | partial | n/a | Dropped: at best 14 of 16, needs a report port, possible licence lineage |
| Second platform, performance, ergonomics, boot/media | 1-2 | 2-4 | 2-4 | Not a milestone now |

J-core note [S]/[I]: the root licence is BSD-style and the two files read carry no header; no page read links them to the GPL-labelled Aquarius core; the link is an inference from matching file names.

## Proposed phases [I]
| Phase | Content |
|---|---|
| 19 Safe verification floor | Headless check is an explicit allowlist; full macOS check needs `--native`; sanitizer reports fail runs, with a must-fail control; copy-cap and builder headroom by splitting, no cap raised; load preflight; WR-02 counters, WR-03 self-test; security audit of Phases 15-18 with a forced auditor; recheck the VDP2 cycle claim |
| 20 CPU seam and oracles | CPU in its own file; pure decoder; 65,536-word sweep against pinned objdump; pinned compiler and comparison harness with kernels written first and first failures recorded; profiles 1-5 unchanged; budget go/no-go |
| 21 Non-control instructions | Data transfer, ALU, logic, shift, system registers, multiply, MAC, divide, read-modify-write; a refused access commits nothing |
| 22 Branches and exceptions | Delayed branches, TRAPA, illegal, slot illegal, RTE; interrupt seam: entry primitive, inhibit flag, pending-source input, tick cost, load-time SR/VBR, not-taken slot rule |
| 23 Proof and qualification | Compiled C and original assembly guests; headless runner and copied CPU-state query (required); installed consumer; native evidence only if granted |

Size: 5 phases, roughly 22-30 plans, low confidence; likely larger than v1.3 (26). The headless installed route may push Phase 19 past three plans.

## Defaults (reversible)
- Profile 6 builds on profile 4 (graphics, no audio) and stays **provisional until v1.5 closes**, so interrupts extend it. The raster proposed for v1.5 does not fit the 512-tick audio cadence.
- If the VDP2 recheck confirms the finding, profile 6 admits only a compliant cycle tuple; profiles 3-5 keep behaviour and their claim is corrected.
- Address errors stay typed faults. Hardware unknowns are labelled model policy. Corpus-style third-party tests stay out.

## Verification and authority
- [O] `workflow.test_command` is `./scripts/check.sh` (`.planning/config.json:57`); on macOS it forces AppKit ON, GSD runs it during execution, and native allowances are spent. [I] At milestone start commit the AppKit-OFF command from DEBT-VERIFICATION section 2; plans never run bare `check.sh` or `ctest` on AppKit-ON trees; schedule headless sanitizer runs explicitly. README and AGENTS.md wording follow in Phase 19.
- [O] `ctest -N` on the existing AppKit-OFF tree lists 32 tests, none installed or AppKit. The command is a denylist until Phase 19 replaces it.
- [O] `CMakeLists.txt:18-24` enables sanitizers without `-fno-sanitize-recover`.
- **Native authority is not requested now.** Ask at Phase 23 on frozen sources with full terms (background only, no speaker output or focus change, counted unit, contingency preconditions, expiry, renews nothing). A delegated or unclear answer means headless-only.
- Budgets at last measurement: sanitizer 43.38/58 s, installed consumer 32.26/40 s, copy headroom 1,866 B, builder 63,003/65,536 B.

## VDP2 cycle finding (disputed claim, independent of route)
[O] `src/core.c:363-364` admits CYCA0L=44EF, CYCA0U=FFFF (two NBG0 bitmap reads); the Phase 7 record says two are required. [S] Two separate reads of the converted manual table (p03_31) find four for 32,768 colours at 1x. [U] No scan seen.

## Owner decisions [D pending]
1. Route: SH-2 instruction set with interrupts next (recommended) or tile graphics.
2. Compiler: download pinned, signature-checked GNU GCC source and build a C-only `sh-elf` compiler locally, test-only, uncommitted, in ignored build trees (recommended).
3. Checks: headless allowlist becomes the default, the full macOS check requires `--native`, and AGENTS.md wording changes to match (recommended).
Then separately: roadmap approval before the milestone start is committed.

## What would change this
Spike fails; owner wants visible progress or will not commit interrupts next; a licensed hardware-referenced SH-2 suite appears; the decoder cannot take interrupt entry without redesign; check budgets cannot absorb a sixth profile.
