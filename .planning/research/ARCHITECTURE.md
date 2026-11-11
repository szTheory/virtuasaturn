> **Current milestone: v1.2 Guest-driven VDP1 graphics and play.**
> Use the [approved v1.2 synthesis](v1.2-scope/SUMMARY.md) and
> [active requirements](../milestones/v1.2-REQUIREMENTS.md) for current decisions.
> The v1.1 research below is retained historical context; its deferred VDP1
> scope and preliminary recommendations do not override the approved v1.2 scope.

# Architecture Patterns

**Domain:** Deterministic Sega Saturn emulator core  
**Researched:** 2026-11-10
**Overall confidence:** MEDIUM

**Evidence scope:** The v1.1 machine subset below is grounded in archival primary Sega and Renesas manuals, cross-checked across their public mirrors; confidence is MEDIUM for documented interfaces and LOW for direct-loader conventions, cycle timing, cache aliases, and hardware qualification. The scheduler/API details are recommendations inferred from those sources. LibFuturo currentness remains LOW confidence.

## Recommended Architecture

Build one canonical, single-owner machine instance. Give it an integer guest-time timeline, deterministic event ordering, and an explicit model of the Saturn's CPU, A-bus, and B-bus accesses. The host supplies configuration, logical input, media sectors, and caller-owned output buffers; it owns wall-clock pacing, files, physical devices, presentation, and durable storage. Keep media parsing outside machine execution.

The Sega Overview Manual identifies two SH-2s, the SCU, VDP1, VDP2, SCSP plus MC68EC000, SMPC, and a separate SH-1/CD subsystem. It assigns the SCU bus, DMA, and interrupt roles, and describes A-bus media, B-bus video/audio, and CPU-bus system memory/control. Sega's SCU material also documents screen-synchronized interrupt timers and parallel work over independent buses. These boundaries are enough to rule out a design that simply runs each CPU or device on its own host thread and hopes their shared-memory effects line up. The exact arbitration rules and cycle ratios still need phase research against the selected machine profile.

The full-system component map later in this document is the longer-term architecture, not the v1.1 backlog. The immediate milestone should add one small original guest program to the already-tested diagnostic core while leaving the rest of the Saturn explicitly unavailable.

## v1.1 Recommended Playable Machine Slice

### Decision

Build a **rights-cleared original single-screen game, injected into WorkRAM-H, using one master SH-2, VDP2 NBG0 RGB bitmap output, and one Saturn digital pad through the guest-visible SMPC INTBACK interface**. Keep it silent. This is the smallest credible route found that executes actual guest code against documented Saturn memory-mapped video and controller interfaces. The game owns its movement, score, win/loss, and restart state; the host supplies logical controller samples and presents copied raw frames.

Name it conservatively, for example `saturn-original-ram-ntsc-320x224-vdp2-smpc-pad-r0`. The machine/revision, area behavior, and hardware timing remain unqualified. Record video mode separately as NTSC normal non-interlaced 320×224; record timing accuracy as unqualified. Record the boot route as emulator-side original-program injection at a defined WorkRAM-H entry, explicitly bypassing retail IPL, firmware, disc security, and area admission. Media, VDP1, SCU DMA/interrupts, slave execution, sound, and persistence remain unsupported in this profile.

| Candidate route | Recommendation | Why |
|---|---|---|
| Original silent 2D game, direct RAM load | Select | Content and source can be authored and rights-reviewed locally; it bypasses firmware/disc prerequisites while still requiring guest SH-2 code to initialize and write real VDP2 registers/VRAM and to request/consume actual SMPC pad reports. Author the first program in original SH-2 assembly and use a pinned, documented open cross-assembler/linker as build-only tooling; avoid a Saturn SDK/runtime dependency. |
| Jo Engine FPS sample | Defer | The upstream project documents sample/CD-image workflows and a procedural 3D demo, but this expands the first proof toward boot/media, VDP1/3D, and sample/asset/component provenance. The exact sample and its transitive inputs still need a pinned rights/build audit. It is a useful later candidate, not a smaller machine slice. |
| Original program built with Jo Engine or Yaul | Defer | Original game content helps control asset rights, but does not by itself clear SDK/toolchain components, generated binaries, startup assumptions, or boot format. This route is attractive if the direct-load toolchain proves too costly, after auditing one exact upstream revision and build recipe. |

