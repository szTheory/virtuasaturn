# Phase 16: SCSP PCM slot engine - Research

**Researched:** 2026-11-24 | **Domain:** deterministic SCSP PCM slot engine in a C17 core with a Python reference oracle | **Confidence:** HIGH repo facts and register layout; MEDIUM source claims (third-party archive mirror, paraphrased, re-read 2026-11-24); engine policy stays [I]/[U]
Tags: [S] source fact, [I] inference, [U] unknown (project convention); provenance `[VERIFIED: path:lines "quote"]` (file Read this session), `[CITED: page]`, `[ASSUMED]`. M = https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/ (Copyright SEGA 1997; cited and paraphrased, nothing reproduced).

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions
### Access path and faults
- Append four guest fault kinds after GRAPHICS_LIMIT with literal-pinned ordinals: AUDIO_ACCESS_WIDTH, AUDIO_UNADMITTED, AUDIO_UNINITIALIZED, AUDIO_UNSUPPORTED; odd addresses reuse DATA_ALIGNMENT and out-of-window stays DATA_RANGE — **Reversibility:** costly — public enum ordinals pinned in tests; appends stay cheap.
- Literal fault precedence table (AUD-04 contract): odd address, outside windows, byte or aligned long inside a window, unadmitted word, any admitted access before the 0x0200 write to +400 (including a 0x020F first write), common/DSP/timer/DMA/interrupt words, +400 values other than 0x0200/0x020F; fault_address is the accessed address, the faulting instruction commits nothing, the fault is sticky — **Reversibility:** costly — documented fault table and Phase 17 guest code depend on it.
- Reuse the existing data-path fault mechanism (rename graphics_access_fault to a neutral data_access_fault) and add a value-returning vs_scsp_read16 hook ahead of data_pointer for register reads — **Reversibility:** reversible — internal.
- On profile 5, SMPC COMREG stores of 0x06/0x07 (SNDON/SNDOFF) fault AUDIO_UNSUPPORTED at the COMREG address — **Reversibility:** costly — stop-reason contract.

### Slot semantics (model policy where hardware is unknown)
- Global features fault at the store; slot features are stored raw and all slots a KYONEX would start are validated before any is applied (all-or-nothing); the renderer has no fault path, which is how no partial frame is guaranteed; AUDIO_UNSUPPORTED at KYONEX names the offending register word in fault_address and the KYONEX store as pc — **Reversibility:** costly — fault attribution contract and mutation controls.
- Slot parameters are latched at KYONEX; later writes to a playing slot change only the register file until the next KYONEX (labeled model policy; change trigger: any guest cue that edits a playing slot) — **Reversibility:** costly once Phase 17 cues exist.
- KYONEX starts slots with KYONB=1 that are not PLAYING at index 0, leaves PLAYING slots running, and sets KYONB=0 slots idle; ENDED plus KYONEX restarts; key-off at store tick T silences frames from (T-1)//512 (labeled model policy, to be confirmed against the source if U-3 yields a statement) — **Reversibility:** costly — vectors.
- Slot state machine IDLE/PLAYING/ENDED with sample position, step and latched fields; normal loop wraps by exact modular arithmetic so step overshoot is defined; loop-off ends at LEA exclusive; 8-bit samples expand as (int8)byte*256 — **Reversibility:** costly — vectors.
- Admit only OCT>=0 with FNS=0 (integer steps 1,2,4,...); everything else is typed unsupported — **Reversibility:** costly — constrains cues.

### Gain, mix and API
- Gain per channel is one combined truncating-toward-zero integer division by 2^(tl+disdl+pan shifts); TL admitted bits 4-7 only (bits 0-3 fault unless SDIR=1), DISDL 0-7, DIPAN even steps and 0Fh mute (odd steps fault), MVOL 0 or Fh only; right-shift is forbidden for attenuation of negatives; oracle.py gains a sign-aware trunc_div with a negative-odd control. The plan and the AUD-07 record must state that TL bits 0-3 are explicit faults, not weighted — **Reversibility:** costly — vectors; widening to a Q16 table is a later reversible change.
- Mix sums 32 slots per channel in int32, applies the MVOL endpoint, and clamps once to [-32768, 32767]; the mix_saturation record row moves from unsupported-fault to model policy with clip vectors — **Reversibility:** costly — vectors.
- Counted-zero versus unavailable is distinguished by the existing contract (profile 5 idle frames are counted with available=1; profiles 1-4 report unavailable); the only API change is clearing VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK so the pinned mask goes 0x3fff to 0x3ffe — **Reversibility:** costly — mask is pinned.
- vs_scsp_busy becomes "any slot PLAYING", gated by is_audio_profile in terminal_waiting; a looping slot means WAITING_FOR_INTERRUPT is never reported (documented trade-off; hosts bound every advance by tick budget). The full-FIFO push refusal (review WR-05) stays with a comment that the advance preflight is its only guard — **Reversibility:** costly — stop-reason contract.

