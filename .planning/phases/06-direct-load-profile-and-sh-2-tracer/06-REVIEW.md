---
phase: 06-direct-load-profile-and-sh-2-tracer
reviewed: 2026-11-10T18:58:58Z
depth: standard
files_reviewed: 15
files_reviewed_list:
  - CMakeLists.txt
  - docs/api-contract.md
  - docs/qualification.md
  - include/virtuasaturn/core.h
  - scripts/build_sh2_tracer.py
  - scripts/check.py
  - src/core.c
  - src/headless.c
  - tests/direct_load_contract.c
  - tests/execution_overflow.c
  - tests/fixtures/sh2-tracer/README.md
  - tests/fixtures/sh2-tracer/manifest.json
  - tests/fixtures/sh2-tracer/program.s
  - tests/fixtures/sh2-tracer/workram-h.ld
  - tests/tracer_record.py
findings:
  critical: 1
  warning: 1
  info: 0
  total: 2
  necessity: 0
status: issues_found
---

# Phase 06: Code Review Report

**Reviewed:** 2026-11-10T18:58:58Z  
**Depth:** standard  
**Files Reviewed:** 15  
**Status:** issues_found

**Scope:** Explicit 15-file source closure from `build/phase6-explicit-review-scope.json`, HEAD `d89e4c8a40bb416517e920be30c9b0c149994148`, against diff base `1ce164d0b314922c27337bc33b743e0812a75333`. The scope is the union of reachable per-plan commits; phase-level summary extraction was partial. Existing native and sanitizer evidence each records 16 required tests run with no failures or skips; those checks were not rerun. Review found no defect in the loader's full-span preflight, direct-load bus bounds, opcode semantics exercised by the tracer, or pending-slot accounting.

## Narrative Findings (AI reviewer)

## Critical Issues

### CR-01: Tracer can block indefinitely while reading a FIFO

**Severity:** BLOCKER  
**File:** `src/headless.c:205,875`  
**Issue:** The new `--tracer` path calls `read_bounded_image`, which uses `fopen` and `fread` for `capacity + 1` bytes. The byte cap does not bound waiting: an image path naming a FIFO whose writer stays open without sending enough bytes or EOF leaves the standalone runner blocked indefinitely. The process-harness deadline only limits tests; it does not bound the runner when invoked directly.  
**Fix:** Reject non-regular input files using a descriptor-based file-type/size check before reading, or add a bounded read deadline. Add a kept-open FIFO negative control so the refusal remains bounded.

## Warnings

### WR-01: Missing local GNU tools prevent the builder's actionable error

**Severity:** WARNING  
**File:** `CMakeLists.txt:87-118`  
**Issue:** The custom command declares the five binaries under the ignored `build/research-sh2-toolchain/...` directory as Make prerequisites. A fresh checkout without those local tools fails on the missing prerequisite before `build_sh2_tracer.py` runs, so its `missing_gnu_tool` message and bootstrap guidance are unreachable. The generated native Makefile in this checkout confirms these paths are direct prerequisites.  
**Fix:** Add tool paths to `DEPENDS` only when they exist at configure time, while always invoking the builder; then a missing tool reaches the builder's explicit setup error. Reconfigure after local tool provisioning so existing tools become tracked dependencies.

---

_Reviewed: 2026-11-10T18:58:58Z_  
_Reviewer: the agent (gsd-code-reviewer)_  
_Depth: standard_
