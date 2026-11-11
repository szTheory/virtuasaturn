# Approved v1.2 scope: Guest-driven VDP1 graphics and play

**Status:** Owner approved on 2026-11-10; milestone setup authorized, implementation
not started. **Prepared:** 2026-11-10. Continue phase numbering at 11.
v1.2 is a reversible engineering identifier, not a release version.

## Recommendation

Build a bounded, reusable VDP1 RGB normal-sprite path, compose its displayed
framebuffer with the existing VDP2 NBG0 background, and demonstrate it through a
distinct original playable guest. Keep the existing copied raw-frame API and
host/core separation. Add no runtime dependency by default. Preserve the v1.1
guest, profiles and observations as regression evidence.

This adds a missing Saturn graphics producer and a real device interaction to
the working playable route. It is a stronger next slice than more presentation
polish. Audio, normal CD boot and broad timing work are useful later routes,
but introduce separate output, device, fixture or rights prerequisites. See the
[route comparison](ROUTES.md) for alternatives and confidence limits.

## Evidence and synthesis

**Project observations:** v1.1 already has direct-loaded guest execution,
guest-configured NBG0, SMPC logical input, copied RGB555 output, AppKit and a
relocated public consumer. There is no direct-load VDP1 device. Existing time is
synthetic, not SH-2 cycles or Saturn video timing. These are retained project
observations; no tests were rerun during scoping.

**Primary-document facts:** Sega documents separate drawing/display buffers and
switching/erase control in [VDP1 FBCR §4.2](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_12.htm),
idle/explicit/automatic drawing-start modes in [PTMR §4.3](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_13.htm),
and priority comparison with scroll backgrounds, including priority register 0
for RGB sprite data, in [VDP2 §9.2](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_20.htm).
These archival manuals describe documented device interfaces, not observed
hardware behavior or a rights grant.

**Recommendation after adversarial review:** Replace the initial automatic
scratch-clear proposal with a source-backed admitted start/erase/draw/swap
lifecycle. Bound device work as well as CPU dispatch. Use a durable named graphics
profile if the new lifecycle or accounting changes profile-3 semantics; share
the canonical implementation. An additive profile-3 extension is acceptable only
if an explicit preservation table establishes unchanged prior behavior. Profile
identity is a capability boundary, not a fork of the emulator.

**Unknowns to resolve in Phase 11:** exact register tuple and widths, erase and
swap sequencing, end-code/transparency controls, command limits, device quotas,
CPU/device ordering, completion observation and publication cadence. These are
normal local research/design work within the proposed scope. Do not guess
hardware rules or silently substitute a host operation. If coherent lifecycle
behavior requires materially broader timing work, revisit scope before adding it.

Research inputs: [routes](ROUTES.md), [architecture](ARCHITECTURE.md),
[verification](VERIFICATION.md), [adversarial review](ADVERSARIAL.md).
This synthesis supersedes conflicting preliminary recommendations in those
inputs, especially unconditional scratch clearing, changing the v1.1 fixture,
and unconditional reuse of profile 3. Further research must change a concrete
decision, acceptance criterion or material risk; stop at diminishing returns.

## Approved requirements

IDs below are distinct from completed milestone IDs. Each maps to one approved
phase. The active [requirements](../../milestones/v1.2-REQUIREMENTS.md) and
[roadmap](../../ROADMAP.md) are the execution records; these rows are the approved
scope baseline, not completion claims.

| ID | Testable outcome | Phase |
|---|---|---|
| GPROF-01 | A public consumer identifies the admitted graphics profile, synthetic time, unavailable features and finite work limits. | 11 |
| GPROF-02 | A compatibility table and executable baseline checks preserve existing profile IDs, v1.1 frame/semantic behavior and refusal/accounting policies. | 11 |
| GPROF-03 | An original source-built command diagnostic has provenance and independently authored lifecycle/pixel expectations; it uses the public load/advance/read boundary. | 11 |
| DRAW-01 | Guest memory accesses reach bounded VDP1 VRAM and the admitted registers with specified width/alignment and reset/reload initialization. | 12 |
| DRAW-02 | Guest controls determine admitted drawing start, erase, drawing/display ownership and buffer switching; idle does not draw and incomplete work does not become displayed. | 12 |
| DRAW-03 | Sequential normal RGB sprite commands and an end marker produce expected pattern pixels for multiple source addresses and sprite instances. | 12 |
| DRAW-04 | Command traversal, pattern reads, pixel writes, erase and composition have finite limits and a documented work envelope per advance request, including zero work and tiny partitions. | 12 |
| DRAW-05 | Unsupported active commands/configurations, invalid ranges and exhausted limits produce specified deterministic guest/device faults without publishing a partial/new successful frame. | 12 |
| COMP-01 | The admitted VDP2 sprite/background configuration composes RGB sprites and NBG0 according to source-supported priority behavior. | 13 |
| COMP-02 | Literal expectations distinguish transparent pixels, opaque RGB black, background visibility and sprite overlap; disabled and unsupported active configurations have explicit outcomes. | 13 |
| COMP-03 | The copied RGB555 frame API exposes only completed frames with correct identity; host refusals preserve caller storage and the last valid frame retains its identity after a drawing fault. | 13 |
| GPLAY-01 | A separate original guest or named graphics variant uses guest-owned sprite commands, input, interaction, an ending and replay without host-side rules or drawing. | 13 |
| GPLAY-02 | Equal logical input schedules at equal guest boundaries produce equal semantic results and complete raw frames under regular and irregular advance partitions. | 13 |
| GPLAY-03 | Reset/reload clears in-flight device work and stale sprite state; at least one diagnostic command sequence is absent from gameplay and works without fixture recognition. | 13 |
| GQUAL-01 | One installed/relocated public consumer route reproduces both diagnostic and graphics-play expectations against the packaged canonical core. | 14 |
| GQUAL-02 | Required wrong-pixel/semantic and malformed/limit/fault controls fail sensitively; existing package/process controls are reused instead of duplicated. | 14 |
| GQUAL-03 | Automated host/test launch runs in the background by default, preserving ordinary interactive use; necessary production-view smoke observes the new route without taking focus. | 14 |
| GQUAL-04 | Relevant native/sanitizer canonical checks establish regression and new-route acceptance; measured stage costs, coverage dispositions and concrete change triggers are retained. | 14 |

