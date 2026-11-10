; Original straight-line diagnostic for VirtuaSaturn's direct-diagnostic profile.
; Only the admitted MOV, ADD, MOV.L, NOP, and SLEEP forms are used.
MOV #127,R1
MOV R1,R5
ADD #1,R1
MOV #64,R3
MOV.L R1,@R3
MOV #-1,R2
MOV #68,R3
MOV.L R2,@R3
ADD #1,R2
MOV #72,R6
MOV.L R2,@R6
MOV #76,R6
MOV.L R5,@R6
MOV #64,R7
MOV.L @R7,R4
MOV #80,R7
MOV.L R4,@R7
NOP
SLEEP
