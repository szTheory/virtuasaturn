# Phase 5 Package Research

**Researched:** 2026-11-10 · **Domain:** Relocatable CMake static-library package and independent C consumer · **Confidence:** HIGH for CMake package mechanics; MEDIUM for sanitizer handoff
## Summary

CMake's documented target-export flow fits the existing dependency-free static C core. Install the archive and its one public header, export a namespaced imported target, and load that export from a relocatable `VirtuaSaturnConfig.cmake`. The external consumer should use `find_package(... CONFIG ...)` and link only the imported target. No package/version file is needed until a version-selection policy exists. [CITED: [CMake importing/exporting guide, Creating Packages and Relocatable Packages](https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html#creating-packages); [CMakePackageConfigHelpers](https://cmake.org/cmake/help/latest/module/CMakePackageConfigHelpers.html#generating-a-package-configuration-file)]

**Primary recommendation:** Use a CMake config package for the existing static core, with relative install-interface paths and a temporary relocated-prefix consumer test in the canonical check. Export sanitizer runtime linkage only from sanitizer-built packages; keep the normal package interface clean.

## Phase Requirements

| ID | Requirement (verbatim) | Research support |
|---|---|---|
| PKG-01 | “An independent consumer builds and runs against an installed/relocated core using only installed public headers and artifacts outside the source/build trees.” | Config/export pattern and out-of-tree relocated consumer flow below. [VERIFIED: `.planning/REQUIREMENTS.md:44`] |
| PKG-02 | “That consumer exercises instance isolation, bounded advance, diagnostic semantics and refusal behavior through the public interface without internal headers or source-tree dependencies.” | Reuse copied public-only contract tests; omit private overflow test. [VERIFIED: `.planning/REQUIREMENTS.md:45`] |
| QUAL-01 | “A contributor can run the canonical fast check locally, with sanitizer checks where supported and a recorded compiler/host qualification matrix that marks unavailable environments untested.” | Retain `scripts/check.sh` and its sanitizer mode; report only actually exercised host/compiler rows. [VERIFIED: `.planning/REQUIREMENTS.md:46`] |
| QUAL-02 | “A maintainer can review a profile-scoped milestone evidence report, known gaps, measured local check critical path and next playable-route research, with publication, license and release authority still explicit.” | Report observed diagnostic profiles and measured canonical check time; do not imply retail/playable qualification or decide owner-held publication/license questions. [VERIFIED: `.planning/REQUIREMENTS.md:47`] |

## Project Constraints (from AGENTS.md)

- [VERIFIED: `AGENTS.md:38-43`] “Prefer portable C for the emulator/core. The owner values broad architecture portability; choose the C edition and toolchain from evidence” and “Prefer a small dependency tree. Justify each dependency by capability, maintenance, portability, security, and license cost.” Keep this package CMake-only; add no package dependency.
- [VERIFIED: `include/virtuasaturn/core.h:20-24`] “This is a source-level API; no stable binary ABI is promised.” Packaging does not change that contract.
- [VERIFIED: `.planning/AUTONOMY.md:122-125`] “First publication, repository visibility, license, release channel, and any other material choice that remains open in project-owned decisions.” Do not select a software version, license, visibility, publication, or release channel here.
- Research handoff limit: only native macOS arm64 with AppleClang 21, CMake 4.4.3, and Python 3.14.4 is qualified; mark all other host/compiler combinations untested.

## Standard Stack

