# Phase 11: VDP1 Lifecycle Admission Research

**Scope:** GPROF-01/02/03 support; source-backed register and pixel admission for Phases 12–13.
**Confidence:** MEDIUM — Sega manuals are primary technical documents in archival mirrors; this is not hardware observation.

## Recommendation

Admit a narrow normal-mode, 16-bit RGB sprite profile with manual buffer control, explicit draw start, separate erase and change requests, and atomic publication only after completed drawing. Name all synthetic boundaries and work quotas in the public profile. Treat sequencing below as emulator policy where it maps hardware field/frame events to synthetic guest time. Preserve v1.1 behavior; use a new named profile if this alters profile-3 behavior. [POLICY; source controls: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_12.htm and https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_13.htm]

## Register admission

| Register | Sega manual fact | Recommended admitted behavior |
|---|---|---|
| TVMR @ 100000 | 16-bit write-only; reset value undefined. TVM=000 is normal, 16 bpp, 512×256 framebuffer, with 320/352-wide NTSC/PAL display modes; VBE is bit 3. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_11.htm] | Accept only TVM=000, VBE=0, unused bits zero. Do not infer region or video timing from this synthetic mode. |
| FBCR @ 100002 | 16-bit write-only; FCM bit 1, FCT bit 0. VBE=0/FCM=1/FCT=0 requests manual erase next field; VBE=0/FCM=1/FCT=1 requests manual change next field. Erase and change are separate and the manual says to request them successively. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_12.htm] | Admit only 0002 (erase) and 0003 (change); reject prohibited combinations and VBE=1 erase-and-change. Apply at named synthetic boundaries. |
| PTMR @ 100004 | 16-bit write-only; PT=00 idles, PT=01 starts when written, PT=10 starts with frame switching, PT=11 prohibited; reset is 00. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_13.htm] | Admit idle 00 and explicit start 01 only. |
| EWDR/EWLR/EWRR @ 100006/8/A | Write-only 16-bit erase fill and rectangle. In 16-bpp mode X coordinates use 8-pixel units; X3 represents register-value×8−1. Reset contents are undefined. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_14.htm] | Admit bounded, in-range rectangles only. Full 512×256 erase: EWDR=0000, EWLR=(X1=0,Y1=0), EWRR=(X3 field=64,Y3=255). |
| EDSR @ 100010 | Read-only word: CEF bit 1 reports current-frame end-bit fetch; BEF bit 0 reports the prior-frame end-bit fetch. The manual says fetching the drawing-end command sets CEF and terminates drawing. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p08_10.htm and https://antime.kapsi.fi/sega/files/ST-013-R3-061694.pdf] | Expose only CEF/BEF. Synthetic policy: reset both to 0; CMDCTRL end sets CEF; next accepted list start moves CEF to BEF and clears CEF. |

## Synthetic start → erase/draw → completed switch

1. On reset/load, initialize both VDP1 buffers to transparent 0000 and label one display/front, the other drawing/back. This deterministic initialization is profile policy; the manual says key write-only configuration is undefined after reset. [CITED: VDP1 §§4.1–4.4, URLs above]
2. The guest writes a sequential command list and PTMR=01. PTMR=00 does no drawing. Process admitted commands only into the back buffer; charge command, source-read, pixel-write, and erase work against explicit finite profile limits. Do not publish in-flight pixels.
3. The command end marker completes drawing and sets synthetic CEF=1. Then accept FBCR=0002 and apply the configured erase rectangle/fill to the current front buffer at the next synthetic boundary. Keep the last published host frame unchanged during this intermediate state.
4. After erase completion, accept FBCR=0003 at the following synthetic boundary. Swap front/back ownership and atomically compose/publish the completed new front with NBG0. The cleared former front is now the next back buffer. Reject or fault an early change, duplicate pending request, unsupported register value, or limit exhaustion without publishing or advancing frame identity.

The hardware manual documents the separate erase/change ownership sequence and that drawing targets the back side until change; synthetic boundaries, reset initialization, CEF latch timing, fault policy, quotas, and publication atomicity are VirtuaSaturn policy, not Saturn timing claims. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_12.htm]

