/* Original, rights-cleared profile-12 VDP1 breadth demo.
 *
 * The guest presents one 8x8 VDP1 mode-4 sprite drawn only through a one-level
 * call/return list, and rotates the sprite's palette every loop:
 *   - The command list is a JP 2 call (record 0) whose CMDLINK target is record
 *     2 at 0x05c00040. The subroutine record draws an 8x8 mode-4 sprite with
 *     CMDPMOD 0x0020, CMDCOLR 0x1200, source byte 0x800 and CMDXA/CMDYA 100.
 *     Record 3 at 0x05c00060 is the JP 3 return; the resume slot is call-site +
 *     0x20 = 0x05c00020, which holds END. A broken call/return therefore draws
 *     no sprite (or reports a typed fault), never a silently wrong one.
 *   - The 8x8 source at VDP1 byte 0x800 is one big-endian 16-bit word per dot:
 *     rows cycle the dots 0x0010, 0x0040, 0x0080, 0x00C0 with PR/CC 0. Every dot
 *     is above 0x0F, so a 4bpp decode cannot produce it, and 0x00FF is never
 *     written because it is the mode-4 end code.
 *   - CMDCOLR 0x1200 supplies bank 0x200, so the four dots compose to CRAM
 *     indices 0x210, 0x240, 0x280 and 0x2C0. The four authored RGB555 colours
 *     (red 0x001f, green 0x03e0, blue 0x7c00, white 0x7fff) are written at
 *     those indices through the mode-0 word window and rotated by phase % 4.
 *     Composition reads live CRAM, so the sampled pixel changes while the
 *     source bytes never do.
 *   - Each loop polls the SMPC INTBACK pad, applies D-pad Left (-1, clamped at
 *     zero) and Right (+1) to the phase, adds one base step, writes the four
 *     CRAM entries, writes the four-word record at 0x06020400 (magic, palette
 *     phase, sample dot 0x0010, loop count) and publishes one frame through the
 *     FETCH/ERASE/COMPOSE sequence.
 *
 * Every register value, colour literal, dot and record layout is project-
 * authored for this project. The guest writes constants only and computes no
 * expected pixel: every expected value lives in the manifest and the C
 * contract. The image is never committed by hand; the builder regenerates it
 * under build/ and the committed vdp1-breadth-demo.vsimg is the raw emitted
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

	/* Word store of a register to a 32-bit literal address. */
	.macro store_word address,reg
	immediate r1,\address
	mov.w \reg,@r1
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
	immediate r15,0x060f8000	/* bounded stack */
	immediate r0,0x000000f0		/* IMASK=0xF, S=0, T=0 */
	ldc	r0,sr
	mov	#0,r2			/* zero register for the wait loops */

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

	/* The 8x8 mode-4 source at byte 0x800: one 16-bit word per dot, rows
	 * cycling the four authored dots 0x0010/0x0040/0x0080/0x00c0. */
	write_word 0x05c00800,0x0010
	write_word 0x05c00802,0x0010
	write_word 0x05c00804,0x0010
	write_word 0x05c00806,0x0010
	write_word 0x05c00808,0x0010
	write_word 0x05c0080a,0x0010
	write_word 0x05c0080c,0x0010
	write_word 0x05c0080e,0x0010
	write_word 0x05c00810,0x0040
	write_word 0x05c00812,0x0040
	write_word 0x05c00814,0x0040
	write_word 0x05c00816,0x0040
	write_word 0x05c00818,0x0040
	write_word 0x05c0081a,0x0040
	write_word 0x05c0081c,0x0040
	write_word 0x05c0081e,0x0040
	write_word 0x05c00820,0x0080
	write_word 0x05c00822,0x0080
	write_word 0x05c00824,0x0080
	write_word 0x05c00826,0x0080
	write_word 0x05c00828,0x0080
	write_word 0x05c0082a,0x0080
	write_word 0x05c0082c,0x0080
	write_word 0x05c0082e,0x0080
	write_word 0x05c00830,0x00c0
	write_word 0x05c00832,0x00c0
	write_word 0x05c00834,0x00c0
	write_word 0x05c00836,0x00c0
	write_word 0x05c00838,0x00c0
	write_word 0x05c0083a,0x00c0
	write_word 0x05c0083c,0x00c0
	write_word 0x05c0083e,0x00c0
	write_word 0x05c00840,0x0010
	write_word 0x05c00842,0x0010
	write_word 0x05c00844,0x0010
	write_word 0x05c00846,0x0010
	write_word 0x05c00848,0x0010
	write_word 0x05c0084a,0x0010
	write_word 0x05c0084c,0x0010
	write_word 0x05c0084e,0x0010
	write_word 0x05c00850,0x0040
	write_word 0x05c00852,0x0040
	write_word 0x05c00854,0x0040
	write_word 0x05c00856,0x0040
	write_word 0x05c00858,0x0040
	write_word 0x05c0085a,0x0040
	write_word 0x05c0085c,0x0040
	write_word 0x05c0085e,0x0040
	write_word 0x05c00860,0x0080
	write_word 0x05c00862,0x0080
	write_word 0x05c00864,0x0080
	write_word 0x05c00866,0x0080
	write_word 0x05c00868,0x0080
	write_word 0x05c0086a,0x0080
	write_word 0x05c0086c,0x0080
	write_word 0x05c0086e,0x0080
	write_word 0x05c00870,0x00c0
	write_word 0x05c00872,0x00c0
	write_word 0x05c00874,0x00c0
	write_word 0x05c00876,0x00c0
	write_word 0x05c00878,0x00c0
	write_word 0x05c0087a,0x00c0
	write_word 0x05c0087c,0x00c0
	write_word 0x05c0087e,0x00c0

	/* Erase fill 0 and a 16x16 erase window at (96,96) covering the sprite at
	 * (100,100)..(107,107).  The ERASE fills the surface the next draw uses,
	 * so an uncovered sprite pixel would persist across frames. */
	write_word 0x05d00006,0x0000	/* EWDR: pinned 0 */
	write_word 0x05d00008,0x1860	/* erase left: x=96 (12*8), y=96 */
	write_word 0x05d0000a,0x1c6f	/* erase right: x=112, y=111 */

	/* ---- The one-level call/return list ----------------------------------- */
	clear_cmd
	/* record 0 (0x05c00000): JP 2 call, CMDLINK 0x0008 -> 0x05c00040 */
	write_word 0x05c00000,0x2000	/* CMDCTRL: JP=010 jump call */
	write_word 0x05c00002,0x0008	/* CMDLINK: 8 * 8 = 0x40 */
	/* record 1 (0x05c00020): END, the call resume slot (call-site + 0x20) */
	write_word 0x05c00020,0x8000	/* END */
	/* record 2 (0x05c00040): the subroutine's JP 0 draw */
	write_word 0x05c00040,0x0000	/* CMDCTRL: JP=000 jump next */
	write_word 0x05c00042,0x0000	/* CMDLINK: ignored */
	write_word 0x05c00044,0x0020	/* CMDPMOD: colour mode 4, ECD 0 */
	write_word 0x05c00046,0x1200	/* CMDCOLR: bank 0x200 */
	write_word 0x05c00048,0x0100	/* CMDSRCA: byte 0x800 */
	write_word 0x05c0004a,0x0108	/* CMDSIZE: 8x8 */
	write_word 0x05c0004c,0x0064	/* CMDXA: x=100 */
	write_word 0x05c0004e,0x0064	/* CMDYA: y=100 */
	/* record 3 (0x05c00060): JP 3 return to the END resume slot */
	write_word 0x05c00060,0x3000	/* CMDCTRL: JP=011 jump return */

	/* r9 colour table, r10 palette phase, r11 loop count, r8 saved pad byte. */
	mov.l	.L_COLORS_PTR,r9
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

	/* D-pad Left subtracts one from the phase when it is at least one. */
	mov	r8,r0
	tst	#64,r0
	bf	.L_NO_LEFT
	cmp/eq	r2,r10
	bt	.L_NO_LEFT
	add	#-1,r10
