# Phase 8 Research Synthesis

Use the minimal peripheral-only transaction and conditional standard-pad report
in [08-ADVERSARIAL.md](08-ADVERSARIAL.md), independently checked against the
primary sources linked in [08-SMPC-RESEARCH.md](08-SMPC-RESEARCH.md). The exact
source gate is resolved for this narrow protocol; it does not qualify hardware
timing, IRQ delivery or additional commands/peripherals.

The accepted model policy applies logical events before same-time CPU work,
latches buttons at command issue and completes one cumulative tick later before
CPU work, using the issue snapshot. Keep device reports and scheduling distinct
from the legacy diagnostic latch. The documented byte-wide odd register view is
the primary guest path; alias normalization is a separate bus admission choice.

## Validation Architecture

Reuse the canonical CTest/public/installed native and sanitizer seams. Add
independent all-button active-low report expectations, guest-owned memory/pixel
effects, press/hold/release/no-input, reset/unsupported/busy/invalid command
tests and chunk invariance. Source/provenance review remains manual semantic
reasoning; no owner UAT or new dependency is needed for this software scope.
