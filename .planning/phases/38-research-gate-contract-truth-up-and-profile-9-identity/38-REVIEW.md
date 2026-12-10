---
phase: 38-research-gate-contract-truth-up-and-profile-9-identity
reviewed: 2026-12-10T18:34:58Z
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
  warning: 4
  info: 9
  total: 13
  necessity: 1
status: issues_found
---

# Phase 38: Code Review Report

**Reviewed:** 2026-12-10T18:34:58Z
**Depth:** standard
**Files Reviewed:** 12
**Status:** issues_found

## Summary

I reviewed the Phase 38 profile-9 identity and contract-truth-up changes against
the frozen gate record (`38-GATE.md`), the existing profile-8 implementation, and
the existing test suite. I independently rebuilt and ran `command_profile_contract`,
`profile6_contract`, `sprite_profile_contract`, and `profile_contract`; all pass,
and the preservation digest is in fact `0x13d34bad`. `process_brakes_contract.py`
and `qualification_evidence_contract.py` also pass (68 tests). The count cascade
is consistent: `HEADLESS` is 62, README says 62, the qualification record says 62,
STATE says 62, and `CMakeLists.txt` registers exactly one new test. The new query's
implementation correctly refuses a NULL output first and preserves caller storage
on every refusal. No native/AppKit change and no time, size, or tick bound was
raised, so no Critical finding applies.

The material concerns are contract-truth-up defects, not runtime crashes:

1. The public profile-9 identity (enum comment and `vs_profile_get` machine
   string) presents the VDP1 command-record control and per-sprite priority as
   added capabilities, while the same phase's header struct comment, API contract,
   and graphics-profile record say those fields are the Phase 39-40 target
   contract and are not implemented in Phase 38.
2. The new test copies the existing profiles 1-7 preservation digest verbatim;
   the concern is already fully guarded by `sprite_profile_contract` in the same
   gate (necessity: already-defended-elsewhere), and the copy creates a drift
   hazard.
3. The `vs_instance_copy_video_frame` API-contract row was edited to profiles 3-9
   but still singles out only "Profiles 4 and 5" for the NOT_READY-before-
   composition behavior that profiles 6-9 also have.
4. The new test claims to prove the documented pointer-first refusal precedence
   but only exercises a NULL pointer with a valid profile, so it cannot detect a
   precedence regression.

The profiles 1-8 behavior is preserved: the predicate additions are pure equality
checks that return the same value for every id other than 9, and the profile-9
name/machine branch precedes the profile-8 branch only for id 9. I found no
behavior change sneaking into the BND-02 truth-up.

I read and applied `~/.claude/gsd-core/references/necessity-review.md`; one
necessity finding (WR-02) is counted in the `necessity` frontmatter key and is not
added to `total`.

## Narrative Findings (AI reviewer)

### Critical Issues

None. No security vulnerability, crash, data-loss path, native/AppKit change, or
bound raise was found.

### Warnings

### WR-01: Public profile-9 identity advertises unimplemented command-record capability

**File:** `include/virtuasaturn/core.h:240-243`, `src/core.c:717-721`, `src/core.c:1042`
**Issue:** The enum comment says profile 9 "adds the VDP1 command-record control seam and per-sprite priority" and the `vs_profile_get` machine string says "VDP1 command-record control and per-sprite priority", with no target qualifier. The same header's struct comment (`core.h:502-506`), the API contract (`docs/api-contract.md:33`), and the graphics-profile record (`docs/graphics-profile.md:399-407`) state that the command-list, JP, and priority query fields are the pinned Phase 39-40 target contract, not behavior implemented in Phase 38. `command_list_available = 1` and `jp_next/jp_assign/jp_skip_next/jp_skip_assign = 1` in `src/core.c:1042-1047` reinforce the "available" reading. A caller that reads only the public identity would overestimate profile-9 behavior. This is the exact drift BND-02 is meant to prevent.
**Fix:** Qualify the enum comment and machine string, e.g. "declares the Phase 39-40 VDP1 command-record control and per-sprite priority target contract (not implemented in Phase 38)", and document `command_list_available` as a target marker (or rename it `command_list_declared`). Update the `check_identity` machine-string assertion if the wording changes.

