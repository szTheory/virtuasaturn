; Authored synthetic 512 KiB retail BIOS fixture (Phase 69, BOOT-01..03).
;
; This source is hand-written and contains no protected firmware or title
; content. The reset vector points at 0x00000100; the two instructions there
; read 0xFFFFFFB4, an unmodelled high-half offset inside the on-chip window, so
; the first typed fault is a data-range access at tick 1. The trailing SLEEP
; lets a discovery run stall cleanly after the refused read. It exists only to
; prove the reset vector, the BIOS fetch path and the typed refusal end-to-end.

RESET_PC 0x00000100
RESET_SP 0x06010000
ORG 0x00000100
MOV #-76,R0
MOV.L @R0,R1
SLEEP
