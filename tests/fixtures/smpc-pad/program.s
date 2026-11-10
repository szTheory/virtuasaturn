/* Original polling guest; all state and pixel changes follow real report loads. */
	.text
	.balign 4
	.global _start
_start:
	mov #0,r2
	mov #0,r4
	mov #0,r5
	mov #0,r6
	mov #0,r7
	mov.l .L_ADDR0,r1
	mov.l .L_VAL0,r0
	mov.w r0,@r1
	mov.l .L_ADDR1,r1
	mov.l .L_VAL1,r0
	mov.w r0,@r1
	mov.l .L_ADDR2,r1
	mov.l .L_VAL2,r0
	mov.w r0,@r1
	mov.l .L_ADDR3,r1
	mov.l .L_VAL3,r0
	mov.w r0,@r1
	mov.l .L_ADDR4,r1
	mov.l .L_VAL4,r0
	mov.w r0,@r1
	mov.l .L_ADDR5,r1
	mov.l .L_VAL5,r0
	mov.w r0,@r1
	mov.l .L_ADDR6,r1
	mov.l .L_VAL6,r0
	mov.w r0,@r1
	mov.l .L_ADDR7,r1
	mov.l .L_VAL7,r0
	mov.w r0,@r1
	mov.l .L_ADDR8,r1
	mov.l .L_VAL8,r0
	mov.w r0,@r1
	mov.l .L_ADDR9,r1
	mov.l .L_VAL9,r0
	mov.w r0,@r1
	mov.l .L_ADDR10,r1
	mov.l .L_VAL10,r0
	mov.w r0,@r1
	mov.l .L_ADDR11,r1
	mov.l .L_VAL11,r0
	mov.l r0,@r1
	mov.l .L_ADDR12,r1
	mov.l .L_VAL12,r0
	mov.l r0,@r1
	mov.l .L_ADDR13,r1
	mov.l .L_VAL13,r0
	mov.w r0,@r1
.L_LOOP:
	mov.l .L_SF,r1
.L_POLL:
	mov.b @r1,r0
	cmp/eq r2,r0
	bf .L_POLL
	mov #1,r0
	mov.b r0,@r1
	mov.l .L_IREG0,r1
	mov #0,r0
	mov.b r0,@r1
	add #2,r1
	mov #-54,r0
	mov.b r0,@r1
	add #2,r1
	mov #-16,r0
	mov.b r0,@r1
	mov.l .L_COMREG,r1
	mov #16,r0
	mov.b r0,@r1
	mov.l .L_SF,r1
.L_DONE:
	mov.b @r1,r0
	cmp/eq r2,r0
	bf .L_DONE
	mov.l .L_RESULT,r10
	mov.b r0,@r10
	add #1,r10
	mov.l .L_SR,r1
	mov.b @r1,r0
	mov.b r0,@r10
	add #1,r10
	mov.l .L_OREG,r1
	mov.b @r1,r0
	mov.b r0,@r10
	add #1,r10
	add #2,r1
	mov.b @r1,r0
	mov.b r0,@r10
	add #1,r10
	add #2,r1
	mov.b @r1,r8
	mov.b r8,@r10
	add #1,r10
	add #2,r1
	mov.b @r1,r9
	mov.b r9,@r10
	mov #-1,r0
	cmp/eq r0,r8
	bf .L_PRESSED
	cmp/eq r0,r9
	bf .L_PRESSED
	cmp/eq r2,r4
	bt .L_IDLE
	add #1,r7
	mov #3,r3
	mov.l .L_BLUE,r0
	bra .L_PAINT
	mov #0,r4
.L_IDLE:
	/* Retain release state/color after a release; initial idle remains black. */
	cmp/eq r2,r7
	bf .L_RELEASED
	mov #0,r3
	mov #0,r0
	bra .L_PAINT
	nop
.L_RELEASED:
	mov #3,r3
	mov.l .L_BLUE,r0
	bra .L_PAINT
	nop
.L_PRESSED:
	add #1,r6
	cmp/eq r2,r4
	bf .L_HOLD
	mov #1,r3
	mov.l .L_GREEN,r0
	bra .L_PAINT
	mov #1,r4
.L_HOLD:
	mov #2,r3
	mov.l .L_YELLOW,r0
.L_PAINT:
	mov.l .L_VRAM,r1
	mov.w r0,@r1
	add #1,r5
	mov.l .L_COUNTS,r10
	mov.l r5,@r10
	add #4,r10
	mov.l r6,@r10
	add #4,r10
	mov.l r7,@r10
	add #4,r10
	mov.l r3,@r10
	mov.l .L_WAIT,r11
	mov #0,r12
.L_DELAY:
	add #1,r12
	cmp/ge r11,r12
	bf .L_DELAY
	bra .L_LOOP
	nop
	.balign 4
.L_SF: .long 0x20100063
.L_SR: .long 0x20100061
.L_IREG0: .long 0x20100001
.L_COMREG: .long 0x2010001f
.L_OREG: .long 0x20100021
.L_RESULT: .long 0x06020000
.L_COUNTS: .long 0x06020008
.L_VRAM: .long 0x05e00000
.L_GREEN: .long 0x03e0
.L_YELLOW: .long 0x03ff
.L_BLUE: .long 0x7c00
.L_WAIT: .long 1024
.L_ADDR0: .long 0x05f80000
.L_VAL0: .long 0x00008000
.L_ADDR1: .long 0x05f8000e
.L_VAL1: .long 0x00000000
.L_ADDR2: .long 0x05f80010
.L_VAL2: .long 0x000044ef
.L_ADDR3: .long 0x05f80012
.L_VAL3: .long 0x0000ffff
.L_ADDR4: .long 0x05f80020
.L_VAL4: .long 0x00000101
.L_ADDR5: .long 0x05f80028
.L_VAL5: .long 0x00000032
.L_ADDR6: .long 0x05f8003c
.L_VAL6: .long 0x00000000
.L_ADDR7: .long 0x05f80070
.L_VAL7: .long 0x00000000
.L_ADDR8: .long 0x05f80072
.L_VAL8: .long 0x00000000
.L_ADDR9: .long 0x05f80074
.L_VAL9: .long 0x00000000
.L_ADDR10: .long 0x05f80076
.L_VAL10: .long 0x00000000
.L_ADDR11: .long 0x05f80078
.L_VAL11: .long 0x00010000
.L_ADDR12: .long 0x05f8007c
.L_VAL12: .long 0x00010000
.L_ADDR13: .long 0x05f800f8
.L_VAL13: .long 0x00000001
