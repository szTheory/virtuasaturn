---
phase: 34-research-gate-profile-8-and-4bpp-indexed-draw
reviewed: 2026-12-10T12:00:00Z
depth: standard
files_reviewed: 14
files_reviewed_list:
  - src/core.c
  - src/vdp2.c
  - src/vdp2.h
  - include/virtuasaturn/core.h
  - tests/sprite_profile_contract.c
  - tests/profile6_contract.c
  - tests/profile_contract.c
  - CMakeLists.txt
  - scripts/check.py
  - tests/qualification_evidence_contract.py
  - tests/process_brakes_contract.py
  - docs/graphics-profile.md
  - docs/api-contract.md
  - docs/qualification.md
findings:
  critical: 0
  warning: 2
  info: 4
  total: 6
  necessity: 0
status: findings
---

# Phase 34: Code Review Report

**Reviewed:** 2026-12-10
**Depth:** standard
**Files Reviewed:** 14
**Status:** findings

## Summary

Reviewed the profile-8 indexed-sprite draw end to end: `is_indexed_profile` gating,
`CMDPMOD`/`CMDCOLR`/`CMDSRCA`/`CMDSIZE` admission, the `width*height/2` source span, the
4bpp high-nibble-left decode, end-code/ECD/SPD handling, the raw colour-bank-word surface,
the live `CRAM[(word>>4 & 0x7F)*16 + (word & 0xF)]` composition, the internal tile bit-15
marker (marked render, mask-before-publication, leak test), the public
`vs_vdp1_sprite_profile_get` query, and the profile-1-7 preservation path.

No Critical/Blocker defect was found. I independently rebuilt and ran
`build/headless/sprite_profile_contract` (15/15 cases PASS) to confirm the claimed behavior;
the full 58-test headless gate was not re-run for this review. The admission masks are
correct: `0xFF7F` admits only `CMDPMOD` bit 7 (ECD) so `{0x0000,0x0080}` pass and SPD=1/mode
5 fault; `0xF80F` clears PR 15-14, CC 13-11 and bits 3-0 leaving palette 10-4. The source
span, one-read-per-pixel charge, nibble order, row-relative end-code second-occurrence skip,
and the `code!=0`/opaque-black split all match the frozen gate. Profile 1-7 paths are
behavior-identical (the non-indexed branch is unchanged; the tile render is factored without
changing output). `LISTING_STREAM_LIMIT=128 KiB` does not weaken the selection gate: the
listing is still rejected on truncation (`stdout_truncated`) and the exact headless set is
verified by `check_headless_selection`.

The two Warnings are a missing oracle for a documented admission rule and a stale
documentation statement; four Info items are dead code and low-severity doc/harness notes.
Necessity was assessed against the rubric; no reachable code was found that guards against a
provably impossible state (guest command fields cross a trust boundary, so their validation
is not an impossible-state guard), hence `necessity: 0`.

## Warnings

### WR-01: Missing oracle for the profile-8 nonzero-EWDR refusal

**File:** `src/core.c:1481-1484` (implementation); `tests/sprite_profile_contract.c` (no case); docs claim at `docs/graphics-profile.md:313` and `docs/qualification.md:2468`
**Issue:** The implementation refuses a profile-8 `EWDR` (offset 6) value other than `0x0000` with `VS_GUEST_FAULT_GRAPHICS_CONFIGURATION` before the register write, and both docs state "EWDR is pinned to 0x0000". No test writes a nonzero EWDR on a profile-8 instance and asserts the refusal. Every profile-8 scene helper writes `0x0000` only (`tests/sprite_profile_contract.c:139`); the nonzero `0x83e0` fills are all on profile 3/6/7 instances.
**Failure scenario:** A regression that drops the `offset == 6 && value != 0` guard would let a guest erase the drawing surface with a nonzero raw indexed word. Composition would then read `code = fill & 0x0F` at every erased cell and, when `code != 0`, paint the erased rectangle with an opaque sprite colour instead of leaving it transparent. The 15-case suite would still pass because no case exercises a nonzero profile-8 EWDR. This is an admission/atomic-refusal rule the phase claims to pin, so it should have an oracle.
**Fix:** Add a case that writes `0x05d00006 = 0x0001` (or `0x83e0`) on profile 8 and asserts `VS_ADVANCE_STOP_GUEST_FAULT` with `VS_GUEST_FAULT_GRAPHICS_CONFIGURATION`, an untouched drawing surface, and a `VS_NOT_READY` frame copy, mirroring `expect_command_fault`.

### WR-02: Stale call-site documentation claims the draw/API are not yet landed

**File:** `docs/graphics-profile.md:340-341` (with rows `:334-336`)
**Issue:** The "Profile-8 call sites" section still ends with "The public API contract rows and the process-brakes checks are finalized in Plan 34-03 after the draw lands", and the compositor/command-admission/read-write rows still carry a `(34-03)` suffix that reads as "pending 34-03". Plan 34-03 has landed (`bc30551`), the API-contract rows and `process_brakes_contract.py` were updated in that commit, and the draw contract is documented at `:299-320`. The sentence is now false about the current state.
**Failure scenario:** A reader or a later planning agent treats the profile-8 draw/API rows as unlanded and re-scopes or re-implements them in Phase 35, or trusts that the process-brakes checks are still outstanding when they already pass.
**Fix:** Change to past tense ("were finalized in Plan 34-03") and either drop the `(34-03)` suffix or relabel it as provenance, e.g. "(landed in 34-03)".

## Info

### IN-01: Unused `RESULT` macro in the new contract test

**File:** `tests/sprite_profile_contract.c:27`
**Issue:** `#define RESULT UINT32_C(0x06008000)` is never referenced anywhere in the file; it is dead code left from the test template.
**Fix:** Remove the `RESULT` definition.

