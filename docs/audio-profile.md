# Profile 5 audio (SCSP PCM seam)

Profile 5 (`VS_PROFILE_DIRECT_LOAD_AUDIO`, named `direct-load-scsp-audio`) is profile 4 plus a main-side, SH-2-driven SCSP PCM seam with the 68000 sound CPU held in reset. It is labeled documented-capability-only (D-12): at power-on the 68000 is off and the sound block is accessible from the main side [S SMPC p01_10, M p01_10], but no page says the slots run in that state. The SNDOFF remark at SMPC p02_30 discourages leaving sound RAM without main-side access for 0.5 s or more; that remark is recorded as a provenance caveat and is not modeled.

Phase 15 frames were idle zeros, and `VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK` said slot playback did not exist yet. Phase 16 adds the PCM slot engine and clears that bit. `available=1` still means the stream exists, and frames with no PLAYING slot are still counted zeros. `vs_audio_profile_info.unavailable_features` defines fourteen bits, all prefixed `VS_AUDIO_UNAVAILABLE_`: `SLOT_PLAYBACK` 0x0001, `SOUND_CPU` 0x0002, `DSP` 0x0004, `FM` 0x0008, `LFO` 0x0010, `NOISE` 0x0020, `DMA` 0x0040, `TIMERS` 0x0080, `INTERRUPTS` 0x0100, `EXACT_ENVELOPE` 0x0200, `INTERPOLATION` 0x0400, `DAC_18BIT` 0x0800, `HARDWARE_TIMING` 0x1000 and `ALTERNATE_LOOP` 0x2000. The mask is `0x3ffe` from Phase 16, with the other thirteen bits still set; the Phase-15 mask was `0x3fff`. `VS_AUDIO_UNAVAILABLE_ALTERNATE_LOOP` covers the LPCTL reverse and alternating loop modes, which Phase 16 faults (D-13, AUD-08).

## Synthetic stream policy

`VS_AUDIO_TICKS_PER_FRAME` (512), `VS_AUDIO_FIFO_FRAMES` (256), `VS_AUDIO_FRAMES_PER_ADVANCE` (8) and `VS_AUDIO_READ_FRAMES_PER_CALL` (256) are synthetic model policy, labeled like the `VS_GRAPHICS_*` quotas (D-08, D-09). None is a hardware timing or an SCSP capacity.

M p02_10 gives the SCSP clock as 22.5792 MHz and Fs as 44.1 kHz [S, carried from the discuss notes]. Their ratio, 512, is project arithmetic [I], not a figure the page states. A tick is one attempted SH-2 dispatch, so the equality with `VS_AUDIO_TICKS_PER_FRAME` is a coincidence, not a derivation. No 44.1 kHz output timing and no rate of 22.58 M instructions/s is claimed.

