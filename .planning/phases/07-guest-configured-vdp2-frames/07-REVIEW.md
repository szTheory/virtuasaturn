---
phase: 07-guest-configured-vdp2-frames
reviewed: 2026-11-10T20:52:25Z
depth: standard
files_reviewed: 14
files_reviewed_list:
  - CMakeLists.txt
  - include/virtuasaturn/core.h
  - scripts/build_sh2_tracer.py
  - scripts/check.py
  - src/core.c
  - tests/direct_load_contract.c
  - tests/fixtures/vdp2-frame/manifest.json
  - tests/fixtures/vdp2-frame/program.s
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - tests/profile_contract.c
  - tests/tracer_record.py
  - tests/vdp2_frame_contract.c
  - tests/vdp2_frame_contract_runner.py
findings:
  critical: 1
  warning: 0
  info: 0
  total: 1
  necessity: 0
status: issues_found
---

# Phase 07: Code Review Report

**Reviewed:** 2026-11-10T20:52:25Z
**Depth:** standard
**Files Reviewed:** 14
**Status:** issues_found

## Summary

Reviewed the 14 scoped source files against the Phase 7 VDP2 access and frame contract. One blocker remains: three register masks disagree with documented VDP2 fields, rejecting a valid field and allowing reserved bits to mutate device state.

## Critical Issues

### CR-01: VDP2 register masks reject valid fields and admit reserved bits

**File:** `src/core.c:730-736`
**Issue:** The `TVMD` mask `0x80f7` omits valid `BDCLMD` bit 8, so a guest write such as `TVMD=0x8100` faults as `VS_GUEST_FAULT_DATA_RANGE` instead of recording a recognized configuration that the renderer can report as unsupported. The `BGON` mask `0x3f3f` admits reserved bit 13; the `CHCTLA` mask `0x7f7f` admits reserved bit 14. Those reserved writes currently commit instead of faulting atomically. The manual defines these fields in [§2.4 TV Screen Mode Register](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p02_40.htm), [§4.1 Screen Display Control](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p04_10.htm), and [§4.5 Character Control Register](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p04_50.htm).
**Fix:** Use masks that include each defined field and exclude reserved bits, then assert a valid `BDCLMD` write is accepted and each reserved-bit write faults without changing prior state:

```c
case 0x000U: *out_mask = UINT16_C(0x81f7); return 1; /* TVMD */
case 0x020U: *out_mask = UINT16_C(0x1f3f); return 1; /* BGON */
case 0x028U: *out_mask = UINT16_C(0x3f7f); return 1; /* CHCTLA */
```

---

_Reviewed: 2026-11-10T20:52:25Z_
_Reviewer: the agent (gsd-code-reviewer)_
_Depth: standard_
