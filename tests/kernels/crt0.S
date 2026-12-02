/* Start-up for the SH-2 comparison kernels. Linked first so _start is the
 * image base. Uses only forms the core already executes (mov.l PC-relative,
 * jsr with a nop slot, sleep, bra), so a kernel's first failure on a profile
 * lands inside the kernel, not in start-up code. The call is jsr through a
 * literal because the assembler refuses a bsr to an undefined symbol. This
 * target prefixes C symbols with an underscore, so C kernel_main is _kernel_main. */
	.section .text
	.balign 4
	.global _start
	.type _start,@function
_start:
	mov.l	.L_stack_top,r15
	mov.l	.L_kernel_main,r0
	jsr	@r0
	nop
	sleep
.L_halt:
	bra	.L_halt
	nop
	.balign 4
.L_stack_top:
	.long	__stack_top
.L_kernel_main:
	.long	_kernel_main
