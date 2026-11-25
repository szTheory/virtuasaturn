# Phase 16: SCSP PCM slot engine - Context

**Gathered:** 2026-11-24
**Status:** Ready for planning

<domain>
## Phase Boundary

Guest SH-2 code reaches 512 KiB sound RAM and the admitted SCSP register subset through word accesses, and a bounded PCM slot engine renders deterministic frames into the Phase 15 FIFO. Everything outside the admitted subset is a deterministic typed guest fault that publishes no partial frame, with mutation controls. The Phase 15 diagnostic vectors are turned on. Game cues, headless WAV runner, installed consumer and host playback are NOT in this phase.

Design input: 16-DISCUSS-design.md (decision table D1-D21, plan decomposition, adversarial pass, unknowns U-1..U-4). Settled policy: docs/audio-profile.md (51 rows) and Phase 15 CONTEXT. Principle: narrow the admitted set now; widening later is reversible, narrowing after Phase 17 cues exist is costly.

</domain>

<decisions>
## Implementation Decisions

### Access path and faults
- Append four guest fault kinds after GRAPHICS_LIMIT with literal-pinned ordinals: AUDIO_ACCESS_WIDTH, AUDIO_UNADMITTED, AUDIO_UNINITIALIZED, AUDIO_UNSUPPORTED; odd addresses reuse DATA_ALIGNMENT and out-of-window stays DATA_RANGE — **Reversibility:** costly — public enum ordinals pinned in tests; appends stay cheap.
- Literal fault precedence table (AUD-04 contract): odd address, outside windows, byte or aligned long inside a window, unadmitted word, any admitted access before the 0x0200 write to +400 (including a 0x020F first write), common/DSP/timer/DMA/interrupt words, +400 values other than 0x0200/0x020F; fault_address is the accessed address, the faulting instruction commits nothing, the fault is sticky — **Reversibility:** costly — documented fault table and Phase 17 guest code depend on it.
- Reuse the existing data-path fault mechanism (rename graphics_access_fault to a neutral data_access_fault) and add a value-returning vs_scsp_read16 hook ahead of data_pointer for register reads — **Reversibility:** reversible — internal.
- On profile 5, SMPC COMREG stores of 0x06/0x07 (SNDON/SNDOFF) fault AUDIO_UNSUPPORTED at the COMREG address — **Reversibility:** costly — stop-reason contract.

### Slot semantics (model policy where hardware is unknown)
- Global features fault at the store; slot features are stored raw and all slots a KYONEX would start are validated before any is applied (all-or-nothing); the renderer has no fault path, which is how no partial frame is guaranteed; AUDIO_UNSUPPORTED at KYONEX names the offending register word in fault_address and the KYONEX store as pc — **Reversibility:** costly — fault attribution contract and mutation controls.
- Slot parameters are latched at KYONEX; later writes to a playing slot change only the register file until the next KYONEX (labeled model policy; change trigger: any guest cue that edits a playing slot) — **Reversibility:** costly once Phase 17 cues exist.
- KYONEX starts slots with KYONB=1 that are not PLAYING at index 0, leaves PLAYING slots running, and sets KYONB=0 slots idle; an ENDED loop-off slot whose KYONB is still 1 ignores a further KYONEX like any keyed-on slot (restart requires a key-off KYONEX first; decided 2026-11-24 after the primary-source recheck found the manual figure labels a KYONEX on a keyed-on slot 'ignored' — narrower and source-closer than the discuss default of restarting); key-off at store tick T silences frames from (T-1)//512 (labeled model policy) — **Reversibility:** costly — vectors.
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

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- src/scsp.c/.h seam (vs_scsp_tick, FIFO), the is_audio_profile/is_graphics_profile predicates, the graphics data-path fault precedent (core.c range_fault), vs_instance_read_memory, smpc_contract.c hand-encoded opcode streams, audio-diagnostic fixture and oracle.py (slot_sample), runner controls pattern.

### Established Patterns
- Appended pinned enum ordinals; sticky guest faults; refusals preserve state; oracle never imports the core; record rows tagged source-backed / model-policy / inference / unsupported-fault / unknown.

### Integration Points
- core.c write_guest_data/step_cpu read path/terminal_waiting/clear_execution_state; docs/audio-profile.md (fault table, rows); check.py REQUIRED and source identities (last plan only); the Phase 15 runner and vectors (slot case status active_phase_16).

</code_context>

<specifics>
## Specific Ideas

Adversarial pass (see 16-DISCUSS-design.md section 3): latch-at-KYONEX versus live registers, KYONEX-time attribution, overloaded fault_address, common-mode bit-position inference shared by oracle and core (U-2 research mitigates), busy-on-PLAYING stopping WAITING stops. All dispositioned; none changes the recommendation.

</specifics>

<deferred>
## Deferred Ideas

- Q16 gain table for TL bits 0-3 and odd pan steps; fractional pitch; live register decode for playing slots; per-feature fault kinds (pure enum append); active-slot count in the read info (Phase 17 may add).

</deferred>

<corrections>
- Research recheck (2026-11-24): slot register stride is 0x18 bytes (record row slot_register_stride said '18 bytes', reading hex as decimal); +0E (FM) and +12 (LFO) are real words stored raw and validated at KYONEX; only +18h/+1Ah/+1Ch/+1Eh are undescribed holes. Appending the four fault kinds breaks the -Werror build until src/headless.c fault_kind_name gains cases. See 16-RESEARCH.md.
</corrections>