## Normal RGB sprite and compositor tuple

- Admit only fixed normal sprite commands (CMDCTRL END=0, Comm=0000), sequential JP=000, CMDPMOD color mode 5, ECD=0, SPD=0, and no flip/shrink/color-calculation features. CMDCTRL END=1 is the command-list terminator; reject links, branches, other command types and nonzero unused fields. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_10.htm and https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_34.htm]
- Mode-5 source words: 0000 is transparent; 0001–7FFE are prohibited; 7FFF is the end code; 8000–FFFF are RGB. With ECD=0, a second 7FFF read ends that horizontal row and is itself transparent. SPD=0 keeps 0000 transparent. 8000 is opaque RGB black, not transparent. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_34.htm and https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_36.htm]
- Admit SPCTL @ 1800E0 with SPCCCS=00, SPCCN=0, SPCLMD=1 (mixed palette/RGB), SPWINEN=0, SPTYPE=0; set CCCTL.SPCCEN=0 @ 1800EC, S0PRIN=2 in PRISA @ 1800F0, and N0PRIN=1 in PRINA @ 1800F8, with other layers inactive. RGB sprite data selects sprite register 0 and carries no per-pixel priority bits; VDP2 compares sprite/background priority numbers. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_10.htm, https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_20.htm, https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p15_30.htm]

## Independent literal vectors

| Case | Input | Expected observation |
|---|---|---|
| Idle / incomplete / complete | PTMR=00; then PTMR=01 with no END; then list ending in CMDCTRL END=1 | Idle does not draw. Incomplete back-buffer work never changes published pixels/identity. END sets CEF and permits, but does not itself perform, erase or swap. |
| Transparency versus black | NBG0 pixel B=4210; sprite row [8000,0000] | VDP1 surface contains opaque black at x0 and transparent at x1; composed result is [black, B]. Compare literal pixels, not only hashes. |
| Pattern end code | ECD=0, SPD=0; row [801F,7FFF,0000,7FFF,83E0] | x0 is RGB red; x1–x4 reveal B: both end codes are transparent and the second terminates row drawing before 83E0. |
| Buffer lifecycle | Draw a visibly distinct back-buffer pixel; request erase then change | Before END and before change, published frame and identity stay fixed. After accepted erase + completed change, the new front pixel appears once; next draw targets the cleared former front. |

## Rejected shortcut and pitfalls

- Reject unconditional scratch-clear/redraw at publication: it hides guest erase/start/ownership semantics. Reject automatic PTMR/one-cycle FBCR as the admitted mode: it binds work to frame switching and weakens the explicit completion gate. The manual documents both modes; this profile deliberately selects explicit/manual controls. [CITED: VDP1 §§4.2–4.4 URLs above]
- Do not conflate the pattern end code 7FFF with CMDCTRL END. Do not mask bit 15 before testing 0000 transparency: 8000 is opaque black. Do not allow ECD=0 with SPD=1; Sega warns against that combination. [CITED: https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_34.htm]
- VDP1 command order overwrites earlier pixels in the same framebuffer; add a literal overlap vector if multiple sprites are admitted. [CITED: https://www.infochunk.com/saturn/segahtml_en/faq/sbl/p01_10.htm]
- Unmodeled: physical VBlank/HBlank ordering, interrupts, draw-cycle timing, arbitration, and unusual TV modes. Keep them out of this synthetic profile; revisit only if a later requirement needs them.

## Sources

- Sega VDP1 User's Manual, archival HTML: [TVMR](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_11.htm), [FBCR](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_12.htm), [PTMR](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_13.htm), [erase](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p04_14.htm), [command table](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_10.htm), [ECD](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_34.htm), [RGB mode](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p06_36.htm), [status quick reference](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p08_10.htm).
- Sega VDP2 User's Manual, archival HTML: [sprite data](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_10.htm), [priority](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_20.htm), [register fields](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p15_30.htm).
- These are archival copies of Sega documents, not Sega-hosted current specifications or rights grants. No protected source, code, or asset was copied.
