---
phase: 03-shared-machine-interaction-evidence
plan: "02"
subsystem: interaction-evidence
tags: [C17, SH-2, Python, process-collection, provenance, sanitizer]
requires:
  - phase: 03-shared-machine-interaction-evidence
    provides: Shared diagnostic profile, two CPU contexts, input latch and source-time SCU transfer
provides:
  - Public interaction runner with complete semantic and synthetic work records
  - Original 152-byte fixture with pinned independent expectations and provenance
  - Three fresh-process repeatability and real bounded failure-classification evidence
affects: [media lifecycle, installed consumer, milestone qualification]
tech-stack:
  added: []
  patterns: [incremental capped pipe collection, isolated process groups, strict host admission, independent literals]
key-files:
  created:
    - tests/interaction_record.py
    - tests/fixtures/shared-interaction/program.s
    - tests/fixtures/shared-interaction/encode.py
    - tests/fixtures/shared-interaction/manifest.json
    - tests/fixtures/shared-interaction/README.md
    - .planning/phases/03-shared-machine-interaction-evidence/03-02-red.json
    - .planning/phases/03-shared-machine-interaction-evidence/03-02-provenance-red.json
    - .planning/phases/03-shared-machine-interaction-evidence/03-02-controls-red.json
    - .planning/phases/03-shared-machine-interaction-evidence/03-02-review-red.json
    - .planning/phases/03-shared-machine-interaction-evidence/03-02-host-review-red.json
  modified:
    - src/headless.c
    - CMakeLists.txt
    - README.md
    - docs/api-contract.md
key-decisions:
  - "Keep fixture identity admission in the host, allowing actual controlled guest faults through the public runner."
  - "Use one actual process classifier with bounded partial envelopes and nonpassing required-skip/absent aggregation."
  - "Require values, waiting, 20 timestamps, 27 instruction attempts and one transfer for both JSON pass and zero exit."
requirements-completed: [RUN-02, RUN-03, RUN-04]
coverage:
  - id: D1
    description: Three fresh public runner processes match independent results and deterministic accounting.
    requirement: RUN-02
    verification:
      - kind: integration
        ref: tests/interaction_record.py#run_evidence
        status: pass
    human_judgment: false
  - id: D2
    description: Real process failures and required skipped/absent evidence cannot produce passing evidence.
    requirement: RUN-03
    verification:
      - kind: integration
        ref: tests/interaction_record.py#failure_controls
        status: pass
      - kind: integration
        ref: tests/interaction_record.py#review_repair_tests
        status: pass
    human_judgment: false
  - id: D3
    description: Complete records carry pinned identity, provenance, rights, recipe and independent expectation origin.
    requirement: RUN-04
    verification:
      - kind: integration
        ref: tests/interaction_record.py#admission_controls
        status: pass
      - kind: integration
        ref: python3 -O tests/interaction_record.py
        status: pass
    human_judgment: false
actuals:
  tokens: 26905
  tasks: 3
  commits: 12
commits: 12
plan_head_before: 7c1c567382dcaab105ccf1abab3d535f83fc7ab6
plan_head_after: 8839e6bf9beaadda8f847d787d17ce36ecb31207
duration: 24min
completed: 2026-11-10
status: complete
---

# Phase 3 Plan 2: Public Shared Interaction Evidence Summary

An original dual-SH-2 producer/SCU/input/consumer image now runs through the public executable with three matching fresh-process records and real bounded failure controls.

## Accomplishments

- Added `--interaction IMAGE [--budget 0..128] [--expect-override ADDRESS VALUE]` using only public machine operations. The raw schema-2 record separates guest-stored words, requested/consumed timestamps, instruction/transfer work, typed CPU faults and unavailable raw A/V. Legacy lifecycle and direct-diagnostic modes remain covered.
- Added an original annotated 152-byte fixture, bounded strict encoder, reviewed literal listing and manifest. The host independently pins source/image/encoder/manifest hashes, rebuilds twice in separate temporary directories and enriches three actual runner records with build identity, runner digest, recipe, rights and expectation origin.
- Added schema-1 evidence aggregation with one classifier, finite deadlines, concurrent capped pipe collection, process-group cleanup/reaping, omitted raw streams with retained-byte digests/counts and normalized failures. The final optimized-host report passed with three success records, 15 required controls, 36 rejected admission mutations, eight invalid encoder cases and three source-alias refusals. Its approximately 68 KiB report remains below the 512 KiB ceiling. Eight additional actual-child privacy cases and a late-failure child report also pass.
- Controls execute real wrong expectations, wrappers that first run the real executable, missing/malformed/UTF-8/multiple JSON output, timeout with a descendant, signal crash, actual unknown guest opcode, preloaded-expected-words guest fault, missing executable, validator exception, simultaneous oversized pipes and short budget. Required-skip/absent child probes each execute real guests and return `INCOMPLETE` with nonzero exit.

## Verification

After all source and review repairs, `./scripts/check.sh` and `./scripts/check.sh --sanitize` passed all nine CTests. Observed final CTest time was about 3.0 seconds native and 5.3 seconds with ASan/UBSan, below the planned routine limits. `python3 -O tests/interaction_record.py --runner build/native/virtuasaturn-headless --fixture build/native/fixtures/shared-interaction/program.bin` returned zero with `PASS`; the report is generated in the ignored build tree. `git diff --check` passed. Existing Phase 1/2 output delivery, bounded read, numeric pre-cast and optimized-validator regressions remain in the canonical tests.