The tick carry (ticks mod 512) is instance state cleared by reset and every load, so total frames equal floor(total ticks / 512) for any advance partition. Where frame production sits within a tick is stated once, in the [API contract](api-contract.md#profile-5-audio-stream-seam-phase-15).

## Numeric-behavior record (AUD-15)

Each source row is either carried from the 2026-11-23 discuss research notes (15-DISCUSS-numeric-policy.md and 15-DISCUSS-source-access.md, Phase 15 planning records; pages accessed 2026-11-23 and not re-read during Phase 15 execution) or re-read on 2026-11-24 UTC in Phase 16 research (16-RESEARCH.md section A), as each row's Provenance states. A source row claims only what its notes or re-read record. Source keys are listed under Sources consulted; `grp/` ids are figure GIFs. Manual material is Copyright SEGA 1997 and every Note is a paraphrase. Classes: `source-backed` (page text), `source-backed-figure` (stated only in a figure), `model-policy` (project choice), `inference` (project reasoning from sources), `unsupported-fault` (Phase 16 typed fault), `unknown`. Bare D-numbers are the Phase 15 context decisions (15-CONTEXT.md), numbered in document order; `16-CONTEXT D-NN` names a Phase 16 context decision (16-CONTEXT.md, same numbering rule); AUD-numbers are milestone requirements.

| Behavior | Class | Source | Note | Provenance |
|---|---|---|---|---|
| `output_rate` | source-backed | M p02_10, p03_10, p04_fm1 | The output and resample rate is fixed at 44.1 kHz, one Fs period about 22.68 us. The synthetic stream does not claim this timing. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `scsp_clock` | source-backed | M p02_10 | The SCSP clock figure is 22.5792 MHz and Fs is 44.1 kHz. This is an SCSP clock, not an SH-2 clock. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `scsp_clock_512` | inference | M p02_10 | 22.5792 MHz / 44.1 kHz = 512 is project arithmetic, marked [I] in the discuss notes; the page does not state the factor. | project record |
| `cadence` | model-policy | project policy | `VS_AUDIO_TICKS_PER_FRAME`: one stereo frame per 512 synthetic ticks. Its equality with `scsp_clock_512` is a coincidence, not a derivation. | project record |
| `tick_carry` | model-policy | project policy | Ticks mod 512 carry across calls and are cleared by reset and every load; total frames are floor(total ticks / 512) for every partition and stop reason. | project record |
| `fifo_capacity` | model-policy | project policy | 256-frame FIFO and 256-frame read bound; at most 8 new frames per 4096-tick advance. Not an SCSP buffer size. | project record |
| `keyon_frame` | model-policy | project policy | A KYONEX store at 1-based tick ordinal T (since reset or load) first sounds in frame `f0 = (T-1)//512`; frames before f0 are [0,0], and frame f0 outputs sample index 0. Follows from the per-tick order in api-contract.md; confirmed by the Phase 16 diagnostic vector (audio_profile_contract); still model policy, observed against the model, not hardware. | project record |
| `pitch_formula` | source-backed-figure | grp/i073_02, grp/i074_01, grp/i074_02 | The figures relate FNS to pitch: within one octave the frequency ratio is (1024+FNS)/1024, also given in cents as 1200 log2 of that ratio. The p04_25 text only points to the figures. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `oct_range` | source-backed | M p02_10, p04_25, grp/i073_01 | OCT is a 4-bit signed octave from -8 to +7. OCT=0 with FNS=0 plays at the source rate, and each OCT step is one octave (Fig 4.45). | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `oct_encoding` | inference | grp/i073_01 | Two's-complement encoding, so OCT bit 3 marks a negative octave, is inferred from the figure's Dh-to-3h ordering through 0. | project record |
| `pitch_step` | model-policy | project policy | Each output sample advances the source position by (1024+FNS)/1024 x 2^OCT samples, derived from `pitch_formula` and the fixed output rate. The admitted subset gives integer steps 1, 2, 4 up to 128. | project record |
| `pitch_admitted` | unsupported-fault | project policy | OCT >= 0 with FNS = 0 is admitted. FNS != 0 or OCT < 0 is a typed unsupported fault at KYONEX (`slot_validation`). Phase 16 keeps the fault because no exact rational model is admitted (D-14, 16-CONTEXT D-09), so the Table 4.13 B3 example faults (`pitch_examples`). | project record |
| `phase_accumulator` | unknown | M p04_fm1 | The page says the phase generator adds a constant increment each Fs but gives no widths. Accumulator width and increment truncation are unknown; no bit-exact phase claim is made. | project record |
| `interpolation_existence` | source-backed | M p02_10, p04_fm2 | Resampling uses first-order interpolation, which is its own step in the slot pipeline. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `interpolation_weights` | unknown | M p02_10, p04_fm2 | Weight precision and rounding are not stated. | project record |
| `interpolation_integer_step` | inference | M p02_10, p04_fm2 | At an integer step every interpolation weight is zero, so the stored sample is output whatever the rounding. The admitted pitch subset therefore needs no weights. | project record |
| `tl_weights` | source-backed | M p04_24 | Table 4.18: each TL bit adds a fixed nominal attenuation, from -0.4 dB at bit 0 to -48 dB at bit 7, each about twice the previous; TL=0 is no attenuation and FFh is about -95.7 dB. The table's real-number ratio row prints the binary fractions 0.5, 0.25, 0.0625 and 0.00391 for bits 4 to 7 and irrational ratios (about 0.707, 0.841, 0.917 and 0.958) for bits 3 to 0. Bit 4 is a nominal -6 dB weight, amplitude ratio 10^(-6/20), about 0.5012, which the table prints as 0.5. This row claims the nominal weights and the printed ratios only, not an exact hardware half. | re-read 2026-11-24 UTC in Phase 16 research |
| `tl_bit4_half` | model-policy | project policy | The vector policy applies TL bit 4 as an exact halving, one shift of `gain_division`, which equals the 0.5 that the Table 4.18 real-number row prints for bit 4; for an expanded 8-bit sample x the halving of x*256 is exact because the operand is a multiple of 256. Tolerance against the nominal -6 dB: ratio 0.5 vs 0.501187, a relative deviation of 0.24 percent or 0.021 dB, at most 20 LSB at the diagnostic's peak slot-1 input of 16384. Any claim stays relative gain within that tolerance. Evidence: discuss numeric-policy lines 21 and 40. | project record |
| `level_power_of_two` | model-policy | project policy | TL bits 4 to 7 apply as exact shifts of 1, 2, 4 and 8 halvings, matching the binary fractions that the Table 4.18 real-number row prints for them. DISDL steps and even DIPAN steps also apply as exact shifts under the `tl_bit4_half` rule, deviating 0.021 dB per halving from the nominal dB values. TL bits 0 to 3 have no integer rule and fault with SDIR=0 (`tl_low_bits`); odd DIPAN steps fault (`dipan_odd_steps`). | project record |
| `sdir_bypass` | source-backed | M p04_24 | SDIR=1 bypasses the EG, TL and amplitude LFO for that slot. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `disdl_steps` | source-backed | M p04_27 | Table 4.20: DISDL 0 mutes the direct output; values 1 to 7 rise from -36 dB to 0 dB in 6 dB steps, so 7 is unity. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `dipan_steps` | source-backed | M p04_27 | Table 4.21: bit 4 picks the attenuated side (0 attenuates left), and the low four bits attenuate that one side by 3 dB per step, down to muted at Fh; the other side stays at 0 dB, and 00h and 10h are centre. This is one-side attenuation, not constant power. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `mvol_endpoints` | source-backed | M p01_30, p04_12 | MVOL 0 gives no output and Fh is 0 dB, the normal setting. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `mvol_intermediate` | unsupported-fault | project policy | MVOL 1h to Eh has no recorded step values; Phase 16 faults them (D-16). | project record |
| `unity_mapping` | model-policy | project policy | At all-unity settings (TL=0, EG 000h or SDIR=1, DISDL=7, DIPAN 00h or 10h, MVOL=Fh) the output equals the int16 sample unchanged. The source supports relative gain 1.0 only, not a full-scale or DAC level. | project record |
| `eg_level_domain` | source-backed-figure | M p04_22, grp/i042_01 | The EG level is 10 bits: 000h is maximum level and 3FFh is silent (page text and the Fig 4.8 axis). | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `eg_rates` | source-backed | M p04_22 | Qualitative only: AR, D1R, D2R and RR run from 0 (minimal change per step) to 1Fh (maximum change); DL=0 is the loudest hold level and D2R=0 sustains. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `eg_timing` | unknown | M p04_22 | Time per rate step, key-rate scaling, EGHOLD hold time and whether rate 1Fh takes one sample are not stated. | project record |
| `eg_stub` | model-policy | project policy | Admitted only as AR=1Fh, D1R=0, D2R=0, DL=0, RR=1Fh, KRS=Fh, EGHOLD=0, LPSLNK=0, or with SDIR=1. Full level from the key-on frame and silence from the frame after key-off; these one-frame edges are policy, not source timing (D-15). | project record |
| `eg_other` | unsupported-fault | project policy | Every other EG setting with SDIR=0 is a typed fault in Phase 16 (D-15). | project record |
| `mix_sum` | model-policy | project policy | Slot outputs after level and pan are summed per channel in int32 with no headroom scaling; the discuss notes record no mix arithmetic. | project record |
| `mix_saturation` | model-policy | project policy | The 32 slot outputs per channel sum in int32 (at most 2^20 in magnitude, so the sum cannot overflow), the MVOL endpoint applies (0 mutes, Fh is unity), and the sum clamps once to [-32768, 32767]. The manual mentions clipping noise and no overflow protection on the mix stack but gives no saturation arithmetic, so the single clamp is project policy (16-CONTEXT D-11). Plan 16-06 owns the clip vectors. | project record |
| `rounding` | model-policy | project policy | Integer arithmetic only; any intermediate result truncates toward zero in int32. Diagnostic values are chosen so admitted gains are exact. | project record |
| `loop_end` | inference | M p04_21 | LEA is exclusive (the sample at LEA is not output) and a normal loop wraps to LSA. The page defines LSA and LEA but not whether LEA itself is played; a step that overshoots LEA is defined by `loop_wrap`. The Phase 16 diagnostic vector observes slot 1 silent from frame f0+128 and slot 0 at index 0 again at f0+128; LEA exclusivity itself stays inference (the page does not state it). | project record |
| `loop_wrap` | model-policy | project policy | A normal-loop position that reaches or passes LEA wraps to LSA + (pos - LSA) mod (LEA - LSA), so a step that overshoots LEA is defined and observable; the validator does not require LEA - LSA to be a multiple of the step. With LSA 1, LEA 6 and step 4 the indices are 0, 4, 3, 2, 1, 5, 4, 3 (`audio_slot_contract` case `loop_step_overshoot`, `audio_access_contract` `pitch_steps`). Loop-off playback ends once pos >= LEA, so a step past LEA ends it like a step onto LEA (case `loop_off_end_step2`). M p04_21 does not state hardware overshoot behavior (16-CONTEXT D-08). | project record |
| `loop_off_stop` | source-backed | M p04_21 | With LPCTL=0 playback ends when the read point reaches LEA; with a loop it ends at maximum attenuation after release. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `loop_off_silence` | model-policy | project policy | A slot whose loop-off playback has ended contributes zero until its next key-on. | project record |
| `loop_modes_unadmitted` | unsupported-fault | M p04_21 | The page defines LPCTL 2 (reverse) and 3 (alternating) loops. Phase 16 faults them at KYONEX (`slot_validation`; D-13, AUD-08), and `VS_AUDIO_UNAVAILABLE_ALTERNATE_LOOP` reports them. | project record |
| `pcm8_format` | source-backed | M p04_21 | PCM8B=0 selects 16-bit and PCM8B=1 selects 8-bit two's-complement samples. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `pcm8_expansion` | model-policy | project policy | An 8-bit sample x becomes the int16 value x*256 (shift left 8); the source does not state the expansion. | project record |
| `sample_addressing` | source-backed | M p04_21 | SA is a byte address and must be even for 16-bit data; LSA and LEA count samples from SA. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `byte_order` | source-backed | M p01_10 | Table 1.1: in a 16-bit register or word the even address holds the high byte (big-endian, matching the 68000 layout). | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `access_width` | unsupported-fault | M p03_10, p01_10 | Aligned 16-bit main-side reads and writes only; byte, odd-address and long-word accesses are typed faults (D-10). Both pages prohibit byte access, p03_10 states word units only while p01_10 recommends word or long-word, and the long-word split order is unknown. | project record |
| `meminit_gate` | model-policy | M p01_20 | Any other sound RAM or register access before the post-reset 0x0200 write to 0x25B00400 (MEM4MB=1, DAC18B=0, MVOL=0) is a typed fault. The page says operation is not guaranteed without that write and gives no reset values (D-11). | project record |
| `common_register_fields` | source-backed | M p01_20, p04_12, p04_27, p04_29 | Tables 1.2 and 4.3: at +0x400, bit 9 is MEM4MB, bit 8 DAC18B, bits 7-4 VER and bits 3-0 MVOL; MEM4MB, DAC18B and MVOL are write-only (p04_27, p04_29). Neither table gives VER an access class or a read value, so the Phase 15 note's read-only VER is not claimed. MEM4MB must be 1 in this system and DAC18B=0 selects the 16-bit DAC. | re-read 2026-11-24 UTC in Phase 16 research |
| `sound_cpu_reset` | inference | SMPC p01_10, M p01_10, p01_20, p02_10 | Slots, EG and mixer are presumed to run with the 68000 held in reset because the SCSP is a separate LSI and the block is controllable from the main side. No page states it, so profile 5 is documented-capability-only (D-12). | project record |
| `register_subset` | model-policy | project policy | PCM only: SSCTL=0, SBCTL=0, LPCTL off or normal loop, and no FM, LFO, DSP, noise, DMA, timer or interrupt enables; anything else is a typed fault (D-13). | project record |
| `slot_register_stride` | source-backed | M p04_11, p04_27, p01_10 | Table 4.1 places slot n at sound-CPU offset 100000h + n x 20h, slot 0 spanning 100000h to 100017h, and Table 4.2 lists twelve words +00h to +16h; Table 4.24 puts slot 0's EFSDL/EFPAN byte at 100017h. Each slot therefore uses 0x18 bytes (+00h to +17h) at a 0x20 stride from 0x25B00000 on the main side (the main-side base is `sound_memory_map`, carried from p01_10), and +18h, +1Ah, +1Ch and +1Eh are undescribed holes. +0Eh (FM) and +12h (LFO) are real words. The Phase 15 note's "18 bytes used" read the hexadecimal size 18H as decimal. | re-read 2026-11-24 UTC in Phase 16 research |
| `slot_bit_positions` | inference | M p04_21 to p04_27 | Field bit positions (for example KYONEX bit 12, KYONB bit 11, LPCTL bits 6-5 and PCM8B bit 4 at +00) are derived MSB-first from the layout tables; the pages do not state them as numbers. | project record |
| `kyonex_all_slots` | source-backed | M p04_21 | Writing 1 to KYONEX in any slot applies key-on or key-off to every slot according to each slot's KYONB; the bit need not be written back to 0. | re-read 2026-11-24 UTC in Phase 16 research |
| `write_only_reads` | source-backed | M p04_20, p04_21, p04_27, p04_29 | Reading a write-only register or bit returns 0, and read-only bits must be written as 0. The write-only fields are KYONEX (p04_21), MVOL and DAC18B (p04_27) and MEM4MB (p04_29). The page does not address reserved bits or access width; the Phase 15 note's reserved-bit clause is not on it. | re-read 2026-11-24 UTC in Phase 16 research |
| `sound_memory_map` | source-backed | M p01_10 | Table 1.1: 512 KB of sound RAM at 0x25A00000 to 0x25A7FFFF and control registers at 0x25B00000 to 0x25B00EE3, both through the cache-through alias. | carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15 |
| `slot_register_rw` | source-backed | M p04_20, p04_21, p04_27, p04_29 | KYONEX (+00 bit 12), MVOL and DAC18B (+400) and MEM4MB (+400) are headed write-only; every other documented slot field is headed read/write. The model stores each slot word raw and reads it back as written except KYONEX, which reads 0, and a +400 read returns 0, so VER reads 0 as model policy (16-CONTEXT D-16). | re-read 2026-11-24 UTC in Phase 16 research |
| `kyonex_keyed_slot` | source-backed-figure | grp/i035_01 (Fig 4.2), M p04_21 | Fig 4.2: writing KYONB=1 only registers a key-on; the first KYONEX then executes it; a further KYONEX while KYONB stays 1 is labeled ignored; KYONB=0 followed by KYONEX executes key-off; a further KYONEX with KYONB=0 is labeled meaningless. The labels are printed in Japanese and the translation is the project's. The model therefore leaves a playing keyed-on slot running and keys off a KYONB=0 slot. | re-read 2026-11-24 UTC in Phase 16 research |
| `kyonex_ended_ignored` | model-policy | project policy | A loop-off slot that has ended while its KYONB stays 1 counts as keyed on and ignores a further KYONEX, like any keyed-on slot (`kyonex_keyed_slot`); restart needs a key-off KYONEX first. Decided 2026-11-24 UTC (16-CONTEXT D-07) as narrower than restarting and closer to the figure, which does not show an ended slot. Change trigger: a guest cue that re-keys a finished slot without key-off. | project record |
| `kyonex_latch` | model-policy | project policy | Slot fields are latched at KYONEX (16-CONTEXT D-06): later writes to a playing slot's words change only the register file until the next KYONEX. Sample RAM is read at frame time, not latched; MVOL is global and read every frame. Hardware live-read behavior is unknown. Change trigger: any guest cue that edits a playing slot. | project record |
| `key_off_frame` | model-policy | project policy | A key-off KYONEX store at 1-based tick ordinal T silences the slot from frame `(T-1)//512`, symmetric with `keyon_frame`; earlier frames keep its output (16-CONTEXT D-07). With the `eg_stub` this is the one-frame release edge, policy rather than source timing. | project record |
| `gain_division` | model-policy | project policy | Per channel, each slot's output is one truncating-toward-zero integer division of its sample by 2^(tl_shift + disdl_shift + pan_shift), so stage order cannot change a result (16-CONTEXT D-10). tl_shift = TL>>4 from TL bits 4-7, and 0 when SDIR=1; DISDL 7 to 1 give disdl_shift 0 to 6 and DISDL 0 mutes; an even DIPAN step 2m gives pan_shift m on the side that bit 4 selects, and 0Fh mutes that side; MVOL 0 mutes and Fh is unity. The shift sum is at most 28. Right shift is never used for attenuation because it floors negative values. | project record |
| `tl_low_bits` | unsupported-fault | M p04_24 | With SDIR=0, nonzero TL bits 0-3 are explicit typed faults at KYONEX (`slot_validation`), not weighted: their Table 4.18 ratios are irrational and no integer rule is recorded. TL bits 4-7 are exact shifts (`gain_division`), so ROADMAP SC4 "total-level bit weights" is met by bits 4-7 plus these faults. A Q16 gain table for bits 0-3 is a later reversible widening (16-CONTEXT D-10). | project record |
| `dipan_odd_steps` | unsupported-fault | M p04_27 | Odd DIPAN steps 1 to 13 on either side (3 dB multiples that are not whole halvings) fault at KYONEX (`slot_validation`); even steps are exact shifts and 0Fh mutes the attenuated side (`gain_division`, 16-CONTEXT D-10). | project record |
| `reserved_bits` | unsupported-fault | project policy | Nonzero reserved bits in a word of a slot that a KYONEX would start fault at KYONEX (`slot_validation`): +00 bits 15-13, +0C bits 15-10 and +10 bits 15 and 10; the +0E, +12 and +14 words must be 0 whole and +08/+0A follow `eg_stub`. The manual does not address reserved bits (`write_only_reads`), so this is a narrowing inference, relaxable later. | project record |
| `slot_validation` | unsupported-fault | project policy | Global features fault at the store (fault table rows 6, 7 and 9). Slot features are stored raw and checked at KYONEX: every slot the KYONEX would start is validated before any is applied, in ascending slot then word order, and the first offender names its register word in fault_address while the KYONEX store is the pc (16-CONTEXT D-05). A refused KYONEX applies no key-on or key-off. The renderer has no fault path, which is how no partial frame is published. | project record |
| `common_map_unsupported` | unsupported-fault | M p04_12 | After init, every word 0x25B00402 to 0x25B00EE2, read or write, faults AUDIO_UNSUPPORTED. Table 4.3 places the ring buffer at +02, MIDI at +04/+06, the slot monitor at +08 (a setting-prohibited span follows), DMA at +12 to +16, timers at +18 to +1C, sound-CPU interrupts at +1E to +28 and main-CPU interrupts at +2A to +2E; the words from 0x25B00430 are not described on the pages read. | project record |
| `sndon_fault` | unsupported-fault | project policy | On profile 5 only, a byte store of 0x06 (SNDON) or 0x07 (SNDOFF) to SMPC COMREG 0x2010001F faults AUDIO_UNSUPPORTED at 0x2010001F, so the 68000 stays in reset (16-CONTEXT D-04). Profiles 3 and 4 keep DATA_RANGE for those stores; profiles 1 and 2 do not decode byte stores, so the same instruction is UNKNOWN_OPCODE there. | project record |
| `pitch_examples` | source-backed | M p04_25 | Table 4.13 gives C5 as OCT=1, FNS=0 and B3 as OCT=Fh, FNS=38Dh. C5 is admitted as step 2 (`pitch_step`); B3 faults under `pitch_admitted` (16-CONTEXT D-09), and its OCT=Fh pairing supports `oct_encoding`. | re-read 2026-11-24 UTC in Phase 16 research |
| `cue_onset_bound` | model-policy | project policy | Phase 17 game vectors are onset-relative. A cue window holds zeros, then the oracle's literal frames from its first nonzero frame, then zeros, and that frame must fall within 16 frames of the window start. The oracle has no SH-2 or VDP timing model. The observed onsets (4, 4, 0, 5 and 2 frames at steps 2, 7, 10, 13 and 15) are pinned in the fork manifest as core observations, not predictions (`original_audio_game_contract`). Change trigger: SH-2 timing, interrupt or wait-state work that moves an onset. | project record |
| `wav_header_rate` | model-policy | project policy | The Phase 17 consumer's WAV header rate 44100, labeled in an ICMT chunk and in audio-digest.json, is a playback convention for ordinary players, not hardware or tick timing. The stream cadence stays `cadence` (512 synthetic ticks per frame), and no 44.1 kHz output timing is claimed (`output_rate`). Change trigger: a host output-rate or resampling decision (Phase 18 host playback). | project record |
| `cue_retrigger_keyoff` | inference | 17-RESEARCH.md | Inferred from `kyonex_ended_ignored`: a loop-off cue slot that has ENDED with KYONB=1 ignores a further KYONEX, so the Phase 17 guest stores a key-off KYONEX before every key-on. In research, removing the key-off stores silenced the step-7 and step-15 collects. Change trigger: a change to `kyonex_ended_ignored`. | project record |

## Fault table (AUD-04)

Profile 5 checks every guest data access against these rows in order, and the first matching row decides the fault (16-CONTEXT D-02). The four `AUDIO_*` kinds are `vs_guest_fault_kind` values 13 to 16. `fault_address` is the accessed address on every row except row 8, where it names the offending slot register word (16-CONTEXT D-05). The pc and opcode are always the faulting instruction's. Row 1 is any width misalignment, not only an odd address, because the core checks alignment before the data path.

| Row | Condition (checked in this order) | Kind | fault_address |
|---|---|---|---|
| 1 | Access misaligned for its width (a word at an odd address, a long not a multiple of 4), any state | `VS_GUEST_FAULT_DATA_ALIGNMENT` | accessed address |
| 2 | Aligned access outside both windows (RAM 0x25A00000-0x25A7FFFF, registers 0x25B00000-0x25B00EE3) and outside every other admitted span | `VS_GUEST_FAULT_DATA_RANGE` | accessed address |
| 3 | Byte or aligned long access starting inside a window, any state | `VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH` | accessed address |
| 4 | Word at a slot hole (+18h, +1Ah, +1Ch or +1Eh of any slot) | `VS_GUEST_FAULT_AUDIO_UNADMITTED` | accessed address |
| 5 | Any other access before the post-reset 0x0200 write to +400, including a 0x020F first write, +400 reads and common words | `VS_GUEST_FAULT_AUDIO_UNINITIALIZED` | accessed address |
| 6 | After init, a word 0x25B00402 to 0x25B00EE2, read or write (`common_map_unsupported`) | `VS_GUEST_FAULT_AUDIO_UNSUPPORTED` | accessed address |
| 7 | After init, a +400 write other than 0x0200 or 0x020F | `VS_GUEST_FAULT_AUDIO_UNSUPPORTED` | accessed address |
| 8 | A KYONEX store when a slot it would start fails `slot_validation`: FM, LFO, noise, SBCTL, reverse or alternating loop, DSP input or effect send, EG other than the stub with SDIR=0, STWINH, TL bits 0-3 with SDIR=0, odd DIPAN steps, negative octave or nonzero FNS, reserved bits, odd 16-bit SA, or SA, LSA or LEA range | `VS_GUEST_FAULT_AUDIO_UNSUPPORTED` | the offending register word; the pc is the KYONEX store |
| 9 | Profile 5 only: a byte store of 0x06 (SNDON) or 0x07 (SNDOFF) to SMPC COMREG 0x2010001F (`sndon_fault`) | `VS_GUEST_FAULT_AUDIO_UNSUPPORTED` | 0x2010001F |

Admitted set: after init, aligned word reads and writes of sound RAM and of slot words +00 to +16 of any slot; +400 reads, which return 0; and +400 writes of 0x0200 or 0x020F. Before init only the 0x0200 write to +400 is admitted, after every reset and load. A word store uses the low 16 bits of the source register.

Postconditions of every row:

- The faulting instruction commits nothing.
- A refused KYONEX applies no key-on or key-off and leaves the stored +00 word unchanged.
- The fault is sticky: later advances consume zero ticks, so no later frame is produced.
- Frames already in the FIFO stay and can be drained.
- The faulting tick still completes its frame from pre-fault state, so frames equal floor(ticks / 512) up to and including that tick.

## Phase 16 slot engine policy

- SC4: TL bits 0-3 are explicit typed faults with SDIR=0, not weighted, and TL bits 4-7 are exact shifts (`tl_low_bits`, `gain_division`).
- AUD-06: OCT 0 to 7 with FNS 0 give integer steps 1 to 128; negative octaves and nonzero FNS are typed unsupported faults, measured against the Table 4.13 examples in `pitch_examples` (C5 admitted as step 2, B3 faulted).
- Counted zeros (16-CONTEXT D-12): profile-5 idle frames are counted zeros with `available=1`; profiles 1-4 report audio unavailable.
- Requirement wording: "bit weights" in AUD-07 and ROADMAP SC4 means TL bits 4-7 as exact shifts plus typed faults for bits 0-3, and AUD-06 is verified as step ratios and the admitted Table 4.13 examples, not as absolute frequencies in Hz. REQUIREMENTS.md is not edited; this reading is surfaced at phase verification.

## Claim limit

Only relative gain, period, loop position and silence are claimed. Absolute amplitude, timing (including 44.1 kHz output timing) and DAC output are not. Any claim outside those four appears only on a `source-backed` or `source-backed-figure` row, and a passing check establishes only what that check observes.

## Sources consulted

Source: Sega Saturn SCSP and SMPC manual HTML archive (a third-party mirror), Copyright SEGA 1997, cited and paraphrased; no passage, table or figure is reproduced.

The pages and figures in this first table were accessed 2026-11-23 during the discuss research. Rows labeled `carried from 2026-11-23 discuss notes` carry those notes; none of these pages was re-read during Phase 15 execution.

| Key | Base | Pages or figures | Accessed |
|---|---|---|---|
| M | https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/ (page + `.htm`) | p01_10, p01_20, p01_30, p02_10, p03_10, p04_10, p04_11, p04_12, p04_20 to p04_25, p04_27, p04_29, p04_fm1, p04_fm2 | 2026-11-23 |
| SMPC | https://www.infochunk.com/saturn/segahtml_en/hard/smpc/hon/ (page + `.htm`) | p01_10, p02_30 | 2026-11-23 |
| grp | https://www.infochunk.com/saturn/segahtml_en/hard/scsp/grp/ (id + `.gif`, opened as images) | i073_01 (Fig 4.45), i073_02, i074_01, i074_02, i042_01 (Fig 4.8), i047_01 (Fig 4.12) | 2026-11-23 |

Phase 16 research re-read the pages in this second table on 2026-11-24 UTC for rows labeled `re-read 2026-11-24 UTC in Phase 16 research` (16-RESEARCH.md section A). Each page was reached with HTTP 200 and read as raw HTML, and Fig 4.2 was viewed as an image; its labels are printed in Japanese and the translation is the project's. The GSD research seam rates web-fetched pages LOW confidence; this record keeps the HTML archive as `source-backed` (mirror, paraphrased). Plan 16-02 execution spot-checked M p01_20, p04_11, p04_12, p04_20, p04_21, p04_24, p04_25, p04_27 and p04_29 on the same UTC date to confirm each re-read row's page (Table 4.24 is on p04_27).

| Key | Base | Pages or figures | Accessed |
|---|---|---|---|
| M | https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/ (page + `.htm`) | p01_20, p04_11, p04_12, p04_20 to p04_27, p04_29 | 2026-11-24 UTC |
| grp | https://www.infochunk.com/saturn/segahtml_en/hard/scsp/grp/ (id + `.gif`, opened as an image) | i035_01 (Fig 4.2) | 2026-11-24 UTC |

The discuss research also checked the archive's figure index (zumokuzi.htm) and found no EG rate table, MVOL table or interpolation arithmetic figure in the HTML set. The block diagrams i048_01 and i048_02 were not read for bit widths.

The scanned ST-077-R2-052594 manual was not consulted: it was not obtainable, because one source site (a wiki) blocked automated fetch and no archived copy was found. Nothing here derives from it. Other emulators were not consulted.

## Unknowns

- Phase accumulator width and increment truncation.
- EG rate tables: time per rate step, key-rate scaling effect, EGHOLD hold time, and whether AR=1Fh takes a single sample.
- EG value to amplitude mapping (attenuation per EG step).
- First-order interpolation weights and rounding, including 8-bit sample handling.
- MVOL steps 1h to Eh.
- Mix-stack and DAC saturation, and the 16-bit or 18-bit output truncation.
- Register reset values (slot and common) and the VER read value.
- Slot-register and sound-RAM mirroring beyond the map (registers past 0x25B00EE3, sound RAM past 512 KB).
- Long-word access split order and atomicity, and the B-bus width of a long-word SH-2 access.
- The effect of a byte access that happens anyway.
- Sound RAM behavior while MEM4MB=0, and what fails after the SNDOFF 0.5 s no-access condition.
- Whether the printed ST-077 figures differ from the 1997 HTML, which is a later edition (inference from copyright dates); the scan was not consulted.
- Hardware behavior of a KYONEX on a loop-off slot that ended while its KYONB stayed 1 (`kyonex_ended_ignored`).
- The content of 0x25B00430 to 0x25B00EE2, which the pages read do not describe.
- Reserved-bit behavior on write and on read (`reserved_bits`).
- Whether hardware latches slot fields at key-on or reads them live (`kyonex_latch`).
- Hardware behavior when a step overshoots LEA, in a normal loop or at the end of loop-off playback (`loop_wrap`).

### Manual inconsistencies noted

- Table 4.3 (M p04_12) prints the VER bit range as 7:5, while its layout and Table 1.2 imply 7:4.
- The p01_20 text writes the common register address with a typo ("25B0040H"); Table 1.2 gives 25B00400/1.
- The EGHOLD labels in Fig 4.8 look swapped relative to the p04_22 text.
- The p04_24 text refers to a "Fig 4.50" for the TL bit-4 figure, whose caption is 4.44.

## Open items

- AUD-15 scanned-figure clause: scan not obtainable; clause not met literally; surfaced to owner at verification.

The HTML figures listed under Sources consulted were used where the HTML text omits a formula, and the scanned figures were not consulted.

## Phase 16 fault naming convention

Phase 16 appends four kinds after `VS_GUEST_FAULT_GRAPHICS_LIMIT` (12) without renumbering any existing value (16-CONTEXT D-01): `VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH` 13, `VS_GUEST_FAULT_AUDIO_UNADMITTED` 14, `VS_GUEST_FAULT_AUDIO_UNINITIALIZED` 15 and `VS_GUEST_FAULT_AUDIO_UNSUPPORTED` 16. Misaligned accesses reuse `VS_GUEST_FAULT_DATA_ALIGNMENT` and accesses outside the windows keep `VS_GUEST_FAULT_DATA_RANGE`. Phase 15 added none and Phase 16 adds only the values it uses (D-26); per-feature kinds would be a pure enum append if a consumer needs them.

## Adversarial dispositions

1. Profile 5 advertises available audio while Phase 15 emits only idle frames. Accepted because Phase 16 follows in the same milestone; `VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK`, the idle-zero assertions and this record say so.
2. 512 invites reading as a hardware derivation and locks vectors to a timing model. Mitigated by one named constant, its policy label, the coincidence statement above and a cadence-parameterized oracle.
3. A fault before the 0x0200 write may reject software that assumes defaults. Unobservable without hardware; kept as labeled policy (`meminit_gate`).
4. The oracle is authored by the same project, so its independence is limited to sharing no code with the core. Stated limit; vectors derive from recorded source facts and policy, not core output.
5. The all-or-nothing drain forces hosts to drain every advance. Acceptable for a bounded single-threaded core; the Phase 18 host owns pacing.

### Phase 16

- A1 Latching slot fields at KYONEX diverges from probable live register reads. Accepted as labeled model policy (`kyonex_latch`) with its change trigger.
- A2 Validating at KYONEX makes the fault pc the KYONEX store. Mitigated: fault_address names the offending word (`slot_validation`) and per-check mutation controls guard attribution.
- A3 Four coarse kinds overload fault_address. Accepted: the fault table states what each row's address means; per-feature kinds remain an enum append.
- A4 The oracle and core share the MSB-first bit-position inference (common mode). The 2026-11-24 UTC re-read found every inferred position consistent with the Table 4.2 layout (`slot_bit_positions` stays inference); truncating division and mutation controls cover the arithmetic; the claim limit is unchanged.
- A5 Busy while any slot plays means a looping slot never reports WAITING_FOR_INTERRUPT. Accepted and documented; hosts bound every advance by its tick budget.

## Executable preservation map

Rows name actual headless CTest owners and their TAP cases or runner checks. No installed or native test is part of this map. All four `audio_*_contract` CTests are in the `scripts/check.py` REQUIRED set from Phase 16, and the Phase 17 tests `original_audio_game_contract` and `audio_oracle_self_check` are in it from Phase 17.

| Preserved or new observation | Exact executable owner |
|---|---|
| IDs 1-4: metadata, all-zero audio capability, audio getter and drain refusals with caller storage unchanged | `audio_profile_contract`: `check_preserved_profiles`; `profile_contract`; `output_capabilities` |
| Profile-4 graphics fields; profile-5 graphics inheritance (same results, work, memory and copied frame) | `graphics_profile_contract`; `audio_profile_contract`: `check_profile4_inheritance`; `graphics_work_overflow` (profile-5 overflow preflight) |
| Textual-include internals with `src/scsp.c` beside `src/core.c` | `smpc_contract`; `graphics_work_overflow`; `execution_overflow` |
| Profile-5 identity, capability 512/1, profile info and mask `0x3ffe`; first idle stream | `audio_profile_contract`: `check_profile5_identity`, `check_tracer_stream` |
| Drain refusal order and atomicity | `audio_profile_contract`: `check_drain_refusals` |
| floor(ticks/512) idle frames across partitions; fault, SLEEP and no-image stops | `audio_profile_contract`: `check_partitions`, `check_stop_paths`; `--wrong-cadence` and `--wrong-total` controls |
| Advance `VS_NOT_READY` preflight before mutation | `audio_profile_contract`: `check_preflight` |
| Reset and load clear the carry and FIFO | `audio_profile_contract`: `check_lifecycle` |
| Oracle cadence cross-check, fixture provenance and this record | `audio_profile_contract` runner (`tests/audio_profile_contract_runner.py`): partition counts against the oracle, both negative controls, a static lint of both oracle sources (stdlib imports and module attributes; no dynamic code, reflection, builtin `open()` or core/build path literals; `Path.open` only as `'rb'`; argv parsing and file writes only inside `main()`; no cwd path or path navigation above the oracle's directory; it follows no values, so a run-time-assembled or caller-relative path can evade it; not a sandbox), vectors and table regeneration, admission identity and this record's structure, each with exact-predicate rejection controls |
| AUD-04, AUD-05: fault table rows 1-7 and 9 (kind, pc, opcode, address, stickiness, frame count), write-only read-back (+400 and KYONEX read 0), profile-5 host reads of both windows, SNDON/SNDOFF, reset and load clearing (stale state), the KYONEX memory-safety refusal; engine arithmetic: truncating gains, pan and DISDL, pitch steps, 8-bit loop-off, the single clamp, key-on and key-off frames, busy while PLAYING | `audio_access_contract`: `fault_ordinals`, `tracer_keyon`, `fault_table`, `read_back`, `host_read`, `sndon`, `stale_state`, `kyonex_refusal`, `gain_truncation`, `pan_disdl`, `pitch_steps`, `pcm8_loop_off`, `mix_clamp`, `keyoff_frame`, `keyon_semantics`, `busy_waiting` |
| AUD-08 and fault-table row 8: the KYONEX validator matrix and attribution, the state machine and latch, the feature matrix through guest programs, common words and the full common sweep, SNDON on profiles 3-5, no partial frame at ticks 1600 and 2048, skip-mask mutation controls for all 21 checks and paired programs one field apart | `audio_fault_contract`: `validator_matrix`, `attribution`, `state_machine`, `latch`, `skip_mask`, `feature_matrix`, `common_words`, `common_sweep`, `sndon_matrix`, `no_partial_frame_inside`, `no_partial_frame_boundary`, `mutation_controls`, `paired_programs` |
| AUD-05, AUD-07: the assembled diagnostic (262 frames, 2 counted zeros then the keyed mix) equal to the oracle vector under regular, irregular and tiny schedules, plus the sensitivity control (KYONEX literal 0x1820 patched to 0x0820 is rejected) and player-output controls | `audio_profile_contract` runner with `audio_slot_player --image`: `diagnostic_vector` |
| AUD-05, AUD-06, AUD-07: 36 oracle-authored script cases (key-on and key-off frames, loops, 8- and 16-bit PCM, OCT 0-3 and the B3 fault, TL bits 4-7, DISDL, DIPAN, MVOL endpoints, clips, latch, ended slot, truncation) with periods and gain ratios re-measured from the stream, and their rejection controls | `audio_slot_contract` (`tests/audio_slot_contract_runner.py`, `tests/fixtures/audio-slot-cases/`, `audio_slot_player --script`) |
| Requirement reading: AUD-07 "bit weights" is met as TL bits 4-7 exact shifts plus typed faults for bits 0-3 (`tl_low_bits`), and AUD-06 is verified as step ratios and the admitted Table 4.13 examples (`pitch_examples`), not absolute frequency in Hz | `audio_slot_contract`: `tl_bit4` to `tl_bit7`, `pitch_oct0` to `pitch_oct3`, `pitch_oct1_c5`, `pitch_b3_fault`; `audio_fault_contract`: `validator_matrix` (TL_LOW rows) |
| AUD-09, AUD-10, AUD-11 (Phase 17): the audible four-cell fork's admission, hunk pins and 44 named admission controls; onset-relative literal cue vectors in 16 windows with pinned onsets (`cue_onset_bound`) and 17 checkpoints; regular and irregular partition equality; v1.2 preservation on profiles 4 and 5; audio.wav with its labeled header rate (`wav_header_rate`) and audio-digest.json recomputed from disk bytes; the four controls `audio_vector_mismatch`, `wav_truncated`, `fifo_full` and `silent_guest`; reset and reload lifecycle cases; diagnostic absence; the patched-table run; the host-scripted register replay; the scripted preempt; and the src lint | `original_audio_game_contract` (`tests/original_audio_game_runner.py`, `tests/original_audio_game_consumer.c`, `tests/fixtures/audio-four-cell-game/`); contract and limits in [original-audio-game.md](original-audio-game.md) |
| AUD-09 (Phase 17): both oracle self-checks (the game oracle's hand-worked literals and the slot oracle's), the class of every record row the slot cases and the game oracle cite, and the game render of each cue equal to the slot oracle's simulation of the same register writes (closes Phase 16 IN-04) | `audio_oracle_self_check` (`tests/audio_oracle_self_check.py`) |
| AUD-10 (Phase 17 gap closure): reset and load clear slot-internal state (an ENDED and a PLAYING slot), the init gate, MVOL, FIFO count, carry and produced counter, with skip-clear controls | `audio_fault_contract`: `slot_state_cleared` |

Passing observations resolve these software predicates only. They establish no audible output, hardware timing or accuracy.
