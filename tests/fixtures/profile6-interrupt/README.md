# Profile 6 interrupt guest fixture

Original, rights-cleared SH-2 assembly authored for Phase 27. It contains no
protected asset, no third-party guest program and no copied SDK material. The
fixture is a software-model observation of the profile-6 synthetic raster and
SCU interrupt path; it is not Saturn hardware evidence.

## Files

- `program.s` — the original GNU-assembled guest.
- `expected.json` — the pinned ELF layout, 17 result words, final CPU state,
  work-query counters and the public-runner fragment.

`scripts/build_sh2_kernels.py --verify-profile6-interrupt` assembles the guest
with the already-pinned `sh-elf` toolchain, checks `elf32-sh`/`sh2`/entry and
the section/symbol layout against `expected.json`, builds twice and requires
byte-identical images, then runs the public C contract on the image.

## Memory map

| Item | Address |
|------|---------|
| Image / entry (`_start`) | `0x06004000` |
| VBR / vector table (vectors `0x40`–`0x43`) | `0x06004100` / `0x06004200` |
| Handler code | `0x06004300` and later |
| Result block (17 words) | `0x06020000` |
| Stack top | `0x06100000` |

The vector table maps VBlank-IN `0x40` (level 15), VBlank-OUT `0x41` (level
14), HBlank-IN `0x42` (level 13) and Timer 0 `0x43` (level 12) to the four
handlers.

## Register-window writes

The guest writes only the admitted SCU window registers as longwords:

| Address | Register | Value | Meaning |
|---------|----------|-------|---------|
| `0x25FE00A0` | IMS | `0x0000BFF1` | VBlank-IN masked; VBlank-OUT, HBlank-IN and Timer 0 enabled. Only the low nibble is writable: `(value & 0xFFFFFFF0) == 0x0000BFF0`. |
| `0x25FE0090` | T0C | `101` | Timer 0 fires at line 100 because the counter increments before the compare. |
| `0x25FE0098` | T1MD | `1` | Timer 0 enable (`TENB`). |

The IMS write is staged: `src/scu.c` commits it at the next tick boundary and
clears enabled pending bits. The tick-0 VBlank-OUT is therefore raised but
dropped, which is why `raised[VBlank-OUT]` is 3 while `accepted[VBlank-OUT]`
is 2.

## Counter derivation

The synthetic raster is 263 lines of 1024 ticks; HBlank-IN is at line tick
768 and VBlank-OUT is at phase 0.

- HBlank-IN: 263 per frame × 2 frames = **526** accepted.
- VBlank-OUT: phase 0 at ticks 269312 and 538624 = **2** accepted. The guest
  sets the done word on the second one.
- Timer 0 (`T0C = 101`): line 100 HBlank at tick `100 × 1024 + 768 = 103168`,
  and again one frame later at 372480 = **2** accepted.

At the Timer 0 tick, HBlank-IN (level 13) is accepted first and Timer 0
(level 12) remains pending. The HBlank handler runs at SR level 13, so Timer 0
stays ineligible until the handler's `RTE` restores SR 0; Timer 0 is then
accepted and its handler writes the distinct Timer marker. The guest completes
on frame 2, writes the completion marker, sets SR to `0xF0` (I3-I0 = 15) and
executes a terminal `SLEEP`, which stops under the existing
`WAITING_FOR_INTERRUPT` reason.

## Public-runner fragment

`expected.json.runner` pins a sub-200000-tick fragment:
`virtuasaturn-sh2-run --image program.bin --ticks 103186 --memory 0x06020000:16`.
Timer 0 is accepted at tick 103178 after the HBlank handler's `RTE`; the
handler's marker store is its seventh instruction, executed at tick 103185.
The fragment therefore reads `hblank_count = 101`, `vblank_out_count = 0`,
`timer0_count = 1`, `completion_marker = 0`.

## Evidence boundary

All counters, ticks and final CPU fields are software-model observations made
through the public API. They are not Saturn hardware observations and carry no
hardware-timing qualification.
