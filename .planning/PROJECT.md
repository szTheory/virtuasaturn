# VirtuaSaturn

## What This Is

VirtuaSaturn is a Sega Saturn emulator project with a portable C17 deterministic machine, explicit host boundary and evidence-backed named software profiles. The graphics profile executes bounded guest-driven normal RGB sprites, erase/draw/display ownership and atomic VDP1/NBG0 composition. Separate original diagnostic and playable guests establish public memory/state/full-frame behavior and input-driven ending/replay. Installed/relocated Release consumers and Prohibited/windowless production AppKit timer/view observations pass native and sanitizer qualification on the named macOS arm64 environment. Synthetic time and software capture do not establish Saturn hardware timing, retail boot, audio, physical input/scanout or broad compatibility. Market differentiation and LibFuturo fit remain candidates for future evidence, not established product claims.

## Current Milestone: v1.9 Libretro core and first public release

**Goal:** Ship an installable Linux x86_64 libretro core for RetroArch (Steam Deck) that runs the authored direct-load audio demo with video, audio and controls, licensed Apache-2.0, and publish the first `v0.1.0` release at milestone close.

**Target features:**
- All 25 libretro API exports, a Linux x86_64 `.so` build and `.info`, and a vendored MIT `libretro.h` with its notice.
- `.vsimg` direct-load content, RGB555→RGB565 video conversion in the wrapper, S16 audio at the model-derived `526 * fps` rate, and Saturn pad input.
- RetroArch/Steam Deck install and launch instructions, `SHA256SUMS`, and honest limits (no retail disc/BIOS/firmware; profile-5 graphics; synthetic time; no save states).
- Apache-2.0 LICENSE/NOTICE, public-history audit, and the first public release on the existing `szTheory/virtuasaturn` repository.

**Scope decisions (owner, 2026-12-10):** libretro core prioritized over a separate SDL/ES-DE host; profile 5 first (the only profile with both video and audio); true `526 * fps` audio rate; Apache-2.0; end-of-milestone public releases; full-history audit then push. See [libretro research](research/libretro-core/RESEARCH.md) and the [release cadence](AUTONOMY.md).

**Excluded from v1.9:** retail Saturn disc/BIOS/firmware boot, commercial-game compatibility, profile-9 graphics in the first core (profiles 6-9 are silent), save states/rewind/netplay, cheats, PAL, multitap/analog, and a 44.1 kHz in-core resampler.

## Paused Milestone: v1.8 VDP1 command record and per-sprite priority

**Status:** paused 2026-12-10 after Phase 40 execution. Phases 38-39 are complete and verified; Phase 40 (per-sprite priority) is executed but its verification is pending; Phases 41-42 (original guest/oracle and proof) are deferred. Resume before or after v1.9.

**Goal:** Decode the VDP1 command record's control flow and priority fields in profile 9: JP next/assign/skip-next/skip-assign with validated `CMDLINK` targets, and per-sprite priority registers (`SPTYPE`/`PRISA`-`PRISD`) so sprites can sit above and below NBG0 in one frame.

**Scope decisions (owner, 2026-12-10):** the VDP1 command record was selected over NBG1 and the observability route. See [scope synthesis](research/v1.8-scope/SUMMARY.md) and [adversarial review](research/v1.8-scope/ADVERSARIAL.md).

**Excluded from v1.8:** 8bpp/256-colour sprites, call/return, sprite-vs-sprite priority, NBG1, the timing model, boot Tier 0, the LibFuturo adapter and host breadth.

## Completed Engineering Milestone: v1.7 Indexed-colour sprites, priority, and a visible frame

**Completed:** 2026-12-10 (headless-only; audit recorded). Phases 32–37; 22/22 requirements satisfied. Profile 8 (`direct-load-sh2-indexed-provisional`) adds 4bpp indexed colour-bank sprites, a real per-pixel sprite-vs-NBG0 priority comparator (`PRINA` 0-7, `PRISA=2`), clipping, a build-tree PPM/WAV artifact, a process/determinism floor and a docs-only LibFuturo fit refresh. Final headless/sanitizer gates are 61 tests; the preservation digest is `0x13d34bad`. See [audit](milestones/v1.7-MILESTONE-AUDIT.md) and [qualification](../docs/qualification.md).

## Completed Engineering Milestone: v1.6 Colour RAM and tile background plane

**Completed:** 2026-12-09 (headless-only; audit `tech_debt`, no critical gap). Phases 28–31; 19/19 requirements satisfied. See [milestone audit](v1.6-MILESTONE-AUDIT.md) and [qualification](../docs/qualification.md).

**Goal:** Add colour RAM and a 16-colour cell-mode NBG0 background plane beneath the existing RGB sprites, headless, with literal-table oracles, and advance scroll once per VBlank-IN through the v1.5 interrupt path.

