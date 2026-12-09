---
phase: 24-raster-and-scu-registers
reviewed: 2026-12-09T06:47:02Z
depth: standard
files_reviewed: 16
files_reviewed_list:
  - src/scu.c
  - src/scu.h
  - src/core.c
  - include/virtuasaturn/core.h
  - src/headless.c
  - tests/scu_raster_contract.c
  - tests/profile6_contract.c
  - tests/sh2_noncontrol_contract.c
  - tests/installed/consumer.c
  - tests/qualification_evidence_contract.py
  - tests/illegal_slot_mutation_contract.py
  - scripts/check.py
  - scripts/build_sh2_kernels.py
  - scripts/capture_cpu_baseline.py
  - CMakeLists.txt
  - docs/api-contract.md
findings:
  critical: 0
  warning: 2
  info: 6
  total: 8
  necessity: 0
status: issues_found
---

# Phase 24: Code Review Report

**Reviewed:** 2026-12-09T06:47:02Z
**Depth:** standard
**Files Reviewed:** 16
**Status:** issues_found

## Summary

No structural pre-pass (`<structural_findings>`) was supplied, so every finding
below is a narrative finding from direct source review. No blocker could be
proven. The phase-24 core is correct against its pinned contract:

- **SCU window admission.** `vs_scu_in_window` admits only the cache-through
  `[0x25FE0000, 0x25FE0100)` window; `vs_scu_read`/`vs_scu_write` validate width
  and alignment before any mutation, IST is write-protected, IMS stages into
  `pending_ims`/`ims_pending`, T0C masks to 10 bits, and the unimplemented
  IMS pattern is checked before staging. Every refusal sets a typed
  `VS_GUEST_FAULT_SCU_*` and leaves `ims`, `pending_ims`, `ims_pending`, `ist`,
  `t0c` and `t1md` untouched.
- **IMS staging.** `vs_scu_tick` commits the staged mask at the next tick
  boundary, before events, and applies `ist &= ims`. Because the tick runs
  before the CPU step, a guest write during tick N is used by tick N+1's events
  and by no part of tick N. `scu_ordering_case` pins that boundary.
- **Raster alignment.** `phase = tick % 269312`, `line = phase / 1024`,
  `in_line = phase % 1024`; H-Blank at `in_line == 768`, V-Blank-IN at
  `line == 224 && in_line == 0`, V-Blank-OUT at `phase == 0`. The literal
  T0C table (0/1/2/224/225/263 at 0/768/1792/229120/230144/269056; 264/1023
  never) and the TVSTAT words are reproduced exactly by the tick engine.
- **TVSTAT shadow.** The profile-6-only word read at VDP2 offset `0x004` is
  side-effect-free; a longword read falls through to the generic refusal, and a
  guest write is refused (offset `0x004` has no write mask).
- **Public queries and gating.** `vs_raster_profile_get` and
  `vs_instance_interrupt_work_get` check required pointers first, refuse
  non-profile-6 with output unchanged, and are additive. Every new path
  (`vs_scu_*`, TVSTAT, raster tick, SR default, cycle-tuple/bank-B admission) is
  gated on `is_sh2_profile`; profiles 1-5 keep their prior behavior.
- **Gate/compile integration.** `scu.c`/`scu.h` are added to the CMake library,
  `check.py` identities, `capture_cpu_baseline.py` sources, and the
  illegal-slot mutant compile. The headless set is 44 (44 headless + 5 native =
  49 required; 44 + 7 = 51 on Darwin), and the archived phase-21/phase-20 paths
  resolve. `scu_raster_contract` is registered with a 10 s timeout and no
  `vs_build_tree` lock.

The findings are validation/contract-strength issues, not a failure of the
raster or register math.

## Warnings

### WR-01: IMS validation covers only bits 4-15, so upper "unimplemented" bits are accepted and stored

