# Architecture Patterns

**Domain:** Deterministic Sega Saturn emulator core  
**Researched:** 2026-11-09  
**Overall confidence:** MEDIUM

**Evidence scope:** Component responsibilities and documented timing interactions are MEDIUM confidence because they come from archival primary Sega manuals. The scheduler, media boundary, and refusal rules below are recommendations inferred from those facts and need validation against the selected profile. The LibFuturo currentness observation is LOW confidence.

## Recommended Architecture

Build one canonical, single-owner machine instance. Give it an integer guest-time timeline, deterministic event ordering, and an explicit model of the Saturn's CPU, A-bus, and B-bus accesses. The host supplies configuration, logical input, media sectors, and caller-owned output buffers; it owns wall-clock pacing, files, physical devices, presentation, and durable storage. Keep media parsing outside machine execution.

The Sega Overview Manual identifies two SH-2s, the SCU, VDP1, VDP2, SCSP plus MC68EC000, SMPC, and a separate SH-1/CD subsystem. It assigns the SCU bus, DMA, and interrupt roles, and describes A-bus media, B-bus video/audio, and CPU-bus system memory/control. Sega's SCU material also documents screen-synchronized interrupt timers and parallel work over independent buses. These boundaries are enough to rule out a design that simply runs each CPU or device on its own host thread and hopes their shared-memory effects line up. The exact arbitration rules and cycle ratios still need phase research against the selected machine profile.

```mermaid
flowchart LR
  subgraph host[Host adapter / headless runner]
    H1[Configuration and logical input]
    H2[Disc parser and immutable track map]
    H3[Sector supply and durable backup files]
    H4[Video/audio presentation]
  end

  subgraph core[Canonical deterministic machine]
    API[Serialized instance API]
    T[Integer guest-time scheduler]
    B[CPU, A-bus, B-bus transaction model]
    CPU[Master and slave SH-2]
    SCU[SCU: DMA, DSP, interrupts]
    VIDEO[VDP1 and VDP2]
    SOUND[SCSP and sound CPU]
    SMPC[SMPC, input protocol, RTC]
    CD[CD Block and SH-1]
    MEM[RAM, ROM, backup memory]
    OUT[Raw video, audio, semantic events]
  end

  H1 --> API
  H2 --> H3
  H3 <--> API
  API --> T --> B
  B <--> CPU
  B <--> SCU
  B <--> VIDEO
  B <--> SOUND
  B <--> SMPC
  B <--> CD
  API <--> MEM
  API --> OUT
  OUT --> H4
  H3 <--> MEM
```

### Component Boundaries

| Component | Responsibility | Communicates With |
|-----------|---------------|-------------------|
| Public core API | Create/destroy a named profile; stage input; advance by bounded guest work; expose outputs, backup bytes, and snapshots; return typed errors | One serialized machine instance and caller-owned buffers |
| Machine/profile | Hold all guest-visible state and selected console, firmware, area, video, media, and peripheral configuration | Scheduler and device models |
| Guest-time scheduler | Maintain monotonic integer guest time; advance devices to the next event or requested bound; define tie ordering | CPU runners, bus arbiter, device timers |
| Bus/memory map | Route reads/writes with actor, width, address, access time, wait, and side-effect semantics; model visible sharing and contention | Both SH-2s, SCU, CD, VDPs, SCSP, SMPC, RAM/ROM |
| CPU models | Implement the master/slave SH-2 pair; later add CD SH-1 and sound MC68EC000 when those profiles need them | Bus, interrupt lines, scheduler |
| SCU | Implement DMA, DSP, interrupt controller, bus-facing behavior, and screen timer events as independently scheduled device state | Buses, CPUs, VDPs, SMPC, other interrupt sources |
| Video/audio devices | Keep VDP1 drawing, VDP2 composition/scanout, SCSP generation, and sound CPU state inside guest time; expose raw outputs | Bus, scheduler, core output buffers |
| SMPC and peripherals | Implement command state/timing and explicit device protocols; accept logical input snapshots at defined sampling boundaries | CPU bus, VBlank events, input API |
| CD subsystem | Model CD Block/SH-1 request and completion behavior; request sectors through a host-fed boundary; return guest-visible status/errors | A-bus, scheduler, sector supply, interrupts |
| Host media layer | Parse and bound-check image/container metadata; produce an immutable track/sector catalog and stable content identity; read requested sectors | Filesystem and core sector supply API |
| Host adapter | Map physical controls, wall-clock pacing, rendering/audio devices, menus, and durable save paths | Public core API only |
| Headless runner | Run deterministic scripted input/media, capture semantic assertions, and collect raw outputs plus profile metadata | Public core API and rights-cleared fixture pipeline |