### WR-02: Already-defended-elsewhere — profiles 1-7 preservation digest is duplicated

**File:** `tests/command_profile_contract.c:135-241`
**Category:** necessity
**Issue:** `digest_append`, `digest_text`, `digest_scalar`, and `preservation_digest` are byte-for-byte copies of `tests/sprite_profile_contract.c:1761-1855`, over the same profiles 1-7 metadata/tile/raster data, asserting the same `0x13d34bad`. The concern is fully owned by `sprite_profile_contract`'s `preservation_digest` case, which is in the same headless gate (`scripts/check.py:39,70`); the copy adds no coverage and creates a two-copy drift hazard where a future metadata change must update both expected values in lockstep. The commit message (`63afddd`) confirms the copy was deliberate, but it is redundant.
**Fix:** Remove the duplicated digest block from `command_profile_contract.c` and rely on `sprite_profile_contract`, or extract the digest into a shared test header (the project already uses `tests/audio_reference.h` for this pattern). Removal is a scope decision for the owner; if retained, add a comment naming `sprite_profile_contract` as the owning guard.

### WR-03: `vs_instance_copy_video_frame` row still names only profiles 4 and 5

**File:** `docs/api-contract.md:31`
**Issue:** The row was edited to "direct-load profiles 3-9", but the next sentence still says "Profiles 4 and 5 validate pointers/capacity/overlap then return NOT_READY until a complete composition is published after reset or load." Profiles 6-9 (and the profile-8 inherited paths) also return NOT_READY before composition (`src/core.c:880-893`), so the edited row is internally inconsistent and could lead a caller to believe 6-9 behave differently.
**Fix:** Change the sentence to "Profiles 4-9 validate pointers/capacity/overlap then return NOT_READY until a complete composition is published after reset or load" and keep the profile-3 1024-attempt quantum wording separate.

### WR-04: Pointer-first refusal precedence is not actually exercised

**File:** `tests/command_profile_contract.c:66-68`, `docs/qualification.md:2767-2768`
**Issue:** The contract (`core.h:549-551`), the API row (`docs/api-contract.md:33`), the test comment, and the qualification record all claim "the required-pointer-first refusal" is asserted. The only NULL case uses profile 9 (a valid profile). An implementation that checked the profile first would still return `VS_INVALID_ARGUMENT` for `(9, NULL)`, so the test cannot detect the documented precedence regression.
**Fix:** Add a wrong-profile NULL case, for example `CHECK(vs_vdp1_command_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, NULL) == VS_INVALID_ARGUMENT);` (and/or `(vs_profile_id)10, NULL`).

### Info

### IN-01: Same-cycle ordering record cites the wrong `src/core.c` line range

**File:** `docs/qualification.md:2749`
**Issue:** The record cites `vs_instance_advance` at `src/core.c:2337-2393`. `vs_instance_advance` starts at line 2354 and its per-tick loop body is lines 2393-2470; line 2337 is inside `deliver_profile6_interrupt`. The documented order is correct, but the citation points at the wrong code.
**Fix:** Cite `src/core.c:2393-2470` (or the function span `2354-2486`).

### IN-02: Sprite-vs-sprite blocker is attributed to `38-GATE.md` but lives in `38-RESEARCH.md`

**File:** `docs/graphics-profile.md:415-418`
**Issue:** The profile-9 section says "Deferred with their blockers recorded in 38-GATE.md: ... and sprite-vs-sprite priority (not a hardware field)." The gate record's rows and Open Questions cover 8bpp and call/return but do not mention sprite-vs-sprite priority; that item is recorded in `38-RESEARCH.md:42`.
**Fix:** Cite `38-RESEARCH.md` for the sprite-vs-sprite blocker, or add the row to `38-GATE.md` if it is meant to be part of the frozen gate.

