# VirtuaSaturn

VirtuaSaturn is a Sega Saturn emulator project. Its current native C library
provides an opaque instance boundary and a small bounded SH-2 direct-diagnostic
profile plus a shared-machine diagnostic with two CPU contexts, a narrow SCU
transfer and a scheduled logical input latch. The headless executable can load an authored instruction image, run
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

## Shared interaction evidence

The canonical checks also rebuild and execute the original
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
original fixture has local execution authority; project license, publication
and public redistribution remain undecided.
