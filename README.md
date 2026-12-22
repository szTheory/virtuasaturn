# VirtuaSaturn

VirtuaSaturn is a Sega Saturn emulator project with a portable C17 core and a
native macOS AppKit host. Its direct-load profile runs an original silent
collection game: SH-2 guest code owns movement, collection, win and restart,
configures VDP2 bitmap video, and reads a standard pad through SMPC INTBACK.
The host presents copied 320×224 RGB555 frames and supplies logical input.

Profile 6, `direct-load-sh2-provisional`, is a provisional profile built on
profile 4 (graphics, no audio) for the all-instructions CPU work; its modeled
synthetic interrupts are available, its hardware timing is unavailable and its
hardware is unqualified. See the
[API contract](docs/api-contract.md#profile-6-provisional).

Separate direct/shared diagnostic profiles retain bounded SH-2 execution,
dual-context/SCU interaction and a host-native authored-sector channel. The
machine uses synthetic dispatch time. Firmware/CD boot, audio, Saturn hardware
timing and retail compatibility remain unqualified. Exact local observations
and limits are in the [qualification report](docs/qualification.md).

## Build and check

On the observed development host, run the headless check, which builds with
AppKit OFF and runs the 71 tests that launch no native program:

```sh
./scripts/check.sh --headless
./scripts/check.sh --headless --sanitize
```

The second command is the AddressSanitizer and UndefinedBehaviorSanitizer
variant on a supported Clang toolchain. A headless result is a non-canonical
developer record: it lists the native tests as not run and is not qualification
evidence. On macOS a command with neither `--headless` nor `--native` is
refused. The full check, `./scripts/check.sh --native` (and `--native
--sanitize`), configures AppKit ON, launches native tests and requires current
native authority; do not run it without that authority. On Linux a bare
`./scripts/check.sh` is the canonical check on an unqualified host.

The check configures a strict C17 CMake build, builds the static library,
original guests, headless and AppKit consumers, and runs CTest using the
qualified `Unix Makefiles` generator. A plain CMake build still builds the
macOS app. AppKit tests register only with `VS_ENABLE_NATIVE_TESTS` ON (default
OFF; `--native` sets it), and on a default macOS tree the installed-route test
refuses with `native_flag_required`. A conflicting existing build cache is
refused without deletion; other generators remain untested.

Observed locally on Darwin 25.6.0 arm64 with Apple Clang 21.0.0.1, CMake 4.4.3,
CTest 4.4.3, and Python 3.14.4 for host-only fixture tooling. The C library
uses libc only; no third-party runtime dependency, firmware, disc image, or
other protected asset is required. Other operating systems and compilers have
not been qualified.

Fixture builds use the pinned local GNU SH tools. Missing tools fail with setup
guidance; recurring checks do not download them.

The diagnostic headless result separates observed guest semantics, synthetic
dispatch ticks, build identity, and unavailable diagnostic audio/video. Fixture source, reviewed
expected values, rights status, and the reproduction recipe are documented in
[the diagnostic fixture record](tests/fixtures/sh2-diagnostic/README.md).
These checks establish only the authored subset and the observed host build;
they do not establish Saturn hardware timing, hardware execution, CPU/RAM
isolation, or retail compatibility. [The implemented and future API contract](docs/api-contract.md)
describes ownership and refusal semantics. [The LibFuturo fit report](docs/libfuturo-fit.md)
records current-source uncertainty as an adoption-only blocker.

## Play the original game

After a full check (`--native`), launch:

```sh
build/native/virtuasaturn-appkit --image build/native/fixtures/original-game/program.bin
```

Use **Left/Right** to move, **Space (A)** to collect a token, and **Return
(Start)** to restart. Collect all three tokens to win. Closing the window exits.
The [original source and manifest](tests/fixtures/original-game/manifest.json)
record the guest, tooling and local-use provenance. The verified route uses
direct RAM loading on the observed macOS arm64 host.

## Local installed package

After a full check (`--native`), install the static core and public header locally:

```sh
cmake --install build/native --prefix /tmp/virtuasaturn-local
```

A C17 CMake consumer can use:

```cmake
find_package(VirtuaSaturn CONFIG REQUIRED
    PATHS "/tmp/virtuasaturn-local" NO_DEFAULT_PATH)
target_link_libraries(your_consumer PRIVATE VirtuaSaturn::virtuasaturn)
```

Include `<virtuasaturn/core.h>`. The package is relocatable and has no software
version file or stable binary ABI promise. A sanitizer-built archive exports
the compiler sanitizer runtime link requirement. This is local integration,
not a release or permission to redistribute protected or unlicensed content.

Both canonical commands (the full check and its sanitizer variant) automatically install into an owned temporary prefix,
move it, and build/run the [independent consumer](tests/installed/consumer.c)
plus copied public game and production AppKit consumers outside the checkout and
core build. They retain real missing-artifact, wrong-expectation and native
event/capture controls. Normalized result identities,
individual test outcomes and timings are in
`build/{native,sanitize}/check-evidence.json` and `installed-consumer.json`.

For a headless-only developer check of the installed, relocated consumer, run
`tests/installed_consumer.py` with `--no-native` (and `--sanitize` for the
sanitizer tree) against an AppKit-OFF build tree. It builds and launches no
AppKit or AVFAudio target and writes `installed-headless.json`, which is
non-canonical evidence (canonical false) and does not replace
`installed-consumer.json`. The `--native` form stays unauthorized.
Raw child text is omitted from those JSON reports. CTest logs and XML are local
diagnostic files and can contain paths; review them before sharing.
[The qualification report](docs/qualification.md) maps every milestone
requirement, actual host evidence, synthetic-time limits and unresolved rights.
Playable qualification covers the original direct-loaded silent game and the
installed native route. Other hosts, hardware accuracy, retail compatibility,
durable saves, audio and LibFuturo fit remain unqualified.

## Shared interaction evidence

The canonical checks (the full check) also rebuild and execute the original
[shared interaction fixture](tests/fixtures/shared-interaction/README.md).
Run its public path directly:

```sh
build/native/virtuasaturn-headless --interaction build/native/fixtures/shared-interaction/program.bin
python3 tests/interaction_record.py --runner build/native/virtuasaturn-headless --fixture build/native/fixtures/shared-interaction/program.bin
```

The executable emits schema 2 JSON with build/profile identity, independent
expected words and guest-memory observations, input and SCU schedules, separate
synthetic time/instruction/transfer counts, typed faults and unavailable raw
video/audio. It advances in chunks of eight within `--budget 0..128`; a short
budget is incomplete and returns nonzero. `--expect-override 512 8` visibly
changes one expectation and detects the real mismatch with nonzero exit.

The host report uses schema 1 and component `shared-interaction-evidence`.
It enriches three fresh process records with pinned fixture/source/manifest
digests, runner digest, recipe, rights and expected-value origin. Repeatability
compares semantics, synthetic time/work, schedules and output availability.
Each attempt retains its actual exit code, deadline status, stream byte counts,
SHA-256, truncation flags and classification. Raw child text is omitted from
published excerpts with explicit markers; paths containing spaces, quotes,
drive prefixes or UNC segments cannot leak through token redaction. Digests
cover retained bytes, which are a capped prefix when truncated. Structured
records reject whole path-bearing strings; exact public source URLs and
documented public labels remain allowed. Malformed/missing output stays partial
evidence, rather than becoming a complete guest record. Both pipes are capped
at 64 KiB during collection and the final report at 512 KiB.
Timed-out or oversized children and their process groups are terminated/reaped.

`PASS` requires all three semantic successes and every mandatory control.
The controls exercise wrong expectations, dropped/corrupted output after a
real runner invocation, malformed UTF-8, multiple JSON objects, deadline,
actual unsupported guest opcode, signal termination, missing executable,
validator exception, simultaneous oversized streams and short budget. A guest
with expected result words preloaded still fails when it faults: `semantic.pass`
and the exit code require matching values, both CPUs waiting, exactly 20
timestamps, 27 instruction attempts and one transfer.
Intentional required-skip and absent-control child probes must return
`INCOMPLETE` and nonzero. An actual required skip or absent control makes the
canonical report incomplete; an unexpected classification or result makes it
`FAIL`. A late validator, control or cleanup failure preserves already observed
runs and controls, adds a normalized harness error stage and returns nonzero.
Recurring checks include actual private-output processes and a child harness
that deliberately fails after three real runs and an observed control.
Validation also runs under optimized Python:

```sh
python3 -O tests/interaction_record.py --runner build/native/virtuasaturn-headless --fixture build/native/fixtures/shared-interaction/program.bin
```

These observations establish deterministic diagnostic behavior on the tested
local build. They do not qualify hardware timing, SCU MMIO, SMPC protocol,
interrupt resume, rendering, raw A/V, boot or retail compatibility. The
original fixture has local execution authority.

## Libretro core v0.3.7 <!-- x-release-please-version -->

The public preview is a Linux x86_64 libretro core for RetroArch (the
Steam Deck route), released as a versioned tarball on the
[GitHub releases](https://github.com/szTheory/virtuasaturn/releases) with
the `.so`, `.info`, `LICENSE`, `NOTICE`, the MIT `libretro.h` license, the
authored `demo.vsimg`, `command-demo.vsimg`, `dual-plane-demo.vsimg` and
`vdp1-breadth-demo.vsimg`, an `INSTALL.md`, the
`docs/es-de-route.md` acceptance route and `SHA256SUMS`. The core selects
profiles 5-9, 11 and 12 with the `virtuasaturn_profile` option (default 5):
`demo.vsimg` is the profile-5 audio demo, `command-demo.vsimg` is the profile-9
command demo, `dual-plane-demo.vsimg` is the profile-11 dual-plane demo and
`vdp1-breadth-demo.vsimg` is the profile-12 palette-animation/call-return demo.
Install and launch
instructions for native Linux, Flatpak and ES-DE are
in [INSTALL.md](INSTALL.md); the short Steam Deck acceptance route for the
profile-12 vdp1-breadth demo is [docs/es-de-route.md](docs/es-de-route.md); release notes are
in the [GitHub releases](https://github.com/szTheory/virtuasaturn/releases). The tarball digest
is published with the release itself — in the attached `.sha256` asset and in
the release notes, which the orchestrator regenerates from the tracked template
at publish time with the released digest.

The preview states every known limit:

- No retail Saturn disc, BIOS, firmware or boot ROM
- No commercial-game compatibility
- Profiles 5-9, 11 and 12 selectable, default 5
- Synthetic model time, not Saturn hardware timing
- No save states, rewind, run-ahead or netplay
- No cheats or memory search
- One digital pad
- NTSC only
- Model-derived 526 * fps audio rate, silent for profiles 6-12
- Real-time performance is unmeasured
- Experimental

The audio rate is the model-derived `526 * fps`, not 44.1 kHz, and only profile
5 submits audio; profiles 6-12 submit zero frames. The reference WAV's 44.1 kHz
header is a playback label over the synthetic cadence. The bundled demos are
the authored `demo.vsimg`, `command-demo.vsimg`, `dual-plane-demo.vsimg` and
`vdp1-breadth-demo.vsimg`, not retail games.

## License

VirtuaSaturn is licensed under the [Apache License 2.0](LICENSE). See
[NOTICE](NOTICE). Sega Saturn documentation is cited by section and page as a
design reference; no Sega firmware, boot ROMs, retail discs, cartridge dumps or
SDK material is included.
