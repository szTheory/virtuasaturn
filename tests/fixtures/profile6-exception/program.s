/* Original public-runner guest for the profile-6 exception proof.
 * Vector numbers and saved-PC expectations follow the public SH-2 CPU
 * references retained in Phase 22; this is a software-model observation. */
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

	.global _trap_site
_trap_site:
	trapa	#32
	.global _trap_return
_trap_return:
	mov.l	.L_result,r4
	mov.l	.L_trap_return_marker,r0
	mov.l	r0,@(12,r4)

	.global _general_fault
_general_fault:
	.word	0x0000
	.global _general_resume
_general_resume:
	mov.l	.L_result,r4
	mov.l	.L_general_return_marker,r0
	mov.l	r0,@(28,r4)

	.global _slot_branch
_slot_branch:
	bra	_slot_target
	.global _slot_bad_slot
_slot_bad_slot:
	trapa	#33
	.global _slot_fallthrough
_slot_fallthrough:
	bra	_slot_fallthrough
	nop

	.global _slot_target
_slot_target:
	mov.l	.L_result,r4
	mov.l	.L_slot_return_marker,r0
	mov.l	r0,@(44,r4)
	mov.l	.L_final_marker,r0
	mov.l	r0,@(48,r4)
	sleep
	.global _after_sleep
_after_sleep:
	bra	_after_sleep
	nop

	.balign 4
.L_stack_top:
	.long	__stack_top
.L_vbr:
	.long	0x06004100
.L_initial_sr:
	.long	0x000000f0
.L_result:
	.long	0x06020000
.L_trap_handler_marker:
	.long	0x54524150
.L_general_handler_marker:
	.long	0x47454e49
.L_slot_handler_marker:
	.long	0x534c4f54
.L_trap_return_marker:
	.long	0x54525231
.L_general_return_marker:
	.long	0x47455231
.L_slot_return_marker:
	.long	0x534c5231
.L_final_marker:
	.long	0x46494e31

	/* VBR = 0x06004100. SH-2 HW Manual Table 5.3 maps vector 4 to
	 * offset 0x10 and vector 6 to 0x18; TRAPA #32 uses 4*32 = 0x80. */
	.org	0x100
	.global __vector_base
__vector_base:
	.long	0,0,0,0
	.long	_general_illegal_handler
	.long	0
	.long	_slot_illegal_handler
	.space	0x64
	.long	_trap_handler

	/* Handler slots are fixed by source layout and checked against ELF symbols. */
	.org	0x200
	.global _trap_handler
	.type _trap_handler,@function
_trap_handler:
	mov.l	.L_trap_result,r4
	mov.l	.L_trap_marker,r0
	mov.l	r0,@r4
	mov.l	@r15,r1
	mov.l	r1,@(4,r4)
	mov.l	@(4,r15),r2
	mov.l	r2,@(8,r4)
	rte
	nop
	.balign 4
.L_trap_result:
	.long	0x06020000
.L_trap_marker:
	.long	0x54524150

	.org	0x240
	.global _general_illegal_handler
	.type _general_illegal_handler,@function
_general_illegal_handler:
	mov.l	.L_general_result,r4
	mov.l	.L_general_marker,r0
	mov.l	r0,@(16,r4)
	mov.l	@r15,r1
	mov.l	r1,@(20,r4)
	mov.l	@(4,r15),r2
	mov.l	r2,@(24,r4)
	/* Preserve the original saved PC above, then return after the bad word. */
	mov.l	.L_general_resume_value,r0
	mov.l	r0,@r15
	rte
	nop
	.balign 4
.L_general_result:
	.long	0x06020000
.L_general_marker:
	.long	0x47454e49
.L_general_resume_value:
	.long	_general_resume

	.org	0x280
	.global _slot_illegal_handler
	.type _slot_illegal_handler,@function
_slot_illegal_handler:
	mov.l	.L_slot_result,r4
	mov.l	.L_slot_marker,r0
	mov.l	r0,@(32,r4)
	mov.l	@r15,r1
	mov.l	r1,@(36,r4)
	mov.l	@(4,r15),r2
	mov.l	r2,@(40,r4)
	rte
	nop
	.balign 4
.L_slot_result:
	.long	0x06020000
.L_slot_marker:
	.long	0x534c4f54
