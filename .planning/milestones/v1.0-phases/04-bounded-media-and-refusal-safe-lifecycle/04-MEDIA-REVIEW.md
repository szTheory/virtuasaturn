---
phase: 04-bounded-media-and-refusal-safe-lifecycle
reviewed: 2026-11-10T06:11:07Z
depth: deep
files_reviewed: 3
files_reviewed_list:
  - include/virtuasaturn/core.h
  - src/core.c
  - tests/media_contract.c
findings:
  critical: 0
  warning: 1
  info: 0
  total: 1
status: issues_found
---

# Phase 4 Media Boundary Review

## Summary

Reviewed the public media records and declarations, the core media replace/eject/query/request/supply/read paths, and the current media contract test against the Phase 4 contract. Found one API-contract gap: successful reads can overwrite part of their own payload when the size output aliases the destination buffer. The known descriptor-capacity precedence defect is fixed in the review-time source. No build or tests were run; this review was read-only and scoped to the media seam.

Review anchor: `d28fd9acc61e86b576c22fc9863ed2282688d41f`; review-time HEAD: `87802c9de4d82b3bc0682be8d2189d45da922792`. The source had the known precedence fix in its working-tree delta. Review-time SHA-256: header `8833615c551d8ad95e759267e4b9849ab44db50829b56346945d2185ec789015`; core `93dfc40852cfc71f7fabc5a37ed77d23156c75e88572c56362567b598acc2b37`; media test `05e21f1ccecc0d82c69805b8fa69a472e84be0c7d5aced553af22fe1d768905c`.

## Warnings

### WR-01: Read size output can overwrite the copied media payload

**Classification:** WARNING

**File:** `src/core.c:197-198`

**Issue:** `vs_instance_media_read` copies the complete result to `destination` and then writes `*out_size`. The public pointer contract requires valid writable storage but does not require the size object to be disjoint from the destination (`include/virtuasaturn/core.h:20-24, 163-175`; `docs/api-contract.md:219-220`). If they overlap, the final size store overwrites payload bytes even though the call returns `VS_OK`; the promised complete copied result is not delivered.

**Fix:** State in the public header and API contract that `out_size` must not overlap any byte of the destination buffer. Keep tests in that documented valid-call domain; do not add pointer-order checks for arbitrary addresses.

---

_Reviewer: gsd-code-reviewer subtask_
_Scope: media API boundary only; existing CPU/input/SCU semantics were not re-reviewed._
