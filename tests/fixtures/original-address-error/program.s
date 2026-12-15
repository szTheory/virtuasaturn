/* Original, rights-cleared profile-10 address-error guest (Phase 53, plan 53-02).
 *
 * The guest installs a WorkRAM vector table at 0x060E0100 whose vector-9 word
 * (VBR+0x24 = 0x060E0124) holds _address_error_handler, sets a bounded stack at
 * 0x060F8000 and runs three fault scenes through one handler that distinguishes
 * them with a scene-counter word at 0x060E0000:
 *   0 data alignment: a word load from an odd WorkRAM address 0x060E0101; the
 *     handler fixes r0 to the aligned address 0x060E0100.
 *   1 data range: a long load from 0x06100000, outside the admitted WorkRAM-H
 *     window; the handler fixes r0 to the in-window address 0x060E0104.
 *   2 fetch fault: a delayed branch (JMP @R0) to the odd address
 *     _fetch_recovery+1; the handler rewrites the stacked PC to _fetch_recovery.
 * The handler copies the stacked PC (SP+0), the stacked SR (SP+4) and the live
 * SR to per-scene WorkRAM sentinels, records the scene kind and progress, then
 * returns with RTE (a delayed branch, so a NOP follows it). After the three
 * recoveries the guest writes the pinned profile-9-inherited tile tuple, one
 * CRAM entry, one character cell and one PNT cell, triggers FBCR and polls
 * EDSR, then executes SLEEP (0x001B) as its terminal marker. The guest computes
 * no expected value: every expectation lives in the fixture manifest,
 * expected.json and the independent oracle.
 *
 * This is a software-model observation, not Saturn hardware evidence. The image
 * is never committed; the builder regenerates it under build/.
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
	 * then the composition wait. r2 is the zero register and is never clobbered. */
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
	immediate r1,0x060E0100		/* VBR: WorkRAM vector table */
	ldc	r1,vbr
	immediate r2,0x060E0124		/* vector 9 (VBR+0x24) */
	immediate r0,_address_error_handler
	mov.l	r0,@r2
	immediate r15,0x060F8000	/* bounded stack */
	immediate r0,0x000000f0		/* IMASK=0xF, S=0, T=0 */
	ldc	r0,sr

	/* Pre-write the data the recovered loads read. */
	immediate r2,0x060E0100
	immediate r0,0x00001234
	mov.w	r0,@r2
	immediate r2,0x060E0104
	immediate r0,0x89abcdef
	mov.l	r0,@r2

	/* ---- Scene 0: data alignment fault ----------------------------------- */
	immediate r2,0x060E0000
	mov	#0,r0
	mov.w	r0,@r2
	immediate r0,0x060E0101		/* odd WorkRAM word address */
	.global _scene0_fault
_scene0_fault:
	mov.w	@r0,r1			/* data alignment fault */

	/* ---- Scene 1: data range fault --------------------------------------- */
	immediate r2,0x060E0000
	mov	#1,r0
	mov.w	r0,@r2
	immediate r0,0x06100000		/* outside the admitted WorkRAM-H window */
	.global _scene1_fault
_scene1_fault:
	mov.l	@r0,r1			/* data range fault */

	/* ---- Scene 2: fetch fault through a delayed branch ------------------- */
	immediate r2,0x060E0000
	mov	#2,r0
	mov.w	r0,@r2
	immediate r0,_fetch_recovery+1	/* odd fetch target */
	jmp	@r0
	nop

	.balign 4
	.global _fetch_recovery
