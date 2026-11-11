> **Current milestone: v1.2 Guest-driven VDP1 graphics and play.**
> Use the [approved v1.2 synthesis](v1.2-scope/SUMMARY.md) and
> [active requirements](../milestones/v1.2-REQUIREMENTS.md) for current decisions.
> The v1.1 research below is retained historical context; its deferred VDP1
> scope and preliminary recommendations do not override the approved v1.2 scope.

# Technology Stack

**Project:** VirtuaSaturn — v1.1 rights-cleared playable route
**Researched:** 2026-11-10
**Overall confidence:** MEDIUM. Upstream repository facts and dated releases were checked against their primary sources; the exact direct-load machine contract, artifact ownership, and later retail-boot rights remain open.

## Recommendation

For the first interactive proof, author a very small SH-2 program and run it through a named **direct-load emulator profile**. Build the program from original assembly with GNU Binutils 2.47 (`as`, `ld`, `objcopy`); do not extend the current diagnostic encoder into a general assembler. The emulator loader should place a bounded raw image in WorkRAM-H, set an explicit CPU entry state, and start the guest without a Sega BIOS, CD image, `IP.BIN`, SDK, game, or firmware file. The program should initialize a single VDP2 display path and poll one digital controller through a minimal, source-grounded SMPC model. Keep the slave CPU idle, audio and CD disabled, and publish raw video separately from host presentation.

This is a defensible local and emulator-only route because all program and game content can be authored here and the normal firmware/CD boot chain is bypassed. It is **not** a normal Saturn boot, a retail-disc claim, or evidence that the program boots on a physical console. The direct loader's state must be named and recorded as a project profile, not presented as the Saturn IPL state.

Keep the existing portable C17 core and CMake/CTest build. Add SDL3 only to the native presentation/input adapter: its C API, platform coverage, and zlib license make one host dependency a reasonable cost for a usable window and keyboard/controller input. Do not make SDL part of the deterministic core. The official release page showed SDL 3.4.18 as latest stable on 2026-11-10.

## Recommended Stack

### Core and Guest Program

| Technology | Version | Purpose | Why |
|---|---|---|---|
| C17 + existing CMake/CTest | Existing project baseline | Deterministic emulator core, loader boundary, profile and output contract | Already qualified in the local native package; keep host files, clocks, keyboard mapping, and presentation outside this core. |
| GNU Binutils cross tools | **2.47**, target `sh-elf` | Assemble, link, disassemble, and convert original SH-2 source to raw image | SH support, linker-script memory layout, and raw-image output are available without a C runtime or game framework. Upstream announced 2.47 on 2026-07-26. Build/pin as development tools; do not copy a prebuilt compiler bundle from a game engine. |
| Original SH-2 assembly + linker script | Project-owned, revision-pinned | Minimal interactive guest program and fixed RAM layout | Makes the instruction and MMIO surface small and reviewable. Link to a fixed WorkRAM-H address, emit a raw image, and keep a symbolized ELF only as a build artifact for disassembly/debugging. |
| SDL3 | **3.4.18** for the first native host adapter | Window, raw-frame upload, keyboard/gamepad input | C API, macOS and broad desktop support, zlib license. Place it behind a host adapter so it cannot change guest time or machine behavior. |
| Python standard library | Existing project convention | Fixture manifest checks, output validation, deterministic input scheduling | The existing harness has no Python package dependencies; retain that property. |

