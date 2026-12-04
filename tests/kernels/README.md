# SH-2 comparison kernels

Original freestanding C kernels that give the CPU work its two oracles: a host
expectation and a real instruction stream. A kernel's expected result words come
only from the host build of the same source under halting sanitizers, never from
an sh-elf image and never from a run on a profile under test.

## Files

- `arith_logic.c` (more kernels are added by later plans), `kernel.h`,
  `host_main.c`, `crt0.S`: the sources. Each kernel defines `kernel_main` and
  writes 17 result words through `KERNEL_RESULT(i)`.
- `expected-vectors.json`: the 17 host result words per kernel.
- `provenance.json`: compiler pins, tool digests (local measurements, not
  authenticated proof), source digests and image digests.
- `../kernel_runner.c`: runs one image on one profile and prints one JSON line
  (`--profile N --image PATH`; exit 0 for every guest outcome, 1 for an image
  I/O or size error, 2 for a usage error).

## Recipe

The compiler is a pinned local build (GCC 16.2.0, target sh-elf, m2, big endian,
C only) under `build/research-sh2-gcc/work/gcc`, with the binutils 2.47.20260726
tools under `build/research-sh2-toolchain/work/sh-elf`. Both trees are ignored,
never committed and never shipped. The compiler tree holds absolute paths, so it
is not relocatable; the script locates it relative to the project root and
reports incomplete when it is elsewhere. To rebuild it, follow the owner-approved
recipe in `.planning/research/v1.4-scope/COMPILER-TRIAL.md`.

Per kernel: `xgcc -B<gcc>/ -m2 -mb -O2 -ffreestanding -fno-builtin -fno-pic
-fno-asynchronous-unwind-tables -fno-ident -c`, crt0 assembled with the same
driver, `ld-new -T tests/fixtures/sh2-tracer/workram-h.ld -nostdlib
--no-warn-rwx-segments --no-undefined` with crt0 first and libgcc last, then
`objcopy -O binary`. No debug information is requested, and two builds in
different directories must give identical image digests. C symbols carry a
leading underscore on this target, so crt0 calls `_kernel_main` through jsr and
a literal (the assembler refuses `bsr` to an undefined symbol).

## Script modes

`python3 -B scripts/build_sh2_kernels.py --output-dir build/<dir> MODE`
(`--output-dir` is required and must resolve under `build/`):

- `--verify`: admission, two builds with equal digests, the image size bound,
  the unexecuted-form tripwire, the host sanitized run against
  `expected-vectors.json`, and source and image digests against `provenance.json`.
- `--host-only`: host sanitized build and vector comparison only; touches no
  sh-elf tool and never exits 77.
- `--regenerate`: developer mode and the only mode that writes the committed
  vector and provenance files. Run it once before the first `--verify`.
- `--self-test`: hermetic controls (usage errors, missing compiler, changed tool
  digest, mutated vector, tripwire).

`--verify` and `--record-first-failure` use the committed vector and provenance
files; command-line overrides are refused so those modes cannot replace the
toolchain pins with a file from the build tree.

## Exit 77 means incomplete, not pass

A missing, wrong-version, relocated or digest-changed compiler or tool prints one
`INCOMPLETE:<reason>` line and exits 77. Callers must treat 77 as incomplete and
never as success. Real failures print a short code and exit 1.

## Bounds and what is committed

- Images are bounded at 4,096 bytes (`IMAGE_MAX_BYTES`, including libgcc members
  linked in) by the script and at 65,536 bytes by the linker script.
- The tripwire requires each kernel object to hold at least one instruction
  mnemonic outside the set the core executes today. It proves presence of an
  unexecuted form only; whether the core reaches it is seen by the first failing
  run.
- Committed: sources, recipe, tool digests, source digests, image digests and
  vectors. Never committed: images, linked objects, ELF files, archives and
  `libgcc.a`.
- libgcc license: `libgcc.a` is GPLv3 plus the GCC Runtime Library Exception. No
  image carrying it is committed until a license review is recorded, and this is
  also recorded in `provenance.json`.
