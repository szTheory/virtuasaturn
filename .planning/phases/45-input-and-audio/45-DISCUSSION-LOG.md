# Phase 45: Input and audio - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-11
**Phase:** 45-input-and-audio
**Areas discussed:** Input mapping and scheduling, Audio submission, Capability honesty, Testing

---

## Input mapping and scheduling

| Option | Description | Selected |
|--------|-------------|----------|
| Standard Beetle/Yabause table | Saturn A→RetroPad B, B→A, X→Y, Y→X, C/Z/L/R to shoulders/triggers | ✓ |
| Literal letter mapping | Saturn A→RetroPad A; breaks muscle memory and autoconfig | |
| Per-button queries each run | One `retro_input_state` per button, simple and robust | ✓ |
| JOYPAD_MASK single call | One call, optional optimization | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** The research memo pins the mapping and the one-poll/one-event scheduling rule; duplicate timestamps and the 16-pending limit are handled by skipping when the tick did not advance.

---

## Audio submission

| Option | Description | Selected |
|--------|-------------|----------|
| Drain per chunk, submit once per run | 526 frames for a full run; early stops submit what exists | ✓ |
| Submit per chunk | More callback calls, same samples | |
| Drain once per run | Overflows the 256-frame FIFO mid-run | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** 269,312 / 512 = 526 exactly. No fabricated samples; batch preferred, per-sample fallback, discard if neither callback exists.

---

## Capability honesty

| Option | Description | Selected |
|--------|-------------|----------|
| Keep unsupported features false | serialize 0, memory NULL/0, cheats no-op, .info false | ✓ |
| Add save-state/rewind claims | Not implemented; would be fake | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** Phase 43/44 declarations already match; no new capability field invented.

---

## Testing

| Option | Description | Selected |
|--------|-------------|----------|
| Drive the demo and assert behavior | Left/Right, A, Start through the smoke test; 526 frames; 60 s run; WAV compare | ✓ |
| Assert only frame counts | Weaker; would not show input reached the guest | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** The WAV reference carries a 44.1 kHz label over synthetic samples; the comparison accounts for that label rather than assuming hardware audio.

---

## Decided autonomously

[auto] [Input] — Q: "Which RetroPad mapping?" → Selected: "Standard Beetle/Yabause Saturn table with A/B and X/Y swapped by design" (reversible technical — decided autonomously: wrapper table, local undo)
[auto] [Input] — Q: "How is input sampled and scheduled?" → Selected: "One poll per run, 13 per-button queries, one event at current total_ticks only when the tick advanced" (reversible technical — decided autonomously: wrapper code, local undo)
[auto] [Input] — Q: "What if scheduling is refused?" → Selected: "Report once, continue without input, never crash" (reversible technical — decided autonomously: wrapper error handling, local undo)
[auto] [Audio] — Q: "How are samples drained and submitted?" → Selected: "Drain after every chunk into a 526-frame buffer, submit once per run via batch" (reversible technical — decided autonomously: wrapper audio path, local undo)
[auto] [Audio] — Q: "What about early stops and missing callbacks?" → Selected: "Submit only produced frames; batch > sample > discard" (reversible technical — decided autonomously: wrapper audio path, local undo)
[auto] [Honesty] — Q: "Any new capability claims?" → Selected: "None; keep serialize/memory/cheat no-ops and the false .info flags" (reversible technical — decided autonomously: declarations, local undo)
[auto] [Tests] — Q: "How is input/audio proven?" → Selected: "Docker smoke drives the demo, asserts 526 frames/run, a 60-second no-underrun run and a WAV comparison" (reversible technical — decided autonomously: test recipe, local undo)

## Claude's Discretion

Helper layout, drain/submit loop shape, input bookkeeping, smoke-test assertion organization, and the WAV resampling comparison method.

## Deferred Ideas

None — discussion stayed within phase scope.