## Approved delivery sequence

| Phase | Delivery | Exit evidence |
|---|---|---|
| 11 — Graphics profile and diagnostic seam | Resolve source-backed admission/accounting and compatibility, implement profile discovery and an executable public baseline/provenance seam. No documentation-only architecture phase. | Profile and unchanged-route checks; reproducible diagnostic source/build admission and independent expected lifecycle/pixel vectors. Drawing assertions become active as the device lands in Phase 12. |
| 12 — Bounded VDP1 drawing and framebuffer lifecycle | Implement guest VRAM/register access, normal RGB sprites, admitted erase/start/swap, resumable or demonstrably bounded work and typed faults. | Diagnostic buffer/pixel observations, maximum/over-limit work, malformed commands, lifecycle and atomic-publication controls. |
| 13 — VDP2 composition and original graphics play | Compose the displayed sprite surface with NBG0; deliver a distinct original playable graphics guest. | Independent pixels and guest progress through interaction, ending and replay; chunk/input/lifecycle invariance. |
| 14 — Installed and background host qualification | Extend the existing installed route once; adapt automated AppKit launch to background operation before running it. | Copied public diagnostic/play results, necessary background-view smoke, native/sanitizer checks and concise independent review/closeout. |

Required discussions, research, implementation, reviews, scoped fixes, bounded
retests, audit and local closeout belong inside an approved autonomous milestone.
Routine steps do not need separate acknowledgments. Scope approval and actual
autonomous execution remain explicit boundaries for the invoking workflow.

## Verification and efficiency policy

Automate component and guest-to-frame seams first; use literal expectations,
not only hashes or comparison with another emulator. Keep core checks headless.
Reuse one installed setup and existing package/process negative controls. Run
GUI observations only for claims that require them; existing input/responder
evidence can be reused when those paths are unchanged. Adapt focus-taking
automation before future native use. A background timeout does not authorize
foreground activation, and old Phase 10 repair budgets remain closed.

Add recurring focused checks to the canonical local command where they provide
ongoing feedback. Throwaway checks are acceptable. Hosted CI, caches, extra
concurrency and platform matrices require demonstrated benefit and existing
authority. Inspect measured CI/release bottlenecks and remove low-risk duplicate
work without weakening distinct failure coverage. Reuse passing evidence after
prose-only changes; retest relevant code changes, failures or unresolved concerns.

**Human UAT disposition:** None planned for deterministic software behavior.
Hardware accuracy, physical keyboard/scanout, broader hosts and normal boot
remain unobserved and unclaimed. Revisit only when scope actually requires those
observations; missing hardware evidence is not a reason for routine owner UAT.

## Exclusions, risks and next action

Exclude audio, firmware/CD/retail boot, polygons/scaled/distorted sprites,
palette/CRAM and blending, general command branching, general interrupts or
cycle accuracy, extra hosts, stable ABI, mandatory LibFuturo and publication.
Retain existing rights, hardware, paid-service and release stops. C17 and the
current small dependency surface remain defaults; copied code needs permission,
provenance and maintenance ownership.

The main engineering risks are framebuffer sequencing, honest bounded device
progress and composition control details. A narrow admitted mode and independent
diagnostic make those testable without protected assets. This milestone improves
emulator capability; it promises neither retail compatibility nor hardware
timing. Audio is a plausible following milestone, subject to fresh scope review.

**Next actor:** The owner can invoke `$gsd-autonomous` for the initialized
milestone, beginning at Phase 11 discussion/research and planning. No additional
scope or roadmap acknowledgment is needed for the approved sequence. No
application was launched during setup and no implementation was started.
