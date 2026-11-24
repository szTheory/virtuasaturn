# Phase 16 DISCUSS: SCSP PCM slot engine design (pre-planning)

Labels: [S] source fact (already in docs/audio-profile.md), [O] observed in repo code/tests, [I] inference/recommendation, [U] unknown.
Rev = reversible / costly (pinned in tests, public enum, docs) / one-way. Settled and NOT re-opened here: all 51 audio-profile.md rows
(width/odd/long faults, 0x0200 gate, EG stub, pitch subset, MVOL endpoints, TL bit4 halving, loop_end exclusive, pcm8 x*256, keyon_frame, 512 cadence).
Principle used throughout: narrow the admitted set now (widening later is reversible; narrowing after Phase 17 cues exist is costly).

## 0. Code facts that drive the design
- [O] The SH-2 data path: step_cpu aligns first (`address & (width-1)` -> VS_GUEST_FAULT_DATA_ALIGNMENT), then write_guest_data / data_pointer; failure -> `range_fault`, which already
  upgrades DATA_RANGE to `instance->graphics_access_fault` when set (core.c:1129, 1570). That is the precedent for a typed data-path fault: reuse it (rename to `data_access_fault`).
- [O] data_pointer returns `const uint8_t*`, so register reads (write-only masks, init gate) cannot go through it; add a value-returning `vs_scsp_read16` hook before data_pointer.
- [O] vs_scsp_reset is called unconditionally from clear_execution_state (profiles 1-4 too); a 512 KiB memset per load/reset on profiles 1-4 is pure waste (instance is calloc'd).
- [O] SMPC COMREG store (0x2010001f) admits only 0x10 (INTBACK); SNDON/SNDOFF (0x06/0x07) today fall to the generic DATA_RANGE fault, not an audio-typed one.
- [O] vs_scsp_busy has one reader: terminal_waiting (graphics profiles, incl. profile 4). Frame production is only at carry==512 inside vs_scsp_tick, so 32-slot render costs 32 ops per 512 ticks.
- [O] Diagnostic vectors: key-on store is tick 1224 -> f0=2; slot_case has 2 idle + 260 sounding = 262 frames > FIFO 256, so the vector test must drain mid-run (8 frames/advance cap and NOT_READY make this natural).

## 1. Decision table
D1 Fault kinds (append after GRAPHICS_LIMIT, ordinals literal-pinned like existing ones). Default: four kinds, AUDIO_ACCESS_WIDTH, AUDIO_UNADMITTED, AUDIO_UNINITIALIZED,
   AUDIO_UNSUPPORTED. Odd word/long reuse existing DATA_ALIGNMENT (it fires before the data path; a new kind would be dead code). Out-of-window stays DATA_RANGE.
   Alt: one kind per feature (~12 values); alt: single AUDIO_FAULT. Rev: costly (public enum; appends are cheap, values are pinned).
D2 Literal fault table, precedence (static properties first, then state, then value). Rev: costly (it is the AUD-04 contract).
   1 odd address (any width>1): DATA_ALIGNMENT | 2 outside both windows: DATA_RANGE | 3 byte or aligned long inside a window: AUDIO_ACCESS_WIDTH |
   4 word in register window at an address not admitted (slot +0x12..0x1F holes, past 0xEE3 is DATA_RANGE): AUDIO_UNADMITTED |
   5 any admitted-address access before the 0x0200 write to +400 (including a 0x020F first write): AUDIO_UNINITIALIZED |
   6 common/DSP/timer/DMA/interrupt words 0x25B00402..EE3 (any value, any direction): AUDIO_UNSUPPORTED | 7 +400 write other than 0x0200/0x020F (MVOL 1h..Eh, DAC18B=1, MEM4MB=0, VER or reserved bits): AUDIO_UNSUPPORTED.
   fault_address = accessed address, address_valid=1, opcode_valid=1, pc = the store/load. Faulting instruction commits nothing; fault is sticky (existing mechanism).
D3 When slot-feature faults fire. Default [I]: slot-level features (SSCTL/SBCTL, LPCTL 2/3, FM +0E, LFO +12, EG non-stub with SDIR=0, OCT<0/FNS!=0, TL bits 0-3 with SDIR=0, DIPAN odd steps,
   DISDL/pan combos, SA/LSA/LEA range, SA parity, LSA>=LEA) are stored raw and validated at KYONEX for every slot it would start, all slots validated BEFORE any is applied (all-or-nothing);
   global features (D2 rows 6-7, SNDON) fault at the store. Alt A: validate every word at its store (attributes the register, but init-order-sensitive: EG vs SDIR is cross-word, and an idle slot is not "active").
   Alt B: validate at the rendering tick (REJECT: a fault there publishes or drops a frame). Rev: costly.
D4 "No partial frame" mechanism [I]: because D3 admits only fully-validated slot configs at KYONEX and slot config is latched (D6), the frame renderer is total (no fault path). A refused KYONEX
   leaves slot state untouched; frames already in the FIFO stay (they reflect admitted config); ticks after the sticky fault consume zero, so no later frame exists. Test: FIFO count/first_frame_id/produced
   unchanged across the refused store boundary and frames == floor(ticks/512) up to the faulting tick (a faulting tick still ticks, per api-contract).
D5 Fault attribution for D3 [I]: AUDIO_UNSUPPORTED at KYONEX sets fault_address to the OFFENDING register word (e.g. 0x25B0002E), pc to the KYONEX store; documented in the table. Alt: fault_address=KYONEX
   address (loses the feature, mutation controls become blind to wrong-check-fires). Rev: costly.
D6 Slot parameters are latched at KYONEX; later writes to a playing slot's registers change only the register file until the next KYONEX [I, model policy; hardware live-read behavior unknown]. Alt: live decode per frame
   (re-validation at render => reintroduces D4 hole). Rev: costly once Phase 17 cues exist.
D7 KYONEX semantics [I, model policy]: a write with bit 12 set to any slot's +00 stores the word (bit 12 not stored; reads 0), then for all 32 slots: KYONB=1 and slot not PLAYING -> start at index 0;
   KYONB=1 already PLAYING -> continue (no retrigger); KYONB=0 -> IDLE. ENDED (loop-off finished, KYONB still 1) + KYONEX -> restarts. Key-off at store tick T silences frames >= (T-1)//512 (symmetric with keyon_frame;
   this is the only reading consistent with eg_stub "silence from the frame after key-off"). Alt: always-retrigger (breaks overlapping cues). Rev: costly.