Do not let host clocks, filesystem reads, resampling, physical-device polling, random numbers, or asynchronous callbacks mutate machine state directly. Any host-provided data that can affect execution must cross the API as an explicit input at a recorded machine boundary.

### Data Flow

1. The host selects a named profile and creates an instance. The profile records the console/board target, area admission policy, video timing, firmware/boot route, media mode, and supported peripheral set separately.
2. Host input mapping produces a logical device report. The core stages it; SMPC samples it only at its emulated protocol point. Directly replacing the pad state mid-frame would hide input timing behavior.
3. The host media layer parses an image before touching the machine. It validates track bounds, sector sizes, indexes, and metadata under resource limits, then supplies an immutable catalog. Sector bytes are requested only through a deterministic CD boundary.
4. `advance(max_guest_ticks)` runs the instance to the requested guest-time bound or an explicit rendezvous such as an unavailable sector request. Device events with equal timestamps follow documented stable priority; bus transactions are serialized by the machine model.
5. The core returns typed progress status, semantic events, raw video/audio, and guest backup-memory bytes. The host presents audio/video and decides when and where to persist backup data.
6. A replay record captures profile/build identifiers, boot route, logical inputs, media identity and supplied sectors or a stable sector source, guest-time bounds, and expected semantic milestones. Raw frame/audio comparisons remain separate evidence from semantic assertions.

The CD boundary should avoid a file-I/O callback running inside the core. A CD request creates pending deterministic guest state and reports the requested sector to the host. The host supplies validated bytes; the core resumes that request at its saved guest-time point and applies modeled device latency. A missing sector must not advance on wall-clock time. Record supplied bytes or pin a stable source identity and retrieval policy for reproducible runs.

## Scheduling Decision

Use a **hybrid integer-time event scheduler with explicit bus transactions**. Convert device clocks to a chosen integer/rational machine timeline without accumulating floating-point drift. Each CPU/device can run until the next scheduled event or bus boundary, but it must submit every shared-bus operation through a deterministic access path. Define tie-breaking for same-tick interrupts, DMA completion, CPU reads/writes, and video boundaries. Instrument unresolved timing assumptions so later evidence can refine them.

| Approach | Benefit | Failure mode | Decision |
|----------|---------|--------------|----------|
| Frame or coarse instruction batches | Simple initial prototype and high throughput | Defers DMA, interrupt, SMPC, and shared-memory ordering past the point where guest software observes them; can produce plausible frames with incorrect machine interactions | Use only for disposable CPU bring-up experiments; do not make it the machine clock |
| Every device on every master tick | Direct ordering model and useful as a small oracle for selected interactions | Costs work on idle devices, requires clear clock conversion, and still does not by itself model bus arbitration or bus side effects | Keep as a reference strategy for narrow components only if measured useful |
| Independent host thread per CPU/device | Maps visually to parallel hardware and can use host cores | Race order becomes host-scheduler behavior; shared buses, caches, interrupts, and deterministic replay become harder to define | Reject for canonical machine state; parallelize separate whole instances or offline analysis instead |
| Event scheduler plus serialized shared-bus operations | Skips idle spans while preserving explicit ordering at guest-observable events; supports bounded advancement and deterministic replay | Requires careful clock-domain, same-tick ordering, and contention rules; event correctness remains a model assumption until tested | Recommend; validate interactions incrementally and document timing confidence |

