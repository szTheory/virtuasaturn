# Phase 17: Original audible guest and headless proof - Context

**Gathered:** 2026-11-25
**Status:** Ready for planning

<domain>
## Phase Boundary

The original four-cell graphics game gains guest-owned sound cues (collect, win, replay) played through the Phase 16 slot engine with no host synthesis. Audio is proven headlessly with literal raw-audio vectors at named checkpoints, partition invariance, lifecycle (reset/reload) checks, and a test-only public-API consumer that writes WAV and digest output with four sensitive negative controls. The installed consumer, AppKit host playback and any src/headless.c flag are Phase 18. v1.2 files, vectors and profile-4 pins stay byte-identical.

Design input: 17-DISCUSS-design.md (decision table, decomposition, adversarial pass, unknowns). Settled policy: docs/audio-profile.md and Phase 15/16 CONTEXT.

</domain>

<decisions>
## Implementation Decisions

### Fixture and provenance
- A new fixture tests/fixtures/audio-four-cell-game/ is forked from the v1.2 guest with every audio hunk between AUDIO BEGIN/END markers; admission requires that the guest with those markers stripped equals the v1.2 program.s digest, so the v1.2 fixture and its profile-4 pins are untouched — **Reversibility:** costly — fixture identity and provenance chain.
- Admission lives in a new module scripts/sh2_audio_game_admission.py reached through the existing audio_admission() hook; the builder edit is limited to a registry entry and a prefix dispatch, net zero bytes against 63,088 (fallback: a driver that patches FIXTURE_SPECS) — **Reversibility:** reversible — build wiring.
- Preservation: the unmodified v1.2 image runs on profile 4 and profile 5 under the same schedule; semantic words, frames and work totals must match and every profile-5 audio frame is a counted zero (this doubles as the silent-guest control) — **Reversibility:** costly — preservation contract.

### Cues and triggers (all within the admitted subset)
- Three loop-off slots (8, 9, 10): collect (PCM16, 96 samples), win (PCM16 arpeggio, 192 samples, left-attenuated), replay (PCM8 at OCT=1, TL 0x10); waveform tables are script-generated integer formulas uploaded once at boot (about 1.9k ticks); cue registers are never rewritten after boot, respecting latch-at-KYONEX — **Reversibility:** costly — vectors.
- Collect fires on token 1 or 2, win replaces collect on token 3, replay fires on every Start edge; each trigger issues a key-off KYONEX then a key-on KYONEX because an ENDED slot with KYONB=1 ignores KYONEX; a new cue record at 0x06020420 leaves the v1.2 semantic words unchanged — **Reversibility:** costly — guest ABI and vectors.

### Vectors, oracle and consumer
- Literal schedule (start 1,048,576, step 262,144, about 20 named checkpoints, no in-guest preempt pair (research C1: this guest does not poll input for ~146k ticks after a trigger, so every earlier cue has ENDED; replaced by retrigger-after-ENDED in-guest at slot 8 steps 2 and 7 plus a script-mode preempt control with the same three register sets, collect frames 1-20 then replay at frame 21, equal to the slot oracle)); vectors are onset-relative: zeros, then the exact literal cue frames from the first nonzero frame, then zeros; the onset must fall within a bounded latency and is pinned as an observation; the stdlib-only oracle has no guest-timing model, is cross-checked against the slot-case oracle, and its --self-check is wired into a CTest (closing the Phase 16 IN-04 gap) — **Reversibility:** costly — vectors.
- The headless consumer is a test-only public-API C program plus a Python runner that recomputes WAV and digest independently; it does not extend src/headless.c; WAV is S16LE stereo with header rate 44100 labeled a playback convention (ICMT chunk and JSON), not hardware timing; controls and exact failure codes: audio_vector_mismatch, wav_truncated, fifo_full (advance call 33, consumed ticks 131,072, pending 256) and silent_guest — **Reversibility:** costly — documented consumer contract (Phase 18 reuses it).
- Partition invariance: fresh regular (4096) and irregular (1/17/997/4096/211) runs each drain after every advance, compared by per-checkpoint audio, video and semantic digests; lifecycle covers reset during a cue, reset after the slot has ENDED (stale-state hazard) and load without reset — **Reversibility:** reversible — tests.
- Diagnostic cues absent and no fixture recognition: static table and slot disjointness, slots 0/1 registers stay zero during play, a patched-table run, and the same cue configs played from a different guest (slot-case script); a src/ lint is labeled as lint, not proof — **Reversibility:** reversible — tests.

### Decided autonomously
- [Wiring] Q: "CTest and check.py" → Selected: "one new CTest original_audio_game_contract (plus fixture target and oracle self-check CTest), TIMEOUT 20, check.py REQUIRED and identity edits only in the last plan, no bound raised" — list edits
- [Budget] Q: "Sanitizer cost" → Selected: "estimate about 29M ticks, +3.5 s under sanitizer (34.42 s now vs 45 s ceiling); measure and record; consolidate duplicate runs if the ceiling is approached" — measurement-gated
- [Scope] Q: "Deferred to Phase 18" → Selected: "installed consumer, AppKit host, headless.c flag, TL bits 0-3 widening" — scope boundary
- [Research] Q: "Unknowns to measure at execution" → Selected: "cue onset latency vs the 262,144 step, hook-site register liveness, sanitizer cost per Mtick, net builder bytes, scsp_kyonex handling of a +00 rewrite" — measurement tasks

### Claude's Discretion
- Exact file names, cue sample values within the stated formulas, JSON field names, slot register values within the admitted subset.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- v1.2 game fixture/oracle/runner (original_graphics_game_contract and runner), tests/audio_slot_player.c and the slot-case oracle, audio_profile_contract_runner.py oracle lint/loader, sh2_audio_admission.py pattern, vs_instance_audio_read drain, Phase 16 fault/validator matrices.

### Integration Points
- scripts/build_sh2_tracer.py audio_admission hook (size-limited), CMake fixture targets, check.py REQUIRED/identity lists (last plan only).

</code_context>

<specifics>
## Specific Ideas

Adversarial pass in 17-DISCUSS-design.md section 3: fork drift (mitigated by stripped-markers digest check), relative onsets, WAV header rate honesty, shorter schedule, test-only consumer. Phase 16 change triggers apply: cues must not rely on editing a playing slot; a looping slot would stop WAITING stops (all cues are loop-off).

</specifics>

<deferred>
## Deferred Ideas

- Installed/relocated consumer and AppKit playback (Phase 18); TL bits 0-3 weights; looped music cues; live register decode.

</deferred>

<corrections>
- Research 2026-11-25: boot upload is 2,389 ticks (352 words); schedule is 16 steps from 1,048,576 at 262,144 (ends 5,242,880 ticks); cue windows collect steps 2/7/15, win 10, replay 13; onset bound 16 frames; compare checkpoint semantic words 0-6 only (word 7 sample counter differs by one vs v1.2); pin each AUDIO hunk digest and lint register writes (no r2 or r8-r15) because the strip-equality rule only proves original lines intact; lifecycle cases cannot detect a surviving ENDED slot (guest key-off masks it; Phase 16 stale_state remains the cover); consumer keeps its own tick counter because a refused advance writes nothing to vs_advance_result; one input event per step (queue holds 16); sanitizer cost estimate ~+4.9 s (~39.3 s of 45 s). Builder net bytes: registry + prefix dispatch with shared LD constant and shorter docstring = 63,003 (-85). See 17-RESEARCH.md.
</corrections>
