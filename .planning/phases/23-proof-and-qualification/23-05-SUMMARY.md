---
phase: 23-proof-and-qualification
plan: "05"
subsystem: qualification
tags: [python, C, SH-2, profile-6, measurement, sha256, headless]
requires:
  - phase: 23
    provides: Public CPU query and runner (23-01), guest proofs (23-02), relocated consumer (23-03), measurement tooling (23-04)
provides:
  - Frozen-source headless qualification with plain/focused sanitizer/installed evidence and five-guest throughput
affects: [docs/qualification.md, v1.4 closeout]
actuals:
  tokens: 14654
  tasks: 3
  commits: 8
plan_head_before: d3f8ac3
plan_head_after: cdec08b
tech-stack:
  added: []
  patterns: [frozen-source evidence rerun after an authorized fix, retained normalized measurement record]
key-files:
  created:
    - .planning/phases/23-proof-and-qualification/23-QUAL01-FINAL.json
    - .planning/phases/23-proof-and-qualification/23-VERIFICATION.md
  modified:
    - scripts/capture_cpu_baseline.py
    - .planning/phases/23-proof-and-qualification/23-VALIDATION.md
    - docs/qualification.md
key-decisions:
  - Fix the missing throughput observation image digest, re-review it, and rerun all evidence on the new frozen source.
  - Keep the qualification headless-only and report the unobserved native/hardware boundary without an owner grant.
  - Preserve the sanitizer aggregate caveat and do not retry the full aggregate.
requirements-completed: [RUN-01, RUN-02, PRF-01, PRF-02, QUAL-01, QUAL-02]
metrics:
  commits: 8
  duration: 13min
  completed: 2026-12-09
status: complete
---

# Phase 23 Plan 05: Proof and Qualification Summary

**The frozen source now carries independent review and security closure plus fresh headless plain, focused sanitizer, installed and five-guest throughput evidence, with the observation boundary stated exactly.**

## Performance

- **Duration:** About 13 minutes of active execution across a blocked first attempt and the resumed run
- **Started:** 2026-12-09T02:22:04Z (first attempt); resumed 02:29:57Z after the authorized fix
- **Completed:** 2026-12-09T02:35:00Z
- **Tasks:** 3 (Task 1 pre-completed by the orchestrator)
- **Files modified:** 5 (plus this summary and state records)

## Accomplishments

- Ran the fresh frozen-source plain headless gate: 43/43 pass, non-canonical, 6.039 s wall / 4.852 s CTest, with the identity map binding `scripts/capture_cpu_baseline.py` to `9eea2de4…`.
- Inspected and ran the exact focused sanitizer selection: 8/8 pass in 7.18 s under the OFF/OFF cache, no fixtures, halting sanitizers.
- Ran both installed `--no-native` routes: plain 5.967 s and sanitize 16.434 s of 40 s, 219,609 of 262,144 copy bytes, identical `profile6_public` state, `canonical:false`.
- Ran the five-guest QUAL-01 measurement with `--runs 5`: `status: match` for all five guests, five after samples per median, retained as `23-QUAL01-FINAL.json` bound to source commit `89aca68`.
- Appended the Phase 23 qualification delta, created the goal-backward verification report, and signed off the validation matrix.

## Task Commits

Task 1 (review and security audit) was commissioned and committed by the orchestrator. The full plan commit set is:

1. `0a16689` — preserve the 23-01 launch review before the final review (`docs`, Task 1)
2. `ff3353d` — record the independent security audit (`docs`, Task 1)
3. `288e8d9` — address integrated review findings before the source freeze (`fix`, Task 1)
4. `c52e4d1` — record the integrated review and dispositions (`docs`, Task 1)
5. `cc87471` — record the guest image digest in throughput observations (`fix`, authorized frozen-source fix)
6. `89aca68` — record the post-freeze QUAL-01 fix in the review (`docs`, independent re-review)
7. `8d68cb9` — record final frozen-source headless and QUAL-01 evidence (`docs`, Task 2)
8. `cdec08b` — verify the goal and close the headless qualification record (`docs`, Task 3)

