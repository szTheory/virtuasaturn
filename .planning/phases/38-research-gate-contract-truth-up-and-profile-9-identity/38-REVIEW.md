---
phase: 38-research-gate-contract-truth-up-and-profile-9-identity
reviewed: 2026-12-10T18:46:38Z
depth: standard
files_reviewed: 12
files_reviewed_list:
  - CMakeLists.txt
  - README.md
  - docs/api-contract.md
  - docs/graphics-profile.md
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - scripts/check.py
  - src/core.c
  - tests/command_profile_contract.c
  - tests/process_brakes_contract.py
  - tests/profile6_contract.c
  - tests/qualification_evidence_contract.py
findings:
  critical: 0
  warning: 0
  info: 9
  total: 9
  necessity: 0
status: issues_found
---

# Phase 38: Code Review Report

**Reviewed:** 2026-12-10T18:46:38Z
**Depth:** standard
**Files Reviewed:** 12
**Status:** issues_found

## Summary

This is a re-review of Phase 38 after the fix pass. I re-read the phase diff
against the frozen gate record (`38-GATE.md`), the existing profile-8
implementation, and the headless selection. I rebuilt and ran the full headless
gate: `./scripts/check.sh --headless` passed in 38.85 s CTest with **62/62 tests
run, none failed, none skipped** (`build/headless/headless-evidence.json`, mode
`headless`, status `pass`, non-canonical record).

Fix verification:

- **WR-01 (fixed).** The profile-9 enum comment (`core.h:240-243`) and the
  `vs_profile_get` machine string (`core.c:717-721`) now present the
  command-record and priority fields as the Phase 39-40 target contract "(not
  implemented in Phase 38)". The struct comment marks every field as a target
  marker (`core.h:509-511`), and `check_identity` asserts the qualifier
  (`tests/command_profile_contract.c:109-111`).
- **WR-03 (fixed).** The `vs_instance_copy_video_frame` row now says
  "Profiles 4-9 validate pointers/capacity/overlap then return NOT_READY"
  (`docs/api-contract.md:31`), matching the implementation.
- **WR-04 (fixed).** `check_query_contract` now exercises wrong-profile NULL
  calls for profile 8 and id 10 expecting `VS_INVALID_ARGUMENT`
  (`tests/command_profile_contract.c:70-74`). A profile-first implementation
  would return `VS_UNSUPPORTED`, so the documented precedence is now observable.
- **WR-02 (not re-raised).** The duplicated profiles 1-7 preservation digest is
  intentionally retained as independent evidence per the fix report and owner
  decision. It is a scope choice, not a defect, so it is not counted as a
  warning and `necessity` is 0.

The profile-9 predicate additions are pure equality checks that return the same
value for every id other than 9; the profile-9 name/machine branch precedes the
profile-8 branch only for id 9; and `vs_vdp1_sprite_profile_get` stays
exact-equality 8. Profiles 1-8 behavior is unchanged, and the `0x13d34bad`
preservation digest still passes in the gate.

No Critical issue was found: no security, crash, data-loss, native/AppKit
change, or bound raise. Nine pre-existing Info findings remain valid and
unfixed; they are carried forward below with re-verified line numbers.

## Narrative Findings (AI reviewer)

### Critical Issues

None.

### Warnings

None. WR-01, WR-03 and WR-04 are verified fixed; WR-02 is retained by owner
decision as independent evidence.

### Info

### IN-01: Same-cycle ordering record cites the wrong `src/core.c` line range

**File:** `docs/qualification.md:2749`
**Issue:** The record cites `vs_instance_advance` at `src/core.c:2337-2393`.
After the Phase 38 additions, `vs_instance_advance` begins at line 2355 and its
per-tick loop body is lines 2394-2486 (function ends at 2487); line 2337 is
inside `deliver_profile6_interrupt`. The documented order is correct, but the
citation points at the wrong code.
**Fix:** Cite `src/core.c:2394-2486` (or the function span `2355-2487`).

### IN-02: Sprite-vs-sprite blocker is attributed to `38-GATE.md` but lives in `38-RESEARCH.md`

**File:** `docs/graphics-profile.md:415-418`
**Issue:** The profile-9 section says "Deferred with their blockers recorded in
38-GATE.md: ... and sprite-vs-sprite priority (not a hardware field)." The gate
record's rows and Open Questions cover 8bpp and call/return but do not mention
sprite-vs-sprite priority; that item is recorded in `38-RESEARCH.md:42`.
**Fix:** Cite `38-RESEARCH.md` for the sprite-vs-sprite blocker, or add the row
to `38-GATE.md` if it is meant to be part of the frozen gate.

