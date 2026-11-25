# Roadmap: VirtuaSaturn

## Completed local engineering milestones

- **v1.2 Guest-driven VDP1 graphics and play** — Phases 11–14, complete 2026-11-11. [Archive](milestones/v1.2-ROADMAP.md) · [Audit](milestones/v1.2-MILESTONE-AUDIT.md)
- **v1.1 Rights-cleared playable Saturn route** — Phases 6–10, complete 2026-11-10. [Archive](milestones/v1.1-ROADMAP.md)
- **v1.0 Diagnostic Proof** — Phases 1–5, complete 2026-11-10. [Archive](milestones/v1.0-ROADMAP.md)

Broader goals remain in [PROJECT.md](PROJECT.md); existing authority and qualification stops remain in [AUTONOMY.md](AUTONOMY.md). Local completion is not a software release or publication.

## v1.3 — Guest-driven SCSP audio

Active milestone, started 2026-11-23. Owner selected the Audio route from four researched candidates ([route research](research/v1.3-scope/), candidate [AUDIO.md](research/v1.3-scope/AUDIO.md)). Deliver a bounded, deterministic raw-audio path: an original SH-2 guest programs SCSP PCM slots through the main-side window with no 68000 sound CPU, the core produces stereo S16 frames into a bounded FIFO with a consuming copy-out API, and the original graphics game gains guest-owned sound cues. Profiles 1–4 stay unchanged. v1.3 is a local engineering identifier, not a software release.

The 15 [requirements](REQUIREMENTS.md) (AUD-01..15) map to Phases 15–18. The sequence follows the candidate research: the stream seam, reference oracle and source/policy record come before the engine, so wrong-expectation controls exist before behavior does.

## Phases

- [x] **Phase 15: Audio profile, stream seam and oracle provenance** - Discoverable profile 5 audio contract, partition-invariant consuming drain, source-vs-policy record and a core-independent reference oracle for an original diagnostic. (completed 2026-11-23)
- [x] **Phase 16: SCSP PCM slot engine** - Guest-programmed sound RAM and slot registers produce bounded PCM playback, pitch, level and saturating mix, with typed faults for unsupported features. (completed 2026-11-25)
- [x] **Phase 17: Original audible guest and headless proof** - Guest-owned game sound cues with chunk-invariant audio/video/semantic results and sensitive headless WAV/digest evidence. (completed 2026-11-25)
- [x] **Phase 18: Installed and host playback qualification** - Packaged-consumer audio proof, background-safe offline host rendering and native/sanitizer acceptance. (completed 2026-11-25)

## Phase Details

### Phase 15: Audio profile, stream seam and oracle provenance

**Goal**: Public consumers can discover the profile 5 audio contract and drain a deterministic, partition-invariant frame stream, and independently authored expected audio exists for an original diagnostic before any SCSP behavior is implemented.
**Depends on**: Phase 14 (completed v1.2)
**Requirements**: AUD-01, AUD-02, AUD-03, AUD-15
**Success Criteria** (what must be TRUE):
  1. A public consumer obtains profile 5 identity, S16 stereo format, the exact ticks-per-frame cadence labeled as synthetic policy, FIFO capacity, per-call frame bound and unavailable features; an executable preservation table shows profiles 1–4 metadata and behavior unchanged.
  2. Across regular, tiny and irregular advance partitions, the consuming drain returns exactly floor(ticks/cadence) frames in total; null, overlapping, short-capacity and would-overflow requests are refused with machine state and caller buffers unchanged, and an advance that could overflow the FIFO is refused before it starts.
  3. A developer builds the original SH-2 audio diagnostic from recorded source and a provenance manifest; its waveform tables regenerate from a stated formula, and a reference generator that never imports the core emits the expected frame vectors that Phase 16 turns on.
  4. A single numeric-behavior record classifies every SCSP behavior the slice uses (pitch, level, pan, envelope, interpolation) as source-backed, citing the primary text or scanned figure consulted, or as explicit model policy. Claims beyond relative gain, period, loop position and silence appear only where a source supports them.

**Plans**: 5/5 plans complete

Plans:
- [x] 15-01-PLAN.md — Tracer: profile 5 discoverable, SCSP TU, consuming drain, preflight, full public C contract (wave 1)
- [x] 15-05-PLAN.md — Single profile-4 graphics predicate (profile 5 inherits profile 4) and deliberate preservation-test edits (wave 2)
- [x] 15-02-PLAN.md — AUD-15 numeric-behavior record and preservation map (docs/audio-profile.md) plus api-contract/libfuturo-fit/qualification deltas (wave 2)
- [x] 15-03-PLAN.md — Original SH-2 audio diagnostic, integer-formula tables, core-independent oracle vectors, builder admission and fixture target (wave 3)
- [x] 15-04-PLAN.md — audio_profile_contract runner with oracle/provenance/record controls; full headless, registry sync and sanitizer gates (wave 4)

Phase 15 research resolves the source questions the engine depends on: the main-CPU access-width conflict (p03_10 word-only vs p01_10 word/long), behavior before the post-reset 0x0200 write to 0x25B00400, whether slots run with the 68000 held in reset, the admitted register subset and the cadence value. Re-read primary sources; the candidate file is not a source of record. Put SCSP in its own translation unit rather than growing `core.c`. Add audio format values without renumbering existing ordinals.

### Phase 16: SCSP PCM slot engine

**Goal**: Guest code produces bounded PCM playback through admitted sound RAM and slot registers, and every behavior that is out of scope or unsupported produces a deterministic typed fault instead of partial output.
**Depends on**: Phase 15
**Requirements**: AUD-04, AUD-05, AUD-06, AUD-07, AUD-08
**Success Criteria** (what must be TRUE):
  1. Guest word accesses reach the 512 KiB sound RAM and admitted SCSP registers; byte, long, odd and unadmitted accesses produce the typed guest faults listed in a literal table; write-only registers read as zero; reset/reload clears sound RAM, registers and the FIFO, and a stale-state control confirms it.
  2. Diagnostic slots using key on/off, start address, loop start/end, 8/16-bit PCM and loop-off/normal-loop modes produce output index sequences equal to hand-written expectations, including wrap and stop at loop end.
  3. At octave/fraction zero, pitch advances one source sample per frame, and each non-negative octave advances an exact integer step. Fractional and negative-octave rates either stay within a stated tolerance of an ideal linear reference or produce a typed unsupported fault, measured by period against the manual's pitch examples.
  4. Total-level bit weights and master-volume endpoints match ratio vectors, 32-slot mixing saturates rather than wrapping per clip vectors, and idle slots yield counted zero frames that consumers can tell apart from unavailable output.
  5. Active FM, LFO, noise, alternate/reverse loops, DSP, DMA, timers, interrupt enables and SNDON/sound-CPU release each give a typed fault and publish no partial frame; mutation controls show that each fault check detects its target.

**Plans**: 7/7 plans complete

Plans:
- [x] 16-01-PLAN.md — Tracer: guest SCSP init, sample stores and one KYONEX drain exact frames; four appended fault kinds, literal fault table, read-back, host read, SNDON, gated reset and stale-state control (wave 1)
- [x] 16-02-PLAN.md — Record corrections first: 0x18 slot stride, re-read provenance label, mix_saturation model policy, Phase 16 policy rows, literal fault table and SC4 TL statement, runner pins (wave 1)
- [x] 16-03-PLAN.md — Complete KYONEX validator and test-only skip mask, narrowed KYONEX state machine, latched gains/pitch, key-off, saturating mix, busy-on-PLAYING, mask 0x3ffe (wave 2)
- [x] 16-04-PLAN.md — Diagnostic vector on: oracle trunc_div, active statuses, manifest/admission lockstep, image player, three-schedule execution with sensitivity control, keyon_frame/loop_end confirmation (wave 3)
- [x] 16-05-PLAN.md — AUD-08 feature matrix, no-partial-frame assertions, per-check mutation controls and paired store-time programs; serialized after 16-04, which shares its worktree (wave 4)
- [x] 16-06-PLAN.md — Second core-independent oracle and script player for the remaining index, period, ratio, clip and key-timing vectors; audio_slot_contract CTest (wave 5)
- [x] 16-07-PLAN.md — check.py REQUIRED and identities, API/profile/qualification deltas, headless, registry-sync and timed sanitizer gates, VALIDATION sign-off (wave 6)

TL bits 0-3 are explicit typed faults, not weighted, and bits 4-7 are exact shifts; SC4 "total-level bit weights" is met by bits 4-7 plus those faults (16-CONTEXT.md, 16-02). AUD-06 is verified as step ratios and the admitted Table 4.13 examples, not absolute frequency in Hz.

### Phase 17: Original audible guest and headless proof

**Goal**: The original graphics game plays guest-owned sound cues, and its audio is reproducible, partition-invariant and verified headlessly with sensitive negative controls.
**Depends on**: Phase 16
**Requirements**: AUD-09, AUD-10, AUD-11
**Success Criteria** (what must be TRUE):
  1. Guest code drives collect, win and replay cues with no host synthesis, and raw-audio vectors at named checkpoints match literal expectations; a digest or non-silent buffer alone is not accepted.
  2. Diagnostic cues are absent from gameplay, and the engine plays them without recognizing a particular fixture.
  3. Equal logical input schedules produce equal audio, video and semantic results under regular and irregular advance partitions; reset/reload during or after a cue leaves no stale sound state.
  4. A headless runner/consumer writes WAV and digest output, and the wrong-sample, truncation, FIFO-full and silent-guest controls each fail.

**Plans**: 6/6 plans complete

Plans:
- [x] 17-01-PLAN.md — Tracer: forked guest with five AUDIO hunks, cue oracle and literal vectors, admission module via the builder hook (net-zero bytes), public-API consumer and runner matching every cue window (wave 1)
- [x] 17-02-PLAN.md — Hunk digests and register lint, named admission controls, game oracle self-check and the audio_oracle_self_check CTest closing Phase 16 IN-04 (wave 2)
- [x] 17-03-PLAN.md — Irregular partition, video/work capture, independent WAV/digest recompute, v1.2 preservation on profiles 4 and 5, four exact-code controls (wave 3)
- [x] 17-04-PLAN.md — Reset/reload during and after a cue; diagnostic absence, patched-table recognition run and host-scripted register replay, scripted preempt, src lint (wave 4)
- [x] 17-05-PLAN.md — Docs, check.py REQUIRED/identities, headless, registry-sync, timed sanitizer and protected-path gates, VALIDATION sign-off (wave 5)
- [x] 17-06-PLAN.md — Gap closure: audio_fault_contract `slot_state_cleared` (reset and load clear ENDED and PLAYING slot-internal state, with skip-clear controls and scratch mutations); corrected stale_state cover and generated-SH-2-program replay wording in the docs and runner (wave 6)

The in-guest preempt pair is replaced by retrigger-after-ENDED plus a scripted preempt control (17-RESEARCH.md C1); vectors are onset-relative with a pinned, bounded onset.

### Phase 18: Installed and host playback qualification

**Goal**: Independent packaged consumers reproduce the audio expectations, the native host plays the FIFO through a background-safe offline path, and canonical checks accept the new route without weakening prior coverage.
**Depends on**: Phase 17
**Requirements**: AUD-12, AUD-13, AUD-14
**Success Criteria** (what must be TRUE):
  1. One installed/relocated public consumer reproduces the stream and game-audio expectations against the packaged canonical core, reusing the existing package and process controls without duplicate setup.
  2. Automated AppKit host runs drain the FIFO into offline rendering with no speaker output and no focus change. Rendered frames equal produced frames, underruns and overruns are counted, and live speaker playback stays owner-optional.
  3. Native and sanitizer canonical checks pass under unchanged time limits, consolidating duplicate work where needed and never raising a bound without a measured reason; stage costs and coverage dispositions are retained.
  4. Qualification records state that speaker audibility, hardware accuracy and sound-CPU behavior remain unobserved.

**Plans**: 8/8 plans complete

Plans:
- [x] 18-01-PLAN.md — Tracer: header-only host audio sink, counters/controls/text table, headless sink contract (wave 1)
- [x] 18-02-PLAN.md — CTest lock groups (incl. shared AppKit-process lock), lock drift control and probe, AppKit-OFF headless serial vs parallel measurement and chosen N (wave 2)
- [x] 18-03-PLAN.md — Compact installed audio consumer with literals and controls, dev target, literal drift control (wave 3)
- [x] 18-04-PLAN.md — AppKit host profile-5 wiring: drain per advance, offline AVAudioEngine render, scope text, refused live switch, copy closure and measured cap (wave 4)
- [x] 18-05-PLAN.md — AppKit offline-render host test and runner, source-bound preflight, native N-a (wave 5)
- [x] 18-06-PLAN.md — Audio consumer in the installed route, digest tie validator, offline evidence contracts, serial native N-b (wave 6)
- [x] 18-07-PLAN.md — check.py REQUIRED/-j/cost record, docs record rows, native N-c and N-d canonical checks with retained records (wave 7)
- [x] 18-08-PLAN.md — Retained v1.3 evidence copy, qualification delta with the unobserved list, VALIDATION sign-off (wave 8)
**UI hint**: yes

Host status text must stay accurate per profile. The current "silent" host label must not appear for profile 5, and must not change for profiles 1–4.

## Rolling priorities

Researched recommendations, not commitments; each milestone is rescoped per the [scoping protocol](wiki/milestone-scoping-protocol.md) and needs owner approval. Detail, ratings and change triggers: [wiki/rolling-priorities.md](wiki/rolling-priorities.md).

- **Now:** v1.3 SCSP PCM audio (Phases 15–18).
- **Near:** v1.4 machine fidelity thin slice (SH-2 ISA completeness, interrupts/exceptions, minimal SCU interrupt controller); v1.5 indexed-color graphics (CRAM, palette sprites, command-list control). May swap.
- **Mid:** 68000 sound CPU and driver-style audio; VDP2 second plane/rotation, SCU DMA, timing model; boot/media Tier 0 (authored disc, area code, open HLE boot).
- **Long / owner-gated:** guest-visible CD block and backup memory; retail boot, compatibility, other hosts, hardware timing, LibFuturo adoption, license/publication/release.

## Execution and Verification Constraints

- Background launch is standing policy. Automated runs never play through speakers or take focus; offline rendering is the automated playback path, and a timeout never authorizes activation. Phases 15–17 use headless checks.
- Preserve profiles 1–4 IDs, fixture behavior and existing refusal/accounting contracts. Keep one canonical deterministic machine separate from host clocks, audio devices, threads, resampling and pacing. Add no runtime dependency to the core; host playback may use a macOS system framework only.
- Cadence is explicit synthetic policy (ticks are attempted SH-2 dispatches), not 44.1 kHz hardware timing. Later interrupt/timing work may invalidate recorded vectors. Each audio outcome needs its named independent oracle; a digest or non-silent buffer alone never satisfies one.
- Use only original script-generated waveforms. No Sega Sound Driver, SDK sound data, BIOS or retail audio; cite manuals and do not reproduce them. Excluded from this milestone: 68000 execution, SNDON, SCSP DSP/FM/LFO/noise, DMA/timers/interrupts, exact EG curves, the 18-bit DAC and hardware timing.
- Automate verification at the earliest component, seam, guest, installed and smoke boundaries; no routine human UAT is expected. Existing rights, hardware, paid-service, license/visibility/publication/release and exhausted diagnostic-budget stops remain in [AUTONOMY.md](AUTONOMY.md).

## Progress

Execution order: 15 → 16 → 17 → 18.

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 15. Audio profile, stream seam and oracle provenance | 5/5 | Complete    | 2026-11-23 |
| 16. SCSP PCM slot engine | 7/7 | Complete    | 2026-11-25 |
| 17. Original audible guest and headless proof | 6/6 | Complete    | 2026-11-25 |
| 18. Installed and host playback qualification | 8/8 | Complete    | 2026-11-25 |

**Coverage:** 15/15 requirements mapped exactly once; no orphaned or duplicate mappings.