D8 Register file and read-back [I]: `uint16_t slot_reg[32][16]` raw words (1 KiB, includes +0E/+12 so they can be validated), plus common {init, mvol}. Reads return stored word AND readable-mask; KYONEX bit 12 and
   +400 write-only fields (MEM4MB, DAC18B, MVOL) read 0; VER bits read 0 labeled model policy. Other slot bits read back as written pending the p04_20 R/W column [U-1]. Reset values 0 (unobservable: gate forces a write first).
D9 Sound RAM host readability [I]: vs_instance_read_memory exposes sound RAM 0x25A00000..0x25A7FFFF and the register window in the GUEST read view (write-only = 0), profile 5 only, no init gate, any alignment (host path is not a guest access).
   Needed for the stale-state control and RAM-copy asserts. Alt: RAM only. Rev: reversible (read-only widening).
D10 Slot state machine [I]: IDLE / PLAYING / ENDED, per slot {uint32 pos (samples), step, latched sa, lsa, lea, lpctl, pcm8, gain_l_shift, gain_r_shift, mute_l, mute_r}. Per frame: out=sample(pos); then pos+=step. Normal loop:
   if pos>=lea then pos = lsa + (pos-lsa) % (lea-lsa) (exact modular wrap, so step overshoot is defined, not faulted). Loop off: pos>=lea -> ENDED (contributes 0). Matches oracle slot_sample. pcm8: (int8)byte*256.
D11 Gain arithmetic [I]: per channel ONE combined truncating-toward-zero division, out = x / 2^(tl_shift + disdl_shift + pan_shift), applied once so stage order cannot change vectors. TL admitted bits 4-7 only
   (shifts 1,2,4,8; bits 0-3 nonzero with SDIR=0 => AUDIO_UNSUPPORTED; SDIR=1 ignores TL and EG). DISDL 7..1 = shift 0..6, 0 = mute. DIPAN even steps 2m = shift m on the attenuated side, 0Fh = mute that side, odd steps
   UNSUPPORTED. MVOL 0 = mute, Fh = unity. C `/` truncates toward zero; C `>>` on negatives does NOT, so forbid `>>` for attenuation. Alt: Q16 gains for TL bits 0-3 and odd pan (extra [I] policy + ratio tests; widen later).
   Rev: costly (vectors) but widening is reversible. ROADMAP SC4 "bit weights" is met by bits 4-7 plus explicit faults for 0-3; state that in the plan so verification does not read it as all eight.