### Decided autonomously
- [State] Q: "Where engine state lives" → Selected: "inline in vs_scsp inside vs_instance (sound RAM, raw register file, slot state, FIFO), cleared by vs_scsp_reset only when is_audio_profile" — internal layout, one-line moves
- [Host] Q: "Host readability of sound RAM and registers" → Selected: "vs_instance_read_memory exposes sound RAM and the guest-view register file on profile 5 only, any alignment, no init gate" — read-only widening, easy to narrow
- [Registers] Q: "Register read-back" → Selected: "raw word storage; KYONEX bit 12 and +400 write-only fields read 0; other bits read back as written pending U-1" — refined by the source read in research
- [Tests] Q: "Mutation control mechanism" → Selected: "internal test_skip_mask set only by textual-include tests plus paired admitted/unadmitted programs one field apart, with a comment on the field" — test-only field, removable
- [Tests] Q: "Guest program authoring" → Selected: "hand-encoded opcode streams in C for fault matrices and non-diagnostic vectors; success path stays the assembled audio-diagnostic; build_sh2_tracer.py (63088 of 65536 bytes) untouched" — test code
- [Layout] Q: "New translation unit?" → Selected: "no; new statics only in scsp.c with the scsp_ prefix so the three textual-include tests still build" — build wiring
- [Budget] Q: "Test cost" → Selected: "target +3 s headless, each new CTest TIMEOUT at most 10 s, no bound raised; check.py REQUIRED edits only in the last plan" — plan sequencing
- [Verification] Q: "Fresh primary-source read" → Selected: "phase research re-reads the HTML pages for U-1..U-4 (write-only/readable bits, slot bit positions and the 18-byte slot size versus the diagnostic's +0x16 writes, KYONEX on a keyed slot, common register map) and records the access date in docs/audio-profile.md; any contradiction changes the record before vectors are turned on" — research task

### Claude's Discretion
- Exact enum, helper and test names; register-file layout details; the script-player format for oracle-authored vectors.

### Deferred Ideas (OUT OF SCOPE)
- Q16 gain table for TL bits 0-3 and odd pan steps; fractional pitch; live register decode for playing slots; per-feature fault kinds (pure enum append); active-slot count in the read info (Phase 17 may add).
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| AUD-04 | Word accesses reach 512 KiB RAM and admitted registers; typed faults per literal table; write-only reads 0; reset/reload clears RAM, registers, FIFO | B1 inventory, B2 fault order, A (U-1, size), stale-state control in Validation |
| AUD-05 | Key on/off, SA, loop start/end, 8/16-bit PCM, loop-off/normal loop per hand-written index sequences | B3 engine arithmetic, B4 turn-on, B5 script cases |
| AUD-06 | Integer steps for OCT>=0, fractional or negative octave faults; period vs manual examples | A (Table 4.13 rows), B3 pitch, B5 |
| AUD-07 | TL weights, MVOL endpoints, saturating 32-slot mix, counted-zero idle frames | A (TL ratios), B3 gain/mix, mask 0x3ffe |
| AUD-08 | Active unsupported features fault typed, no partial frame, mutation controls | B3 validator, B6 plans, Validation |
</phase_requirements>

## Summary

The bounded primary-source recheck (all pages reachable, 2026-11-24) found **one hard contradiction**: the record row `slot_register_stride` says "18 bytes used per slot", but Table 4.1 gives each slot 0x18 (24) bytes (offsets +00h..+17h, 12 words through +16h). It must be corrected before vectors are turned on; no oracle bit position or vector value changes. U-2 bit positions all match `oracle.py`; U-1 and U-3 are answered from text and Fig 4.2; U-4 lists the common words. One tension, not a contradiction: Fig 4.2 supports "PLAYING slot is not retriggered", but is silent on a loop-off slot that has ended (locked D7 restarts it).

Engine work is small: one inline `vs_scsp` state, a total renderer (32 slots x O(1) per 512 ticks), a table-driven KYONEX validator, three access hooks in `core.c`, and an unavoidable `src/headless.c` edit (exhaustive fault-name switch breaks the `-Werror` build once enum values are appended). Most of the cost is test and oracle ripple: runner pins (`EXECUTION_STATUS`, `PINNED_CLASSES`, provenance label, keyon phrase), manifest/admission `executed` string, 64 KiB bounds on vectors/oracle/record, and a 64 KiB per-pipe output cap that forces one player process per case.

**Primary recommendation:** Land the record corrections and access path first (16-01), build the complete validator and renderer with the diagnostic vector in 16-02, test faults and mutation controls in 16-03, and only then add the oracle-authored script cases and `check.py` wiring (16-04).

## A. Primary-source recheck (access date 2026-11-24)

Reached with HTTP 200 and read as raw HTML: M p04_11, p04_12, p04_20..p04_27, p04_29, p01_20, plus figure `../grp/i035_01.gif` (Fig 4.2) viewed as an image. The directory index was not used. The GSD confidence seam rates web-fetched pages LOW; the project record keeps the HTML archive as `source-backed`, so keep that convention but say "mirror, paraphrased".

