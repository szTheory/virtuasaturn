---
phase: 32-boundary-process-brakes-and-determinism-floor
plan: 03
subsystem: process-brakes-and-libfuturo-fit
tags: [process-brakes, verification-digest, bookkeeping-ratio, gate-identity, build-prune, libfuturo-fit, docs-only]

# Dependency graph
requires: [32-02]
provides:
  - scripts/verification_fingerprint.py (covered_digest excluding planning prose plus a separate plan_digest)
  - scripts/bookkeeping_ratio.py (bookkeeping classifier and the 45% milestone-close measurement)
  - tests/process_brakes_contract.py (observable brake contract for STATE, retries, gate identity and the counting rule)
  - .planning/phases/32-boundary-process-brakes-and-determinism-floor/32-PROCESS-BRAKES.md (recorded brakes and build-prune before/after)
  - docs/libfuturo-fit.md refreshed from public revision c5d5304 with four extension requests, docs-only
affects: [phase-33, phase-37, v1.7-closure]

actuals:
  tokens: 10642
  tasks: 3
  commits: 4
plan_head_before: c7732dacfea3606ce4bd04e203a38ead21b6f7db
plan_head_after: a6119e2cf9fa324db692ef5d8a1ff6e1dc0347dc

tech-stack:
  added: []
  patterns:
    - "covered_digest hashes sorted path\\0sha256 lines of non-planning files; plan_digest hashes the phase plans and summaries"
    - "An explicitly passed planning path is refused; a .planning directory reached by a walk is skipped"
    - "A commit is bookkeeping only when every changed path is under .planning; the ratio uses non-merge commits since the milestone start"
    - "The gate records invocation_id plus commit_sha and exports VS_CHECK_RUN_ID through cmake -E env"
    - "The headless registry check reuses the 128 KiB unfiltered listing instead of a second filtered listing"

key-files:
  created:
    - scripts/verification_fingerprint.py
    - scripts/bookkeeping_ratio.py
    - tests/process_brakes_contract.py
    - .planning/phases/32-boundary-process-brakes-and-determinism-floor/32-PROCESS-BRAKES.md
  modified:
    - scripts/check.py
    - CMakeLists.txt
    - tests/qualification_evidence_contract.py
    - .planning/AUTONOMY.md
    - docs/qualification.md
    - docs/libfuturo-fit.md

key-decisions:
  - "covered_digest excludes planning prose and keeps a separate plan_digest; the self-test proves both directions and rejects a .planning path."
  - "The bookkeeping classifier counts a commit only when every changed path is under .planning; the ratio is non-merge commits since 3d67d1c (exclusive)."
  - "The gate identity is invocation_id + commit_sha + VS_CHECK_RUN_ID; commit_sha comes from one bounded git rev-parse HEAD call."
  - "The filtered ctest -R listing reached 65,542 bytes in the sanitizer path, 6 over the shared 64 KiB collector cap; the contract now filters the 128 KiB unfiltered registry instead of raising any stream or content bound."
  - "The build prune kept exactly headless, headless-sanitize, research-sh2-gcc and research-sh2-toolchain; native and sanitize trees were removed as stale because they are outside the explicit keep-set."
  - "The milestone-wide ratio measured 50.00% at a6119e2, above 45%; it is recorded as measured with the 45% rule evaluated at milestone close."
  - "Task 3 needed no docs/qualification.md edit beyond the Task 1 count and process-brakes bullet because the fit report already linked qualification."

metrics:
  duration: "~35 min"
  completed: 2026-12-09
  tasks: 3
  files_changed: 10
status: complete
---

# Phase 32 Plan 03: Process brakes and LibFuturo fit refresh Summary

Landed the process brakes and the docs-only LibFuturo fit refresh: planning prose left the
verification digest, retries are diagnosis-bounded, gate records carry an opaque run ID
plus commit SHA and elapsed, the bookkeeping ratio is measured against the 45%
milestone-close rule, the build tree was pruned, and the fit report now cites the current
pinned header with four extension requests and no dependency.