Sega documentation establishes the timed interaction problem but does not prescribe an emulator scheduler. This recommendation is an architectural inference, not a Sega requirement. In particular, a coarse event queue that advances CPUs past a bus write before another device can observe it would only disguise the original batching error.

## Boot and First Proof Boundary

Keep boot modes named and impossible to confuse:

| Route | What it can establish | What it cannot claim |
|-------|----------------------|----------------------|
| `direct-diagnostic` | CPU/memory/bus/device behavior exercised by an authored diagnostic loaded at a documented harness entry point; deterministic API and evidence capture | Retail IPL execution, boot animation/security path, CD Block/media parsing, SYSTEM ID admission, security/area code checks, or compatibility with commercial software |
| `retail-firmware-disc` | Retail boot path for the specifically named machine, firmware identity, area/region profile, media type, and supported peripherals | Other firmware, revisions, regions, add-ons, or games without separate evidence |

Sega's disc-format documentation describes SYSTEM ID, security code, area-code matching, and initial program loading. Its area symbols J/T/U/E encode shipping areas, while the Overview Manual lists clock rates that also vary by NTSC/PAL and display mode. These are separate configuration axes. A directly loaded diagnostic bypasses those checks by construction; report it as a development diagnostic route, never as successful retail boot.

**Recommended tiny first proof:** one explicitly named diagnostic machine profile, a home-authored source-built test program, a headless runner, deterministic logical input, bounded guest-time advancement, typed errors/refusal semantics, semantic assertions, separate raw video/audio capture if the selected slice produces them, and an independent consumer installed outside the source tree. Start with a narrow interaction slice that includes both SH-2 state and shared-memory/bus visibility plus an SCU interrupt or DMA event; include one stable video mode only if required by the diagnostic. Keep the exact console board, area, firmware, video timing, and fixture provenance explicit in the profile metadata. This is not a retail boot profile.

Mark unimplemented hardware as unsupported in that profile and reject configuration that requests it. For this proof, do not imply support for retail IPL/CD boot, arbitrary disc images, CD-DA/XA, full CD Block/SH-1, VDP1 rendering, full VDP2 effects, SCSP/MC68EC000 audio, analog or multi-device peripherals, memory expansion cartridges, game-ROM cartridges, MPEG/VCD, other licensed Saturn models, or ST-V. If a minimal VDP2/raw-frame path is selected, state exactly which modes and features exist. Have the roadmap immediately continue to a real firmware/CD boot slice and a rights-cleared playable path; the diagnostic is the first evidence seam, not the product ceiling.

## Refused Operations and State Guarantees

Specify these postconditions before freezing the public API. Distinguish an API refusal from a guest-visible device error: an unsupported or malformed host request is rejected before mutation; an error returned by emulated media hardware is modeled machine behavior and may change device state.

