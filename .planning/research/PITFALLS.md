> **Current milestone: v1.2 Guest-driven VDP1 graphics and play.**
> Use the [approved v1.2 synthesis](v1.2-scope/SUMMARY.md) and
> [active requirements](../milestones/v1.2-REQUIREMENTS.md) for current decisions.
> The v1.1 research below is retained historical context; its deferred VDP1
> scope and preliminary recommendations do not override the approved v1.2 scope.

# Domain Pitfalls — VirtuaSaturn v1.1

**Date:** 2026-11-10
**Scope:** Rights-cleared playable Saturn route.
**Evidence disposition:** The independent adversarial researcher delivered the
findings below in an interim message but did not materialize its report after
repeated finalization requests. The orchestrator stopped that research at
diminishing returns and persisted those findings here. This is a retained
interim review, not a claim that a full report or implementation review passed.
Exact register/device questions remain phase research gates. The other research
branches completed their canonical files.

## Independent adversarial findings

The researcher challenged the proposed original SH-2 guest, direct RAM load,
VDP2 bitmap, SMPC INTBACK and AppKit host route and reported:

- Direct injection is honest only as an original direct-RAM-loaded subset. It
  does not establish normal Saturn boot. The Sega ST-121 development BOOT-ROM
  route does not establish retail IPL behavior.
- The authenticity hinge is actual SH-2 guest control flow, guest writes to
  source-supported VDP2/NBG0 registers and VRAM, and guest acquisition of pad
  reports through INTBACK/OREG. One CPU, one bitmap and no audio/CD/firmware can
  remain explicit profile exclusions.
- VDP2 display is disabled at reset; the guest must configure the supported
  display path. VRAM-cycle-pattern behavior matters. Favorable host-supplied
  display registers or a host-drawn guest framebuffer would bypass the claim.
- Exact register masks, banks, crop/stride, INTBACK request/response layouts,
  address aliases and frame/input timing need source-grounded phase research
  before implementation. Unsupported behavior must remain explicit.
- The existing fixture encoder handles literal words, longs and origins.
  Adding labels, relocations and control flow creates another assembler. Prefer
  a pinned build-only SH-2 assembler/linker; validate its macOS build before
  locking the exact version. It is not a core runtime dependency.
- Favor AppKit for this milestone: only macOS arm64 is currently qualified and
  AppKit adds no external library. Preserve an adapter boundary and reconsider
  SDL when another host platform is actually in scope.

These are independent research findings, to be read alongside
[architecture](ARCHITECTURE.md), [features](FEATURES.md) and
[stack/rights](STACK.md). They are recommendations, not hardware measurements,
legal clearance or observations of a playable implementation.

## Orchestrator acceptance implications

The following translate the interim review into proposed checks. They require
independent planning, implementation and verification review later.

| Trap | Required boundary or control |
|------|------------------------------|
| A bespoke SH-2 VM labeled a Saturn emulator | Named narrow profile with documented Saturn addresses, actual instruction bytes, guest initialization and guest-observed devices; retain unimplemented behavior explicitly |
| Host implements game rules or paints expected pixels | Movement, collection/collision, score, terminal state and restart live in guest code/RAM; generic core scanout reads VRAM and registers; host only supplies logical input and presents copied raw output |
| Direct load described as normal boot | Document entry PC, RAM ownership, reset/register state, load bounds, supplied initial conditions and absent firmware/IPL/CD path |
| Repository license treated as content clearance | Original local program/assets with authored provenance and reproducible build; inventory every tool/output component; no protected assets; public license/publication unresolved |
| Synthetic ticks described as hardware timing | Specify deterministic profile scheduling separately from unqualified Saturn timing; repeatability does not establish accuracy or real-time speed |
| Partial device supports arbitrary modes silently | Name admitted register/mode subset and unsupported outcomes, including reset/refused-operation postconditions; test malformed and unsupported requests |
| Hashes or self-derived expected frames pass broken behavior | Independent guest-memory and pixel/geometry/color expectations; wrong-result, absent/malformed output, no-input, guest fault, timeout and harness-failure controls |
| A captured image is called a playable host | Exercise actual view/window/responder path with guest-produced frames and synthetic events; prove reset and input release; distinguish automation from physical keyboard/monitor scanout |
| Test-only state injection hides broken gameplay | Fresh public API path reaches play and terminal/restart behavior using only guest bytes and logical input; no host writes to private game state |
| Package test falls back to the source tree | Installed/relocated Release consumer, strict paths and failure controls; preserve diagnostic tests |
| Dependency chosen for convention | Demonstrate build-only assembler value; use system AppKit for first host; portable C17 core remains independent of host APIs |

## Scope and research gates

Before implementing video/controller support, resolve exact Sega manual
revision/section citations and the chosen VDP2 mode/VRAM/CPU-access setup,
SMPC INTBACK command/status/OREG semantics, aliases, input sample boundary and
scheduling policy. Unknowns cannot become fictional register behavior.
Source-supported bounded subsets do not establish full hardware conformance.

One original silent 2D game needs visible guest-controlled progress, a concrete
objective, meaningful input, a terminal outcome and restart. Exact game design
is a reversible product decision. Broad 3D, VDP1, slave CPU, audio, retail boot,
CD, durable saves, hardware tests and broad platforms are excluded. No milestone
requirement is satisfied by this research alone.

## Source trail and limits

Primary references and inspected revisions reside in completed
[architecture](ARCHITECTURE.md), [host](FEATURES.md) and [rights](STACK.md)
reports. This retained interim adds no newly verified source claim. Implementation
phases must cite exact manuals/toolchain sources directly and distinguish facts,
policy, observations, inference and unknowns. No hardware, protected firmware,
SDK assets or retail content was used by this review.
