# Source recheck: interrupts and synthetic timing (v1.5 scoping)

**Rechecked:** 2026-12-08 | **Scope:** the load-bearing source facts in `../v1.4-scope/INTERRUPTS-TIMING.md`, and whether the central acceptance-clear gap is closed. Read-only: no build, test, app launch or hardware. Primary PDFs were downloaded to an isolated temp directory and read directly. Labels: [S] source fact, [O] repo observation, [I] inference/recommendation, [U] unknown. Other emulators are non-authoritative and were not used.

**Method.** Each PDF was fetched from the report's URL, converted with `pdftotext -layout`, and read at the cited section; page numbers are the manual's printed pages. Confidence is HIGH for direct manual text, MEDIUM for the HTML translation of the System Program guide, and LOW/U for absence of evidence. No text from the confidential manuals is reproduced beyond short quoted phrases needed to decide a fact.

## Verdict

- [S] The manual facts in the 2026-12-01 report largely hold: acceptance threshold, decode timing, stack order, vector formula, no-delay entry, inhibit list, SLEEP wake, reset values, SCU vectors/levels, IMS/IST reset values, Timer 0 mechanics and the NTSC T0C table all re-read as stated.
- [U] The central rule -- the SCU clears an IST bit when the CPU accepts the interrupt -- still has no primary source. It remains model policy.
- [S] Two missed primary facts alter requirements: TVSTAT.VBLANK is gated by TVMD.DISP, and the official System Library clears IST on a mask change.
- [O] v1.4 has already delivered the seam the report listed as a dependency (D1-D7): SR/VBR, RTE, the shared exception frame, interrupt eligibility, the inhibit flag, sleep state and a test-injected level. Route readiness is better than on 2026-12-01.
- [I] No fact found changes the route recommendation. Amend SCU-02 and TIM-02; keep the acceptance-clear rule labelled policy and add a negative control for the no-auto-clear alternative.

## Fact table

