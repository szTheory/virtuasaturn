---
phase: "01"
slug: executable-instance-and-profile-contract
status: validated
nyquist_compliant: false
wave_0_complete: true
created: "2026-11-09"
---

# Phase 1 — Validation Strategy

## Test Infrastructure

CTest with native C assertion executables; configure via CMakeLists.txt. Canonical quick/full command: `./scripts/check.sh`. No external test framework. Exact runtime measured after implementation.

## Sampling Rate

Run the canonical check after each executable task and plan wave, and before final verification. Every task has automated checks or an explicit document-review check. No watch mode. Target feedback latency: under 60 seconds for this lifecycle scope, measure rather than assume.

## Per-Task Verification Map

Planner fills concrete task IDs and threat refs without changing requirement coverage.

| Requirement | Behavior | Test Type | Automated Command | File Exists | Status |
|-------------|----------|-----------|-------------------|-------------|--------|
| PROF-01 | Separate truthful profile fields | C contract | `./scripts/check.sh` | Yes | Green |
| PROF-02 | Explicit bypassed retail boot | smoke | `./scripts/check.sh` | Yes | Green |
| BUILD-01 | Native strict C17 library/smoke | build | `./scripts/check.sh` | Yes | Green |
| CORE-01 | Instance lifecycle isolation/reset | C contract | `./scripts/check.sh` | Yes | Green |
| OUT-01 | Explicit unavailable A/V | C contract | `./scripts/check.sh` | Yes | Green |
| API-01 | Implemented/future contract and refusal matrix | Document review plus compiled API checks | `./scripts/check.sh` | Yes | Green |
| FIT-01 | Field mapping/currentness and adoption boundary | Document review | `git diff --check` | Yes | Green |

## Wave 0 Requirements

- [x] Add CMakeLists.txt and strict C17 static core target.
- [x] Add public header, lifecycle source and compiled contract/smoke assertions.
- [x] Add scripts/check.sh with configure/build/CTest.
- [x] Document full operation contract and LibFuturo field mapping.

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Contract honestly separates implemented operations from future semantics | API-01 | Semantic document review | Compare header/implementation with operation matrix; inspect all refusal postconditions. |
| Unknown current contract never becomes a fit claim | FIT-01 | Source/evidence judgment | Review all time/media/input/video/audio/backup/snapshot rows and source status. |

## Validation Sign-Off

- [x] All tasks have automated checks or Wave 0 dependencies.
- [x] Sampling continuity maintained.
- [x] Wave 0 covers all missing references.
- [x] Feedback latency measured.
- [x] No watch mode.
- [ ] Final current evidence reviewed before nyquist_compliant is set true.

**Approval:** Validated 2026-11-09. Five executable requirements have green CTest/build checks. API-01 and FIT-01 also require semantic document review, completed in 01-REVIEW.md and 01-REVIEW-DISPOSITION.md; file-existence/whitespace checks do not prove document semantics. nyquist_compliant remains false because these two documentation requirements are manual-only, not silently counted as automated. This is reported validation coverage, not an implementation failure.

## Validation Audit 2026-11-10

| Metric | Count |
|---|---|
| Gaps found | 2 |
| Resolved | 0 |
| Escalated | 2 |
