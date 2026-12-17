/* Original, rights-cleared profile-11 dual-plane NBG1 guest (Phase 60, plan 60-01).
 *
 * The guest drives NBG0 and NBG1 together through the public C contract.  It
 * writes one 16-colour cell plane per plane, three character cells and five
 * CRAM entries, a transparent VDP1 layer (EWDR 0, a 32x1 erase and an END
 * command) and then runs seven scenes, each ending in one composition trigger
 * and one captured frame:
 *
 *   1 map_base_1    dual plane, MPABN1=1, PRINA 0x0101: x=1 is the NBG0 green
 *                   dot (the equal-priority tie goes to NBG0).
 *   2 map_base_3    dual plane, MPABN1=3 (PNT at 0x6000, palette-2 character
 *                   0x202): the NBG1 plane moves to a different map base.
 *   3 scroll_0      PNT map 1 cell 0 is rewritten to 0x0000 and SCXIN1 stays 0,
 *                   so output x=2 reads a transparent dot.
 *   4 scroll_8      SCXIN1=8, so output x=2 reads cell 1 and shows the NBG1
 *                   palette-1 dot; only the NBG1 plane scrolls.
 *   5 priority_tie  PNT map 1 cell 0 is restored and SCXIN1 returns to 0 with
 *                   PRINA 0x0101, so x=1 is NBG0 green on the tie.
 *   6 n1on_off      the single-plane tile tuple with BGON=0x0001 (N1ON off)
 *                   and SCXIN0=0x0080 renders NBG0 alone from PNT cell 16.
 *   7 priority_nbg1 the full dual-plane tuple with PRINA 0x0201 (NBG1
 *                   priority 2, NBG0 priority 1) makes x=1 the NBG1 dot.
 *
 * The first scene must be a dual-plane frame because the presentation route
 * copies the first frame that becomes available.  The guest computes no
 * expected value: every expectation lives in the fixture manifest,
 * expected.json and the independent oracle.  The image is never committed; the
 * builder regenerates it under build/.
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

	/* Profile-11 dual-plane tuple.  MPABN1 (the NBG1 plane-A map number),
	 * PRINA (NBG1 priority in bits 10-8, NBG0 priority in bits 2-0) and SCXIN1
	 * (the independent NBG1 integer scroll) vary per scene; everything else is
	 * the pinned tuple from docs/nbg1-profile.md. */
	.macro nbg1_dual_plane_tuple mpabn1,prina,scxin1
	write_word 0x05f80000,0x8000	/* TVMD: display on */
	write_word 0x05f8000e,0x0000	/* RAMCTL: mode 0 */
	write_word 0x05f80010,0x0415	/* CYCA0L: NBG0 PN/CG, NBG1 PN/CG */
	write_word 0x05f80012,0xefff	/* CYCA0U */
	write_word 0x05f80018,0xffff	/* CYCB0L */
	write_word 0x05f8001a,0xffff	/* CYCB0U */
	write_word 0x05f80020,0x0003	/* BGON: N0ON + N1ON */
	write_word 0x05f80028,0x0000	/* CHCTLA: 16-colour cell, 1x1 */
	write_word 0x05f80030,0x8000	/* PNCN0: one word */
	write_word 0x05f80032,0x8000	/* PNCN1: one word */
	write_word 0x05f8003a,0x0000	/* PLSZ: 1x1 page */
	write_word 0x05f8003c,0x0000	/* MPOFN: map offset 0 */
	write_word 0x05f80040,0x0000	/* MPABN0: plane A map 0 */
	write_word 0x05f80042,0x0000	/* MPCDN0 */
	write_word 0x05f80044,\mpabn1	/* MPABN1: NBG1 plane A map number */
	write_word 0x05f80046,0x0000	/* MPCDN1 */
	write_word 0x05f80070,0x0000	/* SCXIN0 */
	write_word 0x05f80074,0x0000	/* SCYIN0 */
	write_word 0x05f80078,0x0001	/* ZMXIN0: zoom 1.0 */
	write_word 0x05f8007a,0x0000
	write_word 0x05f8007c,0x0001	/* ZMYIN0: zoom 1.0 */
	write_word 0x05f8007e,0x0000
	write_word 0x05f80080,\scxin1	/* SCXIN1: independent NBG1 scroll */
	write_word 0x05f80082,0x0000	/* SCXDN1 */
	write_word 0x05f80084,0x0000	/* SCYIN1 */
	write_word 0x05f80086,0x0000	/* SCYDN1 */
	write_word 0x05f80088,0x0001	/* ZMXIN1: zoom 1.0 */
	write_word 0x05f8008a,0x0000
	write_word 0x05f8008c,0x0001	/* ZMYIN1: zoom 1.0 */
	write_word 0x05f8008e,0x0000
	write_word 0x05f800e4,0x0000	/* CRAOFA: offset 0 */
	write_word 0x05f800f8,\prina	/* PRINA: NBG1/NBG0 priorities */
	write_word 0x05f800e0,0x0000	/* SPCTL: 16-bit indexed */
	write_word 0x05f800f0,0x0002	/* PRISA */
	write_word 0x05f800ec,0x0000	/* CCCTL */
	.endm

	/* Profile-7 single-plane tile tuple for the N1ON-off scene. */
	.macro nbg0_single_plane_tuple
	write_word 0x05f80000,0x8000	/* TVMD: display on */
	write_word 0x05f8000e,0x0000	/* RAMCTL: mode 0 */
	write_word 0x05f80010,0x04ef	/* CYCA0L: one PN + one CG read */
	write_word 0x05f80012,0xffff	/* CYCA0U */
	write_word 0x05f80018,0xffff	/* CYCB0L */
	write_word 0x05f8001a,0xffff	/* CYCB0U */
	write_word 0x05f80020,0x0001	/* BGON: N0ON only (N1ON off) */
	write_word 0x05f80028,0x0000	/* CHCTLA: 16-colour cell, 1x1 */
	write_word 0x05f80030,0x8000	/* PNCN0: one word */
	write_word 0x05f8003a,0x0000	/* PLSZ: 1x1 page */
	write_word 0x05f8003c,0x0000	/* MPOFN: map offset 0 */
	write_word 0x05f80040,0x0000	/* MPABN0: plane A map 0 */
	write_word 0x05f80042,0x0000	/* MPCDN0 */
	write_word 0x05f80044,0x003f	/* MPABN1: out of the selected map set */
	write_word 0x05f80070,0x0080	/* SCXIN0: integer scroll 128 */
	write_word 0x05f80074,0x0000	/* SCYIN0 */
	write_word 0x05f80078,0x0001	/* ZMXIN0: zoom 1.0 */
	write_word 0x05f8007a,0x0000
	write_word 0x05f8007c,0x0001	/* ZMYIN0: zoom 1.0 */
	write_word 0x05f8007e,0x0000
	write_word 0x05f800e4,0x0000	/* CRAOFA: offset 0 */
	write_word 0x05f800f8,0x0001	/* PRINA: NBG0 priority 1 */
	write_word 0x05f800e0,0x0000	/* SPCTL: 16-bit indexed */
	write_word 0x05f800f0,0x0002	/* PRISA */
	write_word 0x05f800ec,0x0000	/* CCCTL */
	.endm

