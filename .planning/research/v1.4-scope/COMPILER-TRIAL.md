# Compiler trial: local C-only sh-elf GCC

**Date:** 2026-12-01. **Authority:** owner approval of 2026-12-01 in [AUTONOMY.md](../../AUTONOMY.md) (signature-checked GNU source, ignored build folders, never committed or shipped; trial before milestone start).
**Verdict: PASS.** [O] unless labelled.

## Source
- `gcc-16.2.0.tar.xz` from `https://ftp.gnu.org/gnu/gcc/gcc-16.2.0/`, 107,200,820 bytes, SHA256 `e6738e29597f733270731aa90600f37ffdc045079dfc27ec7e8192cc81085c3e`.
- Detached signature good against the GNU keyring (`https://ftp.gnu.org/gnu/gnu-keyring.gpg`), key `7F74F97C103468EE5D750B583AB00996FC26A641`, which also appears in the fingerprint list at `https://gcc.gnu.org/mirrors.html`. No further trust path was established.
- [U] GMP 6.3.0, MPFR 4.2.2 and MPC 1.4.1 came from the host package manager; this trial did not verify their provenance. ISL and zstd disabled; system zlib.

## Build
- Host Apple Clang 21.0.0, `aarch64-apple-darwin25.6.0`. Existing Binutils 2.47 `sh-elf` tools from the Phase 6 tree, exposed through prefixed links.
- Configure: `--target=sh-elf --with-cpu=m2 --with-multilib-list=m2 --with-endian=big --enable-languages=c --without-headers --with-newlib --disable-bootstrap --disable-nls --disable-shared --disable-threads --disable-libssp --disable-libquadmath --disable-libgomp --disable-libatomic --disable-lto --disable-plugin --disable-decimal-float --disable-werror --with-system-zlib --without-zstd --without-isl`; `CXXFLAGS="-O2 -fbracket-depth=1024"`.
- `make MAKEINFO=true all-gcc` then `all-target-libgcc`; about 2 minutes, no install step. Trees under ignored `build/research-sh2-gcc/` (1.6 GB, of which source 1.3 GB).

## Checks
Original kernels (multiply, divide, shifts, narrow accesses, dense switch, calls), `-m2 -mb -ffreestanding -fno-builtin`, assembler restricted with `--isa=sh2`, linked at 0x06004000 with libgcc.

| Level | Image bytes | Rebuild identical | Distinct mnemonics | SHA256 prefix |
|---|---|---|---|---|
| O0 | 1924 | yes | 55 | a884d34912b8ede9 |
| O1 | 1096 | yes | 57 | acc5c1ec4c3a6ff9 |
| O2 | 1084 | yes | 56 | 273f298a63d02752 |
| Os | 1048 | yes | 56 | b251204b323f486d |

- ELF flags report sh2 at every level; no undefined symbols. libgcc helpers pulled in: signed and unsigned divide, arithmetic and logical shift.
- Negative control: an SH-4 floating-point instruction is refused under `--isa=sh2`.
- Host build of the same C file at O0 and O2 (UBSan, no recovery) gives identical result words.

## Not shown
- No image was run on the VirtuaSaturn core; it lacks most of these instructions.
- Compiler rebuild reproducibility, other hosts, and coverage of forms GCC does not emit here (for example MAC, TRAPA, RTE) were not tested.
- [I] These kernels are a toolchain probe. Phase 20 writes its comparison kernels fresh, before the new instructions exist.
- [I] libgcc is GPLv3 with the GCC Runtime Library Exception; review before any guest binary containing it is committed or distributed.