## What changed

- **Verification digest.** `scripts/verification_fingerprint.py` emits `covered_digest`
  over covered non-planning files and a separate `plan_digest` over the phase's
  `*-PLAN.md` and `*-SUMMARY.md` files. An explicit `.planning/` path is refused; a
  `.planning/` directory reached by a walk is skipped. `--self-test` proves a covered
  change moves only `covered_digest`, a plan change moves only `plan_digest`, and a
  planning path is rejected.
- **Bookkeeping measurement.** `scripts/bookkeeping_ratio.py` classifies a commit as
  bookkeeping only when every changed path is under `.planning/`, measures non-merge
  commits since `3d67d1c`, and exits nonzero above the 45% limit. `--self-test` exercises
  the classifier on fixed path lists without git.
- **Gate identity.** `scripts/check.py` records `commit_sha` from one bounded
  `git rev-parse HEAD` call beside `invocation_id`, and `headless_run_argv` now prepends
  `cmake -E env VS_CHECK_RUN_ID=<invocation>` when a run ID is supplied, matching the
  canonical mode. The headless evidence record at the final gate names both.
- **Retry policy.** `.planning/AUTONOMY.md` gains a `## Process brakes` section: a retry
  is authorized only after a diagnosis names the failure cause, the numeric repair budget
  is a hard ceiling and never the stop rule, and gate records carry an opaque run UUID,
  commit SHA and measured elapsed.
- **Contract and registration.** `tests/process_brakes_contract.py` asserts the short
  STATE digest and archive link, both self-tests, the gate identity tokens, the
  diagnosis-bounded policy text, and the documented counting and 45% rules. It is
  registered with `TIMEOUT 10`, added to `REQUIRED`/`HEADLESS`, and the headless count
  moves 55 -> 56 in `len(HEADLESS)` and `docs/qualification.md` (the v1.6 ladder is
  untouched).
- **Record.** `32-PROCESS-BRAKES.md` records the STATE line count, archive link, counting
  rule, the milestone-wide ratio (9/18 = 50.00% at `a6119e2`), the phase-window figure
  (5/14 = 35.71%), the 45% milestone-close rule, and the build-prune before/after.
- **Build prune.** Kept `build/headless`, `build/headless-sanitize`,
  `build/research-sh2-gcc` and `build/research-sh2-toolchain`; removed 27 other ignored
  top-level directories (~337 MB), with `build/` moving 2.5G -> 2.2G. `git status` stayed
  clean.
- **LibFuturo fit.** `docs/libfuturo-fit.md` replaces the all-Unknown table with current
  pinned-header evidence at public revision `c5d5304` (2026-12-09): video `GRAY8`/`RGB24`/
  `INDEX8` with RGB555 absent, S16 audio with a rational frame cadence, one content span,
  compiled-in profiles, no stable ABI, same-instance snapshots present, and richer input
  absent. It records the RGB555 video, Saturn tick/time, richer input and multi-span/disc
  media requests as proposals, not adoptions, and adds no dependency, adapter, vendoring
  or shared-API change.

## Tasks and commits

| Task | Name | Commit |
|---|---|---|
| 1 | Add the process brakes and the planning-prose digest exclusion | `8548104` |
| 2 | Prune stale build trees and record the measurement | `7afd6fb` |
| 3 | Refresh the LibFuturo fit report with four extension requests | `05b3900` |
| fix | Derive the headless registry check from the unfiltered listing | `a6119e2` |

## Verification evidence

- Task 1 automated: `verification_fingerprint.py --self-test` and
  `bookkeeping_ratio.py --self-test` pass; the headless tree reconfigures and builds;
  `ctest -R '^process_brakes_contract$'` passes (0.07 s).
- Task 2 automated: `build/headless`, `build/research-sh2-gcc` and
  `build/research-sh2-toolchain` exist; `du -sh build` reports 2.2G; the record contains
  the before/after; `git status --porcelain` was empty after the prune.
