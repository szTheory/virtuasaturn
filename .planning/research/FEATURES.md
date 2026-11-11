> **Current milestone: v1.2 Guest-driven VDP1 graphics and play.**
> Use the [approved v1.2 synthesis](v1.2-scope/SUMMARY.md) and
> [active requirements](../milestones/v1.2-REQUIREMENTS.md) for current decisions.
> The v1.1 research below is retained historical context; its deferred VDP1
> scope and preliminary recommendations do not override the approved v1.2 scope.

# Feature Landscape

**Domain:** Sega Saturn emulator with both a player-facing path and a reusable deterministic core  
**Researched:** 2026-11-10
**Confidence:** MEDIUM

## Feature Landscape

Saturn emulation already has established choices across accuracy-oriented cores, GPU-enhanced emulators, and consumer apps. A playable VirtuaSaturn eventually needs familiar boot, media, input, A/V, and save behavior. A small first engineering proof can validate the core and consumer boundary without pretending to be a usable game emulator. No adopter interviews or implementation evidence exist yet, so differentiation below is a hypothesis.

## v1.1: Rights-Cleared Playable Route

The current milestone should prove one small, interactive, project-authored silent 2D Saturn program through actual guest execution, guest-visible video, and a Saturn-facing input path. Keep it an honest narrow profile: a firmware-free authored-program injection route is a valid first boot route if it is named as such; it does not qualify retail IPL, firmware boot, disc boot, Saturn timing, or broad compatibility. Build the program and its assets from recorded original sources, pin the recipe/toolchain, record exact input/output expectations and hashes, and keep generated binaries local until their redistribution rights are documented. Do not use content copied from games, SDKs, commercial media, or unreviewed examples.

### Host route decision