_start:
	immediate r15,0x060f8000	/* bounded stack */
	immediate r0,0x000000f0		/* IMASK=0xF, S=0, T=0 */
	ldc	r0,sr
	mov	#0,r2			/* zero register for the wait loops */

	/* CRAM entries through the mode-0 word window at 0x05f00000. */
	write_word 0x05f00002,0x001f	/* CRAM[1]  palette 0 dot 1 */
	write_word 0x05f00004,0x03e0	/* CRAM[2]  palette 0 dot 2 */
	write_word 0x05f00006,0x7c00	/* CRAM[3]  palette 0 dot 3 */
	write_word 0x05f00024,0x03ff	/* CRAM[18] palette 1 dot 2 */
	write_word 0x05f00046,0x7c1f	/* CRAM[35] palette 2 dot 3 */

	/* Three 4bpp character cells: character 0x200 row 0 = 0x1203 (dots
	 * 1,2,0,3), character 0x201 row 0 = 0x0220 (dots 0,2,2,0) and character
	 * 0x202 row 0 = 0x3333 (dot 2 = 3). */
	write_word 0x05e04000,0x1203
	write_word 0x05e04020,0x0220
	write_word 0x05e04040,0x3333

	/* Pattern-name tables: map 0 cell 0 (NBG0), map 1 cells 0/1 (NBG1) and
	 * map 3 cell 0 (NBG1 at the second map base). */
	write_word 0x05e00000,0x0200
	write_word 0x05e02000,0x1201
	write_word 0x05e02002,0x1201
	write_word 0x05e06000,0x2202

	/* Transparent VDP1 layer: EWDR 0, a 32x1 erase and the END command. */
	write_word 0x05d00006,0x0000
	write_word 0x05d00008,0x0000
	write_word 0x05d0000a,0x0800
	write_word 0x05c00000,0x8000

	/* ---- Scene 1: map base 1, equal priorities ---------------------------- */
	.balign 4
	.global _map_base_1
_map_base_1:
	nbg1_dual_plane_tuple 0x0001,0x0101,0x0000
	scene_compose

	/* ---- Scene 2: map base 3 ---------------------------------------------- */
	.balign 4
	.global _map_base_3
_map_base_3:
	nbg1_dual_plane_tuple 0x0003,0x0101,0x0000
	scene_compose

	/* ---- Scene 3: independent scroll at 0 (cell 0 transparent) ------------ */
	.balign 4
	.global _scroll_0
_scroll_0:
	nbg1_dual_plane_tuple 0x0001,0x0101,0x0000
	write_word 0x05e02000,0x0000
	scene_compose

	/* ---- Scene 4: independent scroll at 8 (cell 1 shows) ------------------ */
	.balign 4
	.global _scroll_8
_scroll_8:
	nbg1_dual_plane_tuple 0x0001,0x0101,0x0008
	scene_compose

	/* ---- Scene 5: priority tie goes to NBG0 ------------------------------- */
	.balign 4
	.global _priority_tie
_priority_tie:
	nbg1_dual_plane_tuple 0x0001,0x0101,0x0000
	write_word 0x05e02000,0x1201
	scene_compose

	/* ---- Scene 6: N1ON off, NBG0 alone ------------------------------------ */
	.balign 4
	.global _n1on_off
_n1on_off:
	nbg0_single_plane_tuple
	write_word 0x05e00020,0x0200
	scene_compose

	/* ---- Scene 7: PRINA field split makes NBG1 win ------------------------ */
	.balign 4
	.global _priority_nbg1
_priority_nbg1:
	nbg1_dual_plane_tuple 0x0001,0x0201,0x0000
	write_word 0x05e02000,0x1201
	scene_compose

	immediate r0,0x000000f0
	ldc	r0,sr
	.balign 4
	.global _halt
_halt:
	sleep
	bra	_halt
	nop