| Operation | Refusal condition | Required postcondition |
|-----------|-------------------|------------------------|
| Create profile | Unknown profile, unsupported device combination, invalid configuration | No instance is created; output handle remains null/invalid; no global machine state changes |
| Stage input | Invalid device identity, out-of-range axis, wrong profile shape | Previous staged sample and guest state remain unchanged |
| Advance | Invalid instance or invalid/overflowing budget; an output request has undersized buffers | No guest ticks execute and no output buffer is partially written. A valid bounded advance may return partial progress only with an explicit status and exact elapsed guest ticks |
| Advance awaiting media | Requested sector is not yet supplied | Stop at the deterministic pending-sector boundary, preserve request and device state, and return `NEED_SECTOR` with required address/format. No host time elapses in the machine |
| Attach initial media | Malformed/unsupported image or inconsistent catalog | Validate candidate first. On failure, preserve prior machine/media state and return a typed error; no partial track table or buffer replacement |
| Replace media | Drive is not in an allowed eject/open state, or candidate fails validation | On precondition failure, no mutation. Candidate validation failure leaves the already-ejected state with no media. Never silently replace active media |
| Eject | Invalid instance/profile operation | No mutation. Ejecting an already empty/ejected drive is a successful idempotent no-op; normal eject changes modeled CD state at a defined guest boundary |
| Import backup memory | Wrong profile identity, invalid extent/length, corrupt encoding | Existing guest bytes and generation remain identical; validate into temporary storage before commit |
| Export backup memory | Caller buffer too small | Write no bytes; return required size. The core keeps no host path or file handle |
| Restore snapshot | Corrupt/incompatible profile or build-format version | Validate fully before changing the active instance; failure leaves machine state identical. Snapshot state includes scheduler/device timing and relevant pending input/media request identity |

Successful media replacement and reset are state-changing operations, not refusals. If a sector is present but fails CD-level checks, report that through modeled CD status rather than confusing it with image-admission failure. Keep output writes atomic across requested channels: preflight all buffer sizes before advancing or writing any channel.

## Patterns to Follow

### One machine-time authority

**What:** Guest devices store integer cycle/event state and advance only through the machine scheduler. Host frame pacing asks for a bounded amount of guest work; it never determines guest progress.

**When:** Always, including headless tests and front ends.

### Explicit profile and evidence metadata

**What:** Each run declares the actual machine, board/revision if known, firmware/boot route, area symbol/admission, video timing, media/container/track profile, accessories, build, and evidence source. Use `unknown` or `unqualified` where evidence is absent.

**When:** Every supported-profile claim, diagnostic result, bug report, or benchmark.

### Host-parsed media, guest-modeled drive

**What:** Host code owns container parsing and bounded sector retrieval; the machine models CD commands, buffer visibility, interrupts, guest-time waits, track state, and error status. Replacing/ejecting media is explicit.

**When:** Before accepting cue sheets, mixed-mode tracks, audio tracks, replacement, or user-selected images.

### Independent evidence channels

**What:** Report semantic assertions, guest-time progress, raw video, and raw audio separately with format/profile context. Repeated hashes establish repeatability only; an emulator comparison helps triage but is not independent hardware truth.

**When:** Test fixtures, CI, and compatibility statements.

## Anti-Patterns to Avoid

### One host thread per emulated processor

**What:** Let each CPU run concurrently against shared RAM and signals.

**Why bad:** The host scheduler becomes an undocumented tie-breaker. Sega documents shared resources and coordinated interrupt/bus behavior; races can alter guest-visible order and break deterministic replay.

**Instead:** One canonical scheduler serializes machine-visible accesses. Add parallelism across independent whole instances only after there is no shared mutable machine state.

### Letting frame completion stand in for machine timing

**What:** Run the CPUs for an approximate frame, then render and emit all pending interrupts at VBlank.

**Why bad:** SMPC command windows, SCU screen timers, DMA, and mid-frame register updates can be observed inside the frame.

**Instead:** Model observable event and bus boundaries on the selected profile's guest timeline. Increase timing detail where a test or title exposes a mismatch.

### Treating a test-loader path as retail boot

**What:** Inject an executable or initialize memory in the harness, then describe the result as a booted Saturn game.

**Why bad:** It bypasses IPL, media, security and area admission, and firmware behavior.

**Instead:** Label boot route in API/run metadata; qualify retail boot only with the named firmware and media route.

### Letting file I/O or host timing leak into guest execution

**What:** Read a sector, poll a controller, or pace a device from an arbitrary callback during a core advance.

**Why bad:** Replay depends on host scheduling and filesystems, errors can occur after partial mutation, and hostile parsers share a boundary with CPU execution.

**Instead:** Validate outside the core and stage sector/input responses at explicit machine boundaries.