This is a narrow engineering proof, not a retail compatibility claim or market differentiator. A direct loader is a host/test bootstrap, not a Saturn consumer boot path. Its credibility comes from the guest executing the game loop and performing guest MMIO; do not draw the score, write the guest's button register, or construct the displayed frame in the host.

### Machine map and minimum guest workload

Use one documented SH-2-visible address map and explicit access widths. A profile may expose only these source-backed regions; do not mirror arbitrary aliases or silently route holes to RAM.

| Guest-visible region | v1.1 use | Contract and limits |
|---|---|---|
| WorkRAM-H `0x06000000–0x060FFFFF` | Program, data, stack, game state | Sega's SCU map identifies 1 MiB. Admit one copied image within this range (recommended entry at `0x06004000`) and define initial PC/SP/register state in a profile-specific loader contract. No firmware/boot ROM is implied. |
| VDP2 VRAM `0x05E00000–0x05E7FFFF` | NBG0 bitmap data | 512 KiB mapped VDP2 VRAM in the Saturn map. A 512×256, 15-bit RGB bitmap stored in 16-bit words uses 256 KiB. Exact bank/boundary/cycle-pattern setup needs Phase 8 research. |
| VDP2 registers at `0x05F80000 + offset` | Configure normal 320×224 mode, NBG0 bitmap/RGB format, display enable and layer priority | Implement a narrow 16-bit-aligned write allowlist only. Source manual register fields include TVMD, RAM control, VRAM cycle pattern, BGON, NBG0 color/bitmap control, bitmap map boundary, and priority. Preserve reserved-bit rules; do not expose the whole register block as ordinary RAM. |
| SMPC physical region `0x00100000–0x0010007F`; SH-2 interface examples use `0x201000xx` addresses | Guest issues INTBACK and reads its returned standard-pad record | Byte-only odd-address register behavior. Phase 9 must pin the exact canonical guest alias and OREG layout from the manual before freezing the map; unsupported aliases fault/refuse rather than mirror by guess. |

Use VDP2's NBG0 bitmap path, not a host framebuffer shim. Sega's VDP2 manual documents NBG0 bitmap dimensions beginning at 512×256; it separately selects 320 horizontal and 224 vertical lines in normal non-interlaced mode. Select 32768-color RGB mode: scroll RGB data bypasses CRAM and carries five bits per channel in Saturn bit order. Keep CRAM and VDP1 unimplemented. The visible output is the upper-left 320×224 crop of the guest's 512×256 bitmap; the native bitmap row is 1024 bytes, while a packed visible `RGB555` row is 640 bytes. Define exported byte order, bit/channel order, stride, and conversion exactly before the public video API is frozen. There is no audio output.

The input path must be SMPC-visible. In the selected one-pad profile the guest writes the documented INTBACK parameters/command, polls command completion/status, and reads the Port 1 OREG result. A standard Saturn digital pad reports an ID and two active-low button bytes; first data contains directions, Start, A/B/C, and second data contains R/X/Y/Z/L. The core samples host logical buttons at a fixed guest-frame boundary and converts them to that report; the host never writes the game's memory or synthesizes the OREG response directly. The SMPC manual permits polling command completion when SMPC interrupts are masked, so this first slice can avoid SCU interrupt delivery. Prefer this automatic collection path over SH-2 direct PDR mode: direct mode is a separate port protocol and does not give the guest the standard SMPC report without implementing that protocol. Keep command/VBlank timing deterministic but explicitly unqualified; exact OREG offsets, 15-byte/0-byte port mode settings, and legal command issue windows are Phase 9 source-research items.

