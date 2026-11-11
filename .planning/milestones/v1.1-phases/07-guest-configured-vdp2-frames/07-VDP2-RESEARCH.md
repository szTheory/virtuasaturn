# Phase 7: Guest-configured VDP2 Frames — Research

**Researched:** 2026-11-10  
**Domain:** Sega Saturn VDP2 NBG0 bitmap output  
**Confidence:** MEDIUM (primary historical manuals, accessed through archival mirrors)

**Disposition:** [07-ADVERSARIAL.md](07-ADVERSARIAL.md) resolves the open bank/size
questions, adds required unit coordinate increments, and corrects the blanket
VRAM byte-access claim below. Its exact tuple supersedes preliminary proposals.

## Summary

Recommend one guest-configured NBG0 bitmap path: normal 320×224 non-interlace display, 32768-color direct RGB bitmap backed by the documented 512×256 surface, and a fixed raw RGB555 frame copy. The guest writes the VDP2 registers and VRAM through the SH-2 map. This avoids CRAM palette setup and keeps the renderer bounded. The source establishes the available mode and register behavior; it does not establish our renderer's correctness or Saturn-accurate frame scheduling. [CITED: Sega VDP2 User's Manual ST-58-R2, §§2.1–2.4, 4.2, 4.5, 10.2, 15.2, https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf]

**Primary recommendation:** admit only the register values and accesses below; normalize both documented CPU aliases to one VDP2 state; publish a frame only at a deterministic profile boundary independent of API call chunking.

## Architectural Responsibility Map

VDP2 register/VRAM behavior, display-mode validation, and raw frame generation belong to the canonical machine core. The host only copies and presents completed frames. The synthetic frame cadence is an emulator profile policy, not Saturn timing.

## Project Constraints (from AGENTS.md)

- Keep the core portable C and dependencies small; this source gate adds no dependency.
- Keep deterministic machine behavior separate from host clocks and presentation.
- Keep NTSC/PAL timing distinct from region/area behavior; tie claims to a named profile.
- Do not include firmware, retail content, SDK material, or unlicensed assets.
- Treat unimplemented VDP2 behavior as unsupported; do not claim general VDP2 accuracy.

## Source-Grounded Register Contract