**Target features:**
- A profile-7 CRAM window and state (2048 x 16-bit, mode 0 mirror) with typed refusal on profiles 1-6.
- Cell-mode NBG0 admission and decode: CHCTLA cell/16-colour/1x1, 4bpp cells, palette lookup, transparency, integer scroll and wrap.
- Composition under sprites at the pinned PRINA=1/PRISA=2 tuple, atomic publication and last-good retention.
- An original assembly guest, an independent Python oracle, a copy-tree mutant ladder, an installed consumer tile branch and final headless/sanitizer qualification.
- Profile 7 (built on profile 6) as a new one-way public profile; profiles 1-6 keep their behavior.

**Scope decisions (owner, 2026-12-09):** tile plane; new profile 7 built on profile 6; per-dot priority deferred to v1.7; if the cell cycle tuple cannot be pinned, use 04EF/FFFF as labelled model policy. See [scope synthesis](research/v1.6-scope/SUMMARY.md).

## Completed Engineering Milestone: v1.4 SH-2 instruction set

**Outcome:** Phases 19–23 delivered the full SH-2 integer instruction set, delayed branches, instruction exceptions, RTE and profile 6, checked against pinned decode, compiled-C kernels and manual-derived vectors. All 30 requirements are verified; the qualification is headless-only because the owner declined native authority on 2026-12-09. See [audit](milestones/v1.4-MILESTONE-AUDIT.md) and [requirements](milestones/v1.4-REQUIREMENTS.md).

## Completed Engineering Milestone: v1.5 Interrupts and synthetic raster

**Outcome:** Phases 24–27 delivered the synthetic raster and SCU sources, acceptance/frame/vector/RTE, SLEEP wake and partition invariance, the original assembly and additive compiled-C guests, the twelve-mutant ladder, installed headless qualification and five-guest throughput parity. All 16 requirements are satisfied; the audit records `tech_debt` with no critical gap. The qualification is headless-only; profile 6 keeps its one-way name and its hardware-unqualified caveat. See [audit](milestones/v1.5-MILESTONE-AUDIT.md) and [requirements](milestones/v1.5-REQUIREMENTS.md).

## Completed Engineering Milestone: v1.0 Diagnostic Proof

**Outcome:** The original direct/shared diagnostics and native media/refusal contract are independently reproduced through an installed and relocated public C package. All 24 scoped requirements are verified; the subsequent v1.1 milestone is also complete.

This is a reversible GSD engineering milestone identifier, not a software release version, publication decision, or license grant.

## Completed Engineering Milestone: v1.1 Rights-cleared playable Saturn route

**Goal:** Deliver one small, rights-cleared interactive Saturn program through a
named deterministic machine profile and usable host route, with independently
verified guest progress and raw video. The selected route is an original silent 2D SH-2 guest, direct RAM injection,
guest-configured VDP2 NBG0, guest-read SMPC INTBACK and a native AppKit host.
The archived phase research records the selected CPU/device details and tooling.

**Target features:**
- A pinned original or component-audited program, lawful firmware-free or
  permitted load route, reproducible build and explicit provenance.
- The source-supported CPU, memory, video and input interactions needed for
  that program, preserving the existing diagnostic profiles.
- A minimal usable host presentation/input path and automated semantic,
  integration, installed-consumer and failure-sensitive qualification evidence.

The owner requested research fan-out, adversarial synthesis and autonomous
execution/closeout following coherent reversible recommendations. All 24 scoped requirements across Phases 6–10 are verified locally; no retail compatibility,
hardware accuracy, audio, disc boot, publication or rights grant is implied.

## Completed Engineering Milestone: v1.2 Guest-driven VDP1 graphics and play

**Goal:** Add bounded guest-controlled VDP1 RGB sprites and framebuffer lifecycle,
compose the displayed sprite surface with VDP2 NBG0, and prove reusable behavior
through an independent diagnostic and a distinct original playable guest.

**Delivered features:**
- Source-backed graphics profile, finite CPU/device work contract, original
  diagnostic provenance and preserved v1.1 profile behavior.
- Guest-programmed normal RGB sprites, admitted erase/start/draw/swap lifecycle,
  VDP2 composition and atomic copied RGB555 frames.
- Guest-owned interaction, ending and replay; installed public-consumer proof,
  background-first host automation and useful early verification.

**Owner decision:** Approved the researched four-phase scope on 2026-11-10.
Continue numbering at Phase 11; use v1.2 as a reversible engineering identifier.
The [approved synthesis](research/v1.2-scope/SUMMARY.md) resolves preliminary
research conflicts and lists exclusions. All four phases are verified. Profile 4 provides bounded guest-driven normal RGB sprites, explicit framebuffer lifecycle, atomic NBG0 composition and an original guest-owned graphics game. Independent diagnostic/game consumers and background-safe native rendering pass current native/sanitizer qualification. Milestone integration audit passed; local archival records the completed scope. Existing rights, hardware, publication, paid
services and exhausted diagnostic budgets remain unchanged.

