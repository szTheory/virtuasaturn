# Phase 32: Boundary, process brakes and determinism floor - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning
**Mode:** Auto-generated (infrastructure/boundary phase)

<domain>
## Phase Boundary

Close v1.6's owed audits and contract drift and land the process and determinism floor, so every later phase rests on a repeatable headless baseline with no graphics behavior change. This phase covers BOUND-01..06 only; it does not add indexed sprites, priority or clipping.

</domain>

<decisions>
## Implementation Decisions

### Approved scope (owner, 2026-12-09)
- Headless only. No native/AppKit work; `appkit_host.m` stays untouched; no native authority is requested.
- No time, size or tick bound raised: 300 s headless, 58 s canonical, 200,000-tick caps, 262,144 B installed cap with the 40,000 B guard (1,107 B slack, installed evidence pre-de-scoped).
- Profiles 1-7 behavior and digests preserved except deliberate identity/test-literal updates.
- The LibFuturo work is docs-only: refresh `docs/libfuturo-fit.md` from the current pinned header and record extension requests; no dependency, adapter or vendoring.
- Process brakes are part of this phase: short STATE digest with history archived (already done at milestone start), planning prose out of `covered_digest`, diagnosis-bounded retries, opaque run IDs, bookkeeping below 45% of milestone commits.

### Claude's Discretion
Implementation order and test mechanics are at Claude's discretion within the ROADMAP success criteria and the approved scope. Prefer cheap consistency checks before long suites; reuse existing harness patterns; do not invent a new framework.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `scripts/check.py` / `scripts/check.sh` headless gate and evidence records.
- `tests/qualification_evidence_contract.py` validator and its self-tests.
- `tests/tile_mutant_contract.py` copy-tree ladder (compile-failure control already present).
- `tests/profile6_mutant_contract.py` (needs the compile-failure control port).
- Existing digest/replay helpers in the phase and milestone evidence records.

### Established Patterns
- One canonical headless command; no bound raises; evidence is non-canonical.
- Profile-gated additive changes; preservation digests; typed refusals.
- Owed audits are recorded per phase under `.planning/milestones/v1.6-phases/`.

### Integration Points
- `docs/libfuturo-fit.md`, `docs/api-contract.md`, `docs/qualification.md`.
- `src/core.c` fault recording and `include/virtuasaturn/core.h` fault result.
- `scripts/check.py` required/headless sets, `CMakeLists.txt` registrations.
- `tests/launch_guard_scan.py` (self-test exists but is not gated).

</code_context>

<specifics>
## Specific Ideas

See `.planning/research/v1.7-scope/SUMMARY.md` (BOUND requirements), `.planning/wiki/cross-project-advice-2026-12.md` (adopted items), and `.planning/milestones/v1.6-MILESTONE-AUDIT.md` (owed debt).

</specifics>

<deferred>
## Deferred Ideas

Indexed sprites and priority (Phases 34-35), the full observability CLI/example route, LibFuturo adapter code, command-list control and 8bpp are out of scope here.

</deferred>
