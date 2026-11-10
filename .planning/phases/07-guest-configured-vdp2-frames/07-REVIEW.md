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
  critical: 0
  warning: 0
  info: 0
  total: 0
  necessity: 0
status: clean
original_findings:
  critical: 1
  warning: 0
  info: 0
  total: 1
resolution_reviewed_at: 2026-11-10T21:00:00Z
resolution_files_reviewed: 2
resolution_files_reviewed_list:
  - src/core.c
  - tests/vdp2_frame_contract.c
resolution_status: fixed_confirmed
fix_report: 07-REVIEW-FIX.md
---

# Phase 07: Code Review Report

**Reviewed:** 2026-11-10T20:52:25Z
**Depth:** standard
**Files Reviewed:** 14
**Status:** issues_found

## Summary

The original standard review covered 14 scoped source files and recorded CR-01, preserved below. A narrow independent resolution review of `src/core.c` and `tests/vdp2_frame_contract.c` confirmed the committed correction and its contract probes. CR-01 is resolved; the resolution review did not repeat the full phase audit or rerun tests.

**Fix resolution:** The fixer's focused, native and sanitizer checks are recorded in [07-REVIEW-FIX.md](07-REVIEW-FIX.md). Independent semantic confirmation is recorded below; those checks were not rerun.

## Critical Issues

### CR-01: VDP2 register masks reject valid fields and admit reserved bits

**Resolution:** This preserves the original finding; it was fixed in `c05626f` and independently confirmed below.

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

## Independent Fix Confirmation

**Reviewed:** 2026-11-10T21:00:00Z

**Scope:** `c05626f` changes to `src/core.c` and `tests/vdp2_frame_contract.c`, plus the relevant write and frame-publication paths. This is a narrow CR-01 resolution review; the original 14-file review remains the phase-wide review.

The three corrected masks match the cited VDP2 manual fields: `TVMD` includes defined `BDCLMD` bit 8 (`0x81f7`); `BGON` excludes reserved bit 13 (`0x1f3f`); and `CHCTLA` excludes reserved bit 14 (`0x3f7f`). See [TVMD §2.4](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p02_40.htm), [BGON §4.1](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p04_10.htm), and [CHCTLA §4.5](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p04_50.htm). The write path checks every halfword against its mask before committing any register word, so rejected reserved-bit writes fault without partial mutation.

The retained regression at `tests/vdp2_frame_contract.c:325-359` writes `TVMD=0x8100`, confirms the advance reaches its budget without a guest fault, and expects public frame-copy to return `VS_UNSUPPORTED` while preserving caller outputs. The reserved `BGON=0x2000` and `CHCTLA=0x4000` probes at `:407-445` assert a data-range guest fault and the previously published red pixel, covering atomic rejection and preserved frame state. Existing display-bit-15 setup/output and invalid second-half long-write probes remain in the test. The recorded native and sanitizer results were not rerun for this review-only confirmation.

**Disposition:** CR-01 is fixed and independently confirmed. Current findings: 0.