## Completed Engineering Milestone: v1.3 Guest-driven SCSP audio

Phases 15-18, complete 2026-11-25 with recorded tech debt. Profile 5 gives original SH-2 guests a bounded, deterministic SCSP PCM path (no 68000) with typed faults outside the admitted subset; the original game plays its own sound cues; installed-consumer and background offline-host observations and native/sanitizer canonical checks passed. Cadence, gain mapping, key-on timing and similar rules are labeled model policy. See [audit](milestones/v1.3-MILESTONE-AUDIT.md) and [audio record](../docs/audio-profile.md).

## Core Value

Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.

## Requirements

### Validated

- ✓ v1.8 Phase 39 command-list control — Phase 39 (CMD-02..04). Profile 9 executes JP next/assign/skip-next/skip-assign from `CMDCTRL` bits 14-12; `CMDLINK` is a VRAM address/8 on a 32-byte boundary validated before any fetch (alignment and `0x7FFE0` maximum, including sequential `+0x20` overflow); the next address is computed at decode and consumed by `finish_sprite_pixel`; a bad target and list exhaustion are distinct appended fault kinds (23/24); the 4,096-word cap is the sole enforced bound. Profiles 1-8 stay byte-identical and keep `0x13d34bad`; the headless gate is 62 tests and `command_profile_contract` runs 17/17. Verification passed 11/11 must-haves. Security audit (`SECURITY.md`) remains an explicit owner step.

- ✓ v1.8 Phase 38 research gate and profile 9 identity — Phase 38 (BND-01..04, CMD-01). The 19-row `38-GATE.md` freezes `SPTYPE`/PR positions, `PRISA`-`PRISD`, JP/`CMDLINK` semantics and the target rule after re-reading all seven cited pages; profile 9 (`direct-load-sh2-command-priority-provisional`) is an append-only enum, name and `vs_vdp1_command_profile_get` query built on profile 8 and declaring the Phase 39-40 target contract. The sanitizer load was measured (11.39 s isolated / 11.69 s loaded; 51.66 s of 58 s) with no bound raised, the same-cycle ordering contract is docs-only, the owed header/README/qualification truth-up landed with no behavior change, profiles 1-8 keep `0x13d34bad`, and the headless gate is 62 tests. Verification passed 13/13 must-haves; the manual page re-read is recorded as delegated evidence. Security audit (`SECURITY.md`) remains an explicit owner step.

- ✓ v1.7 guest, oracle and closure — Phases 36–37 (QUAL-01..04). An original assembly guest drives indexed sprites, a colour bank, a priority tie and a clipped edge through the public C contract; an independent Python oracle with a mutating self-check recomputes the frames; a 16-mutant copy-tree ladder falsifies each named rule; final headless/sanitizer gates pass at 61 tests on frozen source with the `0x13d34bad` preservation digest and a final indexed-frame PPM. Installed evidence is a measured de-scope; the unobserved boundary is stated.

- ✓ v1.7 sprite-vs-background priority and clipping — Phase 35 (PRI-01..04). Per-pixel comparator, `PRINA` 0-7 with `PRISA=2`, priority-0 transparency, sprite-wins tie, opaque-black distinction, literal priority frames, and profile-8 clipping to 0..511/0..255 with profiles 1-7 fault preservation. Security 11/11 at ASVS L1; Nyquist 4/4 with 15/17 mutants killed.

- ✓ v1.7 indexed-colour sprites and profile 8 — Phase 34 (SPR-01..06). The seven gate facts are frozen; profile 8 (`direct-load-sh2-indexed-provisional`) inherits profile 7 and draws 4bpp colour-bank sprites as raw words through a live CRAM lookup. `CMDCOLR` admits palettes 0-127; code 0 is transparent; the end code, ECD/SPD and EWDR rules are pinned; opaque black is distinguishable via the internal tile marker; profiles 1-7 are preserved except the deliberate profile-6 8->9 and the 58-test count. Security 9/9 at ASVS L1; Nyquist 6/6 with 24/24 mutants killed.

- ✓ v1.7 visible frame artifact — Phase 33 (OBS-01/02). A build-tree `--frame` path writes a 215,055-byte P6 PPM (215,040-byte payload + 15-byte header), a bounded sidecar and an optional profile-5 WAV from an existing original guest on profile 7. An independent comparator re-runs the guest and compares the actual copied bytes; wrong-pixel, truncated, missing, zero-tick, alias and collision controls fail closed. The artifact is build-local, git-ignored, not installed and presentation-only. Security 5/5 at ASVS L1; Nyquist OBS-01/02 covered with two documented warnings.

