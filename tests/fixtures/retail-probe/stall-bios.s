; Authored synthetic 512 KiB retail BIOS fixture (Phase 69, BOOT-03).
;
; This source is hand-written and contains no protected firmware or title
; content. The reset vector points at 0x00000100; NOP advances the PC, then
; SLEEP waits for an interrupt that never arrives, so the probe records a
; stall with pending_device "interrupt". It exists only to prove the stall
; shape and the bounded loop, not any device behavior.

RESET_PC 0x00000100
RESET_SP 0x06010000
ORG 0x00000100
NOP
SLEEP
