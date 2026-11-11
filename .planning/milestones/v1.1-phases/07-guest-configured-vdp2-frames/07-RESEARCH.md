# Phase 7 Research Synthesis

The source gate is resolved for the exact admitted NBG0 tuple in
[07-ADVERSARIAL.md](07-ADVERSARIAL.md), which is authoritative over the
preliminary [VDP2 research](07-VDP2-RESEARCH.md). The independent check confirmed
unsplit VRAM-A, 512×256 RGB555, cycle allocation and base/priority; it corrected
the preliminary omission of unit coordinate increments and the blanket VRAM
byte-access claim. Hardware VRAM supports byte/word/long, while this profile's
word/long-only admission is an explicit scope restriction.

Use the existing generic decoder/bus and copied API seams mapped in
[07-PATTERNS.md](07-PATTERNS.md). Keep instruction fetch restricted to RAM,
validate complete word/long operands before mutation, and separate writable
register fields from the renderer's exact admitted configuration. Source review
establishes the intended contract; literal public pixel tests observe the code.

## Validation Architecture

[07-VALIDATION.md](07-VALIDATION.md) and the two executable plans define the
guest-authored, public and installed observations. No frontend exists in this
phase, and no hardware timing/scanout claim or owner UAT is required. The
1024-attempt publication boundary is deterministic profile policy. No new
dependency, protected content, hardware access or publication is needed.
