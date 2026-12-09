# v1.5 route comparison — which milestone next?

**Prepared:** 2026-12-08. **Basis:** repo at HEAD `cd4b2d8` (v1.4 archived), read-only; no build, test, app or hardware run. Labels: [S] source fact, [O] repo observation, [I] inference/recommendation, [U] unknown. Scores 1-5; risk 5 = highest.

## What changed since the 2026-12-01 scoping

- [O] Profile 6 now executes the full SH-2 integer ISA, delayed branches, exceptions, RTE, SR/VBR. The interrupt entry primitive, inhibit flag and pending-source waiting input exist, but are test-injected only.
- [O] A pinned local sh-elf GCC 16.2.0 and binutils 2.47 tree are present under ignored `build/`; `kernel_runner --profile N --image` runs compiled-C images on the core. A new guest can be compiled C, not only hand-written assembly.
- [O] Native authority was declined for v1.4 on 2026-12-09; all evidence is headless and non-canonical. A future grant is an owner decision, not a standing denial.
- [O] Profile 6 is still provisional and its VDP2 admission is an exact *bitmap* tuple (TVMD 8000, CHCTLA 0032, BGON 0101, CYCA0L 4444). There is no CRAM and no cell-mode path in `src/`.
- [O] Headless budgets are comfortable (43 tests, 6.039 of 300 s; installed 5.967/16.434 of 40 s; copy 219,609 of 262,144 B), but the canonical sanitizer projection is ~51 of 58 s and the full aggregate is not claimed (Phase 22 timeout).
- [O] v1.4's five-guest throughput moved (e.g. original-game 104.8M -> 91.2M instr/s); the tick loop is measured, so any change must be compared with identical digests.

## Ranked routes

| Rank | Route | Value | Verif. | Risk | Dep. order | Size | Oracle | Rights/tooling | Visible |
|---|---|---|---|---|---|---|---|---|---|
| 1a | (a) Interrupts, as scoped 2026-12-01 | 4 | 4 | 3 | 1 | L (4 ph) | Med-High | Low | 2 |
| 1b | (g) Interrupts recut: raster+SCU regs -> acceptance+wake -> compiled-C VBlank guest | 4 | 4 | 2 | 1 | M (3 ph) | Med-High | Low | 3 |
| 3 | (b) Tile plane: CRAM + 16-colour cell NBG0 | 4 | 3 | 3 | 2 | L (3 ph) | High addr / Med timing | Low | 4 headless / 2 qualified |
| 4 | (f) Verification/debt consolidation | 2 | 5 | 1 | 1 | S (1 ph) | n/a | Low | 1 |
| 5 | (c) Indexed-colour sprites | 3 | 4 | 3 | 2 | M (2 ph) | High lookup / Med priority | Low | 3 |
| 6 | (d) 68000 sound CPU + driver audio | 3 now / 4 long | 2 | 5 | 4 | L (2+ milestones) | Weak | High | 2 |
| 7 | (e) Boot/media Tier 0 | 2 | 2 | 4 | 5 | L | Weak | High | 3 unqualified |

**Column notes.** Dep. order: 1 = unblocked now; 2 = needs a new shared seam (CRAM) that the route itself would build; 4 = needs interrupts + timing; 5 = needs interrupts + CD. Visible = what a qualified observer could see, not what a local frame dump shows.

