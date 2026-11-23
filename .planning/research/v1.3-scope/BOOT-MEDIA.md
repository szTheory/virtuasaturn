# v1.3 candidate route: BOOT & MEDIA (toward normal Saturn boot)

**Researched:** 2026-11-23 | **Overall confidence:** MEDIUM | Not an approved scope.
Tags: **[SF]** source fact read in the cited document, **[PO]** project observation (repo state, not re-run), **[INF]** inference/recommendation, **[UNK]** unknown.
No build/test was run and no cache was written. The Sega documents below carry confidentiality/reproduction notices already known to AUTONOMY.md (ST-162's cover reads "SEGA Confidential"); facts only, nothing reproduced.

## Verdict
A rights-cleared slice exists, but it is a **project-defined open HLE boot**, not "normal Saturn boot". [INF] The retail path needs protected firmware plus Sega security-code objects. The guest-visible CD-block wire protocol has **no primary-source oracle I could reach**, so its verification is mostly self-consistency. Recommendation: do not make this the whole of v1.3. If chosen, scope Tier 0 (Phases 15-16), optionally Tier 1 (Phase 17), and label the result an "open boot profile".

## 1. Smallest rights-cleared slice and owner-blocked items
**Blocked by existing owner stops (no new decision needed to keep them, but each is a hard wall to "normal boot"):**
- Retail boot ROM/BIOS. [SF] Boot flow (Fig 4.1): logo, SYSTEM ID check, security-code check, IP load, security/area code run, SYS_INIT, 1st-READ file, AIP.
- Sega security-code and area-code objects. [SF] Sega supplies SYS_SEC/SYS_AREx "used unchanged"; a disc without the correct code "is not recognized as a Saturn CD". [INF] An original IP.BIN cannot satisfy a retail BIOS without SDK material. SYS_INIT.OBJ is probably Sega-supplied too.
- CD-block firmware ROM (needed for any low-level CD-block CPU emulation), retail discs, saves, hardware measurement.
- [INF] Retail titles also rely on BIOS-resident services. [SF] The Backup Library is "stored compressed in BOOT ROM" and BUP_Init needs it.

**Owner scope calls (not stops):** (a) may the CR1-CR4/register layout be cross-checked against other emulators' documented behavior (facts only, no code)? (b) may original fixtures contain the documented hardware-ID string "SEGA SEGA SATURN" (interoperability identifier; trademark-adjacent; no legal conclusion)?

**Lawful tiers (original authored content only):**
- **Tier 0 (minimum):** original authored 2048-byte-sector disc image generator, host-side validator, SMPC INTBACK status with area code, and an open-boot HLE that copies a validated IP from disc sectors into RAM and starts the master SH-2. Security/area code groups are explicitly not validated.
- **Tier 1:** a guest-visible CD-block HLE subset: HIRQ/CMOK/DRDY handshake, status, raw sector read through the data FIFO. No file system.
- **Tier 2 (defer):** CD-block file-system commands, CUE/BIN raw 2352, CD-DA/XA, MPEG, multisession.

## 2. Testable outcomes, oracles, phase sequence
| ID | Outcome | Independent oracle | Ph |
|---|---|---|---|
| DISC-01 | Original generator emits a cooked-2048 disc (system area, ISO9660 volume descriptor/path table/dirs/files) within 256 sectors, with provenance | Independent ISO9660 reader (dev-only: `hdiutil`/pycdlib/xorriso, never shipped) lists the same paths/sizes/bytes as a literal manifest; ECMA-119 field literals | 15 |
| DISC-02 | Malformed/adversarial discs (no CD001, looping or overlapping directory chains, extent past end, length overflow) are refused typed, mutation-free, bounded in work and memory | Seeded corpus, pre/post state equality, ASan/UBSan, asserted step/alloc caps | 15 |
| AREA-01 | Profile admits one area (1 J, 2 Asia NTSC, 4 N. America, C Europe PAL), separate from NTSC/PAL timing; guest INTBACK status read returns it in OREG9; reserved codes refused | SMPC table literals [SF]; guest-stored OREG bytes | 16 |
| BOOT-01 | Open boot checks system ID, area symbol vs profile, IP SIZE (0x1000-0x8000, longword), IP within disc; copies IP; starts master; any failure leaves the machine unchanged | Disc-format tables [SF]; original IP guest writes a marker; one negative disc per field | 16 |
| BOOT-02 | Profile queries state honestly: open IP, no retail IPL/security code/BIOS services | profile_contract-style checks [PO] | 16 |
| CDB-01 | Guest handshake via HIRQ/CMOK/DRDY/CSCT, status+report, bad-command rejection, fixed synthetic latency | ST-38 flag semantics [SF]; **no independent wire-level oracle** | 17 |
| CDB-02 | Raw sector read by FAD equals disc bytes under whole and uneven advances; eject/replace sets DCHG and invalidates in-flight reads | Literal sector pattern; chunk invariance; existing stale-ticket controls [PO] | 17 |
| SAVE-02 | Host-owned 32 KiB internal backup image: positive import/export round trip, mutation-free malformed/size refusals, guest raw window | Round-trip literal bytes; ST-097 region literal [SF]; no format-compatibility claim | 18 |
| GQUAL-05 | Installed/relocated consumer reproduces disc, boot, CD and save results | Existing installed harness [PO] | 18 |

**Sequence [INF]:**
1. **15 Disc admission + authored boot-disc fixture.** Host-side first because it is pure data with a strong independent oracle and bounds the attack surface before any guest-visible device exists. Avoids pitfall: parser inside the machine.
2. **16 Area/system status + open-boot (profile 5).** Extends the existing SMPC device; defines project policy for BIOS-set entry state, which is undocumented in reached sources.
3. **17 CD-block HLE, raw sector read.** Needs a prior deep-research plan (see 3). Droppable without invalidating 15-16.
4. **18 Backup memory + installed qualification.** Reuses the existing refusal contract and installed route.

Research flags: 15 standard (public ECMA-119); 16 moderate; 17 deep research; 18 moderate (backup RAM addressing).

## 3. Prerequisites and unknowns
- **CD-block protocol size.** [SF] ST-38 Table 8.1 lists 54 library functions in 9 groups (common 10, drive 3, subcode 2, CD-ROM device 3, selector 9, buffer info 7, buffer I/O 8, file system 6, register access 6). [INF] A raw-read HLE subset is roughly 10-14 of them; the file-system subset adds 6 plus work-selector rules.
- **Register level.** [SF] ST-38 §3.2 lists five 16-bit registers (data FIFO, data status, HIRQREQ, HIRQMSK, MPEG RGB), HIRQ bits (CMOK, DRDY, CSCT, BFUL, PEND, DCHG, MPEG; later revision adds ESEL, EHST, ECPY, EFLS, SCDQ, MPED, MPCM, MPST, init 0BC1H), and a 1-byte status + 7-byte report. It gives **no CR1-CR4 packing, command codes or offsets**; the library hides them. [SF] ST-097 Fig 1.3 puts A-Bus CS2 at 0x05800000 (1 MiB); [INF] the CD block sits there. [UNK] Offsets and packing exist only in non-authoritative sources (e.g. MAME `stvcd.cpp`, LGPL; cross-check only).
- **Selector/buffer.** [SF] Fixed 2352-byte managed sectors; host effective length 2048-2352; connector/aperture/partition model. [UNK] Selector count and total buffer sectors were not stated in the pages reached; the profile must define limits.
- **SH-1.** [SF] Sega's overview calls it a "sub CPU" with 512 KiB buffer RAM and 64 KiB ROM; it does not name the SH-1. [INF] Its firmware is protected, so only HLE is lawful: no SH-1 instruction work, and no hardware-accurate claim.
- **Boot sequence.** [SF] IP is 2-16 sectors; IP SIZE at 0xE0; STACK-M/S at 0xE8/0xEC (0 = defaults 0x06001000-1FFF / 0x06000E00-0FFF); area symbol at 0x40; match required among symbol, system-ID symbol and area code. [INF] IP load address 0x06002000 (from the 1st-READ range "6002000H+IPSIZE"). [UNK] Register/VBR/SCU/VDP state at AIP entry; verify in the Boot ROM manual §1.3 before specifying.
- **ISO/CUE attack surface.** ECMA-119 is public and parseable in bounded loops; CUE has no authoritative spec. [INF] Tier 0 accepts only a host-validated cooked-2048 image and no CUE. [SF] The CD block treats the disc as ISO9660 only if "CD001", volume descriptor at FAD 166, 256-entry file table (254 usable). Multisession is "Not documented" in ST-38.
- **Media seam.** [PO] The current channel is host-pull request/supply/read, 4 tracks x 256 sectors, no guest device. Guest CD needs preloaded bounded image copy or an async NOT_READY protocol; choose before API freeze (deterministic core cannot block on host I/O).
- **Backup.** [SF] Internal backup RAM is 32K; ST-097 maps a 64 KiB Backup-RAM region at 0x00180000. [UNK] Byte-wide/odd-address behavior and the on-device layout (not in reached pages).

## 4. Rights, dependency, cost risks
- Rights [SF/INF]: the documents are confidential-marked archive copies of mixed provenance (ST-162 copy shows its PDF protection was stripped); any new register-level source needs a provenance row. Fixtures embed no Sega object. "Open boot" must never be described as retail/IPL/security compatible.
- Dependencies: none required. Optional dev-only ISO oracle (xorriso is GPL; prefer zero-install `hdiutil` or a pinned pure-Python reader); never in the core.
- Cost [INF]: all devices live in one `src/core.c` (1606 lines [PO]); CD block + boot + backup likely forces a module split first. CD-block HLE is open-ended (selectors, subcode, CD-DA, MPEG) and each added command widens an unoracled surface.
- Common-cause risk: the guest and the HLE would both be written from the same non-authoritative register facts, so passing tests would not independently confirm Saturn behavior.

## 5. Strongest argument AGAINST choosing this now
It spends a milestone on the one area where the project's "independently verified" core value is weakest. No retail disc, BIOS or security object means the boot path is self-referential: real software never uses an open IP, depends on BIOS services and BIOS-set state, and the CD-block wire protocol cannot be checked against anything but another emulator. A user gains no new runnable software. Audio (SCSP) or timing, ranked next in the v1.2 routes, have primary-document oracles and widen original playable content. Disc-first also risks media-API churn: guest-visible CD may force replacing the shipped host-pull channel and its installed-consumer evidence. **Change triggers:** owner supplies lawful firmware/discs, or a primary register-level CD-block spec is located and added to the source inventory.
[INF] Cheap hedge: Tier 0 (Phases 15-16) is mostly host-side, strongly oracled, and could be a half-milestone paired with another route.

## 6. Ratings (1-5; risk 5 = highest) and confidence
| Dimension | Rating | Note |
|---|---|---|
| User value | 2 | Architectural front door (disc, area, save plumbing); no new software runs |
| Verifiability | 2 | Disc/area/boot slices ~4; CD-block wire protocol ~1 |
| Risk | 4 | Rights walls, oracle gap, scope creep, core.c growth |
| Architecture fit | 3 | Fits profile/refusal/media-seam discipline; guest-visible async device and monolith strain it |

Confidence: HIGH on tagged source facts (ST-38, ST-97 Fig 1.3, ST-162 cover, and archive HTML pages read directly); MEDIUM-LOW on effort/phase sizing; LOW on register-level CD behavior.

## Sources
- Disc/boot spec (system area, IP, security/area code, flow): https://www.infochunk.com/saturn/segahtml_en/prgg/sofg/disc/hon/p04_10.htm ; format: .../disc/hon/p01_10.htm ; Boot ROM manual: .../sofg/boot/index.htm
- CD communication interface (library-level): https://www.infochunk.com/saturn/segahtml_en/prgg/sysg/cdif/index.htm (§3, §5, §6, §8.1) and scan ST-38-R1-121093 https://www.segaretro.org/images/7/78/External_Specifications_-_Saturn_CD_Communication_Interface.pdf (pp 4-6 viewed)
- CD subsystem overview: https://www.infochunk.com/saturn/segahtml_en/hard/intr/hon/p03_60.htm ; SMPC INTBACK/area code: .../hard/smpc/hon/p02_40.htm ; Backup Library: .../prgg/sysg/bkup/hon/p01_10.htm
- SCU manual ST-097-R5 Fig 1.3 (memory map): https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf ; ST-162 cover: https://antime.kapsi.fi/sega/files/ST-162-062094.pdf
- ECMA-119: https://ecma-international.org/publications-and-standards/standards/ecma-119 ; cross-check only: PseudoSaturn (GPL-2.0, not a BIOS) https://github.com/cyberwarriorx/pseudosaturn ; MAME stvcd.cpp (LGPL, register map only)
- Project: .planning/research/v1.2-scope/ROUTES.md, 04-MEDIA-RESEARCH.md, docs/api-contract.md, include/virtuasaturn/core.h