The tracer canonical command passed again before provenance expansion. All five retained RED TAP records were accepted as `RED_EVIDENCE_OK`, followed by GREEN commits. Their assertions ran against actual processes: absent interaction mode, absent complete provenance/repeatability, absent failure controls, source-alias/false-fault-pass regressions, and privacy/late-evidence regressions. The last test initially hit the nested full-report pipe cap before assertions; its capture was corrected to a bounded file read, rerun to actual TAP assertion failures and the RED record explicitly corrected before GREEN. The failed capture is not counted as RED evidence.

## Task Commits

1. Public tracer: `a5d059f` RED; `ddd264e` implementation.
2. Complete provenance/repeatability: `39646b8` RED; `b54ee16` implementation.
3. Failure sensitivity/documentation: `760f66a` RED; `925dfda` implementation.
4. Scoped review repairs within the same plan: `fbf3627` RED; `ee7f383` fixes.
5. Final host-review repairs: `03c151f` test, `abce822` corrected actual RED capture; `8839e6b` fixes. `11822d2` recorded the initial plan metadata before final review.

Commit count is measured from the persisted plan ledger before the metadata commit. Actual token cost uses realized diff characters divided by four, rather than runtime model usage.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Encoder source alias could destroy the authored listing.**
- Found by the independent partial runner review; same path, symbolic link and hard link all reproduced the defect in real isolated processes.
- Encoder now rejects resolved and same-file aliases, validates first and atomically replaces a distinct destination. Refusal preserves source bytes; encoder and manifest identity pins were updated without changing source/image bytes.
- Files: fixture encoder/manifest/README, host harness. Commit: `ee7f383`.

**2. [Rule 1 - Bug] Matching preloaded words could mark a guest fault as a pass.**
- Independent review exposed values-only `semantic.pass`. A real image with expected words preloaded and an unsupported master-entry opcode reproduced it.
- One complete-success predicate now controls JSON pass and exit: matching values, waiting, no fault, exactly 20 timestamps/27 attempts/one transfer. Raw observations remain visible; bounded non-success image sizes are accepted by raw validation while success identity stays pinned to 152 bytes.
- Files: public runner, harness, contributor docs. Commit: `ee7f383`.

**3. [Rule 2 - Missing critical documentation] Instance creation table still named only the direct profile.**
- The parent authorized the precise API documentation row correction after review. It now names both supported diagnostic profiles and retains unknown-profile refusal.
- File: `docs/api-contract.md`. Commit: `ee7f383`.

All three repairs are recorded as fixed in the cross-phase ledger. During implementation, a new private-path regex initially mistook HTTPS syntax for a drive path; the boundary was corrected, successful URLs retained, private-path/traceback mutations rejected, and the full checks rerun. No open debt was accepted.

**4. [Rule 1 - Bug] Token redaction could disclose private path fragments.**
- Final host review found paths with spaces/quotes could leave fragments in public excerpts. Published raw child text is now entirely omitted; fixed markers, retained-byte SHA-256/counts, return code, outcome and truncation preserve bounded partial evidence. Structured validation rejects whole separator-bearing strings except exact public source URLs and known public labels; aggregate child proofs publish normalized counts instead of raw child envelopes.
- Eight actual child controls cover POSIX paths with spaces, quoted paths, Windows drives and UNC paths, including mutated real-runner records. They require malformed records to stay absent and verify synthetic private components never appear in final JSON. Existing public citations still validate.
- Files: `tests/interaction_record.py`, `README.md`. Commit: `8839e6b`.

**5. [Rule 1 - Bug] Late host exceptions discarded prior real evidence.**
- The report now owns runs and controls as each is observed. A later validation/control/cleanup exception retains them, sets a normalized harness-failure stage/type and returns nonzero without exception text. A real child harness deliberately raises after three successful guest runs and an observed wrong-expectation control; the final report retains all four envelopes and exits one. Empty reports remain valid only before any observation.
- Files: `tests/interaction_record.py`, `README.md`. Commit: `8839e6b`. Both final host findings are fixed in the cross-phase ledger, with no accepted debt.

## Limits and Readiness

No new package, framework, protected content, hardware access, publication or core/header change was introduced by this plan. No stubs, skipped canonical tests, unrun verification or new security surface outside the modeled host fixture/process/report boundaries remains. Original local execution authority is separate from undecided license and public redistribution. Source-supported instruction/transfer facts and chosen scheduling/input policy remain separate from hardware truth. Raw A/V, Saturn timing, SCU MMIO, SMPC protocol, interrupts/resume, rendering, boot and retail compatibility remain unsupported or unqualified. Phase review/verifier and transition belong to the orchestrator; no owner action is needed for this plan.

## Self-Check: PASSED

All ten created implementation/evidence files exist. All twelve measured commits (including the interim metadata commit and final review RED/fix commits) are ancestors of the recorded plan head; the count was measured from the on-disk ledger. No tracked files were deleted. The independent review artifacts were preserved for orchestrator ownership.
