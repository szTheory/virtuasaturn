# command-demo.vsimg provenance

`command-demo.vsimg` is the committed authored direct-load image for the
VirtuaSaturn profile-9 command-list demo. It is a second shipped demo: the
profile-5 `demo.vsimg` remains the default member and is unchanged.

## Identity

| Property | Value |
|----------|-------|
| Bytes | 2,144 |
| SHA-256 | `79505e9c4709822425137d4449ea6b7f7ebf8d671721a8d79e690db6799e20a5` |
| ELF SHA-256 (build evidence) | `4ed637eecaefbe160ac5d8837752a538b46b491bb16e5fee620dbd33412d6322` |
| Entry / image span | `0x06004000` .. `0x06004860` |

The committed bytes are the raw `program.bin` emitted by the fixture build; they
are not hand-edited. The CMake `libretro_smoke` registration re-checks this
digest with `file(SHA256 ...)` and fails configuration on a mismatch.

## Source and recipe

- Source: `tests/fixtures/command-demo/program.s` (project-authored assembly;
  SHA-256 `bcb23c48a5e91b1fcf230e031adb60f49728e4b41f13a1f0c6cea7c7beab5a1f`).
- Manifest: `tests/fixtures/command-demo/manifest.json` records the source
  identity, toolchain, recipe, image identity and the `demo_layout` samples the
  smoke test asserts.
- Build command:
  `python3 scripts/build_sh2_tracer.py --fixture command-demo --output-dir build/command-demo --verify --self-test`.
- Toolchain: GNU Binutils sh-elf `2.47.20260726` (assembler `as-new`, linker
  `ld-new`, `objcopy`), the pinned repository-local tree.

The fixture builder assembles and links twice and requires identical ELF and raw
image digests, so the committed bytes are reproducible from the tracked source
and the pinned toolchain.

## Redistribution

The image is project-authored original content: original assembly, register
tuple, colour literals, cell/PNT patterns and record layout authored for this
project. No SDK, firmware, retail disc, save, sound driver, sample or
third-party fixture content is included. It is licensed under Apache-2.0 (see
`LICENSE` and `NOTICE`). This statement is not legal clearance or proof of
ownership and grants no rights in third-party material.