_fetch_recovery:
	/* Minimal profile-9-inherited tile frame. */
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

	write_word 0x05f80000,0x8000	/* TVMD: display on */
	write_word 0x05f8000e,0x0000	/* RAMCTL: mode 0 */
	write_word 0x05f80010,0x04ef	/* CYCA0L */
	write_word 0x05f80012,0xffff	/* CYCA0U */
	write_word 0x05f80018,0xffff	/* CYCB0L */
	write_word 0x05f8001a,0xffff	/* CYCB0U */
	write_word 0x05f80020,0x0001	/* BGON: N0ON */
	write_word 0x05f80028,0x0000	/* CHCTLA: 16-colour cell */
	write_word 0x05f80030,0x8000	/* PNCN0: one word */
	write_word 0x05f8003a,0x0000	/* PLSZ: 1x1 page */
	write_word 0x05f8003c,0x0000	/* MPOFN: map offset 0 */
	write_word 0x05f80040,0x0000	/* MPABN0 */
	write_word 0x05f80042,0x0000	/* MPCDN0 */
	write_word 0x05f80070,0x0080	/* SCXIN0: integer scroll 128 */
	write_word 0x05f80074,0x0000	/* SCYIN0 */
	write_word 0x05f80078,0x0001	/* ZMXIN0 */
	write_word 0x05f8007a,0x0000
	write_word 0x05f8007c,0x0001	/* ZMYIN0 */
	write_word 0x05f8007e,0x0000
	write_word 0x05f800e4,0x0000	/* CRAOFA */
	write_word 0x05f800ec,0x0000	/* CCCTL */
	write_word 0x05f800e0,0x0001	/* SPCTL: SPTYPE 1 */
	write_word 0x05f800f8,0x0001	/* PRINA: priority 1 (opaque tile) */
	write_word 0x05f800f0,0x0100	/* PRISA: register 1 priority 1 */

	write_word 0x05f00002,0x0000	/* CRAM[1] opaque black */
	write_word 0x05f00004,0x001f	/* CRAM[2] red */
	write_word 0x05f00006,0x03e0	/* CRAM[3] green */
	write_word 0x05e02000,0x1203	/* character 0x100 row 0: dots 1,2,0,3 */
	write_word 0x05e00020,0x0100	/* PNT cell 16 -> character 0x100 */

	write_word 0x05d00006,0x0000	/* EWDR */
	write_word 0x05d00008,0x0000	/* erase left/top */
	write_word 0x05d0000a,0x0800	/* erase right: 32x1 */
	write_word 0x05c00000,0x8000	/* END command: no sprite layer */
	scene_compose

	immediate r0,0x000000f0
	ldc	r0,sr
.L_HALT:
	sleep
	bra	.L_HALT
	nop

	/* ---- Address-error handler (vector 9) -------------------------------- */
	.balign 4
	.global _address_error_handler
	.type _address_error_handler,@function
_address_error_handler:
	mov.l	.L_h_scene,r2		/* scene counter address */
	mov.w	@r2,r3			/* scene index 0..2 */
	mov.l	@r15,r4			/* stacked PC (SP+0) */
	mov.l	@(4,r15),r5		/* stacked SR (SP+4) */
	stc	sr,r6			/* live SR at entry */
	mov	#0,r7
	cmp/eq	r7,r3
	bt	.L_h0
	mov	#1,r7
	cmp/eq	r7,r3
	bt	.L_h1
	bra	.L_h2
	nop
.L_h0:
	mov.l	.L_h_rec0,r7
	mov.l	r4,@r7
	mov.l	r5,@(4,r7)
	mov.l	r6,@(8,r7)
	mov.l	.L_h_val0,r2
	mov.l	r2,@(12,r7)
	mov.l	.L_h_progress,r7
	mov.w	r2,@r7
	mov.l	.L_h_align_word,r0	/* fix the faulting data register */
	rte
	nop
.L_h1:
	mov.l	.L_h_rec1,r7
	mov.l	r4,@r7
	mov.l	r5,@(4,r7)
	mov.l	r6,@(8,r7)
	mov.l	.L_h_val1,r2
	mov.l	r2,@(12,r7)
	mov.l	.L_h_progress,r7
	mov.w	r2,@r7
	mov.l	.L_h_align_long,r0	/* fix the faulting data register */
	rte
	nop
.L_h2:
	mov.l	.L_h_rec2,r7
	mov.l	r4,@r7
	mov.l	r5,@(4,r7)
	mov.l	r6,@(8,r7)
	mov.l	.L_h_val2,r2
	mov.l	r2,@(12,r7)
	mov.l	.L_h_progress,r7
	mov.w	r2,@r7
	mov	#-2,r7
	and	r7,r4			/* stacked PC -> aligned instruction address */
	mov.l	r4,@r15
	rte
	nop

	.balign 4
.L_h_scene:	.long 0x060E0000
.L_h_progress:	.long 0x060E0002
.L_h_rec0:	.long 0x060E0010
.L_h_rec1:	.long 0x060E0020
.L_h_rec2:	.long 0x060E0030
.L_h_val0:	.long 1
.L_h_val1:	.long 2
.L_h_val2:	.long 3
.L_h_align_word:	.long 0x060E0100
.L_h_align_long:	.long 0x060E0104
