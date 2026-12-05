# Phase 22: Branches and exceptions - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in `22-CONTEXT.md` — this log preserves the alternatives considered.

**Date:** 2026-12-05
**Phase:** 22-Branches and exceptions
**Areas discussed:** Conditional branch delay slots, Exception-entry failure state, RTE restore failure state, PC-relative delay-slot loads, exception vectors and saved PC, interrupt no-accept points

---

## Conditional branch delay slots

| Option | Description | Selected |
|--------|-------------|----------|
| No pending slot (Recommended) | A not-taken `BT/S` or `BF/S` continues at the next sequential instruction without setting delay-slot state. | ✓ |
| Mark next instruction as a slot | A not-taken conditional delayed branch still marks the next instruction as a slot. | |

**User's choice:** No pending slot (Recommended)
**Notes:** User selected both discussion areas. The selected policy is labeled as profile-6 model policy and follows the not-taken path described in Renesas Rev. 5.00.

---

## Exception-entry failure state

| Option | Description | Selected |
|--------|-------------|----------|
| No partial entry (Recommended) | If a stack write or vector fetch fails, preserve CPU architectural state and stack memory, then stop with one typed fault. | ✓ |
| Keep successful earlier writes | Preserve any stack writes that succeeded before a later entry access failed. | |

**User's choice:** No partial entry (Recommended)
**Notes:** This carries Phase 21's refused-access discipline into exception setup. It defines the emulator's failure model and makes no hardware claim.

---

## RTE restore failure state

| Option | Description | Selected |
|--------|-------------|----------|
| No partial restore (Recommended) | If either stack read fails, preserve PC, SR, R15, and delay state, then stop with a typed fault at the refused address. | ✓ |
| Keep first read's changes | If the saved-PC read succeeds but saved-SR read fails, keep the PC/SP changes from that first read. | |

**User's choice:** No partial restore (Recommended)
**Notes:** The manuals define successful restore order but not state after a refused emulator bus read. The selected policy matches Phase 21's staged-effects rule and the no-partial exception-entry policy.

---

## PC-relative loads in delay slots

**Source-resolved:** The SH-2 instruction manuals define `MOV.W @(disp,PC),Rn` and `MOV.L @(disp,PC),Rn` as valid delayed-slot instructions. In a slot, PC is the delayed branch target plus two; `MOV.L` retains the normal four-byte alignment step. No owner policy choice was needed.

---

## Exception vectors, saved PC, and interrupt no-accept points

**Source-resolved:** The Renesas SH-2 manuals specify vector 4 for general illegal instructions, vector 6 for slot-illegal instructions, `VBR + 4*imm` for TRAPA, and the corresponding saved-PC values and stack layout. They also specify interrupt no-accept windows after delayed branches and after interrupt-disabled instructions. A not-taken `BT/S` or `BF/S` has no delay-slot state under the selected profile policy, but its documented no-accept window still covers the next instruction. These are CPU rules, not Saturn observations.

---

## the agent's Discretion

Instruction-defined branch and exception semantics, the per-form oracle inventory, comparison-kernel coverage, negative-control construction, and test organization remain governed by the Renesas manual, requirements, and existing project policy.

## Deferred Ideas

No new ideas were proposed. Production interrupt sources, guest-visible wake/resume, and address-error exception delivery remain outside Phase 22.