### IN-03: Internal `src/core.c` comments are stale for profiles 8 and 9

**File:** `src/core.c:365`, `src/core.c:566`, `src/core.c:572`,
`src/core.c:1284`, `src/core.c:1639`, `src/core.c:1757`
**Issue:** Comments still say "writable for profiles 6 and 7", "only profiles 6
and 7 reset it", "Only profile 7 owns colour RAM", "writable for profiles 6 and
7 (see VDP2_P6_CYCB0L)", "A clipped profile-8 pixel", and "profile 8 admits any"
while the predicates now include profiles 8 and 9. Some were already stale for
profile 8; Phase 38 broadens the gap.
**Fix:** Update the ranges to `6-9`/`7-9`/`8-9`, or phrase them in terms of the
predicate names (`is_sh2_profile`, `is_tile_profile`, `is_indexed_profile`).

### IN-04: `digest_append` writes into a fixed buffer without a bound check

**File:** `tests/command_profile_contract.c:144-163`
**Issue:** `digest_append` does `memcpy(stream + *length, data, size)` into
`uint8_t stream[8192]` with no capacity check. The current stream is comfortably
under 8192 bytes, so it is safe today, but any growth of the profiles 1-7
metadata (or adding a profile to the digest) could overflow the stack buffer.
**Fix:** Add `CHECK(*length + size <= sizeof stream)` before the copy, or use a
compile-time-asserted buffer size tied to the known content.

### IN-05: Unused `<stdlib.h>` include

**File:** `tests/command_profile_contract.c:12`
**Issue:** The file includes `<stdlib.h>` but uses no `stdlib.h` symbol (`NULL`
comes from `<stddef.h>` via `core.h`; `memcpy`/`memset`/`strcmp` come from
`<string.h>`).
**Fix:** Remove the include.

### IN-06: Inheritance coverage gaps in the new contract test

**File:** `tests/command_profile_contract.c:95-137`
**Issue:** `check_identity` verifies tile/raster/graphics/video query inheritance
but does not assert `slot != NULL` after `vs_instance_create`, does not check
`vs_audio_capability(9)` is unavailable, and does not exercise
`vs_instance_get_cpu_state`, `vs_instance_interrupt_work_get`, or
`vs_instance_get_state` on the created profile-9 instance. The qualification
record's "profile-8 inheritance" claim is broader than the query-level
inheritance the test actually asserts.
**Fix:** Add `CHECK(slot != NULL)`, an audio-capability unavailable assertion,
and one CPU-state/interrupt-work query on the created profile-9 instance; or
narrow the doc claim to the query-level inheritance that is actually asserted.

### IN-07: New `38-GATE.md` link will break when the phase is archived

**File:** `docs/graphics-profile.md:405`
**Issue:** The link points at `.planning/phases/38-.../38-GATE.md`. The sibling
`34-GATE.md` link at `docs/graphics-profile.md:296` is already broken because
phase 34 was archived under `.planning/milestones/v1.7-phases/` (verified: no
`.planning/phases/34-*` exists). Phase 38 will be archived the same way. The new
Python test already has an archive fallback (`tests/qualification_evidence_contract.py:887-892`);
the documentation link does not.
**Fix:** Point the link at the milestone archive path, or add a link-preserving
note/redirect consistent with how archived phase records are meant to be
referenced.

### IN-08: API row omits the also-deferred skip-call/skip-return modes

**File:** `docs/api-contract.md:33`
**Issue:** The row says "call/return deferred" while
`docs/graphics-profile.md:415-416` correctly lists "call/return and
skip-call/skip-return" as deferred. The gate's eight JP codes include both skip
variants (gate rows 9-11), so the API row under-describes the deferral.
**Fix:** Change the parenthetical to "call/return and skip-call/skip-return
deferred" for consistency.

### IN-09: Same-cycle `[U]` assertion is not scoped to the section

**File:** `tests/qualification_evidence_contract.py:1862-1865`
**Issue:** `test_same_cycle_ordering_doc` asserts `"[u]"` appears anywhere in
`docs/qualification.md`. The document has many `[U]` labels, so the assertion
would pass even if the same-cycle questions lost their labels.
**Fix:** Extract the substring between the "Phase 38 same-cycle ordering
contract" heading and the next `##`/`###` heading and assert `[u]` within that
slice.

---

_Reviewed: 2026-12-10T18:46:38Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
