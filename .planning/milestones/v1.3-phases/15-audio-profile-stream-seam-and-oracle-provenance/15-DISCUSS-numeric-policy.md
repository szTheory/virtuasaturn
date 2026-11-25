# Phase 15 DISCUSS: SCSP numeric policy (AUD-15 research)

Labels: [S] source fact (Sega SCSP User's Manual HTML archive, Copyright SEGA 1997, paraphrased), [I] inference, [U] unknown.
Base URL M = https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/ . Figures are GIFs at .../scsp/grp/ . Other emulators were not consulted.
AUDIO.md section 3 was context only. Two of its claims are corrected here: DISDL/DIPAN steps ARE in the HTML text (p04_27), and the pitch formula is in figure GIFs I could open.

## What I could and could not observe
- Opened and read (as images): i073_01 (Fig 4.45), i073_02 (cents formula), i074_01, i074_02, i042_01 (Fig 4.8 EG shape), i047_01 (Fig 4.12 slot block diagram).
- Not fetchable: segaretro.org returned an anti-bot page; no archive.org copy of the ST-077-R2-052594 PDF was found (segaretro lists it by name only [S, search result]). Fixed-point widths (phase accumulator fraction bits, EG step table, interpolation rounding) were NOT observed anywhere. Nothing here comes from the scanned PDF.
- HTML coverage was checked against the chart TOC (zumokuzi.htm): no EG rate table, no MVOL table, no interpolation arithmetic figure exists in the HTML set.

## Classification table
| Behavior | Class | Note |
|---|---|---|
| Output/resample rate fixed at 44.1 kHz; 1/44.1k = 22.68 us per Fs cycle | source-backed | [S] M p02_10, p03_10, p04_fm1. |
| Pitch relation, cents: n = 1200*log2((1024+FNS)/1024); Fn = Fo*2^(n/1200); FNS = 1024*(2^(P/1200)-1) | source-backed (figure only) | [S] formulas are only in GIFs i073_02/i074_01/i074_02 (p04_25 text just says "formula shown below"). Table 4.12 cents->ratio and Table 4.13 are in HTML text. |
| OCT 4-bit signed, range -8..+7 octaves; OCT=0,FNS=0 = source pitch; OCT=1 doubles | source-backed | [S] p02_10 (-8..+7), p04_25 + Fig 4.45 (Dh..3h run through 0, each OCT step is one octave, FNS spans one octave). |
| Table 4.13 spot values: +100 c = FNS 0x03D (60.9 -> 61), 200 c = 0x07D, 1100 c = 0x38D, then OCT+1 | source-backed | [S] p04_25. Dec column matches my arithmetic from the formula; hex column is the rounded decimal [I]. Do not rely on the table for >1 hex digit rounding beyond these rows. |
| Per-output-sample phase step = (1024+FNS)/1024 * 2^OCT source samples | model policy (derived) | [I] Follows from Fo = source sample rate and the fixed 44.1 kHz resample [S p04_25 example, p02_10]. The manual (p04_fm1) says PG produces a constant increment each Fs and accumulates it, but gives no bit widths [U]. |
| Phase accumulator fixed-point width / truncation of increment | unsupported-fault | [U]. Slice must not claim bit-exact phase. Restrict to FNS=0 and OCT >= 0 (integer steps 1,2,4..) or declare an exact rational model in the policy doc. |
| TL: 8 bits, attenuation weights -48,-24,-12,-6,-3,-1.5,-0.8,-0.4 dB; FFh = about -95.7 dB; TL=0 = no attenuation | source-backed | [S] M p04_24 Table 4.18 (ratios 1/256, 1/16, 1/4, 1/2, 1/sqrt2, ...; real 0.00391..0.9576). Text calls the bit-4 figure "Fig 4.50" but caption is 4.44 (manual typo, [I]). |
| SDIR=1 bypasses EG, TL and ALFO | source-backed | [S] p04_24. Useful: a slice that sets SDIR needs no EG at all (but must still fault on SDIR=0 with unsupported EG settings). |
| EG level domain: 10-bit, 000h = max level, 3FFh = silent | source-backed | [S] p04_22 text and Fig 4.8 (i042_01 axis). EG-value -> amplitude curve [U]. |
| DISDL 3 bits: 0 = off, 1..7 = -36,-30,-24,-18,-12,-6,0 dB (6 dB/step) | source-backed | [S] M p04_27 Table 4.20. Unity = DISDL 7. |
| DIPAN 5 bits: bit4 selects side; low 4 bits attenuate ONE channel by 3 dB/step (00h/10h = centre, both 0 dB; 0Fh/1Fh = -inf on that side); the other side stays 0 dB | source-backed | [S] p04_27 Table 4.21 (31 steps). This is attenuate-one-side, NOT constant-power; no further pan law is specified. Bit4=0 pans right (left channel attenuated). |
| Unity gain absolute meaning (digital full-scale vs DAC) | model policy | [I] TL=0, EG=000h, DISDL=7, DIPAN=0, MVOL=Fh all read as 0 dB, so "relative gain 1.0" is source-supported. How that maps to a 16-bit sample value is not stated; policy: output = int16 sample unchanged at all-unity. |
| MVOL 4 bits: 0h = silent, Fh = 0 dB (power-on 0 per p01_20; sample driver sets Fh) | source-backed (endpoints only) | [S] M p01_30 (0 = no sound, Fh = 0 dB), p04_12, p04_27. Intermediate steps [U]: fault on 1h..Eh. |
| Mixer overflow / clipping behavior | unsupported-fault | [S] manual says clipping noise exists and no overflow protection on the mix stack; saturation arithmetic is [U]. Policy: slice uses one slot or proven non-overflow sums, else typed fault. |
| EG rates AR/D1R/D2R/RR 0..1Fh: 0 = minimal change, 1Fh = maximum change; DL 0 = max level; D2R=0 = sustained | source-backed (qualitative) | [S] p04_22. Time per rate, key-rate scaling effect, hold time [U]. Fig 4.8's EGHOLD labels look swapped vs the text [I]; treat as manual inconsistency, [U]. |
| EG "instant on / zero after key-off" stub | model policy | See next section. Not source-backed as timing; only source-compatible. |
| Interpolation: "first-order interpolation" at 44.1 kHz resample; interpolation is its own slot pipeline step (OP4) | source-backed (existence only) | [S] p02_10, p04_fm2. Weight precision and rounding [U]. |
| Sample rounding / output truncation | model policy | [U]. Policy: no interpolation weights needed when step is integer (see below); any intermediate rounds by truncation toward zero in int32, documented. |
| SCSP clock 22.5792 MHz = 512 * 44.1 kHz; DSP 128 steps per Fs | source-backed | [S] p02_10 (512 = my arithmetic [I]). It is an SCSP clock, not SH-2. |

## Envelope: is "full level while key-on, zero after key-off" source-compatible?
- [I] Compatible settings: AR=1Fh, EGHOLD=0, D1R=0, D2R=0, DL=0, RR=1Fh, KRS=Fh (scaling off), LPSLNK=0. Reasoning from [S] p04_22: attack to EG 000h at max rate; DL=0 means decay 1 hands off immediately at 000h; D2R=0 = no attenuation, a sustained note; key-off decays at the RR max rate.
- [U] The manual only says rate 1Fh is "maximum change". It does NOT say one-sample or zero-time. So "instant" is policy, labeled so; claims restricted to silence after the declared key-off frame and full-level before it.
- Typed faults (unsupported): any other AR/D1R/D2R/RR/DL/KRS/LPSLNK/EGHOLD value (unless SDIR=1, which bypasses the EG per [S]); a nonzero TL is source-defined (weights above) and may be allowed.
- Model policy (not a fault): the one-frame attack and release edge, EG=000h held until key-off, silence from the next frame after key-off.
- Relative gain claims that ARE source-backed and testable: TL bit4 = exactly 1/2 amplitude of TL=0; DISDL step = 1/2 amplitude; DIPAN 02h = left channel at -6 dB (10^(-6/20) = 0.5012; any integer 1/2 shortcut is policy with a stated tolerance) [I].

## Interpolation and pitch fault boundary
- At OCT=0, FNS=0 the step is exactly 1 sample (OCT=1 gives 2, etc.), so any interpolation weight is 0 and the output equals the stored sample regardless of rounding [I]. Source-compatible without claiming any arithmetic. Negative OCT or FNS != 0 gives fractional phase: either typed fault or explicit "truncate phase to integer sample, no interpolation" policy which deliberately differs from [S] first-order interpolation; recommend fault in Phase 15, policy only in a later phase.
- Loop position and period claims then stay exact (integer step).

## Cadence candidates (SYNTHETIC POLICY; tick = one attempted SH-2 instruction dispatch)
Clocks 26.8741 / 28.6364 MHz are from FIDELITY.md (candidate, quoted from Overview Manual 3.1; not re-verified here [U]). Fs = 44100.
| Cadence | Arithmetic | Frames per 4096-tick call | Remainder | Comment |
|---|---|---|---|---|
| 649 | 28,636,400 / 44,100 = 649.35 cycles/Fs (NTSC 352 clock) | floor(4096/649) = 6 | 202 | Looks hardware-derived but ticks are instructions, not cycles; implies CPI of 1; invites a false timing claim. Equal-clock 320 mode gives 609 (26.8741 MHz / 44100 = 609.4), so no single number is "the" clock figure. |
| 640 | round multiple of 64, near 649 | 6 | 256 | Mild round number, no stated derivation. |
| 650 | rounded 649.35 | 6 | 196 | Pure rounding of one clock mode. |
| 512 | 2^9; SCSP is 512 clocks per Fs [S p02_10], unrelated to SH-2 | 8 exactly | 0 | Hand vectors: 1 frame = 512 ticks, 4096 ticks = exactly 8 frames, 2048 = 4. Chunk-invariance is by carrying ticks mod 512, easily checked by shift/mask. |
Recommendation: **512 ticks per audio frame**, declared as SYNTHETIC POLICY (named constant, label "model policy, not hardware timing"). Rationale: floor(ticks/512) and ticks&511 are trivial; vectors are easy; 4096/512 = 8 so the per-call cap divides evenly (no leftover-carry edge case at the cap); the recorded vectors need not change if later timing work gives each instruction a cycle cost, as long as the constant's label is respected. Do NOT describe it as 44.1 kHz of the SH-2 or imply ~22.58 M instructions/s [I: 512*44100 = 22.5792M, same number as the SCSP clock, a coincidence that readers may mistake for a derivation; state it explicitly].
Carry rule: keep (ticks mod cadence) in state so results are independent of how ticks are chunked.

## Strongest argument against this numeric policy
Every recorded vector bakes in 512 ticks/frame and the integer-step restriction. When v1.4 timing work gives instructions real cycle costs, ticks-per-frame stops being constant and all audio vectors are invalidated. Worse, the stub EG and the "unity = int16 unchanged" mapping give audible-looking output that could be read as accuracy; the manual provides no observable check for absolute amplitude, so only relative gain, period, loop position and silence are defensible. Mitigation: policy constants live in one named table in the policy doc with a [S]/[I]/[U] tag per entry, and the vectors reference the constant by name.

## Unknowns that need a scanned figure or PDF page (not in HTML text)
1. Phase generator fixed-point width and truncation (PG accumulator, Fig 4.13 detail; HTML has only block diagrams i048_01/i048_02, not read for bit widths).
2. EG rate tables: time per rate step, key-rate scaling effect, EGHOLD hold time, and whether AR=1Fh is single-sample.
3. EG value (10-bit) to amplitude mapping (attenuation per EG step).
4. First-order interpolation weight/rounding and 16 vs 8-bit sample handling.
5. MVOL steps 1h..Eh dB values.
6. Mix-stack/DAC saturation and the 16/18-bit output truncation.
7. Fig 4.8 vs text on EGHOLD polarity (manual inconsistency; needs the ST-077 original).
8. Whether the printed ST-077 pitch figures differ from the 1997 HTML (the HTML is a later edition than R2-052594, [I] from copyright dates).
