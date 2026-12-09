# Phase 20: CPU seam and oracles - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-01
**Phase:** 20-cpu-seam-and-oracles
**Areas discussed:** Profile 6 public contract

---

## Profile 6 public contract

| Option | Description | Selected |
|--------|-------------|----------|
| Accept all (Recommended) | Enum VS_PROFILE_DIRECT_LOAD_SH2 = 6, name direct-load-sh2-provisional; reported via existing strings and graphics-profile fields, no new struct field | ✓ |
| Change Q1 | Different enum name or value | |
| Change Q2 | New public provisional field | |
| Discuss deeper | Talk through the contract | |

**User's choice:** Accept all
**Notes:** Alternatives considered: `VS_PROFILE_DIRECT_LOAD_ISA`; leaving 6 free; a new public `provisional` field.

---

## Decided autonomously

[auto] [CPU seam] — Q: "File split" → Selected: "src/sh2.c plus pure decoder behind an internal header; direct-call bus" (reversible technical — decided autonomously: internal files and symbols)
[auto] [CPU seam] — Q: "Dispatch style" → Selected: "switch on decoded form; no JIT, computed goto or committed table" (reversible technical — decided autonomously: local to one file)
[auto] [CPU seam] — Q: "Pre-change evidence" → Selected: "script-captured classification table and throughput digests, committed as text" (reversible technical — decided autonomously: records only)
[auto] [Oracles] — Q: "Decoder oracle" → Selected: "objdump -m sh2 sweep of 65,536 words with a mutation control" (reversible technical — decided autonomously: test-only code)
[auto] [Oracles] — Q: "Kernel layout" → Selected: "tests/kernels/ built by a script with the pinned compiler" (reversible technical — decided autonomously: test files only)
[auto] [Oracles] — Q: "Committed artifacts" → Selected: "sources, recipe and digests, not images" (reversible technical — decided autonomously: policy for files)
[auto] [Oracles] — Q: "Missing compiler" → Selected: "distinct incomplete exit code mapped to SKIPPED" (reversible technical — decided autonomously: test script only)
[auto] [Oracles] — Q: "Native expected results" → Selected: "host-compiled, non-recovering sanitizers" (reversible technical — decided autonomously: test code only)
[auto] [Oracles] — Q: "First failing run" → Selected: "recorded log before instructions exist" (reversible technical — decided autonomously: record only)
[auto] [Budget] — Q: "Go/no-go" → Selected: "measure against unchanged bounds at phase end" (reversible technical — decided autonomously: measurement only)
[auto] [Hygiene] — Q: "WR-01" → Selected: "fix in first plan with independent launch review before running" (reversible technical — decided autonomously: script change)

## Claude's Discretion

Internal names, plan count and ordering, classification-table record form.

## Deferred Ideas

None.
