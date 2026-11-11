/* Original diagnostic: separate baseline and drawing entries.
 * 75 straight-line SH-2 instructions, including terminal SLEEP.
 * Drawing command/pattern data belongs to this independent diagnostic.
 */
    .text
    .balign 4
    .global _start, baseline_end, drawing_start, drawing_code_end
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

    .balign 32
/* Three original normal-sprite command records followed by END.
 * PMOD=0028: RGB mode 5, ECD=0, SPD=0. Source/size/position literals
 * describe separate sources and overlap; the baseline does not copy them.
 */
diagnostic_commands:
    .word 0x0000,0x0000,0x0028,0x0000,0x0040,0x0101,0x0003,0x0002
    .word 0,0,0,0,0,0,0,0
    .word 0x0000,0x0000,0x0028,0x0000,0x0048,0x0101,0x0003,0x0003
    .word 0,0,0,0,0,0,0,0
    .word 0x0000,0x0000,0x0028,0x0000,0x0044,0x0101,0x0003,0x0003
    .word 0,0,0,0,0,0,0,0
    .word 0x8000,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
diagnostic_patterns:
    .word 0x801f,0x7fff,0x0000,0x7fff,0x83e0,0x8000,0x0000,0x801f
    .balign 32
diagnostic_patterns_second:
    .word 0x83e0,0x0000,0x8000,0x801f,0x83e0,0x0000,0x8000,0x0000
    .balign 32
diagnostic_patterns_overlap:
    .word 0x801f,0x801f,0,0,0,0,0,0

/* Inline literal pools keep every PC-relative load in range. */
    .macro immediate reg,value
    .balign 4
    mov.l 991f,\reg
    bra 992f
    nop
    nop
991: .long \value
992:
    .endm
    .macro write_word address,value
    immediate r1,\address
    immediate r0,\value
    mov.w r0,@r1
    .endm
    .macro copy_long source,destination
    immediate r1,\source
    mov.l @r1,r0
    immediate r1,\destination
    mov.l r0,@r1
    .endm
    .macro report_word source,destination
    immediate r1,\source
    mov.w @r1,r0
    immediate r1,\destination
    mov.w r0,@r1
    .endm
    .balign 4
drawing_start:
    /* Guest-owned admitted composition tuple. Baseline entry is unchanged. */
    write_word 0x05f80000,0x8000
    write_word 0x05f80010,0x44ef
    write_word 0x05f80012,0xffff
    write_word 0x05f80020,0x0101
    write_word 0x05f80028,0x0032
    write_word 0x05f80078,1
    write_word 0x05f8007c,1
    write_word 0x05f800e0,0x0020
    write_word 0x05f800ec,0
    write_word 0x05f800f0,2
    write_word 0x05f800f8,1
    .set offset,0
    .rept 5
    write_word 0x05e00806+offset,0x4210
    .set offset,offset+2
    .endr
    .set offset,0
    .rept 8
    write_word 0x05e00c06+offset,0x4210
    .set offset,offset+2
    .endr
    .set offset,0
    .rept 32
    copy_long diagnostic_commands+offset,0x05c00000+offset
    .set offset,offset+4
    .endr
    .set offset,0
    .rept 4
    copy_long diagnostic_patterns+offset,0x05c00200+offset
    copy_long diagnostic_patterns_second+offset,0x05c00220+offset
    copy_long diagnostic_patterns_overlap+offset,0x05c00240+offset
    .set offset,offset+4
    .endr
    write_word 0x05d00000,0
    write_word 0x05d00006,0
    write_word 0x05d00008,0
    write_word 0x05d0000a,0x80ff
    write_word 0x05d00004,1
    .rept 128
    nop
    .endr
    report_word 0x05c80806,0x06020300
    report_word 0x05c80808,0x06020302
    report_word 0x05c8080a,0x06020304
    report_word 0x05c8080c,0x06020306
    report_word 0x05c8080e,0x06020308
    report_word 0x05c80c06,0x0602030a
    report_word 0x05c80c08,0x0602030c
    report_word 0x05c80c0a,0x0602030e
    report_word 0x05d00010,0x06020310
    write_word 0x05d00002,2
    immediate r2,65536
    mov #0,r3
993: add #-1,r2
    cmp/eq r3,r2
    bf 993b
    write_word 0x05d00002,3
    report_word 0x05c80806,0x06020312
    report_word 0x05d00010,0x06020314
    sleep
drawing_code_end:

