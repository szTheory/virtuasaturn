# Requirements: VirtuaSaturn v1.3 Guest-driven SCSP audio

**Defined:** 2026-11-23
**Core Value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Scope source:** Owner selected the Audio route on 2026-11-23 from four researched candidates. Baseline outcomes derive from [AUDIO.md](research/v1.3-scope/AUDIO.md); route comparison in [research/v1.3-scope/](research/v1.3-scope/). Source facts must be re-read from primary documents at phase research; the candidate file is not a source of record.

## v1.3 Requirements

IDs are distinct from completed milestones. Each maps to one phase. A digest or non-silent buffer alone never satisfies an audio outcome; each needs the named independent oracle.

### Profile and stream seam

- [x] **AUD-01**: A public consumer identifies profile 5 (profile 4 plus SH-2-driven SCSP PCM), S16 stereo format, the exact ticks-per-frame cadence labeled as synthetic policy, FIFO capacity, per-call frame bound and unavailable features; profiles 1–4 metadata and behavior are unchanged per an executable preservation table.
- [x] **AUD-02**: A consuming audio drain call returns exactly floor(ticks/cadence) frames across any advance partition; refusals (null, overlap, short capacity, would-overflow) preserve machine state and caller buffers; advance preflight-refuses rather than stopping mid-call.
- [x] **AUD-03**: An original source-built SH-2 audio diagnostic has a provenance manifest; waveform tables are script-generated from a stated formula; expected frames are authored by a reference generator that never imports the core, before the engine exists.
- [x] **AUD-15**: Every SCSP numeric behavior used (pitch, level, pan, envelope, interpolation) is recorded as source-backed or explicit model policy, with the scanned primary figures consulted where the HTML text omits them; claims are limited to relative gain, period, loop position and silence unless source-backed.

### SCSP PCM slot engine

- [x] **AUD-04**: Guest word accesses reach 512 KiB sound RAM and admitted SCSP registers; byte/long/odd/unadmitted accesses give typed guest faults per a literal table; write-only reads return zero; reset/reload clears RAM, registers and the FIFO.
- [x] **AUD-05**: Key on/off, start address, loop start/end in samples, 8/16-bit PCM and loop-off/normal-loop behave per hand-written output index sequences, including wrap and stop at loop end.
- [x] **AUD-06**: Pitch advances one source sample per frame at octave/fraction zero, exact integer steps for non-negative octaves, and fractional or negative-octave rates are either within a stated tolerance of an ideal linear reference or typed unsupported; measured against the manual's pitch examples.
- [x] **AUD-07**: Total level bit weights, master volume endpoints and saturating 32-slot mixing behave per ratio and clip vectors; idle slots yield counted zero frames distinct from unavailable output.
- [x] **AUD-08**: Active unsupported features (FM, LFO, noise, alternate/reverse loops, DSP, DMA, timers, interrupt enables, SNDON/sound CPU release) give typed faults and publish no partial frame, with mutation controls.

### Original audible guest

- [x] **AUD-09**: An original guest-owned sound-cue path (collect, win, replay) is driven by guest code with no host synthesis; named-checkpoint raw-audio vectors are literal; diagnostic cues are absent from gameplay and work without fixture recognition.
- [x] **AUD-10**: Equal logical input schedules give equal audio, video and semantic results under regular and irregular advance partitions; reset/reload leaves no stale sound state.
- [x] **AUD-11**: A headless runner/consumer writes WAV and digest output; wrong-sample, truncation, FIFO-full and silent-guest controls fail sensitively.

### Qualification

- [x] **AUD-12**: One installed/relocated public consumer reproduces the stream and game-audio expectations against the packaged canonical core, reusing the existing package and process controls.
- [x] **AUD-13**: The AppKit host drains the FIFO to a playback path; automated runs render offline with no speaker output and no focus change; rendered frames equal produced frames with underrun/overrun counted; live speaker playback remains owner-optional.
- [x] **AUD-14**: Native and sanitizer canonical checks pass under unchanged time limits (consolidating duplicate work if needed, never raising a bound without a measured reason); qualification states that speaker audibility, hardware accuracy and sound-CPU behavior are unobserved; stage costs and dispositions are retained.

## Future Requirements

- 68000 sound CPU, SNDON and driver-style audio; SCSP DSP/effects, FM, LFO, noise, DMA, timers and interrupts; exact envelope curves and DAC behavior.
- Interrupt/timing foundations that audio-video sync depends on (see the machine-fidelity route).
- Indexed-color graphics, machine fidelity and boot/media routes remain researched candidates.

## Out of Scope

| Feature | Reason |
|---------|--------|
| 68000 core and sound driver | Separate toolchain/core decision; Sega Sound Driver and SDK audio are protected |
| Hardware timing, 44.1 kHz real-time sync claims | Ticks are instruction attempts; cadence is explicit policy only |
| Retail audio, firmware, protected samples | Explicit owner stops in AUTONOMY.md |
| Automatic speaker playback in tests | Background-first policy; offline rendering only |
| Non-macOS host audio, stable ABI, LibFuturo adoption, publication | Unqualified or owner-gated |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| AUD-01 | Phase 15 | Complete |
| AUD-02 | Phase 15 | Complete |
| AUD-03 | Phase 15 | Complete |
| AUD-15 | Phase 15 | Complete |
| AUD-04 | Phase 16 | Complete |
| AUD-05 | Phase 16 | Complete |
| AUD-06 | Phase 16 | Complete |
| AUD-07 | Phase 16 | Complete |
| AUD-08 | Phase 16 | Complete |
| AUD-09 | Phase 17 | Complete |
| AUD-10 | Phase 17 | Complete |
| AUD-11 | Phase 17 | Complete |
| AUD-12 | Phase 18 | Complete |
| AUD-13 | Phase 18 | Complete |
| AUD-14 | Phase 18 | Complete |

**Coverage:**
- v1.3 requirements: 15 total
- Mapped to phases: 15
- Unmapped: 0

---
*Requirements defined: 2026-11-23*
*Last updated: 2026-11-23 after roadmap creation (traceability filled)*
