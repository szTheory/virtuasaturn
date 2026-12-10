---
phase: 40-per-sprite-priority
reviewed: 2026-12-10T22:20:25Z
depth: standard
files_reviewed: 5
files_reviewed_list:
  - docs/api-contract.md
  - docs/graphics-profile.md
  - include/virtuasaturn/core.h
  - src/core.c
  - tests/command_profile_contract.c
findings:
  critical: 0
  warning: 3
  info: 1
  total: 4
  necessity: 0
status: issues_found
---

# Phase 40: Code Review Report

**Reviewed:** 2026-12-10T22:20:25Z
**Depth:** standard
**Files Reviewed:** 5
**Status:** issues_found

## Summary

Phase 40 implements profile-9 per-sprite priority: `SPTYPE` 0/1 admission, PR extraction from the surface word (type 0 bits 15-14, type 1 bits 15-13), `PRISA`-`PRISD` field selection, and a per-pixel comparator against the latched `PRINA`. I traced the new code against the gate mapping, the shared `vs_vdp2_priority_sprite_wins` comparator (`src/vdp2.c:119`), the `prepare_passive_guest_write`/`vdp2_register_write_mask` store path, and the SH2 `range_fault` fallback (`src/sh2.c:1309`). The implementation is functionally correct and I found no critical, security, or data-loss defects.

Preservation of profiles 1-8 is intact: profile 8 still requires `SPCTL == 0x0000`, `PRISA == 2`, and the `0xF80F` `CMDCOLR` mask (the new branches are all gated on `is_command_profile`, `src/core.c:150`); the `0x13d34bad` digest covers profiles 1-7 metadata and is unaffected because only the profile-9 machine string changed. The PR register read is bounded (`pr` is 0-7, so `pr_offset` is 0x0f0-0x0f6, inside the 0x100-byte register array), so there is no out-of-range read. I built and ran `command_profile_contract` in both the plain and ASan/UBSan headless trees: all 27 cases pass, and the binary runs in 0.04 s (sanitizer 0.21 s), well under its 10 s timeout.

The findings below are a factual error in the new documentation table and gaps in what the new literal-frame evidence actually proves. No source code changes are required for correctness, but the documentation claim is wrong and the tests give weaker evidence than their names and the contract text imply.

## Warnings

### WR-01: Type-0 priority table row lists a carrier that decodes to the wrong PR index

**File:** `docs/graphics-profile.md:479`
**Issue:** The literal-frame table lists the SPTYPE-0 row as `0 | 3 (`0x6000`) | 1 | sprite above | type 0 reads bits 15-14`. Under the type-0 rule this very row states (bits 15-14), `0x6000` is `01` = PR index **1**, not 3. `0x6000` is the correct type-1 carrier for index 3 (bits 15-13 = `011`), which is why row 475 is correct; the type-0 row reused the type-1 literal. The executable test (`tests/command_profile_contract.c:246-259`) actually uses `CMDCOLR 0xE010`, whose bits 15-14 are `11` = index 3. A reader implementing from this table would select `PRISA` high field (index 1) and get the opposite result, contradicting the stated "sprite above".
**Fix:** Use a type-0 carrier whose bits 15-14 are `11`, matching the executable frame, e.g.:
```markdown
| 0 | 3 (`0xE010`) | 1 | sprite above | type 0 reads bits 15-14 (bit 13 ignored) |
```
(`0xC000` is the minimal carrier; `0xE010` is what `check_priority_type0_extraction` actually runs.)

### WR-02: `priority_zero_transparent` does not discriminate the priority-0 rule it claims to prove

**File:** `tests/command_profile_contract.c:228-242`
**Issue:** The case uses sprite PR index 0 (`CMDCOLR 0x0010`) with `PRINA=1` and asserts the NBG0 colour. Because 0 < 1, the shared comparator returns "NBG0 wins" whether or not the `sprite_field != 0` transparency clause in `vs_vdp2_priority_sprite_wins` (`src/vdp2.c:128`) exists. The case therefore passes if priority-0 transparency is unimplemented (it only proves that a lower priority loses), so the comment "Priority 0 is transparent even when the sprite is opaque" is not established by the assertion.
**Fix:** Add a frame where the rule changes the result: set `prina=0` so both layers are priority 0 and assert `0x0000` (transparent). With the rule, both layers are invisible and the fallback publishes 0; without it, the equal-priority tie gives the sprite and publishes `0x7C1F`.

### WR-03: `PRISA`-`PRISD` field selection is only strongly exercised for PR indices 1-3

**File:** `tests/command_profile_contract.c:142-297` (mapping at `src/core.c:1753-1759`)
**Issue:** The gate mapping has eight entries, but the literal frames strongly discriminate only three of them. PR index 1 is proven by `check_priority_tracer` (`PRISA=0x0200`, high field), index 2 by `check_priority_tie_sprite` (`PRISB=0x0002`, low field), and index 3 by `check_priority_type0_extraction`/`check_priority_above_below_same_frame` (`PRISB=0x0300`, high field). PRISC (indices 4-5) is never selected; PRISD low (index 6) is never selected; PRISA low (index 0) is only used where both fields are 0; and index 7 (`PRISD` high) is asserted only with `PRISD=0`, so a bug that read `PRISC` instead of `PRISD` would also pass. Separately, the "sprite below" pixel at `(0,1)` in `check_priority_above_below_same_frame` publishes the same NBG0 colour whether sprite B is drawn with lower priority or absent, so it does not by itself prove the sprite was present and lost.
**Fix:** Add cases that set distinct nonzero values in `PRISC` and the low field of `PRISD`, and set `PRISD` high nonzero distinct from `PRISC` for the index-7 case, asserting the selected field wins. Add a `PRISA`-low case with a nonzero low field distinct from the high field. This pins all eight offsets (`0x0f0`-`0x0f6`, low/high) rather than a subset.

## Info

### IN-01: SPTYPE refusal text omits the display-disabled bypass

**File:** `docs/graphics-profile.md:436-438`
**Issue:** The section says profile 9 "refuses any other `SPCTL` value with `GRAPHICS_CONFIGURATION` at the `FBCR=3` trigger". `graphics_composition_admitted` returns admitted at `if (tv == 0) return 1;` (`src/core.c:1474`) before evaluating `SPCTL`, so a `TVMD=0000` trigger with `SPCTL=0x0002` publishes a black frame instead of faulting (consistent with the pre-existing "TVMD=0000 ... ignoring inactive controls" policy). The unconditional wording is therefore inaccurate for the display-off path.
**Fix:** Qualify the sentence, e.g. "with display active (`TVMD=0x8000`), refuses any other `SPCTL` value ... at the `FBCR=3` trigger; a `TVMD=0000` trigger composes black and ignores inactive controls."

---

_Reviewed: 2026-12-10T22:20:25Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