The first game should be a small but real loop, not a register diagnostic: a 3-lane target-catching game with left/right movement, A-button hits, a deterministic target schedule, score and lives held in guest WorkRAM, win/loss screens, and Start-to-restart. Render player/target/score/lives as guest-written VDP2 pixels. Completion requires an input sequence that moves a target/player, reaches a win, loses in a separate run, and resets through the guest's Start path. This creates semantic state, visible state, and restart behavior that can be independently observed without audio, disc boot, or protected content.

The guest ISA must grow beyond the current fixture decoder, which has no loop branches or byte I/O. Start from the actual instructions emitted by the pinned original program/toolchain, then admit only that audited set: at minimum byte loads/stores for SMPC, word loads/stores for VDP2 registers/pixels, longword WorkRAM accesses and PC-relative literals, arithmetic/logic/compare needed by the game, conditional/unconditional branches, and correct SH-2 delay-slot/PC behavior. Track the T bit for compare/test and branch conditions. If the program uses calls, add and test PR/BSR/RTS semantics; otherwise keep the first assembly leaf routine call-free to avoid that expansion. Enforce alignment, access widths, bus mapping, unsupported opcodes, branch/delay-slot faults, and instruction budgets before an adversarial program can run unbounded. Derive instruction encodings and edge cases from Renesas' SH-1/SH-2 software manual, not from a host implementation's decoder.

### Component boundaries and data flow

```mermaid
flowchart LR
  Host[Interactive host or headless runner] -->|copied logical pad events at frame indices| API[Profile-scoped C API]
  API --> M[One deterministic original-program machine]
  M --> CPU[Master SH-2 subset]
  CPU <--> RAM[WorkRAM-H]
  CPU <--> SMPC[SMPC INTBACK / Port 1 digital pad subset]
  CPU <--> VDP2[VDP2 NBG0 bitmap/register subset]
  VDP2 -->|copied 320x224 raw RGB555 frame| API
  API -->|caller-owned bytes and metadata| Host
  Host -->|window, keyboard mapping, wall clock| Host
```

| Boundary | Responsibility |
|---|---|
| Canonical machine instance | Own SH-2 state, WorkRAM-H, VDP2 VRAM/register state, SMPC command/report state, synthetic guest frame/time, and generated raw frames. No host clock, file reads, presentation calls, or expected game answers. |
| Program loader | Validate image/entry/stack and resource bounds; copy all bytes before publishing PC; define the reset-to-entry shim. Failure preserves the runnable machine and output descriptors. The loader's direct entry is explicitly not IPL boot. |
| Input API | Accept a bounded, all-or-nothing batch of logical Port 1 states keyed to guest frame index. Physical key/controller mapping stays in the host. The machine samples it only at the documented model boundary and exposes it to the guest through INTBACK. |
| Frame/time runner | Add a separate bounded frame-advance operation for the playable profile; keep `vs_instance_advance` diagnostic tick semantics unchanged. Guest frame count is deterministic model time, not SH-2 cycles or a hardware cadence claim. Cap guest instruction work per call and return exact partial progress/guest stop. |
| VDP2 output | Derive frames from guest VRAM plus allowed NBG0/TV registers. Report only the initialized, fixed raw format/geometry. A read copies a complete frame to caller storage; short buffers or not-ready output write nothing and do not advance the machine. |
| Host frontend | Own monotonic wall-clock pacing, keyboard mapping, window creation, scaling/presentation, and process UX. It consumes copied frames and stages input only through public API. Headless tests use the same public boundary without a UI library. |