- ✓ v1.7 boundary, process brakes and determinism floor — Phase 32 (BOUND-01..06). Per-phase v1.6 security/Nyquist dispositions, profile-7 contract rows and cheap folds with no behavior change, two-process replay with a mutation twin, no-mutable-globals lint, versioned time units and a per-profile tick-to-frame table, irregular-partition invariance, an 8-entry public fault stage/history ring, harness self-tests, process brakes, and a docs-only LibFuturo fit refresh. Headless gate 56 tests; security 15/15 at ASVS L1; Nyquist 5/6 with the live bookkeeping ratio deferred to the milestone close. Evidence is headless and non-canonical.

- ✓ Colour RAM (2048 x 16-bit, mode-0 mirror, CC/B/G/R, palette*16+dot) and a 16-colour cell-mode NBG0 plane beneath RGB sprites at PRINA=1/PRISA=2, with integer scroll/wrap, flips, atomic publication and last-good retention; profile 7 (`direct-load-sh2-tile-provisional`) is public and profiles 1–6 are preserved — v1.6 (CRAM-01..03, TILE-01..05, COMP-01/02, PROF-01/02, DEBT-01). An original assembly guest with VBlank-paced scroll, an independent Python oracle with a mutating self-check, and a 12-mutant copy-tree ladder prove the rules headlessly; the installed tile branch is explicitly de-scoped on a measured 32,635 B headroom shortfall. Native/AppKit, Saturn hardware timing and retail boot remain unobserved.

- ✓ Installed/relocated diagnostic and graphics-play consumers, background Prohibited/windowless production bitmap/timer observations, exact current native/sanitizer evidence and bounded rejection controls — Phase 14.

- ✓ Bounded VDP1/NBG0 composition with atomic completed RGB555 output, last-good retention and a separate source-built original graphics guest with fixed-schedule interaction/win/replay and independent full-frame evidence — Phase 13; installed/background-native qualification passed in Phase 14.

- ✓ Guest-controlled VDP1 normal RGB sprites, raw drawing-framebuffer reads, explicit erase/change, finite device work and typed faults through independent public/source-built observations — Phase 12; composition added and verified in Phase 13.

- ✓ Named profile-4 baseline, typed synthetic work contract, prior-profile preservation and reproducible public diagnostic with independent retained drawing vectors — Phase 11; planned drawing/composition added in Phases 12–13.

- ✓ Original guest-owned movement/collection/win/Start replay; actual native responder/timer/production-view capture and safe focus/reset/fault/close; copied relocated Release public/native consumers with instrumented sanitizer evidence — v1.1. All 24 scoped requirements and current phase goals pass; physical input/scanout and hardware/retail claims remain excluded.

- ✓ Guest-visible peripheral-only SMPC INTBACK pad, bounded logical input and independent press/hold/release memory/pixel/chunk observations — Phase 8; synthetic sampling/completion, no IRQ/hardware timing claim.

- ✓ Guest-configured NBG0 bitmap, atomic copied RGB555 frame API, independent public/installed pixel and boundary observations — Phase 7; synthetic frame policy only.

- ✓ Distinct bounded direct-load profile and original GNU-assembled SH-2 tracer through the public C API, independent guest-memory results, initialized reload state and sensitive headless controls — Phase 6; software-only synthetic-time evidence.

- ✓ Portable C17 static core with independent opaque lifecycle handles, typed refusals and truthful profile/unavailable-output queries — Phase 1; lifecycle/query evidence only.
- ✓ Implemented/future host contract and currentness-aware LibFuturo fit report — Phase 1; no LibFuturo adoption or stable ABI claim.

- ✓ Authored reproducible SH-2 diagnostic, bounded copied load/advance/read, independent semantic memory results and headless time/provenance evidence — Phase 2; synthetic dispatch ticks, no interrupt resume or hardware accuracy qualification.

- ✓ Dual-context shared-memory, scheduled SCU byte transfer and logical-input guest observations with three fresh runs and failure-class controls — Phase 3; synthetic profile policy, no hardware arbitration/SMPC/interrupt-resume qualification.

- ✓ Bounded authored-data media identity/request/supply/read and reset/load/eject/replacement, with mutation-free declared backup/snapshot refusals — Phase4; host-native channel only, no guest CD or durable storage feature.

- ✓ Independent installed/relocated public-only consumer, real package controls, exact native/sanitizer host matrix and all-requirement qualification — v1.0; no stable ABI or release claim.
- ✓ Named direct/shared diagnostic profiles with separate area/firmware/video uncertainty and guest time, semantic progress and unavailable raw outputs — v1.0.

- ✓ Guest-driven SCSP PCM audio: stream seam, bounded slot engine, original audible game, installed and background host qualification (AUD-01..15, with recorded overrides) — v1.3

