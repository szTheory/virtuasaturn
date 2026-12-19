; Authored synthetic 512 KiB retail BIOS fixture (Phase 69, BOOT-01..03).
;
; This source is hand-written and contains no protected firmware or title
; content. The reset vector points at 0x00000100; the two instructions there
; read 0xFFFFFFE0, which is outside the four retail regions, so the first
; typed fault is a data-range access at tick 1. It exists only to prove the
; reset vector, the BIOS fetch path and the typed refusal end-to-end.

RESET_PC 0x00000100
RESET_SP 0x06010000
ORG 0x00000100
MOV #-32,R0
MOV.L @R0,R1
