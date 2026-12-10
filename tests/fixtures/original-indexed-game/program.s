/* Original, rights-cleared profile-8 indexed/priority guest (Phase 36, plan 36-01).
 *
 * The guest clears VDP2 VRAM, writes the pinned profile-8 tile+sprite tuple,
 * four colour-RAM entries, one 4bpp character cell (word 0 = 0x1203, dots
 * 0..3 = 1,2,0,3), one PNT cell (cell 16 -> character 0x100), one 8x1 indexed
 * sprite (bank 1, source 0x1011/0x0000, codes 1,0,1,1) and the VDP1 erase
 * window.  It then drives FBCR 1 -> 2 -> 3 and waits out the 8x1 erase and the
 * 71680-pixel composition.  Frame 0 is composed at PRINA=1 (sprite above NBG0);
 * frame 1 repeats the identical scene at PRINA=3 (NBG0 above), so the indexed
 * bank lookup, opaque black, transparency and the per-pixel comparator are all
 * falsifiable from one scene.
 *
 * Every register value and pixel literal is project-authored from the Phase 34
 * gate record and 34-RESEARCH.md; this is a software-model observation, not
 * Saturn hardware evidence.  The guest writes constants only and computes no
 * expected pixel: every expected value lives in the C contract and the fixture
 * manifest with the rule that implies it.  The image is never committed; the
 * builder regenerates it under build/.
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

	/* Clear all 256 KiB of VDP2 VRAM: 65536 longwords.  r2 stays zero for the
	 * bounded waits below. */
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

	/* Pinned profile-8 tile tuple (the profile-7 tuple with SPCTL=0x0000).
	 * SCXIN0=128 so output x 0..3 samples plane x 128..131, PNT cell 16. */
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
	write_word 0x05f800f8,0x0001	/* PRINA: priority 1 */
	write_word 0x05f800e0,0x0000	/* SPCTL: profile-8 all-palette tuple */
	write_word 0x05f800f0,0x0002	/* PRISA: sprite register 0 priority 2 */
	write_word 0x05f800ec,0x0000	/* CCCTL */

	/* CRAM through the mode-0 word window: CRAM[1]=opaque black, CRAM[2]=red,
	 * CRAM[3]=green, CRAM[17]=blue.  Mode 0 mirrors the first half. */
	write_word 0x05f00002,0x0000	/* CRAM[1] opaque black */
	write_word 0x05f00004,0x001f	/* CRAM[2] red */
	write_word 0x05f00006,0x03e0	/* CRAM[3] green */
	write_word 0x05f00022,0x7c00	/* CRAM[17] blue */

	/* Character 0x100 word 0 = 0x1203: cell dots 0..3 = 1,2,0,3.  Remaining
	 * words stay zero (transparent).  PNT cell 16 selects character 0x100. */
	write_word 0x05e02000,0x1203	/* character 0x100, row 0 */
	write_word 0x05e00020,0x0100	/* PNT cell 16 */

	/* VDP1: one 8x1 indexed sprite at (0,0), bank 1, source 0x1011/0x0000
	 * (codes 1,0,1,1), plus the end-of-list record. */
	write_word 0x05c00004,0x0000	/* CMDPMOD: mode 0 */
	write_word 0x05c00006,0x0010	/* CMDCOLR: bank 1 */
	write_word 0x05c00008,0x0100	/* CMDSRCA: byte 0x800 */
	write_word 0x05c0000a,0x0101	/* CMDSIZE: 8x1 */
	write_word 0x05c0000c,0x0000	/* CMDXA */
	write_word 0x05c0000e,0x0000	/* CMDYA */
	write_word 0x05c00020,0x8000	/* end of list */
	write_word 0x05c00800,0x1011	/* source x=0..3 codes 1,0,1,1 */
	write_word 0x05c00802,0x0000	/* source x=4..7 transparent */

	/* Erase fill 0 and the 8x1 top-left erase window. */
	write_word 0x05d00006,0x0000	/* EWDR: pinned 0 */
	write_word 0x05d00008,0x0000	/* erase left/top */
	write_word 0x05d0000a,0x0200	/* erase right: 8x1 */

	/* Frame 0: FETCH, wait for EDSR bit 1, ERASE, bounded wait, PRINA=1 and
	 * the composition trigger, then the 71680-pixel composition wait. */
	write_word 0x05d00004,0x0001
	immediate r1,0x05d00010
.L_DRAW_WAIT:
	mov.w	@r1,r0
	tst	#2,r0
	bt	.L_DRAW_WAIT
	write_word 0x05d00002,0x0002
	immediate r3,40
.L_ERASE_WAIT:
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_ERASE_WAIT
	nop
	write_word 0x05f800f8,0x0001	/* PRINA=1: sprite above NBG0 */
	write_word 0x05d00002,0x0003
	immediate r3,23894
.L_COMPOSE_WAIT:
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_COMPOSE_WAIT
	nop

	/* Frame 1: PRINA=3 makes NBG0 above the sprite at the same coordinates.
	 * The command list, source and tile data are unchanged; only the latched
	 * per-layer priority differs. */
	write_word 0x05f800f8,0x0003	/* PRINA=3: NBG0 above */
	write_word 0x05d00004,0x0001
	immediate r1,0x05d00010
.L_DRAW_WAIT2:
	mov.w	@r1,r0
	tst	#2,r0
	bt	.L_DRAW_WAIT2
	write_word 0x05d00002,0x0002
	immediate r3,40
.L_ERASE_WAIT2:
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_ERASE_WAIT2
	nop
	write_word 0x05d00002,0x0003
	immediate r3,23894
.L_COMPOSE_WAIT2:
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_COMPOSE_WAIT2
	nop

	/* Terminal masked SLEEP: no interrupt source can wake this guest. */
	immediate r0,0x000000f0
	ldc	r0,sr
.L_HALT:
	sleep
	bra	.L_HALT
	nop
