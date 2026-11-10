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
 mov.l r0,@r1
 add #4,r1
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
.L_CLEAR: .long 65536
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
 mov r0,r3
 mov #0,r14
 tst #64,r0
 bf .L_NO_LEFT
 add #4,r14
.L_NO_LEFT:
 mov r3,r0
 tst #128,r0
 bf .L_NO_RIGHT
 add #8,r14
.L_NO_RIGHT:
 mov r3,r0
 tst #8,r0
 bf .L_NO_START
 add #16,r14
.L_NO_START:
 mov r3,r0
 tst #4,r0
 bf .L_DECODED
 add #32,r14
.L_DECODED:
 mov #0,r15
 mov r14,r0
 tst #16,r0
 bt .L_NOT_RESTART
 mov r12,r0
 tst #16,r0
 bf .L_NOT_RESTART
 mov #1,r8
 mov #0,r9
 mov #0,r10
 mov #0,r11
 mov #0,r13
 mov r14,r12
 bra .L_DRAW
 nop
.L_NOT_RESTART:
 cmp/eq r2,r11
 bt .L_PLAYING
 bra .L_FINISH_RULES
 nop
.L_PLAYING:
 mov r14,r0
 tst #4,r0
 bt .L_RIGHT
 tst #8,r0
 bf .L_COLLECT
 mov r12,r0
 tst #4,r0
 bf .L_COLLECT
 cmp/eq r2,r8
 bt .L_COLLECT
 add #-1,r8
 mov #1,r15
 bra .L_COLLECT
 nop
.L_RIGHT:
 mov r14,r0
 tst #8,r0
 bt .L_COLLECT
 mov r12,r0
 tst #8,r0
 bf .L_COLLECT
 mov #3,r3
 cmp/eq r3,r8
 bt .L_COLLECT
 add #1,r8
 mov #1,r15
.L_COLLECT:
 mov r14,r0
 tst #32,r0
 bt .L_FINISH_RULES
 mov r12,r0
 tst #32,r0
 bf .L_FINISH_RULES
 mov #1,r3
 cmp/eq r3,r8
 bt .L_FINISH_RULES
 mov r9,r0
 cmp/eq r2,r8
 bf .L_TOKEN2
 tst #1,r0
 bf .L_FINISH_RULES
 add #1,r9
 bra .L_COLLECTED
 nop
.L_TOKEN2:
 mov #2,r3
 cmp/eq r3,r8
 bf .L_TOKEN3
 tst #4,r0
 bf .L_FINISH_RULES
 add #4,r9
 bra .L_COLLECTED
 nop
.L_TOKEN3:
 tst #8,r0
 bf .L_FINISH_RULES
 add #8,r9
.L_COLLECTED:
 add #1,r10
 mov #1,r15
 mov #3,r3
 cmp/eq r3,r10
 bf .L_FINISH_RULES
 mov #1,r11
.L_FINISH_RULES:
 mov r14,r12
 cmp/eq r2,r15
 bt .L_PUBLISH
 bra .L_DRAW
 nop
.L_PUBLISH:
 add #1,r13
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
 cmp/eq r2,r13
 bf .L_LANE0_DONE
 mov.l .L_RECTADDR0,r1
 mov.l .L_RECTCOLOR0,r0
 mov #24,r3
 mov #32,r4
 bsr .L_RECT
 nop
.L_LANE0_DONE:
 mov.l .L_RECTADDR1,r1
 mov.l .L_RECTCOLOR1,r0
 mov #8,r3
 mov #16,r4
 bsr .L_RECT
 nop
 mov #0,r0
 cmp/eq r0,r8
 bf .L_PLAYER0_DONE
 mov.l .L_RECTADDR2,r1
 mov.l .L_RECTCOLOR2,r0
 mov #8,r3
 mov #16,r4
 bsr .L_RECT
 nop
.L_PLAYER0_DONE:
 mov.l .L_RECTADDR3,r1
 mov.l .L_RECTCOLOR3,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
 mov r9,r0
 tst #1,r0
 bf .L_TOKEN0_DONE
 mov.l .L_RECTADDR4,r1
 mov.l .L_RECTCOLOR4,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
.L_TOKEN0_DONE:
 cmp/eq r2,r13
 bf .L_LANE5_DONE
 mov.l .L_RECTADDR5,r1
 mov.l .L_RECTCOLOR5,r0
 mov #24,r3
 mov #32,r4
 bsr .L_RECT
 nop
.L_LANE5_DONE:
 mov.l .L_RECTADDR6,r1
 mov.l .L_RECTCOLOR6,r0
 mov #8,r3
 mov #16,r4
 bsr .L_RECT
 nop
 mov #1,r0
 cmp/eq r0,r8
 bf .L_PLAYER1_DONE
 mov.l .L_RECTADDR7,r1
 mov.l .L_RECTCOLOR7,r0
 mov #8,r3
 mov #16,r4
 bsr .L_RECT
 nop
.L_PLAYER1_DONE:
 cmp/eq r2,r13
 bf .L_LANE8_DONE
 mov.l .L_RECTADDR8,r1
 mov.l .L_RECTCOLOR8,r0
 mov #24,r3
 mov #32,r4
 bsr .L_RECT
 nop
.L_LANE8_DONE:
 mov.l .L_RECTADDR9,r1
 mov.l .L_RECTCOLOR9,r0
 mov #8,r3
 mov #16,r4
 bsr .L_RECT
 nop
 mov #2,r0
 cmp/eq r0,r8
 bf .L_PLAYER2_DONE
 mov.l .L_RECTADDR10,r1
 mov.l .L_RECTCOLOR10,r0
 mov #8,r3
 mov #16,r4
 bsr .L_RECT
 nop
