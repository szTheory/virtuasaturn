# SH-2 comparison kernels

Original freestanding C kernels that give the CPU work its two oracles: a host
expectation and a real instruction stream. A kernel's expected result words come
only from the host build of the same source under halting sanitizers, never from
an sh-elf image. The seven historical kernels retain their Phase 20 source/image
digest checks and historical failure outcomes are no longer pinned. The
registered profile-6 oracle compares all eight admitted kernels, including the
seven historical sources, with freshly rebuilt host expectations. Historical
source/image digests and the first-failure record remain unchanged.

## Files

- `arith_logic.c` and the later current `noncontrol_results.c`, `kernel.h`,
  `host_main.c`, `crt0.S`: the sources. Each kernel defines `kernel_main` and
  writes 17 result words through `KERNEL_RESULT(i)`.
- `expected-vectors.json`: the 17 host result words per kernel, with a distinct
  current row for `noncontrol_results`.
- `provenance.json`: compiler pins, tool digests (local measurements, not
  authenticated proof), source digests, image digests, historical tripwire
  records and the current case's measured disassembly mnemonics.
- `../kernel_runner.c`: runs one image on one profile and prints one JSON line
  (`--profile N --image PATH`; exit 0 for every guest outcome, 1 for an image
  I/O or size error, 2 for a usage error).
- `oracle-coverage.json`: generated separately in
  `build/headless/sh2-kernel-oracle/` and
  `build/headless-sanitize/sh2-kernel-oracle/` after all comparisons and the
  semantic inventory pass. Each row names one canonical form, whether the
  manual-derived contract has a semantic vector for it, and which compiled
  kernels actually dispatched it. `forms_without_semantic_check` explicitly
  lists any form without a manual vector.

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
  the historical unexecuted-form tripwire, the host sanitized run against
  `expected-vectors.json`, and source/image digests against `provenance.json`.
  In the registered runner form, it checks the historical seven digests and
  compares all eight kernel results against independently rebuilt host words.
  Every run must load, stop waiting for an interrupt without a guest fault, and
  return exactly 17 valid words.
- The registered oracle also runs the admitted sibling
  `sh2_noncontrol_contract --report-forms` and, for each image, compares the
  batched runner with its opt-in `--trace-forms` run. Trace IDs come from the
  word fetched at the CPU's pre-dispatch PC only when that one-tick slice really
  consumed an instruction. Traces show dispatch; the manual-derived vectors
  provide the semantic checks. Neither is hardware evidence.
- A new verification attempt removes its prior `oracle-coverage.json` before
  work starts. The report is written only after all result, trace and semantic
  checks pass, so a failed run cannot leave an old success receipt.
- `--host-only`: host sanitized build and vector comparison only; touches no
  sh-elf tool and never exits 77.
- `--regenerate`: developer mode and the only mode that writes the committed
  vector and provenance files. It first checks that the seven historical vectors,
  source/image digests, shared support digests and Phase 20 digest record still
  match, then adds only the current row.
- `--self-test`: hermetic controls (usage errors, missing compiler, changed tool
  digest, historical digest mutation, full kernel-set and result failure cases,
  malformed/duplicate form IDs, missing manual evidence and path confinement).
  These controls do not start a guest.

`--verify` and `--record-first-failure` use the committed vector and provenance
files; command-line overrides are refused so those modes cannot replace the
toolchain pins with a file from the build tree.

## Profile-6 guest proof

The fixture-free `profile6_guest_proof` CTest runs
`scripts/build_sh2_kernels.py --verify-profile6-proof --public-runner` against
the public `virtuasaturn-sh2-run` target. The tool admits only that executable
from `build/headless/` or `build/headless-sanitize/`, with both AppKit and native
test cache switches positively OFF. It builds two copies of the original
big-endian assembly guest in separate build-owned directories, checks the ELF
entry, sections, fixed source-layout symbols, vector table entries, equal image
digests and the existing 4,096-byte image limit. The guest's literal exception
words and expected labels are committed in
`tests/fixtures/profile6-exception/expected.json` before any runner invocation.

The guest executes TRAPA #32, the Phase 22 literal INVALID word `0x0000`, and a
TRAPA #33 placed in the slot of a taken BRA. It records each handler marker,
original stacked PC/SR, return marker, and a final marker at `0x06020000`. The
expected vector and saved-PC rules cite the Renesas SH-2 manuals retained by
Phase 22: [SH-2 SH7047 Group Hardware Manual, §§5.1.3 and 5.5–5.6](https://www.renesas.com/en/document/mah/sh-2-sh7047-group-hardware-manual?r=1054726)
and [SH-1/SH-2/SH-DSP Software Manual, §6.1.69](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706).
Vector 4 is `VBR+0x10`, vector 6 is `VBR+0x18`, TRAPA uses `VBR+4*imm`,
and the software model records next-PC, faulting-PC and latched branch-target
values for those three cases. It records the general-illegal PC before changing
that frame value so RTE resumes at the following instruction. The manuals
document the SH-2 CPU; this guest is a software-model check and is not Saturn
hardware evidence.

The same bounded public CLI then runs the existing independently authored
`tests/kernels/noncontrol_results.c` image. The script checks its source and
image against pinned provenance, compares all 17 guest words with a fresh
halting-sanitizer host build and the existing committed host vector, and writes
`profile6-proof.json` only after both positive paths and all three isolated
negative controls pass. Those controls change one expected handler marker, one
saved PC and one C result word; each must fail at its named comparison. The
report records run identities, source/expectation/image digests, ticks, CPU
fields, guest words and exact control outcomes. The proof uses a 200,000 tick
request, a 68-byte result span, a shared seven-second child envelope, a
ten-second CTest limit, and the `vs_build_tree` lock shared with the qualification
validator. It observes only this public software route, not Saturn timing or
hardware behavior.

## Exit 77 means incomplete, not pass

A missing, wrong-version, relocated or digest-changed compiler or tool prints one
`INCOMPLETE:<reason>` line and exits 77. Callers must treat 77 as incomplete and
never as success. Real failures print a short code and exit 1.

## Bounds and what is committed

- Images are bounded at 4,096 bytes (`IMAGE_MAX_BYTES`, including libgcc members
  linked in) by the script and at 65,536 bytes by the linker script.
- The registered `sh2_kernel_oracle` keeps its existing 10-second CTest timeout;
  both runner modes retain the 200,000-tick guest cap. A fault, refused load,
  incomplete/cap stop, malformed result or trace, batch/trace disagreement,
  missing kernel/form, or vector mismatch is a failure.
- `scripts/check.sh --headless` and `scripts/check.sh --headless --sanitize`
  produce non-canonical software evidence. Their CTest selection excludes
  automatic fixtures and contains no native or installed-consumer route. Kernel
  and form agreement makes no Saturn hardware or timing qualification claim.
- Build products and captured output stay under ignored `build/` directories.
  Only source, expected words, provenance and documentation are committed; no
  linked image, object, ELF file, archive or `libgcc.a` is committed.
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
