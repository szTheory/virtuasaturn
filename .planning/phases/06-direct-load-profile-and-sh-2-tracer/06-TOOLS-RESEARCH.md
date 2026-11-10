# Phase 6: GNU SH-2 Toolchain Probe

**Date:** 2026-11-10
**Scope:** Local build-only validation of GNU Binutils for an original SH-2 direct-load fixture. This is not a CPU implementation, Saturn hardware qualification, or project-license decision.

## Result

**Pass on this host.** On macOS 26.6.2, Darwin `aarch64-apple-darwin25.6.0`, the official Binutils 2.47 source built target `sh-elf` assembler, linker and inspection tools using Apple Clang 21.0.1 and GNU Make 3.81. The tools assembled, linked and converted a 32-byte original probe at the chosen WorkRAM-H candidate address `0x06004000`. This establishes toolchain/build feasibility on this machine only.

## Source and license provenance

- GNU announced Binutils 2.47 on 2026-07-26 and listed `https://sourceware.org/pub/binutils/releases/binutils-2.47.tar.xz` with SHA256 `154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff`. The downloaded archive matched this digest. The detached signature also verified using the GNU keyring fetched from `https://ftp.gnu.org/gnu/gnu-keyring.gpg`; GPG reported a good signature by the release signer, fingerprint `3A24BC1E8FB409FA9F14371813FCEF89DD9E3C4F`, with local trust status `[unknown]`. [CITED: [GNU Binutils 2.47 release announcement](https://sourceware.org/pipermail/binutils/2026-July/150449.html)]
- The source tree includes GPLv3 and LGPLv3 license texts plus component-specific `COPYING` files. Review applicable component notices before distributing any Binutils tool binaries. GNU states that program output is generally not covered by the program's copyright; that does not clear rights in any input source or assets. The probe source and data were authored for this experiment; no SDK, firmware, ROM, or third-party fixture was used. [CITED: [GNU GPL FAQ: program output](https://www.gnu.org/licenses/gpl-faq.html#WhatCaseIsOutputGPL)]

## Build observation

Only `build/research-sh2-toolchain/` was used; `.gitignore` excludes `build/`. No tools were installed outside the repository, and no install step was run.

Configure used:

```sh
cd build/research-sh2-toolchain/work/sh-elf
../../source/binutils-2.47/configure \
  --build=aarch64-apple-darwin25.6.0 \
  --target=sh-elf \
  --prefix="$PWD/../../install" \
  --disable-nls --disable-werror --disable-gprofng \
  --enable-gold=no --with-system-zlib --without-zstd
MAKEINFO=true make -j4 all-binutils all-gas all-ld
```

Configure completed in 4.15 s. The first build took about 54 s and produced all requested executables. Its surrounding `/usr/bin/time -lp` returned status 1 after macOS denied its `sysctl kern.clockrate` query; the build log had no make error, all five executables ran, and a bounded follow-up of the same make targets returned 0 in 0.82 s with everything up to date. Makeinfo was unavailable; `MAKEINFO=true` avoided generating Info manuals. No `make install` was performed.

`all-binutils` also produced companion utility binaries in this ignored build tree; none were installed. Only the five listed tools were used in the probe.

Built tool versions all reported `2.47.20260726`:

| Tool | Build-tree path |
|---|---|
| assembler | `build/research-sh2-toolchain/work/sh-elf/gas/as-new` |
| linker | `build/research-sh2-toolchain/work/sh-elf/ld/ld-new` |
| objcopy | `build/research-sh2-toolchain/work/sh-elf/binutils/objcopy` |
| objdump | `build/research-sh2-toolchain/work/sh-elf/binutils/objdump` |
| readelf | `build/research-sh2-toolchain/work/sh-elf/binutils/readelf` |

## Probe evidence

Original inputs are in ignored `build/research-sh2-toolchain/experiments/probe.s` and `workram-h.ld`. Assembly ran with `as-new --big --isa=sh2`. `readelf -h` on the object reported `ELF32`, `2's complement, big endian`, `Renesas / SuperH SH`, and flags `0x2, sh2`. `readelf -r` showed the two explicit linker relocations:

```text
R_SH_DIR8WPL  literal_word + 0
R_SH_DIR8WPN  branch_target + 0
```

`ld-new -EB --build-id=none -T workram-h.ld -Map=probe.map` linked successfully. The test linker script bounds its memory region to 32 KiB starting at `0x06004000`; the map places `_start` at that base, `.text` at `0x06004000` (28 bytes), `.rodata` at `0x0600401c` (4 bytes), and `__image_end` at `0x06004020`. Both linker assertions passed. This validates the chosen link address and bounded test script, not the physical RAM map.

`objdump -dr` decoded the linked bytes as expected, including:

```text
06004000: e1 2a  mov #42,r1
06004002: d0 02  mov.l 0600400c <local_word>,r0
06004004: 89 01  bt 0600400a
06004010: d0 02  mov.l 0600401c <literal_word>,r0
06004012: 89 01  bt 06004018 <branch_target>
```

Linked `readelf -r` reported no remaining relocations. `objcopy -O binary -S` emitted 32 bytes; SHA256 is `6bfb75ac9af686e464e734b960529340eb9e55e88735177e7ff66ef7336205d9`. ELF SHA256 is `76f120035b06d0f8db298bfbb30f490b8febf15f18b4f381c4bc5fdef710ce8c`. The full map, readelf report, disassembly, source, script, and binary remain in the ignored probe directory.

## Planning guidance and limitations

- Use pinned GNU Binutils 2.47 as a build-only dependency; no second general-purpose assembler or GCC cross compiler was needed for this assembly probe. Keep generated tools under an ignored build prefix. A future installed local path could be `build/sh2-toolchain/bin/sh-elf-{as,ld,objcopy,objdump,readelf}`; the current experiment used the build-tree paths above and did not validate installation/relocation.
- Pass `--big` to `as` and `-EB` to `ld`, and pass `--isa=sh2` so object flags record SH-2. Keep the ELF/map for inspection; bound the raw image using the linker script and an explicit post-`objcopy` size check. GNU documents linker scripts as the memory-layout mechanism and `objcopy -O binary` as a memory dump starting at the lowest copied section load address. [CITED: [SH assembler options](https://sourceware.org/binutils/docs/as/SH-Dependent.html), [linker scripts](https://sourceware.org/binutils/docs/ld/Scripts.html), [objcopy raw output](https://sourceware.org/binutils/docs/binutils/objcopy.html)]
- In these attempts, GAS rejected a short branch to an undefined symbol and a PC-relative literal in another assembler section before link. Ordinary branch labels and literal data in the same section assembled correctly. The linker relocations were therefore exercised with GAS's `.reloc` directive and SH relocation names over original opcode words; keep normal program branches/literal pools local and aligned unless a later source-specific case demonstrates another safe arrangement. The `.reloc` directive is a low-level relocation interface, not a reason to build an assembler. [CITED: [GNU `as` relocation directive](https://sourceware.org/binutils/docs/as/Reloc.html)]
- The explicit `R_SH_DIR8WPL` test initially failed its link-time alignment check when the literal-load instruction was at section offset 2. Aligning that load at offset 0 and the literal data to 4 bytes made the link succeed. Preserve four-byte alignment for SH PC-relative literal-load instruction/pool layout and verify with the map and disassembly.
- No guest execution, emulator run, VDP2/SMPC behavior, physical console, CI integration, other host, or tool installation was tested. The tool build is evidence of assembler/linker feasibility only.
