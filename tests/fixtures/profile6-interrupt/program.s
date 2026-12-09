/* Original, rights-cleared profile-6 interrupt guest (Phase 27, plan 27-01).
 * The guest sets SP/VBR, masks V-Blank-IN and enables V-Blank-OUT, H-Blank-IN
 * and Timer 0, then SLEEPs. Two synthetic frames complete: V-Blank-OUT counts
 * frames and sets the done word on frame 2; H-Blank-IN counts 526 HBlanks;
 * Timer 0 (T0C = 101) counts twice and marks line 100. The terminal SLEEP
 * runs with SR I3-I0 = 15, so the guest stops under the existing
 * WAITING_FOR_INTERRUPT reason. This is a software-model observation, not
 * Saturn hardware evidence. */
	.section .text
	.balign 4
	.global _start
	.type _start,@function
_start:
	mov.l	.L_stack_top,r15
	mov.l	.L_vbr,r0
	ldc	r0,vbr
	mov.l	.L_initial_sr,r0
	ldc	r0,sr
	mov.l	.L_result,r4
	mov	#0,r0
	mov	#17,r5
.L_clear_results:
	mov.l	r0,@r4
	add	#4,r4
	dt	r5
	bf	.L_clear_results
	clrt
	mov.l	.L_ims_addr,r1
	mov.l	.L_ims_value,r0
	mov.l	r0,@r1
	mov.l	.L_t0c_addr,r1
	mov.l	.L_t0c_value,r0
	mov.l	r0,@r1
	mov.l	.L_t1md_addr,r1
	mov.l	.L_t1md_value,r0
	mov.l	r0,@r1
	mov.l	.L_result,r4
_sleep_loop:
	sleep
_after_sleep:
	bra	_check
	nop
	.global _check
_check:
	mov.l	@(16,r4),r0
	cmp/eq	#1,r0
	bt	_done
	bra	_sleep_loop
	nop
	.global _done
_done:
	mov.l	.L_completion_marker,r0
	mov.l	r0,@(12,r4)
	mov.l	.L_terminal_sr,r0
	ldc	r0,sr
	sleep
	.global _after_terminal
_after_terminal:
	bra	_after_terminal
	nop

	/* VBR = 0x06004100. Vector 0x40..0x43 map to VBR + 4*n. */
	.org	0x200
	.global __vector_base
__vector_base:
	.long	_vblank_in_handler
	.long	_vblank_out_handler
	.long	_hblank_handler
	.long	_timer0_handler

	.org	0x300
	.global _vblank_in_handler
	.type _vblank_in_handler,@function
_vblank_in_handler:
	mov.l	.L_error_marker,r0
	mov.l	.L_error_addr,r1
	mov.l	r0,@r1
	rte
	nop
	.balign 4
.L_error_marker:
	.long	0x45525252
.L_error_addr:
	.long	0x0602001c

	.global _vblank_out_handler
	.type _vblank_out_handler,@function
_vblank_out_handler:
	mov.l	.L_vbout_result,r1
	mov.l	@r1,r0
	add	#1,r0
	mov.l	r0,@r1
	cmp/eq	#2,r0
	bf	.L_vbout_return
	mov.l	.L_done_result,r1
	mov.l	.L_one,r0
	mov.l	r0,@r1
.L_vbout_return:
	rte
	nop
	.balign 4
.L_vbout_result:
	.long	0x06020004
.L_done_result:
	.long	0x06020010
.L_one:
	.long	0x00000001

	.global _hblank_handler
	.type _hblank_handler,@function
_hblank_handler:
	mov.l	.L_hblank_result,r1
	mov.l	@r1,r0
	add	#1,r0
	mov.l	r0,@r1
	mov.l	.L_hblank_marker,r0
	mov.l	.L_hblank_marker_addr,r1
	mov.l	r0,@r1
	rte
	nop
	.balign 4
.L_hblank_result:
	.long	0x06020000
.L_hblank_marker:
	.long	0x48424c4b
.L_hblank_marker_addr:
	.long	0x06020018

	.global _timer0_handler
	.type _timer0_handler,@function
_timer0_handler:
	mov.l	.L_timer_result,r1
	mov.l	@r1,r0
	add	#1,r0
	mov.l	r0,@r1
	mov.l	.L_timer_marker,r0
	mov.l	.L_timer_marker_addr,r1
	mov.l	r0,@r1
	rte
	nop
	.balign 4
.L_timer_result:
	.long	0x06020008
.L_timer_marker:
	.long	0x54304d4b
.L_timer_marker_addr:
	.long	0x06020014

	.balign 4
.L_stack_top:
	.long	0x06100000
.L_vbr:
	.long	0x06004100
.L_initial_sr:
	.long	0x00000000
.L_result:
	.long	0x06020000
.L_ims_addr:
	.long	0x25fe00a0
.L_ims_value:
	.long	0x0000bff1
.L_t0c_addr:
	.long	0x25fe0090
.L_t0c_value:
	.long	0x00000065
.L_t1md_addr:
	.long	0x25fe0098
.L_t1md_value:
	.long	0x00000001
.L_completion_marker:
	.long	0x434f4d50
.L_terminal_sr:
	.long	0x000000f0
