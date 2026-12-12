/* Original, rights-cleared profile-9 command-list and priority guest
 * (Phase 48, plan 48-01).
 *
 * The guest clears VDP1 command VRAM and VDP2 VRAM, writes the pinned profile-9
 * tile+priority tuple, four colour-RAM entries, one 4bpp character cell (word 0
 * = 0x1203, dots 0..3 = 1,2,0,3), one PNT cell (cell 16 -> character 0x100), one
 * 8x1 indexed sprite source (codes 1,0,1,1), and then publishes six isolated
 * scenes through FBCR 1 -> 2 -> 3 with the EDSR bit-1 poll and a bounded
 * composition wait:
 *   0 command-list control: jump next (000), skip-next (100), jump assign (001)
 *     through CMDLINK, skip-assign (101) through CMDLINK, END (0x8000).
 *   1 priority register selection, SPTYPE 0 (PR1-PR0 bits 15-14).
 *   2 priority register selection, SPTYPE 1 (PR2-PR0 bits 15-13).
 *   3 per-pixel comparison: the larger priority wins.
 *   4 per-pixel comparison: an equal priority gives the sprite the tie.
 *   5 per-pixel comparison: priority 0 is transparent (both layers publish 0).
 * A seventh negative scene writes a jump-call record (JP=2) and triggers FETCH;
 * the machine stops with VS_GUEST_FAULT_GRAPHICS_COMMAND.  Jump call/return and
 * skip-call/skip-return (JP=2,3,6,7) are out of profile 9 and are refused, never
 * exercised.
 *
 * Every register value and pixel literal is project-authored from the frozen
 * Phase 38 gate record (38-GATE.md rows 1-17); this is a software-model
 * observation, not Saturn hardware evidence.  The guest writes constants only
 * and computes no expected pixel: every expected value lives in the C contract
 * and the fixture manifest with the rule that implies it.  The image is never
 * committed; the builder regenerates it under build/.
 */
	.section .text
	.balign 4
	.global _start
	.type _start,@function

	/* Load a 32-bit literal through a PC-relative pool, then branch over it. */
	.macro immediate reg,value
	.balign 4
	mov.l 991f,\reg
	bra 992f
	nop
	nop
991:	.long \value
992:
	.endm

	/* Word store of a 32-bit literal to a 32-bit address. */
	.macro write_word address,value
	immediate r1,\address
	immediate r0,\value
	mov.w r0,@r1
	.endm

	/* Clear 0x200 bytes of VDP1 command VRAM (128 longwords).  r2 is the
	 * zero register for the bounded waits and is never clobbered. */
	.macro clear_cmd
	immediate r1,0x05c00000
	immediate r3,128
	mov	#0,r4
.L_CLEAR_CMD_\@:
	mov.l	r2,@r1
	add	#4,r1
	add	#1,r4
	cmp/ge	r3,r4
	bf	.L_CLEAR_CMD_\@
	nop
	.endm

	/* FETCH, wait for EDSR bit 1, ERASE, bounded wait, trigger composition,
	 * then the composition wait.  The 27000-iteration wait outlasts the
	 * 71680-pixel composition by more than one 4096-tick observation chunk so
	 * the published frame's work info stays readable at a chunk boundary. */
	.macro scene_compose
	write_word 0x05d00004,0x0001
	immediate r1,0x05d00010
.L_DRAW_WAIT_\@:
	mov.w	@r1,r0
	tst	#2,r0
	bt	.L_DRAW_WAIT_\@
	write_word 0x05d00002,0x0002
	immediate r3,100
.L_ERASE_WAIT_\@:
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_ERASE_WAIT_\@
	nop
	write_word 0x05d00002,0x0003
	immediate r3,27000
.L_COMPOSE_WAIT_\@:
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_COMPOSE_WAIT_\@
	nop
	.endm

_start:
	immediate r15,0x06100000
	immediate r0,0x000000f0
	ldc	r0,sr

	/* Clear all 256 KiB of VDP2 VRAM: 65536 longwords.  r2 stays zero for the
	 * bounded waits below. */
	immediate r1,0x05e00000
	immediate r3,65536
	mov	#0,r2
	mov	#0,r4
