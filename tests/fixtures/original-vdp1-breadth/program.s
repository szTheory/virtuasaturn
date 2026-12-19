/* Original, rights-cleared profile-12 VDP1 breadth guest (Phase 66, plan 66-01).
 *
 * The guest clears VDP1 command VRAM and VDP2 VRAM, writes the pinned profile-12
 * sprite tuple, the mode-4 colour-bank sprite source, the two distinct CRAM
 * entries the call/return scene reads, and then publishes five isolated scenes
 * through FBCR 1 -> 2 -> 3 with the EDSR bit-1 poll and a bounded composition
 * wait:
 *   0 call/return: a JP 2 call to record 8, a JP 0 draw, a JP 3 return to the
 *     resume slot (call-site + 0x20), a JP 0 draw and END.  This is the first
 *     published frame and the CLI PPM inversion target.
 *   1 mode-0 alias discriminator: store CRAM[0x2cd] first and CRAM[0x6cd]
 *     second; the second index is >= 1024 so the mode-0 mirror does not
 *     overwrite it.  A correct 11-bit index reads 0x6cd; a 0x3ff mask reads
 *     0x2cd.
 *   2 sprite offset: SPCAOS bits 6-4 = 3 moves the CRAM index to 0x5cd.
 *   3 end code: ECD=0 with a source whose second and third dots are 0x00ff; the
 *     second end code ends the row, so the 0x2ff entry stays unpublished.
 *   4 type-0 priority routing: a source word whose PR bits 15-14 are 3 selects
 *     PRISB's high field (priority 3) over PRINA 1.
 *
 * Every register value and pixel literal is project-authored from the frozen
 * VDP1 breadth contract in docs/vdp1-breadth-profile.md; this is a software-model
 * observation, not Saturn hardware evidence.  The guest writes constants only
 * and computes no expected pixel: every expected value lives in the C contract,
 * the independent oracle and the fixture manifest with the rule that implies it.
 * The image is never committed; the builder regenerates it under build/.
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

	/* Pinned profile-12 sprite tuple: sprites only, SPTYPE 0, PRISA 2, PRINA 1.
	 * BGON=0 keeps sprites only so no background is selected. */
	write_word 0x05f80000,0x8000	/* TVMD: display on */
	write_word 0x05f8000e,0x0000	/* RAMCTL: mode 0, undivided */
	write_word 0x05f80020,0x0000	/* BGON: sprites only */
	write_word 0x05f80028,0x0000	/* CHCTLA: 16-colour cell */
	write_word 0x05f800e0,0x0000	/* SPCTL: SPTYPE 0 */
	write_word 0x05f800f0,0x0002	/* PRISA: register 0 priority 2 */
	write_word 0x05f800f8,0x0001	/* PRINA: priority 1 */
	write_word 0x05f800ec,0x0000	/* CCCTL */

	/* The two distinct mode-4 CRAM entries the call/return scene reads.  The
	 * mode-0 word window mirrors index < 1024 into index + 1024 at write time. */
	write_word 0x05f0059a,0x7c1f	/* CRAM[0x2cd] */
	write_word 0x05f0079a,0x03e0	/* CRAM[0x3cd] */

	/* VDP1 sprite source at byte 0x800 (CMDSRCA 0x0100): eight 16-bit words,
	 * each dot 0x00cd.  Mode 4 reads one word per dot. */
	write_word 0x05c00800,0x00cd
	write_word 0x05c00802,0x00cd
	write_word 0x05c00804,0x00cd
	write_word 0x05c00806,0x00cd
	write_word 0x05c00808,0x00cd
	write_word 0x05c0080a,0x00cd
	write_word 0x05c0080c,0x00cd
	write_word 0x05c0080e,0x00cd

	/* Erase fill 0 and the 32x1 top-left erase window (covers every scene).
	 * The ERASE fills the front surface, which the FBCR=3 swap turns into the
	 * next scene's drawing surface, so the window must span every x the five
	 * scenes draw (0..31) or pixels persist across scenes. */
	write_word 0x05d00006,0x0000	/* EWDR: pinned 0 */
	write_word 0x05d00008,0x0000	/* erase left/top */
	write_word 0x05d0000a,0x0800	/* erase right: 32x1 */

	/* ---- Scene 0: call/return (the first published frame) ------------------ */
	clear_cmd
	.global _call_return
