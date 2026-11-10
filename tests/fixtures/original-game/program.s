/* Original four-cell game. No SDK, fonts, firmware or external assets. */
.text
.balign 4
.global _start
_start:
 mov #0,r2
 mov.l .L_VRAM,r1
 mov.l .L_CLEAR,r3
 mov #0,r0
 mov #0,r4
.L_CLEAR_LOOP:
 mov.w r0,@r1
 add #2,r1
 add #1,r4
 cmp/ge r3,r4
 bf .L_CLEAR_LOOP
 mov.l .L_REG0,r1
 mov.l .L_VALUE0,r0
 mov.w r0,@r1
 mov.l .L_REG1,r1
 mov.l .L_VALUE1,r0
 mov.w r0,@r1
 mov.l .L_REG2,r1
 mov.l .L_VALUE2,r0
 mov.w r0,@r1
 mov.l .L_REG3,r1
 mov.l .L_VALUE3,r0
 mov.w r0,@r1
 mov.l .L_REG4,r1
 mov.l .L_VALUE4,r0
 mov.w r0,@r1
 mov.l .L_REG5,r1
 mov.l .L_VALUE5,r0
 mov.w r0,@r1
 mov.l .L_REG6,r1
 mov.l .L_VALUE6,r0
 mov.w r0,@r1
 mov.l .L_REG7,r1
 mov.l .L_VALUE7,r0
 mov.w r0,@r1
 mov.l .L_REG8,r1
 mov.l .L_VALUE8,r0
 mov.w r0,@r1
 mov.l .L_REG9,r1
 mov.l .L_VALUE9,r0
 mov.w r0,@r1
 mov.l .L_REG10,r1
 mov.l .L_VALUE10,r0
 mov.l r0,@r1
 mov.l .L_REG11,r1
 mov.l .L_VALUE11,r0
 mov.l r0,@r1
 mov.l .L_REG12,r1
 mov.l .L_VALUE12,r0
 mov.w r0,@r1
 mov.l .L_REG13,r1
 mov.l .L_VALUE13,r0
 mov.w r0,@r1
 mov #1,r8
 mov #0,r9
 mov #0,r10
 mov #0,r11
 mov #0,r12
 mov #0,r13
 mov #0,r14
 bra .L_DRAW
 nop
.balign 4
.L_VRAM: .long 0x05e00000
.L_CLEAR: .long 131072
.L_REG0: .long 100139022
.L_VALUE0: .long 0
.L_REG1: .long 100139024
.L_VALUE1: .long 17647
.L_REG2: .long 100139026
.L_VALUE2: .long 65535
.L_REG3: .long 100139040
.L_VALUE3: .long 257
.L_REG4: .long 100139048
.L_VALUE4: .long 50
.L_REG5: .long 100139068
.L_VALUE5: .long 0
.L_REG6: .long 100139120
.L_VALUE6: .long 0
.L_REG7: .long 100139122
.L_VALUE7: .long 0
.L_REG8: .long 100139124
.L_VALUE8: .long 0
.L_REG9: .long 100139126
.L_VALUE9: .long 0
.L_REG10: .long 100139128
.L_VALUE10: .long 65536
.L_REG11: .long 100139132
.L_VALUE11: .long 65536
.L_REG12: .long 100139256
.L_VALUE12: .long 1
.L_REG13: .long 100139008
.L_VALUE13: .long 32768
.L_SAMPLE:
 mov.l .L_SF,r1
.L_WAIT_SF:
 mov.b @r1,r0
 cmp/eq r2,r0
 bf .L_WAIT_SF
 mov #1,r0
 mov.b r0,@r1
 mov.l .L_IREG,r1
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
.L_WAIT_DONE:
 mov.b @r1,r0
 cmp/eq r2,r0
 bf .L_WAIT_DONE
 mov.l .L_OREG,r1
 mov.b @r1,r0
 mov #0,r14
 mov #-65,r3
 cmp/eq r3,r0
 bf .L_NOT_LEFT
 mov #4,r14
.L_NOT_LEFT:
 mov #-5,r3
 cmp/eq r3,r0
 bf .L_DECODED
 mov #32,r14
