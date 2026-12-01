# Direct-diagnostic SH-2 fixture

program.s is an original, straight-line fixture authored for local VirtuaSaturn
execution. encode.py accepts only its small MOV, ADD, MOV.L, NOP, and SLEEP
subset. It writes big-endian instruction words and rejects malformed operands,
unsupported syntax, duplicate instruction words, images larger than 4096 bytes,
and mismatched or missing check-mode output.

The admission record in manifest.json pins the source SHA-256, generated
binary length and SHA-256, entry/load addresses, result layout, recipe, recorded
Python version, rights status, and independent word-by-word expectation
rationale. The test harness also keeps independent source, manifest, binary,
and expected-value literals. A digest proves identity only; it does not prove
rights or instruction correctness.

## Reproduce

From the repository root, the headless checks build the generated image under
build/headless or build/headless-sanitize, execute the public runner, validate
the complete JSON record, and reject an incorrect expectation and a budget that
ends before SLEEP:

    ./scripts/check.sh --headless
    ./scripts/check.sh --headless --sanitize

For direct reproduction on the headless tree:

    python3 tests/fixtures/sh2-diagnostic/encode.py --output build/headless/fixtures/sh2-diagnostic/program.bin
    python3 tests/headless_record.py --runner build/headless/virtuasaturn-headless

For the sanitizer executable, use build/headless-sanitize/virtuasaturn-headless; the
harness selects the matching build-tree fixture from the runner location.
The encoder's --check PATH mode verifies existing output without rewriting it.

## Evidence and limits

The C executable supplies profile/build identity, observed guest-memory values,
synthetic tick accounting, stop/fault status, and output availability. The
Python standard-library harness adds source, manifest, and generated-image
SHA-256 identities and checks the record against independent literals. It does
not add a runtime dependency to the C library.

Expected instruction facts and encodings are reviewed against the Renesas
[SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696):
sections 6.1.2 ADD, 6.1.33 MOV, 6.1.34 MOV.L, 6.1.44 NOP, 6.1.61 SLEEP, and
section 3.2 big-endian memory layout. This source review supports the expected
arithmetic and words; it is not a hardware run or an independent hardware
accuracy proof.

This authored fixture is authorized for local project execution and
verification. That authority does not grant a project license, public
redistribution rights, or publication permission; those decisions remain open.
No firmware, retail media, external test binary, or other protected input is
included. Saturn timing, boot behavior, media, peripherals, and raw A/V remain
unqualified or unavailable.

The recorded development host used Darwin 25.6.0 arm64, Apple Clang 21.0.0.1,
CMake 4.4.3, CTest 4.4.3, and Python 3.14.4. Other operating systems,
architectures, compilers, and Python versions are not qualified by this record.