**Score basis.** "Value" is contribution to the core value and to unblocking later routes, not end-user value alone.
- (a) Value: closes the recorded profile-6 provisional condition and unblocks audio cadence, VBlank pacing and boot; end-user value 2 [I]. Verif: SCU vectors/levels, IMS reset, Timer 0 line table and SH-2 acceptance/slot rules are primary-source literals [S]; IST clear-on-accept is policy [U]. Risk: the tick-loop change touches every profile; one inferred rule; throughput baseline moved after v1.4 [O]. Size: ISA closure was part of the 2026-12-01 4-phase plan and is now done [O/I]. Oracle: manual + literals, same-team guest [I]. Rights: manuals archived, no new tools [O]. Visible: profile 6 is not host-admitted [O].
- (g) Same value and verifiability. Risk 2 is schedule/regression risk only: raster-first isolates the low-risk part and the assembly guest stays required [I]; the truth risk of the IST rule is unchanged, which is why verifiability stays 4, not 5. Size M (3 phases). Visible 3 because a VBlank-paced guest can dump frames and TVSTAT is observable headlessly [O/I]. The compiler is present locally [O], but the compiled-C path can produce a handler body; it cannot oracle acceptance, slot or wake semantics [I].
- (b) Value 4: first cell-mode plane, palette art, a scrolling world [I]. Verif 3: CRAM and cell addressing are literal tables [S], but the cell-mode cycle tuple needs fresh primary-source work after the bitmap tuple error [O/I]; priority and sampling rules carry translation noise [S/I]. Risk 3 (up from 2 on 2026-12-01): no CRAM exists [O]; extending profile 6's exact bitmap admission adds registers and preservation surface; the composition path is new [O]. Dep 2: needs CRAM + cell admission. Oracle high addressing / medium timing. Rights low (original art). Visible 4 headless, 2 qualified (profile 6 not host-admitted) [O].
- (f) Value 2: protects the evidence product, no new capability [I]. Verif 5: it is verification. Risk 1: small, but harness edits unbind retained evidence [O]. Dep 1. Size S. Visible 1.
- (c) Value 3: palette sprites look like today's RGB sprites; priority and list control are invisible [I]. Verif 4: CRAM lookup, dot codes and the priority table are literal [S]. Risk 3: touches the VDP1 command list, the most complex bounded device [O]. Dep 2: needs CRAM. Oracle high lookup / medium priority. Rights low. Visible 3.
- (d) Value 3 now / 4 long: real sound CPU and driver audio, but no visible change and SCSP already produces deterministic PCM [O/I]. Verif 2: the new 68k core has no compiled-C oracle path; the driver protocol has no primary source; expectations would be same-team [I/U]. Risk 5: new CPU core + toolchain + rights review + needs interrupts/timing [I]. Dep 4. Size L. Oracle weak. Rights/tooling high. Visible 2.
- (e) Value 2: authored disc + area code + open HLE boot is not real Saturn boot [I]. Verif 2: project-defined authored disc, no external oracle [I]. Risk 4: CD block, IPL/area code, rights, HLE boot, interrupts/timing [I]. Dep 5. Size L. Oracle weak. Rights/tooling high (IP.BIN/area code/SDK material) [O/I]. Visible 3 but unqualified.

## Strongest case against each route

**(a) Interrupts as scoped.** The owner sees essentially the same game; only project-authored guests benefit; the rule that makes handlers terminate (IST clear-on-accept) is an inference no allowed evidence can confirm; invented ticks per line mean timing-sensitive software is still wrong; the tick-loop change risks the five-guest throughput baseline and profiles 1-5; and with native authority declined, even a paced demo is a dumped frame. [I/O]

**(g) Recut interrupts.** The recut fixes size and ordering, not truth. The compiled-C guest adds a compiler-present dependency and a skip-not-pass risk (the kernel oracle uses SKIP_RETURN_CODE 77) [O]. GCC can emit a handler body, but the oracle cannot check acceptance, slot or wake semantics [I]. The visible payoff is still unqualified because profile 6 is not host-admitted [O].

**(b) Tile plane.** This is a third synthetic device slice on a machine that still cannot run ordinary software; it adds registers, fixtures and test seconds without bringing any independent program closer. A scrolling demo exposes the missing VBlank interrupt most sharply and will likely be repaced and partly rewritten once interrupts arrive. The cell-mode cycle tuple is a fresh source-reading risk right after the project got the bitmap tuple wrong. With native authority declined, the "visible" payoff exists only as a headless byte array, because the app does not admit profile 6. [I/O]

**(c) Indexed sprites.** It is the smallest visible delta of the graphics options: palette sprites look like today's RGB sprites, and priority/list control are invisible. It touches the VDP1 command list, the most complex bounded device, so it risks the existing sprite/erase/compose evidence. Its main differentiator (per-dot priority) is unobservable without a second plane to prioritize against. [I/O]

**(d) 68000 sound CPU.** It is a second CPU core plus a new toolchain plus a rights review plus a driver protocol with no primary source, all on top of interrupts and timing that do not exist. The SCSP already produces deterministic PCM without it. The 68k would add a large, weakly-oracled surface (no compiled-C oracle, no hardware) and would not improve any existing claim. The driver-style audio it enables is exactly the timing-sensitive software the project cannot verify without a cycle model. [I/O]

**(e) Boot/media Tier 0.** Tier 0 is not Saturn boot: it is a project-authored disc and an HLE boot stub with no external oracle, so it adds a boot-shaped claim without boot truth. It needs the CD block, area-code/IP.BIN handling and a rights review, all owner-gated and unresolved. The weakest oracle in the project would sit on the most legally exposed surface. [I/O]

