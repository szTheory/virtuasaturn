# v1.4 candidate routes: product and adopter view

**Researched:** 2026-12-01 | **Confidence:** MEDIUM (ranking); LOW on corpus rights, assembly and effort. Not an approved scope.
Labels: **[S]** source fact (URL under Sources) | **[O]** repo observation | **[I]** inference or recommendation | **[U]** unknown.
Nothing was built or run. Web text was mostly read through a summarizing fetch tool. The provider-cache seam was skipped (one-file write limit).

## Verdict [I]
Pick **"outside code runs"**: SH-2 user-mode ISA completion, accepted against test programs this project did not write, with a generic headless runner.
This is the CPU half of the fidelity route re-cut, not a new subsystem. Interrupts and SCU move to the following milestone.
It beats the combined CPU/interrupt route on risk and evidence. It beats indexed colour **only if** the owner admits the test corpus (decision 1).
No portability, performance, ergonomics or boot route deserves to beat either one alone.

## The adopter fact that decides it
- [O] `step_cpu` handles about 25 opcode forms; BT/S, BF/S, JMP, BRAF, BSRF and RTE are refused (src/core.c:445-453, 1449; v1.3-scope/FIDELITY.md section 0). [I] Almost any program someone else wrote stops early, so library or graphics work only serves project-authored guests.
- [O] The headless runner offers only three fixed diagnostic modes (src/headless.c:1059-1065). The public header has memory, frame and audio reads but no CPU-state query (include/virtuasaturn/core.h:350-437).
- [O] No LICENSE file and no configured remote; license and publication are owner stops (.planning/AUTONOMY.md "Explicit owner stops"). [I] No external adopter can lawfully exist yet. v1.4 can only prepare adopter value.

## What users already get elsewhere
- [S] Ymir: GPL-3.0; requires an IPL ROM (plus CD-block ROM for low-level mode); Windows, macOS, Linux, FreeBSD on x86-64 and ARM; work-in-progress debugger with SH-2 breakpoints and watchpoints; core documented as a vendorable C++ library/CMake subproject.
- [S] Mednafen Saturn: regional BIOS required; described as extremely CPU intensive. Beetle Saturn (GPLv2): BIOS required; save states, rewind, netplay; cue/toc/m3u/ccd/chd.
- [I] "Embeddable", "debuggable" and "portable" are not differentiators. A narrower candidate: firmware-free, headless, deterministic, libc-only C17 execution of a developer's own bare-metal SH-2 program with typed refusals. [U] Whether another emulator already offers exactly this (HLE-BIOS reports for Yabause conflict). Not a market-gap claim.

## Third-party evidence: what is actually admissible
| Corpus | Licence | Needs | Verdict [I] |
|---|---|---|---|
| J-core `testrom/tests/*.s` (16 SH-2 assembly files) | **Conflicted**, see below | Pinned GAS only; small harness | Best near-term candidate, local-only |
| Community SH-2 test ROM credited in Ymir release notes | [U] no public source or licence located | [U] likely disc/BIOS route | Most relevant (edge cases) but not admissible |
| libyaul and examples | [S] MIT root | SH GCC; startup touches SMPC, SCU, VDP, CPU peripherals, cache | Not reachable in one milestone |
| Embench-IoT | [S] GPL-3.0, some files differ | C compiler, board support, up to 64 kB code and 64 kB RAM | Later compiler/performance workload |
| CoreMark | [S] Apache-2.0 plus trademark use agreement (name needs unmodified code) | C compiler, port layer | Later; same blocker |
| SingleStepTests | [S] no SH-2 set among the 15 of 22 repos visible | n/a | None found |