- ✓ Provisional profile 6 contract, profile-4 cycle-tuple policy, and unchanged profiles 1–5 classification/results — Phase 20; software evidence only, with interrupts and timing unavailable.
- ✓ Pure SH-2 decoder and mutation-checked agreement with pinned `objdump` for all 65,536 words — Phase 20; instruction execution remains gated to the existing forms.
- ✓ Reproducible test-only SH-2 compiler path, host-sanitized kernel vectors, and bounded missing-tool refusal — Phase 20; compiler and guest artifacts are not shipped.
- ✓ Seven comparison kernels with recorded profile-6 first failures — Phase 20; these are core observations, not correctness or hardware oracles.
- ✓ Profile 6 covers all 129 non-control forms with manual-derived state vectors, compiled-C comparisons and refused-access postconditions — Phase 21; headless software evidence only, no hardware claim.
- ✓ Profile 6 executes all valid instruction words and delivers the documented invalid-instruction exceptions; branch/slot behavior, RTE, and all 142 manual-derived forms are covered, and eight compiled-C kernels agree — Phase 22; software-only evidence, with hardware timing unqualified.
- ✓ A developer runs their own raw profile-6 image headlessly with a tick budget and receives stop reason, typed fault, CPU state and requested memory; malformed or oversized input is refused — Phase 23; headless software evidence only.
- ✓ An additive public CPU-state query stages a local copy and publishes only on success, leaving caller storage and machine state unchanged on refusal — Phase 23.
- ✓ An original assembly exception guest and a compiled-C guest reach independently authored results through the public runner, and wrong-vector, wrong-saved-PC and altered-result controls fail — Phase 23.
- ✓ A relocated installed consumer exercises profile 6 through installed public headers and a moved archive — Phase 23.
- ✓ Final-source five-guest throughput is recorded before and after with identical output digests, no speed claim, and measured check time and size at unchanged bounds — Phase 23.
- ✓ Independent review and an ASVS L1 security audit close the integrated path with no open high finding; the owner declined native authority, so the qualification is headless-only — Phase 23.

### Active

v1.9 is the current milestone: an installable Linux x86_64 libretro core for RetroArch, Apache-2.0, released at milestone close. See [REQUIREMENTS.md](REQUIREMENTS.md) and the [libretro research](research/libretro-core/RESEARCH.md). The paused v1.8 remainder (Phase 40 verification and Phases 41-42) resumes before or after v1.9. Retail disc/BIOS/firmware boot, commercial compatibility, save states and the profile-9 graphics-in-core path remain deferred with their blockers named.

### Future Direction

- [ ] Broaden playable content after this milestone establishes a lawful,
  verified narrow route.
- [ ] Evaluate current LibFuturo source/revision and an actual consumer before adoption.
- [ ] Broaden measured hardware/profile accuracy, platforms, host presentation and correct-workload performance after a verified baseline.

### Out of Scope

- Broad retail compatibility in the first proof — subsystem and interaction evidence must accumulate first.
- Automatic ST-V, V-Saturn/Hi-Saturn, all-region, all-peripheral or MPEG qualification — separate profiles need evidence.
- Stable public ABI, mandatory LibFuturo dependency and JIT in the first proof — premature commitments.
- Protected content redistribution or physical hardware use without documented permission — explicit owner stops.

## Context

The owner selected the working name VirtuaSaturn; this is not trademark clearance. Existing Saturn emulators already serve users. A clean deterministic API, inspectable evidence and deliberate LibFuturo fit are candidate adopter benefits, not established market differentiation.

Bootstrap documents are dated research inputs, not frozen specifications. The initial research must compare credible options and include an adversarial pass. Saturn's dual SH-2s, SCU, VDP1/VDP2, SCSP and sound CPU, SMPC and CD subsystem require interaction evidence; isolated instruction or frame hashes cannot establish whole-machine accuracy. Area/firmware admission and NTSC/PAL timing are distinct.

The dated LibFuturo review describes an experimental C source API with no Saturn profile and unresolved disc streaming/swap and time/output mappings. Reinspect its current contract before implementation relies on it. No shared API changes or adoption are authorized solely by a compile.

## Constraints

- **Language:** Owner prefers portable C. Select edition and build tools from host evidence; Rust/C++ require a concrete unmet need.
- **Architecture:** One deterministic instance; host owns clocks, files, physical input, presentation and durable storage. Parsing remains outside the machine where practical.
- **Security:** Bound malformed media and metadata processing; define failed-operation postconditions before API freeze. API boundaries are not a sandbox.
- **Dependencies:** Small justified tree with capability, maintenance, portability, security, license and copied-code provenance reviewed.
- **Evidence:** Separate source facts, observations, reports, measurements, inferences, recommendations, decisions and unknowns. Comparison with another emulator is not hardware truth.
- **Rights/privacy:** No private context, protected firmware, games, saves or SDK assets in tracked artifacts or public CI without documented authority.
- **Authority:** Follow AUTONOMY.md. Local reversible work continues; license, visibility, first publication, release channel, paid services and hardware use retain explicit stops.
- **Performance:** Measure named correct workloads and CI critical path before optimization; no invented speed or compatibility claims.