**(f) Debt consolidation.** No deferred item is shown to have produced a false pass or product defect; it is mostly harness robustness and stale paperwork. Harness edits unbind retained evidence, and qualification paperwork has dominated elapsed time before. A whole milestone of it would not advance the core value. WR-01 is a latent structural break in the native gate, but it is one phase of work, not a milestone. [I/O]

## One milestone or split? Should a visible slice come first?

[I] One milestone, three phases, not a split. Profile 6's provisional status is the milestone exit condition; splitting across milestones leaves it provisional and creates a profile-7 preservation problem. The seam and ISA are done, so the work is coherent. Order the phases raster-first so the low-risk, high-verifiability part lands first and the inferred acceptance rule is isolated.

[I] Do not put a separate visible slice first. The tile plane is the strongest visible alternative, but it would extend provisional profile 6 or add profile 7, its cell-mode cycle tuple needs fresh source work, and native authority is declined, so its visibility is unqualified; it will also be repaced once interrupts arrive. Put the visible-ish payoff inside Phase 3 instead: a VBlank-paced guest with dumped frames. If the owner insists on app-visible progress, that changes the recommendation.

## Recommendation

[I] **v1.5 = interrupts, recut as (g).** Three phases: (1) raster timeline, TVSTAT, SCU registers and Timer 0, no acceptance; (2) acceptance, vectors/levels, stacked PC, inhibit/slot rules, RTE resume, SLEEP wake and terminal-waiting policy; (3) original assembly guest, additive compiled-C guest, installed/headless qualification and closure of profile 6's provisional status.

**Conditions.**
1. [D] Owner approves v1.5 separately; the 2026-12-01 answer said interrupts are "planned next, approved separately" [O].
2. [I] Profile 6 is the vehicle; no profile 7. Its metadata flips `interrupts_available=1`, `hardware_timing_qualified=0`; the claim is "source-ordered interrupt model on synthetic time", never durations, latency or frame rate.
3. [I] No audio in profile 6 unless the owner adds a cadence phase; the 1024-tick raster does not fit the 512-tick audio cadence [S/I].
4. [I] Keep the 300 s headless and 40 s installed bounds; measure the five-guest throughput before/after with identical digests [O].
5. [I] Fold W3-W7, WR-01, IN-02 and IN-04 into Phase 1 (refresh stale digests 19-22, fix or explicitly override the native-gate inconsistency, bind oracle-coverage and installed-headless records) rather than a separate milestone.
6. [I] Keep IST clear-on-accept labelled model policy with a documented mutant; do not claim hardware truth [S/U].
7. [I] Native authority is not required. If granted, profile-6 host admission and a frame-per-callback pace are a separate phase; otherwise the demo is headless-only and labelled so [O].

**What would change it.**
- [I] A primary source contradicting clear-on-acceptance (e.g. the SCU blocking until IMS is rewritten) -> rescope SCU-02 before planning.
- [I] Owner wants app-visible progress and grants native authority -> the tile plane could precede interrupts; then decide profile 6 extension vs profile 7 and accept that profile 6 stays provisional.
- [I] Phase 1 breaches the canonical sanitizer projection (~51 of 58 s) or the installed 36 s trigger -> consolidate first or cut the demo to tens of frames.
- [I] The compiled-C guest path proves unreliable (skip/incomplete) -> drop it to an additive oracle and keep the assembly guest as the required deliverable.
- [I] A licensed, hardware-referenced interrupt suite appears -> use it; verifiability rises and the route strengthens.

## Strongest case against the recommendation

[I] The strongest case is that v1.5 as recommended is another foundation milestone with no qualified user-visible result, on a machine that still cannot run ordinary Saturn software, and its central acceptance rule is an inference. The owner has already spent one milestone on invisible CPU work and declined the native evidence that would have made any of it visible. A tile-plane milestone would at least produce a new picture and a new device truth, with literal table oracles, and would not depend on the one rule no source confirms. If the owner values demonstrated progress over dependency order, the tile plane is the better next milestone, and interrupts can follow once the graphics plane has proven the profile-6 extension pattern. The counter is that the tile plane will likely be repaced and partly rewritten once interrupts arrive, and it leaves profile 6 provisional; that is a schedule cost, not a truth cost, and the owner may prefer it.