- [S] J-core root LICENSE is BSD 2-clause; repo last pushed 2020-11. Five sampled files (alu, bra, mov, macw, shift) show no licence header, write a marker to 0xABCD0000 on success and spin on failure; the harness must supply any scratch symbol and detect the hang.
- [S] 15 of the 16 file names also appear among 17 tests in the 2003 Aquarius core import. Aquarius's own PDF (p.2) says "placed into the public domain" and then adds GPL-like conditions; its OpenCores page tags it GPL. [I] Likely shared lineage, so do not treat the files as cleanly BSD. [U] Content was not compared.
- [S] testrom's C entry/debug-stub files carry other copyright holders and point to a COPYING file. [I] Use none of them; write an original harness.
- [S] `testmov` runs CAS.L (J-core extension) before its only success marker; `testshift` writes an intermediate marker, then tests SHAD/SHLD (not SH-2). [I] Expected honest outcome: 14 full passes, 2 pinned typed refusals, if the 11 unsampled files are SH-2 only ([U]). [U] Whether pinned GAS accepts every file (`testshift` likely needs a wider `--isa`).
- [U] No reached source says these tests were checked on SH-2 silicon. They are outside authorship, **not hardware truth**. No interrupt or exception test is in the set.
- [S] libyaul links programs at 0x06004000, matching [O] the direct-load default (core.h:13). Its tree also holds IP-build blobs named like Sega security and area-code objects; [U] their rights. [I] Community disc builds therefore touch the SDK-material stop.

## Ranked comparison (1-5; risk 5 = highest) [I]
| Rank | Route | User value | Verifiability | Risk | Fit | One line |
|---|---|---|---|---|---|---|
| 1 | Outside code runs (ISA + corpus + runner) | 3 | 4 | 3 | 5 | Opens the gate for non-project code; first evidence not authored here |
| 2 | Indexed-colour graphics | 3 | 4 | 2 | 4 | Safest visible win; still only project guests can use it |
| 3 | CPU + interrupt fidelity as rolled forward | 2 | 3 | 4 | 3 | Needed foundation; interrupt half lacks an outside oracle |
| 4 | Consumer ergonomics/inspectability alone | 2 | 4 | 2 | 4 | Little to inspect until more code runs; fold CPU query and runner into rank 1 |
| 5 | Second platform verified locally | 2 | 4 | 2 | 3 | Parity only; cheap add-on, not a milestone |
| 6 | Boot/media Tier 0 | 2 | 2 | 4 | 3 | No change since v1.3 |
| 7 | Performance baseline | 1 | 3 | 2 | 3 | Speed of a partial machine misleads; keep a regression record only |

**Portability.** [O] Core is libc-only (README.md:34-37); CMake admits GNU or Clang (CMakeLists.txt:12-16); other hosts untested (docs/qualification.md:75). A Docker CLI and app are present; daemon and images were not queried. [I] Linux headless is plausible but needs the SH binutils rebuilt there (recipe records an Apple build triple, 06-TOOLS-RESEARCH.md:24), an image download and a Docker launch.
**Performance.** [O] Time is synthetic (README.md:9-12) and sanitizer check budget is tight (wiki/rolling-priorities.md). [I] Record instruction throughput on the three original games, with identical output digests, before and after the decoder rewrite. Publish no speed claim.
**Boot/media.** [U] One search surfaced no newer CD-block primary source. The only new items are the libyaul blobs above and Ymir's high-level CD-block default (implementation, non-authoritative). Rating unchanged.
**LibFuturo.** [O] Current source still unverified (docs/libfuturo-fit.md). Not a route.

## Smallest credible slice for rank 1 [I]
| Phase | Scope | Exit evidence |
|---|---|---|
| 19 Corpus admission and runner | Rights record; pinned revision and per-file digests; fetched into ignored `build/` only; GAS assembly spike **first**; original harness; headless `run <image> --budget` giving stop reason, fault, registers; additive copied CPU-state query; decide report port (distinct diagnostic profile) versus one-literal build-time rewrite | Baseline table of first typed fault per file, repeated identically; tampered digest refused; missing corpus reports INCOMPLETE, never pass; wrong expectation fails |
| 20 Core ISA | New additive profile; decoder moved out of core.c; delay-slot branches, logic, shifts, SR/GBR/VBR/PR transfers, addressing modes | 65,536-word decode sweep against pinned objdump; manual-derived literal vectors; profiles 1-5 unchanged |
| 21 Multiply, MAC, divide | MUL, DMUL, MAC.W/L, DIV0S/DIV0U/DIV1, remaining user-mode forms | Vectors written from the manual before the corpus is consulted for these forms |
| 22 Outside acceptance and qualification | Run corpus; verdict table; installed consumer uses runner/query; throughput record | Per-file pass or pinned refusal; first-run failures recorded before fixes; negative controls |

