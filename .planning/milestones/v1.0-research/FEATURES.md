# Feature Landscape

**Domain:** Sega Saturn emulator with both a player-facing path and a reusable deterministic core  
**Researched:** 2026-11-09  
**Confidence:** MEDIUM

## Feature Landscape

Saturn emulation already has established choices across accuracy-oriented cores, GPU-enhanced emulators, and consumer apps. A playable VirtuaSaturn eventually needs familiar boot, media, input, A/V, and save behavior. A small first engineering proof can validate the core and consumer boundary without pretending to be a usable game emulator. No adopter interviews or implementation evidence exist yet, so differentiation below is a hypothesis.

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

### First Validation Proof (Not a Playable Release)

Build the smallest integrated, rights-clean proof that can test the intended differentiator:

- [ ] One named machine slice and deterministic lifecycle/time contract, with explicit limits and refused-operation outcomes.
- [ ] A project-authored or rights-reviewed diagnostic that reaches a semantic success condition through the core; do not require or distribute BIOS/game content for this proof.
- [ ] A headless runner that records guest-time progress and raw outputs separately, uses fresh state, enforces bounded execution, and has negative controls for timeout, malformed/missing output and guest failure.
- [ ] A small, separately built and installed consumer that uses the public core boundary instead of linking tests directly to internals.
- [ ] A truthful profile/evidence report that says precisely which machine behavior was tested and explicitly says that authentic BIOS boot and retail compatibility are unqualified.

This validates architecture, deterministic calls, evidence plumbing, and consumer integration. It does **not** prove authentic Saturn boot, CD behavior, playable graphics/audio, hardware accuracy, or adopter demand. If there is no real downstream consumer, frame the installed host as a compatibility probe, not proof of market adoption.

### Add After the Proof: Minimum Playable Path

- [ ] Support one explicit retail Saturn profile with a user-supplied, permitted BIOS and a separately declared area/video-timing combination.
- [ ] Read one carefully specified disc-image profile, including the track metadata required for its chosen diagnostic/homebrew content; refuse malformed/unsupported layouts with bounded behavior.
- [ ] Boot a rights-cleared, reproducible homebrew/demo and produce one raw video/audio path with a standard digital pad.
- [ ] Persist internal backup memory through a host-owned save adapter; state exact reset, ejection/replacement, save failure and recovery behavior.
- [ ] Run the path in both the headless runner and installed consumer, with evidence bound to build/profile/media/peripheral identity.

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
| Single user-firmware boot/playable homebrew profile | HIGH | HIGH | P1 playable milestone |
| Correct core timing and raw A/V delivery | HIGH | VERY HIGH | P1 playable milestone |
| Disc parsing, track/sector delivery and ejection | HIGH | HIGH | P1 playable milestone |
| Standard pad and internal backup persistence | HIGH | MEDIUM-HIGH | P1 playable milestone |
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

---
*Feature research for: VirtuaSaturn*
*Researched: 2026-11-09*
