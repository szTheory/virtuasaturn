/* Original diagnostic: baseline only. No VDP1 MMIO executes in Phase 11.
 * 75 straight-line SH-2 instructions, including terminal SLEEP.
 * Future command/pattern data is inert and belongs to this diagnostic.
 */
    .text
    .balign 4
    .global _start, baseline_end, future_sequence_pending
    .global diagnostic_commands, diagnostic_patterns, diagnostic_patterns_second
_start:
    mov.l .Lliteral0,r1
    mov.l .Lliteral1,r0
    mov.l r0,@r1
    mov.l .Lliteral2,r1
    mov.l .Lliteral3,r0
    mov.l r0,@r1
    mov.l .Lliteral4,r1
    mov.l .Lliteral5,r0
    mov.l r0,@r1
    mov.l .Lliteral6,r1
    mov.l .Lliteral7,r0
    mov.l r0,@r1
    mov.l .Lliteral8,r1
    mov.l .Lliteral9,r0
    mov.l r0,@r1
    mov.l .Lliteral10,r1
    mov.l .Lliteral11,r0
    mov.l r0,@r1
    mov.l .Lliteral12,r1
    mov.l .Lliteral13,r0
    mov.l r0,@r1
    mov.l .Lliteral14,r1
    mov.l .Lliteral15,r0
    mov.b r0,@r1
    mov.l .Lliteral16,r1
    mov.l .Lliteral17,r0
    mov.b r0,@r1
    mov.l .Lliteral18,r1
    mov.l .Lliteral19,r0
    mov.b r0,@r1
    mov.l .Lliteral20,r1
    mov.l .Lliteral21,r0
    mov.b r0,@r1
    mov.l .Lliteral22,r1
    mov.l .Lliteral23,r0
    mov.b r0,@r1
    mov.l .Lliteral24,r1
    mov.b @r1,r0
    mov.l .Lliteral25,r1
    mov.b r0,@r1
    mov.l .Lliteral26,r1
    mov.b @r1,r0
    mov.l .Lliteral27,r1
    mov.b r0,@r1
    mov.l .Lliteral28,r1
    mov.b @r1,r0
    mov.l .Lliteral29,r1
    mov.b r0,@r1
    mov.l .Lliteral30,r1
    mov.b @r1,r0
    mov.l .Lliteral31,r1
    mov.b r0,@r1
    mov.l .Lliteral32,r1
    mov.b @r1,r0
    mov.l .Lliteral33,r1
    mov.b r0,@r1
    mov.l .Lliteral34,r1
    mov.b @r1,r0
    mov.l .Lliteral35,r1
    mov.b r0,@r1
    mov.l .Lliteral36,r1
    mov.l .Lliteral37,r0
    mov.w r0,@r1
    mov.l .Lliteral38,r1
    mov.w @r1,r0
    mov.l .Lliteral39,r1
    mov.w r0,@r1
    mov.l .Lliteral40,r1
    mov.l .Lliteral41,r0
    mov.w r0,@r1
    mov.l .Lliteral42,r1
    mov.w @r1,r0
    mov.l .Lliteral43,r1
    mov.w r0,@r1
    sleep
baseline_end:
    .balign 4
.Lliteral0: .long 0x06020200
.Lliteral1: .long 0x00000000
.Lliteral2: .long 0x06020204
.Lliteral3: .long 0x00000000
.Lliteral4: .long 0x06020208
.Lliteral5: .long 0x00000000
.Lliteral6: .long 0x0602020c
.Lliteral7: .long 0x00000000
.Lliteral8: .long 0x06020210
.Lliteral9: .long 0x00000000
.Lliteral10: .long 0x06020200
.Lliteral11: .long 0x56534431
.Lliteral12: .long 0x06020204
.Lliteral13: .long 0x42415345
.Lliteral14: .long 0x20100063
.Lliteral15: .long 0x00000001
.Lliteral16: .long 0x20100001
.Lliteral17: .long 0x00000000
.Lliteral18: .long 0x20100003
.Lliteral19: .long 0x000000ca
.Lliteral20: .long 0x20100005
.Lliteral21: .long 0x000000f0
.Lliteral22: .long 0x2010001f
.Lliteral23: .long 0x00000010
.Lliteral24: .long 0x20100021
.Lliteral25: .long 0x06020208
.Lliteral26: .long 0x20100023
.Lliteral27: .long 0x06020209
.Lliteral28: .long 0x20100025
.Lliteral29: .long 0x0602020a
.Lliteral30: .long 0x20100027
.Lliteral31: .long 0x0602020b
.Lliteral32: .long 0x20100061
.Lliteral33: .long 0x0602020c
.Lliteral34: .long 0x20100063
.Lliteral35: .long 0x0602020d
.Lliteral36: .long 0x05e00000
.Lliteral37: .long 0x0000001f
.Lliteral38: .long 0x05e00000
.Lliteral39: .long 0x0602020e
.Lliteral40: .long 0x05f80000
.Lliteral41: .long 0x00000000
.Lliteral42: .long 0x05f80000
.Lliteral43: .long 0x06020210

/* Inactive future entry: engine lifecycle sequences activate in Phase 12. */
future_sequence_pending:
    sleep
    .balign 32
/* Two original normal-sprite command records followed by END.
 * PMOD=0028: RGB mode 5, ECD=0, SPD=0. Source/size/position literals
 * describe separate sources and overlap; not copied into VDP1 by baseline.
 */
diagnostic_commands:
    .word 0x0000,0x0000,0x0028,0x0000,0x0040,0x0101,0x0003,0x0002
    .word 0,0,0,0,0,0,0,0
    .word 0x0000,0x0000,0x0028,0x0000,0x0044,0x0101,0x0003,0x0002
    .word 0,0,0,0,0,0,0,0
    .word 0x8000,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
diagnostic_patterns:
    .word 0x801f,0x7fff,0x0000,0x7fff,0x83e0,0x8000,0x0000,0x801f
    .balign 32
diagnostic_patterns_second:
    .word 0x83e0,0x0000,0x8000,0x801f,0x83e0,0x0000,0x8000,0x0000