## Key Decisions

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| VirtuaSaturn working name | Owner selection | Accepted direction; clearance unknown |
| Portable C starting point | Owner portability preference | C17/CMake/CTest selected and native Apple Clang validated in Phase 1; other hosts unqualified |
| Canonical deterministic core; explicit host boundary | Owner architecture direction | Validated bounded public native contract and independent installed consumer; stable ABI remains unclaimed |
| LibFuturo consideration from initial design | Owner integration direction | Adoption and extensions pending real consumer proof |
| Autonomous routine local work | Owner policy | Explicit stops preserved in AUTONOMY.md |
| Standard phase granularity | Reversible initialization default | Revisit if slices become too broad |
| First milestone scope | Authored direct-diagnostic machine and independent installed-consumer proof; small enough to verify without protected assets | Reversible default from research synthesis; no retail boot claim |
| License, visibility, publication and release channel | Material owner choices | Open; no publication authorized |
| Diagnostic time and wait boundary | One synthetic tick per attempted dispatch; SLEEP waiting only, no interrupt wake/resume; reconcile private PC against manual before adding resume | Phase 2 verified within named subset |
| Shared diagnostic profile | Fixed input/SCU/master/slave timestamp policy, actual four-byte source-memory transfer and guest reads; separate from Phase2 dispatch ticks | Phase3 verified within bounded windows; hardware/SMPC/interrupt/SCU-register claims unavailable |
| Native media boundary | Copied bounded metadata/bytes, instance-scoped monotonic tickets and distinct mount generation; reset/load retain mount and invalidate work | Phase4 verified; no guest CD protocol, parser, durable backup or snapshot support |
| Direct-load raw video | Source-supported zero-scroll RGB555 NBG0 bitmap; 1024-attempt publication is synthetic policy | Phase 7 verified through public and relocated consumers; masks independently corrected/reviewed |
| Original local playable route | Guest-owned rules plus real responder/raw/capture and installed observations | v1.1 verified within the narrow direct-load silent profile; no normal boot/hardware claim |
| Next graphics scope | Owner approved the researched VDP1/VDP2 route and four-phase sequence | Phases 11–14 verified; packaged/background behavior observed within the named software-only scope |
| Automated host activation | Owner requires background-first automated apps/tests; timeout alone never authorizes focus | Adapt automation before native use; ordinary interactive behavior preserved |
| Installed evidence ownership | One copied Release project and one fixture-owned observation with fresh digests | v1.1 verified; metadata template and actual Config/Targets bound; no stable ABI claim |
| Direct-load pad protocol | Documented byte-wide SMPC view, peripheral-only INTBACK and issue snapshot/next-tick completion | Phase 8 verified through public and installed consumers; terminal-time admission independently corrected |
| Local Phase 1 commits on main | Owner explicitly approved reviewed source and remaining local closeout after automatic review stop | Accepted for this scope; no push/publication authorization |
| Phase 20 CPU seam and independent oracles | Keep the new CPU profile provisional and verify behavior against pinned decode, compiled-C results and pre-change observations | CPU-01, CPU-02, ORC-01 and ORC-02 validated; headless records are non-canonical and do not establish hardware behavior |
| Portable SH-2 sign extension | Avoid implementation-defined conversion while keeping the decoder arithmetic bounded to its masked fields | Phase 20 uses branchless signed subtraction for 8-bit and 12-bit fields; code review and sanitizer checks pass |
| Phase 22 branch, exception and interrupt-seam policy | Preserve manual-derived control flow and explicit failure state while keeping interrupt behavior unavailable to guests | Model policy: not-taken BT/S and BF/S have no slot; failed exception/RTE accesses preserve state; PC-relative slot loads use target+2; the interrupt seam remains test-injected with no production source or wake path. See [Phase 22 context](phases/22-branches-and-exceptions/22-CONTEXT.md). |
| Phase 23 proof and qualification | Freeze the reviewed source, prove the developer route with original guests and a relocated consumer, and qualify only the headless evidence obtained | Phase 23 verified 6/6 requirements. The owner declined native authority on 2026-12-09, so native/AppKit behavior, hardware timing and production interrupts remain unobserved. Accepted residuals: WR-01 (native-gate inconsistency), IN-02 and IN-04. See [Phase 23 verification](phases/23-proof-and-qualification/23-VERIFICATION.md) and [review](phases/23-proof-and-qualification/23-REVIEW.md). |
| Phase 32 boundary and determinism floor | Close the v1.6 audit debt and contract drift, land the process/determinism floor, and fold the verified cross-project advice before any graphics change | Phase 32 verified 14/14. The two-process replay/twin, no-mutable-globals lint, versioned time units, irregular partition, fault ring and harness self-tests pass at 56 headless tests; security is 15/15 at ASVS L1; Nyquist is 5/6 with the live bookkeeping ratio deferred to the milestone close. The test-internal registry listing bound moved 60,000 to 65,536 (not a product bound). See [verification](phases/32-boundary-process-brakes-and-determinism-floor/32-VERIFICATION.md), [review](phases/32-boundary-process-brakes-and-determinism-floor/32-REVIEW.md) and [process brakes](phases/32-boundary-process-brakes-and-determinism-floor/32-PROCESS-BRAKES.md). |
| Phase 33 visible frame artifact | Deliver the earliest lawful human-visible result under the native-authority and rights stops, without adding machine capability | Phase 33 verified 10/10. The build-tree `--frame` path writes a 215,055-byte PPM plus sidecar and optional WAV from an existing original guest; the independent comparator matches the actual copied frame; typed controls fail closed. Security 5/5 at ASVS L1; Nyquist OBS-01/02 covered with two documented warnings; code review closed after the CR-01/CR-02 and WR-03 fixes. The artifact is build-local and presentation-only. See [verification](phases/33-visible-frame-artifact/33-VERIFICATION.md) and [review](phases/33-visible-frame-artifact/33-REVIEW.md). |
| Phase 34 profile 8 indexed sprites | Pin the seven gate facts and draw 4bpp colour-bank sprites through CRAM without changing profiles 1-7 | Phase 34 verified 9/9. Raw-word surface, live CRAM, `CMDCOLR` palettes 0-127, opaque-black tile marker, 4bpp/end-code/ECD/SPD/EWDR rules and the profile-8 query are landed; profiles 1-7 preserved except the deliberate profile-6 8->9 and count 58. Security 9/9 at ASVS L1; Nyquist 6/6 with 24/24 mutants; review 0 findings after the EWDR/docs fixes. See [verification](phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-VERIFICATION.md) and [gate](phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-GATE.md). |
| Phase 39 command-list control | Execute the four admitted JP modes with validated `CMDLINK` targets, decode-time advance and distinct typed faults under one enforced bound, preserving profiles 1-8 | Phase 39 verified 11/11. JP next/assign/skip-next/skip-assign decode; targets validate before fetch; `vdp1_next_command_address` drives the advance; `LINK_TARGET`/`LIST_EXHAUSTED` are values 23/24; the 4,096-word cap is the sole bound; profiles 1-8 keep `0x13d34bad`. Security audit remains an explicit owner step. See [verification](phases/39-command-list-control/39-VERIFICATION.md). |
| Phase 38 gate and profile 9 identity | Freeze the command-record and priority facts, land the owed contract truth-up with no behavior change, and add profile 9 as an append-only identity built on profile 8 | Phase 38 verified 13/13. `38-GATE.md` carries 19 labelled rows after re-reading all seven cited pages; profile 9's enum/name/`vs_vdp1_command_profile_get` declare the Phase 39-40 target contract; the sanitizer load is measured at 11.39/11.69 s with no bound raised; the headless gate is 62 tests and profiles 1-8 keep `0x13d34bad`. Security audit remains an explicit owner step. See [verification](phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-VERIFICATION.md). |
| Phase 35 priority and clipping | Replace the fixed sprite-over-background order with a per-pixel comparator and clip profile-8 coordinates without changing profiles 1-7 | Phase 35 verified 6/6. Per-pixel comparator, `PRINA` 0-7 with `PRISA=2`, priority-0 transparency, sprite-wins tie, opaque-black distinction, literal priority frames, and profile-8 clipping with profiles 1-7 fault preservation. Security 11/11 at ASVS L1; Nyquist 4/4 with 15/17 mutants (two justified survivors); review closed after the reserved-PRINA and store-guard fixes. See [verification](phases/35-sprite-vs-background-priority-and-clipping/35-VERIFICATION.md). |