| Route | Fit for this milestone | Costs and failure modes | Recommendation |
|---|---|---|---|
| **AppKit native window with a small Objective-C host around the C core** | Apple documents NSView as the drawing and event surface, NSEvent/NSResponder for keyboard delivery, and bitmap capture of a view. CMake can build an executable as a macOS application bundle. This directly targets the one observed host, macOS arm64. | Adds a small Objective-C host target, macOS-specific window/event code, an app bundle, and AppKit integration coverage. Keep Objective-C and framework calls outside the deterministic C core. | **Choose this for v1.1.** It adds no third-party runtime, starts as a local app, and keeps the core in C. Preserve a narrow C host seam so SDL or another frontend can be evaluated later. [AppKit NSView](https://developer.apple.com/documentation/appkit/nsview), [AppKit event handling](https://developer.apple.com/documentation/appkit/nsevent), [CMake app bundle](https://cmake.org/cmake/help/latest/prop_tgt/MACOSX_BUNDLE.html) |
| SDL3 native host | Official SDL3 provides window, keyboard/event, and texture-rendering APIs, and its CMake guide documents installed-package and vendored integrations across many platforms. SDL is distributed under zlib terms. | Adds an external versioned build/runtime dependency plus acquisition, packaging, update, and license-provenance work. Its portability value is real when more than one host platform is required. | Defer until a concrete second platform or controller/input need pays for the dependency. Do not add it merely to avoid a small macOS host. [SDL3 CMake](https://wiki.libsdl.org/SDL3/README-cmake), [SDL project/license](https://github.com/libsdl-org/SDL), [SDL_CreateWindow](https://wiki.libsdl.org/SDL3/SDL_CreateWindow), [SDL_RenderTexture](https://wiki.libsdl.org/SDL3/SDL_RenderTexture) |
| Browser canvas/input with a local HTTP host or WebAssembly build | A minimal loopback server with Canvas/JavaScript can avoid a third-party native window library; Emscripten also supports browser-facing C I/O and a requestAnimationFrame/event-loop main loop. | A server must bridge browser input and frame output to the native core, handle its local port/origin and lifetime, and safely serve assets. A Wasm route instead needs a separate loader/package and browser focus/input integration; browser execution must return to the cooperative event loop and Wasm loading is asynchronous by default. Python's built-in http.server explicitly provides only basic security. | Defer. The browser path does not reduce v1.1 scope or dependencies while the product target is a local macOS app. Revisit only for an explicit browser distribution goal, with server isolation/security reviewed separately; do not make a hand-rolled HTTP parser a hidden host feature. [Emscripten runtime](https://emscripten.org/docs/porting/emscripten-runtime-environment.html), [WebAssembly loading](https://emscripten.org/docs/compiling/WebAssembly.html), [Python HTTP server warning](https://docs.python.org/3/library/http.server.html) |

### v1.1 user-facing requirements

| Category | Requirement | Acceptance evidence |
|---|---|---|
| Provenance and route | **PLAY-01** The guest and all artwork/data are original project-authored material; a manifest records source revision, build recipe/toolchain, output digest, provenance/rights status, profile, and independent expected results. | Regenerate the local guest from the pinned source with no network fetch or protected input; compare its digest and manifest fields. Do not put generated guest binaries in public CI or redistribute them without recorded permission. |
| Provenance and route | **PLAY-02** The emulator names the exact firmware-free program-load/boot route and profile fields, and reports unsupported retail IPL, firmware, disc, audio, timing, and peripherals explicitly. | Profile and run report identify machine/device subset, boot route, area/video uncertainty, build, fixture, and output availability; claims never exceed observed fields. |
| Guest execution, display, input | **PLAY-03** The original guest's SH-2 code performs a bounded, visible 2D interaction using a source-supported Saturn memory/video subset; raw pixels are generated from guest-written machine/video state. | A host-free run executes guest instructions, reaches independent guest-written state predicates, and emits a named raw pixel format/geometry/stride/frame identity. VRAM dumps alone do not count as frames. |
| Guest execution, display, input | **PLAY-04** The guest reads the controller through the selected Saturn-facing register/protocol path, with only the minimum documented SMPC/peripheral behavior needed by this program. | A deterministic button press and release traverse guest code and the emulated device path, change guest-owned state, and alter expected raw pixels. Direct host-side drawing, test-only logical-input reads, or the current diagnostic input latch as a substitute device fail this requirement. |
| Guest execution, display, input | **PLAY-05** The public C output API returns copied raw frames and metadata, and rejected/short-buffer requests preserve caller output. | Independent tests check dimensions, format, row stride, frame progression, representative/full expected pixels, refusal sentinels, and repeatability. No AppKit object, host clock, or display state enters the core. |
| Guest execution, display, input | **PLAY-06** Physical key state is sampled and mapped by the host at a defined guest-time boundary; host event timestamps and wall-clock pacing never become machine inputs. | Same fixed guest-time/input sequence yields the same state and raw frames across fresh runs and different advance chunking. Focus loss/reset clears held host keys without a stuck guest button. |
| Host usability | **PLAY-07** A user can launch the local macOS app, see the actual guest image in a window, learn the small control map, play the interaction, restart/replay, and close cleanly. | AppKit integration checks a created visible window, focused key handling, frame update, reset/replay, normal close, and bounded shutdown. The app contains no fake host-controlled game animation. |
| Host usability | **PLAY-08** Host pacing and scaling are presentation policy only; slow rendering may slow or skip presentation but cannot alter deterministic guest results. | Hold guest input and guest-time budgets fixed while varying host render/pacing; machine-state and raw-frame predicates stay fixed. Report host pacing separately from synthetic guest time. |
| Installed consumer | **PLAY-09** The AppKit host is a separately built Release consumer of an installed, relocated public C package, with no private source/build headers or internal symbols. | Copy the host/consumer sources to an external temporary root, install and move the public package, disable package registries, inspect actual compile/link inputs, build the app, and run its bounded guest integration path outside source/build roots. |
| Failure controls | **PLAY-10** The harness fails closed for wrong expected pixels/state, missing or malformed raw frames, missing input effect, unsupported profile, failed package inputs, timeout, launch failure, crash, and cleanup/reap failure. | Flip one expected pixel/state value, remove/shorten a frame, suppress a key event, hide each installed package artifact in fresh configure/build checks, and exercise child timeout/crash controls; every mutation must produce its expected nonzero failure class. |

### Verification plan and limits

Keep the evidence seams separate. First run the real guest through the core in a bounded host-free runner and independently assert guest progress, controller-visible state, raw pixel predicates, and three fresh-run equality. Use authored expected pixels from a small specified scene, not a second emulator as the oracle. Then exercise the same installed C API from an external Release consumer that owns the AppKit host. Capture the NSView's actual draw path into an NSBitmapImageRep and compare it with the expected image; check NSWindow visibility and send synthetic key-down/key-up NSEvents through NSApplication/NSWindow responder dispatch. Apple documents those APIs, so the native mapping and drawing transport can be tested without a person or Accessibility permission. Synthetic events do not prove that a physical keyboard generated the event, and a cached view bitmap/window visibility check does not prove monitor scanout or an unobscured user's visual perception. Record those as limits; do not turn them into a required human UAT if guest, responder, and bitmap assertions cover the milestone's functional behavior. [NSView bitmap capture](https://developer.apple.com/documentation/appkit/nsview/cachedisplay%28in%3Ato%3A?language=objc), [NSApplication event dispatch](https://developer.apple.com/documentation/appkit/nsapplication/sendevent%28_%3A%29?language=objc), [NSWindow visibility](https://developer.apple.com/documentation/appkit/nswindow/isvisible?language=objc)

Bound each host/guest subprocess, collect and reap it, and keep raw streams local. Wrong-state/pixel, no-input, missing-frame, malformed-frame, wrong-package, timeout, crash, and failed-child controls must prove the harness detects the failure being claimed. Run correctness and performance evidence separately: only profile a representative silent 2D guest with identical expected state and pixels, separating core execution from AppKit scaling/presentation. A synthetic instruction loop or display-only animation is not the playable workload. Keep the native, sanitizer, and installed checks aligned through the existing canonical harness; add recurring CI only if its distinct feedback outweighs platform setup and runtime. No broad platform matrix, cache, browser host, or permanent benchmark is justified by current evidence.

### Suggested roadmap from Phase 6

1. **Phase 6 — Rights-cleared guest and deterministic machine slice.** Pin the original program, build provenance and exact firmware-free route; implement the specific guest CPU, memory, raw video and Saturn-facing pad behaviors it uses. Establish independent semantic and pixel predicates before UI. This ordering keeps a working screenshot from hiding a fake/non-Saturn guest path.
2. **Phase 7 — AppKit playable host.** Build the smallest macOS app bundle that samples host keys at explicit guest boundaries, advances bounded guest work, presents copied core frames, and supports help, restart/replay, focus-loss clearing and exit. Keep host pacing, timestamps and bitmap conversion out of the core.
3. **Phase 8 — Installed Release consumer and failure-sensitive qualification.** Relocate the installed package, build the AppKit app from copied public consumer sources, exercise native responder/draw paths, and bind independent state/pixel predicates and negative controls into evidence. Benchmark only if the named workload reveals a real lag or a rendering implementation decision needs measurement.

**Primary risk:** A clean window or changing rectangle can look playable while actually being a host animation driven by test input. Require executed guest code, guest-owned state, actual Saturn-facing controller semantics, and pixels rendered from guest video state in the same run. A firmware-free authored-program profile is a narrow Sega Saturn machine experiment; it must not be described as firmware/retail boot or hardware-accurate timing. Device behavior and address maps still need source-backed, phase-specific implementation research before the profile can be frozen.

### Table Stakes for a Playable Emulator

| Feature | Why Expected | Complexity | Notes |
|---------|--------------|------------|-------|
| Correct, named Saturn machine profile with coherent device timing | A game depends on interaction among CPUs, buses, video, sound, CD and SMPC; isolated component success does not imply games run | HIGH | Start with one explicit retail model/profile. Expand by measured interaction evidence. Do not claim a profile from BIOS animation or one subsystem test. |
| User-provided firmware and explicit boot/area selection | Established cores require or strongly recommend Saturn BIOS files, and regional firmware/media pairing affects boot | HIGH | Never bundle firmware. Represent area/firmware admission separately from NTSC/PAL video timing; explain missing, invalid, or mismatched inputs. |
| Disc images with correct track and sector semantics | Saturn titles use CD media; cue/track descriptions preserve more than a flat ISO and multi-disc titles need media replacement | HIGH | Begin with one declared format/profile, then broaden. Preserve mixed-mode/audio track and sector boundaries where supported. Parse hostile metadata with resource limits. |
| Predictable host control and standard gamepad input | Every consumer core examined documents controller mapping and the normal pad is the basic way to reach in-game behavior | MEDIUM | Map logical input at defined guest-time boundaries. Keep host key/gamepad APIs outside the machine. Support more Saturn-specific devices only as separately qualified profiles. |
| Raw video/audio delivery with stable pacing | A playable emulator must present the machine's outputs on a host; incumbents expose geometry, frame timing, sample rate, and rendering choices | HIGH | Preserve raw guest outputs and timing separately from host display/audio. Scaling, filters and frame skipping must not silently change accuracy claims. |
| Persistent internal backup memory and explicit save ownership | Saturn software writes internal and cartridge backup RAM; existing cores/apps expose save files and memory managers | HIGH | Model guest memory independently of filesystem writes. Specify import/export, identity, flush, reset and failed-write behavior. Treat snapshots separately from durable guest saves. |
| Reproducible compatibility and troubleshooting information | Existing projects publish compatibility status, supported formats, per-game prerequisites and known issues | MEDIUM | Tie each claim to exact build, system/firmware, area, media, device and evidence. Label emulator-to-emulator comparisons as comparative evidence, not hardware truth. |

These are expectations for a later playable product, not gates for the first proof. Current primary documentation shows the practical shape: Beetle Saturn supports several disc formats, BIOS variants, multi-disc playlists, cartridge options, multiple controller types, saves, states, rewind and netplay; Kronos documents Saturn/ST-V, BIOS, media, cartridge, controller and frontend support; Ymir documents broad standalone support and a debugger. Those are feature observations, not independent evaluations of correctness. [Beetle Saturn docs](https://docs.libretro.com/library/beetle_saturn/), [Kronos docs](https://docs.libretro.com/library/kronos/), [Ymir README](https://github.com/ymir-emu/Ymir/blob/main/README.md)

### Differentiators (Unvalidated Candidates)

| Feature | Value Proposition | Complexity | Notes |
|---------|-------------------|------------|-------|
| Portable deterministic C core with explicit lifecycle, input, bounded guest-time, output, reset/media and error contract | Gives another tool or host a predictable integration point without inheriting a full desktop frontend | HIGH | Candidate value from project direction, not proven demand. Ymir already separates a platform-agnostic core from its frontends in C++; Mednafen/Beetle already provides a widely consumed core. A different language/API is not enough by itself. [Ymir architecture](https://github.com/ymir-emu/Ymir/blob/main/CONTRIBUTING.md), [Beetle docs](https://docs.libretro.com/library/beetle_saturn/) |
| Rights-clean, machine-readable evidence profiles | Lets adopters see exactly what a claim covers, reproduce diagnostics, and distinguish missing or skipped evidence from passing behavior | HIGH | A useful differentiator only if the artifacts are understandable, reproducible, and cover semantic guest progress plus separate raw video/audio observations. A hash establishes repeatability, not accuracy. |
| Headless first-class consumer and installed-package example | Makes the core usable by CI, tools, and alternate hosts without UI or host-clock leakage | MEDIUM-HIGH | Ymir already has a headless debugger repository and documents its core as a vendorable library. VirtuaSaturn should demonstrate a genuinely independent installed consumer; a self-call from the source tree is not adoption evidence. [Ymir repositories](https://github.com/ymir-emu), [Ymir architecture](https://github.com/ymir-emu/Ymir/blob/main/CONTRIBUTING.md) |
| Diagnostic-first development workflow with negative controls | Helps emulator developers detect when the test harness itself is broken and isolates device regressions faster than a game boot screenshot | MEDIUM-HIGH | Use project-authored or rights-reviewed diagnostic programs, fixed guest-time boundaries, semantic assertions, and deliberate failure controls. This improves engineering evidence but does not establish retail compatibility. |
| Deliberate LibFuturo adapter, if a real Saturn consumer fits | Could reduce host-integration friction for downstream projects | MEDIUM | Explore an adapter after a concrete consumer and Saturn semantics exist. Treat current fit as unknown; do not call it unique value or require the dependency because an adapter compiles. |
| Simple, cross-platform first-play experience with accurate defaults | Reduces setup friction for players who want to use their own content | MEDIUM-HIGH | Worth pursuing after a qualified playable profile. Incumbents already provide media import, controller mapping, save management, rewind, enhancement or cloud features; do not lead with routine UI parity. |

### Anti-Features (Commonly Requested, Often Problematic)

| Anti-Feature | Why Requested | Why Problematic | Alternative |
|--------------|---------------|-----------------|-------------|
| Ship BIOS, retail images, cartridge dumps, saves, SDK files or unreviewed test binaries | Makes first launch look effortless | Rights and redistribution are unresolved; fixtures may also contain untrusted code or data | User-supplied firmware/content for local play; project-authored diagnostics with recorded provenance for public CI. |
| Claim broad compatibility from boot logos, screenshots, a percentage, or another emulator's output | Easy to communicate progress | It can hide timing, audio, controller, save, track, and late-game faults. Ymir's own published compatibility percentage is a project-maintained report over its tested set, not external hardware certification. | Name the finite profile and evidence per claim; report the tested denominator, known gaps, and evidence source. |
| Build full retail compatibility, every area, ST-V, V-Saturn/Hi-Saturn, all accessories, and all disc formats into the first milestone | Seems like the stated system goal | Interacting subsystems make this an unbounded first verification target and obscure which contracts actually work | A narrow first machine slice, then one playable profile, then compatibility and platform expansion as separate evidence-led milestones. |
| Add speed hacks, frameskip, upscaling, or GPU-only rendering before reference behavior | Makes a demo faster or sharper | Can conceal timing and rasterization errors, exclude host targets, and fork correctness behavior | Establish a correct software/output baseline first; make presentation/performance paths optional and compare results to the same named workload. |
| Commit to stable public ABI, mandatory LibFuturo, or a large frontend before a real consumer exists | Makes architecture look complete | Freezes unvalidated lifecycle, media, time, output and failure semantics; compatibility maintenance becomes permanent cost | Publish a source-level or narrowly versioned experimental boundary; require independent consumer evidence before freezing ABI or adopting a dependency. |
| Add save states, rewind, netplay, cloud sync, achievements, cheats and debugger UI to the first proof | These features appear in mature products | They depend on stable complete state, input timing, serialization, security, and host integration; they multiply scope before correctness | First validate deterministic stepping, one output path and persistence semantics; add each product feature after its required state model exists and demand is clear. |
| Treat state files, disc descriptors or firmware images as trusted local data | They are user-supplied | Parser bugs, path traversal/resource exhaustion and unsafe state restoration can affect the host | Define a threat boundary and bounded parsing/restore behavior; defer arbitrary save-state interchange until hardened. |

## Feature Dependencies

```text
Named machine/profile + bounded guest time
    └──> deterministic instance/lifecycle contract
          ├──> subsystem diagnostics + semantic progress evidence
          │      └──> independent installed consumer + headless profile runner
          ├──> coherent device scheduling and raw A/V output
          │      └──> host presentation and usable playable path
          ├──> external media provider
          │      └──> bounded track/sector parser + CD Block
          │             └──> firmware boot + one playable disc profile
          ├──> logical input sampling + SMPC protocols
          │      └──> standard pad -> named peripheral profiles
          └──> guest backup memory identity/state
                 └──> host durable save import/export and recovery

Playable baseline
    └──> accuracy/compatibility expansion
          ├──> additional machine/firmware/area profiles
          ├──> additional media and peripheral profiles
          └──> performance and optional enhancement paths
```

### Dependency Notes

- A disc reader is a host/media boundary, while timed sector delivery and device state belong in or at the deterministic machine contract. A format parser passing tests does not show CD Block behavior is accurate.
- Digital input must be sampled at a deterministic guest-time boundary before controller protocols are meaningful. A frontend mapping is not proof of an emulated peripheral.
- Raw machine output is a prerequisite for presentation, but host video/audio timing must not be allowed to choose guest progress.
- Durable save handling depends on a defined guest backup-memory model. Snapshots depend on a complete serializable machine state and versioning policy and should come later.
- Compatibility expansion depends on an evidence profile format and stable baseline results; otherwise each new game creates ambiguous regressions and hidden global hacks.
- An independent installed consumer depends on a usable host contract and packaging boundary. It is the first meaningful check that the API is not merely an internal design sketch.

## MVP Recommendation

### v1.0 Diagnostic Proof (completed; historical baseline)

The project completed the first integrated diagnostic and installed-consumer proof:

- Named machine slices and deterministic lifecycle/time contracts, with explicit limits and refused-operation outcomes.
- Project-authored diagnostics that reach semantic guest results without requiring BIOS or game content.
- Bounded headless runners that record guest-time progress and raw-output availability separately, with fresh state and failure controls.
- A separately built, relocated installed consumer using the public core boundary.
- Profile/evidence reports that distinguish the tested diagnostic behavior from unqualified BIOS boot and retail compatibility.

That validates architecture, deterministic calls, evidence plumbing, and consumer integration. It does **not** prove authentic Saturn boot, CD behavior, playable graphics/audio, hardware accuracy, or adopter demand. The current milestone therefore needs a guest-visible play path, not another diagnostic-only package proof.

### Recommended v1.1 milestone slice

- [ ] Build a project-authored silent 2D guest with pinned provenance and a firmware-free named load route; keep its binary local pending rights review.
- [ ] Execute the guest through the required real SH-2/memory/video subset, produce raw core frames, and accept input through the selected Saturn-facing device path.
- [ ] Use a minimal AppKit host on the one observed macOS arm64 platform; defer SDL and browser/WASM routes until an additional platform or distribution goal justifies their costs.
- [ ] Prove state, controller causality and raw pixels in a host-free run, then prove real AppKit drawing/responder transport and the same behavior from a relocated installed Release package.
- [ ] Keep audio, disc, retail/firmware boot, save persistence and hardware-timing qualification explicitly unavailable unless the chosen guest actually requires them and separate evidence is planned.

Retail-game claims should follow only when rights-cleared test titles or otherwise authorized local evidence are available. Public CI must not depend on protected firmware or commercial media.

### Future Consideration (Broader System Goal)

- [ ] Add SH-2/SCU bus and DMA timing, VDP1/VDP2 modes, SCSP/audio CPU, CD Block/SH-1 and SMPC interactions to broaden accuracy; require subsystem and cross-subsystem evidence.
- [ ] Expand explicit area/firmware, NTSC/PAL timing, media, controller, RAM/backup/game-ROM cartridge, and board profiles one at a time.
- [ ] Add compatibility tooling, debugger/trace surfaces, broader homebrew and rights-reviewed test corpora, and measured performance work.
- [ ] Consider save states, rewind, multi-disc UX, netplay, achievements, optional renderer enhancements, handheld/mobile targets and ST-V only when their state, security, consumer, rights and qualification costs are justified.

## Feature Prioritization Matrix

| Feature | User Value | Implementation Cost | Priority |
|---------|------------|---------------------|----------|
| Deterministic core contract + bounded execution | HIGH for integrators; indirect for players | HIGH | P1 proof |
| Authored diagnostic + semantic evidence + negative controls | HIGH for engineering confidence | MEDIUM-HIGH | P1 proof |
| Independent installed consumer | HIGH for API validation | MEDIUM | P1 proof |
| Original firmware-free playable guest with raw video and Saturn-facing pad path | HIGH as proof that the project runs an interactive guest | HIGH | P1 v1.1 |
| Accurate firmware/disc boot, complete timing, audio and save persistence | HIGH for a later consumer product | VERY HIGH | Future playable milestone |
| Disc parsing, track/sector delivery and ejection | HIGH for retail software | HIGH | Future profile milestone |
| Additional standard-pad devices and internal backup persistence | HIGH for wider playability | MEDIUM-HIGH | Future profile milestone |
| Extra media formats, peripherals, area/firmware profiles | MEDIUM-HIGH | HIGH | P2 |
| Compatibility suites, independent reference captures, debugger | HIGH | HIGH | P2 |
| Rewind, netplay, filters, upscaling, achievement integrations | MEDIUM | MEDIUM-HIGH | P3 |
| ST-V and all console variants/peripherals | LOW for baseline Saturn user; potentially HIGH for niche users | VERY HIGH | P3/separate profile |

## Competitor Feature Analysis

| Feature | Mednafen / Beetle Saturn | Kronos | Ymir / Emir | Yaba Sanshiro | VirtuaSaturn Approach |
|---------|---------------------------|--------|-------------|---------------|-------------------------|
| Core play path | Saturn emulation in Mednafen; Beetle adapts it to Libretro | Saturn and ST-V Libretro core | Standalone Saturn project plus Libretro port (Emir) | Consumer app across Android, iOS and Windows per its site | First prove the core and independent consumer; defer broad app parity |
| Firmware/media | BIOS per area; cue/toc/m3u/ccd/chd support varies by build/docs; multiple discs | BIOS required, several image/container formats, cartridge options | BIOS auto detection/area switching; CHD, BIN+CUE, CCD, MDS and ISO; optional low-level CD Block ROM | Official guide documents CHD/ISO/CUE and disc management | One exact, bounded media/firmware profile first; user-supplied assets only |
| Input/devices | Broad Saturn device set including pad, 3D pad, wheel, sticks, mouse and lightguns | Pad, 3D pad, wheel and mouse; multitap options | Local two-player customizable controllers; peripheral/cart support grows with releases | Player controls, analog mode and app-level controls | Digital pad first, with each peripheral named and qualified separately |
| Saves/state and convenience | Saves/states, rewind and netplay documented for Beetle | Saves/states, but no rewind/netplay in current core docs | Backup manager, save states, rewind, turbo, frame stepping; compatibility list and debugger | Backup manager/cloud sync and save state documented on product guide | Guest backup state first; snapshots/cloud/network deferred |
| Quality/evidence posture | Mednafen warns Saturn emulation is CPU-intensive and not authoritative hardware performance evidence; Libretro exposes deterministic savestate support | Core docs point to compatibility list and list limitations | Project reports a 94.4% tested-library compatibility figure for v0.4.0; its own contributing guide asks for version/settings/repro steps and separates core/frontend | App guide gives practical setup and troubleshooting | Publish scoped evidence and limitations; do not repeat project-reported percentages as truth |

Sources: [Mednafen Saturn documentation](https://mednafen.github.io/documentation/ss.html) (last updated 2024-03-19, valid as of 1.32.1); [Beetle Saturn documentation](https://docs.libretro.com/library/beetle_saturn/); [Kronos documentation](https://docs.libretro.com/library/kronos/); [RetroArch Saturn setup guide](https://retroarch.com/saturn.html); [Ymir README](https://github.com/ymir-emu/Ymir/blob/main/README.md); [Ymir contributing/architecture guide](https://github.com/ymir-emu/Ymir/blob/main/CONTRIBUTING.md); [Ymir releases](https://github.com/ymir-emu/Ymir/releases); [Yaba Sanshiro official guide](https://www.yabasanshiro.com/howto) and [download page](https://www.yabasanshiro.com/download).

## Adversarial Review

- The strongest critique is that **“clean core + evidence” is not yet distinct enough**. Ymir explicitly separates a platform-agnostic emulation core from frontend targets, has a headless debugger project, a compatibility list, project diagnostics, and broad player-facing features. Mednafen/Beetle is already available as an established reusable core. VirtuaSaturn needs a concrete advantage over those options, such as a materially easier C integration contract or higher-quality independently reproducible evidence, and must demonstrate that an outside consumer values it.
- Portability alone is also not unique: Ymir documents Windows, macOS, Linux and FreeBSD support. A C implementation could offer a different embedding tradeoff, but it creates its own maintenance and portability obligations. Do not assert a C advantage until measured with a real host.
- Existing projects document impressive compatibility and feature sets, but those statements come from their own maintainers and test methods. Compatibility counts may use community reports, emulator cross-checks, or configuration-specific outcomes. They do not substitute for a controlled machine-evidence protocol.
- A rights-clean headless diagnostic is a useful first engineering artifact but is not a user-facing emulator and cannot establish authentic boot or retail play. Keep the project’s full playable ambition visible in the roadmap; make the first proof deliberately smaller.
- Saturn gaming also has specialized features such as ST-V, optical-media variants, game-specific expansion cartridges, multi-disc handling and diverse input devices. Selecting only one early slice is necessary for sequence, but an eventual product that permanently omits these should call out the target audience and profile limits.

## Sources

- [Libretro, Beetle Saturn documentation](https://docs.libretro.com/library/beetle_saturn/) — project/core documentation for BIOS, media, multi-disc workflow, controllers, saves, timing and frontend capabilities. Current page accessed 2026-11-09; primary source for what this core exposes.
- [Libretro, Kronos documentation](https://docs.libretro.com/library/kronos/) — official core documentation for Saturn/ST-V scope, BIOS, image formats, options, controllers, saves and frontend capabilities. Current page accessed 2026-11-09; primary source for documented support.
- [RetroArch, Saturn setup guide](https://retroarch.com/saturn.html) — current comparison/setup guide for Beetle, Kronos, Emir/Ymir and Yabause, including firmware and media prerequisites. Primary project distribution source; comparative claims are maintainers' characterizations, not independent benchmarks.
- [Mednafen, Saturn documentation](https://mednafen.github.io/documentation/ss.html) — last updated 2024-03-19, valid as of 1.32.1. Explicitly says the Saturn module remains in development, is resource-intensive, supports save states, requires regional BIOS, and is not a hardware performance authority. Primary emulator documentation, dated and therefore not evidence of later changes.
- [Ymir, README](https://github.com/ymir-emu/Ymir/blob/main/README.md) — current project feature, platform, firmware, disc and usage documentation. Accessed 2026-11-09; primary source, self-description.
- [Ymir, contributing and architecture guide](https://github.com/ymir-emu/Ymir/blob/main/CONTRIBUTING.md) — current documented core/frontend split, build and bug-report expectations. Accessed 2026-11-09; primary source for project architecture, not an external API review.
- [Ymir, releases](https://github.com/ymir-emu/Ymir/releases) — v0.4.0 release page reports 94.4% compatibility across the project's tested library and cites its own test/compatibility work. Accessed 2026-11-09; treat the percentage as project-reported and method-bounded.
- [Yaba Sanshiro, official usage guide](https://www.yabasanshiro.com/howto) and [download page](https://www.yabasanshiro.com/download) — primary current app documentation for platforms, disc import, backup manager and cloud/save conveniences. RetroArch's current guide characterizes its Libretro core as outdated/unmaintained, so app-site feature claims should not be read as evidence of core maintenance.
- [Apple, AppKit NSView](https://developer.apple.com/documentation/appkit/nsview), [NSEvent](https://developer.apple.com/documentation/appkit/nsevent), [NSView bitmap capture](https://developer.apple.com/documentation/appkit/nsview/cachedisplay%28in%3Ato%3A?language=objc), [NSApplication event dispatch](https://developer.apple.com/documentation/appkit/nsapplication/sendevent%28_%3A%29?language=objc), and [NSWindow visibility](https://developer.apple.com/documentation/appkit/nswindow/isvisible?language=objc) — official host drawing, event routing, automated view capture, and window status APIs; accessed 2026-11-10.
- [CMake MACOSX_BUNDLE](https://cmake.org/cmake/help/latest/prop_tgt/MACOSX_BUNDLE.html) — official property for building a macOS application bundle; accessed 2026-11-10.
- [SDL3 CMake guide](https://wiki.libsdl.org/SDL3/README-cmake), [SDL project and license](https://github.com/libsdl-org/SDL), [SDL_CreateWindow](https://wiki.libsdl.org/SDL3/SDL_CreateWindow), and [SDL_RenderTexture](https://wiki.libsdl.org/SDL3/SDL_RenderTexture) — official build integration, stated zlib license, window/render APIs; accessed 2026-11-10.
- [Emscripten runtime environment](https://emscripten.org/docs/porting/emscripten-runtime-environment.html) and [WebAssembly compilation](https://emscripten.org/docs/compiling/WebAssembly.html) — official browser event-loop and asynchronous Wasm loading guidance; accessed 2026-11-10.
- [Python http.server](https://docs.python.org/3/library/http.server.html) — official documentation warns the built-in server offers only basic security checks and is not recommended for production; accessed 2026-11-10.

---
*Feature research for: VirtuaSaturn*
*Researched: 2026-11-10*
