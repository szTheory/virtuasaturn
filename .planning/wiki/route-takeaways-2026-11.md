# Route research takeaways (v1.3 scoping, 2026-11-23)

Distilled from four researcher reports in [../research/v1.3-scope/](../research/v1.3-scope/). Pages were read through summarizing fetch tools, so register fields, figures and bit diagrams often did not come through. Re-read primary documents at phase research. Archived Sega manuals are cited, never reproduced; several carry confidentiality notices (facts only).

## Cross-cutting
- [O] Time is one tick per attempted SH-2 dispatch, not cycles. Audio cadence, video publication and any future DMA all inherit this unqualified clock; all four reports flag it as the main reason to do fidelity work soon.
- [O] `core.c` is a single ~1600-line translation unit with one `vs_instance` struct; new devices (SCSP) want their own translation units.
- [O] Canonical check budget is tight: native 37.7 s, sanitizer 50.4 s against a 58 s bound after v1.2. New fixtures need consolidation, not a raised bound.
- [I] Every route has a tension between foundation value and user-visible value; none dominates. Owner chose visible first.

## Audio (selected)
- [I] 68K is not needed for a PCM slice: slots, EG and mixer are SCSP blocks; confirm with the 68K held in reset in Phase 15. Retail-style audio needs a 68K driver later.
- [S] Main side reaches sound RAM at 0x25A00000 and registers at 0x25B00000; 512 KB RAM, 32 slots. [U] Word-only vs word/long access conflict between manual pages p03_10 and p01_10; behavior before the post-reset 0x0200 write to 0x25B00400.
- [U] Gap: fetched HTML omits the pitch formula, EG rate tables, DISDL/DIPAN steps and interpolation arithmetic; claims stay at relative gain, period, loop position, silence unless the scanned figures are read (AUD-15).
- [S, search-derived] SMPC SNDON=06h, SNDOFF=07h.
- [I] Host audio: offline rendering for automated runs; live speaker playback owner-optional; core handle stays single-threaded.

## Graphics breadth
- [I] Best slice is indexed-color: VDP2 CRAM + VDP1 4/8bpp color banks + list control. Palette sprites change profile 4's documented fault on non-RGB sprite words, so use a new profile with a preservation table.
- [U] No pixel-exact rule for scaled/distorted sprites, polygons, lines (VDP1 sections 7.5-7.7) and no blend arithmetic/rounding (VDP2 section 12.1) in the archived pages; excluded until an oracle exists.
- [S] Manual worked example: bank 1230H + pixel DH = 123DH. [U] tie order at equal priority; which corner stays fixed on flip.

## Machine fidelity
- [O] `step_cpu` handles about 25 opcode forms; BT/S, BF/S, JMP, BRAF, BSRF, RTE refused; no exceptions; SLEEP terminal; SCU exists only as a host-scheduled 4-byte copy (profile 2); the AppKit host treats any non-budget stop as failure.
- [I] Oracles: 65,536-word decode sweep against the pinned `objdump -m sh2`; SCU manual vector/level table, DMA start-factor table and Timer 0 rule; SH-2 clock frequencies. Timing has no hardware oracle, so claim a documented model only.
- [S] Cross-check limits: GDB sim/sh is GPLv3 and models SH-3 style RTE; SingleStepTests covers SH-4 only; no open SH-2 conformance suite found. Not read: SH7604 hardware manual exception vectors and delay-slot/interrupt interaction (do at phase research).

## Boot & media
- [S] Retail boot needs the protected BIOS plus Sega-supplied security-code and area-code objects "used unchanged"; backup library lives in boot ROM. Area-code table (1, 2, 4, C) is in the SMPC manual.
- [I] Lawful tiers: 0) authored 2048-byte-sector disc generator + validator + area code in INTBACK + open HLE boot; 1) guest-visible raw sector reads; 2) file-system commands, CUE/BIN, CD-DA/XA.
- [U] CD-block register packing (CR1-CR4), command codes and offsets are absent from the documents reached; no independent wire-level oracle. CD-block CPU firmware is protected, so only HLE is lawful.
- [D pending] Owner calls: may other emulators' register facts be used as cross-check; may fixtures contain the "SEGA SEGA SATURN" hardware-ID string.

Provenance: AUDIO.md, GRAPHICS.md, FIDELITY.md, BOOT-MEDIA.md (researcher reports, 2026-11-23, MEDIUM confidence each); repo observations are the researchers' reads, nothing built or run in this session.
