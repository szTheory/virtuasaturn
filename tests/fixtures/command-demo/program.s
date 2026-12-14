/* Original, rights-cleared profile-9 command-list demo (Phase 51, plan 51-02).
 *
 * The guest presents one deterministic VDP2 tile frame with one VDP1
 * command-list sprite, a vertical progress bar and D-pad Left/Right movement:
 *   - VDP2 NBG0: 16-colour 8x8 cells, a two-dot checkerboard character
 *     (0x100) tiled across the 64x32 PNT plane, plus a 16-cell vertical bar
 *     column (character 0x101 empty, character 0x102 filled).
 *   - VDP1: one 4bpp indexed 8x1 sprite source at 0x05c00800, one command
 *     record at 0x05c00000 (CMDCTRL jump-next, CMDSIZE 8x1, CMDCOLR palette 1
 *     with per-sprite priority 1) and the END record at 0x05c00020.
 *   - Each loop polls the SMPC INTBACK pad, moves CMDXA by 8 on Left/Right
 *     (clamped to the visible range), fills the next bar PNT cell until the
 *     bar is full, writes the four-word record at 0x06020400 and publishes
 *     one frame through the FETCH/ERASE/COMPOSE sequence.
 *
 * Every register value, colour literal and pixel pattern is project-authored
 * for this project. The guest writes constants only and computes no expected
 * pixel: every expected value lives in the manifest and the C contract with
 * the rule that implies it. The image is never committed by hand; the builder
 * regenerates it under build/ and the committed command-demo.vsimg is the raw
 * emitted program.bin.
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
	 * 71680-pixel composition by more than one 4096-tick observation chunk. */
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

	/* Pinned profile-9 tile tuple.  The tuple is written before the large VRAM
	 * clear so a profile-6 mismatch faults at the first tile-only register
	 * store, inside its first run, instead of after the clear. */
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
	write_word 0x05f80070,0x0000	/* SCXIN0: no horizontal scroll */
	write_word 0x05f80074,0x0000	/* SCYIN0: no vertical scroll */
	write_word 0x05f80078,0x0001	/* ZMXIN0: zoom 1.0 */
	write_word 0x05f8007a,0x0000	/* ZMXDN0 */
	write_word 0x05f8007c,0x0001	/* ZMYIN0: zoom 1.0 */
	write_word 0x05f8007e,0x0000	/* ZMYDN0 */
	write_word 0x05f800e4,0x0000	/* CRAOFA: offset 0 */
	write_word 0x05f800ec,0x0000	/* CCCTL */
	write_word 0x05f800f8,0x0001	/* PRINA: NBG0 priority 1 */
	write_word 0x05f800e0,0x0001	/* SPCTL: SPTYPE 1 */
	write_word 0x05f800f0,0x0100	/* PRISA: register 1 priority 1 */
	write_word 0x05f800f2,0x0000	/* PRISB */
	write_word 0x05f800f4,0x0000	/* PRISC */
	write_word 0x05f800f6,0x0000	/* PRISD */

	/* CRAM through the mode-0 word window: background dots 1/2, bar empty and
	 * filled, and the sprite palette-1 codes 1-4. */
	write_word 0x05f00002,0x001f	/* CRAM[1] red */
	write_word 0x05f00004,0x03e0	/* CRAM[2] green */
	write_word 0x05f00006,0x7c00	/* CRAM[3] bar empty blue */
	write_word 0x05f00008,0x7fff	/* CRAM[4] bar filled white */
	write_word 0x05f00022,0x7fff	/* CRAM[17] sprite code 1 white */
	write_word 0x05f00024,0x03ff	/* CRAM[18] sprite code 2 cyan */
	write_word 0x05f00026,0x7fe0	/* CRAM[19] sprite code 3 yellow */
	write_word 0x05f00028,0x7c1f	/* CRAM[20] sprite code 4 magenta */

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

	/* Clear the VDP1 command VRAM (128 longwords). */
	clear_cmd

	/* Character 0x100 (0x05e02000): checkerboard dots 1/2.  An 8x8 4bpp cell
	 * is two words per row: rows 0-3 use 0x1212, rows 4-7 use 0x2121. */
	immediate r1,0x05e02000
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

	/* Character 0x101 (0x05e02020): bar empty, every dot 3. */
	immediate r1,0x05e02020
	immediate r0,0x3333
	immediate r3,16
