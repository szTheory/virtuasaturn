# demo.vsimg provenance

`demo.vsimg` is the committed authored direct-load image for the VirtuaSaturn
libretro core. It is also the release demo bundled with the core.

## Identity

| Property | Value |
|----------|-------|
| Bytes | 9,024 |
| SHA-256 | `0fad450bc8dd9e90bd0aa6d5286a3db01edf69e2e4c2b76e58a460c36d05fa42` |
| ELF SHA-256 (build evidence) | `c17b777acc7b54cb28a020d20ce9873bbffcadeca5560ac199ae77b8feef98e5` |
| Entry / image span | `0x06004000` .. `0x06006340` |

The committed bytes are the raw `program.bin` emitted by the fixture build; they
are not hand-edited. The CMake `libretro_smoke` registration re-checks this digest
with `file(SHA256 ...)` and fails configuration on a mismatch.

## Source and recipe

- Source: `tests/fixtures/audio-four-cell-game/program.s` (project-authored
  assembly; SHA-256 `bc2620de09d6d27b80ff8e13f314fccb668eee5165714ec616a70dc026d8ad0e`).
- Manifest: `tests/fixtures/audio-four-cell-game/manifest.json` records the
  source identity, strip rule, toolchain, recipe and image identity.
- Build target: `audio_game_fixture` (CMake), which runs
  `scripts/build_sh2_tracer.py --fixture audio-four-cell-game --verify --self-test`.
- Toolchain: GNU Binutils sh-elf `2.47.20260726` (assembler `as-new`, linker
  `ld-new`, `objcopy`), the pinned repository-local tree.

The fixture builder assembles and links twice and requires identical ELF and raw
image digests, so the committed bytes are reproducible from the tracked source
and the pinned toolchain.

## Redistribution

The image is project-authored original content: original assembly, cue formulas
and generated cue tables authored for this project. No SDK, firmware, retail
disc, save, sound driver, sample or third-party fixture content is included. It
is licensed under Apache-2.0 (see `LICENSE` and `NOTICE`). This statement is not
legal clearance or proof of ownership and grants no rights in third-party
material.
