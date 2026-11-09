# Stack Research

**Project:** VirtuaSaturn  
**Domain:** Portable Sega Saturn emulator with a deterministic C core  
**Researched:** 2026-11-09  
**Confidence:** MEDIUM

## Recommendation

Use ISO C17 for the initial core, CMake 3.21 or newer for the build floor, and CTest for test discovery and execution. Keep the core free of operating-system, media-parser, graphics, audio, and controller dependencies. Build a static core library plus a headless diagnostic runner, then verify an installed package from a separate consumer directory.

For the first bounded proof, use Linux x86-64 as the single runner host and compile the same core and test targets with both GCC and Clang. This is a proposed verification default, not a public host-support claim. Keep macOS, Windows/MSVC, GUI/audio integration, and a hosted CI provider open until the supported host matrix and repository/CI authority are decided.

The owner has already selected portable C and a small dependency tree as direction. The C17/CMake/Linux choices below are research recommendations, not owner decisions. No product license, repository visibility, public CI service, or release channel is selected here.

## Recommended Stack

### Core Technologies

| Technology | Version | Purpose | Why Recommended |
|------------|---------|---------|-----------------|
| ISO C | C17; use the C11 feature set and C17 corrections | Canonical deterministic machine and portable C API | C17 adds no major features over C11, while GCC, Clang, and MSVC document C17 modes. C23 is newer but Clang still labels its C23 implementation partial, and MSVC's standard-mode documentation lists C11/C17. C17 is the more conservative shared target. Set the standard explicitly so GCC's changing default cannot silently raise the language level. |
| CMake | Minimum 3.21; use the latest stable release in local tooling and CI (4.4.5 as of this research date) | Build core, runner, tests, install/export targets | CMake 3.21 supports the C17 target property and CMake Presets schema v3. CTest is integrated, and CMake's install/export flow supports a clean downstream consumer check. Use `C_STANDARD_REQUIRED` and disable C extensions so a compiler cannot silently fall back to an older dialect. |
| CTest | Bundled with selected CMake | Run unit, headless, negative-control, and installed-consumer checks | It provides a common test runner without adding a framework dependency. Keep test assertions in a small C harness that returns nonzero on failure; CTest orchestrates, filters, and reports the executables. |
| GCC and Clang | Current stable versions at implementation time; pin exact CI images/toolchains when CI is selected | Independent compiler coverage on first Linux host | Running the same targets with both catches compiler-specific assumptions without changing the core API. Do not claim a compiler/OS support matrix until those exact toolchains and targets are exercised. |