.L_CLEAR_VRAM:
	mov.l	r2,@r1
	add	#4,r1
	add	#1,r4
	cmp/ge	r3,r4
	bf	.L_CLEAR_VRAM
	nop

	/* Pinned profile-9 tile tuple invariants.  SCXIN0=128 so output x 0..3
	 * samples plane x 128..131, PNT cell 16.  The per-scene priority registers
	 * (SPCTL, PRISA-PRISD, PRINA) are rewritten before each scene. */
	write_word 0x05f80000,0x8000	/* TVMD: display on */
	write_word 0x05f8000e,0x0000	/* RAMCTL: mode 0, undivided */
	write_word 0x05f80010,0x04ef	/* CYCA0L: one PN + one CG read */
	write_word 0x05f80012,0xffff	/* CYCA0U */
	write_word 0x05f80018,0xffff	/* CYCB0L */
	write_word 0x05f8001a,0xffff	/* CYCB0U */
	write_word 0x05f80020,0x0001	/* BGON: N0ON */
	write_word 0x05f80028,0x0000	/* CHCTLA: 16-colour cell */
	write_word 0x05f80030,0x8000	/* PNCN0: one word */
	write_word 0x05f8003a,0x0000	/* PLSZ: 1x1 page */
	write_word 0x05f8003c,0x0000	/* MPOFN: map offset 0 */
	write_word 0x05f80040,0x0000	/* MPABN0: plane A map 0 */
	write_word 0x05f80042,0x0000	/* MPCDN0 */
	write_word 0x05f80070,0x0080	/* SCXIN0: integer scroll 128 */
	write_word 0x05f80074,0x0000	/* SCYIN0 */
	write_word 0x05f80078,0x0001	/* ZMXIN0: zoom 1.0 */
	write_word 0x05f8007a,0x0000	/* ZMXDN0 */
	write_word 0x05f8007c,0x0001	/* ZMYIN0: zoom 1.0 */
	write_word 0x05f8007e,0x0000	/* ZMYDN0 */
	write_word 0x05f800e4,0x0000	/* CRAOFA: offset 0 */
	write_word 0x05f800ec,0x0000	/* CCCTL */

	/* CRAM through the mode-0 word window: CRAM[1]=opaque black, CRAM[2]=red,
	 * CRAM[3]=green, CRAM[17]=blue. */
	write_word 0x05f00002,0x0000	/* CRAM[1] opaque black */
	write_word 0x05f00004,0x001f	/* CRAM[2] red */
	write_word 0x05f00006,0x03e0	/* CRAM[3] green */
	write_word 0x05f00022,0x7c00	/* CRAM[17] blue */

	/* Character 0x100 word 0 = 0x1203: cell dots 0..3 = 1,2,0,3.  Remaining
	 * words stay zero (transparent).  PNT cell 16 selects character 0x100. */
	write_word 0x05e02000,0x1203	/* character 0x100, row 0 */
	write_word 0x05e00020,0x0100	/* PNT cell 16 */

	/* VDP1 sprite source at byte 0x800 (CMDSRCA 0x0100): codes 1,0,1,1. */
	write_word 0x05c00800,0x1011	/* source x=0..3 codes 1,0,1,1 */
	write_word 0x05c00802,0x0000	/* source x=4..7 transparent */

	/* Erase fill 0 and the 32x1 top-left erase window (covers every scene). */
	write_word 0x05d00006,0x0000	/* EWDR: pinned 0 */
	write_word 0x05d00008,0x0000	/* erase left/top */
	write_word 0x05d0000a,0x0800	/* erase right: 32x1 */

	/* ---- Scene 0: command-list control ------------------------------------ */
	clear_cmd
	/* record 0 (0x05c00000): jump next, draw at (0,0) */
	write_word 0x05c00000,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK: ignored */
	write_word 0x05c00004,0x0000	/* CMDPMOD: mode 0 */
	write_word 0x05c00006,0x2010	/* CMDCOLR: PR index 1, palette 1 */
	write_word 0x05c00008,0x0100	/* CMDSRCA: byte 0x800 */
	write_word 0x05c0000a,0x0101	/* CMDSIZE: 8x1 */
	write_word 0x05c0000c,0x0000	/* CMDXA */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	/* record 1 (0x05c00020): skip-next, not drawn */
	write_word 0x05c00020,0x4000	/* CMDCTRL: JP=100 skip-next */
	write_word 0x05c00022,0x0000	/* CMDLINK: ignored */
	/* record 2 (0x05c00040): jump assign to record 4, draw at (8,0) */
	write_word 0x05c00040,0x1000	/* CMDCTRL: JP=001 jump assign */
	write_word 0x05c00042,0x0010	/* CMDLINK: 0x80 -> record 4 */
	write_word 0x05c00044,0x0000	/* CMDPMOD */
	write_word 0x05c00046,0x2010	/* CMDCOLR */
	write_word 0x05c00048,0x0100	/* CMDSRCA */
	write_word 0x05c0004a,0x0101	/* CMDSIZE */
	write_word 0x05c0004c,0x0008	/* CMDXA: x=8 */
	write_word 0x05c0004e,0x0000	/* CMDYA */
	/* record 3 (0x05c00060): sequential trap, never fetched */
	write_word 0x05c00060,0x8000	/* END */
	/* record 4 (0x05c00080): skip-assign to record 6, not drawn */
	write_word 0x05c00080,0x5000	/* CMDCTRL: JP=101 skip-assign */
	write_word 0x05c00082,0x0018	/* CMDLINK: 0xc0 -> record 6 */
	/* record 5 (0x05c000a0): sequential trap, never fetched */
	write_word 0x05c000a0,0x8000	/* END */
	/* record 6 (0x05c000c0): jump next, draw at (16,0) */
	write_word 0x05c000c0,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c000c2,0x0000	/* CMDLINK */
	write_word 0x05c000c4,0x0000	/* CMDPMOD */
	write_word 0x05c000c6,0x2010	/* CMDCOLR */
	write_word 0x05c000c8,0x0100	/* CMDSRCA */
	write_word 0x05c000ca,0x0101	/* CMDSIZE */
	write_word 0x05c000cc,0x0010	/* CMDXA: x=16 */
	write_word 0x05c000ce,0x0000	/* CMDYA */
	/* record 7 (0x05c000e0): end of list */
	write_word 0x05c000e0,0x8000	/* END */
	write_word 0x05f800f8,0x0000	/* PRINA: transparent NBG0 */
	write_word 0x05f800e0,0x0001	/* SPCTL: SPTYPE 1 */
	write_word 0x05f800f0,0x0100	/* PRISA: register 1 priority 1 */
	write_word 0x05f800f2,0x0000	/* PRISB */
	write_word 0x05f800f4,0x0000	/* PRISC */
	write_word 0x05f800f6,0x0000	/* PRISD */
	scene_compose

	/* ---- Scene 1: priority SPTYPE 0 (PR1-PR0 bits 15-14) ------------------ */
	clear_cmd
	write_word 0x05c00000,0x0000	/* CMDCTRL: jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0000	/* CMDPMOD */
	write_word 0x05c00006,0xE010	/* CMDCOLR: type-0 PR index 3, palette 1 */
	write_word 0x05c00008,0x0100	/* CMDSRCA */
	write_word 0x05c0000a,0x0101	/* CMDSIZE */
	write_word 0x05c0000c,0x0000	/* CMDXA */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* END */
	write_word 0x05f800f8,0x0001	/* PRINA: priority 1 */
	write_word 0x05f800e0,0x0000	/* SPCTL: SPTYPE 0 */
	write_word 0x05f800f0,0x0000	/* PRISA */
	write_word 0x05f800f2,0x0300	/* PRISB: register 3 priority 3 */
	write_word 0x05f800f4,0x0000	/* PRISC */
	write_word 0x05f800f6,0x0000	/* PRISD */
	scene_compose

	/* ---- Scene 2: priority SPTYPE 1 (PR2-PR0 bits 15-13) ------------------ */
	clear_cmd
	write_word 0x05c00000,0x0000	/* CMDCTRL: jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0000	/* CMDPMOD */
	write_word 0x05c00006,0xE010	/* CMDCOLR: type-1 PR index 7, palette 1 */
	write_word 0x05c00008,0x0100	/* CMDSRCA */
	write_word 0x05c0000a,0x0101	/* CMDSIZE */
	write_word 0x05c0000c,0x0000	/* CMDXA */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* END */
	write_word 0x05f800f8,0x0001	/* PRINA: priority 1 */
	write_word 0x05f800e0,0x0001	/* SPCTL: SPTYPE 1 */
	write_word 0x05f800f0,0x0000	/* PRISA */
	write_word 0x05f800f2,0x0000	/* PRISB */
	write_word 0x05f800f4,0x0000	/* PRISC */
	write_word 0x05f800f6,0x0000	/* PRISD: register 7 priority 0 */
	scene_compose

	/* ---- Scene 3: comparison, the larger priority wins -------------------- */
	clear_cmd
	write_word 0x05c00000,0x0000	/* CMDCTRL: jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0000	/* CMDPMOD */
	write_word 0x05c00006,0x2010	/* CMDCOLR: PR index 1, palette 1 */
	write_word 0x05c00008,0x0100	/* CMDSRCA */
	write_word 0x05c0000a,0x0101	/* CMDSIZE */
	write_word 0x05c0000c,0x0000	/* CMDXA */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* END */
	write_word 0x05f800f8,0x0001	/* PRINA: priority 1 */
	write_word 0x05f800e0,0x0001	/* SPCTL: SPTYPE 1 */
	write_word 0x05f800f0,0x0300	/* PRISA: register 1 priority 3 */
	write_word 0x05f800f2,0x0000	/* PRISB */
	write_word 0x05f800f4,0x0000	/* PRISC */
	write_word 0x05f800f6,0x0000	/* PRISD */
	scene_compose

	/* ---- Scene 4: comparison, an equal priority gives the sprite the tie --- */
	clear_cmd
	write_word 0x05c00000,0x0000	/* CMDCTRL: jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0000	/* CMDPMOD */
	write_word 0x05c00006,0x4010	/* CMDCOLR: PR index 2, palette 1 */
	write_word 0x05c00008,0x0100	/* CMDSRCA */
	write_word 0x05c0000a,0x0101	/* CMDSIZE */
	write_word 0x05c0000c,0x0000	/* CMDXA */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* END */
	write_word 0x05f800f8,0x0002	/* PRINA: priority 2 */
	write_word 0x05f800e0,0x0001	/* SPCTL: SPTYPE 1 */
	write_word 0x05f800f0,0x0000	/* PRISA */
	write_word 0x05f800f2,0x0002	/* PRISB: register 2 priority 2 */
	write_word 0x05f800f4,0x0000	/* PRISC */
	write_word 0x05f800f6,0x0000	/* PRISD */
	scene_compose

	/* ---- Scene 5: comparison, priority 0 is transparent ------------------- */
	clear_cmd
	write_word 0x05c00000,0x0000	/* CMDCTRL: jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0000	/* CMDPMOD */
	write_word 0x05c00006,0x0010	/* CMDCOLR: PR index 0, palette 1 */
	write_word 0x05c00008,0x0100	/* CMDSRCA */
	write_word 0x05c0000a,0x0101	/* CMDSIZE */
	write_word 0x05c0000c,0x0000	/* CMDXA */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* END */
	write_word 0x05f800f8,0x0000	/* PRINA: priority 0 (transparent) */
	write_word 0x05f800e0,0x0001	/* SPCTL: SPTYPE 1 */
	write_word 0x05f800f0,0x0000	/* PRISA: register 0 priority 0 */
	write_word 0x05f800f2,0x0000	/* PRISB */
	write_word 0x05f800f4,0x0000	/* PRISC */
	write_word 0x05f800f6,0x0000	/* PRISD */
	scene_compose

	/* ---- Negative scene: jump call (JP=2) is out of profile 9 ------------- */
	clear_cmd
	write_word 0x05c00000,0x2000	/* CMDCTRL: JP=010 jump call -> refused */
	write_word 0x05d00004,0x0001	/* FETCH: decode faults GRAPHICS_COMMAND */

	/* Terminal masked SLEEP: reached only if the negative scene did not fault. */
	immediate r0,0x000000f0
	ldc	r0,sr
.L_HALT:
	sleep
	bra	.L_HALT
	nop