## Current State

v1.9 is in progress (2026-12-11). Phase 43 adds a loadable Linux x86_64 libretro core skeleton — all 25 exports, vendored MIT `libretro.h` with notice, `.info`, optional `VS_ENABLE_LIBRETRO` target, pinned Debian Docker build, reproducible artifact gate and dlopen smoke test; verification is 13/14, with the real-RetroArch/Steam Deck load deferred to Phase 46's packaged release check. Phase 44 loads the authored `.vsimg` demo into a profile-5 instance, advances one 269,312-tick frame per run in at most 4,096-tick chunks with a per-chunk FIFO drain, converts RGB555_BE to RGB565 in the wrapper, presents exactly one 320x224 frame per run with duplication, reloads the retained image on reset and keeps the last frame on a guest fault (11/11). Phase 45 maps the 13 Saturn pad bits to RetroPad (Saturn A = RetroPad B), polls once and schedules one event at the current synthetic tick, drains the FIFO after every chunk and submits exactly 526 S16 stereo frames per full run (bit-exact against the pinned headless WAV; a 3,590-run soak has no underrun), and keeps save states, memory and cheats honestly unavailable (13/13). Evidence is the pinned Docker smoke and scan, the artifact verifier and the 62-test headless gate; real Deck input/audio and the packaged release remain Phase 46. All evidence is headless/Linux and non-canonical for hardware.