_call_return:
	/* record 0 (0x05c00000): JP 2 call, CMDLINK 0x0020 -> record 8 at 0x100 */
	write_word 0x05c00000,0x2000	/* CMDCTRL: JP=010 jump call */
	write_word 0x05c00002,0x0020	/* CMDLINK: 0x20 * 8 = 0x100 */
	/* record 8 (0x05c00100): JP 0 draw at (0,0), CRAM[0x2cd] */
	write_word 0x05c00100,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c00102,0x0000	/* CMDLINK: ignored */
	write_word 0x05c00104,0x0020	/* CMDPMOD: colour mode 4, ECD 0 */
	write_word 0x05c00106,0x1200	/* CMDCOLR: bank 0x200 */
	write_word 0x05c00108,0x0100	/* CMDSRCA: byte 0x800 */
	write_word 0x05c0010a,0x0101	/* CMDSIZE: 8x1 */
	write_word 0x05c0010c,0x0000	/* CMDXA: x=0 */
	write_word 0x05c0010e,0x0000	/* CMDYA: y=0 */
	/* record 9 (0x05c00120): JP 3 return; CMDLINK is ignored even when nonzero */
	write_word 0x05c00120,0x3000	/* CMDCTRL: JP=011 jump return */
	write_word 0x05c00122,0x0040	/* CMDLINK: nonzero and ignored */
	/* record 1 (0x05c00020): JP 0 draw at (8,0), CRAM[0x3cd] */
	write_word 0x05c00020,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c00022,0x0000	/* CMDLINK: ignored */
	write_word 0x05c00024,0x0020	/* CMDPMOD: colour mode 4, ECD 0 */
	write_word 0x05c00026,0x1300	/* CMDCOLR: bank 0x300 */
	write_word 0x05c00028,0x0100	/* CMDSRCA: byte 0x800 */
	write_word 0x05c0002a,0x0101	/* CMDSIZE: 8x1 */
	write_word 0x05c0002c,0x0008	/* CMDXA: x=8 */
	write_word 0x05c0002e,0x0000	/* CMDYA: y=0 */
	/* record 2 (0x05c00040): end of list */
	write_word 0x05c00040,0x8000	/* END */
	scene_compose

	/* ---- Scene 1: mode-0 alias discriminator ------------------------------- */
	clear_cmd
	.global _alias
_alias:
	/* The store order is load-bearing: CRAM[0x2cd] mirrors into 0x6cd, then
	 * the direct 0x6cd store (index >= 1024, no mirror) wins. */
	write_word 0x05f0059a,0x001f	/* CRAM[0x2cd] first */
	write_word 0x05f00d9a,0x7c1f	/* CRAM[0x6cd] second, no mirror */
	write_word 0x05c00000,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0020	/* CMDPMOD: mode 4 */
	write_word 0x05c00006,0x1600	/* CMDCOLR: bank 0x600 -> index 0x6cd */
	write_word 0x05c00008,0x0100	/* CMDSRCA */
	write_word 0x05c0000a,0x0101	/* CMDSIZE: 8x1 */
	write_word 0x05c0000c,0x0010	/* CMDXA: x=16 */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* END */
	scene_compose

	/* ---- Scene 2: sprite offset -------------------------------------------- */
	clear_cmd
	.global _offset
_offset:
	write_word 0x05f800e6,0x0030	/* SPCAOS: bits 6-4 = 3 */
	write_word 0x05f0059a,0x001f	/* CRAM[0x2cd] */
	write_word 0x05f00b9a,0x7c1f	/* CRAM[0x5cd] */
	write_word 0x05c00000,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0020	/* CMDPMOD: mode 4 */
	write_word 0x05c00006,0x1200	/* CMDCOLR: bank 0x200 + offset 3 -> 0x5cd */
	write_word 0x05c00008,0x0100	/* CMDSRCA */
	write_word 0x05c0000a,0x0101	/* CMDSIZE: 8x1 */
	write_word 0x05c0000c,0x0018	/* CMDXA: x=24 */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* END */
	scene_compose

	/* ---- Scene 3: end code (ECD=0) ----------------------------------------- */
	clear_cmd
	.global _end_code