D12 Exact-half / oracle parity [I]: oracle.py uses Python `//` (floors); add a `trunc_div` (sign-aware, no floats) and use it for every attenuation, with a negative-odd control, else core and oracle diverge on odd negatives. Rev: reversible.
D13 Saturation [I]: sum 32 slot outputs per channel in int32 (max 2^20, cannot overflow), apply MVOL mute, clamp ONCE to [-32768, 32767]. Per-slot clamp is a no-op (slot out is 16-bit); per-add clamp is order-dependent. Replaces
   mix_saturation (unsupported-fault -> model-policy). Clip vectors: +0x7000+0x7000 -> 32767, -0x7000-0x7000 -> -32768, 32 x 0x0800 -> 0x10000 clamps. Rev: costly.
D14 Counted-zero vs unavailable [I]: no new API field. Profile 5 idle frames are counted (frames, first_frame_id, produced advance; capability available=1) while profiles 1-4 report available=0 and drain returns UNSUPPORTED.
   Change the public mask: clear VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK so mask 0x3fff -> 0x3ffe (every other bit stays; ALTERNATE_LOOP stays). Alt: add active-slot count to vs_audio_read_info (cheap, but unrequested; Phase 17 can add). Rev: costly (mask pinned).
D15 WR-05 [O/I]: change trigger (second tick caller or partial drain) is NOT hit; keep the full-FIFO refusal and add a comment naming that preflight is the only guard. IN-03: busy := any slot PLAYING (loop slots keep ticks flowing even if the
   CPU is in SLEEP, so SLEEP no longer stops audio while a cue loops), gated `is_audio_profile && vs_scsp_busy` in terminal_waiting. Document that a looping slot means WAITING_FOR_INTERRUPT is never reported. Rev: costly (stop-reason contract).
D16 Engine state location [I]: all in `vs_scsp` inside vs_instance (sound_ram[512 KiB], regs, slots, FIFO, counters); clear via vs_scsp_reset only when is_audio_profile (D17). One calloc, matches vdp1_vram precedent; a separate
   allocation adds an OOM path for no gain. Rev: reversible.
D17 Reset/load cost [I]: gate the memset in clear_execution_state on is_audio_profile (profiles 1-4 never write it). Stale-state control: write nonzero RAM, regs, mvol, init flag, key a slot, reset/load, host-read RAM+regs == 0, guest read faults UNINITIALIZED, FIFO empty, first_frame_id 0.
D18 SNDON [I]: on profile 5 only, COMREG store of 0x06/0x07 -> AUDIO_UNSUPPORTED (address 0x2010001f). Alt: leave generic DATA_RANGE (already a typed refusal, but not audio-attributed). Rev: costly.
D19 Mutation controls [I]: `vs_scsp.test_skip_mask` (internal, zero in production, set only by a textual-include test) disables one named check at a time; the control runs the violating program and requires NO fault and a different frame/state, then runs the
   unmasked program and requires the exact fault. Plus paired admitted/unadmitted programs one field apart. Alt: per-mask compile units (N extra builds). Rev: reversible, but a dead production field invites a "necessity" review finding (cf. WR-05); comment it.
D20 Test authoring [I]: guest programs for fault matrix and non-diagnostic vectors are hand-encoded opcode streams in C (precedent: smpc_contract.c opcodes[]/code[]), using only decode forms core already admits (0x2000/1/2 stores, 0x6000/1/2 loads, 0x9/0xD pc-relative), not new
   assembled fixtures. The success-path vector stays the existing assembled audio-diagnostic. Rev: reversible.
D21 Budget [I]: render cost is negligible; the cost risk is test ticks. Diagnostic vector = 262 frames = ~134k ticks (~33 advances) plus other vectors; target <= +3 s total headless, each new CTest TIMEOUT <= 10 s, no raise of any bound. Sanitizer
   wall time is dominated by step_cpu, not the engine; measure and record in the SUMMARY (AUD-14 consumes it).

## 2. Plan decomposition (4 plans, 4 waves; wave 4 is the only owner of check.py/REQUIRED edits to avoid parallel conflicts)
16-01 (W1) Access path: core.h fault appends + pinned ordinals; vs_scsp state (RAM, regs, init gate); vs_scsp_read16/write16 returning typed result; core.c hooks in write_guest_data, step_cpu read path, read_memory, SNDON, graphics_access_fault rename,
   reset gating; stale-state control. Files: include/virtuasaturn/core.h, src/scsp.c/.h, src/core.c, tests/audio_access_contract.c (new CTest), CMakeLists.txt, docs/audio-profile.md (literal fault table).
