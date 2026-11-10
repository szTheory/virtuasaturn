# VirtuaSaturn

VirtuaSaturn is a Sega Saturn emulator project. Its current native C library
provides an opaque lifecycle handle, a named diagnostic profile query, and
explicit unavailable video/audio capability descriptors. It does not execute
guest instructions, model a Saturn machine, load diagnostics, read media, or
produce audio/video. Retail IPL, firmware boot, and disc boot are unavailable.

## Build and check

On the observed development host, run:

```sh
./scripts/check.sh
```

This configures a strict C17 CMake build, builds the static library and
headless diagnostic, and runs CTest. To run the same checks with
AddressSanitizer and UndefinedBehaviorSanitizer on a supported Clang toolchain:

```sh
./scripts/check.sh --sanitize
```

Observed locally on Darwin 25.6.0 arm64 with Apple Clang 21.0.0.1, CMake 4.4.3,
and CTest 4.4.3. The project uses the C standard library only; no firmware,
disc images, or other protected assets are required. Other operating systems
and compilers have not been qualified.

The headless result establishes lifecycle and query behavior on that host. It
does not establish guest execution, CPU/RAM isolation, hardware accuracy, or
retail compatibility. Profile dimensions and unavailable raw outputs are
printed by the executable; [the implemented and future API contract](docs/api-contract.md)
describes ownership and refusal semantics. [The LibFuturo fit report](docs/libfuturo-fit.md)
records current-source uncertainty as an adoption-only blocker.