.L_DECODED:
 cmp/eq r12,r14
 bt .L_PUBLISH
 mov r14,r12
 mov #4,r3
 cmp/eq r3,r14
 bf .L_COLLECT
 mov #0,r8
 bra .L_DRAW
 nop
.L_COLLECT:
 mov #32,r3
 cmp/eq r3,r14
 bf .L_PUBLISH
 cmp/eq r2,r8
 bf .L_PUBLISH
 mov #1,r9
 mov #1,r10
 bra .L_DRAW
 nop
.L_PUBLISH:
 mov.l .L_RECORD,r1
 add #4,r1
 mov #1,r0
 mov.l r0,@r1
 add #4,r1
 mov.l r8,@r1
 add #4,r1
 mov.l r9,@r1
 add #4,r1
 mov.l r10,@r1
 add #4,r1
 mov.l r11,@r1
 add #4,r1
 mov.l r12,@r1
 add #4,r1
 mov.l r13,@r1
 mov.l .L_RECORD,r1
 mov.l .L_MAGIC,r0
 mov.l r0,@r1
 add #1,r13
 mov.l .L_DELAY,r3
 mov #0,r4
.L_DELAY_LOOP:
 add #1,r4
 cmp/ge r3,r4
 bf .L_DELAY_LOOP
 bra .L_SAMPLE
 nop
.balign 4
.L_SF: .long 0x20100063
.L_IREG: .long 0x20100001
.L_COMREG: .long 0x2010001f
.L_OREG: .long 0x20100025
.L_RECORD: .long 0x06020000
.L_MAGIC: .long 0x56534739
.L_DELAY: .long 1024
.L_DRAW:
 mov.l .L_RECTADDR0,r1
 mov.l .L_RECTCOLOR0,r0
 mov #48,r3
 mov #32,r4
 bsr .L_RECT
 nop
 mov.l .L_RECTADDR1,r1
 mov.l .L_RECTCOLOR1,r0
 mov #16,r3
 mov #16,r4
 bsr .L_RECT
 nop
 mov #0,r0
 cmp/eq r0,r8
 bf .L_PLAYER0_DONE
 mov.l .L_RECTADDR2,r1
 mov.l .L_RECTCOLOR2,r0
 mov #16,r3
 mov #16,r4
 bsr .L_RECT
 nop
.L_PLAYER0_DONE:
 mov.l .L_RECTADDR3,r1
 mov.l .L_RECTCOLOR3,r0
 mov #8,r3
 mov #8,r4
 bsr .L_RECT
 nop
 cmp/eq r2,r9
 bt .L_TOKEN0_DONE
 mov.l .L_RECTADDR4,r1
 mov.l .L_RECTCOLOR4,r0
 mov #8,r3
 mov #8,r4
 bsr .L_RECT
 nop
.L_TOKEN0_DONE:
 mov.l .L_RECTADDR5,r1
 mov.l .L_RECTCOLOR5,r0
 mov #48,r3
 mov #32,r4
 bsr .L_RECT
 nop
 mov.l .L_RECTADDR6,r1
 mov.l .L_RECTCOLOR6,r0
 mov #16,r3
 mov #16,r4
 bsr .L_RECT
 nop
 mov #1,r0
 cmp/eq r0,r8
 bf .L_PLAYER1_DONE
 mov.l .L_RECTADDR7,r1
 mov.l .L_RECTCOLOR7,r0
 mov #16,r3
 mov #16,r4
 bsr .L_RECT
 nop
.L_PLAYER1_DONE:
 mov.l .L_RECTADDR8,r1
 mov.l .L_RECTCOLOR8,r0
 mov #48,r3
 mov #32,r4
 bsr .L_RECT
 nop
 mov.l .L_RECTADDR9,r1
 mov.l .L_RECTCOLOR9,r0
 mov #16,r3
 mov #16,r4
 bsr .L_RECT
 nop
 mov #2,r0
 cmp/eq r0,r8
 bf .L_PLAYER2_DONE
 mov.l .L_RECTADDR10,r1
 mov.l .L_RECTCOLOR10,r0
 mov #16,r3
 mov #16,r4
 bsr .L_RECT
 nop
