# Diagnostic qualification

## Installed package consumer

The original [standalone C17 consumer](../tests/installed/consumer.c) embeds
all instruction words, literals, schedules and authored sector bytes. Its
[CMake project](../tests/installed/CMakeLists.txt) needs only the installed
public header and static archive. The [host harness](../tests/installed_consumer.py)
copies those two consumer files, installs the already-built core, moves the
prefix, then configures, builds and runs outside the source and core build
roots. The old prefix is absent; config lookup has `NO_DEFAULT_PATH` and
package registries are disabled. Actual imported paths and compile/link inputs
are checked. Compiler/system headers remain ordinary toolchain inputs.

The consumer is project-authored source, not a copied game or firmware binary.
Its direct words transcribe the original [listing](../tests/fixtures/sh2-diagnostic/program.s)
and its shared words transcribe the original [shared listing](../tests/fixtures/shared-interaction/program.s).
Independent expected words and instruction rationale are recorded in the
[direct manifest](../tests/fixtures/sh2-diagnostic/manifest.json) and
[shared manifest](../tests/fixtures/shared-interaction/manifest.json).
Those records cite the [Renesas SH software manual](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696),
[Sega SCU manual](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf)
and [Sega developer FAQ](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/prog/p07_10.htm).
The byte recipe is big-endian 16-bit instruction words and 32-bit literals;
the shared image places master at 0, slave at 64, literals at 128. No encoder,
fixture, private header or checkout file is needed by the copied executable.
Sector bytes use `(i*3+0x5a)&255`, with independent first/last-byte expectations.
The recipe uses the existing C17 compiler/CMake toolchain, without downloads.
Local authored-test execution is authorized. A project license and public
redistribution rights remain unresolved; an output hash grants no rights.

Direct completion requires five words `128, 0xffffffff, 0, 127, 128` at
64..80, 19 instruction attempts/ticks and a waiting stop. Shared completion
requires `7, 0x7fff, 0xffff8001, 5, 7` at 512..528, both CPUs waiting,
20 timestamps, 27 attempts and one transfer. Input events are `{0,1},{12,5}`;
the timestamp-3 transfer copies four actual guest-produced bytes from WorkRAM-H
`0x06000000` to VDP1 VRAM `0x05c00000`. Chunked and whole advances agree.
These are literal semantic expectations, not observations fed back as an oracle.

Installed checks cover copied image/input/media ownership, peer continuation,
reset/load/destruction isolation, bounded advance/sentinel refusal, authored
request/supply/read, rejected candidates, range/layout/overflow/data refusals,
reset/load mount retention, stale pending/ready work after reset/load/eject/
replacement, and all four unsupported backup/snapshot operations with pointer
precedence and unchanged storage. Private counter exhaustion remains in
[the internal overflow test](../tests/execution_overflow.c), not public consumer
coverage. The exhaustive local [media](../tests/media_contract.c) and
[persistence](../tests/persistence_contract.c) cases remain canonical checks.

The harness separately hides actual config, archive and header files and
requires fresh external configure/build failure, then restores and reruns the
correct executable. `--wrong-expectation` executes the unchanged real direct
guest and changes one expected byte; it must report a recognized mismatch and
exit nonzero even with `NDEBUG`. Missing/failed child and actual private-output
controls exercise bounded collection and omission. A sanitizer archive exports
its runtime link requirement through `VirtuaSaturn::virtuasaturn`; the consumer
has no compensating link flags. The native interface stays sanitizer-free.

Reports are build-local `build/{native,sanitize}/installed-consumer.json`.
Schema 1 records artifact/source SHA-256, mode, isolation, semantic/control
verdicts and stage durations. Raw streams are omitted, with retained-byte
counts/hashes and truncation flags. Each command has at most ten seconds, the
harness has forty seconds, and CTest permits forty-five seconds. Owned temporary
directories are cleaned up and collected process groups are terminated/reaped.
