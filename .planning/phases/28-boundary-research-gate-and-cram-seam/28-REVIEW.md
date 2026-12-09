---
phase: 28-boundary-research-gate-and-cram-seam
reviewed: 2026-12-09T18:40:00Z
depth: standard
files_reviewed: 25
files_reviewed_list:
  - CMakeLists.txt
  - README.md
  - docs/qualification.md
  - docs/tile-profile.md
  - include/virtuasaturn/core.h
  - scripts/capture_cpu_baseline.py
  - scripts/check.py
  - src/core.c
  - src/headless.c
  - src/vdp2.c
  - src/vdp2.h
  - tests/audio_fault_contract.c
  - tests/cpu_classify_sweep.c
  - tests/execution_overflow.c
  - tests/graphics_work_overflow.c
  - tests/illegal_slot_mutation_contract.py
  - tests/installed_consumer.py
  - tests/kernel_runner.c
  - tests/profile6_contract.c
  - tests/profile6_mutant_contract.py
  - tests/qualification_evidence_contract.py
  - tests/scu_raster_contract.c
  - tests/sh2_noncontrol_contract.c
  - tests/smpc_contract.c
  - tests/tile_profile_cram_contract.c
findings:
  critical: 0
  warning: 3
  info: 4
  total: 7
  necessity: 0
status: issues_found
---

# Phase 28: Code Review Report

**Reviewed:** 2026-12-09T18:40:00Z
**Depth:** standard
**Files Reviewed:** 25
**Status:** issues_found

## Summary

Scope was the profile-7 boundary, the colour-RAM seam (`src/vdp2.c`/`.h`), the core wiring in `src/core.c`, the `tile_profile_cram_contract` public-API test, the WARNING-2 negative-control class, and the count/identity/doc changes.

The core guest-to-CRAM trust boundary is, on inspection, sound. I traced every path that can reach `vs_vdp2_cram_write`/`vs_vdp2_cram_read` from guest execution:

- All SH-2 word/long loads and stores hit the `address & (width-1)` pre-check in `src/sh2.c` (lines 1079, 1090, 1102, 1120, 1134, 1157, 1267) before `vs_core_read`/`vs_core_write`, so a misaligned word/long is reported as `DATA_ALIGNMENT` and never reaches the truncating `offset / 2U` index computation.
- A byte access reaches the seam only with `size == 1`, which is refused with `CRAM_ACCESS_WIDTH` before any index.
- The exception-frame preflight uses 4-aligned `sr`/`pc` addresses (checked at `src/core.c:1764` and `:1774`), and `commit_passive_guest_write` re-enters the same seam.
- CRAM word indices are bounded: with the full-span window check, a size-2 access has `index <= 2047`, and a size-4 access has `offset <= 0xFFC` so `index+1 <= 2047`; the mirror store `index + 1024` is safe for `index < 1024`. `vs_vdp2` is `calloc`-created and `clear_execution_state` zeroes it on reset/load for profile 7, so there is no uninitialized disclosure.
- The CRAM window (`0x05F00000`/`0x25F00000`, 0x1000 bytes) does not overlap the VDP2 register (`0x05F80000`), VDP2 VRAM (`0x05E00000`/`0x25E00000`), SCU (`0x25FE0000`) or SCSP (`0x25A00000`/`0x25B00000`) windows.
- Profiles 1-6 never enter any new branch: every CRAM branch is gated on `is_tile_profile`, and `is_sh2_profile` now including 7 does not alter the 1-6 predicates. The deliberate `profile6_contract` unknown-id update (7 -> 8) is the only behavior change and it is correct.

I found no Critical defect (no reachable out-of-bounds, misindex, partial commit, or state-disclosure path). The findings below are about defense-in-depth at the seam, one guest-observable behaviour that the documentation and evidence overstate, and several contract-test gaps that weaken what CRAM-01/PROF-02 are shown to guarantee.