| Unknown | Finding | Label | Effect |
|---|---|---|---|
| U-1 read/write | Write-only: KYONEX (p04_21), MVOL and DAC18B (p04_27), MEM4MB (p04_29). Every other documented slot field is headed read/write. p04_20: reading a write-only bit gives 0, read-only bits must be written 0; reserved bits and access width are not addressed. VER has no read value or access class on p04_12. | [S]; VER and reserved bits [U] | D8 raw read-back is source-supported; KYONEX bit reads 0; +400 reads 0 (VER=0 model policy) |
| U-2 bit positions | Column counts of Table 4.2 (MSB first): +00 KX 12, KB 11, SBCTL 10:9, SSCTL 8:7, LPCTL 6:5, 8B 4, SA[19:16] 3:0; +08 D2R 15:11, D1R 10:6, HO 5, AR 4:0; +0A LS 14, KRS 13:10, DL 9:5, RR 4:0; +0C SI 9, SD 8, TL 7:0; +0E MDL 15:12, MDXSL 11:6, MDYSL 5:0; +10 OCT 14:11, FNS 9:0; +12 RE 15, LFOF 14:10, PLFOWS 9:8, PLFOS 7:5, ALFOWS 4:3, ALFOS 2:0; +14 ISEL 6:3, IMXL 2:0; +16 DISDL 15:13, DIPAN 12:8, EFSDL 7:5, EFPAN 4:0. | [S] layout, [I] numbers | Identical to `slot_register_words` [VERIFIED: tests/fixtures/audio-diagnostic/oracle.py:250-266 "0x00: (slot[\"kyonb\"] << 11)"] and to the program literals 0x0820, 0x0810, 0x1820, 0x001f, 0x3c1f, 0x0010, 0xe000. No change. |
| U-2 size | Table 4.1 lists slot 0 as 100000h-100017h at a 0x20 stride; Table 4.24 puts slot 0 EFSDL/EFPAN at byte 100017h. So 0x18 = 24 bytes, +00..+16 inside. The Phase 15 notes read "18H" as decimal 18. Undescribed words: +18h, +1Ah, +1Ch, +1Eh of each slot. | [S] | **Contradiction C1**; design D2 row 4 "+0x12..0x1F holes" is wrong: +0E/+12 are real FM/LFO words (stored raw, validated at KYONEX), only +18..+1E are holes |
| U-3 KYONEX | Fig 4.2 (grp/i035_01, labels read in Japanese, translation [ASSUMED]): writing KYONB=1 only registers; the first KYONEX executes ON; a further KYONEX while KYONB is still 1 is labeled ignored; KYONB=0 then KYONEX executes OFF; a further KYONEX with KYONB=0 is labeled meaningless. Text p04_21: a 1 in any slot's KYONEX acts on all slots by their KYONB, no write-back needed. | [S] figure | PLAYING-continues and KYONB=0-idles are now source-backed; ENDED+KYONEX restart stays [I] model policy (**tension T1**) |
| U-4 common map | p04_12 Table 4.3 words (offset from 0x25B00400): +00 M4/DB/VER/MVOL (columns: M4 bit 9, DB bit 8, VER 7:4, MVOL 3:0; label prints 7:5, already a recorded inconsistency); +02 ring buffer; +04/+06 MIDI; +08 slot monitor; a prohibited span after +08; +12..+16 DMA; +18..+1C timers A/B/C; +1E..+28 sound-CPU interrupts; +2A..+2E main-CPU interrupts. Words 0x25B00430..0x25B00EE2 are not described on the pages read. | [S]; remainder [U] | Row 6 faults every word 0x402..0xEE2 (one kind), so no behavior change; record names the features |

Other re-read effects (no vector change): (1) Table 4.18's real-number row prints 0.5, 0.25, 0.0625 and 0.00391 for TL bits 4-7 (binary fractions 1/2, 1/4, 1/16, 1/256) and irrational values (0.707, 0.841, 0.917, 0.958) for bits 3-0, so exact shifts for bits 4-7 match the table itself and bits 0-3 need Q16 (deferred): reword `tl_weights` and `tl_bit4_half` notes (class unchanged: the runner pins `tl_bit4_half` as model-policy). (2) Table 4.13's B3 row pairs OCT=Fh with FNS 38Dh and C5 pairs OCT=1 with FNS 0: supports `oct_encoding` (Fh = -1) and gives the AUD-06 period examples. (3) p04_21 advises equal sample data at SA+LSA and SA+LEA for loops: consistent with either LEA reading, so `loop_end` stays `inference`. (4) `dipan_steps`, `disdl_steps`, `eg_stub` fields, SDIR bypass, PCM8B, LPCTL and SSCTL encodings re-read: consistent with the record.