Preserve both v1.0 diagnostic profiles byte-for-byte in their existing contract and tests. Add a third, separate playable profile and explicit load/step/input/video operations or strictly profile-gated extensions. Do not reinterpret the current synthetic pad latch, 256-byte VRAM windows, `vs_instance_load_shared`, or synthetic instruction-dispatch ticks as Saturn hardware. Continue to report audio/media/backup/snapshot unavailable for the playable profile. The public source API is not a stable ABI; append new result/status fields only with documented source compatibility, complete refusal behavior, and an installed consumer.

The playable API must separately describe system/profile, machine/revision, area, video mode, boot route, media, and peripherals. Add output format, visible geometry, stride, required capacity, frame identity, and caller ownership. Input is logical and frame-indexed; internal SMPC data is active-low. Profile-specific reset returns to deterministic mapped device/CPU state and clears pending events/output readiness; successful program load atomically replaces execution state without changing profile identity. Null pointers, invalid access widths, address overflow, malformed image/entry, instruction-budget overflow, unsupported device routes, and undersized buffers are host refusals: consume zero time and preserve machine/result/output storage. A guest bad-address/opcode or device status is instead a guest outcome with exact progress and typed metadata.

### Timing and explicit profile differences

Use one deterministic timeline for this profile, but do not invent cycle claims. Keep the v1.0 diagnostic timestamp rules unchanged. For v1.1, expose logical frame advancement plus a bounded guest-instruction budget; host pacing decides when to request the next frame but does not enter machine state. At each frame boundary, sample the staged Port 1 state, process due SMPC collection/status transitions, run guest instructions under the fixed model budget, and then derive the raw bitmap frame in one documented order. Pollable INTBACK is sufficient for the first program; full IRQ routing, cycle-exact VBlank command windows, per-scanline raster timing, SH-2 wait states/cache behavior, simultaneous bus arbitration, and slave scheduling remain explicitly unqualified. If the game needs a timing behavior beyond this policy, deepen the profile instead of hiding that dependency in host code.

| Existing profiles | New playable profile | Not implied |
|---|---|---|
| `direct-diagnostic`: one CPU, 4 KiB synthetic RAM, old dispatch tick rules | One guest-loaded master CPU, 1 MiB WorkRAM-H map, narrow SH-2/MMIO subset, VDP2 bitmap, SMPC digital pad input, logical guest frames | Retail IPL, firmware, disc/CD Block/SH-1, SCU, slave execution, VDP1, audio, backups, other video modes, any hardware revision/accuracy, area/region admission, or compatibility with existing games |
| `shared-machine-diagnostic`: two CPU contexts, 256-byte WorkRAM-H/VDP1 windows, modeled SCU transfer and synthetic high-level pad latch | Input through actual SMPC guest registers/report, output from guest VDP2 registers/VRAM | The shared diagnostic's synthetic `0x01000000` latch is not an alias for SMPC and must not be enabled as the playable input path |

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
| `original-direct-ram` | Rights-cleared original guest program copied to actual WorkRAM-H and executed by the named SH-2/device subset; real guest MMIO for selected video and input paths | Retail IPL/firmware/disc boot, normal consumer loading, other devices or titles, or hardware accuracy beyond the named evidence |
| `retail-firmware-disc` | Retail boot path for the specifically named machine, firmware identity, area/region profile, media type, and supported peripherals | Other firmware, revisions, regions, add-ons, or games without separate evidence |

Sega's disc-format documentation describes SYSTEM ID, security code, area-code matching, and initial program loading. Its area symbols J/T/U/E encode shipping areas, while the Overview Manual lists clock rates that also vary by NTSC/PAL and display mode. These are separate configuration axes. A directly loaded diagnostic or original program bypasses those checks by construction; report it as a development route, never as successful retail boot.

**v1.0 diagnostic baseline:** the completed direct/shared diagnostic profiles establish the public lifecycle, bounded execution, shared-memory interaction, event evidence, and refusal contract. **v1.1 playable proof:** add the distinct `original-direct-ram` slice specified above; do not broaden it into dual-CPU/SCU, CD boot, or retail compatibility. Keep board/revision, area, firmware, video timing accuracy, and fixture provenance explicit in profile metadata. Neither route is a retail boot profile.

