> **Current milestone: v1.2 Guest-driven VDP1 graphics and play.**
> Use the [approved v1.2 synthesis](v1.2-scope/SUMMARY.md) and
> [active requirements](../milestones/v1.2-REQUIREMENTS.md) for current decisions.
> The v1.1 research below is retained historical context; its deferred VDP1
> scope and preliminary recommendations do not override the approved v1.2 scope.

# Project Research Summary

**Project:** VirtuaSaturn
**Domain:** Sega Saturn emulation, from a deterministic core to a narrowly playable host app
**Researched:** 2026-11-10
**Confidence:** MEDIUM

## Executive Summary

For v1.1, prove one original, rights-cleared silent 2D game through an honest direct-RAM-load Saturn profile: execute guest SH-2 code, have the guest configure VDP2 NBG0 output and read a standard pad through SMPC INTBACK, and keep gameplay state and outcomes in the guest. This is emulator-side program injection, not a normal Saturn boot: it bypasses IPL, firmware, disc security and area checks, and CD. Preserve the broader emulator goal while keeping this first profile explicit about unsupported devices and unqualified timing.

Retain the portable C17 core and deterministic host/core boundary. Prefer pinned SH-2 GNU Binutils as build-only tooling if its local build and output validate. For the observed macOS arm64 host, use isolated AppKit/Objective-C rather than SDL3; reconsider SDL if another platform justifies its dependency. Risks: host-faked guest behavior, guessed registers, and overstated rights/evidence. Use source gates, guest-owned behavior, independent state/pixel expectations, relocated Release checks, and precise limits.

## Key Findings

### Recommended Stack

- **C17, CMake, CTest:** retain the existing portable core and verification baseline. Keep clocks, file I/O, input mapping, and presentation outside guest execution.
- **GNU Binutils SH tools (2.47 candidate):** use as development-only assembler/linker/objcopy for original guest code; validate target, host build, linker map, image bounds, and emitted opcodes before locking the version.
- **AppKit:** native window, event handling, and bitmap capture for macOS arm64. Keep Objective-C and framework calls outside the C API; no third-party host runtime dependency.
- **Python standard library:** retain for bounded orchestration and evidence checks without adding packages.

**Conflict resolved:** STACK.md recommends SDL3; FEATURES.md and PITFALLS.md recommend AppKit for this milestone's single observed platform. Choose AppKit and defer SDL. Jo Engine, Yaul, and the FPS sample are not adopted: they add build, rights, or machine-surface costs, while the direct-load assembly route needs no SDK, BIOS, IP.BIN, CD, or protected media.

### Expected Features

**Must have for v1.1:** named direct-load profile and provenance; master SH-2 guest execution; guest-configured VDP2 frames and guest-read SMPC pad input; copied raw-frame C API with refusal guarantees; AppKit play/restart/close path; independent installed Release consumer and failure controls. Gameplay, score, outcome, and restart live in the guest.

**Defer:** retail boot, firmware/CD, VDP1, audio, dual-CPU/SCU timing, saves, broad media/peripheral/region support, other host platforms, stable ABI, mandatory LibFuturo, and enhancements. These remain later system goals. Core portability and evidence quality are differentiator hypotheses, not validated market demand.

### Architecture Approach

One deterministic instance owns guest CPU, WorkRAM-H, the narrow VDP2/SMPC subset, logical input, model-frame progress, and raw output. Host code owns guest-image reads, physical-key mapping, wall-clock pacing, AppKit, and presentation. Add a separate profile-scoped loader/frame path without changing v1.0 diagnostic semantics. Use a deterministic, bounded frame policy for this small game, clearly unqualified as Saturn hardware timing; do not build a full-system scheduler before the guest needs it.

**Major components:** profile C API/loader; master SH-2 and bus/memory subset; guest-programmed VDP2 and SMPC; AppKit adapter, headless runner, and installed consumer.

### Critical Pitfalls

1. **Host animation presented as guest play:** prove actual guest control flow, game state, VDP2 writes, and SMPC reports in one run.
2. **Direct load called normal boot:** identify loader entry/state and absent IPL, firmware, media, and security/area checks.
3. **Invented device behavior:** source-research masks, aliases, VRAM cycles, INTBACK layout, and input/frame scheduling before implementation; refuse unsupported cases.
4. **Repeatability treated as correctness:** assert independent guest semantics and pixels, with wrong-result, missing-output, no-input, timeout, crash, and harness controls.
5. **Rights/review overstated:** provenance and local authorship do not grant publication rights. PITFALLS.md preserves an independent reviewer's interim findings, not a completed report or implementation review; require independent implementation review later.

## Implications for Roadmap

Start at Phase 6. Each phase should deliver a bounded, independently checked increment; the milestone is complete only with the original game running through the native host and installed consumer.

### Phase 6: Direct-load profile and SH-2 guest
**Rationale:** Establish a real guest execution path before device behavior depends on it.
**Delivers:** validate the pinned assembler; implement bounded loader, WorkRAM-H map, entry/register/stack state, admitted instruction/bus subset, typed failures, and authored guest with an independent semantic result. Preserve v1.0 profiles.
**Addresses / avoids:** PLAY-01/02 and guest execution in PLAY-03; avoids a second assembler, guessed aliases, and normal-boot claims.

### Phase 7: Guest-configured VDP2 output
**Rationale:** Make actual guest writes visible through the real device path.
**Delivers:** one source-backed NBG0 RGB bitmap mode, admitted register/VRAM behavior, fixed raw geometry/stride/order, and independent pixels.
**Addresses / avoids:** PLAY-03/05; prevents host-drawn buffers, host-supplied display setup, silent mode fallback, and hash-only evidence.