- Corpus stays a separate local check, outside `scripts/check.sh` and the installed package; never committed or redistributed. [I] Keeps the canonical budget and clean-clone behavior.
- Corpus is held out: implement from the manual first, otherwise it degrades into a tuned fixture.
- Excluded: interrupts, exceptions, TRAPA/RTE entry, SCU, on-chip peripherals, cache, SH GCC, libyaul, public CI.
- Claim allowed afterwards: "runs the named outside-authored files with these results". Not "SH-2 conformant", not "runs homebrew".

## Strongest argument against the pick
The "outside evidence" is thin and legally muddy. It comes from soft-core projects, apparently of conflicted lineage, covers J-core extensions the Saturn lacks, shows nothing about silicon, interrupts or timing, and may add little over a decode sweep plus manual vectors. Because it cannot be vendored or run publicly, no outsider can reproduce it. The owner sees no new picture, sound or play; no homebrew runs afterwards; no one can adopt an unlicensed project. Mature emulators already answer to stronger tests. Indexed colour is lower risk, visible, and has primary-document oracles. If the corpus is refused, this pick collapses into plain ISA work (value about 2) and should lose to indexed colour.

## Owner decisions needed
1. May the J-core `.s` tests be fetched at a pinned revision for **local, uncommitted, unredistributed** testing despite the licence conflict? Recommended: yes on exactly those terms, recorded as unresolved licence. AUTONOMY.md stops unpermitted test fixtures, so this must be explicit.
2. Approve the re-cut: new profile, additive CPU-state query and runner, interrupts deferred. Recommended: yes.
3. License/publication: no v1.4 action required (recommended: leave open), but external adoption stays impossible until decided.
4. Only if wanted: launch Docker and download a Linux image for a local second-host check. Recommended: defer to a closeout add-on; [U] whether Docker's terms cost anything for this use.

## What would change the recommendation
- Owner prefers visible progress now, or declines decision 1: choose indexed colour.
- Phase 19 spike shows the files do not assemble or depend broadly on non-SH-2 behavior: drop corpus and rescope before ISA work.
- A hardware-referenced SH-2 suite appears with source and a clear licence: it replaces J-core and raises value.
- CPU/interrupt research shows the decoder cannot be designed safely without exception entry: add a thin interrupt phase.
- Owner chooses a license and publication route: runner, portability and ergonomics gain value sharply.

## Sources
- J-core: https://github.com/j-core/jcore-cpu ; https://raw.githubusercontent.com/j-core/jcore-cpu/master/LICENSE ; https://api.github.com/repos/j-core/jcore-cpu/git/trees/master?recursive=1 ; test files under https://raw.githubusercontent.com/j-core/jcore-cpu/master/testrom/tests/
- Aquarius: https://opencores.org/projects/aquarius ; https://opencores.org/websvn/filedetails?repname=Aquarius&path=/Aquarius/trunk/doc/Aquarius.pdf&rev=5 ; https://ftp.gwdg.de/pub/misc/opencores/ml-archive/archives/cvs-checkins/0307/msg00037.html
- libyaul: https://github.com/yaul-org/libyaul (develop: common/ldscripts/yaul.x, kernel/sys/init.c, tree listing). Embench: https://github.com/embench/embench-iot . CoreMark: https://github.com/eembc/coremark/blob/main/LICENSE.md . https://github.com/SingleStepTests
- Ymir: https://github.com/ymir-emu/Ymir (README, CONTRIBUTING.md, releases, repo API). Mednafen: https://mednafen.github.io/documentation/ss.html . Beetle: https://docs.libretro.com/library/beetle_saturn/