- Task 3 automated: the fit report contains `c5d5304`, `RGB555`, `Saturn tick` and
  `multi-span`; `CMakeLists.txt` contains no `libfuturo` reference.
- Full gate: `./scripts/check.sh --headless` -> `pass`, 56 tests, ctest 15.04 s inside
  the unchanged 300 s deadline; record `build/headless/headless-evidence.json` with
  `commit_sha` `a6119e2` and `invocation_id` `9776136dd1c646bca7f655f6e2f46c4f`.
- Focused sanitizer: after `ctest -N` inspection,
  `ctest -R '^(process_brakes_contract|qualification_evidence_contract)$'` passes 2/2 on
  `build/headless-sanitize`.
- Bookkeeping: `python3 -B scripts/bookkeeping_ratio.py --since 3d67d1c --limit 45` ->
  9/18 = 50.00% (exceeds 45%, recorded); `--since 5e0ae49` -> 5/14 = 35.71%.
- No time, size or tick bound was raised; the 300 s headless, 58 s canonical, 200,000-tick
  caps and 262,144 B installed cap are unchanged.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Filtered ctest listing exceeded the 64 KiB collector cap**
- **Found during:** focused sanitizer verification after Task 3
- **Issue:** Adding `process_brakes_contract` pushed the filtered `ctest -R ... --show-only=json-v1`
  listing to 65,542 bytes in the longer `build/headless-sanitize` path, 6 bytes over the
  shared 64 KiB collector stream cap, so `qualification_evidence_contract` failed with
  `stdout_truncated`.
- **Fix:** `tests/qualification_evidence_contract.py` now derives the headless selection
  from the already-fetched 128 KiB unfiltered registry and filters it to `HEADLESS`. The
  gate itself still validates the real filtered `-R` selection. No stream, content, time
  or product bound was raised.
- **Files modified:** `tests/qualification_evidence_contract.py`
- **Commit:** `a6119e2`

**2. [Rule 3 - Scope note] `native` and `sanitize` trees removed by the prune**
- **Found during:** Task 2
- **Issue:** The explicit keep-set is headless, headless-sanitize and the two pinned SH
  toolchain trees; `build/native` and `build/sanitize` are outside it and were removed as
  stale ignored build directories.
- **Fix:** None needed; rebuilding either tree costs time but loses no tracked source,
  evidence or toolchain, as the task's reversibility note states.
- **Files modified:** none tracked (`build/` is gitignored)
- **Commit:** `7afd6fb`

### Plan notes

- Task 3 lists `docs/qualification.md`, but the fit report already linked qualification,
  so no further edit was needed there; the Task 1 count (55 -> 56) and process-brakes
  bullet are the only qualification changes.
- The milestone-wide bookkeeping ratio is 50.00%, above the 45% limit. Per the plan and
  the owner instruction it is recorded as measured, and the 45% rule is stated as a
  milestone-close gate, not a per-phase gate.

## Known Stubs

None.

## Residual risk

- All evidence is headless and non-canonical; native/AppKit, Saturn hardware timing,
  retail/firmware/disc boot, other hosts and other host loads remain unobserved.
- The full sanitizer gate was not run; only the focused changed-test selection was run.
  The pre-existing load-sensitive `original_graphics_game_contract` 10 s child-deadline
  caveat from the v1.6 audit still applies and is not re-dispositioned here.
- The milestone-wide bookkeeping ratio (50.00%) exceeds 45%; later phases must bring it
  to 45% or below before milestone close.
- The build prune removed the `native` and `sanitize` trees; rebuilding them costs time
  and no tracked source or toolchain was lost.

## Self-Check: PASSED

- All created and modified files exist and are committed.
- Commits `8548104`, `7afd6fb`, `05b3900` and `a6119e2` are ancestors of HEAD.
- The full `./scripts/check.sh --headless` gate passed 56 tests after the task commits
  and the harness fix.
