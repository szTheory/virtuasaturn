# Original SH-2 direct-load semantic tracer

This fixture is a small original assembly program for the bounded
`VS_PROFILE_DIRECT_LOAD` software profile. Its purpose is to exercise a selected
instruction and memory subset through the public load, advance and read APIs.
It is not firmware, an SDK sample, retail software, or a Saturn boot image.

## Offline build and evidence

The local developer commands are:

```sh
./scripts/check.sh --headless
./scripts/check.sh --headless --sanitize
```

Both commands build the `sh2_tracer_fixture` target through the repository's
offline builder. It reuses the already-built repository-local GNU Binutils
`sh-elf` tools pinned in the planning record, version `2.47.20260726`; it does
not fetch, install, or select a fallback assembler. The builder assembles and
links twice in separate output directories and requires matching ELF and raw
image digests. Generated ELF, raw image, linker map, disassembly, section and
build-evidence files stay under the ignored
`build/{headless,headless-sanitize}/fixtures/sh2-tracer/` directories. The
[manifest](manifest.json) records exact source,
linker, tool source archive, image identity and recipe facts.

The source archive is `binutils-2.47.tar.xz`, published at
[sourceware.org](https://sourceware.org/pub/binutils/releases/binutils-2.47.tar.xz),
with SHA-256 `154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff`.
The detached signature was verified against the local GNU keyring used by the
tool research; trust in that local keyring remains unknown. No tool binaries
are copied into this fixture or distributed by its build recipe.

## Source and map review

[`program.s`](program.s) is authored source. The [linker script](workram-h.ld)
places `_start` at `0x06004000`, within the selected 64 KiB image region. The
admitted ELF and map place the image at `0x06004000..0x06004128` (296 bytes),
keep the 14 result words in `0x06020000..0x06020044`, and reserve stack
`0x060f0000..0x06100000`. The link-time assertions for entry, image capacity,
region, stack separation, result bounds and stack size evaluate true. These
addresses and caps are profile policy, not general Saturn reset or memory-map
claims.

The image tests selected immediate/register arithmetic; signed byte and word
loads; big-endian byte/word composition; canonical and cache-through software
alias reads; `CMP/EQ`, signed `CMP/GE`, `BT` and `BF`; `BRA`, `BSR`, `JSR` and
`RTS` delay slots; a PC-relative signed `MOV.W`; `NOP`; and terminal `SLEEP`.
The 14 expected words and opcode/slot records are literal values in the
manifest. The source/listing trace reaches these stores and `SLEEP` after 94
instruction-dispatch attempts. The source-review basis for the count is not a
claim about SH-2 hardware cycles. A bad-branch loop is present as a sentinel;
the intended trace does not take it.

The [Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual)
is cited for instruction encodings, signed loads, comparison operand order,
big-endian memory and delayed branches. The [Sega SCU User's Manual, §1.2 and
Figures 1.3/1.5](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf) is
cited for WorkRAM-H capacity and the documented address windows. These are
source facts used to choose the fixture and profile; neither citation proves
this implementation matches hardware.

## Evidence boundaries and rights

The build records show what the pinned local tools produced from the tracked
source and linker script. The public headless process record shows the result
of this implementation running the assembled image through its public API.
The expected values are manual/source-derived literals; they are not learned
from the emulator. Native and ASan/UBSan passes establish only the tests and
host/tool tuple they ran.

There is no Saturn hardware execution, cycle or video timing measurement,
normal IPL/firmware/disc boot, gameplay or broad compatibility evidence here.
Video and audio are unavailable, and the synthetic unit counts dispatch
attempts rather than hardware cycles. Matching image digests establish artifact
identity, not semantic correctness, legal rights or independent hardware truth.

The project owner authorized local development and verification use in this
repository. The assembly and numeric test data are original project work, and
the fixture includes no protected firmware, SDK, retail disc, save or third-
party test content. This record is not legal clearance or proof of ownership.
Original project-authored source, generated images and assembled output are
licensed under Apache-2.0 (see LICENSE and NOTICE); this README and the manifest
grant no rights in third-party material. GNU tool source/signature provenance is
separate from rights in the fixture inputs and outputs.
