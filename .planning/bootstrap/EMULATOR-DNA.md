# Saturn research and emulator engineering DNA

Prepared 2026-11-09 as dated kickoff research for VirtuaSaturn. Sega manuals
and technical bulletins are primary-source documents hosted by archival
mirrors, not Sega-hosted current specifications. Recheck exact sections and
mutable implementation/test facts before turning them into requirements. This
document is not a complete hardware specification, compatibility result, or
selected architecture.

## Evidence labels and limits

Keep owner direction, Sega document fact, community reference, code
observation, historical project report, measurement, inference, recommendation
and unknown distinct. A source's existence is not evidence it was executed.
A test suite's license does not automatically clear its generated binaries or
embedded content. A digest proves identity, not permission. Repeating a frame
hash proves repeatability, not Saturn accuracy. An emulator comparison helps
debugging but is not an independent hardware oracle.

## Owner language preference — 2026-11-09

The owner prefers portable C for emulator/core projects because of the goal
of broad architecture portability. Treat C as the starting default, choose its
edition and toolchain from concrete host/maintenance evidence, and consider
Rust or C++ only if a specific requirement cannot reasonably be met in C.
This is owner preference, not a measured claim that C is always more portable,
and it does not authorize automatic language rewrites in other repositories.

## Saturn hardware and scope map

| Area | Source-backed starting point | Planning question or footgun |
|---|---|---|
| Main system | Sega's Overview Manual lists two SH-2 CPUs, SCU, VDP1, VDP2, SCSP with an MC68EC000 sound CPU, SMPC, and a CD subsystem with an SH-1; it lists 2 MB main RAM and distinct video/sound memory. | Model device interactions, memory visibility, bus ownership, DMA and interrupt timing. Do not equate nominal CPU speed or two CPU instruction loops with a correct scheduler. |
| Video clocks | Sega documentation describes 320- and 352-dot modes and timing variation across NTSC/PAL. PAL conversion guidance says VBlank-paced games left unchanged run slower. | Separate TV timing from area-code/region behavior. State raw raster, field/interlace, resolution, pixel format and host presentation explicitly. Avoid fixed 320x240 assumptions. |
| Region and boot | Sega's area symbols include J, T, U and E; a later bulletin abolishes older symbols and documents disc area-code/hardware-symbol checks. Boot ROMs and debug development targets are not interchangeable. | Identify the exact retail firmware, machine and disc region route. Do not imply one BIOS file qualifies all regions or licensed models. Keep firmware user-supplied or otherwise rights-cleared. |
| SCU and timing | SCU includes DMA, interrupt control and DSP. Dual SH-2s, VDPs, sound, SMPC and CD hardware interact through the machine buses. | Compare event/cycle models against the target behavior and tests. Record unresolved timing as an explicit model assumption, not a hardware fact. |
| CD and content | The CD system has a separate SH-1/CD Block. Sega media documentation describes CD-ROM, CD-ROM XA and CD-DA layouts; real image inputs may use track metadata and multiple files. | Decide whether host passes a parsed disc/sector source or the core owns a media helper. Specify track/index, sector, audio, error, eject/swap and content-identity semantics. Treat parsers and sector requests as untrusted/bounded. |
| Sound | Saturn has an SCSP with a separate sound CPU and sound memory. Audio can be register/event, generated-sample and host-playback evidence. | Keep guest audio events and raw samples separate from host resampling/presentation. A non-silent buffer or digest alone is weak evidence. |
| Input | SMPC supports distinct peripheral protocols including digital and analog controls, multi-device adapters, mouse/keyboard and specialty controllers. Sega documents Virtua Gun interaction with external latch/HV-counter behavior. | Logical button state may not represent analog axes, multitap identities, peripherals or gun timing. Make supported device profiles and sampling points explicit. |
| Cartridges | Sega documents 1 MB/4 MB work-RAM expansion cartridges and other A-Bus cartridge classes. Backup memory, RAM expansion and ROM cartridges have different IDs and behavior; MPEG/VCD is another optional subsystem. | Do not use one generic cartridge/save toggle. Keep add-on hardware as named profiles. ST-V is a separate arcade platform, not implicit Saturn support. |
| Persistence and snapshots | Backup memory and machine snapshots have different lifecycle, identity and portability. | Define durable host-owned backup data separately from opaque machine snapshots; test refused import/restore state preservation. |