VDP2 manual addresses below are internal offsets. On the SH-2 map, normalize `0x05E00000` and the cache-through alias `0x25E00000` onto the same VRAM, and `0x05F80000` / `0x25F80000` onto the register window. Prefer the cache-through alias for externally updated state; the SCU manual warns cached reads of externally modified regions can be stale. [CITED: Sega SCU User's Manual ST-97-R5, §1.2, pp. 4–6, https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf]

| Purpose | VDP2 offset / SH-2 cache-through address | Width and fields | Recommended admitted value / behavior |
|---|---|---|---|
| TV mode | `0x180000` / `0x25F80000` | 16-bit; `DISP` bit 15, `LSMD` bits 7:6, `VRESO` bits 5:4, `HRESO` bits 2:0 | `0x8000`: normal graphic A, 320 dots, 224 lines, non-interlace, display on. Hardware starts reset at zero (display off); Sega says transition `DISP` 0→1 during V blank. [CITED: VDP2 §§2.1, 2.2, 2.4, pp. 12–17] |
| Screen enable / transparency | `0x180020` / `0x25F80020` | write-only 16-bit; `N0ON` bit 0, `N0TPON` bit 8 | `0x0101`: enable NBG0 and invalidate its transparency code so RGB bit 15 does not make ordinary pixels transparent. Reset is zero. [CITED: VDP2 §4.1, pp. 47–48; §4.6, p. 58] |
| NBG0 bitmap/color | `0x180028` / `0x25F80028` | write-only 16-bit; `N0CHCN` bits 6:4, `N0BMSZ` bits 3:2, `N0BMEN` bit 1, `N0CHSZ` bit 0 | `0x0032` recommended: `N0CHCN=011` for 32768 RGB, bitmap enable 1, size field 00 for 512×256, unused fields zero. Reset is zero. The exact size-code mapping remains an implementation cross-check. [CITED: VDP2 §§4.5, 15.2–15.3, pp. 60, 84–86] |
| Bitmap base | `0x18003C` / `0x25F8003C` (`MPOFN`) | write-only 16-bit; NBG0 offset in bits 2:0 | `0x0000`: base boundary zero; manual formula is offset × `0x20000`. [CITED: VDP2 §4.6, p. 85] |
| NBG0 priority | `0x1800F8` / `0x25F800F8` (`PRINA`) | 16-bit; NBG0 priority bits 2:0 | Set NBG0 priority to 1 (`0x0001`) so the sole enabled opaque layer has nonzero priority. Keep other layers disabled. [CITED: VDP2 §§11.1, 16.2, pp. 223, 194–195] |
| VRAM cycle allocation | `0x180010` / `0x25F80010` (`CYCA0L`); `0x180012` / `0x25F80012` (`CYCA0U`) | write-only 16-bit; four-bit command per T slot | For the recommended single unpartitioned VRAM-A bitmap bank: `CYCA0L=0x44EF` (T0/T1 NBG0 bitmap reads, T2 CPU, T3 no access); `CYCA0U=0xFFFF` (T4–T7 no access). Command values: N0CG=`4`, CPU=`14`, no access=`15`. Recheck the unpartitioned-bank assumption against §3.2 before locking. [CITED: VDP2 §3.3, Table 3.5, pp. 31–39] |

Sega describes VDP2 CPU/DMA access in word or longword units; byte access is not allowed. This profile should admit aligned 16-bit register and pixel writes only, and refuse byte, unaligned, unknown-register, other-layer, palette, and unsupported-mode accesses before mutation. [CITED: VDP2 §§1.2, 3.3, pp. 3, 35]

## Pixel and Frame Contract

- A 512×256 bitmap at 16 bits per dot occupies 256 KiB. A 320×224 normal non-interlace display is documented. With zero scroll, recommend reading the upper-left 320×224 crop: backing row 1024 bytes; exported packed RGB555 row 640 bytes. The crop origin is a profile inference from the selected zero base/scroll, not an independently established hardware measurement. [CITED: VDP2 §§2.1, 4.2, 15.2, pp. 12, 53–54, 94–95]
- Direct 32768-color scroll pixels bypass CRAM. VDP2 word fields are bit 15 transparency, bits 14:10 blue, 9:5 green, and 4:0 red. Recommend raw output as 16-bit words with that Saturn bit layout and big-endian bytes (`00 1F` is full red); clear/ignore the transparency bit in exported RGB555 after N0TPON invalidates the code. [CITED: VDP2 §10.2, p. 218; Renesas SH-1/SH-2 Software Manual Rev. 5, §3.2, p. 17, https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual]
- Direct RGB is preferred over indexed palette for the first path: it avoids CRAM initialization and makes expected pixels independent of palette-index state. This is a scope recommendation from the documented direct-color path. [INFERENCE from VDP2 §§3.4, 10.2]
- Hardware register reset: the cited manual says most VDP2 registers reset to zero; it explicitly documents zero for TVMD, BGON, CHCTLA, MPOFN, and cycle-pattern registers. Emulator policy: initialize modeled registers and VRAM deterministically, with VRAM zeroing clearly labeled as model policy rather than physical power-on behavior. [CITED: VDP2 §§1.2, 2.4, 3.3, 4.1, 4.5, 4.6]
- Make synthetic frames from cumulative deterministic guest progress: publish one complete copied frame at each fixed profile instruction quantum after the NBG0 configuration is valid. Splitting one advance across API calls must produce the same frame sequence and pixels as one combined advance. Latch TVMD display-on until the next synthetic boundary to model the documented “enable in V blank” ordering; explicitly state that this boundary is not hardware V blank or calibrated Saturn time. [INFERENCE from VDP2 §2.4 plus project determinism policy]

## Architecture Pattern

`SH-2 guest writes -> VDP2 allowlisted registers and VRAM -> NBG0 mode validation -> synthetic boundary -> copied 320×224 RGB555 frame`. The host never supplies display registers or paints guest pixels.

## Common Pitfalls

- Treating `320×224` as the bitmap allocation: bitmap storage is 512×256; output geometry is a crop.
- Treating RGB555 as conventional `RRRRRGGGGGBBBBB`: VDP2 stores blue in the high five color bits and red in the low five.
- Ignoring cycle allocation: normal display uses T0–T7 and a 32768-color bitmap needs two NBG0 bitmap reads per cycle; guest CPU VRAM access also needs an admitted slot.
- Calling synthetic repeatability hardware accuracy or a fixed instruction quantum Saturn frame time.

## Validation Architecture

Use existing `./scripts/check.sh` as the project fast command. Add phase tests around guest-issued register writes, independent colored-pixel expectations, crop/stride/byte order, reset/display-off readiness, unsupported access refusal, and equality of frame output across split versus combined advances. No test command was run during this source-only research.

## Security Domain

Treat direct-loaded guest instructions and MMIO writes as untrusted. Bound VRAM addresses to the mapped VDP2 VRAM window, enforce aligned supported widths, and reject unsupported register/mode writes deterministically without partial mutation. No protected input was used.

## Open Questions

1. Verify §3.2's RAMCTL bit interpretation and the exact unpartitioned-bank state before committing `CYCA0L=0x44EF` as the profile cycle table.
2. Independently cross-check that `N0BMSZ=00` selects 512×256 and that base zero yields the intended NBG0 bank mapping.
3. Hardware timing, scanout cadence, and the synthetic frame quantum remain unqualified; no physical console or hardware oracle was used.

## Sources

- [Sega VDP2 User's Manual ST-58-R2-060194](https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf) — §§1.2, 2.1–2.4, 3.1–3.3, 4.1–4.6, 10.2, 11.1, 15.2–15.3, 16.2.
- [Sega SCU User's Manual ST-97-R5-072694](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf) — §1.2, address/cache-through aliases.
- [Renesas SH-1/SH-2/SH-DSP Software Manual Rev. 5](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual) — §3.2, big-endian memory layout.

**Research date:** 2026-11-10  
**Valid until:** Stable historical register facts; recheck only if the admitted mode, hardware profile, or manual revision changes.
