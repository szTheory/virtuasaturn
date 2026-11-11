---
phase: 10-installed-playable-route-qualification
fixed_at: 2026-11-11T00:07:54Z
review_path: .planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-REVIEW.md
iteration: 1
findings_in_scope: 1
fixed: 1
skipped: 0
status: all_fixed
---

# Phase 10: Code Review Fix Report

**Fixed at:** 2026-11-11T00:07:54Z  
**Source review:** [10-REVIEW.md](10-REVIEW.md)  
**Iteration:** 1

**Summary:** One finding in scope; one fixed; none skipped.

## Fixed Issues

### CR-01: BLOCKER — Package configuration template is absent from evidence source identities

**Files modified:** `tests/installed_consumer.py`, `tests/installed_copy_contract.py`  
**Commit:** `f728a66`  
**Status:** fixed

**Applied fix:** Include `cmake/VirtuaSaturnConfig.cmake.in` in standalone fixture source identities. Retain the actual installed `VirtuaSaturnConfig.cmake`, included `VirtuaSaturnTargets.cmake` and single generated configuration target file. Each snapshot records its installed filename, bounded byte length, artifact path and SHA-256 in the closed artifact set and identity map. Admission and validation use regular-file, no-follow descriptor reads with the existing 65536-byte cap; snapshots publish through the existing no-follow helper.

The focused control validates an isolated current-source copy, changes its actual template bytes, then requires `evidence_sources` rejection without altering the report. Separate controls remove and corrupt each retained metadata snapshot and require rejection, then restore the baseline. Existing missing-package controls remain intact. No template, product/core/native/game implementation or public API changed.

## Verification

All gates ran in the **main checkout**, honoring `workflow.use_worktrees=false`. Modified sections were reread; Python AST parsing, the six small admission tests, both compile-only preflights and `git diff --check` passed. Then exactly one final canonical run per mode used authorized macOS GUI access outside the sandbox. All 21 required CTest cases ran and passed without skips in each mode, including the actual new evidence controls. No original diagnostic run or renewal was started; existing deadlines, exhausted records and closed diagnostic cycle remain unchanged.

| Final exact-source observation | Native | Sanitizer |
| --- | --- | --- |
| Canonical elapsed seconds | 21.639879 | 33.792124 |
| Installed setup seconds | 16.222475 | 22.317101 |
| Copied public wrapper seconds | 1.500067 | 4.515163 |
| Copied native wrapper seconds | 5.472369 | 8.367485 |
| Canonical report SHA-256 | `b5eabbdc4c0199e1333fae2e10ecf44ad3b628f62969ea8d883e06178217ac5b` | `9f9b27d13b5deb38111a744e4985a797f13a0d9a28fa5e553569318e2c0eb167` |
| Installed report SHA-256 | `881cca231395420954449d018407beaeed9a7ef0bb6b61b8a5f7815052db7435` | `0d9ca6799eb500f6ac40a272313d897453126431bb33dec0866ee9a2156964e3` |
| Public observation SHA-256 | `2673c96b81def6687749e5d60a6f7e592850b5a6c00610c423ef520e6b9f69f4` | `e2b6f6dc669bc0dd3dd409d3291f3b526b390839d669b5106172b1574fba0aa4` |
| Native observation SHA-256 | `38d4de839e3f710c8f7b6eefcd6f5a7253d9b49186e1165dedde1743aa763846` | `48c155df0935625876522f810b553e29026006cbc692b43fcfc2254d35322b5e` |
| CTest report SHA-256 | `15c2b861c274444e4d852bf78a410e35f9f34ba1cda53ca65e2d6ea0a2c95518` | `4a5c6e5b981115a728d4494bd9e4e33572b1aad103a8ecc1e3a6feb438691f15` |

Reports remain in `build/{native,sanitize}/`; metadata bytes remain in each `installed-artifacts/package_*` snapshot. Both canonical identity maps were reconciled against current source and match each other. This pair supersedes the pre-fix 28.630309/38.707046-second pair. Parent owns qualification/summary reconciliation and independent review/verification; this report remains uncommitted for the orchestrator.

---

_Fixer: the agent (gsd-code-fixer); iteration 1._
