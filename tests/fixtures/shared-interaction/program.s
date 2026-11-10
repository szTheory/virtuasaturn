# Original VirtuaSaturn diagnostic v1. Big-endian, no copied SDK content.
# Offsets and opcodes reviewed against Renesas Rev 5; scheduling is model policy.
.org 0
.word 0xd11f # 000: MOV.L @(31,PC),R1 -> literal 128: WorkRAM-H
.word 0xd220 # 002: MOV.L @(32,PC),R2 -> literal 132: producer data
.word 0x2122 # 004: MOV.L R2,@R1 at synthetic timestamp 2
.word 0xd320 # 006: MOV.L @(32,PC),R3 -> literal 136: result 512
.word 0xe407 # 008: MOV #7,R4
.word 0x2342 # 010: MOV.L R4,@R3 -> master result
.word 0x001b # 012: SLEEP; no interrupt resume supported
.org 64
.word 0x0009 # 064: NOP
.word 0x0009 # 066: NOP
.word 0x0009 # 068: NOP; SCU copy at timestamp 3 precedes next load
.word 0xd511 # 070: MOV.L @(17,PC),R5 -> literal 140: VDP1 VRAM
.word 0x6651 # 072: MOV.W @R5,R6 -> 0x00007fff
.word 0xd711 # 074: MOV.L @(17,PC),R7 -> literal 144: result 516
.word 0x2762 # 076: MOV.L R6,@R7
.word 0x7502 # 078: ADD #2,R5
.word 0x6651 # 080: MOV.W @R5,R6 -> 0xffff8001
.word 0x7704 # 082: ADD #4,R7
.word 0x2762 # 084: MOV.L R6,@R7
.word 0xd80f # 086: MOV.L @(15,PC),R8 -> literal 148: logical latch
.word 0x6982 # 088: MOV.L @R8,R9 at timestamp 12 -> 5
.word 0x7704 # 090: ADD #4,R7
.word 0x2792 # 092: MOV.L R9,@R7
.word 0xda0a # 094: MOV.L @(10,PC),R10 -> literal 136: master result
.word 0x6ba2 # 096: MOV.L @R10,R11 -> 7
.word 0x7704 # 098: ADD #4,R7
.word 0x27b2 # 100: MOV.L R11,@R7
.word 0x001b # 102: SLEEP -> both waiting at end of timestamp 19
.org 128
.long 0x06000000 # WorkRAM-H producer destination
.long 0x7fff8001 # two signed word observations after SCU transfer
.long 512        # master result
.long 0x05c00000 # VDP1 VRAM transfer destination
.long 516        # slave result sequence
.long 0x01000000 # diagnostic logical input latch; not SMPC MMIO