**File:** `src/scu.c:113-120` (check at `:115`)
**Issue:** The IMS gate is `(value & UINT32_C(0x0000fff0)) != UINT32_C(0x0000bff0)`.
Bits 16-31 are not tested, so a longword such as `0x0001BFFF` is accepted,
`pending_ims` is set to it, and the next tick commits `ims = 0x0001BFFF`. The
public `vs_instance_interrupt_work_get` then reports an `ims` value outside the
documented reset pattern and containing a bit the model does not implement.
`docs/api-contract.md:916-919` says "an IMS value that changes the unimplemented
bits return typed faults", which is not enforced for the upper half; the header
comment at `src/scu.h:114` scopes the claim to bits 4-15 only, so the two
contracts already disagree. Current functional impact is limited (IST bits 16-31
are never raised), but `ist &= ims` consumes the full word and Phase 25 will add
more IST bits.
**Fix:** Validate the whole register and stage only the modeled bits, e.g.
```c
if ((value & UINT32_C(0xfffffff0)) != UINT32_C(0x0000bff0)) {
    if (fault_address != NULL) *fault_address = address;
    return VS_GUEST_FAULT_SCU_UNIMPLEMENTED;
}
s->pending_ims = value & UINT32_C(0x0000bfff);
```
(or keep `pending_ims = value` after rejecting `value & 0xffff0000`). Add a
`scu_admission_case` row that writes `0x0001bfff` and expects
`VS_GUEST_FAULT_SCU_UNIMPLEMENTED` with no state change. If the model intends
bits 16-31 to be ignored rather than validated, narrow the api-contract wording
to "bits 4-15" instead.

### WR-02: The TVSTAT contract test never asserts that a guest word write is refused

**File:** `tests/scu_raster_contract.c:382-402`
**Issue:** `docs/api-contract.md:925-927` states "a guest write stays refused",
but `scu_tvstat_read_case` only checks the word read and the longword-read
refusal. A future change that adds `0x004` to `vdp2_register_write_mask` (or
admits a 4-byte read) would pass every current assertion. The code is correct
today (`vdp2_register_write_mask` returns 0 for offset `0x004`, so
`prepare_passive_guest_write` refuses), but the stated contract is unpinned.
**Fix:** Extend the case:
```c
value = 0;
CHECK(vs_core_write(instance, UINT32_C(0x25f80004), 2U, UINT32_C(0xffff)) == 0);
CHECK(read_u16_be(instance->vdp2_registers + 0x004U) == known);
CHECK(vs_core_read(instance, UINT32_C(0x25f80004), 4U, &value) == 0);
```
and, if the refusal kind is part of the contract, assert
`vs_core_data_fault(instance, &fault_address) == VS_GUEST_FAULT_DATA_RANGE`.

## Info

### IN-01: `VS_SCU_FRAME_LINES` is defined but never used

**File:** `src/scu.h:23`
**Issue:** `VS_SCU_FRAME_LINES` (263) has no reference in `src/` or `tests/`;
the frame size is expressed through `VS_SCU_TICKS_PER_FRAME` and the literal
`262` anchor in `vs_raster_profile_get`. Dead macro; either use it in the
raster query/geometry or remove it.
**Fix:** Reference it (e.g. `lines = VS_SCU_FRAME_LINES`) or delete the macro.

### IN-02: Raster constants are duplicated between the tick engine and the public query

**File:** `src/core.c:659-666`; `src/scu.h:22-24`
**Issue:** `vs_raster_profile_get` hard-codes `263`, `224`, `1024`, `768`, `224`,
`262`, `269312` while `src/scu.h` defines `VS_SCU_TICKS_PER_LINE`,
`VS_SCU_FRAME_LINES` and `VS_SCU_TICKS_PER_FRAME`. The literal contract tests
would catch a drift, but the duplication makes a silent divergence between the
advertised policy and the tick engine possible in one edit. Prefer the macros
(or a single shared constants block) so the query and the engine cannot disagree.
**Fix:** Use `VS_SCU_TICKS_PER_LINE`, `VS_SCU_FRAME_LINES` and
`VS_SCU_TICKS_PER_FRAME` in `vs_raster_profile_get`, and define the remaining
line constants (`hblank_tick`, `vblank_in_line`, `vblank_out_line`) in `scu.h`
next to them.

