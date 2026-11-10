# Phase 10: Installed Playable-route Qualification - Context

**Gathered:** 2026-11-10
**Status:** Research decisions ready; final task paths require frozen Phase 9 sources

<domain>
## Phase Boundary
Complete CORE-07, PKG-03/04, RUN-05/06 and QUAL-03/04 through the actual
installed, relocated original-game/AppKit route and profile-scoped evidence.
</domain>

<decisions>
## Implementation Decisions
### One real installed route
- Extend the existing single Release install/relocate/public-consumer flow.
  Copy the production AppKit host/main, native integration and public game
  consumer sources through a closed manifest into an owned external source
  tree; build against relocated installed public headers/archive/metadata only.
- Reconcile the exact copy list and local includes against frozen Phase 9 code
  before locking implementation task paths. No private headers, internal symbols,
  registry/package fallback or source/build-tree include/fixture fallback.
- Reuse real header/library/package-metadata disappearance/restoration controls
  and actual compile/link-input checks; extend them to the native targets.
- Exercise the same production application/window/responder/view capture path
  as Phase 9, alongside independent public guest semantics and raw pixels.

### Bounded input and trustworthy failures
- Require bounded regular files for copied sources/resources and image input;
  reject symlinks/non-regular/FIFO input without blocking. Bound per-file and
  aggregate copy bytes, using actual frozen source sizes to justify limits.
- Reuse existing real process collection/deadline/reap and semantic/capture
  controls. Add only missing installed mechanisms, not parallel harnesses or
  duplicate package builds. Wrong expectations, absent input/frame, unsupported
  profile, fault, launch/timeout/crash/cleanup failure and required skips cannot pass.
- Preserve the existing 58-second canonical deadline. Measure the critical
  path and remove demonstrated duplicate work before proposing any new resource
  window, cache, concurrency or dependency.
- Keep reports portable: profile/build/content/event/time identities, independent
  guest/raw/capture predicates and exact software limits; no private paths,
  hostnames, protected content or fabricated hardware/rights claims.

### Final evidence and local closeout
- After the last code fix, run final canonical native/sanitizer checks once.
  Freeze their actual evidence, then regenerate stale earlier goal reports with
  scoped current-source observations and the real CLI fingerprint owner.
- Do not repeatedly overwrite common check reports between verifier fingerprints.
  Reuse stable current passed evidence through prose-only changes; never invent
  fingerprints, history or automated proof of semantic source/rights reasoning.
- Keep one authoritative qualification/provenance/API record per topic, linking
  each active requirement to observed evidence and independent code/security/
  coverage/UI dispositions. Preserve historical tables, measurements and identities.
- Complete the authorized local milestone audit/archive/cleanup after passed
  goals; do not start a new milestone or publish, tag, release, choose a license,
  access owner hardware/files or run hosted/public CI.

### the agent's Discretion
- Reversible copy manifest, helper organization and final evidence layout within
  these bounds. Routine local tests, fixes, commits and closeout are authorized.
</decisions>

<code_context>
## Existing Code Insights
### Reusable Assets
- Existing relocated package harness/CMake/public consumer, bounded process
  helpers, canonical report and Phase 9 production/native/public test sources.
### Established Patterns
- Explicit original image arguments, literal semantic/pixel oracles, immutable
  source identity, owned temporary trees and actual installed-input checks.
### Integration Points
- `10-ROUTE-RESEARCH.md` and `10-ADVERSARIAL.md` identify the source-freeze/copy
  admission delta; exact file paths are reconciled after Phase 9 implementation.
</code_context>

<specifics>
## Specific Ideas
Reuse the checked Phase 9 UI contract by reference. This phase changes packaging
and qualification, not the game's rules or native design. Physical keyboard,
monitor scanout, hardware timing and normal boot remain unobserved/outside scope.
</specifics>

<deferred>
## Deferred Ideas
New milestone scope, normal firmware/CD boot, broader machine/peripheral/host
support, hardware qualification, public license/visibility/publication/release.
</deferred>
