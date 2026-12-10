# Original four-cell graphics game

`original-four-cell-graphics` is a separate project-authored SH-2 guest. Its
[manifest](../tests/fixtures/original-four-cell-graphics/manifest.json) is the
canonical provenance, local-use authority, source/product identity, recipe,
semantic layout and measured timing record. It reuses the project-authored
four-cell rules and SMPC decoding from `original-game`; that fixture is unchanged.
No SDK, protected content, fonts, external art or dependency is included. Original
project-authored source and generated images are licensed under Apache-2.0 (see
LICENSE and NOTICE).

The guest issues INTBACK, decodes press edges, clamps movement to four cells,
cancels opposing directions, moves before collecting with A, ignores duplicate
collections and locks play after collecting all three targets. A Start press
edge takes priority and restarts; held Start does not repeatedly restart.
Up has no game action. The guest writes every VDP1 command and procedural pattern,
sets VDP2, waits for device stages and publishes its own semantic record. The
host supplies logical input and observes public memory/work/frame APIs only.

The board has redrawn NBG0 lane marks at x=32/96/160/224, y=128, 48×32. A white
16×16 plus at `(cell_x+16,160)` identifies the player: columns4..11 or rows4..11
are opaque, with transparent corners. Yellow/gold 8×8 diamonds at `(cell_x+20,112)`
exist at cells0/2/3 until collected, with centered row widths2/4/6/8/8/6/4/2.
Three 8×8 pips at `(136+16k,32)` change from `0421` to `03e0`; a 64×16 `03e0`
bar appears at `(64,64)` only after winning. Lane/player/target words are
`7c00`/`7fff`/`03ff`; empty background is `0000`. VDP1 patterns carry opacity
bit15; copied 320×224 RGB555 words have bit15 clear and a640-byte row stride.
Shapes carry all states; there is no guest text.

The distinct 32-byte big-endian record at `0x06020400` contains eight32-bit words:
magic `56534747`, layout1, cell, collected mask, count, won, prior relevant input
bits and completed-sample counter. Initial state is `(1,0,0,0)`; ending is
`(3,13,3,1)`. Start resets the sample counter while preserving held-edge history.
Frame identity advances once per successful graphics transaction, independently
of sample counter and elapsed ticks; stable polls publish nothing.

Build and run using the existing offline GNU tools:

```sh
cmake -S . -B build/graphics-headless -DVS_ENABLE_APPKIT=OFF -DCMAKE_BUILD_TYPE=Debug
cmake --build build/graphics-headless --target original_graphics_game_contract
ctest --test-dir build/graphics-headless -N --fixture-exclude-any '.*' -R '^original_graphics_game(_contract)?$'
ctest --test-dir build/graphics-headless --output-on-failure --no-tests=error --fixture-exclude-any '.*' -R '^original_graphics_game(_contract)?$'
```

`original_graphics_game_fixture` assembles and links twice, checks ELF/layout,
opcode forms, source/linker/product identities and repeat equality, and runs
admission controls. The direct public C consumer takes `--fixture path`; it
includes only public core headers and standard system headers, and can be copied
into the Phase14 installed route. Optional `--capture-dir directory` requires an
existing directory. The process runner creates that directory for its one correct
child observation. It reuses the existing standard-library bounded process and
validation helpers; no installed fixture or native host is launched here.

Inputs begin at the fixed absolute tick2097152 and each of49 named checkpoints
ends524288 ticks later: the main run ends27787264. Each public call requests
at most4096 ticks and checks device work against consumed ticks. Fresh regular
4096 and repeating1/17/997/4096/211 partitions compare all semantic bytes,
143360 frame bytes, identity and accumulated work at every equal boundary.
The independent literal schedule includes held/released inputs, wrong-cell A,
bounds/opposing directions, duplicate collection, move-before-A, all counts,
win lock and Start priority/replay. Plus/diamond masks and transparent corners
are checked separately from full-frame equality.

Drawing waits on EDSR. Erase covers320×224=71680 pixels; erase and composition
each wait23894 iterations of a three-instruction loop, or71682 ticks plus finite
setup overhead. These are separate stage bounds, rather than a maximum-transaction
delay at every stage. Regular observations first see erase at356352, composition
at430080 and initial ready at499712; the largest observed action-to-publication
upper bound is151552 ticks, below the fixed cadence. These observations are
quantized by at most4095 ticks and establish software timing only. The manifest
measurements are independently pinned by admission and compared with real public
counter/timestamp observations by the process validator.

A separate input is scheduled at460000 while initial composition is pending;
later state confirms guest collection. Reset and reload during composition cancel
pending work and output availability; fresh execution reproduces initial and
ending frames. Those separate lifecycle checks consume at most16977216 ticks;
combined with both main partitions the successful consumer is bounded by72551744
ticks. Before first publication the copy API is NOT_READY, and sampled pending
draw/erase/composition stages retain the prior completed bytes and identity.
The independent engine/diagnostic tests cover faults, copy canaries, opaque black,
overlap, live sampling and numerical limits.

`original_graphics_game_contract` also verifies actual wrong-semantic, wrong-pixel,
missing-before-publication, short-destination, malformed-observation, no-input and
unsupported-profile failures. Timeout, crash, bounded-output, launch, JSON and
reaping controls cannot aggregate into success. Selected children have a10-second
deadline and64KiB per output stream; CTest bounds the whole validator at30seconds.
Actual successful-child and validator durations are retained in ignored evidence.

The successful observation writes `initial`, `win` and `replay` `.rgb555` files
under `build/graphics-headless/evidence/original-four-cell-graphics`, with matching
`.json` state/tick/identity records and `evidence.json`. Each raw payload is the
actual public copy,143360 bytes. Initial and replay bytes match while win differs
and identity progresses. Standard-library PNG previews derive only from those
actual bytes, using low-five-bit red, then green, then blue. They add no independent
hardware evidence. Native/background and installed acceptance belong to Phase14;
hardware, scanout, cycle accuracy, normal boot, audio and broader compatibility
remain unqualified.

Phase 17 forks this guest into a separate audible fixture with guest-owned cues
on profile 5; see [Original audible four-cell game](original-audio-game.md).
This fixture, its manifest and its profile-4 pins are unchanged.