.L_NO_LEFT:
	/* D-pad Right adds one to the phase. */
	mov	r8,r0
	tst	#128,r0
	bf	.L_NO_RIGHT
	add	#1,r10
.L_NO_RIGHT:
	/* Autonomous base step: the palette advances every loop without input. */
	add	#1,r10

	/* Rotate the four authored colours by phase % 4 and publish them at the
	 * four CRAM indices the sprite's dots compose to. */
	mov	r10,r0
	and	#3,r0
	shll2	r0
	mov.l	@(r0,r9),r3
	add	#4,r0
	and	#15,r0
	mov.l	@(r0,r9),r4
	add	#4,r0
	and	#15,r0
	mov.l	@(r0,r9),r5
	add	#4,r0
	and	#15,r0
	mov.l	@(r0,r9),r6
	store_word 0x05f00420,r3	/* CRAM[0x210] */
	store_word 0x05f00480,r4	/* CRAM[0x240] */
	store_word 0x05f00500,r5	/* CRAM[0x280] */
	store_word 0x05f00580,r6	/* CRAM[0x2c0] */

	/* Four-word record: magic, palette phase, sample dot, loop count. */
	immediate r1,0x06020400
	immediate r0,0x56534450
	mov.l	r0,@r1
	add	#4,r1
	mov.l	r10,@r1
	add	#4,r1
	immediate r0,0x0010
	mov.l	r0,@r1
	add	#4,r1
	mov.l	r11,@r1

	add	#1,r11
	scene_compose
	bra	.L_LOOP
	nop

	.balign 4
.L_COLORS:
	.long 0x001f	/* red   (R=31) */
	.long 0x03e0	/* green (G=31) */
	.long 0x7c00	/* blue  (B=31) */
	.long 0x7fff	/* white */
	.balign 4
.L_COLORS_PTR:
	.long .L_COLORS
	.balign 4
.L_SF:	.long 0x20100063
.L_IREG:	.long 0x20100001
.L_COMREG:	.long 0x2010001f
.L_OREG:	.long 0x20100025
