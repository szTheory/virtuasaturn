# Original shared interaction fixture

`program.s` is an original annotated straight-line SH-2 listing. `encode.py`
accepts only unsigned `.word`, `.long` and forward aligned `.org` directives,
validates all values/overlap/bounds before writing, and generates exactly 152
big-endian bytes. It refuses source/output aliases (including symbolic/hard
links) and atomically replaces a distinct output after validation. No external
assembler, package, firmware or SDK is used.

```sh
python3 tests/fixtures/shared-interaction/encode.py --output build/native/fixtures/shared-interaction/program.bin
build/native/virtuasaturn-headless --interaction build/native/fixtures/shared-interaction/program.bin
python3 tests/interaction_record.py --runner build/native/virtuasaturn-headless --fixture build/native/fixtures/shared-interaction/program.bin
```

The pinned [manifest](manifest.json) records source, encoder and image SHA-256,
original source revision, recipe/Python version, entries, reviewed words,
independent result literals, input/SCU schedules, prerequisites and rights.
The harness separately pins the manifest digest and rebuilds in two fresh
temporary directories. It does not import the encoder's expectations.

Master stores `0x7fff8001` in WorkRAM-H at synthetic timestamp 2; the transfer
reads that actual guest memory at timestamp 3 and writes VDP1 VRAM. Slave
MOV.W loads yield `0x00007fff` and `0xffff8001`, stored at 516/520. A timestamp
12 input event is applied before the same-time guest read, storing 5 at 524.
Master's 7 at 512 is later copied by slave to 528. Both contexts wait after
20 timestamps, 27 instruction attempts and one transfer. These results are
independent literals justified by the listing, not extracted expectations.

The [Renesas manual](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696)
§6.1.33 documents sign-extending MOV.W and §6.1.34 documents PC-relative MOV.L
with the architectural PC four bytes after the current instruction. The
[SCU manual](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf) §2.1,
[Sega FAQ](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/prog/p07_10.htm)
and [VDP1 memory map](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p02_10.htm)
support the chosen WorkRAM-H to VDP1 VRAM route. The timestamp schedule,
atomic copy, bounded windows and logical latch are project diagnostic policy.
There is no SCU MMIO, SMPC protocol, bus arbitration, hardware timing,
interrupt resume, raw A/V, rendering or boot qualification here.

Source and encoder are original project work authorized for local execution.
The project license, first publication and public redistribution remain
undecided; this record is not a redistribution grant. Generated images stay
in the ignored build tree. No protected assets are admitted.
