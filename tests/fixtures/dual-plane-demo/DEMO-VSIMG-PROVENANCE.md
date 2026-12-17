# dual-plane-demo.vsimg provenance

`dual-plane-demo.vsimg` is the committed authored direct-load image for the
VirtuaSaturn profile-11 dual-plane demo. It is a third shipped demo: the
profile-5 `demo.vsimg` and the profile-9 `command-demo.vsimg` remain unchanged.

## Identity

| Property | Value |
|----------|-------|
| Bytes | 1,920 |
| SHA-256 | `a1b779a4bfabb19a3725a1819fe2bbc8cbf7844ff31f4ad824cf0ffa54388f35` |
| ELF SHA-256 (build evidence) | `5cb4eee284e772869379874b448974be0297e4d08c1314f92b1d2c9774809bc5` |
| Entry / image span | `0x06004000` .. `0x06004780` |

The committed bytes are the raw `program.bin` emitted by the fixture build; they
are not hand-edited. The CMake `libretro_smoke` registration re-checks this
digest with `file(SHA256 ...)` and fails configuration on a mismatch.

## Source and recipe

- Source: `tests/fixtures/dual-plane-demo/program.s` (project-authored assembly;
  SHA-256 `d639c4b32c5939f53a25fc33a18f4c1cbb4878dcd661307bb27343f656a6bcdf`).
- Manifest: `tests/fixtures/dual-plane-demo/manifest.json` records the source
  identity, toolchain, recipe, image identity and the `demo_layout` samples the
  smoke test asserts.
- Build command:
  `python3 scripts/build_sh2_tracer.py --fixture dual-plane-demo --output-dir build/dual-plane-demo --verify --self-test`.
- Toolchain: GNU Binutils sh-elf `2.47.20260726` (assembler `as-new`, linker
  `ld-new`, `objcopy`), the pinned repository-local tree.

The fixture builder assembles and links twice and requires identical ELF and raw
image digests, so the committed bytes are reproducible from the tracked source
and the pinned toolchain.

## What the demo shows

NBG0 renders a two-dot checkerboard from map 0. NBG1 renders from its own map 1
(PNT base `0x2000`): a solid opaque band over cell rows 10-11 with transparent
dots elsewhere, so NBG0 shows through where NBG1 is transparent. NBG1 priority 2
sits over NBG0 priority 1. `SCXIN0` advances by 1 and `SCXIN1` by 2 each loop, so
the planes scroll at independent rates; D-pad Left/Right changes only `SCXIN1`.
Each loop writes a four-word record at `0x06020400` (magic `0x56534450`, NBG0
integer scroll, NBG1 integer scroll, loop count) and publishes one frame.

## Paired-run observations

The libretro smoke loads the demo twice at tick 0 and drives the same four runs,
once with no input and once with D-pad Right held. The recorded artifact is the
32-bit FNV-1a digest (offset basis `2166136261`, prime `16777619`) over the
presented RGB565 frame:

| Run | NBG0 scroll | NBG1 scroll | NBG0 sample | NBG1 sample | Frame digest |
|-----|-------------|-------------|-------------|-------------|--------------|
| No input (4 runs) | 10 | 20 | 2016 | 31 | 929482885 |
| Right held (4 runs) | 10 | 100 | 2016 | 2016 | 3666179461 |
| No input (8 runs) | 23 | 46 | 63488 | 31 | 3708032709 |

The NBG0 scroll and NBG0 sample are unchanged under Right; the NBG1 scroll, the
NBG1 sample and the frame digest differ, and the longer run advances NBG0. These
are software-model observations, not hardware timing.

## Redistribution

The image is project-authored original content: original assembly, register
tuple, colour literals, cell/PNT patterns and record layout authored for this
project. No SDK, firmware, retail disc, save, sound driver, sample or
third-party fixture content is included. It is licensed under Apache-2.0 (see
`LICENSE` and `NOTICE`). This statement is not legal clearance or proof of
ownership and grants no rights in third-party material.