The plan metadata commit (this summary and state) follows separately.

## Files Created/Modified

- `scripts/capture_cpu_baseline.py` — `run_throughput` now records `image_sha256` alongside the existing digest fields (one line).
- `.planning/phases/23-proof-and-qualification/23-QUAL01-FINAL.json` — Retained normalized five-guest comparison, SHA-256 `3eca211f…1374f1`.
- `.planning/phases/23-proof-and-qualification/23-VALIDATION.md` — Final results, PASS matrix and sign-off.
- `.planning/phases/23-proof-and-qualification/23-VERIFICATION.md` — Goal-backward verification of the six requirements.
- `docs/qualification.md` — Phase 23 measurement, size, review/security and observation-boundary delta.

## Decisions Made

- The frozen-source `image_sha256` omission was treated as a source defect: it was fixed only after explicit orchestrator authorization, independently re-reviewed, and all evidence was rerun on the new frozen source rather than reusing pre-fix records.
- The qualification stays headless-only; the native-authority question and its DEBT-VERIFICATION.md §6 terms are returned to the orchestrator for the owner, not assumed.
- The focused sanitizer selection is fresh evidence only; the Phase 22 aggregate timeout is preserved as its own limitation and is not retried.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking verification] Frozen throughput observation omitted `image_sha256`**
- **Found during:** Task 2, first QUAL-01 measurement attempt
- **Issue:** `run_throughput` added only the video/PCM/WRAM digests, while `expected_observation_fields` and `check_measurement_observation` require `image_sha256`; every measurement stopped at `measurement_observation_mismatch guest=sh2-tracer field=image_sha256`.
- **Fix:** Added `info["image_sha256"] = sha256_file(image)` in `run_throughput` after explicit orchestrator authorization; no other behavior, bound or schema changed.
- **Files modified:** `scripts/capture_cpu_baseline.py`
- **Verification:** `python3 -B tests/test_cpu_baseline_measurement.py` → 12/12 OK; independent re-review clean (`89aca68`); all evidence rerun on the new frozen source.
- **Committed in:** `cc87471`

**Total deviations:** 1 authorized source fix (Rule 3). No scope, bound or schema change.

## Issues Encountered

- The first Task 2 attempt was blocked by the frozen-source defect above. Per the freeze rule it was reported rather than fixed in place; the orchestrator authorized the fix, then a focused independent re-review passed and the evidence was rerun.
- The five-guest measurement's first diagnostic and the legacy compare confirmed that all non-`image_sha256` fields already matched the baseline, isolating the defect to the missing key.

## Verification

- `./scripts/check.sh --headless` — PASS, 43/43, non-canonical, 6.039 s / 4.852 s CTest; capture hash `9eea2de4…` bound.
- Focused sanitizer selection — 8/8 PASS, 7.18 s, no fixtures, OFF/OFF cache.
- Installed `--no-native` plain — PASS, 5.967 s; sanitize — PASS, 16.434 s; copy 219,609 / 262,144.
- QUAL-01 `--runs 5` — `status: match`, all five guests; after medians 2,352,709,000 / 2,206,405,000 / 701,653,000 / 4,000 / 653,806,000 ns.
- `python3 -B tests/test_cpu_baseline_measurement.py` — 12/12 OK.
- `git diff --check` clean on the fix; no native or AppKit command ran.

## Known Stubs

None.

## Threat Flags

None. The fix adds no endpoint, auth path, file-access pattern or trust-boundary schema; it records an identity already computed for the admitted image.

## Next Phase Readiness

Plan 23-05 is complete. All six Phase 23 requirements are verified on the frozen source, and the qualification is closed headless-only. The orchestrator retains the native-authority question and the unobserved hardware/timing/interrupt/native boundary; no native grant exists.

## Self-Check: PASSED

The fix, evidence, verification and qualification files exist, and all eight plan commits are ancestors of the current HEAD.

---
*Phase: 23-proof-and-qualification*
*Completed: 2026-12-09*