Mark unimplemented hardware as unsupported in the playable profile and reject configuration that requests it. This v1.1 route is rights-cleared guest software play through direct injection, but it does not imply retail IPL/CD boot, arbitrary disc images, CD-DA/XA, full CD Block/SH-1, VDP1 rendering, full VDP2 effects, SCSP/MC68EC000 audio, analog or multi-device peripherals, memory expansion cartridges, game-ROM cartridges, MPEG/VCD, other licensed Saturn models, or ST-V. State the exact NBG0 mode and raw-frame format. Later milestones may choose a named firmware/media boot profile after rights and requirements are established; the completed diagnostics are an evidence seam, not the product ceiling.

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

For the active v1.1 milestone, continue numbering from Phase 6:

6. Settle rights-cleared original content/build/loader scope; name the direct-RAM profile, machine map, program entry contract, time unit, SMPC input boundary, video output bytes, typed errors/refusal rules, and the exact playable acceptance game. Reuse the v1.0 API/evidence contract and flag unresolved register/timing specifics for later phases.
7. Add the profile-scoped WorkRAM-H map, direct program loader, master SH-2 execution, and only the instructions required by the pinned guest. Preserve both diagnostic profiles and add source-backed ISA, alignment, delay-slot, unsupported-opcode, and bounded-loop checks.
8. Implement the VDP2 NBG0 15-bit RGB bitmap path: documented VRAM/register mappings, minimal CPU-write allowlist, normal 320×224 output mode, deterministic frame extraction, and caller-owned raw frame copy. Keep VDP1, CRAM-based palettes, effects, and audio unavailable.
9. Implement the Port 1 Saturn digital pad guest path through SMPC INTBACK, including byte-width register semantics, pollable command status, frame-indexed host sampling, and active-low OREG bytes. No host-side guest latch; no interrupts required for the polling first slice.
10. Add the original three-lane playable program and a thin interactive host route; qualify state progression, win/loss/restart, and visible raw frames through the public API and installed consumer. Keep rights/provenance attached to original source and generated binary.
11. Audit the selected machine slice adversarially and verify complete failure controls, native/sanitizer/package paths, independent semantics and visual pixels, repeatability, and output-buffer/refusal postconditions. Do not call this hardware qualification.

After v1.1, return to the longer-term systems route: widen bus/cache/dual-SH2/SCU arbitration and interrupts based on a named workload; add VDP1 command-list/VDP2 composition only when a real guest requires it; then study SCSP/audio, CD Block/SH-1/media and retail firmware boot as separate profiles. Keep area and video timing independent. Revisit LibFuturo against the installed playable consumer and actual output/input contract; add an adapter only if it preserves the game-facing behavior without a new mandatory dependency.

Do not move CPU JIT, broad image-format support, every accessory, ST-V, MPEG, or cross-platform UI ahead of a repeatable correctness baseline and a named playable profile.

## Adversarial Review