### IN-03: Internal `src/core.c` comments are stale for profiles 8 and 9

**File:** `src/core.c:365`, `src/core.c:566`, `src/core.c:572`, `src/core.c:1283`, `src/core.c:1638`, `src/core.c:1756`
**Issue:** Comments still say "writable for profiles 6 and 7", "only profiles 6 and 7 reset it", "Only profile 7 owns colour RAM", "writable for profiles 6 and 7", "A clipped profile-8 pixel", and "profile 8 admits any" while the predicates now include profiles 8 and 9. Some were already stale for profile 8; Phase 38 broadens the gap.
**Fix:** Update the ranges to `6-9`/`7-9`/`8-9`, or phrase them in terms of the predicate names (`is_sh2_profile`, `is_tile_profile`, `is_indexed_profile`).

### IN-04: `digest_append` writes into a fixed buffer without a bound check

**File:** `tests/command_profile_contract.c:135-163`
**Issue:** `digest_append` does `memcpy(stream + *length, data, size)` into `uint8_t stream[8192]` with no capacity check. The current stream length is 3,115 bytes, so it is safe today, but any growth of the profiles 1-7 metadata (or adding a profile to the digest) could overflow the stack buffer.
**Fix:** Add `CHECK(*length + size <= sizeof stream)` before the copy, or use a compile-time-asserted buffer size tied to the known content.

### IN-05: Unused `<stdlib.h>` include

**File:** `tests/command_profile_contract.c:12`
**Issue:** The file includes `<stdlib.h>` but uses no `stdlib.h` symbol (`NULL` comes from `<stddef.h>` via `core.h`).
**Fix:** Remove the include.

### IN-06: Inheritance coverage gaps in the new contract test

**File:** `tests/command_profile_contract.c:89-129`
**Issue:** `check_identity` verifies tile/raster/graphics/video query inheritance, but does not assert `slot != NULL` after `vs_instance_create`, does not check `vs_audio_capability(9)` is unavailable, and does not exercise `vs_instance_get_cpu_state`, `vs_instance_interrupt_work_get`, or `vs_instance_get_state` on the profile-9 instance. The qualification record's "profile-8 inheritance" claim is therefore broader than the test.
**Fix:** Add `CHECK(slot != NULL)`, an audio-capability unavailable assertion, and one CPU-state/interrupt-work query on the created profile-9 instance; or narrow the doc claim to the query-level inheritance that is actually asserted.

### IN-07: New `38-GATE.md` link will break when the phase is archived

**File:** `docs/graphics-profile.md:405`
**Issue:** The link points at `.planning/phases/38-.../38-GATE.md`. The sibling `34-GATE.md` link at `docs/graphics-profile.md:296` is already broken because phase 34 was archived under `.planning/milestones/v1.7-phases/`. Phase 38 will be archived the same way. The new test already has an archive fallback (`tests/qualification_evidence_contract.py:891-893`); the documentation link does not.
**Fix:** Point the link at the milestone archive path, or add a link-preserving note/redirect consistent with how archived phase records are meant to be referenced.

### IN-08: API row omits the also-deferred skip-call/skip-return modes

**File:** `docs/api-contract.md:33`
**Issue:** The row says "call/return deferred" while `docs/graphics-profile.md:415-416` correctly lists "call/return and skip-call/skip-return" as deferred. The gate's eight JP codes include both skip variants.
**Fix:** Change the parenthetical to "call/return and skip-call/skip-return deferred" for consistency.

### IN-09: Same-cycle `[U]` assertion is not scoped to the section

**File:** `tests/qualification_evidence_contract.py:1852-1861`
**Issue:** `test_same_cycle_ordering_doc` asserts `"[u]"` appears anywhere in `docs/qualification.md`. The document has many `[U]` labels, so the assertion would pass even if the same-cycle questions lost their labels.
**Fix:** Extract the substring between the "Phase 38 same-cycle ordering contract" heading and the next `##`/`###` heading and assert `[u]` within that slice.

---

_Reviewed: 2026-12-10T18:34:58Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
