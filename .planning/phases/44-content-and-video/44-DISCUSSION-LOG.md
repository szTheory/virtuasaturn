# Phase 44: Content and video - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-11
**Phase:** 44-content-and-video
**Areas discussed:** Content lifecycle, Frame advance and presentation, RGB565 conversion, Diagnostics, Testing

---

## Content lifecycle

| Option | Description | Selected |
|--------|-------------|----------|
| Create/load in `retro_load_game` | Instance created after admission; partial state destroyed on failure | ✓ |
| Lazy create on first `retro_run` | Defer instance creation to the first frame | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** The roadmap and research memo place profile-5 loading in `retro_load_game`; lazy creation would complicate failure reporting and reset semantics.

---

## Frame advance and presentation

| Option | Description | Selected |
|--------|-------------|----------|
| 65 x 4,096 + 3,072 chunks, drain FIFO | Exact 269,312 ticks; drain and discard audio until Phase 45 | ✓ |
| Smaller fixed chunk count | Fewer API calls but still bounded by 4,096 | |
| Stop at `VS_NOT_READY` | Would not reach the declared frame quantum | |

**User's choice:** Decided autonomously (reversible technical; necessary for profile 5).
**Notes:** Profile 5 refuses an advance when the 256-frame FIFO would overflow, so Phase 44 must drain; Phase 45 replaces the discard with batch submission.

---

## RGB565 conversion

| Option | Description | Selected |
|--------|-------------|----------|
| Research bit-replication formula | `r5<<11 \| ((g5<<1)\|(g5>>4))<<5 \| b5` | ✓ |
| Channel-scale by multiply/divide | Equivalent only at some values; slower | |
| XRGB8888 | Double bandwidth, not justified | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** The conversion stays in the wrapper; the machine's RGB555_BE contract and frame tests are untouched.

---

## Diagnostics

| Option | Description | Selected |
|--------|-------------|----------|
| `RETRO_ENVIRONMENT_SET_MESSAGE` | Consistent with Phase 43, no new dependency | ✓ |
| `RETRO_ENVIRONMENT_GET_LOG_INTERFACE` | More structured, new interface handling | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** Core log messages are treated as technical diagnostics, not product copy.

---

## Testing

| Option | Description | Selected |
|--------|-------------|----------|
| Independent reference in Docker smoke test | Derive expected RGB565 from RGB555 bytes separately | ✓ |
| Compare against the wrapper's own converter | Cannot fail on a shared bug | |

**User's choice:** Decided autonomously (reversible technical).
**Notes:** The macOS headless gate remains unchanged; all new behavior is asserted in the pinned Linux Docker smoke test.

---

## Decided autonomously

[auto] [Content] — Q: "Where is the profile-5 instance created and loaded?" → Selected: "In retro_load_game after admission; destroy partial state on failure" (reversible technical — decided autonomously: wrapper code, local undo)
[auto] [Content] — Q: "What does retro_reset reload?" → Selected: "The retained admitted image via load_direct; black frame plus message on refusal" (reversible technical — decided autonomously: wrapper behavior, local undo)
[auto] [Pacing] — Q: "How are 269,312 ticks advanced within the 4,096 cap?" → Selected: "65 x 4,096 + 3,072 loop" (reversible technical — decided autonomously: fixed arithmetic, local undo)
[auto] [Pacing] — Q: "How is the profile-5 audio FIFO kept from blocking video advance before Phase 45?" → Selected: "Drain and discard after each chunk; Phase 45 submits instead" (reversible technical — decided autonomously: wrapper-local, superseded next phase)
[auto] [Video] — Q: "How is one callback per run guaranteed with no new composition?" → Selected: "Keep and re-present the previous RGB565 buffer, black-initialized" (reversible technical — decided autonomously: wrapper-local, local undo)
[auto] [Video] — Q: "What conversion is used?" → Selected: "Research memo's RGB555_BE to RGB565 bit-replication formula" (reversible technical — decided autonomously: wrapper-local, local undo)
[auto] [Faults] — Q: "What happens on a guest fault?" → Selected: "Stop advancing, keep the last frame, report once, never crash" (reversible technical — decided autonomously: wrapper error handling, local undo)
[auto] [Diagnostics] — Q: "How are errors reported?" → Selected: "RETRO_ENVIRONMENT_SET_MESSAGE, as in Phase 43" (reversible technical — decided autonomously: wrapper diagnostics, local undo)
[auto] [Tests] — Q: "How is conversion proven?" → Selected: "Independent RGB565 reference in the Docker smoke test" (reversible technical — decided autonomously: test recipe, local undo)

## Claude's Discretion

Helper layout, drain-loop shape, static buffer sizing, message text, and smoke-test assertion organization.

## Deferred Ideas

None — discussion stayed within phase scope.