| # | Claim | Verdict | Section / page | What changed since 2026-12-01 |
|---|-------|---------|----------------|-------------------------------|
| 1 | Accept only if level > SR I3-I0 | Confirmed | SH7604 §4.4.3 p.73; §5.4.1 step 3 p.97 | None; manual static |
| 2 | Interrupt detected at the next instruction decode | Confirmed | SH7604 Table 4.2 p.69; §5.4.1 step 4 p.97 | None |
| 3 | Push SR then PC; PC at SP, SR at SP+4 | Confirmed | SH7604 Table 4.11 p.76; Fig. 5.6 p.99 | None |
| 4 | I3-I0 := accepted level | Confirmed | SH7604 §4.4.3 p.73; §5.4.1 step 6 p.97 | None |
| 5 | Vector at VBR + 4n | Confirmed | SH7604 Table 4.4 p.68; §5.4.1 step 8 p.97 | None |
| 6 | Entry jump is not a delayed branch | Confirmed | SH7604 §5.4.1 step 8 p.97 | None |
| 7 | Inhibit list: JMP/JSR/BRA/BSR/RTS/RTE/BF/S/BT/S/BSRF/BRAF; LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L | Confirmed | SH7604 Table 4.10 p.75-76; §4.5.1 p.74 | Table 2.16 p.38 has a typo (see correction 2) |
| 8 | Not-taken BT/S and BF/S are protected | Confirmed literal reading; modelling choice | SH7604 Table 4.10 note 1 p.76 | No taken/not-taken qualifier; still not hardware-verified |
| 9 | SLEEP wakes only on an acceptable interrupt; saved PC is the instruction after SLEEP | Confirmed | SH7604 §14.3.2 p.389; Table 4.11 p.76; Fig. 5.6 note p.99 | None |
| 10 | Reset sets SR mask 15 and VBR 0; ICR.VECMD resets to 0 (auto), external mode off-chip | Confirmed | SH7604 §4.1.2 p.69; §4.2.2 step 3 p.69; §5.2.3 p.83; §5.3.8 p.95-96 | None |
| 11 | Instruction state counts are minimums; IRL response 10+m1+m2+m3, min 13 | Confirmed | SH7604 §2 notes p.32; §5.5 Table 5.8 p.100 | None |
| 12 | SH7604 §5.6 permits an external source to clear on vector fetch | Confirmed in part; overread | SH7604 §5.6 p.101; §5.7.3 p.103-104 | It is about the IRL pin/vector fetch, not the SCU IST |
| 13 | SCU vectors/levels: VBlank-IN 40h/15, VBlank-OUT 41h/14, HBlank-IN 42h/13, Timer 0 43h/12 | Confirmed | SCU ST-097 §2.2 Table 2.1 p.27 | None |
| 14 | IMS 25FE00A0h write-only, reset 0000BFFFh, 1 = masked | Confirmed | SCU ST-097 §3.5 Fig. 3.21 p.57 | None |
| 15 | IST 25FE00A4h reset 0, 1 = occurred | Confirmed | SCU ST-097 §3.5 Fig. 3.22, Table 3.8 p.58-59 | Later revision calls IST read-only; write semantics superseded by No.07 |
| 16 | Writes to IST are prohibited | Confirmed | ST-210 No.07 p.4 | None |
| 17 | Timer 0: T0C 25FE0090h, T1MD TENB bit 0 at 25FE0098h, clear at VBlank-OUT, count HBlank-IN, fire on equality | Confirmed | SCU ST-097 §2.2 p.29-30; §3.4 p.55-56 | None |
| 18 | NTSC 263/224-line T0C table: 0 = VBlank-OUT; 1,2 = HBlank before effective lines 1,2; 224 = before the last; 225 = just after the screen; 263 = one line before the screen; 264+ never | Confirmed | ST-210 No.30 p.9 | Report's 263 wording is one line too early (see correction 5) |
| 19 | SCU registers must use cache-through addresses | Confirmed | ST-210 No.05 p.4 | None |
| 20 | TVSTAT (VDP2 004h): VBLANK bit 3, HBLANK bit 2, ODD bit 1 (always 1 non-interlace), PAL bit 0 | Confirmed | VDP2 ST-058-R2 p.21-22 | None |
| 21 | TVSTAT.VBLANK is valid only when TVMD.DISP=1; when DISP=0, VBLANK always reads 1 | Confirmed, newly found | Technical Bulletin #13 (Sattechs, 1995-06-02) | Missed by the report; affects TIM-02 |
| 22 | SMPC commands prohibited for 300 us after VBlank-IN; INTBACK collection begins at VBlank-OUT | Confirmed | SMPC ST-169-R1 p.16-17 | One "300 ms" typo at p.16; use 300 us |
| 23 | Slave-CPU blank interrupts bypass the SCU and are level signals | Confirmed | Sattechs, "Using Dual CPUs" §2.3 p.1-2 | New detail: slave HBlank = IRL2/41H, VBlank = IRL6/43H; out of scope |
| 24 | System Program mask routines write IST; acceptance clearing is not described | Confirmed | S8 p02_11 (SYS_SETSCUIM/SYS_CHGSCUIM); p01_10 | None |
| 25 | After the SCU mask is set/changed, the SCU interrupt status register is cleared; SYS_SETSCUIM writes the same mask value to IST | Confirmed, newly found | ST-162-R1 §2.1-2.2 p.9 | Missed; a documented clear on mask change, not on acceptance |
| 26 | The SCU clears an IST bit when the CPU accepts the interrupt | Unverified; model policy | No primary source found | Still a gap; a false "Bulletin #7/IACK" claim is circulating |

## Corrections and missed facts that would alter a requirement

1. **TVSTAT.VBLANK is gated by TVMD.DISP.** [S] Technical Bulletin #13 (Sattechs, 1995-06-02) says the VBLANK bit "becomes valid, only when DISP bit of TV screen mode register (TVMD: 180000H) is 1"; when DISP=0, "VBLANK bit will always be 1." The report's TIM-02 oracle ("TVSTAT agrees at literal ticks") is valid only when DISP=1. Add a DISP=0 case. The report's policy #2 ("raster runs regardless of TVMD display bit") is still [U]/policy; the TVSTAT read is now source-backed.
2. **SH7604 Table 2.16 has an erratum.** [S] p.38 labels BT "Delayed branch" and omits the label from BT/S; the state counts (3/1 for BT, 2/1 for BT/S) and Table 4.10 note 1 show the opposite. Use Table 4.10 / §4.5.1 for the inhibit list. INT-02 must not be hand-derived from Table 2.16 prose.
3. **The official System Library clears IST on a mask change.** [S] ST-162-R1 §2.1-2.2 p.9: after the mask is set/changed, the SCU interrupt status register is cleared; SYS_SETSCUIM writes the same mask value to IST (write 0 clears, write 1 maintains per the manual). This is a documented clear path, but on mask change, not acceptance. It also shows IST is writable in practice through the official library despite ST-210 No.07 prohibiting direct writes. Amend policy #3 and add a test.
4. **AIACK is A-Bus-only.** [S] SCU ST-097 §3.6 p.61: AIACK (25FE00A8h) acknowledges A-Bus interrupts; it does not clear VBlank/HBlank/Timer 0 IST bits. A web claim that "Sattechs Bulletin #7" says to use IACK or let hardware auto-clear is false: Bulletin #7 (Sattechs, 1995-06-02) is the disc-format change. Do not let this into requirements.
5. **T0C=263 wording.** [S] ST-210 No.30 p.9: "H-Blank-IN just 1 line before the beginning of the effective screen." The report's "before the line preceding the screen" is one line too early. Minor, but TIM-03 literals depend on it.
6. **SMPC 300 ms typo.** [S] ST-169-R1 p.16 says "300 ms" once; p.17 and Figure 2.5 say 300 us. Use 300 us. Minor.

