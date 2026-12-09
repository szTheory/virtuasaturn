/* Original, rights-cleared profile-7 tile guest (Phase 30, plan 30-01).
 *
 * The guest clears VDP2 VRAM, writes the pinned Phase 29 tile tuple (including
 * the four zoom registers the tile gate pins), one CRAM palette, two 4bpp
 * character cells at 0x100/0x101, and the one-word PNT cells 16..63.  PNT
 * cells 0..15 stay zero (the non-aliasing layout).  It then drives the VDP1
 * pipeline with an empty sprite command list and FBCR 1 -> 2 -> 3, waits out
 * the 320x224 erase and the 71680-pixel composition, and stops in a masked
 * SLEEP.  Interrupts stay masked: this slice is the single-frame path only.
 *
 * Every register value and pixel literal is project-authored from
 * docs/tile-profile.md; this is a software-model observation, not Saturn
 * hardware evidence.  The image is never committed; the builder regenerates it
 * under build/.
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

_start:
	immediate r15,0x06100000
	immediate r0,0x000000f0
	ldc	r0,sr

	/* Clear all 256 KiB of VDP2 VRAM: 65536 longwords. */
	immediate r1,0x05e00000
	immediate r3,65536
	mov	#0,r2
	mov	#0,r0
	mov	#0,r4
.L_CLEAR_VRAM:
	mov.l	r0,@r1
	add	#4,r1
	add	#1,r4
	cmp/ge	r3,r4
	bf	.L_CLEAR_VRAM
	nop

	/* Pinned tile tuple (docs/tile-profile.md "Implemented tile tuple").
	 * ZMXIN0/ZMXDN0/ZMYIN0/ZMYDN0 are pinned by the tile gate and must be
	 * written before the FBCR composition trigger. */
	write_word 0x05f80000,0x8000	/* TVMD: display on */
	write_word 0x05f8000e,0x0000	/* RAMCTL: mode 0, undivided */
	write_word 0x05f80010,0x04ef	/* CYCA0L: one PN + one CG read */
	write_word 0x05f80012,0xffff	/* CYCA0U */
	write_word 0x05f80018,0xffff	/* CYCB0L */
	write_word 0x05f8001a,0xffff	/* CYCB0U */
	write_word 0x05f80020,0x0001	/* BGON: N0ON, N0TPON clear */
	write_word 0x05f80028,0x0000	/* CHCTLA: 16-colour cell, 1x1 */
	write_word 0x05f80030,0x8000	/* PNCN0: one word, supplements clear */
	write_word 0x05f8003a,0x0000	/* PLSZ: 1x1 page */
	write_word 0x05f8003c,0x0000	/* MPOFN: map offset 0 */
	write_word 0x05f80040,0x0000	/* MPABN0: plane A map 0 */
	write_word 0x05f80042,0x0000	/* MPCDN0 */
	write_word 0x05f80070,0x0000	/* SCXIN0: integer scroll 0 */
	write_word 0x05f80072,0x0000	/* SCXDN0 */
	write_word 0x05f80074,0x0000	/* SCYIN0 */
	write_word 0x05f80076,0x0000	/* SCYDN0 */
	write_word 0x05f80078,0x0001	/* ZMXIN0: zoom 1.0 */
	write_word 0x05f8007a,0x0000	/* ZMXDN0 */
	write_word 0x05f8007c,0x0001	/* ZMYIN0: zoom 1.0 */
	write_word 0x05f8007e,0x0000	/* ZMYDN0 */
	write_word 0x05f800e4,0x0000	/* CRAOFA: offset 0 */
	write_word 0x05f800f8,0x0001	/* PRINA: priority 1 */
	write_word 0x05f800e0,0x0020	/* SPCTL */
	write_word 0x05f800f0,0x0002	/* PRISA */
	write_word 0x05f800ec,0x0000	/* CCCTL */

	/* One palette: CRAM[1] = red, CRAM[2] = blue through the mode-0 word
	 * window at 0x05f00000.  Mode 0 mirrors the first half into the second. */
	write_word 0x05f00002,0x001f	/* palette 0, dot 1 */
	write_word 0x05f00004,0x7c00	/* palette 0, dot 2 */

	/* Two uniform 4bpp cells: character 0x100 (all dots 1) at VRAM byte
	 * 0x100 * 0x20 = 0x2000, character 0x101 (all dots 2) at 0x2020. */
	immediate r1,0x05e02000
	immediate r0,0x1111
	immediate r3,16
.L_CELL100:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_CELL100
	nop
	immediate r1,0x05e02020
	immediate r0,0x2222
	immediate r3,16
.L_CELL101:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_CELL101
	nop

	/* PNT cells 16..63 alternate character 0x100 / 0x101 (palette 0, no
	 * flip).  Cells 0..15 remain zero, so plane x 0..127 is transparent. */
	immediate r1,0x05e00020
	immediate r3,48
	immediate r0,0x0100
.L_PNT:
	mov.w	r0,@r1
	add	#2,r1
	xor	#1,r0
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_PNT
	nop

	/* VDP1: empty sprite list (0x8000 end code), erase fill 0, and a
	 * 320x224 erase window (right = 0x50df: 320 x 224). */
	write_word 0x05c00000,0x8000	/* end code before any sprite */
	write_word 0x05d00006,0x0000	/* erase fill */
	write_word 0x05d00008,0x0000	/* erase left/top */
	write_word 0x05d0000a,0x50df	/* erase right/bottom */

	/* FBCR = 1 starts the fetch; wait for EDSR bit 1 (drawn). */
	write_word 0x05d00004,0x0001
	immediate r1,0x05d00010
.L_DRAW_WAIT:
	mov.w	@r1,r0
	tst	#2,r0
	bt	.L_DRAW_WAIT

	/* FBCR = 2 erases 71680 pixels; 23894 iterations of the three-instruction
	 * loop is at least 71682 ticks. */
	write_word 0x05d00002,0x0002
	immediate r3,23894
.L_ERASE_WAIT:
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_ERASE_WAIT
	nop

	/* Frame 0 is deterministically SCX = 0: write it immediately before the
	 * composition trigger.  The tile render latches SCX at this store. */
	write_word 0x05f80070,0x0000
	write_word 0x05d00002,0x0003
	immediate r3,23894
.L_COMPOSE_WAIT:
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_COMPOSE_WAIT
	nop

	/* Terminal masked SLEEP: no interrupt source can wake this guest. */
	immediate r0,0x000000f0
	ldc	r0,sr
.L_HALT:
	sleep
	bra	.L_HALT
	nop
