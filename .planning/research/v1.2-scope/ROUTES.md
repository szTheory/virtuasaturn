# Next Milestone Routes

**Project:** VirtuaSaturn  
**Decision:** Candidate next engineering milestone after v1.1  
**Researched:** 2026-11-10  
**Confidence:** MEDIUM (primary historical manuals establish device boundaries; effort and product-value comparisons are project-specific inferences)

## Observations

- **Project state:** v1.1 qualifies a silent original guest on direct-load SH-2, VDP2 NBG0, SMPC input, AppKit, and a relocated consumer. Timing, audio, disc boot, firmware, hardware, and other hosts remain unqualified; no next milestone is active. [Project state](../../PROJECT.md)
- **VDP1/VDP2:** Sega documents guest command and character data in VDP1 VRAM, drawing to VDP1 framebuffers, and VDP2 composition of VDP1 output with scroll planes. A reusable sprite path therefore needs guest commands, framebuffer behavior, and guest-configured composition. [VDP1 manual](https://antime.kapsi.fi/sega/files/ST-013-R3-061694.pdf), [VDP2 manual](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p01_10.htm)
- **Audio:** The SCSP block combines sound RAM, a 68EC000, PCM/FM slots, DSP, and sample-timed output; a truthful slice needs guest-time samples and a raw audio boundary. [SCSP manual](https://www.infochunk.com/saturn/segahtml_en/hard/scsp/hon/p01_10.htm)
- **CD/boot:** The CD system has its own sub-CPU and buffer; normal boot includes system-area, security, area, and initial-program handling. Host parsing alone cannot prove boot. [CD subsystem](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_60.htm), [boot specification](https://www.infochunk.com/saturn/segahtml_en/prgg/sofg/disc/hon/p04_10.htm)
- **Timing:** SCU buses, interrupts and screen timers plus mode-dependent SH-2 clocks make wider timing work cross-device. [SCU](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_20.htm), [CPU](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_10.htm)
- **LibFuturo:** Current API/consumer fit remains unknown in the dated project review; a bounded public search found no primary evidence of a Saturn profile. This is a gap, not proof none exists. [Retained fit review](../ARCHITECTURE.md#libfuturo-fit)

## Route Comparison

Effort estimates are relative planning judgments, not measured implementation costs. Acceptance criteria below are candidate evidence, not hardware qualification.

| Route | Benefit | Prerequisites | Uncertainty / effort | Main risk | Candidate acceptance |
|---|---|---|---|---|---|
| **Guest-driven VDP1 + VDP2** | Adds a missing graphics subsystem and playable content beyond VDP2 bitmap. | Current guest, pad and VDP2 path; one VDP1 command/profile subset. | **Medium-high.** Command, buffer, pixel and priority details need targeted research. | A decorative sprite risks bespoke-demo progress. | Separate command diagnostic and distinct playable guest both use guest command lists; independent semantic/pixel checks pass through installed consumer.
| **SCSP / audio** | Adds the expected audio output channel to playable emulation. | Raw audio API/host, sample cadence, SCSP/sound RAM; decide whether the first slice requires sound-CPU execution. | **High.** Sample generation, shared sound memory and sound CPU/DSP scope. | Host-generated tone could be mislabeled Saturn audio. | Rights-cleared guest produces deterministic raw samples with wrong/missing-output controls.
| **Disc / CD / normal boot** | Opens the conventional disc startup route. | Bounded track/sector parser, CD Block/SH-1, waits/interrupts, firmware/security/area handling, lawful fixture. | **Very high.** Multiple devices and rights gates. | No BIOS, protected assets or hardware authorization is available; synthetic sectors do not prove boot. | Named lawful firmware/media profile reaches guest code with independent boot and sector evidence; presently infeasible under stated limits.
| **SH-2 / timing / interrupts** | Builds correctness foundations for dual-CPU and event-dependent software. | Guest-time scheduler, bus rules, second SH-2, SCU timers/interrupts and named workload. | **Very high.** Cross-device ordering; no independent hardware oracle. | Infrastructure without new playable workload; synthetic time overstated as accuracy. | Authored guest demonstrates scoped shared-bus and interrupt-resume behavior with exact progress and negative controls.
| **LibFuturo / portable host** | Could prove adapter value or broaden host reach. | Current API, real consumer, settled Saturn mappings and another host/toolchain. | **Medium** for adapter; **high** for second host. | Premature contract freeze without a consumer. | Current source and independent non-AppKit consumer exercise the same named profile. |

## Recommendation

Choose **VDP1 guest-driven drawing and VDP2 composition** next. It adds reusable machine behavior and broader original content without firmware or retail media. A separate command diagnostic and distinct playable guest ensure progress is not just a prettier current demo. Keep it a named narrow profile, not a compatibility claim.

This recommendation is an inference from the completed route and Sega's documented device boundaries. It does not establish likely market differentiation or emulation accuracy. VDP1 shares timing and memory interactions with the rest of the system; use explicit, deterministic profile frame/draw boundaries and call them model policy unless hardware-backed evidence becomes available.

## Candidate Vertical Phases

1. **Pin the profile.** Choose one source-backed sprite mode, VRAM/register subset, bounded command list, buffer lifecycle, VDP2 priority and raw pixel contract. Use original fixtures; mark timing unqualified.
2. **Execute guest commands.** Implement the bounded command and sprite/shape subset, buffer writes and transitions. Check literal pixels plus malformed-list and budget failures.
3. **Compose and play.** Combine VDP1 with guest-configured NBG0. A distinct original guest uses SMPC input and guest-owned rules to move/interact with sprites, reach an ending and replay.
4. **Qualify.** Run both guests through installed public consumers; verify composite pixels, semantics, refusal/timeout/wrong-result controls and existing profile preservation.

## Explicit Exclusions and Follow-up

Exclude audio, CD/retail boot, firmware/security assets, broad dual-CPU or cycle accuracy, VDP1 effects beyond the selected profile, stable ABI, mandatory LibFuturo, cross-platform UI claims, protected content, hardware and publication. Then prioritize audio; revisit timing on a named workload, CD boot after a lawful fixture route, and LibFuturo after finding a real consumer.

## Evidence Limits and Gaps

Sega's manuals are historical primary documentation, accessed via public archives and translated HTML; they establish documented interfaces, not all board revisions or emulator correctness. Timing, exact VDP1/VDP2 interactions and the smallest useful command subset require focused implementation-phase research. Effort and route-value rankings are recommendations. LibFuturo currentness, a lawful normal-boot fixture route, and independent hardware oracles remain unknown.
