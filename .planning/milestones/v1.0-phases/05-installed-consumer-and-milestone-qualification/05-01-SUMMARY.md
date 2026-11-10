---
phase: 05-installed-consumer-and-milestone-qualification
plan: "01"
status: complete
subsystem: packaging
tags: [c17, cmake, installed-consumer, qualification, sanitizers]
requires:
  - phase: 04-bounded-media-and-refusal-safe-lifecycle
    provides: Bounded native media and refusal-safe public contract
provides:
  - Relocatable static core/public-header CMake package
  - Independent direct/shared/media/refusal consumer and adversarial package controls
  - Bounded canonical evidence and exact milestone qualification
affects: [milestone-audit, future-playable-route-research]
tech-stack:
  added: []
  patterns: [relative CMake export, target sanitizer runtime requirements, copied external C17 consumer]
key-files:
  created: [cmake/VirtuaSaturnConfig.cmake.in, tests/installed/CMakeLists.txt, tests/installed/consumer.c, tests/installed_consumer.py, scripts/check.py, docs/qualification.md]
  modified: [CMakeLists.txt, scripts/check.sh, README.md, docs/libfuturo-fit.md]
key-decisions:
  - Qualify Unix Makefiles explicitly because compile/link input probes are generator-specific; other generators remain untested.
  - Preserve exact built and installed archive identities separately because macOS installation runs ranlib on the copy.
  - Native package proof does not resolve current LibFuturo source, rights, hardware, playability or release choices.
requirements-completed: [PKG-01, PKG-02, QUAL-01, QUAL-02]
duration: 18min
completed: 2026-11-10
actuals:
  tokens: 15323
  tasks: 3
  commits: 5
commits: 5
plan_head_before: eec14fad2abbc312f30d341112e75b25d8841b5f
plan_head_after: cec34ed9b97f592b26b870c5378026fcaf4e3554
coverage:
  - deliverable: Relocated public package and independent diagnostic consumer
    human_judgment: false
    verification:
      - {kind: command, ref: './scripts/check.sh', status: pass}
      - {kind: command, ref: './scripts/check.sh --sanitize', status: pass}
  - deliverable: Bounded canonical stage and individual test evidence
    human_judgment: false
    verification:
      - {kind: command, ref: './scripts/check.sh', status: pass}
      - {kind: command, ref: './scripts/check.sh --sanitize', status: pass}
  - deliverable: Requirement, source, rights and qualification report
    human_judgment: true
    rationale: Executor performed semantic source/result/rights review; final current-state verifier must reconcile claims. No owner UAT is needed for observable local behavior.
---

# Phase 5 Plan 1: Installed Consumer and Milestone Qualification Summary

Relocated static C package executes independent direct/shared diagnostics, authored media and refusal checks through installed artifacts, with real failure controls and bounded native/sanitizer evidence.

## Accomplishments

- Installed archive, public header and prefix-relative namespaced CMake config/export only; no version file, dependency or core/header runtime change.
- Copied public-only consumer builds and runs outside checkout/core build roots after moving the install prefix. Actual imported and compile/link paths are checked, old prefix is absent, and package lookup has no default/registry fallback.
- Literal direct completion requires 19 dispatches and five expected words. Shared completion requires 20 timestamps, 27 attempts, one guest-data SCU transfer and both contexts waiting. Copied schedules, partition/whole equality, peers, native sector ownership/lifecycle and typed persistence/refusal storage are exercised.
- Actual separately missing config/archive/header controls fail fresh external configure/build; wrong expected guest value executes the real diagnostic and exits nonzero under NDEBUG. Failed/missing child and private-output controls preserve bounded omission policy.
- Canonical wrapper configures/builds/tests once, validates every original named CTest plus installed_consumer once, records actual tools/generator/artifacts/stages, and rejects missing/failed/skipped evidence. No nested core build.
- Public qualification maps all 24 requirements individually to durable source/test/doc links with source/artifact identities, measured costs and exact limits. Native LibFuturo evidence is refreshed while every current external field remains unknown.

## Verification and TDD evidence

Task 1 RED: `build/05-01-red.json` records a real fresh copied restricted CMake package lookup. The unittest assertion expected successful lookup and observed CMake refusal because no installed config existed. The target ran and failed on the planned boundary, not a missing harness/source or tool launch error. Installed `tdd-red-evidence` returned `RED_EVIDENCE_OK`. GREEN added install/export and direct public proof. The tracer was exercised end-to-end again before expansion.

Task 2 RED: `build/05-01-task2-red.json` ran the actual successful installed direct consumer, then failed its assertion because a shared 20-timestamp observation was absent. The classifier returned `RED_EVIDENCE_OK`. GREEN added shared/media/persistence and actual failure controls. No unnecessary refactor commit was made.

Both full canonical commands passed after final code changes and generator refinement. Final measurements:

| Mode | Configure | Build | CTest | Whole check | Installed subtotal (within CTest) |
|---|---:|---:|---:|---:|---:|
| Native | 0.482381s | 0.336736s | 5.109795s | 5.956671s | 1.989903s |
| ASan/UBSan | 0.433704s | 0.340858s | 9.061211s | 9.858806s | 2.478793s |

Observed Darwin 25.6.0 arm64, AppleClang 21.0.0.21000101, CMake/CTest 4.4.3, Python 3.14.4, Unix Makefiles; C17 Debug core and Release/NDEBUG consumer. Native export has no sanitizer options; sanitizer imported target carries its required final-link runtime without consumer compensation. Individual tests and controls passed in both modes. Unknown arguments and excess arguments retain exit 2.

Final normalized records are `build/native/check-evidence.json`, `build/sanitize/check-evidence.json` and the corresponding `installed-consumer.json`. Installed JSON hashes are respectively `5057c1d5b33bc34bb98849477218bc957322b209b7c748b1e508a2ef23984a09` and `ecfb3b6cc6ea60192e5938963c64838f581c860795600ac8e0fc6b6577ba88d6`. Public [qualification](../../../../docs/qualification.md) records exact built/installed archive, header and consumer identities. All recorded source/fixture identities match final committed code; both reports omit checkout/private paths. All 59 local public Markdown links resolve. These structural checks supplement semantic review rather than substituting prose keywords for correctness.

## Task commits

- `127296a` — RED restricted installed package consumer.
- `ab7d8f0` — Task 1 installed direct tracer.
- `5c25cb8` — Task 2 shared/media/persistence and real controls.
- `b51e4e4` — Task 3 bounded canonical wrapper and exact qualification.
- `cec34ed` — Review refinement: qualified generator, bounded report reads and refreshed final evidence.

The five-commit count is measured from the persisted plan ledger. Realized diff cost is 61,291 characters / 4, rounded up to 15,323 estimated tokens, on the plan estimate's scale. Duration covers the first RED commit at 07:01:43 UTC through final result recording at 07:19:07 UTC; initial context reading is excluded. Ten source/test/doc files changed.

## Deviations from Plan

**[Rule 1 - Evidence correctness] Explicit generator qualification.** Scoped review found that required compile/link probes depend on Makefile artifacts. Both canonical and fresh external/control configures now select Unix Makefiles, actual cache generators are recorded, conflicting core caches fail with a normalized typed reason without deletion, and other generators remain untested. This narrows the claim to observed evidence; it adds no dependency, framework or core behavior. Final native/sanitizer checks passed after the fix (`cec34ed`).

During implementation, an empty optional CTest argument was replaced by an explicit conditional list before the tracer passed, and compile-command export was moved before target creation during Task 2 review. Both are corrected implementation details, with subsequent real installed checks in both modes. No authentication gate, dependency install, skipped verification, known stub or unresolved current-scope defect remains.

## Evidence limits and review disposition

Historical phase source/test coverage was compared against final sources. Core/header/API/original tests are unchanged since media closeout; shared runner/fixture/harness are unchanged since shared closeout. Earlier aggregate covered digests changed with later extensions and are not represented as current. Fresh final checks and source fingerprints support still-true behavior; unchanged historical semantic review retains its original scope. Scoped overlap review identified and corrected CMake ordering/generator evidence issues. Final whole-requirement reconciliation remains the orchestrator's verifier responsibility.

Synthetic ticks/timestamps and developer-check timings are not hardware or emulation performance. VRAM bytes are not frames; authored native media is not guest CD. Waiting-only SLEEP/PC semantics must be revisited before interrupt resume. No full SCU MMIO/arbitration, SMPC, firmware/retail/disc boot, rendering/audio, durable backup/snapshot format, broad host support or hardware accuracy is qualified. LibFuturo source/revision and adoption remain unknown/blocked. Jo Engine/Yaul/original-route material is conditional primary-source research only; no candidate content/toolchain/license was adopted, fetched or built. Publication, license/visibility/version/tag/release/hosted CI, protected content and hardware stops remain intact.

## Final-state bookkeeping

After scoped execution/review, the orchestrator restores temporary executor/verifier model routing under `.planning/EXECUTION-ROUTING.md` before another milestone. This executor did not edit routing/config or phase transition/verification reports. Routing is orchestration, never emulator input or a changed gate. The final current-state verifier reconciles all requirements with final native/installed evidence and reports unresolved gaps plainly; it should not rerun completed plans or duplicate unchanged whole reviews. No user action is needed for local completion.

## Self-Check: PASSED

All ten task files and this summary exist. All five listed commits are ancestors of the recorded plan head, the source identity checks match both final reports, no tracked file was deleted, and no task-generated untracked files remain. The metadata completion commit follows separately.