.L_BAR_EMPTY:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_BAR_EMPTY

	/* Character 0x102 (0x05e02040): bar filled, every dot 4. */
	immediate r1,0x05e02040
	immediate r0,0x4444
	immediate r3,16
.L_BAR_FILLED:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_BAR_FILLED

	/* PNT: the whole 64x32 plane selects character 0x100. */
	immediate r1,0x05e00000
	immediate r3,2048
	immediate r0,0x0100
.L_PNT_FILL:
	mov.w	r0,@r1
	add	#2,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_PNT_FILL

	/* Bar column: 16 PNT cells at cell x=38, rows 4-19, initially empty. */
	immediate r1,0x05e0024c
	immediate r3,16
	immediate r0,0x0101
.L_BAR_INIT:
	mov.w	r0,@r1
	add	#64,r1
	add	#64,r1
	add	#-1,r3
	cmp/eq	r2,r3
	bf	.L_BAR_INIT

	/* VDP1 sprite source at byte 0x800 (CMDSRCA 0x0100): codes 1,2,3,4,2,1,4,3
	 * (8 pixels, 4bpp, high nibble left). */
	write_word 0x05c00800,0x1234
	write_word 0x05c00802,0x2143

	/* One command record at 0x05c00000: jump-next, 8x1, palette 1 priority 1,
	 * initial x=40 y=100, then the END record at 0x05c00020. */
	write_word 0x05c00000,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c00002,0x0000	/* CMDLINK */
	write_word 0x05c00004,0x0000	/* CMDPMOD: mode 0, ECD 0 */
	write_word 0x05c00006,0x2010	/* CMDCOLR: palette 1, PR 1 (SPTYPE 1) */
	write_word 0x05c00008,0x0100	/* CMDSRCA: byte 0x800 */
	write_word 0x05c0000a,0x0101	/* CMDSIZE: 8x1 */
	write_word 0x05c0000c,0x0028	/* CMDXA: x=40 */
	write_word 0x05c0000e,0x0064	/* CMDYA: y=100 */
	write_word 0x05c00020,0x8000	/* END */

	/* Erase fill 0 and a 208x1 erase row at y=100 (covers the sprite path and
	 * completes inside the 100-iteration erase wait). */
	write_word 0x05d00006,0x0000	/* EWDR */
	write_word 0x05d00008,0x0064	/* erase left: x=0, y=100 */
	write_word 0x05d0000a,0x3464	/* erase right: x=208, y=100 */

	/* r2 zero, r9 sprite x, r10 progress step, r11 loop count, r12 pad byte,
	 * r13 next bar cell, r14 filled character word. */
	mov	#0,r10
	mov	#0,r11
	immediate r9,40
	immediate r13,0x05e0024c
	immediate r14,0x0102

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

	/* Active-low decode: Left 0x40, Right 0x80.  tst takes only R0, and the
	 * Left branch leaves R0 unchanged, so one load serves both tests. */
	tst	#64,r0
	bf	.L_NO_LEFT
	cmp/eq	r2,r9
	bt	.L_NO_LEFT
	add	#-8,r9
.L_NO_LEFT:
	tst	#128,r0
	bf	.L_NO_RIGHT
	immediate r0,200
	cmp/ge	r0,r9
	bt	.L_NO_RIGHT
	add	#8,r9
.L_NO_RIGHT:

	/* Advance the progress step and fill the next bar cell (capped at 16). */
	add	#1,r10
	immediate r0,17
	cmp/ge	r0,r10
	bt	.L_BAR_FULL
	mov.w	r14,@r13
	add	#64,r13
	add	#64,r13
	bra	.L_NO_BAR
	nop
.L_BAR_FULL:
	immediate r0,16
	mov	r0,r10
.L_NO_BAR:

	/* Four-word record: magic, sprite x, progress step, loop count. */
	immediate r1,0x06020400
	immediate r0,0x56534747
	mov.l	r0,@r1
	add	#4,r1
	mov.l	r9,@r1
	add	#4,r1
	mov.l	r10,@r1
	add	#4,r1
	mov.l	r11,@r1

	/* Publish the sprite's current x and this loop's frame. */
	immediate r1,0x05c0000c
	mov.w	r9,@r1
	add	#1,r11
	scene_compose
	bra	.L_LOOP
	nop

	.balign 4
.L_SF:	.long 0x20100063
.L_IREG:	.long 0x20100001
.L_COMREG:	.long 0x2010001f
.L_OREG:	.long 0x20100025