### Sega source references checked 2026-11-09

- [Sega Saturn Developer's Manual, introduction and component overview](https://docs.exodusemulator.com/Archives/SSDDV1R1E/a/hajimeni.htm) — Sega developer documentation preserved by an archive.
- [Sega Saturn Overview Manual, configuration](https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p02_10.htm) — components and memory table, archival mirror.
- [Sega SMPC User's Manual](https://antime.kapsi.fi/sega/files/ST-169-R1-072694.pdf) — clocks and system management, archival mirror.
- [Sega SMPC peripheral documentation](https://www.infochunk.com/saturn/segahtml_en/hard/smpc/hon/p03_30.htm) — peripheral IDs and data formats.
- [Sega Bulletin STN-31](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn31.htm) — area symbols and disc/hardware correspondence.
- [Sega disc format manual](https://www.infochunk.com/saturn/segahtml_en/prgg/sofg/disc/hon/p04_10.htm) and [CD-ROM/XA/CD-DA specification mirror](https://antime.kapsi.fi/sega/files/ST-040-R4-051795.pdf) — track/media concepts.
- [Sega Bulletin STN-41](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn41.htm) — Virtua Gun, direct mode and video-latch behavior.
- [Sega Bulletin STN-47](https://www.infochunk.com/saturn/segahtml_en/info/hon/stn47.htm) — A-Bus expansion cartridge.
- [Sega accessory catalog](https://www.sega.jp/history/hard/segasaturn/devices.html) and [Sega system history](https://www.sega.jp/history/hard/segasaturn/) — accessory families and licensed console names.
- [Sega PAL conversion FAQ](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/devl/p10_10.htm) — PAL/VBlank conversion guidance.
- [Sega developer-documentation rights notice](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/index.htm) — archived Sega documentation states reproduction restrictions and grants no implied IP license.

These documents can disagree by revision or contain development-only details.
Record the manual/bulletin revision and section behind each machine claim.
An archive host is not a Sega license grant.

## Existing implementations and test leads

- [Mednafen](https://mednafen.github.io/) and [Beetle Saturn documentation](https://docs.libretro.com/library/beetle_saturn/) establish existing user-facing options. Beetle is a Libretro port of Mednafen Saturn, GPLv2, and documents cue/toc/m3u/ccd/chd media, firmware requirements, save files, and 59.83 Hz NTSC / 49.92 Hz PAL output. This is implementation/documentation evidence, not a hardware oracle. Recheck current versions and licensing before relying on it.
- [Ymir](https://github.com/ymir-emu/Ymir) is a current Saturn emulator project whose release notes report use of community SH-2, CD Block, SMPC and VDP2 test ROMs. This is a maintainer report that such test leads exist, not fixture redistribution permission or independent verification.
- [240p Test Suite](https://github.com/ArtemioUrbina/240pTestSuite) describes Saturn display-mode and input tests, including interlaced/progressive and PAL modes. Its repository identifies GPLv2 and its stated purpose is display/upscaler evaluation. It is not a full hardware conformance suite. Audit source, built ROM and embedded assets before any use or redistribution.
- Sega's CartDev installation material describes CONFTEST as a host/link installation check for proprietary development hardware. It is not a general Saturn emulation conformance suite; do not import its binary as a fixture.
- Copyrighted Saturn Boot ROM/CD Block ROM, commercial game images, saves and proprietary SDK assets are rights-bearing. Prefer authored diagnostics or fixtures whose source, build process, output, license, notices, expected result and use permissions have each been reviewed.

No fixture, BIOS, commercial image, emulator build, test, or hardware session was run or used for this research.

## LibFuturo fit from the beginning

The current LibFuturo checkout reviewed on 2026-11-09 describes an experimental C source API, not a stable binary ABI or security boundary. It has opaque instances and profiles, logical input, bounded advancement, caller-owned raw video/audio buffers, persistent-media copy/import and optional opaque snapshots. Hosts serialize calls and own files, device mapping, presentation and durable-save policy. Rejected preflight operations must preserve specified guest/output state.

There is no Saturn profile. The current media contract accepts a bounded contiguous content span and exposes no general disc-track streaming, eject or swap interface. Current time units include generic synthetic steps/frames and a NES-specific half-master-clock unit; do not mislabel Saturn timing as NES ticks. Profile output supports grayscale, RGB24 and raw INDEX8 color numbers, which may be limiting for Saturn output modes. These are design-fit questions, not proof that LibFuturo must change.

The Saturn GSD workflow should map requirements against the current contract early: source clock and bounded work; dual-CPU/device scheduling; input sampling and analog/device topology; display dimensions/palette/interlace; audio cadence and raw format; disc media/track requests, errors and swapping; backup-media identity; snapshot/refusal semantics; and installed package/consumer support. Prototype the truthful boundary with a real Saturn core and independent installed consumer before adoption or proposing shared changes. A successful compile, another system's adapter, a source-tree test, or an in-progress browser path proves no Saturn qualification.

The dated review inspected the current LibFuturo contract and public header in its development checkout. The checkout had no configured remote and contained unrelated dirty planning/coordination files; the inspected header and adapter sources were unchanged. This summary is included here so GSD can start from the known contract constraints. Recheck current project-owned contract and source before implementation.

## Transferable emulator-project lessons

These are process and interface lessons from recent sibling emulator projects. They do not transfer hardware behavior, code policy, tests, licenses, benchmarks, stop conditions, or release readiness.

- Keep one canonical deterministic machine. The host owns wall-clock pacing, filesystem, physical input mapping, UI, A/V devices and durable writes.
- Decide per-instance ownership, content/profile identity, logical input sampling, guest-time limits, raw output, reset/unload/eject/replace, failure and refusal postconditions before freezing a public interface.
- Treat clean core API design and LibFuturo fit as an early exploration, not a late adapter task. Preserve alternatives when real Saturn media/peripheral behavior does not map cleanly.
- Automate evidence from source-built or rights-reviewed diagnostics through fresh-state headless runs and an independent installed consumer. Semantic guest progress complements machine-time and separate raw video/audio artifacts.
- Add named negative controls; a passing path without a deliberate failure case can hide a broken harness. Hashes establish repeatability, not accuracy.
- Bind support claims to exact build, machine, area/firmware, boot, disc, device and run identity. Keep skipped, missing, timed-out, guest-failed and harness-failed results distinct.
- Inspect installed/relocated package behavior, not only source-tree calls. An adapter build is not host qualification or hardware accuracy.
- Keep dependencies small and justified. Measure real emulator workloads and CI critical-path time before caches, concurrency or broad matrices.
- At every CI run and milestone close, review evidence and measured CI efficiency, keep main green, triage PRs, update rolling roadmap and lessons, and target a release from the exact tested artifact when rights and authority permit.
- Recheck mutable sibling and LibFuturo state. Do not copy another emulator's CPU facts, profile, API, fixture rights, license, benchmark cap, active blocker, or unusually strict workflow rules.

The source-backed reviews of Superfriendo, DuoSpool, iamverysmartvision,
Lynxplosion, Gamebloke and Tendies64 are dated setup examples; current project
records supersede any old status. Schwaystation and DuoSpool's detailed
project-specific constraints are not VirtuaSaturn policy unless independently
selected through VirtuaSaturn's GSD decisions.