_end_code:
	write_word 0x05f800e6,0x0000	/* SPCAOS reset */
	write_word 0x05f005fe,0x03e0	/* CRAM[0x2ff] */
	write_word 0x05c00800,0x00cd	/* dot 0 drawn */
	write_word 0x05c00802,0x00ff	/* first end code */
	write_word 0x05c00804,0x00ff	/* second end code ends the row */
	write_word 0x05c00806,0x00cd	/* never reached */
	write_word 0x05c00808,0x00cd
	write_word 0x05c0080a,0x00cd
	write_word 0x05c0080c,0x00cd
	write_word 0x05c0080e,0x00cd
	write_word 0x05c00000,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0020	/* CMDPMOD: mode 4, ECD 0 */
	write_word 0x05c00006,0x1200	/* CMDCOLR */
	write_word 0x05c00008,0x0100	/* CMDSRCA */
	write_word 0x05c0000a,0x0101	/* CMDSIZE: 8x1 */
	write_word 0x05c0000c,0x0000	/* CMDXA */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* END */
	scene_compose

	/* ---- Scene 4: type-0 priority routing ---------------------------------- */
	clear_cmd
	.global _priority
_priority:
	/* An admitted NBG0-on tile tuple; no tile data is written, so the plane is
	 * transparent and the sprite carries the only visible pixel. */
	write_word 0x05f80010,0x04ef	/* CYCA0L */
	write_word 0x05f80012,0xffff	/* CYCA0U */
	write_word 0x05f80018,0xffff	/* CYCB0L */
	write_word 0x05f8001a,0xffff	/* CYCB0U */
	write_word 0x05f80020,0x0001	/* BGON: N0ON */
	write_word 0x05f80030,0x8000	/* PNCN0 */
	write_word 0x05f8003a,0x0000	/* PLSZ */
	write_word 0x05f8003c,0x0000	/* MPOFN */
	write_word 0x05f80040,0x0000	/* MPABN0 */
	write_word 0x05f80042,0x0000	/* MPCDN0 */
	write_word 0x05f80078,0x0001	/* ZMXIN0 */
	write_word 0x05f8007a,0x0000	/* ZMXDN0 */
	write_word 0x05f8007c,0x0001	/* ZMYIN0 */
	write_word 0x05f8007e,0x0000	/* ZMYDN0 */
	write_word 0x05f800e4,0x0000	/* CRAOFA */
	write_word 0x05f800e0,0x0000	/* SPCTL: SPTYPE 0 */
	write_word 0x05f800f0,0x0000	/* PRISA: register 0 priority 0 */
	write_word 0x05f800f2,0x0300	/* PRISB: register 3 priority 3 */
	write_word 0x05f800f8,0x0001	/* PRINA: priority 1 */
	write_word 0x05c00800,0xc0cd	/* source word: PR bits 15-14 = 3, dot 0xcd */
	write_word 0x05c00802,0xc0cd
	write_word 0x05c00804,0xc0cd
	write_word 0x05c00806,0xc0cd
	write_word 0x05c00808,0xc0cd
	write_word 0x05c0080a,0xc0cd
	write_word 0x05c0080c,0xc0cd
	write_word 0x05c0080e,0xc0cd
	write_word 0x05c00000,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0020	/* CMDPMOD: mode 4 */
	write_word 0x05c00006,0x1200	/* CMDCOLR */
	write_word 0x05c00008,0x0100	/* CMDSRCA */
	write_word 0x05c0000a,0x0101	/* CMDSIZE: 8x1 */
	write_word 0x05c0000c,0x0000	/* CMDXA */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* END */
	scene_compose

	/* Terminal masked SLEEP: reached only after the five scenes publish. */
	immediate r0,0x000000f0
	ldc	r0,sr
	.global _halt
_halt:
.L_HALT:
	sleep
	bra	.L_HALT
	nop
