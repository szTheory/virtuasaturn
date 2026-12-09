# Phase 19: Safe verification floor - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-01
**Phase:** 19-safe-verification-floor
**Areas discussed:** none asked; every question was reversible or already settled by the 2026-12-01 owner approvals and the approved requirements

## Decided autonomously

[auto] [Headless check] — Q: "How is the headless check invoked?" → Selected: "check.sh --headless with --sanitize variant" (reversible technical — decided autonomously: local flag handling)
[auto] [Headless check] — Q: "What does a bare command do on macOS?" → Selected: "Exit non-zero before configuring, naming both flags" (reversible technical — decided autonomously: few lines; follows VER-02, flagged because the owner option label said 'Headless default')
[auto] [Headless check] — Q: "How is the selection defined?" → Selected: "Explicit allowlist verified against ctest json-v1" (reversible technical — decided autonomously: local check logic)
[auto] [Headless check] — Q: "Where does its evidence go?" → Selected: "Separate trees, distinct non-canonical record" (reversible technical — decided autonomously: internal record)
[auto] [Headless check] — Q: "What happens under high load?" → Selected: "Serial above CPU count" (reversible technical — decided autonomously: one threshold)
[auto] [Sanitizers] — Q: "How does a sanitizer report fail a run?" → Selected: "No-recover, failure pattern, runner gates, must-fail control" (reversible technical — decided autonomously: build settings)
[auto] [Sanitizers] — Q: "What if existing undefined behavior surfaces?" → Selected: "Fix preserving behavior; ask if guest-visible" (reversible technical — decided autonomously: ordinary fix)
[auto] [Host record] — Q: "How are WR-02, WR-03 and IN-04 closed?" → Selected: "Assertions with mutations and a registered self-test" (reversible technical — decided autonomously: test-only)
[auto] [Size headroom] — Q: "How is installed-copy headroom restored?" → Selected: "Split helpers, no raised bound" (reversible technical — decided autonomously: file layout)
[auto] [Size headroom] — Q: "How is builder headroom restored?" → Selected: "Move fixture dispatch to admission modules" (reversible technical — decided autonomously: file layout)
[auto] [Installed route] — Q: "How does it run headlessly?" → Selected: "Additive no-native mode, non-canonical evidence" (reversible technical — decided autonomously: additive mode)
[auto] [Audits] — Q: "How are Phases 15–18 audited?" → Selected: "Independent auditor, additive SECURITY.md" (reversible technical — decided autonomously: additive records)
[auto] [VDP2 recheck] — Q: "What does the recheck change?" → Selected: "Record only; profiles 3–5 unchanged" (reversible technical — decided autonomously: documentation)