- **The scheduler recommendation may front-load precision work.** Keep a narrow implementation and profile; do not design every bus quirk up front. But retain one time authority and explicit transaction hooks so coarse approximations can be replaced without rewriting all devices.
- **A direct diagnostic might produce no user-visible value.** The v1.0 proof is complete; v1.1 addresses the concern with an original playable guest using real mapped VDP2 and SMPC interfaces. The roadmap must not stop at tests or call this broad compatibility.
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
| SH-2 architectural instructions and memory/instruction behavior | [Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696), §§3.2 and 6.1 | MEDIUM: authoritative ISA reference; implemented subset and delay/exception behavior still need independent tests |
| SH-2-visible Saturn memory/device map | [Sega SCU User's Manual ST-097-R5-072694](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf), §1.2 | MEDIUM: primary archival manual; aliases, access widths, wait states and revision-specific behavior need exact scoped implementation research |
| NBG0 bitmap, register/VRAM organization, 320×224 normal mode, and RGB output | [Sega VDP2 User's Manual ST-058-R2-060194](https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf), §§1.1–1.2, 2, 3, 4.2, 10.2, 15.2–15.3; [bitmap organization](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p04_20.htm) | MEDIUM: primary manual copy; source establishes supported mode/register facts, not the model's renderer correctness or scan cadence |
| VDP1 command-list work excluded from first output path | [Sega VDP1 User's Manual ST-013-R3-061694](https://antime.kapsi.fi/sega/files/ST-013-R3-061694.pdf), §§2.1, 3, 6 | MEDIUM: primary manual; details show command-table/framebuffer pipeline that this profile intentionally does not implement |
| Standard digital pad records and INTBACK input collection | [Sega SMPC User's Manual ST-169-R1-072694](https://antime.kapsi.fi/sega/files/ST-169-R1-072694.pdf), §§2.2, 2.4, 3.1, 3.3; [control-mode flow](https://www.infochunk.com/saturn/segahtml_en/hard/smpc/hon/p03_10.htm) | MEDIUM: primary manual copy; Port 1 OREG byte offsets, port-size packing, and timing model must be pinned before implementation |
| Jo Engine and Yaul as deferred program/toolkit options | [Jo Engine](https://www.jo-engine.org/), [Jo Engine releases](https://github.com/johannes-fetz/joengine/releases), [Yaul](https://github.com/yaul-org/libyaul) | LOW: upstream projects are primary sources, but no exact sample/source/build/dependency/redistribution audit was part of this architecture decision |

## Unknowns for Phase-Specific Research

- Exact target console board/revision and first firmware/area profile remain open.
- Select the authoritative integer master-time unit and verify all clock ratios, wait states, bus ownership, cache behavior, tie ordering, and simultaneous CPU/DMA access rules against targeted Sega manuals and diagnostics.
- Before freezing v1.1, pin the direct-loader CPU initialization (PC, SP, SR and cache policy), the canonical guest aliases for WorkRAM-H/SMPC/VDP2, all admitted SH-2 opcodes and delay-slot rules, and the SMPC Port 1 result/OREG layout. The selected direct loader bypasses Saturn reset/boot and does not establish a normal application launch path.
- Derive the exact VDP2 reset-register values, VRAM bank/cycle-pattern assignments, bitmap base alignment/offset, VDP2 pixel byte order and row mapping, and when a complete stable frame is observable. Keep the implementation profile to one NBG0 bitmap mode and one fixed geometry until those values have independent tests.
- Settle deterministic input sampling and frame advancement policy for the first guest: source manuals constrain INTBACK to a VBlank-relative window, while this profile's per-frame instruction quantum is model policy. If the original game/toolchain needs actual cycle or interrupt behavior, deepen the profile before using those results as acceptance evidence.
- Pin one original game source and reproducible target-build toolchain; inspect generated SH-2 instructions and image/startup assumptions before selecting the emulator ISA subset. Do not assume Jo/Yaul repository or engine licensing clears sample assets, startup binaries, SDK-derived material, or generated media.
- Hardware, firmware, area, retail-media, and user-held content evidence remain absent. An emulator comparison or exact frame hash can cross-check the software model, not establish independent Saturn hardware truth.
- Detail required for SH-1/CD Block timing, sector formats, track/index and subchannel behavior, CD-DA/XA, tray state, read errors, and replacement semantics is not resolved by the Overview Manual.
- Establish the first VDP1/VDP2 output mode, line/field behavior, register side-effect timing, and raw pixel contract.
- Identify a rights-cleared firmware and media route for retail boot/playability and the independent oracle available for each assertion.
- Reinspect the current LibFuturo API and test an adapter against an independently installed consumer; current fit confidence is LOW.
- Exact C edition, compiler/build/test matrix, public API evolution policy, and performance targets need separate stack/phase research.