**Record change list (docs/audio-profile.md, lands in 16-01 before vectors turn on):** R1 fix `slot_register_stride` to 0x18 bytes, +00..+16, holes +18..+1E. R2 `mix_saturation` becomes model-policy (single clamp). R3 reword `tl_weights`/`tl_bit4_half`. R4 reword the `keyon_frame` note ("to be confirmed in Phase 16" becomes "confirmed by the Phase 16 diagnostic vector; still model policy"); the runner pins the old phrase at lines 415 and 623 and must change in lockstep. R5 new rows: `slot_register_rw`, `kyonex_keyed_slot` (source-backed-figure), `kyonex_ended_restart`, `kyonex_latch`, `key_off_frame`, `gain_division`, `tl_low_bits`, `dipan_odd_steps`, `reserved_bits`, `common_map_unsupported`, `sndon_fault`. R6 add a re-read row to Sources consulted; update Unknowns (VER value, words past 0x42E, reserved bits, ended-slot trigger). R7 add the literal fault table section.
**Runner consequence of R1/R5:** the runner requires every source-class row to carry exactly the Phase 15 carried label [VERIFIED: tests/audio_profile_contract_runner.py:101 "CARRIED_LABEL = \"carried from 2026-11-23 discuss notes (15-DISCUSS-*.md), not re-read in Phase 15\""]; a re-read row would be rejected. Add a second accepted label (`re-read 2026-11-24 in Phase 16 research`) plus a control that rejects a source row with `project record`. Keep any new text free of the words "ST-077" or "scan ... consult" outside Unknowns (record_scan_claim, lines 430-436).

## B. Implementation research

### B1 Change inventory (HEAD 5bfbfbf)

| Site | Change |
|---|---|
| core.h:93-107 enum, last member `VS_GUEST_FAULT_GRAPHICS_LIMIT` (implicit ordinals 0..12) | append `AUDIO_ACCESS_WIDTH=13, AUDIO_UNADMITTED=14, AUDIO_UNINITIALIZED=15, AUDIO_UNSUPPORTED=16`; pin literals in `audio_access_contract` |
| headless.c:338-368 `fault_kind_name` | add four cases. The switch has no default and the build uses `-Wall -Wextra -Wpedantic -Werror` [VERIFIED: CMakeLists.txt:13 "-Wall -Wextra -Wpedantic -Werror"]; a scratch compile reproduced "error: enumeration value 'C' not handled in switch [-Werror,-Wswitch]". Only switch on fault kinds in the tree (grep). |
| core.c:71, 489, 1129, 1570-1571 | rename `graphics_access_fault` to `data_access_fault` (4 sites, no test references it); add `data_fault_address`; one helper `set_data_fault(kind,address)`; the graphics refusal passes its own `address` so its reports stay unchanged; `range_fault:` reports `data_fault_address` when kind is set |
| core.c:94, 502 | `vs_scsp` grows by about 513 KiB; gate `vs_scsp_reset` with `is_audio_profile` [VERIFIED: core.c:502 "vs_scsp_reset(&instance->scsp);" is unconditional today]; calloc at 546 already zeroes other profiles |
| core.c:1288-1302 `write_guest_data` | at the top of the direct-load block: profile 5 only, SNDON/SNDOFF (`address==0x2010001f`, size 1, low byte 6 or 7) sets AUDIO_UNSUPPORTED with that address; then `vs_scsp_in_window` routes to `vs_scsp_write16`; both before `smpc_write` (1301) |
| core.c:1541-1543 load path | before `data_pointer`, profile 5 and window: `vs_scsp_read16` fills a 2-byte big-endian scratch that `source` points at (reuses the sign-extension code) |
| core.c:1400-1419 `vs_instance_read_memory` | profile 5: sound RAM bytes and the guest-view register file (write-only 0), any alignment, no gate; other profiles still `VS_INVALID_ARGUMENT` |
| core.c:732-742 | drop `VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK` from the OR (mask 0x3ffe); keep the macro and value 0x0001 |
| core.c:1577-1579 `terminal_waiting` [VERIFIED: core.c:1579 "!vs_scsp_busy(&instance->scsp);"] | replace that term with one that is true unless the profile is audio and a slot is PLAYING |
| scsp.h/.c | add RAM, `slot_reg[32][12]`, `init`, `mvol`, per-slot state, `test_skip_mask`; `vs_scsp_in_window/read16/write16/peek`; renderer replaces `scsp_push_idle`; `vs_scsp_busy` = any PLAYING. New statics all `scsp_`-prefixed. |
| mask ripple | tests/audio_profile_contract.c:78, 127 (`0x3fff` to `0x3ffe`; the 14-macro OR at 116-120 stays 0x3fff); docs/api-contract.md:650-653; docs/audio-profile.md:5, 125, 140; docs/qualification.md:782 |

