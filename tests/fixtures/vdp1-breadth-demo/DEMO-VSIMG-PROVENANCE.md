# vdp1-breadth-demo.vsimg provenance

`vdp1-breadth-demo.vsimg` is the committed authored direct-load image for the
VirtuaSaturn profile-12 VDP1 breadth demo. It is a fourth shipped demo: the
profile-5 `demo.vsimg`, the profile-9 `command-demo.vsimg` and the profile-11
`dual-plane-demo.vsimg` remain unchanged.

## Identity

| Property | Value |
|----------|-------|
| Bytes | 2,948 |
| SHA-256 | `06a7369924fea848ce1d5f2abe7d8e7312d10f1200f995b509edd98111db44bd` |
| ELF SHA-256 (build evidence) | `72a57032a32b1763ac883b51e7afc8a9b289cea3b9bcc75a4a125d2d310507f3` |
| Entry / image span | `0x06004000` .. `0x06004b84` |

The committed bytes are the raw `program.bin` emitted by the fixture build; they
are not hand-edited. The CMake `libretro_smoke` registration re-checks this
digest with `file(SHA256 ...)` and fails configuration on a mismatch.

## Source and recipe

- Source: `tests/fixtures/vdp1-breadth-demo/program.s` (project-authored
  assembly; the manifest records its SHA-256).
- Manifest: `tests/fixtures/vdp1-breadth-demo/manifest.json` records the source
  identity, toolchain, recipe, image identity and the `demo_layout` samples the
  smoke test asserts.
- Build command:
  `python3 scripts/build_sh2_tracer.py --fixture vdp1-breadth-demo --output-dir build/vdp1-breadth-demo --verify --self-test`.
- Toolchain: GNU Binutils sh-elf `2.47.20260726` (assembler `as-new`, linker
  `ld-new`, `objcopy`), the pinned repository-local tree.

The fixture builder assembles and links twice and requires identical ELF and raw
image digests, so the committed bytes are reproducible from the tracked source
and the pinned toolchain.

## What the demo shows

The VDP1 command list is a one-level call/return: record 0 is a JP 2 call whose
`CMDLINK` target is record 2 at `0x05c00040`; that subroutine record draws an 8x8
mode-4 sprite (`CMDPMOD` `0x0020`, `CMDCOLR` `0x1200`, source byte `0x800`,
`CMDXA`/`CMDYA` 100); record 3 at `0x05c00060` is the JP 3 return, and the resume
slot at `0x05c00020` (call-site + `0x20`) is END. A broken call/return therefore
draws no sprite, or reports a typed fault, never a silently wrong one.

The 8x8 source at VDP1 byte `0x800` is one big-endian 16-bit word per dot, with
rows cycling the dots `0x0010`, `0x0040`, `0x0080`, `0x00C0`. Every dot is above
`0x0F`, so a 4bpp decode cannot produce it, and `0x00FF` is never written because
it is the mode-4 end code. `CMDCOLR` `0x1200` supplies bank `0x200`, so the four
dots compose to CRAM indices `0x210`, `0x240`, `0x280` and `0x2C0`. The four
authored RGB555 colours (red `0x001f`, green `0x03e0`, blue `0x7c00`, white
`0x7fff`) are written at those indices through the mode-0 word window and rotated
by `phase % 4` every loop. Composition reads live CRAM, so the sampled pixel
changes while the source bytes never do.

Each loop polls the SMPC INTBACK pad, applies D-pad Left (-1, clamped at zero)
and Right (+1) to the phase, adds one autonomous base step, writes the four CRAM
entries, writes the four-word record at `0x06020400` (magic `0x56534450`, palette
phase, sample dot `0x0010`, loop count) and publishes one frame.

## Paired-run observations

The demo's sample pixel is the top-left sprite pixel at (100,100): its dot is
`0x0010`, which composes to CRAM index `0x210`, so it shows whichever rotated
colour the live palette holds there when the frame is published. The record's
palette phase leads the published frame by one loop because the record is written
before the composition completes; the sample values below are the observed
RGB565 words, not a phase literal.

| Run | Palette phase | Sample dot | Sample pixel (RGB565) |
|-----|---------------|------------|-----------------------|
| No input (4 runs) | 10 | `0x0010` | 2016 (green) |
| Right held (4 runs) | 20 | `0x0010` | 31 (blue) |
| No input (12 runs) | 36 | `0x0010` | 65535 (white) |

The phase advances with no input, advances faster under D-pad Right, and the
sample pixel changes with the phase while the sample dot stays constant. These
are software-model observations, not hardware timing.

## Redistribution

The image is project-authored original content: original assembly, register
tuple, colour literals, dots, call/return list and record layout authored for
this project. No SDK, firmware, retail disc, save, sound driver, sample or
third-party fixture content is included. It is licensed under Apache-2.0 (see
`LICENSE` and `NOTICE`). This statement is not legal clearance or proof of
ownership and grants no rights in third-party material.