GCC documents C17 as a defect-correction revision with the same feature support as C11. Clang marks C17 partial, so keep the implementation to the common C11-era feature set and do not infer full standards conformance from a successful build. MSVC added `/std:c17` in Visual Studio 2019 16.8, but its documentation notes that older Windows SDK/UCRT combinations did not initially supply the required C11/C17 support; if Windows becomes a target, use and test a current Visual Studio toolchain and SDK. [GCC C standards status](https://gcc.gnu.org/projects/c-status.html), [Clang C status](https://clang.llvm.org/c_status.html), [MSVC `/std` options](https://learn.microsoft.com/en-us/cpp/build/reference/std-specify-language-standard-version)

Suggested CMake target settings:

```cmake
cmake_minimum_required(VERSION 3.21)
project(VirtuaSaturn LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
```

Use those settings on project targets and keep compiler-specific speed paths behind isolated implementations with a portable fallback. Avoid compiler-specific integer types, packed-struct assumptions, host wall-clock reads, and OS APIs in canonical machine code.

### Supporting Libraries and Tools

| Library or Tool | Version | Purpose | When to Use |
|-----------------|---------|---------|-------------|
| C standard library | C17 implementation | Fixed-width integers, memory, and ordinary C runtime support | Core's only runtime dependency initially. Keep file selection, clocks, physical input, presentation, and durable writes in host code. |
| AddressSanitizer and UndefinedBehaviorSanitizer | Toolchain-provided | Detect memory and undefined-behavior faults | Add a sanitizer build using Clang or GCC for core, runner, and parser-adapter tests where supported. Sanitizer runtimes belong in developer/test builds, not shipped binaries. |
| LLVM libFuzzer | Matching Clang version; optional | Coverage-guided fuzzing for small parser or decoder entry points | Add only when a bounded, file-independent media/parser target exists. It needs no separate runtime package with supported Clang releases, but LLVM documents that major feature work has stopped and bug-fix support continues. Keep the fuzz harness and corpus separate from protected disc content. |
| SDL3 | Stable 3.4.18 as of 2026-11-09; recheck before adoption | Later desktop window, audio, and physical input adapter | Add only when a user-facing frontend is in scope. SDL3 is officially released and offers a C API, but the first headless proof needs no presentation stack. Keep SDL calls outside the deterministic core. |
| LibFuturo | No dependency selected; experimental source API | Compare API fit and build an adapter only after a real Saturn consumer exists | Evaluate its current source contract during API design. Do not make it a core dependency: the project context records no Saturn profile and identifies unresolved disc-streaming/swap and Saturn time/output mappings. Recheck the live contract before implementation depends on it. |

Clang documents ASan as available across Linux and macOS and functional on Windows with weaker support than its other listed platforms. GCC documents address and undefined-behavior checks as compiler instrumentation. LLVM's libFuzzer documentation says it is coverage-guided, can combine with ASan/UBSan, and is most useful for small fast input-processing functions. [Clang AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html), [GCC instrumentation options](https://gcc.gnu.org/onlinedocs/gcc/Instrumentation-Options.html), [LLVM libFuzzer](https://llvm.org/docs/LibFuzzer.html)

### Development and Verification Pattern

| Tool or Pattern | Purpose | Notes |
|-----------------|---------|-------|
| CMake Presets | Repeatable local configure/build/test commands | Check in project presets; keep developer-specific `CMakeUserPresets.json` untracked. Use CMake Presets schema v3 or newer, which works with the 3.21 minimum. |
| CTest | Unit and integration test orchestration | `include(CTest)` and `add_test`; fail clearly when a required test target is absent. CTest does not prove Saturn correctness by itself. |
| Small C test harness | Assertions for component tests | Avoid a C++ test framework or a new dependency in the first proof. Include deliberate negative-control checks so harness failure is distinguishable from guest failure. |
| Installed consumer | Verify public-header and package usability | Install into a temporary prefix and build a separate consumer using only the installed target/package. This checks the actual API surface beyond source-tree linking. |
| Optional parser fuzz targets | Adversarial media and metadata robustness | Use generated or rights-reviewed inputs; bound input size, memory, and run time. A fuzz crash is a parser finding, not a Saturn compatibility result. |

## First-Proof Build Commands

The following is a recommended command shape, not an existing build interface:

```sh
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug --output-on-failure
cmake --install build/linux-debug --prefix "$PWD/stage"
cmake -S tests/installed-consumer -B build/installed-consumer \
  -DCMAKE_PREFIX_PATH="$PWD/stage"
cmake --build build/installed-consumer
```

The consumer should be outside the source target graph and link only the installed package. Use the same core tests under GCC and Clang on the first Linux x86-64 host. Later, when host support is decided, add macOS/Apple Clang and Windows/MSVC builds with current SDKs. The first host recommendation is a cheap way to verify the headless core and independent compiler behavior; it is not evidence for other OSes or hardware accuracy.

Do not add a frontend toolkit, media parser, package manager, or third-party unit test library until a specific requirement demonstrates its value. Keep disc-container parsing and file I/O outside the deterministic machine where practical. Do not put copyrighted BIOS or commercial media in test fixtures or public CI without documented permission.

## Alternatives Considered

| Category | Recommended | Alternative | Why Not / When Alternative Is Better |
|----------|-------------|-------------|--------------------------------------|
| C edition | C17 strict mode | C11 | C11 is a valid fallback for older toolchains, but C17 is the same practical feature set with defect corrections and is available in current GCC/Clang/MSVC modes. |
| C edition | C17 | C23 | C23 is worth reconsidering when a concrete feature is needed and all target compilers have verified support. Clang currently labels C23 partial; the first proof does not need its new language features. |
| Build system | CMake 3.21+ | Meson 1.12.0 | Meson supports C standard selection, tests, and cross files well. Choose it if the eventual team or distribution already standardizes on it. CMake is recommended here because its native export/install package path directly supports the planned separate consumer check. Meson 1.12 also requires Python 3.10+, an extra build-time prerequisite. |
| Test orchestration | CTest plus small C harness | Unity/CMocka or GoogleTest | Add a C test framework only when test volume or fixtures justify the maintenance and license review. GoogleTest requires C++ and adds a language/runtime layer around a C core. |
| Desktop host | Defer SDL3 | SDL3 3.4.18 | SDL3 is a reasonable later frontend choice for window/audio/input needs; it does not belong in the first headless machine proof. Re-evaluate the current stable release and platform matrix when that frontend phase is planned. |
| Fuzzing | Optional Clang libFuzzer for compact parser APIs | AFL++/Centipede or no continuous fuzzer | Keep the initial test path compiler-neutral. Compare fuzzers if a parser harness becomes a supported long-running CI job; libFuzzer's own docs say major feature development has stopped. |
| Binary form | Static library for first consumer proof | Shared library | Static linking avoids an early shared-library ABI promise. Revisit shared builds only after ABI policy and real host consumers are specified. |

## What Not to Use Initially

| Avoid | Why | Use Instead |
|-------|-----|-------------|
| Compiler default C dialect | GCC changed its default C mode to GNU C23 in GCC 15; defaults vary by compiler and release. | Explicit C17, required, with C extensions disabled. |
| C++-only core or generic JIT dependencies | They work against the owner-selected portable C direction and add complexity before a measured need. | Portable C baseline; revisit only if measured code or a concrete feature shows a gap. |
| SDL or host OS calls in the machine core | They couple machine behavior to host clocks/devices and complicate deterministic tests. | Small host adapters; optional SDL3 only in a later front end. |
| CMake `FetchContent` for unreviewed runtime code | It silently broadens code, license, update, and supply-chain scope. | No external runtime dependency for the first proof; pin and review any later dependency. |
| Protected firmware/disc assets in CI | Rights and redistribution authority are unresolved. | Authored diagnostics or individually rights-reviewed fixtures; no protected assets without documented permission. |

## Version and Compatibility Notes

| Pair | Compatibility | Notes |
|------|---------------|-------|
| CMake 3.21+ / C17 | Supported by CMake's `C_STANDARD` target property | CMake documents `C_STANDARD=17` from 3.21. Set `C_STANDARD_REQUIRED` so an unsupported compiler cannot silently decay to an older language mode. |
| GCC / Clang / MSVC / C17 | Reasonable common baseline, with implementation differences | Explicitly build with C17 mode. Keep to the shared C11 feature set; test Windows SDK/UCRT separately if MSVC becomes a target. |
| CMake Presets / CTest | Supported from CMake 3.20 for test presets; schema v3 is available at 3.21 | Keep preset schema no newer than the declared minimum. User-local presets should not be committed. |
| libFuzzer / Clang | Requires a matching Clang release | Keep separate from the normal GCC/Clang test matrix and do not ship sanitizer/fuzzer runtimes. |
| SDL3 / host frontend | Stable SDL 3.4.18 exists as of the research date | Recheck current version and platform backend behavior when a frontend phase is scoped; do not freeze this as a project dependency now. |

## Sources

- [GCC C standards status](https://gcc.gnu.org/projects/c-status.html) — C17/C23 implementation status.
- [Clang C language status](https://clang.llvm.org/c_status.html) — C17 and C23 conformance status.
- [MSVC `/std` language mode](https://learn.microsoft.com/en-us/cpp/build/reference/std-specify-language-standard-version) — documented C11/C17 modes and toolchain note.
- [CMake C_STANDARD property](https://cmake.org/cmake/help/v4.4/prop_tgt/C_STANDARD.html) — C17 property, minimum version, and required-mode behavior.
- [CMake Presets manual](https://cmake.org/cmake/help/v4.4/manual/cmake-presets.7.html) — schema versions and checked-in versus user-local presets.
- [CMake CTest tutorial](https://cmake.org/cmake/help/v4.4/guide/tutorial/Testing%20and%20CTest.html) — test registration and invocation.
- [CMake importing/exporting guide](https://cmake.org/cmake/help/v4.4/guide/importing-exporting/index.html) — install/export targets for an independent consumer.
- [CMake downloads](https://cmake.org/download/) — latest stable release on 2026-11-09.
- [Meson built-in options](https://mesonbuild.com/Builtin-options.html), [cross compilation](https://mesonbuild.com/Cross-compilation.html), and [1.12.0 release notes](https://mesonbuild.com/Release-notes-for-1-12-0.html) — credible alternative and Python requirement.
- [Clang AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html), [GCC instrumentation options](https://gcc.gnu.org/onlinedocs/gcc/Instrumentation-Options.html), and [LLVM libFuzzer](https://llvm.org/docs/LibFuzzer.html) — testing tools, platform caveats, and current maintenance status.
- [SDL3 front page](https://wiki.libsdl.org/SDL3/FrontPage) and [official SDL releases](https://github.com/libsdl-org/SDL/releases) — later frontend candidate and current stable release.

---
*Stack research for VirtuaSaturn*  
*Researched: 2026-11-09*
