---
phase: 20-cpu-seam-and-oracles
plan: 04
subsystem: kernel-oracle
tags: [ORC-01, ORC-02, sh-elf-gcc, host-sanitized-vectors, exit-77, kernel-runner]
requires: [20-02]
provides:
  - scripts/build_sh2_kernels.py (verify, host-only, regenerate, self-test; exit 77 for incomplete)
  - tests/kernels/{crt0.S,kernel.h,host_main.c,arith_logic.c} (first original freestanding kernel)
  - tests/kernels/expected-vectors.json (17 host sanitized result words for arith_logic)
  - tests/kernels/provenance.json (compiler pins, tool digests as local measurements, source and image digests)
  - tests/kernel_runner.c (one image on one profile, one JSON line)
  - tests/kernels/README.md (recipe, modes, exit 77 meaning, bounds, libgcc license position)
affects: [20-07, 20-08, 20-10]
tech-stack:
  added: []
  patterns: [admission by digest before any child, reduced child environment, argv-list children in own session with deadlines, host expectation from the same C source under halting sanitizers]
key-files:
  created:
    - scripts/build_sh2_kernels.py
    - tests/kernels/README.md
    - tests/kernels/crt0.S
    - tests/kernels/kernel.h
    - tests/kernels/host_main.c
    - tests/kernels/arith_logic.c
    - tests/kernels/expected-vectors.json
    - tests/kernels/provenance.json
    - tests/kernel_runner.c
  modified: []
key-decisions:
  - "crt0 calls the kernel with jsr through a literal, not bsr: the pinned assembler refuses bsr to an undefined symbol ('displacement to undefined symbol overflows 12-bit field'), with or without -relax. jsr is in the executed set, so start-up still uses only executed forms"
  - "C symbols carry a leading underscore on this target (kernel_main is _kernel_main), contrary to the research note; crt0 references _kernel_main"
  - "host_results is declared extern in kernel.h and defined in host_main.c, not a static array in the header, because a static would give each translation unit its own copy"
  - "KERNEL_OPAQUE (an empty asm statement on table pointers) keeps the optimizer from constant-folding the operand tables, so the target image really performs the arithmetic"
  - "Added --provenance and --vectors options (default the committed files) so self-test controls can pass altered temporary copies"
  - "Admission also compares the as wrapper's baked assembler path with the expected location, so a relocated compiler tree is incomplete (77), not a compile failure"
requirements-addressed: [ORC-01, ORC-02]
status: complete
commits: 2
plan_head_before: 8fc008d59ca7d168c5d48f0ef14462b74e7125d4
plan_head_after: 333758d5295a5dc49d05358f1c4c55772bf2d5ce
actuals:
  tokens: 12700
  tasks: 2
  commits: 2
---

# Phase 20 Plan 04: Kernel build skeleton Summary

An original freestanding C kernel (arith_logic) now builds with the pinned local sh-elf GCC 16.2.0 and binutils 2.47.20260726 into a 1,100 byte image that is identical across two build directories, with a halting-sanitizer host expectation committed, an exit-77 incomplete path, and a runner that executes any image on any profile.

Launch or selection change to the gate: no. New process-launching scripts: yes (`scripts/build_sh2_kernels.py`, `tests/kernel_runner.c` smoke), listed in plan 20-07 items (i) and (j). No `add_test`, CMake or check.py edit. `tests/launch_guard_scan.py --self-test` printed `launch_guard_scan: self-test pass cases=20`.

## What was built

- Task 1 (tracer, f54e03f): crt0 (mov.l literal, jsr with nop slot, sleep, bra), `kernel.h` with `KERNEL_RESULT`, `host_main.c`, `arith_logic.c` (add, sub, negate, and, or, xor, not, shifts, byte swap, 8- and 16-bit sign and zero extension, signed and unsigned compares, rotate checksum into 17 slots), and the builder script. Image 1,100 bytes (bound 4,096); sections `.text` 0x3dc and `.rodata` 0x70 only; ELF `elf32-sh`, `sh2`, entry 0x06004000. The tripwire found 23 mnemonics outside the executed set (for example `sub`, `and`, `xor`, `neg`, `shll2`, `swap.b`, `extu.b`), so the kernel holds forms the core does not execute.
- Task 2 (333758d): `tests/kernel_runner.c` and the README. Keys and exit contract as the plan defined; additional documented conventions: `stop_reason` is -1 when no advance ran and -2 when an advance was refused; a refused create or load prints the line with `load_status` set and exits 0.