16-02 (W2) Slot engine: latch/KYONEX/loop/pcm8/pitch/gain/mix/saturation/busy, mask 0x3ffe; the diagnostic vector turned on (slot case status -> active_phase_16, oracle trunc_div, expected-vectors regenerated, runner and audio_profile_contract.c updated, the
   existing partitions test updated for non-idle diag, its --wrong-* controls extended). Files: src/scsp.c/.h, src/core.c (terminal_waiting), tests/audio_profile_contract.c + runner, oracle.py, expected-vectors.json, docs (rows mix_saturation, loop_end, keyon_frame -> confirmed).
16-03 (W3) KYONEX-time validation matrix + AUD-08: every feature fault with offending-register address, no-partial-frame assertions, test_skip_mask mutation controls, paired controls. Files: src/scsp.c, tests/audio_fault_contract.c (new CTest).
16-04 (W4) Remaining vectors via oracle (key-off timing, loop-off tail, 8-bit, pitch steps 1/2/4/128, TL bits 4-7 ratio, DISDL/DIPAN/MVOL, clip, 32-slot sum, overlapping cue, retrigger) as a generic oracle-authored script player
   (runner emits text script lines, C player runs them and prints frames, Python compares with oracle) so the C test needs no per-case code; wiring check.py REQUIRED + source identities, api-contract.md/audio-profile.md/qualification deltas, timing record.
Constraints for every plan: put new statics only in scsp.c with the scsp_ prefix (three tests textually include core.c + scsp.c; a NEW .c file would need adding to smpc_contract, graphics_work_overflow, execution_overflow); no change to build_sh2_tracer.py
(63088 of 65536 bytes) or sh2_audio_admission.py unless D20 is overridden, in which case a new fixture needs its own module like sh2_audio_admission.py; each new CTest name is added to check.py REQUIRED (exact-set length check) in 16-04 only.

## 3. Adversarial pass (5 strongest arguments against the recommended design)
A1 Latch-at-KYONEX plus KYONEX-time validation diverges from probable hardware (live register reads) and lets a guest write garbage that "works" until the next key-on. Disposition: accepted as labeled model policy (D6); unobservable here, Phase 17 keys per cue; change trigger = any guest cue that edits a playing slot.
A2 Validating slot features at KYONEX, not at the offending write, makes the fault PC the KYONEX store, so debugging is harder and the fault could be attributed to the wrong check. Disposition: mitigated by D5 (fault_address names the register) and D19 (per-check masks); remaining cost accepted.
A3 Four coarse kinds plus address-as-detail overload fault_address ("accessed address" vs "offending register"). Disposition: accepted; the literal table states which each row means; per-feature kinds remain a pure enum append if a consumer needs them.
A4 Oracle and core derive field bit positions from the same [I] MSB-first inference (and the same truncation rule), so a shared mistake passes everywhere (common-mode). Disposition: cannot be eliminated without the source; unknown U-2 asks the researcher to confirm positions; D12 trunc_div and the mutation controls cover the arithmetic half; claim limit unchanged.
A5 Gating `busy` on PLAYING means a looped slot makes the machine never report WAITING_FOR_INTERRUPT and can keep a host advancing forever. Disposition: accepted and documented; hosts already bound every advance by tick budget; Phase 17 cues are loop-off or key-off by guest code; trade-off vs audio dying under SLEEP is the stronger risk.
(Also weighed: narrowing TL to bits 4-7 may read as under-delivering SC4; disposition: stated explicitly with faults + ratio vectors for the admitted bits, widening is a later reversible Q16 table.)

## 4. Unknowns needing a fresh source fact (researcher, not discuss)
U-1 Which slot-register bits are write-only vs readable: M p04_20 (R/W notation) with the per-register tables p04_21..p04_27, and Table 4.3 on p04_12 for the VER read value. Until read, D8 reads back as written except KYONEX/+400 fields (labeled model policy).
U-2 Slot field bit positions (inferred MSB-first today, [I] slot_bit_positions): confirm against the layout tables on p04_21..p04_27 (esp. +00 KYONEX/KYONB/SSCTL/SBCTL/LPCTL/PCM8B/SA[19:16], +08, +0A, +0C, +10, +16) and the slot "18 bytes used" vs the diagnostic's writes reaching +0x16 (p04_11 offset map and its +0E/+12 FM/LFO word contents).
U-3 What KYONEX does to a slot that is already keyed on (retrigger or continue): M p04_21 KYONEX/KYONB text. If silent, D7 stays labeled model policy.
U-4 Common-register map beyond +400 (timer, interrupt, DMA, SNDON-related words) to refine D2 row 6 into specific unsupported features: M p04_11/p04_12 register offset table. Not blocking: row 6 faults all of them.