.L_PLAYER2_DONE:
 mov.l .L_RECTADDR11,r1
 mov.l .L_RECTCOLOR11,r0
 mov #8,r3
 mov #8,r4
 bsr .L_RECT
 nop
 mov.l .L_RECTADDR12,r1
 mov.l .L_RECTCOLOR12,r0
 mov #48,r3
 mov #32,r4
 bsr .L_RECT
 nop
 mov.l .L_RECTADDR13,r1
 mov.l .L_RECTCOLOR13,r0
 mov #16,r3
 mov #16,r4
 bsr .L_RECT
 nop
 mov #3,r0
 cmp/eq r0,r8
 bf .L_PLAYER3_DONE
 mov.l .L_RECTADDR14,r1
 mov.l .L_RECTCOLOR14,r0
 mov #16,r3
 mov #16,r4
 bsr .L_RECT
 nop
.L_PLAYER3_DONE:
 mov.l .L_RECTADDR15,r1
 mov.l .L_RECTCOLOR15,r0
 mov #8,r3
 mov #8,r4
 bsr .L_RECT
 nop
 mov.l .L_RECTADDR16,r1
 mov.l .L_RECTCOLOR16,r0
 mov #8,r3
 mov #8,r4
 bsr .L_RECT
 nop
 cmp/eq r2,r10
 bt .L_PIP0_DONE
 mov.l .L_RECTADDR17,r1
 mov.l .L_RECTCOLOR17,r0
 mov #8,r3
 mov #8,r4
 bsr .L_RECT
 nop
.L_PIP0_DONE:
 mov.l .L_RECTADDR18,r1
 mov.l .L_RECTCOLOR18,r0
 mov #8,r3
 mov #8,r4
 bsr .L_RECT
 nop
 mov.l .L_RECTADDR19,r1
 mov.l .L_RECTCOLOR19,r0
 mov #8,r3
 mov #8,r4
 bsr .L_RECT
 nop
 bra .L_PUBLISH
 nop
.L_RECT:
 /* Leaf: r1 address, r3 width, r4 height, r0 color. */
 mov r1,r5
 mov #0,r6
.L_ROW:
 mov r5,r1
 mov #0,r7
.L_COLUMN:
 mov.w r0,@r1
 add #2,r1
 add #1,r7
 cmp/ge r3,r7
 bf .L_COLUMN
 mov.l .L_STRIDE,r1
 add r1,r5
 add #1,r6
 cmp/ge r4,r6
 bf .L_ROW
 rts
 nop
.balign 4
.L_STRIDE: .long 1024
.L_RECTADDR0: .long 98697280
.L_RECTCOLOR0: .long 31744
.L_RECTADDR1: .long 98730080
.L_RECTCOLOR1: .long 0
.L_RECTADDR2: .long 98730080
.L_RECTCOLOR2: .long 32767
.L_RECTADDR3: .long 98680936
.L_RECTCOLOR3: .long 1023
.L_RECTADDR4: .long 98680936
.L_RECTCOLOR4: .long 0
.L_RECTADDR5: .long 98697408
.L_RECTCOLOR5: .long 31744
.L_RECTADDR6: .long 98730208
.L_RECTCOLOR6: .long 0
.L_RECTADDR7: .long 98730208
.L_RECTCOLOR7: .long 32767
.L_RECTADDR8: .long 98697536
.L_RECTCOLOR8: .long 31744
.L_RECTADDR9: .long 98730336
.L_RECTCOLOR9: .long 0
.L_RECTADDR10: .long 98730336
.L_RECTCOLOR10: .long 32767
.L_RECTADDR11: .long 98681192
.L_RECTCOLOR11: .long 1023
.L_RECTADDR12: .long 98697664
.L_RECTCOLOR12: .long 31744
.L_RECTADDR13: .long 98730464
.L_RECTCOLOR13: .long 0
.L_RECTADDR14: .long 98730464
.L_RECTCOLOR14: .long 32767
.L_RECTADDR15: .long 98681320
.L_RECTCOLOR15: .long 1023
.L_RECTADDR16: .long 98599184
.L_RECTCOLOR16: .long 1057
.L_RECTADDR17: .long 98599184
.L_RECTCOLOR17: .long 992
.L_RECTADDR18: .long 98599216
.L_RECTCOLOR18: .long 1057
.L_RECTADDR19: .long 98599248
.L_RECTCOLOR19: .long 1057

