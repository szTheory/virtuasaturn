/* Original, rights-cleared profile-11 dual-plane demo.
 *
 * The guest presents one deterministic two-plane VDP2 frame and lets the D-pad
 * move the second plane:
 *   - NBG0 renders a 16-colour two-dot checkerboard character (0x200) tiled
 *     across map 0, giving a full-screen red/green pattern.
 *   - NBG1 renders from its own map 1 (PNT base 0x2000): every cell is the
 *     transparent dot-0 cell except one horizontal band (cell rows 10-11,
 *     cells x=0..31) that selects character 0x201, a solid blue cell. NBG1
 *     priority 2 sits over NBG0 priority 1, so the band is opaque blue and the
 *     rest of the plane is transparent, letting NBG0 show through.
 *   - SCXIN0 advances by 1 and SCXIN1 by 2 each loop, so the two planes scroll
 *     at independent rates. D-pad Right adds 8 to SCXIN1 only (Left subtracts
 *     8, clamped at 0) and never touches SCXIN0.
 *   - Each loop polls the SMPC INTBACK pad, writes the four-word record at
 *     0x06020400 (magic, NBG0 integer scroll, NBG1 integer scroll, loop count)
 *     and publishes one frame through the FETCH/ERASE/COMPOSE sequence.
 *
 * Every register value, colour literal, cell/PNT pattern and record layout is
 * project-authored for this project. The guest writes constants only and
 * computes no expected pixel: every expected value lives in the manifest and
 * the C contract. The image is never committed by hand; the builder regenerates
 * it under build/ and the committed dual-plane-demo.vsimg is the raw emitted
 * program.bin.
 *
 * This is a software-model observation, not Saturn hardware evidence.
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

	/* FETCH, wait for EDSR bit 1, ERASE, bounded wait, trigger composition,
	 * then the composition wait.  The 27000-iteration wait outlasts the
	 * 71680-pixel composition by more than one 4096-tick observation chunk.
	 * r2 is the zero register and is never clobbered. */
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
	immediate r15,0x060f8000	/* bounded stack */
	immediate r0,0x000000f0		/* IMASK=0xF, S=0, T=0 */
	ldc	r0,sr
	mov	#0,r2			/* zero register for the wait loops */

	/* Pinned profile-11 dual-plane tuple.  Written before the large VRAM clear
	 * so a profile mismatch faults at the first dual-plane register store,
	 * inside its first run, instead of after the clear.  MPABN1 selects map 1;
	 * MPCDN1 stays 0 (the admission predicate pins it, exactly as the proven
	 * original-nbg1-game guest writes it).  N1TPON is clear (BGON bit 9 = 0),
	 * so dot 0 is transparent. */
	write_word 0x05f80000,0x8000	/* TVMD: display on */
	write_word 0x05f8000e,0x0000	/* RAMCTL: mode 0, undivided */
	write_word 0x05f80010,0x0415	/* CYCA0L: NBG0 PN/CG, NBG1 PN/CG */
	write_word 0x05f80012,0xefff	/* CYCA0U */
	write_word 0x05f80018,0xffff	/* CYCB0L */
	write_word 0x05f8001a,0xffff	/* CYCB0U */
	write_word 0x05f80020,0x0003	/* BGON: N0ON + N1ON, N1TPON clear */
	write_word 0x05f80028,0x0000	/* CHCTLA: 16-colour cell, 1x1 */
	write_word 0x05f80030,0x8000	/* PNCN0: one word */
	write_word 0x05f80032,0x8000	/* PNCN1: one word */
	write_word 0x05f8003a,0x0000	/* PLSZ: 1x1 page */
	write_word 0x05f8003c,0x0000	/* MPOFN: map offset 0 */
	write_word 0x05f80040,0x0000	/* MPABN0: plane A map 0 */
	write_word 0x05f80042,0x0000	/* MPCDN0 */
	write_word 0x05f80044,0x0001	/* MPABN1: plane A map 1 */
	write_word 0x05f80046,0x0000	/* MPCDN1 */
	write_word 0x05f80070,0x0000	/* SCXIN0: no horizontal scroll */
	write_word 0x05f80074,0x0000	/* SCYIN0: no vertical scroll */
	write_word 0x05f80078,0x0001	/* ZMXIN0: zoom 1.0 */
	write_word 0x05f8007a,0x0000	/* ZMXDN0 */
	write_word 0x05f8007c,0x0001	/* ZMYIN0: zoom 1.0 */
	write_word 0x05f8007e,0x0000	/* ZMYDN0 */
	write_word 0x05f80080,0x0000	/* SCXIN1: no horizontal scroll */
	write_word 0x05f80082,0x0000	/* SCXDN1 */
	write_word 0x05f80084,0x0000	/* SCYIN1: no vertical scroll */
	write_word 0x05f80086,0x0000	/* SCYDN1 */
	write_word 0x05f80088,0x0001	/* ZMXIN1: zoom 1.0 */
	write_word 0x05f8008a,0x0000	/* ZMXDN1 */
	write_word 0x05f8008c,0x0001	/* ZMYIN1: zoom 1.0 */
	write_word 0x05f8008e,0x0000	/* ZMYDN1 */
	write_word 0x05f800e4,0x0000	/* CRAOFA: offset 0 */
	write_word 0x05f800ec,0x0000	/* CCCTL */
	write_word 0x05f800f8,0x0201	/* PRINA: NBG1 priority 2, NBG0 priority 1 */
	write_word 0x05f800e0,0x0000	/* SPCTL: 16-bit indexed */
	write_word 0x05f800f0,0x0000	/* PRISA */
	write_word 0x05f800f2,0x0000	/* PRISB */
	write_word 0x05f800f4,0x0000	/* PRISC */
	write_word 0x05f800f6,0x0000	/* PRISD */

	/* CRAM through the mode-0 word window: palette 0 dots 1/2/3. */
	write_word 0x05f00002,0x001f	/* CRAM[1] red */
	write_word 0x05f00004,0x03e0	/* CRAM[2] green */
	write_word 0x05f00006,0x7c00	/* CRAM[3] blue */

	/* Clear all 256 KiB of VDP2 VRAM: 65536 longwords.  r2 stays zero. */
	immediate r1,0x05e00000
	immediate r3,65536
	mov	#0,r4