## The central acceptance-clear question

- [S] SCU Table 3.8 p.59 says IST is read/write with write-0-clears, write-1-maintains. [S] ST-210 No.07 p.4 prohibits writing IST because the bit may not be active. [S] ST-162-R1 §2.1-2.2 p.9 documents clearing IST when the mask is changed, not on acceptance. [S] SH7604 §5.6 p.101 and §5.7.3 p.103-104 describe the SH7604 clearing its IRL pin level or on-chip source on acceptance; that is the CPU-side request latch, not the SCU's IST. [S] S8 p02_11 says the mask routines write IST and does not describe acceptance clearing.
- [U] No primary source read says the SCU clears an IST bit, or drops the request, when the CPU takes the interrupt. The inference is reasonable (otherwise a handler re-enters), but it is policy. The "IACK/Bulletin #7" web claim does not close it (correction 4).
- [I] Keep "clear that bit on acceptance" as model policy. Add a negative-control mutant that models "no auto-clear; clear only on IMS write" and show the guest handler fails under it, so the policy is visible and falsifiable within the model, not presented as hardware truth.

## Safe to state as source-backed vs must be labelled policy

**Source-backed [S]:** acceptance threshold level > SR.I3-I0; detection at instruction decode; SR then PC stack order (PC at SP, SR at SP+4); I3-I0 := level; vector = VBR + 4n; entry jump not delayed; the inhibit list (delayed branches and LDC/STC/LDS/STS families, with the Table 4.10 caveat); SLEEP wake only on an acceptable interrupt; saved PC = next instruction; reset SR mask 15 and VBR 0; ICR.VECMD reset 0 (auto) with external mode off-chip; instruction states are minimums; IRL response 10+m1+m2+m3, min 13; SCU vectors/levels 40h/15, 41h/14, 42h/13, 43h/12; IMS A0h write-only, reset 0000BFFFh, 1=masked; IST A4h reset 0, 1=occurred; IST write prohibition; Timer 0 T0C 90h, T1MD TENB bit 0 at 98h, clear at VBlank-OUT, count HBlank-IN, fire on equality; the NTSC 263/224 T0C table; cache-through SCU access; TVSTAT bit layout and ODD=1 non-interlace; TVSTAT.VBLANK=1 when TVMD.DISP=0; SMPC 300 us window and INTBACK at VBlank-OUT; slave blank interrupts bypass the SCU and are level signals.