.L_PLAYER2_DONE:
 mov.l .L_RECTADDR11,r1
 mov.l .L_RECTCOLOR11,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
 mov r9,r0
 tst #4,r0
 bf .L_TOKEN2_DONE
 mov.l .L_RECTADDR12,r1
 mov.l .L_RECTCOLOR12,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
.L_TOKEN2_DONE:
 cmp/eq r2,r13
 bf .L_LANE13_DONE
 mov.l .L_RECTADDR13,r1
 mov.l .L_RECTCOLOR13,r0
 mov #24,r3
 mov #32,r4
 bsr .L_RECT
 nop
.L_LANE13_DONE:
 mov.l .L_RECTADDR14,r1
 mov.l .L_RECTCOLOR14,r0
 mov #8,r3
 mov #16,r4
 bsr .L_RECT
 nop
 mov #3,r0
 cmp/eq r0,r8
 bf .L_PLAYER3_DONE
 mov.l .L_RECTADDR15,r1
 mov.l .L_RECTCOLOR15,r0
 mov #8,r3
 mov #16,r4
 bsr .L_RECT
 nop
.L_PLAYER3_DONE:
 mov.l .L_RECTADDR16,r1
 mov.l .L_RECTCOLOR16,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
 mov r9,r0
 tst #8,r0
 bf .L_TOKEN3_DONE
 mov.l .L_RECTADDR17,r1
 mov.l .L_RECTCOLOR17,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
.L_TOKEN3_DONE:
 mov.l .L_RECTADDR18,r1
 mov.l .L_RECTCOLOR18,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
 mov #1,r3
 cmp/ge r3,r10
 bf .L_PIP0_DONE
 mov.l .L_RECTADDR19,r1
 mov.l .L_RECTCOLOR19,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
.L_PIP0_DONE:
 mov.l .L_RECTADDR20,r1
 mov.l .L_RECTCOLOR20,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
 mov #2,r3
 cmp/ge r3,r10
 bf .L_PIP1_DONE
 mov.l .L_RECTADDR21,r1
 mov.l .L_RECTCOLOR21,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
.L_PIP1_DONE:
 mov.l .L_RECTADDR22,r1
 mov.l .L_RECTCOLOR22,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
 mov #3,r3
 cmp/ge r3,r10
 bf .L_PIP2_DONE
 mov.l .L_RECTADDR23,r1
 mov.l .L_RECTCOLOR23,r0
 mov #4,r3
 mov #8,r4
 bsr .L_RECT
 nop
.L_PIP2_DONE:
 mov.l .L_RECTADDR24,r1
 mov.l .L_RECTCOLOR24,r0
 mov #32,r3
 add r3,r3
 mov #16,r4
 bsr .L_RECT
 nop
 cmp/eq r2,r11
 bt .L_BAR_DONE
 mov.l .L_RECTADDR25,r1
 mov.l .L_RECTCOLOR25,r0
 mov #32,r3
 add r3,r3
 mov #16,r4
 bsr .L_RECT
 nop
.L_BAR_DONE:
 bra .L_PUBLISH
 nop
.L_RECT:
 mov r1,r5
 mov #0,r6
.L_ROW:
 mov r5,r1
 mov #0,r7
.L_COLUMN:
 mov.l r0,@r1
 add #4,r1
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
.L_RECTCOLOR0: .long 2080406528
.L_RECTADDR1: .long 98730080
.L_RECTCOLOR1: .long 0
.L_RECTADDR2: .long 98730080
.L_RECTCOLOR2: .long 2147450879
.L_RECTADDR3: .long 98680936
.L_RECTCOLOR3: .long 0
.L_RECTADDR4: .long 98680936
.L_RECTCOLOR4: .long 67044351
.L_RECTADDR5: .long 98697408
.L_RECTCOLOR5: .long 2080406528
.L_RECTADDR6: .long 98730208
.L_RECTCOLOR6: .long 0
.L_RECTADDR7: .long 98730208
.L_RECTCOLOR7: .long 2147450879
.L_RECTADDR8: .long 98697536
.L_RECTCOLOR8: .long 2080406528
.L_RECTADDR9: .long 98730336
.L_RECTCOLOR9: .long 0
.L_RECTADDR10: .long 98730336
.L_RECTCOLOR10: .long 2147450879
.L_RECTADDR11: .long 98681192
.L_RECTCOLOR11: .long 0
.L_RECTADDR12: .long 98681192
.L_RECTCOLOR12: .long 67044351
.L_RECTADDR13: .long 98697664
.L_RECTCOLOR13: .long 2080406528
.L_RECTADDR14: .long 98730464
.L_RECTCOLOR14: .long 0
.L_RECTADDR15: .long 98730464
.L_RECTCOLOR15: .long 2147450879
.L_RECTADDR16: .long 98681320
.L_RECTCOLOR16: .long 0
.L_RECTADDR17: .long 98681320
.L_RECTCOLOR17: .long 67044351
.L_RECTADDR18: .long 98599184
.L_RECTCOLOR18: .long 69272609
.L_RECTADDR19: .long 98599184
.L_RECTCOLOR19: .long 65012704
.L_RECTADDR20: .long 98599216
.L_RECTCOLOR20: .long 69272609
.L_RECTADDR21: .long 98599216
.L_RECTCOLOR21: .long 65012704
.L_RECTADDR22: .long 98599248
.L_RECTCOLOR22: .long 69272609
.L_RECTADDR23: .long 98599248
.L_RECTCOLOR23: .long 65012704
.L_RECTADDR24: .long 98631872
.L_RECTCOLOR24: .long 0
.L_RECTADDR25: .long 98631872
.L_RECTCOLOR25: .long 65012704

