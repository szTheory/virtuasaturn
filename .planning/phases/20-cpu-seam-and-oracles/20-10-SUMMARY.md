---
phase: 20-cpu-seam-and-oracles
plan: 10
subsystem: kernel-oracle
tags: [ORC-01, ORC-02, sh-elf-gcc, host-sanitized-vectors, ub-probe, reproducible-images]
requires: [20-04]
provides:
  - six more original freestanding kernels (shifts_rotates, multiply_divide, narrow_memory, compare_test, call_chain, dense_switch)
  - tests/kernels/probe/ub_probe.c (host-only halting signed-overflow probe)
  - scripts/build_sh2_kernels.py with KERNELS of seven, bounded parallel host builds, probe check, O0 cross-check, kernel_image_size and kernel_sections checks
  - expected-vectors.json and provenance.json for seven kernels
affects: [20-07, 20-08]
tech-stack:
  added: []
  patterns: [ThreadPoolExecutor with 4 workers over argv-list children, per-kernel output directories, O0 versus O2 sanitized words as UB-free evidence]
key-files:
  created:
    - tests/kernels/shifts_rotates.c
    - tests/kernels/multiply_divide.c
    - tests/kernels/narrow_memory.c
    - tests/kernels/compare_test.c
    - tests/kernels/call_chain.c
    - tests/kernels/dense_switch.c
    - tests/kernels/probe/ub_probe.c
  modified:
    - scripts/build_sh2_kernels.py
    - tests/kernels/expected-vectors.json
    - tests/kernels/provenance.json
key-decisions:
  - "Arithmetic right shift in shifts_rotates is built from a logical shift plus a sign-fill mask, so no signed right shift (implementation-defined) appears in any kernel"
  - "The probe is compiled with the full expectation flags and must give a nonzero status, a 'runtime error' report in captured stderr and no second marker; the report is read internally and never echoed"
  - "Section check admits only .text and .rodata by name (matches the one-kernel baseline listing); any other section, including .data or .bss, is kernel_sections"
  - "Host builds run in parallel (max 4), the sh-elf builds stay sequential; the pass line now names all seven kernels"
requirements-addressed: [ORC-01, ORC-02]
status: complete
commits: 2
plan_head_before: 622322585b0ba9dd9083cb4dda9b309105550f78
plan_head_after: 2f548575f2e7633dee6e867f9231364dd8099d67
actuals:
  tokens: 21000
  tasks: 2
  commits: 2
---

# Phase 20 Plan 10: Seven-kernel set Summary

Seven original freestanding kernels now build reproducibly with the pinned local sh-elf GCC into images of 456 to 1,264 bytes, each with 17 host sanitized result words committed and matching an -O0 sanitized build, plus a host-only probe that halts under the same flags.

Launch or selection change to the gate: no; new process-launching code: yes (extended build_sh2_kernels.py), listed in 20-07. No `add_test`, CMake, check.py or src edit (`git status --short -- src include CMakeLists.txt scripts/check.py` empty).

## What was built

- Task 1 (e0320f3): six kernels, `ub_probe.c`, `KERNELS` of seven, `--host-only` prints `kernel=NAME words=17` for every kernel and `no-vector kernel=NAME` where no entry exists. All seven build under `-Wall -Wextra -Wpedantic -Werror` with halting address and undefined sanitizers and print identical words on two runs.
- Task 2 (2f54857): bounded parallel host builds, probe check, O0 cross-check in `--regenerate`, size and section checks, two new self-test controls, regenerated vectors and provenance.

| Kernel | Image bytes | Mnemonics outside executed set |
|---|---|---|
| arith_logic | 1,100 (digest unchanged) | 23 |
| shifts_rotates | 1,044 | 26 |
| multiply_divide | 1,264 | 25 |
| narrow_memory | 1,016 | 15 |
| compare_test | 1,208 | 25 |
| call_chain | 652 | 17 |
| dense_switch | 456 | 28 |

All images are under the 4,096 byte bound (never raised) and every one holds unexecuted forms, so the tripwire passes. The dense_switch kernel's table form (offsets in `.text` versus `.rodata`) was not inspected beyond the tripwire; the plan's claim of a read-only data table is not asserted here.

## Verification record

- Launch guard: `launch_guard_scan: pass files=1` before the first run and after every edit of the script; `launch_guard_scan: self-test pass cases=20`.
- `--regenerate` (once): `build_sh2_kernels: regenerated kernels=7`. It cross-checked -O0 against -O2 sanitized words for all seven and would have refused to write on a difference.
- `--verify`: `pass kernels=7 names=arith_logic,...,dense_switch elapsed_s=1.51`, and again `elapsed_s=1.60` after the mutation controls. Two builds in different directories give identical digests (checked inside verify).
- `--self-test`: `self-test pass controls=10` (8 from plan 20-04 plus `kernel_image_size` and `kernel_sections`).
- Mutation controls: one word of a scratch vectors copy altered, `--host-only` exit 1. A comment appended to `dense_switch.c` without regenerating, `--verify` exit 1 (`source_digest_mismatch:dense_switch`); the file was restored with `git checkout -- tests/kernels/dense_switch.c` and verify passed again.
- Acceptance counts: 7 vector entries each with 17 words; provenance has 7 image digests and the 7 tool digests (xgcc, cc1, libgcc.a, as-new, ld-new, objcopy, objdump); `grep -c '/Users/'` on provenance is 0; `grep -c 'Runtime Library Exception'` is 1; tracked-image listing count is 0. The only script-side process that names the probe is a host-compiler argv and the probe binary; no sh-elf command line names it.
- Wall time input for plan 20-07 TIMEOUT rule and plan 20-08 sum rule: `--verify` 1.51 s and 1.60 s. Running sum of sanitized-time inputs known so far against the 14.6 s cap: 20-02 sanitized white-box sweep 0.16 s (as recorded in its summary) + 20-03 full-mode sanitized oracle 0.93 s + this verify 1.60 s = 2.69 s; plan 20-06 adds the contract run. No NO-GO projected.
- No sh-elf image was run on any profile. The compiler tree was present; nothing was rebuilt.

## Deviations from Plan

None - plan executed as written. A previous session ended after Task 1; STATE.md carried an uncommitted hook-written edit (stopped_at and state_head), reviewed and harmless, overwritten by the state updates below. The session was resumed and Task 1 acceptance (seven kernel sources, 17 words each, identical on repeat, no src/CMake/check.py change) was re-checked.

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model. T-20-28: at most 4 workers, per-child deadlines, per-kernel subdirectories. T-20-29: probe must halt and O0 equals O2 before vectors are written. The libgcc position (T-20-12) is recorded in provenance.json; no image, object or archive is tracked.

## Self-Check: PASSED

All ten plan files exist; commits e0320f3 and 2f54857 are ancestors of HEAD.