Project instructions (`AGENTS.md`, `.claude/CLAUDE.md`) were honored: the review is headless-only, makes no hardware/native claim, and treats the docs as evidence whose accuracy matters.

`necessity-review.md` was read; no necessity findings were identified (the repeated width/window checks are trust-boundary defenses, which the rubric excludes, and the palette/decode helpers are test/Phase-30 seams, also excluded). `necessity: 0`.

## Warnings

### WR-01: CRAM seam relies entirely on callers for alignment; `prepare_passive_guest_write` omits the alignment check the sibling path performs

**File:** `src/vdp2.c:56-99`, `src/core.c:1437-1445`
**Issue:** `vs_vdp2_cram_write`/`vs_vdp2_cram_read` compute `index = offset / 2U` and never reject an odd base-relative offset. They are correct today only because every guest path is alignment-pre-checked upstream by `src/sh2.c`, and the exception-frame path is 4-aligned. This is asymmetric with the adjacent generic register path, where `vdp2_access_pointer` (`src/core.c:1057`) re-checks `(address & (size - 1U)) != 0U`. The CRAM branch in `prepare_passive_guest_write` (`src/core.c:1437-1445`) accepts a size-2/4 CRAM write with **no** alignment re-validation, silently depending on the caller. If a future caller (Phase 29 decode/composition, or a direct test) passes an odd address, the function does not refuse — it truncates and mutates the wrong entry, violating the "a refusal changes no state / misaligned is impossible here" contract stated in `src/vdp2.h:34-47`.
**Fix:** Add the cheap guard at the seam so the safety property is local, not caller-dependent:
```c
if ((address & (uint32_t)(size - 1U)) != 0U)
    return vdp2_refuse(fault_address, address, VS_GUEST_FAULT_CRAM_ACCESS_WIDTH);
```
and mirror the same check in `prepare_passive_guest_write`'s CRAM branch before accepting the write.

### WR-02: A guest span that crosses the window end faults `DATA_RANGE`, not the documented `CRAM_ACCESS_WIDTH`; tests only prove the seam, not guest behavior

**File:** `docs/qualification.md:2161-2164`, `docs/tile-profile.md:96-98`, `src/core.c:1523-1534`, `src/core.c:1670-1685`
**Issue:** Both docs state that "a span crossing the window faults `VS_GUEST_FAULT_CRAM_ACCESS_WIDTH`". That is true only of the direct seam function. From guest execution, `write_guest_data` and `vs_core_read` route to CRAM only when `vs_vdp2_cram_in_window(address, size)` is true; for a 4-byte access at `0x...0FFE` the whole-span check is false, the CRAM branch is skipped, and the access falls through to the generic path, which reports `VS_GUEST_FAULT_DATA_RANGE` (no CRAM fault is set). `check_seam_refusals` (`tests/tile_profile_cram_contract.c:256-259`) exercises only the direct `vs_vdp2_cram_write` call, so the test does not observe the guest-visible behavior the prose describes.
**Fix:** Either (a) make the core branches detect a *partial* CRAM-window overlap and emit `CRAM_ACCESS_WIDTH`, or (b) narrow the prose to say the span-crossing refusal is a property of the seam helper and that a guest straddling access reports `DATA_RANGE`, and add a guest-program test asserting whichever behavior is intended.

### WR-03: Contract-test coverage gaps in `tile_profile_cram_contract`