### B2 Access order (literal table = implementation order)
Core alignment first [VERIFIED: core.c:1517 and 1541 "if (address & (uint32_t)(width - 1U)) goto alignment_fault;"], so row 1 is "misaligned for its width": a long at address+2 also gives DATA_ALIGNMENT (D2 row 1 says "odd"; the doc table must say width-misaligned). Then: 2 outside both windows (RAM 0x25A00000+0x80000, registers 0x25B00000+0xEE4 via `window_valid`) stays DATA_RANGE; 3 size != 2 inside a window is AUDIO_ACCESS_WIDTH (any state); 4 slot hole +18h..+1Eh is AUDIO_UNADMITTED; 5 not initialised and not a write of exactly 0x0200 to +400 is AUDIO_UNINITIALIZED (RAM, slot words, +400 reads, any other value, common words); 6 common words other than +400 are AUDIO_UNSUPPORTED; 7 a +400 write other than 0x0200/0x020F is AUDIO_UNSUPPORTED. Row 5 before row 6 follows the CONTEXT order (a timer word before init reports UNINITIALIZED). Word stores use the low 16 bits (MOV.W sources arrive sign-extended). fault_address = accessed address, pc = the instruction, nothing commits, KYONEX refusal changes nothing (also no key-offs).

### B3 Engine and validator
Frame render at the 512th tick of each frame (`vs_scsp_tick`, after that tick's CPU step), so frame f sees every store with tick <= 512(f+1): first sounding frame (T-1)//512, key-off silence from (T_off-1)//512. KYONEX store `w`-ops cost 3 ticks each in the player (diagnostic: T = 6 + 192*6 + 66 = 1224, f0 = 1223//512 = 2; frame 2 is produced at tick 1536).
```c
/* per PLAYING slot, per frame; ram index masked & 0x7FFFF so a masked-off check cannot read out of bounds */
x = pcm8 ? 256*s8(ram[sa+pos]) : (int16_t)((ram[sa+2*pos]<<8)|ram[sa+2*pos+1]);   /* s8: (int32_t)b - ((b & 0x80u) << 1) */
l += mute_l ? 0 : x / (int32_t)(1u << shl);  r += mute_r ? 0 : x / (int32_t)(1u << shr);  /* C '/' truncates toward zero */
pos += step; if (lpctl==1) { if (pos>=lea) pos = lsa + (pos-lsa) % (lea-lsa); } else if (pos>=lea) state = ENDED;
/* then: mvol==0 -> 0,0 else clamp(sum,-32768,32767) once; push; never faults */
```
Gains: tl_shift = TL>>4 (bits 4..7 weigh 1,2,4,8 halvings, matching Table 4.18's ratios) and 0 when SDIR=1; disdl_shift = 7-DISDL (DISDL 0 mutes); DIPAN bit 4 picks the side (0 = left attenuated), n = low 4 bits: n even gives shift n/2 on that side, n=15 mutes it, odd n<15 is unsupported. Max shift 15+6+7 = 28 fits `1u<<shift`. Worked: diagnostic frame 2 = slot0 -8192 + slot1 (-64*256)/2 = -8192 = -16384 (vector frame 0); frame f0+127 = 8192 + (-62*256)/2 = 256; frame f0+128 slot 1 has ended, slot 0 wrapped to index 0 = -8192. Truncation control: x=-3 with shift 1 gives -1 (floor or `>>` gives -2); 8-bit data -256 with shift 9 gives 0 (floor gives -1). Clip vectors: two slots at +0x7000 sum 57344 and clamp to 32767; two at -0x7000 clamp to -32768; 32 slots at 0x0800 sum 65536 and clamp to 32767; MVOL 0 gives 0,0 whatever the sum. Loop closed form for the oracle: p=step*k, index = p if p<lea else lsa + (p-lsa)%(lea-lsa) (equal to the iterative wrap, proven by induction on the modulus). Step 4, LSA 1, LEA 6: positions 0,4,3,2,1,5,... Loop-off step 2, LEA 5: indices 0,2,4 then silence.

Validator (started slots only, ascending slot then offset; first offender wins; AUDIO_UNSUPPORTED, fault_address = offending word, pc = KYONEX store); reserved-bit and `LSA<LEA`/range rules are [I] narrowing, flagged in the Assumptions Log:

| Word | Admitted for a started slot |
|---|---|
| +00 | bits 15:13 = 0; SBCTL = 0; SSCTL = 0; LPCTL in {0,1} |
| +02/+04/+06 | LEA in 1..0xFFFF (+06); SA+LEA*(1 or 2) <= 0x80000 (+06); 16-bit SA even (+02); LSA < LEA when LPCTL=1 (+04) |
| +08/+0A | SDIR=0: exactly 0x001F and 0x3C1F (eg_stub); SDIR=1: ignored |
| +0C | bits 15:10 = 0; STWINH = 0; SDIR=0 requires TL & 0x0F = 0 |
| +0E, +12, +14 | whole word 0 (FM, LFO, DSP mix) |
| +10 | bits 15 and 10 = 0; OCT bits 14:11 in 0..7 (step = 1<<OCT); FNS = 0 |
| +16 | EFSDL = EFPAN = 0; DIPAN low nibble in {0,2,..,14,15} |

State machine on KYONEX: validate every KYONB=1 slot that is not PLAYING (ENDED included, per locked D7); if any fails, fault and apply nothing; else start (pos 0; latch sa, lsa, lea, lpctl, pcm8, step, shifts and mutes; later register writes touch only `slot_reg`), continue PLAYING+KYONB=1, idle KYONB=0. Sample RAM is read at frame time, not latched. `vs_scsp_reset` also clears `test_skip_mask`, so tests set it after load; the renderer must stay memory-safe with any check masked (masked LPCTL 2/3 plays as loop-off, OCT>7 uses step 1).

### B4 Turning on the Phase 15 vectors (ripple, in order)
1. oracle.py: add `trunc_div` (no floats; `q = abs(n)//d`, sign restored); use it in `slot_sample`; set `execution_status.slots`, the slot case `status` and `diagnostic_owned_sequence.execution` to `active_phase_16`; fix evidence_limits wording; regenerate with `python3 -I tests/fixtures/audio-diagnostic/oracle.py --emit-vectors tests/fixtures/audio-diagnostic/expected-vectors.json`. `SCENARIO` must not change (manifest `audio_scenario` must equal it exactly; the oracle digest is not in the manifest).
2. manifest.json `execution_contract.executed` and scripts/sh2_audio_admission.py:118 `execution.get("executed") == "pending_phase_16"` change together; both are DEPENDS of the fixture command, so build-evidence.json regenerates. program.s is untouched (image digest unchanged).
3. Runner: `EXECUTION_STATUS` (line 67), slot status literal (195), `PINNED_CLASSES["mix_saturation"]` to model-policy (108), keyon phrase (415, 623), provenance labels, new oracle names in `ORACLE_INTERFACE`, a `pending_phase_16` rejection control, `--player` argument.
4. Diagnostic run: 262 frames (2 idle, 260 sounding) exceed the 256-frame FIFO, and preflight refuses an advance when pending + floor((carry+budget)/512) > 256, so the player drains after each advance: 32 advances of 4096 (256 frames) plus one of 3072 (6 frames) = 134,144 ticks. Run under three schedules (regular, irregular, tiny_1 with the 8192-tick drain rule from `check_partitions`); every run must equal the committed frames. Sensitivity control: patch the `0x1820` literal of a copy of program.bin to `0x0820` (no KYONEX) and require a mismatch.
5. Lint and bounds for new oracle code: stdlib allow-list only (argparse, hashlib, json, pathlib, sys), no names `open`, `input`, `vars`, `io`, `os`, string literals that equal or contain `build`, `src`, `include`, `core.h` or `core.c`; `oracle.py` is 35,495 of 65,536 bytes, vectors 22,569 of 65,536, record 23,148 of 65,536 [VERIFIED: wc -c]. Scripted cases therefore commit a 16-frame window plus a SHA-256 of all frames, and the runner recomputes the full stream from the oracle.

### B5 Generic oracle-authored script player
`tests/audio_slot_player.c` links only the public library. Modes: `--image FILE` (assembled diagnostic) or `--script FILE`; `--frames N`; `--chunks regular|irregular|tiny`. Script lines (written by the runner from oracle case data, never from core output): `w ADDR VALUE` (one guest word store = three instructions, `mov.l`, `mov.l`, `mov.w r0,@r1`, 3 ticks, copied from smpc_contract.c `literal/store`), `n COUNT` (NOPs), end with BRA-self. Output: one `frame I L R` line per frame and `end ticks=T stop=S fault=K pc=P address=A`. One process per case: stdout is capped at 64 KiB [VERIFIED: tests/interaction_record.py:16 "STREAM_LIMIT = 65536"]. A pc-relative long literal reaches 1020 bytes, so refuse scripts above about 100 stores; waveform tables stay under 48 words (index-coded samples, so a frame value names its index). Oracle cases: key-on at T=512 and 513, key-off frame, nonzero SA, LSA>0 loop, LEA/step overshoot, 8-bit and 16-bit, OCT 0..3 periods 128/64/32/16 frames (Table 4.13 C5), TL bits 4-7 ratios, DISDL, DIPAN even/mute, MVOL 0/Fh, clip +/-, 32-slot sum, overlapping cue, ENDED restart (labeled policy).

### B6 Sequencing, check.py, budget
Keep four plans and four waves; two adjustments: the record corrections and runner label change move into 16-01; the complete validator and `test_skip_mask` hooks are built in 16-02 (renderer totality depends on the range rules), so 16-03 is tests plus fixes. `scripts/check.py` `REQUIRED` is an exact set [VERIFIED: check.py:38 "len(tests)!=len(required)"]: add `audio_access_contract`, `audio_fault_contract`, `audio_slot_contract` and the new runner to the explicit file list (line 171) in 16-04 only; `tests/*.c` and `tests/fixtures/*/*` identities are globbed. `qualification_evidence_contract` only checks REQUIRED against itself, so headless CTest stays green before 16-04. Budget: Phase 15 measured 7.61 s native and 22.56 s sanitizer for 26 tests [VERIFIED: 15-REVIEW-FIX.md "passed 26/26 in 7.61 s"]; the diagnostic is 134k ticks (about 20 ms native), so expect +0.5 s native and +2 to 4 s sanitizer [ASSUMED], inside the +3 s target and the 45 s limit. TIMEOUT 10 for each new test; `audio_profile_contract` keeps 15.

## Standard Stack and Package Audit

C17 under `-Wall -Wextra -Wpedantic -Werror`, CMake 4.4.3 and CTest, Python 3.14.4 stdlib runners, repo-local sh-elf binutils 2.47 (already built; the diagnostic source is unchanged). No external package is installed or added. Alternatives rejected: a new C translation unit (breaks three textual-include tests), JSON in C (use the text script), per-case C code (script player), a C assembler (hand-encode like smpc_contract).

## Package Legitimacy Audit
None required: no registry package is installed (`find_package` is Python3 only, CMakeLists.txt:89); nothing is removed or flagged.

## Architecture
```
guest SH-2 store/load -> step_cpu (align) -> write_guest_data / load hook -> vs_scsp_in_window?
   no: existing paths (DATA_RANGE)      yes: vs_scsp_read16/write16 -> typed fault | commit
   slot +00 bit12 -> KYONEX: validate all candidates -> fault (no change) | apply (latch, state)
per tick: ...CPU/graphics -> ++ticks -> vs_scsp_tick: carry==512 -> render 32 slots -> clamp -> FIFO
host: vs_instance_advance (preflight) -> vs_instance_audio_read (drain) ; oracle.py (no core import) -> vectors -> player output compare
```
| Capability | Primary | Rationale |
|---|---|---|
| Fault typing and attribution | core.c data path | one place sets pc, opcode, address |
| Registers, RAM, slots, render | scsp.c | integer-only, no fault path in the renderer |
| Expected frames and policy | oracle.py | never imports the core |
| Process control, comparison | Python runners | `interaction_record.collect` bounds output and time |

## Don't Hand-Roll
Sign-aware division (use C `/`; Python `trunc_div`, never `>>` or `//` on negatives), SH-2 literal-pool encoding (copy smpc_contract.c), strict JSON and process capture (`load_json_record`, `collect`), canonical vector text (`oracle.dump_json`), loop wrap (closed form modulus, not a step loop in the oracle).

## Common Pitfalls
1. Appending enum values without the headless.c cases breaks the build (verified). 2. Two `vs_instance before` stack locals in execution_overflow.c (lines 139, 209) grow with the struct (about 2.8 MB to 3.35 MB by member sizes [ASSUMED]); fine under 8 MiB, confirm under ASan. 3. `vs_scsp_reset` clears the skip mask; set it after load. 4. A masked check must not make the renderer read out of range. 5. Source rows need the re-read label or the runner rejects the record. 6. `mix_saturation`, `keyon_frame` and `EXECUTION_STATUS` are pinned in two places each. 7. Fault attribution: KYONEX reports the offending word, other rows the accessed address. 8. A looping slot plus SLEEP never reports WAITING_FOR_INTERRUPT; every test bounds its ticks. 9. A faulting tick still ticks, so the boundary frame shows pre-fault state and is complete; assert `frames == floor(ticks/512)` and no growth after the fault. 10. New statics without the `scsp_` prefix collide in the three textual-include tests. 11. Oracle lint rejects names and literals listed in B4.5.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|---|---|---|
| A1 | Fig 4.2 label translation (ignored, executed, meaningless) is mine | A U-3 | PLAYING-continues policy is unaffected; only the source label changes |
| A2 | Validator narrowing rules (reserved bits zero, LEA>=1, LSA<LEA for loops, +14 word zero, range check, +0A/+08 exact stub) are policy beyond CONTEXT | B3 | Guests writing nonzero reserved bits fault; relaxable later |
| A3 | Struct and runtime estimates (3.35 MB, +0.5 s native, +2-4 s sanitizer) are not measured | B6, Pitfalls | Budget miss caught by the 16-04 timing record |
| A4 | Narrowed per 16-CONTEXT.md D-07 (2026-11-24 UTC): an ENDED loop-off slot whose KYONB stays 1 ignores a further KYONEX like any keyed-on slot; restart needs a key-off KYONEX first. Hardware behavior for that case is still unobserved | A, Open Q | Phase 17 cues that re-key a finished slot without key-off would need a policy change (record row `kyonex_ended_ignored`) |

## Open Questions (RESOLVED)
1. **Uninitialised gate versus common words (RESOLVED):** implement the CONTEXT order exactly (B2): the gate precedes the common-word and +400-value rows.
2. **Where do scripted frames live (RESOLVED):** 16-frame window plus SHA-256 in the vectors file, full stream recomputed by the oracle in the runner (size bounds).
3. **manifest `executed` change (RESOLVED):** lockstep edit of manifest and sh2_audio_admission.py:118, no program.s change.
4. **ENDED restart tension T1 (RESOLVED, narrowed):** 16-CONTEXT.md D-07 supersedes the restart default: an ENDED loop-off slot with KYONB still 1 ignores KYONEX, and restart requires a key-off KYONEX first. Record `kyonex_keyed_slot` (figure) and `kyonex_ended_ignored` (model policy) with change trigger "a cue re-keys a finished slot without key-off". The `kyonex_ended_restart` name and the "ENDED included" candidate rule elsewhere in this file (user_constraints copy, section B3 state machine, record change list R5, B5 case list) are superseded by 16-CONTEXT.md and the plans.
5. **Validator location (RESOLVED):** complete in 16-02, tests in 16-03.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|---|---|---|---|---|
| CMake and CTest | build, tests | yes | 4.4.3 | none |
| Apple clang | C17 build | yes | 21.0.0 | none |
| Python 3 | runners, oracle | yes | 3.14.4 | none |
| sh-elf binutils (repo-local) | diagnostic fixture | yes | 2.47 | none, build dirs exist |
| Network | none needed after this research | n/a | n/a | n/a |

## Validation Architecture

- Framework: CTest 4.4.3, C17 contract binaries, Python 3.14 stdlib runners. Config: CMakeLists.txt (fixture target `audio_diagnostic_fixture`), scripts/check.py `REQUIRED` (16-04 only).
- Configure: `cmake -S . -B build/audio-headless -DVS_ENABLE_APPKIT=OFF -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build build/audio-headless`
- Quick run (inspect with `-N` first): `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -R '^audio_(profile|access|fault|slot)_contract$' --output-on-failure --no-tests=error`
- Full headless (inspect with `-N` first; 26 tests today): `ctest --test-dir build/audio-headless --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$' --output-on-failure --no-tests=error`; one sanitizer pass in `build/audio-headless-san` (`-DVS_ENABLE_SANITIZERS=ON`) at phase end.

| Req | Behavior | Type | Command | Exists |
|---|---|---|---|---|
| AUD-04 | width/odd/long/hole/gate/common/+400 faults with kind, pc, address; write-only reads 0; host read; SNDON; stale-state control (nonzero RAM, regs, MVOL, init, keyed slot, then reset and load: host read 0, guest read UNINITIALIZED, FIFO empty, first_frame_id 0) | C | `ctest -R '^audio_access_contract$'` | Wave 0 |
| AUD-05 | diagnostic vector under three schedules; key-on/off frame, SA, LSA, LEA, loop-off end, 8/16-bit | runner+player | `-R '^audio_profile_contract$'`, `-R '^audio_slot_contract$'` | partial, Wave 0 |
| AUD-06 | steps 1,2,4 periods; OCT<0 and FNS!=0 fault (B3 row) | runner, C | `audio_slot_contract`, `audio_fault_contract` | Wave 0 |
| AUD-07 | TL 4-7 ratios, DISDL/DIPAN/MVOL, clip, 32 slots, mask 0x3ffe, counted idle zeros | runner, C | `audio_slot_contract`, `audio_profile_contract` | Wave 0 |
| AUD-08 | each feature fault names the offending word, no growth after fault, mutation pairs | C textual include | `-R '^audio_fault_contract$'` | Wave 0 |

Sampling: per task the quick run; per wave the full headless set; phase gate full set green plus one sanitizer pass. Never `installed_*`, `original_game_contract`, `appkit_*`; `scripts/check.sh` is native and stays out.
Wave 0 gaps: `tests/audio_access_contract.c`, `tests/audio_fault_contract.c`, `tests/audio_slot_player.c`, `tests/audio_slot_contract_runner.py`, CMake registrations (TIMEOUT 10), oracle `CASES`, literal fault table in docs/audio-profile.md.

## Security Domain (ASVS level 1)
| Category | Applies | Control |
|---|---|---|
| V5 Input validation | yes | every guest-written register validated before use; typed fault, no partial commit |
| V1/memory safety | yes | masked RAM index, `lea-lsa >= 1`, shift <= 28, uint32 positions below 2^17 |
| V2, V3, V4, V6 | no | no sessions, auth, access control or cryptography |
Threats: guest OOB read via SA/LEA, shift or divide undefined behavior, state change on refused store, unbounded work per tick (bounded: 32 slots).

## Sources
Primary (MEDIUM, mirror): M p04_11, p04_12, p04_20..p04_27, p04_29, p01_20 and grp/i035_01.gif, all read 2026-11-24. Repo files read this session: the phase, Phase 15 and project records, docs/audio-profile.md, core.h, core.c, scsp.c/.h, headless.c (switch), CMakeLists.txt, check.py, the audio fixture, both audio contract files, smpc_contract.c, sh2_audio_admission.py and interaction_record.py. No library docs were needed, so the research-plan seam was not used.

## Metadata
Confidence: stack HIGH (existing), architecture HIGH (matches Phase 15 seams), pitfalls HIGH (verified by compile and file reads), source claims MEDIUM. Valid until the register pages or the Phase 15 runner pins change (30 days).
