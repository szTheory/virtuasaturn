# Phase 15 discuss: main-CPU access to sound RAM / SCSP regs (profile 5)

Researched 2026-11-23 from primary sources only. Labels: [S] source fact, [I] inference, [U] unknown.
Manual text is (c) SEGA 1997: facts are paraphrased, nothing is quoted. The directory index (.../scsp/hon/) returns 403, so pages were found by following in-page links.
URL keys: SCSP = https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/ + page; SMPC = https://www.infochunk.com/saturn/segahtml_en/hard/smpc/hon/ + page.
Register-map pages (4.1/4.2 of SCSP manual) use sound-CPU addresses 0x100000+; main-side address = 0x25B00000 + same offset [S SCSP p01_10 Table 1.1].

## Q1. Access width (0x25A00000 sound RAM, 0x25B00000 registers)
- [S] p03_10 (3.1, "Precautions when interface with the main CPU"): main CPU reads/writes in 16-bit word units; byte access from the main CPU cannot be done. Each access is latched in an SCSP buffer and a wait is raised; avoid long runs of consecutive writes except at power-on (~100 ms to clear 4 Mbit RAM that way).
- [S] p01_10 (1.1, "Sound memory map"): byte access from the main side incl. SH-2 is prohibited; word or long-word units are recommended for efficiency when moving contiguous data.
- [S] p01_10 Table 1.1: sound RAM = 512 KB at 0x25A00000..0x25A7FFFF; control registers at 0x25B00000..0x25B00EE3; 0x25xxxxxx is the cache-through alias.
- [S] Table 1.1 shows the 16-bit register as an even byte (D15-D8) and odd byte (D7-D0): even address = high byte (big-endian), matching the 68000 layout.
- Reconciliation: no real contradiction. p03_10 states the interface limit (16-bit); p01_10 states usage advice. Both prohibit byte. Only long-word differs in wording.
- [I] A long-word SH-2 access is presumably split into two 16-bit cycles. [U] neither page says this, nor which half goes first, nor whether the split is atomic.
- [U] Behavior of a byte access that happens anyway (ignored, garbage, corrupts neighbor). The manual only says "prohibited".
- [U] Registers outside the map (e.g. 0x25B00EE4+) and sound RAM past 512 KB: mirrors/open bus not described on fetched pages. The register map says 1906 words total (p04_10, caption).
- Recommended policy (v1.3): admit ONLY aligned 16-bit reads and writes. Typed guest fault for byte (source-backed prohibition), odd-address word, and long-word. Record long-word as "documented as usable (p01_10) but unadmitted: split order is [U]". Unmapped addresses in the SCSP window: fault.
- Strongest argument against: p01_10 explicitly recommends long-word transfers, so real SH-2 code (memcpy to sound RAM, SGL-style loaders) will use them; faulting rejects documented-legal guests and could block the oracle guests. A big-endian two-word split is almost certainly right and cheap. Counter-counter: a wrong split order is silent corruption, a fault is loud; relax once an oracle or a second primary source fixes the order.

