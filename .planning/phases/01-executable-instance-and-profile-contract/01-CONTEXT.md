# Phase 1: Executable Instance and Profile Contract - Context

**Gathered:** 2026-11-09
**Status:** Ready for planning
**Selection mode:** Autonomous defaults within owner direction; these are not new owner decisions.

<domain>
## Phase Boundary

Deliver a portable C native lifecycle executable and truthful public instance/profile contract, isolated instances, unavailable A/V capability queries and a field-level LibFuturo fit report. No guest CPU execution, media implementation, retail boot, frontend, protected assets or hardware testing in this phase. Requirements: PROF-01, PROF-02, API-01, FIT-01, BUILD-01, CORE-01, OUT-01.
</domain>

<decisions>
## Implementation Decisions

### Profile honesty
- **D-01:** Use a named direct-diagnostic profile whose machine/revision assumptions, area, video timing, boot, media and peripheral dimensions remain separate. Unqualified dimensions are labeled unqualified. Retail IPL, firmware and disc boot are unavailable; do not claim a retail board or timing profile from lifecycle tests.

### Executable core boundary
- **D-02:** Portable C is owner direction. Validate C17, CMake and CTest recommendations against the available native macOS toolchain, keep runtime dependencies to the C library initially, and provide one canonical local check command.
- **D-03:** A static native core exposes opaque independent instances with create/reset/destroy and queryable state sufficient to verify reset/isolation. Host owns files, clocks, presentation, physical input and durable writes. No global mutable guest state or host callbacks during lifecycle operations.

### Truthful public contract
- **D-04:** Define lifecycle/profile, finite-time/input sampling, raw A/V, media/reset/eject/replace, backup/snapshot and typed-error/refusal behavior before public interface freeze. Distinguish implemented entry points from future contract descriptions. Unsupported operations must preserve specified guest state and caller outputs; unavailable A/V must never fabricate pixels or samples.

### LibFuturo evidence
- **D-05:** Record a field-level mapping for time, media/sector requests/swap, input, video, audio, backup and snapshots. Cite public current sources when accessible, label the bootstrap contract description dated and unverified for currentness, and leave adoption blocked if the current contract cannot be verified. No dependency or shared change is needed for native Phase 1.

### the agent's Discretion
- Concrete C names/layouts, allocation strategy, test mechanism, build script, error enumeration and documentation structure are reversible implementation choices.
- Select minimal observational state without exposing future CPU internals or inventing executed guest time. No published ABI promise.
</decisions>

<canonical_refs>
## Canonical References

- `AGENTS.md` — owner direction and privacy boundary, including portable C preference.
- `.planning/AUTONOMY.md` — routine delegated work and explicit owner stops.
- `.planning/PROJECT.md` — product/core value and open decisions.
- `.planning/REQUIREMENTS.md` — first milestone scope; Phase 1 requirements listed above.
- `.planning/ROADMAP.md` — Phase 1 goal and five acceptance criteria.
- `.planning/research/SUMMARY.md` — synthesis and uncertainty.
- `.planning/research/STACK.md` — C/build recommendations and primary sources.
- `.planning/research/ARCHITECTURE.md` — machine/host boundary and refused-operation semantics.
- `.planning/bootstrap/EMULATOR-DNA.md` — dated LibFuturo observations; not a current contract.

No external profile specification is selected; source-backed implementation research must label assumptions.
</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
No implementation, tests, build configuration or codebase map exists at kickoff. Planning/research records are the only reusable project assets.

### Established Patterns
Deterministic canonical machine and host ownership are settled direction. Do not copy sibling implementation or private context.

### Integration Points
The new public C header, static library and headless lifecycle smoke form the first executable seam. A later installed consumer will use that interface independently.
</code_context>

<specifics>
## Specific Ideas

Use an executable headless lifecycle proof as the walking skeleton; web routing, database, UI and deployment examples from generic templates do not apply to this C library. Preserve no-publication/no-license-selection stops. Native macOS first; unsupported hosts remain untested.
</specifics>

<deferred>
## Deferred Ideas

SH-2 execution and bounded guest time (Phase 2), dual CPU/SCU/input evidence (Phase 3), media lifecycle/backup refusals (Phase 4), full relocated installed consumer (Phase 5), playable content (next milestone). No new scope was added.
</deferred>

---
*Context gathered: 2026-11-09 in one autonomous pass.*