**File:** `tests/tile_profile_cram_contract.c:215-233`, `:334-365`
**Issue:** The public-API contract leaves several CRAM-01/PROF-02 behaviors unproven:
- `check_profiles_1_6_cram` (line 356) is named for profiles 1-6 but only tests profile 6. CRAM refusal for profiles 1-5 is never exercised, even though the name and the phase decision claim all of 1-6.
- Only CRAM **write** faults are exercised through the guest: byte store (`CRAM_ACCESS_WIDTH`) and CRMD != 0 store (`CRAM_UNSUPPORTED`). The guest **read** fault branches in `vs_core_read` (byte read -> `CRAM_ACCESS_WIDTH`; read with `RAMCTL[13:12] != 00` -> `CRAM_UNSUPPORTED`) are untested end-to-end.
- `expect_fault` checks only the fault tuple. No guest-program test asserts that a *refused* CRAM write leaves CRAM unchanged; the state-unchanged guarantee is proven only at the direct-seam level (`check_seam_refusals`).
**Fix:** Loop profiles 1-5 in `check_profiles_1_6_cram`; add a guest read-byte fault case and a guest read-with-CRMD!=0 case (expected `CRAM_ACCESS_WIDTH`/`CRAM_UNSUPPORTED`); and after a guest byte/CRMD!=0 refused store, read the CRAM word back and assert it is still zero.

## Info

### IN-01: `commit_passive_guest_write` ignores the CRAM seam's return value (latent partial-commit)

**File:** `src/core.c:1487-1493`
**Issue:** The CRAM branch casts the `vs_vdp2_cram_write` result to void and comments "Prepared above, so this cannot refuse". It is correct today because `prepare_passive_guest_write` validates the same size/mode/window predicates. But `vs_core_exception_frame` commits SR then PC; if a future change makes prepare/commit disagree, a refused PC commit would leave a committed SR (partial frame write). This is a defensive gap, not a current bug.
**Fix:** Assert/abort or propagate a failure from `commit_passive_guest_write` so a divergence cannot silently produce a partial commit.

### IN-02: Public-header comments now stale for profile 7

**File:** `include/virtuasaturn/core.h:233-235`, `:272-274`, `:459-463`
**Issue:** `vs_instance_get_cpu_state`, `vs_raster_profile_get`/`vs_instance_interrupt_work_get` and `vs_instance_load_direct` are documented as "Profile 6 only" / "profiles 3, 4, 5 and provisional profile 6". Because `is_sh2_profile`/`is_direct_load_profile` now include 7, all of these also succeed for profile 7 (intended inheritance), so the comments misstate the contract.
**Fix:** Update the comments to say "profiles 6 and 7" (or "built-on-profile-6 profiles") so callers read the real coverage.

### IN-03: `docs/tile-profile.md` compresses the PNCN0 supplement bit layout and drops PR/CC

**File:** `docs/tile-profile.md:76-80`
**Issue:** The pinned contract says "the PNCN0 supplement bits 9-0 carry P[6:4] and C[14:10]". The research record (`28-RESEARCH.md:93`) is more precise: bit 9 = PR, bit 8 = CC, bits 7-5 = P[6:4], bits 4-0 = C[14:10]. The doc's compression omits PR/CC and implies those two bits carry palette/character bits. Phase 29 depends on this record for PNT decode; a wrong bit map shifts palette/character selection.
**Fix:** State the bit map explicitly (PR bit 9, CC bit 8, P[6:4] bits 7-5, C[14:10] bits 4-0) and cite Figure 4.10/pp.73-74 as the research does.

### IN-04: Two minor boundary/robustness nitpicks in `src/vdp2.c`

**File:** `src/vdp2.c:22`, `:110-113`
**Issue:** (a) `vdp2_cram_offset` uses `if (offset > VS_VDP2_CRAM_BYTES) continue;`, so a zero-size access at `base + 0x1000` (one past the window) is classified "in window" by `vs_vdp2_cram_in_window`; no current caller passes size 0, so it is unreachable, but `>=` would be exact. (b) `vs_vdp2_palette_index` performs `palette * 16U + dot` with no masking of the documented 7-bit palette / 4-bit dot, so an out-of-range caller (Phase 30) reads a wrong entry rather than a bounded one.
**Fix:** Use `offset >= VS_VDP2_CRAM_BYTES` for the boundary; document (or mask) the palette/dot ranges in `vs_vdp2_palette_index`.

---

_Reviewed: 2026-12-09T18:40:00Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