## Q2. Before the post-reset write of 0x0200 to 0x25B00400
- [S] p01_20 (1.2 "Rise from reset"): SMPC resets the sound system at power-on/reset button; sound CPU and SCSP cannot operate then. When SMPC releases SCSP reset, SCSP initializes its internal registers over ~30 us and access is prohibited for that window. After >=30 us the main side may access the block.
- [S] p01_20: before loading the sound program/data, MEM4MB must be set to 1 and DAC18B to 0. The page says that writing 0x0200 to the common register right after reset is mandatory, else operation is not guaranteed. (The page's text has a typo, "25B0040H"; Table 1.2 gives 25B00400/1.) After this write, sound RAM is accessible.
- [S] Table 1.2 / p04_12 Table 4.3: register at +0x400 = bits 15-10 reserved, bit9 M4 (MEM4MB), bit8 DB (DAC18B), bits 7-4 VER (read-only version), bits 3-0 MVOL. Table 4.3 prints "VER [7:5]" but the same table's layout and Table 1.2 imply [7:4]: a manual typo [I].
- [S] p04_29 (4.2.9): MEM4MB=0 selects 1 Mbit DRAM, =1 selects 4 Mbit DRAM; "must be 1 in this system". The address-mapping figure differs between the two settings.
- [S] p04_27: DAC18B=0 means 16-bit DAC (what Saturn has); MVOL, M4, DB are write-only.
- [S] p01_30 ("About MVOL"): MVOL=0 outputs no sound; 0xF = 0 dB, normal setting. So 0x0200 writes MVOL=0, which is silent until a later write sets it.
- [U] The hardware reset value of the register, and what a sound RAM access does while MEM4MB=0 (1 Mbit map, partial/aliased/garbled). The manual only says behavior is not guaranteed.
- [I] "Initial value" in Table 1.2 is the data the guest must write, not necessarily the reset value.
- Recommended policy: model the SCSP as released and past the 30 us window at profile-5 boot (no wall-time model); keep an `m4_written` gate. Before M4=1: sound RAM read/write => typed fault `sound_ram_before_meminit`; slot/common register writes are admitted except KYONEX (see Q4). Require DB=0. Treat MVOL=0 as silent output.
- Strongest argument against: gating on M4 invents a rule the manual does not state (it only says "not guaranteed"). A guest that skips the write but leaves hardware in an unknown state would fault in our model although some real hardware might happen to work. Counter: "not guaranteed" is exactly the case where a loud fault beats a made-up behavior.

## Q3. Slots/EG/mixer with the 68000 held in reset (SNDOFF state)
- [S] SMPC p01_10 (1.1, power-on initial state): sound CPU OFF (held in reset; started with SNDON); VDP1, VDP2, SCU and SCSP ON and accessible from SH-2.
- [S] SCSP p01_20: main block (SH-2, SCU) may read/write the sound block, the sound block cannot access the main block. The sound CPU is released by SMPC only after the download. Reset of the SCSP itself and reset of the 68000 are separate steps.
- [S] SCSP p01_10 (1.1): sound-block registers and RAM are accessible/read-write from the main block (some regs are read-only/write-only), and "it is also possible to control the sound block by the main block". This is the manual's textual support for profile 5.
- [S] SMPC p02_30 (SNDON/SNDOFF entries; codes 06H/07H, no SMPC interrupt, ~30 us): SNDOFF stops the 68000. The remark says the sound block may only be stopped for the minimum needed (e.g. loading the sound driver) and restarted at once; there must be no 0.5 s-or-longer gap with no main-side access to sound RAM, and if the 68000 is not wanted, run a dummy infinite-loop program instead. Otherwise sound RAM/block operation is not guaranteed.
- [I] The SCSP is a separate LSI from the 68000 (SCSP p02_10 specs), so slots, EG, mixer and DAC output presumably run with the 68000 in reset. [U] No page says explicitly "slots run while 68K is in reset".
- [U] What exactly breaks after the 0.5 s non-access condition (DRAM refresh dependency on the 68K bus cycle?). The page does not explain the mechanism.
- Recommended policy: profile 5 = SMPC SNDOFF default state, 68000 never started, SNDON/SNDOFF not modeled. Mark "no-68K, no-dummy-loop" as a deviation from Sega's recommended practice, not as a hardware-faithful claim. Do not model the 0.5 s rule, but record it as an oracle-provenance caveat.
- Strongest argument against: the manual's own advice is to keep the 68000 running a dummy loop, so profile 5 may exercise a configuration Sega warned is not guaranteed, and the 0.5 s remark hints at a hardware coupling between main-side RAM access and the stopped block. Profile 5 audio may therefore never be oracle-comparable with real hardware. Mitigation: label profile 5 "documented-capability-only" and keep the dummy-loop 68K variant as a candidate for a later profile.

## Q4. Minimal admitted subset for PCM-only slot playback
Slot n base = 0x25B00000 + n*0x20, 18 bytes used (p04_11 Tables 4.1/4.2); all offsets are 16-bit registers. R/W status from p04_21..p04_27 field headings; [S] p04_20: reading a write-only register or bit returns 0; reserved/read-only bits must be written as 0.
| Off | Fields (bit ranges) | Source note |
|---|---|---|
| +00 | KYONEX 12 (W), KYONB 11 (R/W), SBCTL 10:9, SSCTL 8:7, LPCTL 6:5, PCM8B 4, SA[19:16] 3:0 | p04_21 |
| +02 | SA[15:0] | p04_21 |
| +04 | LSA[15:0] (samples from SA) | p04_21 |
| +06 | LEA[15:0] (samples from SA) | p04_21 |
| +08 | D2R 15:11, D1R 10:6, EGHOLD 5, AR 4:0 | p04_22 |
| +0A | LPSLNK 14, KRS 13:10, DL 9:5, RR 4:0 | p04_22 |
| +0C | STWINH 9, SDIR 8, TL[7:0] | p04_23/24 |
| +10 | OCT 14:11, FNS[9:0] 9:0 | p04_25 |
| +14 | ISEL 6:3, IMXL 2:0 (IMXL=0 means do not feed DSP mix) | p04_27 |
| +16 | DISDL 15:13, DIPAN 12:8, EFSDL 7:5, EFPAN 4:0 | p04_27 |
| +0x400 | M4 9, DB 8, VER 7:4 (R), MVOL 3:0 (W); all but VER write-only | p04_12/29 |
Bit positions are derived by me from the MSB-first layout table [I]; offsets +0E (FM modulation), +12 (LFO) are out of the PCM-only subset.
- [S] KYONEX: writing 1 to the bit in any slot executes key-on/key-off for ALL slots according to each slot's KYONB (1 = on, 0 = off); no need to write 0 back (p04_21).
- [S] SSCTL=0 selects waveform data from sound RAM; 1 = noise, 2 = all zeros, 3 unavailable (p04_21). Admit 0 only.
- [S] SBCTL bit0 inverts non-sign bits, bit1 inverts the sign bit of source data; admit 0 only [I, to keep the first oracle simple].
- [S] PCM8B: 0 = 16-bit 2's-complement, 1 = 8-bit 2's-complement. SA is a byte address; for 16-bit data SA bit0 must be 0. LPCTL: 0 off, 1 forward loop, 2 reverse loop, 3 alternating loop. With loop off, playback ends when the read point reaches LEA; otherwise it ends at maximum attenuation after release (p04_21).
- [S] FNS=0 and OCT=0 plays at the source rate (44.1 kHz output, first-order interpolation, p02_10/p04_25). OCT is 4 bits; the pitch table suggests OCT=0xF is one octave down, i.e. 2's complement [I]. [U] the exact phase-increment formula: it is an image on p04_25 and was not extractable.
- [S] TL: 8 bits, each set bit adds attenuation (-0.4, -0.8, -1.5, -3, -6, -12, -24, -48 dB from bit0 to bit7; FFH = -95.7 dB) (p04_24). SDIR=1 bypasses EG/TL/ALFO.
- [S] DISDL 0 = muted, 1..7 = -36/-30/-24/-18/-12/-6/0 dB. DIPAN: bit4 = 0 attenuates left, 1 attenuates right; low 4 bits give 3 dB steps, 0xF = -inf; 0x00 and 0x10 are center (p04_27). EFSDL/EFPAN apply to DSP/EXTS output only, so admit EFSDL=0.
- [S] EG: attack/decay1/decay2/release, EG value 0x3FF = max attenuation; the rate fields give "change per step" with 0 = minimum and 0x1F = maximum; DL=0 is the loudest hold level; D2R=0 means sustain (p04_22). [U] the rate-to-time tables and the exact EG update arithmetic (figure-only on fetched pages).
- [S] At EG = 0x3FF the slot does not read RAM; key off unused slots (p03_10 3.2). Slots use 2 memory cycles each of 128/sample; main-CPU access has lower priority than slot reads and is stalled (p03_10).
- [U] Reset values of slot registers; the manual's fetched pages state none. [U] MVOL gain steps other than 0 = mute, 0xF = 0 dB.
- Recommended admitted subset (v1.3): common 0x400 write; per slot +00 (KYONB, KYONEX, SSCTL=0, SBCTL=0, LPCTL in {0,1}, PCM8B, SA), +02, +04, +06, +0A (LPSLNK=0, KRS=0xF), +08 (EGHOLD=0, D2R=0), +0C (SDIR=0, STWINH=0, TL), +10, +14 (=0), +16 (DISDL, DIPAN, EFSDL=0, EFPAN=0). Any other register in 0x25B00000..0x25B00EE3, or a non-zero in an unadmitted field: typed fault `scsp_unadmitted_field`. Reads of write-only fields return 0 [S]; reads of 0x400 return only VER, which is [U]: fault or return 0 flagged.
- Because EG timing and the pitch formula are [U] in the fetched text, record them as oracle-provenance risks, not behavior claims. To avoid claiming sample-exact EG, restrict first tests to AR=0x1F, D1R=0, DL=0, RR=0x1F [I], and compare steady-state output only.
- Strongest argument against: this subset is narrow enough that nothing real runs on it; faulting on everything else turns every real driver into a fault test, and the EG/pitch unknowns mean even the admitted playback is not oracle-verifiable from the manual alone. A broader "accept-and-store, play only PCM" policy would be more useful. Counter: storing unmodeled fields silently makes false support claims, which this project's provenance rules prohibit.

## Not found / not reached
- SCSP sound-CPU interrupt/timer/DMA details (p04_2a..2d), DSP pages, and SCU B-bus wide-access wording (SCU p01_10/p03_10 returned 404) were not read; the B-bus width of a long-word SH-2 access therefore stays [U].
