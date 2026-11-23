# Phase 15: Audio profile, stream seam and oracle provenance - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-11-23
**Phase:** 15-audio-profile-stream-seam-and-oracle-provenance
**Areas discussed:** Profile and public API contract, Sound model policy, Provenance/oracle/code layout

---

## Method

Three bounded research subagents ran in parallel (source access/reset/registers; numeric policy and cadence; codebase scout). Outputs: 15-DISCUSS-source-access.md, 15-DISCUSS-numeric-policy.md; the scout report was consumed inline. An adversarial pass (strongest arguments against) is recorded in CONTEXT.md specifics.

No question was put to the owner. Costly public-API items were recorded as recommended defaults rather than prompted because AUTONOMY.md delegates reversible, evidence-supported recommendations for this milestone without repeated acknowledgment, and the API is experimental with no stable ABI or release; each is tagged costly with its dependent system.

## Profile and public API contract

| Option | Description | Selected |
|--------|-------------|----------|
| Extend vs_audio_capability + new profile-info getter | Reuse stub fields; add FIFO capacity, per-call bound, unavailable features | ✓ |
| Repurpose capability only | Cram FIFO fields into the stub; breaks zero semantics | |
| Partial drain on short capacity | Return what fits | |
| All-or-nothing drain, LIMIT_EXCEEDED on short capacity | Matches AUD-02 refusal wording | ✓ |
| Advance refuses with NOT_READY on would-overflow | Retry after drain; keeps LIMIT_EXCEEDED for tick cap | ✓ |
| Advance refuses with LIMIT_EXCEEDED | Conflates with permanent tick-cap refusal | |

## Cadence

| Option | Description | Selected |
|--------|-------------|----------|
| 649 / 650 | Looks derived from NTSC SH-2 clock; ticks are not cycles, invites false timing claim; 609 in the other clock mode | |
| 640 | Round, no derivation | |
| 512 | 8 frames per 4096-tick call exactly, shift/mask arithmetic, labeled policy | ✓ |

## Sound model policy

| Question | Choice | Alternatives rejected |
|----------|--------|-----------------------|
| Access width | Aligned 16-bit only; byte/odd/long fault | Admit long-word (order unknown) |
| Before 0x0200 write | Typed fault | Permit with defaults (reset values unstated) |
| 68000 held in reset | Inference, labeled documented-capability-only | Claim as source fact |
| Pitch | OCT>=0, FNS=0 only; else fault | Truncating-phase policy (deviates from source first-order interpolation) |
| Envelope | Source-compatible stub or SDIR=1; else fault | Invent rate tables |
| MVOL | 0 and Fh only | Guess steps |

## Provenance, oracle and layout

| Question | Choice |
|----------|--------|
| SCSP location | separate src/scsp.c (idle frames until Phase 16) |
| Oracle | Python stdlib, never imports core, cadence parameter, wrong-vector control |
| Waveforms | Integer-only square/triangle from a stated formula |

## Decided autonomously

[auto] [Verification] — Q: "CTest and runner names" → Selected: "one headless audio_profile_contract plus oracle/provenance runner, listed in check.py" (reversible technical — list edit)
[auto] [Docs] — Q: "numeric record location" → Selected: "docs/audio-profile.md plus additive deltas" (reversible technical — documents only)
[auto] [Graphics] — Q: "graphics getter for profile 5" → Selected: "supported, audio_available=1" (reversible technical — test and data edit)
[auto] [Headless] — Q: "headless/host changes now" → Selected: "none" (reversible technical — scope boundary)
[auto] [Faults] — Q: "new fault kinds" → Selected: "append in Phase 16" (reversible technical — enum append, unused until then)
[auto] [Ordering] — Q: "frame generation ordering" → Selected: "after the tick's other device work, documented" (reversible technical — single function)

## Claude's Discretion

Symbol spellings, bit names, zero-capacity probe, diagnostic program details.

## Deferred Ideas

Fractional pitch, 68000/DSP/FM/LFO/DMA/timers/interrupts, scanned figure reading.