## LibFuturo Fit

The project context records a contract review dated 2026-11-09: LibFuturo is described as an experimental C source API with opaque instances/profiles, logical input, bounded advance, caller-owned outputs, profile persistence, and optional snapshots; the reviewed media input is a bounded contiguous span and does not expose general disc-track streaming or swap. This is a dated project observation, not an independently verified current public contract. Public web research found no matching primary LibFuturo specification; confidence in current fit is LOW. Reinspect the current contract before implementation depends on it.

Design VirtuaSaturn's own deterministic boundary around the real Saturn requirements first. Then write an adapter fit table for: profile/config lookup, exact guest-time units, input sample timing, raw video geometry/field/pixel format, audio cadence, media and sector delivery, eject/replace, backup memory, snapshots, errors, and refused-operation state guarantees. Adopt or extend LibFuturo only after an independently installed consumer proves a useful mapping. A build-only adapter proves type compatibility, not product fit or machine correctness. Do not add a shared media abstraction that silently discards track/index, CD-DA/XA, sector errors, eject state, or deterministic latency.

## Build Order and Rolling Route

1. Write the machine/profile contract, integer time units, error taxonomy, input sampling, media handoff, output formats, and refusal postconditions. Keep area and video timing distinct.
2. Establish portable C build and an installed independent consumer early; keep the core API opaque at the instance boundary and caller-owned for outputs.
3. Implement the memory map and bus transaction instrumentation, then the SH-2 interpreter and documented direct-diagnostic entry. Establish deterministic reset and memory behavior before optimizing.
4. Add the second SH-2, cache/shared-memory visibility assumptions, SCU DMA and interrupt scheduling. A diagnostic should exercise contention/ordering before the model is treated as an architecture baseline.
5. Add VDP2 scan timing and a deliberately small raw display path; then VDP1 drawing and the raster interactions needed for game output. Name the supported modes and field behavior.
6. Add SMPC command timing and a digital pad profile, then SCSP and sound CPU with raw guest audio. Keep host resampling and device output out of the core.
7. Add CD Block/SH-1 and a rights-reviewed disc catalog/sector supply route. Verify malformed image bounds separately from guest-visible CD errors; include eject and media replacement semantics.
8. Qualify one retail firmware/area/media profile without redistributing protected assets. Build a rights-cleared playable path after that baseline, then add broader peripheral/cart profiles and measured compatibility.
9. Revisit LibFuturo against the installed consumer and actual disc/backup/output semantics; make a narrow adapter if it maps cleanly, otherwise document the concrete gaps.

Do not move CPU JIT, broad image-format support, every accessory, ST-V, MPEG, or cross-platform UI ahead of a repeatable correctness baseline and a named playable profile.

## Adversarial Review

- **The scheduler recommendation may front-load precision work.** Keep a narrow implementation and profile; do not design every bus quirk up front. But retain one time authority and explicit transaction hooks so coarse approximations can be replaced without rewriting all devices.
- **A direct diagnostic might produce no user-visible value.** It is acceptable only as a short proof with a named follow-on retail boot/playable milestone. The roadmap must not stop at tests or call this broad compatibility.
- **A deterministic core may still be wrong.** Deterministic replay only proves repeatability. Require independent expected results where available, source-built diagnostics, profile-scoped evidence, and explicit uncertainty. Another emulator is a debugging reference, not a hardware oracle.
- **A public API can freeze too early.** Keep source-level API surface small and version it; do not promise stable ABI before a real independent consumer and host adapter exercise failure states.
- **The bus model can stay vague behind an event queue.** Add contention, simultaneous-access, timer, and same-tick ordering diagnostics. If a case has no source-backed rule, state the assumption and avoid qualifying a profile that depends on it.
- **LibFuturo might evolve.** This is why the adapter review is scheduled after the real core boundary exists; do not treat today's dated observation as a permanent rejection or as a reason to extend a shared contract without a consumer.

