# Phase5: Installed Consumer and Milestone Qualification - Context

**Gathered:** 2026-11-10
**Status:** Ready for planning
**Selection mode:** Owner-authorized autonomous reversible defaults for final current-milestone phase.

<domain>
## Phase Boundary
PKG-01/02 and QUAL-01/02: locally install/relocate the static C core, build/run a public-only consumer outside source/build trees, retain useful canonical checks and report exact current qualification/next-route research. No publication, license/software-version/release selection, protected content, hardware or new milestone execution.
</domain>

<decisions>
## Implementation Decisions
### Relocatable local package
- Install only core archive/public header/CMake config+export (and necessary source-level integration metadata), using relative install-interface/destinations and a namespaced imported target. No hard-coded source/build/old-prefix dependency, package version file or software release version is selected. Engineering milestonev1.0 is separate.
- For sanitizer-built static core, export the final-link runtime requirement through target usage requirements; native export has no sanitizer flags. Instrumented consumer may also inherit/enable compile instrumentation, but test-only hidden link fixes must not mask a broken installed target. No new runtime/package dependency beyond existing compiler sanitizer runtimes.
### Independent external consumer
- Copy an original public-only consumer source/CMake project into a fresh temporary directory outside repository and build roots; install to an old temp prefix, move it and remove the old prefix, then resolve ONLY relocated config/artifacts (NO_DEFAULT_PATH/registries disabled as needed).
- Consumer must exercise real lifecycle/isolation, bounded direct/shared guest semantics and typed refusal, shared input/SCU results, native media copy/lifecycle and unsupported persistence through installed public header/archive only. No internal header/private overflow setter or source-tree fixture dependency. Independent literal expected values/source recipe remain inspectable.
- Prove missing installed artifact/config/header cannot fall back to source/build and wrong expected guest result cannot pass. Observe imported include/archive paths and build inputs without publishing private paths. Installation/consumer build reuses existing built core, no duplicate core configure/build or package fetch.
### Canonical qualification automation
- Retain installed/relocated proof in existing CMake/CTest and `./scripts/check.sh`/`--sanitize`; Python stdlib temp/process tooling only, reuse bounded collection/normalized evidence where useful instead of a framework. Use finite operation/control/test deadlines, owned cleanup and no raw private path/child text in shareable reports.
- Record actually observed host/compiler/build modes and artifact/header/source identities; currently native macOSarm64/AppleClang21/CMake4.4.3/Python3.14.4 only. Every unrun host/compiler is untested, not supported by inference. Sanitizer-runtime success is separately observed.
- Measure configure/build/test/consumer critical path and avoid duplicate setup or speculative caches/concurrency/jobs. Hosted/publicCI is not authorized; no job/public artifact is required to complete local qualification.
### Evidence report and boundaries
- Provide an inspectable profile-scoped milestone report mapping all24 requirements to actual evidence, independent installed consumer, known gaps and change triggers. Distinguish synthetic guest time, CPU work, semantic results, native sector channel and unavailable rawA/V. Repeatability is not hardware accuracy.
- Refresh the project-owned native-evidence description in LibFuturo fit documentation. Current LibFuturo public source/revision remains unavailable: no invented compatibility, adoption or API-extension claim. The installed native consumer demonstrates only the native contract.
- Include primary-source next-playable-route research (conditional JoEngine/Yaul/original-source options), unresolved complete component/assets/toolchain/boot rights and concrete CPU/memory/device/input/rendering prerequisites. No dependency/content/boot/profile is adopted now; starting next milestone is a separate owner boundary.
- Current SLEEP waiting-only/PC change trigger, no interrupt resume, no real SCU programming/arbitration, SMPC/guestCD/retailboot/rendering/audio/durablebackup/snapshots and broadplatform/accuracy gaps remain explicit. Required hardware/rights evidence stays unavailable rather than human-UAT theater.
### Final-state bookkeeping
- Keep source API/no stableABI and flatdependencies. Restore temporary executor/verifier model overrides within this milestone before a new milestone; no gate/test toggles disabled.
- Final current-state verifier should reconcile previous phase covered reports against the final native/installed regression evidence and still-true requirements, without re-executing completed plans or duplicating unchanged whole reviews. Preserve historical evidence and compute fresh canonical fingerprints where relevant.
### the agent's Discretion
Namespace/target spelling, compact consumer layout, installed-harness decomposition, evidence schema/report paths and one/two vertical plans are reversible. Prefer one coherent three-task plan if it fits rather than administrative slices.
</decisions>

<code_context>
## Existing Code Insights
### Reusable Assets
Existing C17 static library/public header, CMake/CTest, native/sanitizer canonical script, original direct/shared fixtures, native media/persistence tests and bounded privacy-safe Python collector/classifier. No install/export exists yet.
### Established Patterns
Real public paths, independent expected literals, exact copied content, finite work, typed refusals and explicit unavailable outputs; no core files/clocks/callbacks.
### Integration Points
CMake relative install/export/config plus separate external consumer and bounded test harness. Qualification docs update observed facts, not core algorithms. Reuse existing source/manual evidence and current clean reviews; new package boundary deserves independent review.
</code_context>

<specifics>
## Specific Ideas
Official CMake/Clang facts are in05-PACKAGE-RESEARCH. Qualification/next-route research is separate. UI applicability: authoritative ui-plan-gate returnsblockfalse andhasFrontendEvidencefalse; frontendtrue is only vocabulary “public interface” in the criterion. This phase has no frontend or interactiveUI surface; no visual design work is scoped and no UI gate setting is disabled.
</specifics>

<deferred>
## Deferred Ideas
All next-milestone playable implementation, software release version, license, visibility/publication/channel, protected content and hardware. Current milestone audit/localcomplete/archive/cleanup follows this phase; do not start another milestone.
</deferred>