v1.8 Phase 39 is complete (2026-12-10) as local headless work: profile 9 executes the four admitted JP modes with validated `CMDLINK` targets, decode-time advance and distinct typed faults under the sole 4,096-word bound; profiles 1-8 keep `0x13d34bad`; the headless gate is 62 tests. Phase 40 (per-sprite priority) is next. The owner kept the 142 local commits local; no push, tag or release was created. The explicit Phase 38/39 security audits remain owner steps.

v1.7 is complete (2026-12-10) as local headless work: BOUND-01..06, OBS-01/02, SPR-01..06, PRI-01..04 and QUAL-01..04 are satisfied across Phases 32–37, the headless gate is 61 tests, and profile 8 draws indexed sprites with per-pixel priority and clipping. All evidence is headless and non-canonical; native/AppKit, Saturn hardware timing, retail boot and other hosts remain unobserved.

v1.6 is complete as local headless engineering work. Phases 28–31 are verified;
CRAM-01..03, TILE-01..05, COMP-01/02, PROF-01/02, GUEST-01/02, QUAL-01..04 and
DEBT-01 are satisfied. Profile 7 renders a 16-colour cell NBG0 plane beneath
RGB sprites with the pinned 04EF/FFFF contract, an original assembly guest with
VBlank-paced scroll, an independent Python oracle, and a 12-mutant ladder; the
headless allowlist is 51 tests and the installed tile branch is de-scoped on a
measured 32,635 B headroom shortfall. The milestone audit records `tech_debt`:
no Nyquist or security audit ran, the full sanitizer gate is load-sensitive on
a pre-existing test, and the canonical `--native` route remains declined. All
evidence is headless and non-canonical; native/AppKit, Saturn hardware timing,
retail boot and other hosts remain unobserved.

v1.4 is complete as local headless engineering work. Phases 19–23 are verified;
RUN-01, RUN-02, PRF-01, PRF-02, QUAL-01 and QUAL-02 join CPU-01/02, ORC-01..04,
ISA-01..06 and EXC-01..04. Phase 23 proves the bounded developer runner, the
additive CPU-state query, the original exception and compiled-C guests, the
relocated installed consumer and a final-source five-guest measurement, with an
independent review and security audit. The owner declined native authority on
2026-12-09; all evidence is headless and non-canonical. Normal firmware/CD boot,
Saturn hardware behavior, timing, production interrupts and canonical native
results remain unqualified.

v1.2 is verified local engineering work: four phases, nine plans and 22 task elements satisfy all 18 requirements, all four current goals, three integration links and five end-to-end flows. Current native/sanitizer canonical checks passed 37.726056/50.373188 seconds under unchanged limits. Source, installed public header/archive, original fixtures and software captures have exact current identities; normalized observations survive ignored build replacement. Independent code/visual/integration reviews are clean and planned security mitigations are closed.

The canonical C17 machine remains separate from host clocks/files/input mapping/presentation. Original guest code owns drawing/rules, ending and replay; copied Release/NDEBUG and Debug/instrumented observations remain distinct. No new runtime dependency, protected asset, mandatory LibFuturo integration or public release was added. See [milestone records](MILESTONES.md), [qualification](../docs/qualification.md) and [portable evidence](milestones/v1.2-evidence/README.md). Hardware timing, physical input/scanout, normal boot, audio and broader platforms remain unqualified. Existing rights, hardware/files, paid-service, license/visibility/publication/release and historical diagnostic stops remain. v1.3 (audio) completed 2026-11-25 with recorded tech debt: speaker audibility, hardware accuracy and sound-CPU behavior remain unobserved; deferred review items and the missing per-phase security audit are open.

## Evolution

At phase transitions, move verified requirements to Validated with evidence; move invalidated requirements to Out of Scope with reasons; add new requirements and decisions; update this description if reality changes. At milestone boundaries, review every section, core value, deferred scope, roadmap, lessons and current evidence. GSD milestone numbers are separate from software versions.

---
*Last updated: 2026-12-11 after Phase 45*
