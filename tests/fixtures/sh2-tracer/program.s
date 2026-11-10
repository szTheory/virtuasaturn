/* Original semantic tracer, authored for the bounded direct-load profile. */
	.text
	.balign 4
	.global _start
	.type _start,@function

_start:
	/* Immediate and register arithmetic; result 0x00000080. */
	mov	#127,r0
	mov	r0,r1
	add	#1,r0
	mov.l	.L_ADDR_ARITH,r2
	mov.l	r0,@r2

	/* Signed byte load after a byte store; result 0xffffffff. */
	mov	#-1,r3
	mov.l	.L_ADDR_BYTE,r4
	mov.b	r3,@r4
	mov.b	@r4,r5
	mov.l	.L_ADDR_BYTE_RESULT,r6
	mov.l	r5,@r6

	/* Signed word load after a word store; result 0xffffff80. */
	mov	#-128,r3
	mov.l	.L_ADDR_WORD,r4
	mov.w	r3,@r4
	mov.w	@r4,r5
	mov.l	.L_ADDR_WORD_RESULT,r6
	mov.l	r5,@r6

	/* Compose 12 34 56 78 using byte/word writes, then read both views. */
	mov.l	.L_ADDR_COMPOSE,r2
	mov	#18,r1
	mov.b	r1,@r2
	add	#1,r2
	mov	#52,r1
	mov.b	r1,@r2
	add	#1,r2
	mov.w	.L_WORD_5678,r1
	mov.w	r1,@r2
	mov.l	.L_ADDR_COMPOSE,r2
	mov.l	@r2,r3
	mov.l	.L_ADDR_COMPOSE_RESULT,r4
	mov.l	r3,@r4
	mov.l	.L_ADDR_COMPOSE_ALIAS,r5
	mov.l	@r5,r6
	mov.l	.L_ADDR_ALIAS_RESULT,r7
	mov.l	r6,@r7

	/* Comparison path: EQ/GE update T and both BT/BF taken states matter. */
	mov	#40,r9
	mov	#2,r10
	add	r9,r10
	mov	#-1,r3
	mov	#-128,r5
	cmp/eq	r3,r3
	bf	.L_COMPARE_BAD
	bt	.L_COMPARE_EQUAL
	bra	.L_COMPARE_BAD
	nop
.L_COMPARE_EQUAL:
	cmp/eq	r3,r5
	bt	.L_COMPARE_BAD
	cmp/ge	r5,r3
	bf	.L_COMPARE_BAD
	bt	.L_COMPARE_SIGNED
	bra	.L_COMPARE_BAD
	nop
.L_COMPARE_SIGNED:
	cmp/ge	r3,r5
	bt	.L_COMPARE_BAD
	bf	.L_COMPARE_GOOD
	bra	.L_COMPARE_BAD
	nop
.L_COMPARE_GOOD:
	mov	r10,r0
	bra	.L_COMPARE_DONE
	nop
.L_COMPARE_BAD:
	mov	#0,r0
.L_COMPARE_DONE:
	mov.l	.L_ADDR_COMPARE_RESULT,r1
	mov.l	r0,@r1

	/* Additional not-taken BT and BF checks preserve the good result. */
	cmp/eq	r3,r5
	bt	.L_BAD_BRANCH_RESULT
	cmp/ge	r5,r3
	bf	.L_BAD_BRANCH_RESULT
	bra	.L_DELAYED_BRANCH
	nop

.L_BAD_BRANCH_RESULT:
	/* A failed condition overwrites the comparison golden with zero. */
	mov.l	.L_ADDR_COMPARE_RESULT,r1
	mov	#0,r0
	mov.l	r0,@r1
	bra	.L_BAD_BRANCH_RESULT
	nop

/* BRA executes its non-control slot before arriving at the target. */
.L_DELAYED_BRANCH:
	mov	#1,r0
	bra	.L_BRA_TARGET
	mov	#2,r0
.L_BRA_SKIPPED:
	mov	#0,r0
.L_BRA_TARGET:
	mov.l	.L_ADDR_BRA_RESULT,r1
	mov.l	r0,@r1

/* BSR and RTS each execute a non-control delay slot. */
	bsr	.L_BSR_SUBROUTINE
	mov	#5,r2
.L_AFTER_BSR:
	mov.l	.L_ADDR_BSR_SLOT_RESULT,r3
	mov.l	r2,@r3
	mov.l	.L_ADDR_BSR_SUB_RESULT,r3
	mov.l	r4,@r3
	mov.l	.L_ADDR_BSR_RTS_SLOT_RESULT,r3
	mov.l	r5,@r3

/* JSR @Rn and RTS exercise the same generic delayed-branch path. */
	mov.l	.L_JSR_SUBROUTINE_ADDRESS,r1
	jsr	@r1
	mov	#9,r8
.L_AFTER_JSR:
	mov.l	.L_ADDR_JSR_SLOT_RESULT,r3
	mov.l	r8,@r3
	mov.l	.L_ADDR_JSR_SUB_RESULT,r3
	mov.l	r9,@r3
	mov.l	.L_ADDR_JSR_RTS_SLOT_RESULT,r3
	mov.l	r10,@r3

	/* Word PC-relative sign extension has its own literal observation. */
	mov.w	.L_WORD_NEGATIVE,r11
	mov.l	.L_ADDR_WORD_LITERAL_RESULT,r12
	mov.l	r11,@r12
	nop
	sleep

.L_BSR_SUBROUTINE:
	mov	#42,r4
	rts
	mov	#7,r5

.L_JSR_SUBROUTINE:
	mov	#23,r9
	rts
	mov	#11,r10

	.balign 4
.L_ADDR_ARITH:
	.long	0x06020000
.L_ADDR_BYTE:
	.long	0x06020004
.L_ADDR_BYTE_RESULT:
	.long	0x06020008
.L_ADDR_WORD:
	.long	0x0602000c
.L_ADDR_WORD_RESULT:
	.long	0x06020010
.L_ADDR_COMPOSE:
	.long	0x06020014
.L_ADDR_COMPOSE_RESULT:
	.long	0x06020018
.L_ADDR_COMPOSE_ALIAS:
	.long	0x26020014
.L_ADDR_ALIAS_RESULT:
	.long	0x0602001c
.L_ADDR_COMPARE_RESULT:
	.long	0x06020020
.L_ADDR_BRA_RESULT:
	.long	0x06020024
.L_ADDR_BSR_SLOT_RESULT:
	.long	0x06020028
.L_ADDR_BSR_SUB_RESULT:
	.long	0x0602002c
.L_ADDR_BSR_RTS_SLOT_RESULT:
	.long	0x06020030
.L_ADDR_JSR_SLOT_RESULT:
	.long	0x06020034
.L_ADDR_JSR_SUB_RESULT:
	.long	0x06020038
.L_ADDR_JSR_RTS_SLOT_RESULT:
	.long	0x0602003c
.L_ADDR_WORD_LITERAL_RESULT:
	.long	0x06020040
.L_WORD_5678:
	.word	0x5678
.L_WORD_NEGATIVE:
	.word	0xff80
	.balign 4
.L_JSR_SUBROUTINE_ADDRESS:
	.long	.L_JSR_SUBROUTINE

	.size _start,.-_start