## Scalability Considerations

This is a local emulator, not a multi-user service. Scale regression throughput by running independent machine instances in separate worker tasks or processes, sharing only immutable code/fixture data. Keep each instance's mutable scheduler, media cursor, output buffers, backup bytes, and snapshot state isolated. Interactive performance should be measured on named, correctness-passing workloads after the timing model is stable; optimize hot paths without changing guest-visible access order.

## Sources and Confidence

| Finding | Source | Confidence and limits |
|---------|--------|-----------------------|
| Main components, bus assignments, memories, and subsystem responsibilities | [Sega Saturn Overview Manual, 2. Configuration](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p02_10.htm), archival mirror, copyright notice identifies Sega, 1997 | MEDIUM: primary historical Sega text; not a guarantee for every board revision; translated page and summary-level details |
| SCU interfaces, DMA channels, interrupt controller, timers, bus parallelism | [Sega Saturn Overview Manual, 3.2 SCU](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_20.htm) and [SCU User's Manual, 1. Overview](https://www.infochunk.com/saturn/segahtml_en/hard/scu_/hon/p01_01.htm) | MEDIUM: two primary Sega manuals corroborate boundaries; detailed arbitration/timing still needs targeted study |
| Shared SH-2 system and dual CPU precautions | [Sega STN-28 attachment, How to use dual CPU](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/info/hon/stn28_1.htm) | MEDIUM: original developer guidance preserved by an archive; retrieved search extract, not full manual rechecked in this run |
| SMPC command busy state, VBlank-relative timing, interrupt acquisition | [SMPC User's Manual, 2.2 Command issuance](https://www.infochunk.com/saturn/segahtml_en/hard/smpc/hon/p02_20.htm) | MEDIUM: primary Sega manual; scope is documented software interface and timing advice |
| CD subsystem autonomous operation, SH-1 command processing, buffering, data flow, media standards | [Sega Saturn Overview Manual, 3.6 CD-ROM](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_60.htm) | MEDIUM: primary historical overview; does not replace CD Block command and error specifications |
| Retail boot sequence, SYSTEM ID, security/area code, initial program | [DISC Format Standard Specifications, Boot System](https://www.infochunk.com/saturn/segahtml_en/prgg/sofg/disc/hon/p04_10.htm) | MEDIUM: primary Sega developer specification; precise qualification still depends on firmware/revision/media evidence |
| Area symbols by shipping area | [Sega Developer's Information STN-31](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn31.htm), dated 1995-03-16 | MEDIUM: primary dated bulletin; area admission is distinct from selected NTSC/PAL video timing |
| CPU clock differs by display and NTSC/PAL mode | [Sega Saturn Overview Manual, 3.1 CPU](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_10.htm) | MEDIUM: primary historical manual; select an exact timing profile before implementation claims |
| Current LibFuturo contract | Project context review dated 2026-11-09 only; no matching public primary contract located in this research | LOW for currentness; recheck accessible source before relying on any mapping |

## Unknowns for Phase-Specific Research

- Exact target console board/revision and first firmware/area profile remain open.
- Select the authoritative integer master-time unit and verify all clock ratios, wait states, bus ownership, cache behavior, tie ordering, and simultaneous CPU/DMA access rules against targeted Sega manuals and diagnostics.
- Detail required for SH-1/CD Block timing, sector formats, track/index and subchannel behavior, CD-DA/XA, tray state, read errors, and replacement semantics is not resolved by the Overview Manual.
- Establish the first VDP1/VDP2 output mode, line/field behavior, register side-effect timing, and raw pixel contract.
- Identify a rights-cleared firmware and media route for retail boot/playability and the independent oracle available for each assertion.
- Reinspect the current LibFuturo API and test an adapter against an independently installed consumer; current fit confidence is LOW.
- Exact C edition, compiler/build/test matrix, public API evolution policy, and performance targets need separate stack/phase research.
