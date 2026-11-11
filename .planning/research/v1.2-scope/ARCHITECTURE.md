# Architecture Recommendation: Bounded VDP1 RGB Sprites

**Scope:** Smallest useful graphics extension after v1.1; research for Phase 11 specification.  
**Confidence:** MEDIUM. The hardware facts below come from Sega manuals in archival mirrors and retained Phase 7 research; no physical-console behavior was observed.

## Observed Project Seams

- `vs_instance` currently owns WorkRAM-H, VDP2 VRAM/registers, a packed frame, and profile-3 SMPC state. It has no direct-load VDP1 VRAM, VDP1 system registers, or VDP1 framebuffer. The 256-byte `vram` member is only the shared diagnostic transfer target. See [`src/core.c`](../../../src/core.c#L28-L55).
- Direct-load guest loads/stores go through explicit memory-window checks. VDP2 has canonical/cache-through aliases and a narrow register whitelist; invalid guest stores fault before mutation. Frame publication is a synthetic 1024-attempt boundary, and the copied API returns a completed 320×224 RGB555_BE frame. See [`src/core.c`](../../../src/core.c#L742-L795), [`src/core.c`](../../../src/core.c#L815-L945), [`src/core.c`](../../../src/core.c#L1248-L1254), and [`core.h`](../../../include/virtuasaturn/core.h#L252-L272).
- The original game is an actual guest program: its SH-2 rules, input polling, and rectangle pixels live in `tests/fixtures/original-game/program.s`; its expected semantic and pixel records are independently checked. It already initializes the admitted VDP2 NBG0 bitmap tuple and the installed public consumer observes guest-produced frames.

## Manual Facts

Sega describes VDP1 normal sprites as fixed-position character patterns, optionally flipped. Its 16-bit RGB mode uses RGB words; `0x0000` is the transparent code and `0x8000` is RGB black. VDP1's normal display mode uses a 512×256, 16-bit framebuffer. The device has two drawing/display buffers, frame switching and erase controls, and a plot-trigger register. These are hardware facts, not yet VirtuaSaturn behavior. See [VDP1 User's Manual ST-013-R3, §§1.1, 2.1, 4.1–4.3, 6.1–6.6](https://antime.kapsi.fi/sega/files/ST-013-R3-061694.pdf), particularly the [command/draw-mode](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_10.htm), [RGB pixel modes](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_36.htm), and [framebuffer switching](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_12.htm) sections.

VDP2 accepts VDP1 16-bit RGB sprite pixels. In mixed RGB/palette sprite mode, the high bit marks RGB data; RGB pixels have no per-pixel priority or color-ratio fields and select sprite priority register 0. VDP2 can rank that sprite surface against NBG0. The manual also covers many additional priorities, layers, color calculations, windows, and shadows; those are not prerequisites for one RGB sprite surface over one NBG0 layer. See [VDP2 User's Manual ST-58-R2, §§9.1–9.2, 11.1, 15.3](https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf), with indexed [sprite data](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_10.htm), [sprite priority](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_20.htm), and [sprite control fields](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p15_30.htm). The existing NBG0 RGB bit-15 transparency handling is separately documented in the retained [Phase 7 source cross-check](../../milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-ADVERSARIAL.md).

## Recommendation (Inference)

Extend the existing direct-load profile additively. Do not create a temporary profile or route gameplay through host drawing. Keep the existing 320×224 copied RGB555_BE API, NBG0 path, CPU, input order, and synthetic frame boundary. The guest should write a small VDP1 command list and RGB pattern data through mapped guest memory. At a documented synthetic frame boundary, the core should process the admitted list into an internal 512×256 RGB sprite surface, clear that surface to transparent for the next publication, compose it with the existing NBG0 image, then atomically publish the completed frame. The host continues to copy/present raw output only.

Admit one normal fixed-size sprite command, 16-bit RGB mode 5, source pattern reads from bounded VDP1 VRAM, sequential command-list traversal with a drawing-end terminator, and a fixed in-frame coordinate subset. Exclude flips initially if they complicate independent pixel expectations. Bound both command count and total pixel visits with named profile limits. Use one admitted VDP2 sprite-control configuration, one sprite priority register (RGB selects register 0), and the existing NBG0 priority; for example, SP0 priority 2 over NBG0 priority 1. Keep VDP2 color calculation, windows, shadows, other sprite types, other layers, and palette/CRAM support disabled. Treat this scheduling, buffer clearing, and work budget as explicit emulator-profile policy, not Saturn timing.

Pixel handling must preserve the distinct meanings: `0x0000` is transparent; `0x8000` is opaque RGB black and carries the RGB format marker; `0x8000..0xffff` are RGB pixels. Do not reuse NBG0's “ignore bit 15” mask on VDP1 sprite data. Convert the selected sprite RGB payload to the existing output format only after composition. Inconsistent RGB values, end codes, and unsupported command fields must not be guessed into visible colors.

## Testable Slices and Acceptance

1. **Memory and lifecycle:** Add the minimal direct-load VDP1 VRAM/register windows, width/alignment rules, reset and successful-reload clearing. Invalid stores fault before changing machine state; public API refusals preserve output buffers and result structs. Preserve profiles 1 and 2.
2. **Bounded command execution:** Run only admitted sequential normal-sprite commands. Validate the full command record, source range, geometry, pixel-work budget, and terminator before committing scratch output. Reject jumps/calls, unsupported command kinds/modes, malformed alignment, out-of-range patterns, and exhausted budgets deterministically; no unbounded link loop or partial published frame.
3. **Composition and output:** Test transparent zero, opaque black, RGB marker handling, sprite-over-NBG0 and uncovered NBG0 pixels with literal values. Keep the same copied frame format and boundary policy. An unsupported active configuration or command returns a typed guest fault or `VS_UNSUPPORTED` according to a spec-defined boundary; copying never exposes stale/partial pixels.
4. **Guest game integration:** Adapt the existing original game so movement changes a guest-written player/collectible sprite while NBG0 remains the guest background. Verify semantic state and literal sprite/background pixels through fresh public-C and relocated installed consumers, including uneven advance partitions, reset/reload, and actual AppKit display capture. No host-side gameplay or raster substitute.

**Completion means:** Existing NBG0-only output stays pixel-identical; the guest can move at least one RGB sprite over it; command work and every memory read are bounded; equal guest inputs and tick requests produce the same frames independent of API chunking; lifecycle reset removes the sprite state; errors leave callers without a half-frame or stale-success result.

## Phase 11 Specification Questions

- Confirm the exact VDP1 guest-visible VRAM extent/aliases and word-only system-register subset, including `TVMR`, `FBCR`, `PTMR`, erase data/area, and any status reads needed by this guest.
- Lock the guest-visible start rule and deterministic policy for buffer clear/swap. Hardware manuals document two buffers, automatic/manual switching, and erase; the proposed single scratch surface is a simplified profile model.
- Verify exact VDP1 normal-sprite command values, link/end behavior, RGB `ECD`/`SPD` settings, and treatment of mode-5 `0x7fff` before fixing the accepted pattern values.
- Verify the complete VDP2 `SPCTL`/`SPCLMD` configuration, `SP0PRIN`, `PRINA`, and disabled color-operation state as one admitted tuple. Keep region choice distinct from NTSC/PAL timing and do not claim hardware accuracy.
- Choose concrete command/pixel budgets against the original guest workload and portable C implementation. Add a typed command-limit/device fault if existing guest-fault kinds cannot distinguish malformed VDP1 work cleanly.

## Compared Scope

VDP1 polygons add edge coverage and rasterization/interpolation without being needed for the current 2D game. A VDP2 tile/name-map path adds character maps, palette/CRAM and more register interactions. Both are credible later graphics slices. Interrupt/timing-first work spans scheduler/device behavior and has no equally direct visible checkpoint in the current synthetic profile. Normal RGB sprites best extend the verified guest-driven game with a second graphics producer while keeping composition and independent pixel expectations small.

**Non-goals:** polygon/textured rendering, VDP2 tile maps or multiple backgrounds, palette/CRAM sprites, alpha/color math, shadows/windows, general VDP1 command links, physical VBlank/frame timing, disc/firmware boot, audio, a new public video format, and any hardware-accuracy claim.