.L_CLEAR_VRAM:
	mov.l	r2,@r1
	add	#4,r1
	add	#1,r4
	cmp/ge	r3,r4
	bf	.L_CLEAR_VRAM
	nop

	/* Character 0x200 (0x05e04000): two-dot checkerboard, dots 1/2.  An 8x8
	 * 4bpp cell is two words per row: rows 0-3 use 0x1212, rows 4-7 use 0x2121. */
	immediate r1,0x05e04000
	immediate r0,0x1212
	immediate r3,8
.L_BG_ROW_A:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_BG_ROW_A
	immediate r0,0x2121
	immediate r3,8
.L_BG_ROW_B:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_BG_ROW_B

	/* Character 0x201 (0x05e04020): solid dot 3 (blue), every row. */
	immediate r1,0x05e04020
	immediate r0,0x3333
	immediate r3,16
.L_BAND_CELL:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_BAND_CELL

	/* Map 0: the whole 64x32 plane selects character 0x200. */
	immediate r1,0x05e00000
	immediate r3,2048
	immediate r0,0x0200
.L_MAP0_FILL:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_MAP0_FILL

	/* Map 1 (PNT base 0x2000) is already transparent after the clear: every
	 * cell is the dot-0 cell 0x0000.  Fill one horizontal band, cell rows 10-11
	 * and cells x=0..31, with character 0x201 so the plane has one opaque band
	 * and is transparent elsewhere. */
	immediate r1,0x05e02500	/* row 10, cell x=0 */
	immediate r3,32
	immediate r0,0x0201
.L_BAND_R10:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_BAND_R10
	immediate r1,0x05e02580	/* row 11, cell x=0 */
	immediate r3,32
.L_BAND_R11:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_BAND_R11

	/* Transparent VDP1 layer: EWDR 0, a 32x1 erase and the END command. */
	write_word 0x05d00006,0x0000	/* EWDR */
	write_word 0x05d00008,0x0000	/* erase left: x=0, y=0 */
	write_word 0x05d0000a,0x0800	/* erase right: x=32, y=0 */
	write_word 0x05c00000,0x8000	/* END command */

	/* r9 NBG0 scroll, r10 NBG1 scroll, r11 loop count, r8 saved pad byte. */
	mov	#0,r9
	mov	#0,r10
	mov	#0,r11

.L_LOOP:
	/* SMPC INTBACK poll: request pad 0, then read OREG2 (Left/Right). */
	mov.l	.L_SF,r1
.L_WAIT_SF:
	mov.b	@r1,r0
	cmp/eq	r2,r0
	bf	.L_WAIT_SF
	mov	#1,r0
	mov.b	r0,@r1
	mov.l	.L_IREG,r1
	mov	#0,r0
	mov.b	r0,@r1
	add	#2,r1
	mov	#-54,r0
	mov.b	r0,@r1
	add	#2,r1
	mov	#-16,r0
	mov.b	r0,@r1
	mov.l	.L_COMREG,r1
	mov	#16,r0
	mov.b	r0,@r1
	mov.l	.L_SF,r1
.L_WAIT_DONE:
	mov.b	@r1,r0
	cmp/eq	r2,r0
	bf	.L_WAIT_DONE
	mov.l	.L_OREG,r1
	mov.b	@r1,r0
	mov	r0,r8		/* save the active-low pad byte */

	/* D-pad Left subtracts 8 from the NBG1 scroll when at least 8. */
	mov	r8,r0
	tst	#64,r0
	bf	.L_NO_LEFT
	immediate r0,8
	cmp/ge	r0,r10
	bf	.L_NO_LEFT
	add	#-8,r10
.L_NO_LEFT:
	/* D-pad Right adds 8 to the NBG1 scroll only. */
	mov	r8,r0
	tst	#128,r0
	bf	.L_NO_RIGHT
	add	#8,r10
.L_NO_RIGHT:

	/* Independent plane scroll: NBG0 +1, NBG1 +2 each loop. */
	add	#1,r9
	add	#2,r10

	/* Publish the current scroll registers. */
	immediate r1,0x05f80070
	mov.w	r9,@r1
	immediate r1,0x05f80080
	mov.w	r10,@r1

	/* Four-word record: magic, NBG0 scroll, NBG1 scroll, loop count. */
	immediate r1,0x06020400
	immediate r0,0x56534450
	mov.l	r0,@r1
	add	#4,r1
	mov.l	r9,@r1
	add	#4,r1
	mov.l	r10,@r1
	add	#4,r1
	mov.l	r11,@r1

	add	#1,r11
	scene_compose
	bra	.L_LOOP
	nop

	.balign 4
.L_SF:	.long 0x20100063
.L_IREG:	.long 0x20100001
.L_COMREG:	.long 0x2010001f
.L_OREG:	.long 0x20100025