### Phase 8: Guest-visible SMPC pad
**Rationale:** Input must traverse the Saturn-facing protocol to establish interaction.
**Delivers:** one INTBACK command/status/OREG subset and deterministic frame-indexed input; guest reads the active-low report and changes its state/pixels on press/release.
**Addresses / avoids:** PLAY-04/06; no synthetic diagnostic latch, host game-state writes, guessed OREG layout, or hardware-timing claim.

### Phase 9: Original game and AppKit host
**Rationale:** Integrate the verified device paths into user-visible play.
**Delivers:** original silent 2D game with objective, score, terminal result, and guest restart; macOS AppKit app presenting copied frames, mapping keys at defined boundaries, clearing held keys on focus loss/reset, and closing cleanly. Exercise view capture and synthetic events.
**Addresses / avoids:** remaining PLAY-03/04 plus PLAY-07/08; prevents host-timed fake gameplay.

### Phase 10: Installed-consumer qualification
**Rationale:** Verify the same playable route through the public package boundary before closeout.
**Delivers:** Release consumer built from copied public sources against an installed, relocated package outside source/build roots; AppKit integration, independent implementation review, and negative controls for wrong results, missing/malformed frames, no input, bad package inputs, timeout, crash, and cleanup.
**Addresses / avoids:** PLAY-09/10; catches source-tree fallback and self-validating harness behavior.

### Phase Ordering and Research Flags

Build CPU/loader before devices, then raw video, controller input, game/host, and package qualification. Keep firmware/area separate from NTSC/PAL video mode; synthetic guest-frame policy is not Saturn cycle accuracy.

Focused phase research must precede related implementation:

- **Phase 6:** SH-2 opcodes/delay slots; WorkRAM-H, bus widths, loader state; Binutils host build/output. The reports propose different entry addresses, so validate reservations and linker output before choosing one.
- **Phase 7:** VDP2 masks, VRAM banks/cycles, bitmap offset/crop, access rules, pixel order.
- **Phase 8:** canonical SMPC alias, byte semantics, INTBACK parameters/status/OREG layout, command window, and input/frame ordering.

AppKit event/window/capture and CMake relocation are documented patterns; verify them against the actual host and prior v1.0 consumer without broad research. Keep the full-system event scheduler, CD, audio, dual CPU, and retail boot out of this milestone.

## Confidence Assessment

| Area | Confidence | Notes |
|------|------------|-------|
| Stack | MEDIUM | Upstream support exists; Binutils build and generated guest remain unvalidated. AppKit resolves the SDL conflict for the current host. |
| Features | MEDIUM | Incumbent docs establish later expectations; user demand and differentiator remain untested. |
| Architecture | MEDIUM | Sega/Renesas sources establish interfaces; exact aliases, device cycles, and direct-loader state remain gates. |
| Pitfalls | LOW | Adversarial findings are interim only; implementation has not been independently reviewed. |
| **Overall** | **MEDIUM** | Coherent, bounded route; no playable build, hardware result, or public rights decision yet. |

### Gaps and Explicit Stops

Pin manual sections and distinguish facts, policy, inference, and unknowns. Resolve the competing RAM entry addresses and loader state. If Binutils fails validation, revisit tooling before adding dependencies. Recheck LibFuturo against the public consumer; a compiling adapter does not justify adoption or stable ABI.

Keep provenance for original source, assets, toolchain, and generated image. Local original work does not grant a public license. Stop before using protected firmware, commercial media, saves, SDK/test content, or owner-held files/hardware without documented permission; paid services beyond authorized budget; publication, repository visibility, project license, or release-channel choices; and material changes to goals, rights, authority, risk, or cost. These stops do not prevent local work on the original direct-load route.

Guest predicates, independent pixels, AppKit responder tests, and view capture automate the intended software checks, so no human UAT is needed. They do not prove physical keyboard delivery, monitor scanout, or hardware timing/accuracy.

## Sources

### Primary and official

- [Renesas SH-2 Software Manual](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696) — instruction behavior.
- Sega [Overview](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p02_10.htm), [SCU](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf), [VDP2](https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf), and [SMPC](https://antime.kapsi.fi/sega/files/ST-169-R1-072694.pdf) manuals — system/device interfaces; profile details remain gates.
- GNU [Binutils 2.47](https://sourceware.org/pipermail/binutils/2026-July/150449.html) and [SH assembler docs](https://sourceware.org/binutils/docs/as/SH-Dependent.html) — candidate build tool.
- Apple [AppKit NSView](https://developer.apple.com/documentation/appkit/nsview), [NSEvent](https://developer.apple.com/documentation/appkit/nsevent), [view capture](https://developer.apple.com/documentation/appkit/nsview/cachedisplay%28in%3Ato%3A?language=objc), and [CMake app bundles](https://cmake.org/cmake/help/latest/prop_tgt/MACOSX_BUNDLE.html) — host path and automation.

### Research outputs and limits

- [FEATURES.md](FEATURES.md) compares competitor-documented features and AppKit/SDL/browser host options; demand remains unvalidated.
- [ARCHITECTURE.md](ARCHITECTURE.md) documents machine/API boundaries and unresolved hardware semantics.
- [STACK.md](STACK.md) contains route, build, and rights audits; its SDL recommendation is superseded here by the AppKit comparison.
- [PITFALLS.md](PITFALLS.md) retains an interim independent adversarial review, not a completed report.
- [Sega Technical Bulletin #9](https://www.jo-engine.org/upload/files/SEGA/ST-TECH-1-41.pdf) — boot path context; direct-load does not establish retail IPL.

---
*Research completed: 2026-11-10*
*Ready for roadmap: yes*
