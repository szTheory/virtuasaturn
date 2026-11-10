# VirtuaSaturn

VirtuaSaturn is a Sega Saturn emulator project. Its current native C library
provides an opaque instance boundary and a small bounded SH-2 direct-diagnostic
profile. The headless executable can load an authored instruction image, run
it in finite synthetic dispatch-tick chunks, and report guest-memory results.
This is not a complete Saturn machine. Retail IPL, firmware boot, disc boot,
media, and raw audio/video are unavailable.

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
CTest 4.4.3, and Python 3.14.4 for host-only fixture tooling. The C library
uses libc only; no third-party runtime dependency, firmware, disc image, or
other protected asset is required. Other operating systems and compilers have
not been qualified.

The headless result separates observed guest semantics, synthetic dispatch
ticks, build identity, and unavailable audio/video. Fixture source, reviewed
expected values, rights status, and the reproduction recipe are documented in
[the diagnostic fixture record](tests/fixtures/sh2-diagnostic/README.md).
These checks establish only the authored subset and the observed host build;
they do not establish Saturn hardware timing, hardware execution, CPU/RAM
isolation, or retail compatibility. [The implemented and future API contract](docs/api-contract.md)
describes ownership and refusal semantics. [The LibFuturo fit report](docs/libfuturo-fit.md)
records current-source uncertainty as an adoption-only blocker.