## Verification record

- Launch guard before the first run and again after the runner was added: `launch_guard_scan: pass files=1` (script alone, before the first run) and `launch_guard_scan: pass files=2` (script and runner, before the smoke; the script was not edited after the first run).
- Command order: `python3 -B scripts/build_sh2_kernels.py --output-dir build/phase20-kernels/regen --regenerate --host-cc "$(command -v cc)"` ran once first, then `--verify` (`build_sh2_kernels: pass kernels=1 elapsed_s=0.44`), then `--self-test` (`build_sh2_kernels: self-test pass controls=8`).
- Reproducibility: `build/phase20-kernels/out/arith_logic.bin` and `out/repeat/arith_logic.bin` both 1,100 bytes, SHA-256 `3e42b77fca6c89b23eb0076f17a6e24d90b18cf2aad1092a9f3a34a72a51b73e`.
- `--gcc-root /nonexistent` prints `INCOMPLETE:gcc_root_not_default`, exit 77. Without `--output-dir` the script exits 2 before any child starts.
- Tracked-image listing: `git ls-files tests scripts` filtered for `.bin/.elf/.a/.o` prints 0; with one added `x.bin` line it prints 1. `grep -c '/Users/'` over tests/kernels, the script and the runner prints 0 in every file. `expected-vectors.json` holds 17 words; `provenance.json` holds the archive digest once.
- Runner smoke on profile 4 (`build/phase20-kernels/run/kernel_runner --profile 4 --image build/phase20-kernels/run/images/arith_logic.bin`): one JSON line, exit 0, `stop_reason` 3 (guest fault), `fault_kind` 5 (UNKNOWN_OPCODE), `fault_pc` 0x06004018, `fault_opcode` 0x2f86 (`mov.l r8,@-r15`, the first instruction of the kernel's prologue), ticks 5. The first failure is inside the kernel, not in start-up. Usage control (no image) exits 2; a missing image exits 1. No first-failing-run record was written.
- Wall time input for plan 20-07's TIMEOUT rule and plan 20-08's 14.6 s sum rule: one `--verify` run took 0.44 s and 0.81 s (two builds, host build and run included); `--self-test` is a few seconds. No bound is set from this.
- Compiler tree was present; nothing was rebuilt.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] bsr replaced by jsr through a literal in crt0**
- **Found during:** Task 1
- **Issue:** the pinned assembler rejects `bsr kernel_main` for an undefined symbol, with or without `-Wa,-relax`.
- **Fix:** `mov.l literal,r0; jsr @r0; nop`. jsr is in EXECUTED_MNEMONICS and the core implements it (0x400b), so the crt0 constraint (only executed forms) still holds.
- **Files modified:** tests/kernels/crt0.S
- **Commit:** f54e03f

**2. [Rule 1 - Bug] Research claim about C symbol names was wrong**
- **Found during:** Task 1
- **Issue:** the research states C names have no leading underscore; this toolchain emits `_kernel_main`, so the first link failed with an undefined reference.
- **Fix:** crt0 references `_kernel_main`; recorded in crt0 and the README.
- **Commit:** f54e03f

**3. [Rule 3 - Blocking] Script options for hermetic controls**
- **Issue:** the self-test must pass an altered provenance and altered vectors to child runs, which needs a way to name them.
- **Fix:** `--provenance` and `--vectors` options defaulting to the committed files.
- **Commit:** f54e03f

**4. [Rule 3 - Blocking] host_results is extern, not static, in kernel.h**
- **Issue:** a static array in the header is a separate object per translation unit, so host_main.c could not read the kernel's stores.
- **Fix:** extern declaration in the header, definition in host_main.c.
- **Commit:** f54e03f

## Known Stubs

None.

## Threat Flags

None beyond the plan's threat model: the script launches only fixed pinned tools by absolute argv, the host compiler and the host binaries it built; children get `LC_ALL=C` and `PATH=/usr/bin:/bin` only; the output directory must resolve strictly under `build/`.

## Notes for later plans

- libgcc license position recorded in README and provenance; no image or archive is committed.
- GMP/MPFR/MPC provenance is recorded as `unknown`.
- `IMAGE_MAX_BYTES` stays 4,096; `KERNELS` in the script is the tuple plan 20-10 extends.

## Self-Check: PASSED

All nine files exist; commits f54e03f and 333758d are ancestors of HEAD.