**Policy [I] (do not present as source):** IST clear on acceptance; masked events stay set and deliver on unmask (the library's write-1 maintains masked bits, but "deliver on unmask" is a model choice); IMS writes act at the next boundary; raster constants, phase and ticks-per-line; tick is a step, not a state; boot state SR mask 15 / VBR 0 / external-vector preset; TENB=0 stops Timer 0 and mid-frame T0C/TENB changes; unimplemented sources never set IST; SMPC issue windows not enforced and no SMPC interrupt; failed entry/RTE is a typed sticky fault with no partial commit; sleep is terminal only when no source can occur above the mask; the raster running regardless of TVMD.DISP.

## Route impact

- [O] Profile 6 exists (`VS_PROFILE_DIRECT_LOAD_SH2 = 6`, `include/virtuasaturn/core.h:162`) and the seam is present in `src/sh2.c` and `src/core.c:1553-1666`; the report's D1-D7 dependency is met. The next milestone is implementation, not ISA work.
- [S]/[I] TIM-02 must add the DISP=0 TVSTAT case; SCU-02 must state the acceptance-clear policy and test the no-auto-clear alternative.
- [S]/[I] The official library's mask-change clear (ST-162-R1) gives a source-backed way for a guest to clear pending IST bits without deciding acceptance-clear; consider it in the guest design.
- [I] The route recommendation stands: source-ordered interrupt model on synthetic time, with the acceptance-clear rule labelled policy. No fact justifies switching to indexed colour first.
- [U] Still unverified: hardware behaviour when a masked source is unmasked; whether a still-set IST bit re-asserts immediately after RTE; the not-taken BT/S slot rule on hardware.

## Residual unknowns

- [U] SCU IST clear-on-acceptance (the central gap).
- [U] Whether a still-set IST bit re-asserts immediately after RTE, which is the "handler re-enters" question the policy exists to avoid.
- [U] Whether a masked source that becomes unmasked delivers the latched event once or is lost; the library's write-1 maintains the bit, but the delivery choice is policy.
- [U] TVSTAT.VBLANK phase relative to the synthetic raster when DISP=1; the bulletin gives validity, not phase.

## Strongest case against the source basis for this route

- [I] The rule that makes the route work -- IST clears on acceptance -- is the one rule no allowed primary source states. The only documented clears are a write 0 to IST (manual Table 3.8) that the final spec prohibits (ST-210 No.07), and the official library's mask-change write (ST-162-R1). A source-faithful model would clear on a mask change, not on acceptance; the report's model is a policy that makes handlers terminate.
- [I] The report's strongest-looking support for auto-clear is a category error: SH7604 Figures 5.8-5.9 and §5.7.3 say the SH7604 clears its IRL pin level or on-chip source on acceptance. That is the CPU-side request latch, not the SCU's IST bit. Treating them as the same is the central inferential leap.
- [I] The web is contaminated with plausible false citations: a "Sattechs Bulletin #7" auto-clear/IACK claim is repeated by secondary sources, but Bulletin #7 is the disc-format change and AIACK is A-Bus-only. A requirement built from that claim would be wrong.
- [S] Even the TVSTAT oracle is not a pure source fact as written: VBLANK is valid only when DISP=1 and reads 1 when DISP=0 (Bulletin #13). A guest that leaves the display off would make TIM-02 fail or force the model to be wrong.
- [S] The manual is not internally consistent: Table 2.16 p.38 mislabels BT as the delayed branch and omits BT/S, while the state counts and Table 4.10 show the opposite. Hand-derived expected values from the wrong table would protect the wrong instruction.
- [I] None of this invalidates the literal facts (vectors, levels, masks, Timer 0 table). It does mean the route's expected values are same-team policy for the central rule, and the claim must stay "source-ordered interrupt model on synthetic time", never "hardware-accurate interrupts".

## Sources read (2026-12-08; archived Sega manuals cited, not reproduced)

- [S] SH7604 Hardware Manual (ADE-602-085C): https://antime.kapsi.fi/sega/files/sh7604.pdf -- §§2, 4.1-4.7, 5.2-5.7, 14.3. HIGH.
- [S] SCU User's Manual ST-097-R5: https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf -- §§2.2, 3.4-3.6. HIGH.
- [S] SCU Final Specifications: Precautions ST-210: https://www.segaretro.org/images/9/94/ST-210-110194.pdf -- No.05, No.07, No.30. HIGH.
- [S] VDP2 Manual ST-058-R2: https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf -- TVSTAT p.21-22. HIGH.
- [S] SMPC Manual ST-169-R1: https://antime.kapsi.fi/sega/files/ST-169-R1-072694.pdf -- command timing p.16-17. HIGH.
- [S] Technical Bulletins (Sattechs): https://antime.kapsi.fi/sega/files/Sattechs.pdf -- Bulletin #13 (VBLANK/DISP), "Using Dual CPUs" §2.3. HIGH.
- [S] System Library User's Guide ST-162-R1: https://antime.kapsi.fi/sega/files/ST-162-R1-092994.pdf -- §2.1-2.2 p.9. HIGH.
- [S] System Program guide (S8): https://www.infochunk.com/saturn/segahtml_en/prgg/sysg/prog/hon/p02_11.htm and p01_10.htm. MEDIUM (HTML translation).
- [O] Repo: `src/sh2.c` (exception frame, eligibility, inhibit flag, sleep), `src/core.c:1553-1666`, `include/virtuasaturn/core.h:162` (profile 6), `src/sh2.h`. HIGH for presence, not for hardware truth.
- [U] No primary source on SCU IST clear-on-acceptance. Secondary claims (portthepast/REFORGE, emulator notes) are non-authoritative and one is demonstrably false; not used.