### IN-02: `docs/tile-profile.md` omits that `vs_vdp2_tile_profile_get` now accepts profile 8

**File:** `docs/tile-profile.md:12-14`
**Issue:** The doc says "`vs_vdp2_tile_profile_get` copies the typed tile capability and geometry below. Profiles 1-6 and unknown ids are refused with the output unchanged". After `is_tile_profile` was extended to include 8 (`src/core.c:127-131`), profile 8 is also accepted and returns the same tile capability (asserted by `tests/sprite_profile_contract.c:880-888`). A reader of tile-profile.md would conclude profile 8 is refused.
**Fix:** State that profile 8 inherits the tile query through `is_tile_profile`, or add profile 8 to the accepted set.

### IN-03: `LISTING_STREAM_LIMIT` is a fixed magic cap that will need bumping

**File:** `scripts/check.py:83`
**Issue:** The selection-listing cap is a literal `128*1024` with no relation to the test count. It does not weaken the gate (truncation still fails the run via `require(not chosen["stdout_truncated"], ...)`, and `check_headless_selection` verifies the exact set), and the shared `STREAM_LIMIT` for untrusted child output is unchanged. But the listing grows with every added test (it crossed 64 KiB at 58 tests), so this literal will silently fail again as the suite grows.
**Fix:** Derive the cap from the expected selection size (e.g. `len(HEADLESS) * 1200 + margin`) or document the growth trigger next to the constant.

### IN-04: Profile-8 EWDR fault-kind precedence differs from profiles 1-7

**File:** `src/core.c:1481-1485`
**Issue:** The nonzero-EWDR value check runs before the `graphics_pending(m)` state check, so a nonzero EWDR written while a job is pending reports `GRAPHICS_CONFIGURATION`, whereas profiles 1-7 would report `GRAPHICS_TRANSITION` for the same write. Both are typed refusals that change no state, so this is a minor, untested inconsistency rather than a defect.
**Fix:** Either move the value check after the pending check (to match the profile-1-7 precedence) or pin the current precedence with the WR-01 test and a comment.

---

_Reviewed: 2026-12-10_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_

---

## Re-review (iteration 2)

**Re-reviewed:** 2026-12-10
**Depth:** quick (fix commits only; base `9238cbc`)
**Scope:** `7a1dae9`, `a0dc8e8`, `20229e4`, `7e86a52`, `92ef6af`, `525ab59`
**Result:** every fixed Warning/Info verified closed; IN-03/IN-04 dispositions honest; no new Critical or Warning introduced.

### Verification of fixes

- **WR-01 — CLOSED.** `tests/sprite_profile_contract.c:452-479` adds `check_indexed_ewdr_fault`, registered at `:1096`. It writes `0x83e0` to EWDR (`0x05d00006`), then FETCH, and asserts `VS_ADVANCE_STOP_GUEST_FAULT`, `VS_GUEST_FAULT_GRAPHICS_CONFIGURATION`, `fault_address == 0x05d00006`, `VS_NOT_READY`, and a zeroed drawing surface (`0x05c80000`). The guard at `src/core.c:1483-1486` faults before the register write. I rebuilt the focused test (16/16 PASS). I also compiled a copy of the sources with the `offset == 6 ...` guard removed: case 12 `indexed_ewdr_fault` fails (`not ok 12`) while the other 15 cases still pass — the oracle genuinely pins the guard and is the only case that does.
- **WR-02 — CLOSED.** `docs/graphics-profile.md:334-336` now reads `(landed in 34-03)` and `:341` reads "were finalized in Plan 34-03." No residual "after the draw lands" or bare `(34-03)` wording remains in `docs/`.
- **IN-01 — CLOSED.** `RESULT` is gone from `tests/sprite_profile_contract.c` (grep finds no reference); the file builds and runs.
- **IN-02 — CLOSED.** `docs/tile-profile.md:13-14` now states profile 8 inherits the tile capability through `is_tile_profile` while profiles 1-6 and unknown ids remain refused — consistent with `src/core.c:127-131` and `vs_vdp2_tile_profile_get`.
- **IN-03 — disposition honest.** `scripts/check.py:83` is unchanged. The disposition correctly records that this is a harness-only cap over the trusted filtered `ctest --show-only=json-v1` listing; it does not weaken the selection gate (truncation still fails via `stdout_truncated`, `check_headless_selection` pins the exact set), and the constant's adjacent comment already documents growth with the test count.
- **IN-04 — disposition honest.** `src/core.c:1479-1482` records the deliberate value-check-before-pending-check precedence; behavior is unchanged and the idle-path fault is now pinned by the new case. The pending-path inconsistency is disclosed as untested by design, not hidden.

### Regression checks

- `src/core.c` change is comment-only; profiles 1-7 paths are untouched.
- `tests/sprite_profile_contract.c` changes are additive plus the dead-macro removal; no existing assertion was weakened.
- HEADLESS selection is still 58 tests (`sprite_profile_contract` included), disjoint from NATIVE, with `HEADLESS | NATIVE == REQUIRED`. `ctest -N` registers 63 total (58 headless + native/AppKit); the focused `sprite_profile_contract` runs 16/16 in ~0.08 s.
- Affected tests re-run green: `sprite_profile_contract`, `profile_contract`, `profile6_contract`, `tile_plane_contract`, `tile_profile_cram_contract`, `graphics_profile_contract`, `fault_history_contract`.
- No dependency, CMake, native/AppKit, or product-bound change appears in the fix commits.

### New findings

None. No new Critical or Warning was introduced.

---

_Re-reviewed: 2026-12-10_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: quick_