The current fixture encoders are intentionally narrower than a program assembler: the shared encoder accepts `.word`, `.long`, and `.org`; the direct fixture encoder handles a small instruction set and rejects duplicate instruction words. Neither can express the control loop, branch labels, device initialization, and symbol relocations needed for an interactive guest. A custom encoder extension would create and maintain a second assembler. Prefer Binutils, use a pinned linker script, then inspect disassembly and compare the instruction set against the SH-2 manual. `objcopy -O binary` emits the linked sections as a raw image; the loader still owns the entry address and CPU state. [Binutils 2.47 release](https://sourceware.org/pipermail/binutils/2026-July/150449.html), [SH assembler support](https://sourceware.org/binutils/docs/as/SH-Dependent.html), [linker scripts](https://sourceware.org/binutils/docs/ld/Scripts.html), [raw binary output](https://sourceware.org/binutils/docs/binutils/objcopy.html).

### Direct-Load Profile Contract

Use one narrowly named profile such as `original-sh2-direct-load-ntsc-v1` with these explicit properties:

- **Content:** original source and original game behavior; no third-party image, sound, library, boot image, or sample binary.
- **Load route:** raw image is read by the host, size/range checked, copied to a fixed WorkRAM-H region, and entered by the emulator. A candidate layout is code at `0x06020000` and a stack below `0x060FF000`; confirm both against the final map/linker script and reserved ranges before freezing the profile.
- **Initial CPU state:** set PC to the manifest entry; R15 to the linker-declared aligned stack; initialize the remaining master GPRs and special registers to recorded constants; set SR/interrupt mask and pending-interrupt state explicitly. Start WorkRAM, VDP2 VRAM/CRAM, and the modeled controller in the declared deterministic reset state. Hold the slave in a named idle/reset state. These are loader-defined values, not a claim of BIOS or physical power-on equivalence.
- **Guest initialization:** the program initializes the video registers and controller protocol it uses. It cannot assume firmware startup, a Sega library, a retail system area, or a BIOS-established C runtime.
- **Minimum system slice:** one master SH-2; a single VDP2 layer/mode with raw frame capture; one digital pad over a minimal SMPC protocol; no slave execution, VDP1, SCSP/audio, CD block, disc filesystem, backup RAM, or persistent save.
- **Time and host input:** choose one explicit video cadence (recommend NTSC timing for the first measured profile, independent of any area-code/firmware setting). The host latches input at a documented guest-frame boundary; it does not advance the guest by wall-clock time.
- **Evidence:** record source revision/hash, tool versions and build recipe, linker map, image length/hash, load range/entry, every initial-state value, input schedule, frame geometry/cadence, independent guest-progress expectation, raw video identity, and rights disposition. The digest establishes identity, not rights or hardware accuracy.

Sega's boot bulletin describes a different path: boot-ROM processing checks system ID, security code, and area code, loads the IP/AIP, then executes the application. The direct loader bypasses those stages and therefore cannot establish their behavior. The bulletin also reserves WorkRAM areas for the standard boot/system flow; treat the candidate addresses above as a development-profile layout to validate, not as an IPL recipe. [Sega Saturn Technical Bulletin #9](https://www.jo-engine.org/upload/files/SEGA/ST-TECH-1-41.pdf).

## Candidate Route Comparison

| Candidate | Advantages | Cost and rights blockers | Decision |
|---|---|---|---|
| Exact Jo Engine FPS sample | C source, an already interactive example, source-pinned sample/build files, and a clear engine-level MIT license. | Jo Engine v2026.2's FPS sample enables dual-CPU/3D/level/audio modules, reads level data and sounds from CD, polls a controller, and plays CD-DA. Its credits name a **GoldenEye 64 remix** for music and third-party sound recordings. The sample's `ip.S` reads a shared `IP.BIN` template for security/area fields; template provenance/permission is not established by the engine's root MIT file. The sample therefore adds dual SH-2, VDP1/VDP2, SMPC, SCSP/DSP, CD, audio, ISO, and boot-header work. | **Reject for v1.1.** It is a valuable later stress sample only after exact content and boot inputs are cleared and the broader machine surface is wanted. |
| Original small game with Jo Engine or Yaul | Original game rules/assets remove the FPS sample's content issue. Both provide Saturn-oriented C APIs and examples; Jo's official docs say its engine accesses Saturn hardware directly without a Sega library, while Yaul is an open development kit with MIT root metadata. | Normal examples build CD images and the documented run flow uses Saturn firmware/BIOS. Jo's tool bundle contains platform-specific compiler binaries; its macOS instructions build GCC and install GMP, MPFR, MPC, and `cdrtools`. Yaul's README calls for the SH toolchain, library/tool builds, and an examples submodule; it says macOS packages are unavailable and its Mednafen example checks for BIOS. An original title still needs `IP.BIN`/boot and CD decisions for that route. | **Keep as the fallback for a later authorized CD/BIOS route.** It is not the smallest firmware-free route. |
| Original SH-2 program + Binutils + direct load | All guest source/content can be project-authored; no Sega boot/IP file, game, firmware, or SDK enters the image. Smallest device surface and easiest independent source-to-image provenance. Exercises actual SH-2 instructions, VDP2, and a controller protocol if those are modeled explicitly. | Requires us to implement a deliberate emulator-only loader profile and the smallest real VDP2/SMPC behavior. Not a normal retail or physical-console boot, and its test route does not qualify CD or firmware. | **Recommend.** Best fit for the current rights boundary and v1.1's smallest playable proof. |

## Rights, Provenance, and Acceptance Inventory

| Material | Disposition for this route | Required record or reason |
|---|---|---|
| New original guest source and generated raw image | **Accept for local use when the author/rightsholder authorizes it.** | Track contributor authority, source revision, recipe/toolchain, and image composition. The project already documents local authority for its original diagnostic fixtures, while leaving project license and public redistribution undecided. Provenance alone is not permission. |
| Existing diagnostic fixture source/encoders | **Accept as local test inputs only.** | Existing manifests document original source, recipe, rights status, and no external assets. They are too limited to build the interactive program. |
| Jo Engine engine code | **Conditional alternative.** | Root `LICENSE` is MIT; if used, retain notice and audit all exact files/components and output inputs. This permission does not resolve sample content, included binaries, or `IP.BIN`. |
| Jo FPS music | **Reject.** | The pinned sample credits “Goldeneye 64 - Facility Remix”; this route does not need or accept that music. |
| Jo FPS sound effects | **Not accepted without per-item review.** | `CREDITS.txt` names third-party Pixabay/free recordings and source IDs; preserve original licenses/receipts and check exact asset terms before use or redistribution. |
| Jo FPS procedural level, models, and textures | **Not accepted as v1.1 content.** | Upstream describes them as made for the demo and procedural, but they are unnecessary here; retain source/tool provenance and confirm rights if ever reused. |
| Jo `Compiler/COMMON/IP.BIN` / boot header | **Reject absent explicit provenance and permission.** | Pinned `ip.S` says its template supplies security and area-code bytes. The Sega bulletin describes separate system ID, security, and area-code content in IP.BIN. Do not infer that the engine's MIT license clears this template. |
| Yaul, examples, package/build scripts, compiler and runtime objects | **Do not include in this route.** | Root Yaul license is MIT, but each source/submodule/example/tool/runtime and any linked output must be tracked. The development toolchain is materially larger than the assembly-only route. |
| Firmware/BIOS, Sega SDK objects, retail disc/track, protected test binaries | **Reject unless a documented permission is later supplied.** | These remain explicit project stops. The direct-load route avoids them; it does not grant rights to use or redistribute them. |
| Project license, public repository/artifact, or release | **Undecided; no choice made here.** | Local use authorization does not grant public redistribution or publication. Keep generated binaries in the ignored build tree and do not publish them until the owner separately decides project license/publication and all artifact rights are clear. |

## Dependency and Toolchain Policy

1. Keep `virtua_saturn` as a portable C17 static core with its current CMake/CTest flow. The emulated machine must not call SDL or read host files.
2. Build guest code with a source-pinned GNU Binutils 2.47 `sh-elf` toolchain: assemble SH-2 source, link with an explicit fixed-memory script and no startup/libc/runtime objects, then emit a raw binary. Verify the actual configured SH backend, endianness, linker map, image range, and decoded instructions. The target image should contain only project-authored input code/data.
3. Keep the guest toolchain as a build dependency. Do not ship it with the emulator unless separately licensed and maintained; do not copy the older prebuilt Jo compiler binaries.
4. Use SDL3 3.4.18 only in the optional host executable for window, raw-frame presentation, and key/controller events. Its zlib license and supported macOS/Windows/Linux targets fit the adapter role; it has no authority over emulated time, device state, or file I/O.
5. Continue using Python's standard library for metadata and bounded runner orchestration. Do not introduce game asset generators or audio/rendering packages for the first program.

## Alternatives Considered

| Category | Recommended | Alternative | Why not |
|---|---|---|---|
| Guest language | Original SH-2 assembly | C with Jo Engine or Yaul | A C game is easier to author, but needs a C cross-compiler, startup/runtime and hardware initialization. For one tiny program, assembly avoids library/runtime provenance and reduces the machine surface. |
| Guest assembler | GNU Binutils 2.47 | Extend existing Python fixture encoder | The fixture encoder has no labels, branches, relocations, or broad memory operations; extending it is a second assembler to maintain and independently validate. |
| Guest program route | Direct-load raw image | CD/IP.BIN firmware boot | Standard boot uses system ID, security/area checks, IP/AIP and CD behavior. Those materials/rights and hardware are unavailable for this milestone. |
| Host presentation | SDL3 behind a host adapter | SDL in the core or bespoke platform API | SDL's one dependency pays for native window/input on supported hosts; core purity and deterministic tests remain intact. A bespoke implementation adds platform work without helping Saturn correctness. |
| Candidate content | New single-screen input-driven game, no borrowed assets | Jo FPS sample | FPS scope and audio/content/boot issues exceed the smallest rights-cleared proof. |

## Build and Validation Shape

The current core checks remain `./scripts/check.sh` and `./scripts/check.sh --sanitize`. For the guest image, the future canonical build should run pinned `sh-elf-as`, `sh-elf-ld` with a project linker script, and `sh-elf-objcopy -O binary`; then validate source and binary hashes, entry/load/stack ranges, instruction whitelist, and image size. Run a decoded listing and linker-map check before loading. The emulator run must use the real direct-load path, named guest-time/input boundaries, independent expected guest progress, raw frame geometry/content checks, and failure controls for malformed/oversize image, invalid entry, timeout, crash, missing output, and incorrect expected result.

Retain SDL only when a real interactive host run is wired; the headless route should remain available without it. A host timing loop may choose when to present but must not set guest tick count. Do not treat a successful guest run, a raw frame hash, or a second emulator's output as hardware truth.

## Research Flags and Remaining Unknowns

- Phase-specific research must select one exact VDP2 output mode and one minimal SMPC digital-pad protocol, using Sega-authored manuals and a bounded register set. Current qualification has no VDP rendering or SMPC protocol.
- The proposed WorkRAM-H layout is a candidate; verify it against the final memory map, startup image, stack growth, and instruction/linker output before it becomes profile contract.
- Build Binutils 2.47 for the actual host/target in a later authorized implementation phase and prove the SH backend emits the intended SH-2 subset. This research did not download or build a toolchain.
- Manual-derived peripheral behavior and the current emulator's device values are not hardware-qualified; physical-console testing remains stopped.
- A normal CD-boot fallback remains blocked until boot/security/area assets, BIOS, media, and output redistribution rights have exact documented permission. A matching digest or public engine license cannot close that gap.

## Sources

- [Jo Engine v2026.2 release](https://github.com/johannes-fetz/joengine/releases/tag/v2026.2), pinned commit [`5e99944238030821a48e17a40abefd77e81953c2`](https://github.com/johannes-fetz/joengine/tree/5e99944238030821a48e17a40abefd77e81953c2); [root MIT license](https://github.com/johannes-fetz/joengine/blob/5e99944238030821a48e17a40abefd77e81953c2/LICENSE), [FPS sample credits](https://github.com/johannes-fetz/joengine/blob/5e99944238030821a48e17a40abefd77e81953c2/Samples/demo%20-%20first%20person%20shooter/CREDITS.txt), [FPS sample build settings](https://github.com/johannes-fetz/joengine/blob/5e99944238030821a48e17a40abefd77e81953c2/Samples/demo%20-%20first%20person%20shooter/makefile), [FPS game source](https://github.com/johannes-fetz/joengine/blob/5e99944238030821a48e17a40abefd77e81953c2/Samples/demo%20-%20first%20person%20shooter/main.c), [IP template assembly](https://github.com/johannes-fetz/joengine/blob/5e99944238030821a48e17a40abefd77e81953c2/Compiler/COMMON/ip.S).
- [Jo Engine official documentation](https://jo-engine.org/doxygen/) and [tutorial build workflow](https://jo-engine.org/tutorial/).
- [Yaul develop source](https://github.com/yaul-org/libyaul/tree/6012f79f237773378c8014e70d8998ad95a38d98), pinned observation `6012f79f237773378c8014e70d8998ad95a38d98`; [README](https://github.com/yaul-org/libyaul/blob/6012f79f237773378c8014e70d8998ad95a38d98/README.md), [MIT license](https://github.com/yaul-org/libyaul/blob/6012f79f237773378c8014e70d8998ad95a38d98/LICENSE).
- Sega [Saturn Technical Bulletin #9 / IP creation and boot process](https://www.jo-engine.org/upload/files/SEGA/ST-TECH-1-41.pdf).
- GNU [Binutils 2.47 release announcement](https://sourceware.org/pipermail/binutils/2026-July/150449.html), [SH assembler](https://sourceware.org/binutils/docs/as/SH-Dependent.html), [linker scripts](https://sourceware.org/binutils/docs/ld/Scripts.html), [objcopy](https://sourceware.org/binutils/docs/binutils/objcopy.html).
- SDL [3.4.18 release](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.18), [platform support](https://wiki.libsdl.org/SDL3/README-platforms), [license FAQ](https://wiki.libsdl.org/SDL3/FAQLicensing).
- Project evidence: [qualification report](../../docs/qualification.md), [direct diagnostic fixture](../../tests/fixtures/sh2-diagnostic/README.md), [shared fixture encoder](../../tests/fixtures/shared-interaction/encode.py), and [project constraints](../PROJECT.md).
