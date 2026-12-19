; Authored synthetic 512 KiB retail BIOS fixture (Phase 69, BOOT-03).
;
; This source is hand-written and contains no protected firmware or title
; content. BRA -2 branches back to itself (with the NOP in its delay slot), so
; the guest never faults and never sleeps. The probe advances to the requested
; frame budget and records the stall with pending_device "frame_budget" plus
; one deterministic frame hash per boundary. It exists only to prove the
; bounded loop and frame hashing.

RESET_PC 0x00000100
RESET_SP 0x06010000
ORG 0x00000100
BRA -2
NOP