### IN-03: A fresh profile-6 instance does not hold the documented SCU/CPU reset defaults

**File:** `src/core.c:532-540` (create) vs `:477-481` (reset/load)
**Issue:** `vs_instance_create` only zero-fills the instance; `vs_scu_reset` and
the `sr = 0x000000f0` default run only in `clear_execution_state` (reset or
direct load). `vs_instance_interrupt_work_get` and `vs_instance_get_cpu_state`
are callable on a never-loaded profile-6 instance and then report `ims = 0`
(all four modeled sources *enabled*, the opposite of the documented
`0x0000BFFF` reset) and `sr = 0`. `docs/api-contract.md:936-948` ties the reset
defaults to reset/load, so this is defensible, but the observable query state
before the first load is not the reset state and is untested.
**Fix:** Either initialize the profile-6 SCU (`vs_scu_reset`) and SR in
`vs_instance_create`, or document explicitly that create yields a zeroed device
state and that the reset defaults apply only after `vs_instance_reset`/load.
Add a `scu_work_query_case` row that queries a freshly created instance so the
chosen behavior is pinned.

### IN-04: The white-box raster contract relies on a transitive `<string.h>`

**File:** `tests/scu_raster_contract.c:1-13`
**Issue:** The test uses `memset`/`memcmp` but does not include `<string.h>`;
the declarations arrive only because `../src/core.c` (included first) includes
`<string.h>`. Under `-Werror` this is currently fine, but any reorder of the
includes or change to `core.c` breaks the build with an implicit-declaration
error.
**Fix:** Add `#include <string.h>` to `tests/scu_raster_contract.c`.

### IN-05: `vs_scu_read`/`vs_scu_write` do not enforce the window they are named for

**File:** `src/scu.c:82-108`; `src/scu.h:47-53`
**Issue:** Both functions subtract `VS_SCU_REG_BASE` from the raw address and
classify by offset; they never call `vs_scu_in_window`. Both production call
sites gate with `vs_scu_in_window`, but the functions are non-static and are
exported from the installed archive (the header notes this), and the header
describes them as "Guest window admission". A future direct caller that forgets
the gate gets a misleading `VS_GUEST_FAULT_SCU_UNADMITTED` for an address that
is not in the SCU window at all, rather than a generic data-range refusal.
**Fix:** Add a window check at the top of each function and return
`VS_GUEST_FAULT_SCU_UNADMITTED` (or a documented generic kind) when the address
is outside `vs_scu_in_window`, or state the `vs_scu_in_window` precondition in
the header comment.

### IN-06: SCU admission coverage omits the cached alias and wrong-width writes

**File:** `tests/scu_raster_contract.c:290-363`
**Issue:** `scu_admission_case` pins wrong-width/misaligned *reads*, IST writes,
IMS pattern faults and unadmitted offsets, but not (a) a guest access to the
documented-not-admitted `0x05FE....` alias, or (b) a wrong-width *write* to an
admitted register. `docs/api-contract.md:919-920` states the alias is not
admitted, and the header states longword-only admission; neither assertion
would fail if those paths regressed.
**Fix:** Add
`CHECK(vs_core_write(instance, UINT32_C(0x05fe00a0), 4U, UINT32_C(0x0000bfff)) == 0)`
with a no-state-change check, and a `vs_core_write(instance, 0x25fe00a0, 2U, ...) == 0`
expecting `VS_GUEST_FAULT_SCU_ACCESS_WIDTH`.

---

_Reviewed: 2026-12-09T06:47:02Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