| Component | Recommendation | Evidence |
|---|---|---|
| Core | Existing static C library; no new runtime or package dependency | [VERIFIED: `CMakeLists.txt:1-7`] Exact declarations: `cmake_minimum_required(VERSION 3.21)`, `project(VirtuaSaturn LANGUAGES C)`, `set(CMAKE_C_STANDARD 17)`, and `set(CMAKE_C_EXTENSIONS OFF)`. |
| Package | CMake config-file package plus `install(EXPORT)`; no package version file yet | CMake describes this as its upstream package pattern and says version files are optional unless consumers request version matching. [CITED: [CMake package layout](https://cmake.org/cmake/help/latest/manual/cmake-packages.7.html#package-layout)] |
| Check harness | Existing CTest and Python interpreter; Python standard library suffices for temporary directories and bounded subprocess calls | [VERIFIED: `CMakeLists.txt:39-42`] Exact declarations include `include(CTest)` and `find_package(Python3 REQUIRED COMPONENTS Interpreter)`. |

## Architectural Responsibility Map

| Capability | Primary tier | Secondary tier | Rationale |
|---|---|---|---|
| Install/export archive, public header and config | Build/package integration | — | CMake owns install destinations and imported target metadata. |
| Independent proof | External C consumer | CTest/Python orchestration | Consumer compiles against the relocated imported target and public header; harness owns temporary paths and process bounds. |

## Architecture Pattern

The current library is already `STATIC`, but only declares a build-tree include path and has no install/export rules. [VERIFIED: `CMakeLists.txt:25-29`] Exact source: `add_library(virtuasaturn STATIC src/core.c)` and `$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>`. CMake says install exports must use relative install paths and that `configure_package_config_file()` avoids hard-coded prefix paths. [CITED: [target_include_directories, Creating Relocatable Packages](https://cmake.org/cmake/help/latest/command/target_include_directories.html#creating-relocatable-packages); [CMakePackageConfigHelpers](https://cmake.org/cmake/help/latest/module/CMakePackageConfigHelpers.html#generating-a-package-configuration-file)]

Recommended shape (using CMake's `GNUInstallDirs` and `CMakePackageConfigHelpers`):

```cmake
target_include_directories(virtuasaturn PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
install(FILES include/virtuasaturn/core.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/virtuasaturn)
install(TARGETS virtuasaturn EXPORT VirtuaSaturnTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(EXPORT VirtuaSaturnTargets NAMESPACE VirtuaSaturn::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/VirtuaSaturn)
```

Generate `VirtuaSaturnConfig.cmake` with `configure_package_config_file()` and have it include the exported targets file. A `consumer/CMakeLists.txt` then calls `find_package(VirtuaSaturn CONFIG REQUIRED)` and links `VirtuaSaturn::virtuasaturn`. The namespace/target spelling is a recommendation, not an existing API name. [CITED: [CMake install(EXPORT)](https://cmake.org/cmake/help/latest/command/install.html#installing-exports); [Importing and Exporting Guide, Using the Package Configuration File](https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html#using-the-package-configuration-file)]

## Independent Consumer and Verification

1. Extend the canonical `./scripts/check.sh` path, which already configures/builds then runs CTest; retain `./scripts/check.sh --sanitize`. [VERIFIED: `scripts/check.sh:12-27`] It sets `BUILD_DIR` to `"$PROJECT_ROOT/build/native"` or `"$PROJECT_ROOT/build/sanitize"` and runs `cmake --build` then `ctest`.
2. In a Python `TemporaryDirectory` outside the repository/source/build roots, install to `old-prefix`, rename it to `relocated-prefix`, and assert `old-prefix` is absent. Copy the consumer CMake source and selected public test sources into separate `consumer-src`; use a separate `consumer-build`.
3. Restrict package discovery to the relocated prefix with `find_package(VirtuaSaturn CONFIG REQUIRED PATHS "${VS_RELOCATED_PREFIX}" NO_DEFAULT_PATH)`. Build/run the copied lifecycle, profile, execution, shared-machine, media and persistence contracts. They include `virtuasaturn/core.h`; exclude `tests/execution_overflow.c`, which includes `../src/core.c`. [VERIFIED: `CMakeLists.txt:90-123`; `tests/execution_overflow.c:1`]
4. Keep independent literal expectations. Add two harness controls: a deliberately wrong expected result must fail; hiding the temporary installed archive must make a fresh consumer build fail. Both controls should be asserted by the Python wrapper as expected failures. Use argv-based subprocess calls and timeouts; no shell, network, package-manager fetch, cache or parallel jobs without measured need.

## Sanitizer Caveat

The current project sets `add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)` and `add_link_options(-fsanitize=address,undefined)` under `VS_ENABLE_SANITIZERS`. [VERIFIED: `CMakeLists.txt:17-23`] CMake documents these directory settings as build properties, not target interface requirements; `target_*_options(PUBLIC|INTERFACE)` is what populates exported usage requirements. A static archive has no link step, so a consumer of instrumented objects must link the appropriate sanitizer runtime through its compiler driver. [CITED: [add_compile_options](https://cmake.org/cmake/help/latest/command/add_compile_options.html); [add_link_options](https://cmake.org/cmake/help/latest/command/add_link_options.html); [target_link_options](https://cmake.org/cmake/help/latest/command/target_link_options.html); [Clang ASan usage](https://clang.llvm.org/docs/AddressSanitizer.html#usage); [Clang UBSan usage](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html#usage)]

Recommendation: when `VS_ENABLE_SANITIZERS` is ON, export `-fsanitize=address,undefined` as the core target's `INTERFACE_LINK_OPTIONS`; when OFF, export no sanitizer option. Let the consumer target add compile instrumentation to its own C source if desired, but do not add consumer link flags or global `CMAKE_*_FLAGS` in the harness: that would hide a missing exported runtime requirement. Assert the imported target's interface options and inspect the final link command. This keeps sanitizer packaging explicit and the normal package unpolluted.

## Pitfalls and Adversarial Review

- Never export an absolute source, build, install-prefix, or dependency include path. Use separate build/install interfaces and relative install destinations. [CITED: CMake relocatable-package docs above]
- A successful build from the original prefix is not relocation evidence. Remove/move the original prefix before configuring the consumer, disable default package search, and assert the paths are pairwise outside source/build/old-prefix.
- A CTest test linked to the in-tree target is not consumer evidence. Compile copied source in the external build and link only the installed namespaced target.
- Sanitizer tests that manually supply linker flags prove only the library's instrumented code ran; they do not prove the installed target describes its runtime requirement.
- This qualification remains limited to the handoff host/compiler tuple above. It establishes package usability and the tested diagnostic contract, not binary ABI stability, Saturn hardware accuracy, firmware/retail boot, playability, or support on untested platforms.

## Don't Hand-Roll

Use CMake's export/config helpers for prefix-relative imported targets; do not hand-author target file paths or an ad hoc `Find*.cmake` module for this CMake-aware library. Use only the standard library in the short-lived orchestration harness.

## Security Domain

No authentication, session, access-control, or cryptographic boundary is added. Apply input-validation evidence by running the existing public refusal/media/persistence tests through the installed target; bound Python subprocess duration and constrain package lookup to the relocated temporary prefix. Do not use protected media or firmware.

## Sources

- Primary: [CMake Importing and Exporting Guide](https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html) — target install/export, config package, relocation.
- Primary: [CMake `install()`](https://cmake.org/cmake/help/latest/command/install.html), [CMakePackageConfigHelpers](https://cmake.org/cmake/help/latest/module/CMakePackageConfigHelpers.html), [CMake `find_package()`](https://cmake.org/cmake/help/latest/command/find_package.html) — archive/header install, export namespace, relocatable config, controlled lookup.
- Primary: [CMake target include directories](https://cmake.org/cmake/help/latest/command/target_include_directories.html), [compile options](https://cmake.org/cmake/help/latest/command/add_compile_options.html), [link options](https://cmake.org/cmake/help/latest/command/add_link_options.html) — path and usage-requirement semantics.
- Primary: [Clang AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html), [UndefinedBehaviorSanitizer](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html) — instrumented compile and final executable runtime linkage.

**Open questions:** None for package mechanics. Namespace spelling is a reversible recommendation; software-version, license and publication decisions remain owner-held.

**Confidence:** Package/export pattern HIGH (official CMake docs and existing single static target); sanitizer propagation MEDIUM (official CMake and Clang docs, not locally exercised in this research-only pass).
