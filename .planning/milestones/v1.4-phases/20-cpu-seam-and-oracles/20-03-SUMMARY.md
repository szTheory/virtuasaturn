---
phase: 20-cpu-seam-and-oracles
plan: 03
subsystem: cpu-decoder
tags: [CPU-02, decoder, objdump-oracle, mutation-control]
requires: [20-02]
provides:
  - src/sh2_decode.h (vs_sh2_insn, vs_sh2_form, VS_SH2_FORM_LIST, 142 forms plus INVALID)
  - src/sh2_decode.c (vs_sh2_decode, pure switch decoder)
  - tests/sh2_decode_dump.c (per-word dumper)
  - tests/sh2_decode_oracle.py (65,536-word comparison against the pinned objdump, mutant control, exit 77 path)
  - tests/sh2_decode_forms.py (manual-derived form table, no imports)
  - CMake build targets sh2_decode_dump and sh2_decode_dump_mutant (no registration)
affects: [20-07, 20-09]
tech-stack:
  added: []
  patterns: [textual include through angle brackets so a generated mutant directory shadows the decoder, configure-time one-literal mutant]
key-files:
  created:
    - src/sh2_decode.h
    - src/sh2_decode.c
    - tests/sh2_decode_dump.c
    - tests/sh2_decode_oracle.py
    - tests/sh2_decode_forms.py
  modified:
    - CMakeLists.txt
key-decisions:
  - "Decoder dispatch is a switch on the high nibble with a full-constant case per row inside each arm (masks f00f, f0ff, ff00, ffff); every row constant is unique, which lets the mutant replace exactly one literal"
  - "Mutant replaces `case 0x300cu:` with `case 0x3001u:` so the ADD Rm,Rn row accepts the wrong words; the control needs exit 1 with decode_mismatch"
  - "FORMS spells BT/S and BF/S as bt.s and bf.s because that is the pinned disassembler's mnemonic spelling (formatting convention only; validity and fields were not taken from it)"
  - "The oracle also checks n and m against the word bits for all 65,536 words and that unused imm/disp fields are zero, independent of objdump"
requirements-addressed: [CPU-02]
status: complete
commits: 3
plan_head_before: b10fdb97a38b4036ecea69674b5a212eda6cd828
plan_head_after: a3ba5e15754bd21bfc5f5def8024bbd6cd475e0f
actuals:
  tokens: 12400
  tasks: 3
  commits: 3
---

# Phase 20 Plan 03: Pure SH-2 decoder and objdump oracle Summary

A pure 142-form SH-2 decoder (`vs_sh2_decode`) that agrees with the pinned `objdump -m sh2` on validity and operand text for all 65,536 words (53,752 valid, 11,784 invalid), plus a generated one-row mutant that the oracle rejects with `decode_mismatch`.

Launch or selection change: no. CMakeLists.txt gained two `add_executable` targets and configure-time mutant generation only; no `add_test`, no `set_tests_properties`, no HEADLESS or REQUIRED edit, no shared module edited.

## What was built

- Task 1 (tracer, bff3f10): full 142-form header with include guard and `_Static_assert(VS_SH2_FORM_COUNT == 143)`, a five-form decoder, the dumper, and the oracle in subset mode. Subset passed on 16,385 decoder-valid words; altering the NOP row constant in a scratch copy failed with `decode_mismatch`.
- Task 2 (5958b81): all 142 rows, each with the instruction named in its comment, and the complete FORMS table. Full mode passed on the sanitized dumper (ASan and UBSan, halting) and on the plain dumper.
- Task 3 (a3ba5e1): configure-time mutant and the two CMake targets. The control passes only when the mutant fails with `decode_mismatch`.

## Verification record

- `python3 -B tests/launch_guard_scan.py tests/sh2_decode_oracle.py tests/sh2_decode_dump.c` printed `launch_guard_scan: pass files=2` before the first run and again before the task 3 run. The oracle was not edited after the first guard run, and the guard's `--self-test` printed `self-test pass cases=20`.
- Full mode, sanitized dumper: `sh2_decode_oracle: pass valid=53752 invalid=11784 forms=142`.
- Full mode with mutant control (tree build/phase20-oracle, AppKit and native tests confirmed OFF in the cache): pass line plus `sh2_decode_oracle: mutant rejected code=decode_mismatch`. The mutant alone gives exit 1 with `decode_mismatch`, first offending word 3001 (accepted by the mutant, `.word` in objdump).
- Mutant source differs from the real one in exactly 2 diff lines. `git diff -U0 HEAD -- CMakeLists.txt` has 0 added `add_test` lines (a scratch copy with one added line prints 1).
- CMake FATAL_ERROR guard demonstrated once with `cmake -P` on a scratch copy using a literal that occurs zero times: `expected exactly one occurrence of the mutated literal, found 0`.
- Double include of the header compiles; with the guard lines removed the same compile fails (redefinition errors).
- Lint mutation: appending an `import` line to the forms file made the oracle exit 1 with `lint_forms_import` (file restored).
- `grep -c '^#include' src/sh2_decode.c` is 1; no `core.h`/`core.c` reference; no opcode-indexed subscript.

## Measured wall time (input to the plan 20-07 TIMEOUT rule)

| Run | elapsed_s |
|-----|-----------|
| subset, plain dumper (tracer) | 0.39 |
| full, sanitized dumper | 0.62 |
| full, plain dumper (-O2) | 0.46 |
| full, sanitized build tree dumper plus mutant control | 0.93 |

The objdump sweep is the dominant cost; the whole oracle stays under one second here.

## Deviations from Plan

None in behavior. Notes:

- The oracle's mutant control and `--mutant-dumper` option were written during Task 1 together with the rest of the runner rather than added in Task 3, so Task 3 changed only CMakeLists.txt. Task 3's verify covers the control.
- The mutant literal is a `case` constant rather than a mask literal; the decoder uses full constants per row, so it is unique by construction.
- Manual and objdump never disagreed on a word. The only mismatch met was the objdump spelling `bt.s`/`bf.s` for the manual's BT/S and BF/S, handled as a spelling convention in the table.

## Known Stubs

None.

## Threat Flags

None. The only new process-launching code is `tests/sh2_decode_oracle.py`, which starts the pinned objdump by absolute path and the given dumper through argv lists with a reduced environment, a deadline and RLIMIT_FSIZE; it is item (h) of plan 20-07's review list.

## Self-Check: PASSED

- FOUND: src/sh2_decode.h, src/sh2_decode.c, tests/sh2_decode_dump.c, tests/sh2_decode_oracle.py, tests/sh2_decode_forms.py
- FOUND commits: bff3f10, 5958b81, a3ba5e1
