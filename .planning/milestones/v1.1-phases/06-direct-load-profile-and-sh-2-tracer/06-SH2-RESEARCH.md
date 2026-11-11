# Phase 6: SH-2 and Direct-Load Contract Research

**Researched:** 2026-11-10
**Scope:** Supplemental Phase 6 memo.
**Confidence:** HIGH for primary-manual facts and code observations; MEDIUM for profile policies pending the linker-map gate.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

### Profile and loader
- Keep v1.0 direct/shared profiles and their synthetic time/refusal semantics.
- Add a named original direct-RAM-load profile, not a normal Saturn boot claim.
- Use source-supported WorkRAM-H mapping. Resolve conflicting entry-address
  proposals, aliases, initialization, image bounds and stack policy from manuals
  and actual linker output before locking the API or implementation.
- Preserve opaque CPU/register ownership and copied caller data. Full request
  validation precedes mutation; define reset/load and all refusal postconditions.

### Guest execution and tools
- Retain portable strict C17/CMake/CTest and one generic decoder; no game-specific
  core paths or host writes to guest game state.
- Prefer pinned build-only GNU SH-2 assembler/linker tooling over a second
  assembler; validate a local build, opcodes, linker map and bounded binary first.
  Inspect tool/source provenance and generated-output obligations; no SDK,
  firmware, IP.BIN or protected content.
- Start with the source-supported instruction/control-flow and bus subset needed
  for the original tracer and eventual simple bitmap game. Unknown opcodes,
  addresses and alignment errors stop explicitly. Delayed branches need precise
  documented PC/slot and fault behavior before implementation.
- Specify finite work and exact consumed model ticks/stops with overflow checks;
  do not qualify hardware cycle timing or interrupt resume.

### Evidence and automation
- Independent literal guest-store/opcode expectations, fresh instances, different
  advance chunking, failed-load preservation and wrong-result/fault controls.
- Extend useful canonical and sanitizer coverage at the earliest seam; preserve
  existing evidence classes and keep tool downloads outside recurring checks.
- Tool/source facts and local observations are separate from assumptions and
  recommendations. No hardware, broad host, playability or publication claims.

### Agent's Discretion
The owner delegated coherent reversible recommendations and whole-milestone
execution. Source-supported API names, bounds, entry/linker reservations and
instruction subset may be selected after focused research and adversarial review.
Explicit rights/hardware/publication/cost stops remain unchanged.

### Deferred Ideas (OUT OF SCOPE)

VDP2 output, SMPC input, final original game/AppKit host, installed playable-route
qualification, audio, CD/firmware/retail boot, full dual-CPU/SCU behavior, hardware
accuracy, broad hosts and LibFuturo adoption.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Requirement | Research support |
|---|---|---|
| PROF-03 | “An integrator can query a distinct direct-RAM-loaded profile naming the CPU/device subset, entry/initial state, area/video uncertainties, output availability and unsupported firmware/IPL/CD/audio/peripheral behavior, without changing the diagnostic profiles' claims.” `[VERIFIED: .planning/REQUIREMENTS.md:33-36]` | Profile metadata. |
| LOAD-01 | “A caller can copy a bounded guest image into the selected WorkRAM-H range and start it at a validated aligned entry, with documented register/stack/reset state and mutation-free refusals for invalid images, addresses, entries and sizes.” `[VERIFIED: .planning/REQUIREMENTS.md:37-40]` | Map/loader. |
| CORE-05 | “An original guest executes the documented master SH-2 instruction/control-flow and memory/bus subset and writes independently expected semantic results through actual guest instructions; unknown opcodes, unsupported addresses, alignment errors and guest faults stop explicitly.” `[VERIFIED: .planning/REQUIREMENTS.md:44-47]` | ISA/tests. |
| CORE-06 | “A caller can run the direct-load profile with finite work budgets and exact consumed-time/stop reporting under a documented deterministic model schedule, including counter limits and refusal postconditions; model ticks and frames are not advertised as hardware cycle accuracy.” `[VERIFIED: .planning/REQUIREMENTS.md:48-51]` | Budget. |
</phase_requirements>

## Project Constraints (from AGENTS.md)

- Keep the core deterministic, separate from host services, and portable C. Separate area/firmware from video timing. `[VERIFIED: AGENTS.md:27-40]`
- No protected content in commits/public CI without permission; distinguish sources, observations and inference. `[VERIFIED: AGENTS.md:44-47,58-61]`

## Primary Source Findings

**WorkRAM-H map.** Figure 1.3 maps cached `0x06000000–0x07FFFFFF` (32 MiB); Figure 1.5 maps cache-through `0x26000000–0x27FFFFFF`. Both label WorkRAM-H as 1 MiB. Recommend indexing one backing array by low 20 address bits in either view; this alias/cache omission is profile policy, not cache-coherence evidence. `[CITED: Sega, *SCU User’s Manual*, Third version, Doc. ST-97-R5-072694, §1.2, Figures 1.3/1.5, pp.4–6](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf)`

**SH-2 access rules.** Byte any-address; word 2-byte aligned; longword 4-byte aligned; big-endian memory; byte/word loads sign-extend. Check alignment first, then mapping/range; preflight full access before guest or host memory mutation. `[CITED: Renesas, *SH-1/SH-2/SH-DSP Software Manual*, REJ09B0171-0500O Rev.5.00 (2004-06-30), §3.2 pp.17–18, §4.1 pp.25–26, §6.1.33–34 pp.196–204](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual)`

## Direct-Load Policy Recommendation

Use image range `[0x06000000,0x06100000)` and decode CPU accesses through both 32 MiB windows. Candidate load/default `_start` is `0x06004000`; the GNU probe linked a 32-byte original image there. `[VERIFIED: .planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-TOOLS-RESEARCH.md:8,55]` Map: “`.text` at `0x06004000` (28 bytes), `.rodata` at `0x0600401c` (4 bytes), and `__image_end` at `0x06004020`.” `[VERIFIED: .planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-TOOLS-RESEARCH.md:55]` Recommend 64 KiB stack `[0x060F0000,0x06100000)`, R15=`0x06100000`, image cap `0x0EC000`; verify final tracer fit. `[ASSUMED: stack/image policy]`

Initialize R0–R14, PR and T to zero, R15 to stack top, PC to entry, and clear pending slot/wait/fault and WorkRAM-H. Load restarts state; reset drops image and clears CPU/control flow/fault/time/RAM. Synthetic, not hardware reset. `[ASSUMED]`

Add a dedicated profile loader; preserve old `vs_instance_load`. Preflight profile, pointers, nonzero/even size, range/overflow, full image, aligned in-image entry and stack collision. Refusal preserves instance and outputs; success copies and restarts. The current loader is profile-gated and uses a diagnostic cap. `[VERIFIED: src/core.c:424-455]` Exact existing declarations: `"VS_DIAGNOSTIC_IMAGE_CAPACITY ((size_t)4096)"`; `"vs_status vs_instance_load(vs_instance *instance,"`. `[VERIFIED: include/virtuasaturn/core.h:7-9,197-201]`

## Minimal Generic ISA and Branch Contract

Current private CPU state is only registers, PC and waiting flag: `"uint32_t registers[16];"`, `"uint32_t pc;"`, `"uint32_t waiting_for_interrupt;"`. The current decoder is shared and faults commit no instruction effects: `"/* One decoder is shared by both profiles and both CPU contexts. A fault commits"` / `" * no instruction effects; the scheduler charges the attempted instruction. */"`. `[VERIFIED: src/core.c:18-22,552-554]` Add private T, PR and pending-delay target/slot state, while retaining one decoder and gating new forms to the new profile. `[ASSUMED: implementation shape]`

Admit MOV immediate/register, ADD immediate/register, MOV.B/W/L indirect load/store, PC-relative MOV.W/L literals, CMP/EQ, signed CMP/GE, T, BT/BF, BRA/BSR, JSR @Rn, RTS, NOP and SLEEP. Add pre/postincrement only if required; defer BT/S, BF/S, BRAF/BSRF and unrelated ISA. `[ASSUMED pending listing]` Reuse Phase 2 MOV/ADD/NOP/SLEEP research. `[VERIFIED: .planning/milestones/v1.0-phases/02-bounded-sh-2-diagnostic-execution/02-SH2-RESEARCH.md:5-25]`

Renesas defines BRA/BSR/JSR/RTS as delayed: execute P+2 first; latch target before slot; BSR/JSR save P+4 in PR; BRA/BSR target is P+4 plus signed displacement ×2; RTS target is PR; branch-in-slot is illegal. BT/BF use T and branch immediately. `[CITED: Renesas Rev.5.00, §§4.1, 6.1.8, 6.1.10, 6.1.12–13, 6.1.16, 6.1.26, 6.1.52, pp.25–26, 141–156, 175–176, 231](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual)`

**Model policy:** branch dispatch latches target/link, PC=P+2; next dispatch runs one slot then commits target. Pending state survives budget boundaries. Branch-in-slot faults distinctly; a faulting slot reports its PC/opcode/address and has no partial effects, while completed branch effects remain. No interrupt resume or pipeline exception model. `[ASSUMED: bounded interpreter behavior]`

SLEEP waits for interrupt. Without interrupts, charge one attempt, advance PC, latch waiting and report `VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT`; future calls consume zero until reset/load. `[CITED: Renesas Rev.5.00, §6.1.61, p.244](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual) [VERIFIED: include/virtuasaturn/core.h:40-45]` Exact stop value: `"VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT"`. Existing decoder advances PC and terminally waits in direct diagnostic. `[VERIFIED: src/core.c:604-610,619-624]`

## Time, Faults, and Validation

Charge one synthetic tick per instruction attempt, including slots/SLEEP/faults; branch plus slot costs two, so a call can end with a pending slot. Recommend cap 4096, overflow preflight and exact totals/stops. Not hardware cycles/frames/arbitration. `[ASSUMED]` Existing contract: `"VS_DIAGNOSTIC_TICKS_PER_CALL UINT64_C(4096)"`; `"These are not hardware cycles."` `[VERIFIED: include/virtuasaturn/core.h:7-9,220-223]`

Use literal opcodes/expected bytes, fresh instances, chunking, refusal sentinels and wrong-result controls; existing tests establish the pattern. `[VERIFIED: tests/execution_contract.c:30-70,78-147,149-217,219-267]` Cover widths/aliases, faults/atomicity, T/branches/slots, budget splits, loader/reset and legacy compatibility. `[ASSUMED: .planning/ROADMAP.md:48-50]`

Append any new guest-fault kind without changing existing values. Verbatim existing enum: `"VS_GUEST_FAULT_NONE = 0,"`, `"VS_GUEST_FAULT_FETCH_ALIGNMENT,"`, `"VS_GUEST_FAULT_FETCH_RANGE,"`, `"VS_GUEST_FAULT_DATA_ALIGNMENT,"`, `"VS_GUEST_FAULT_DATA_RANGE,"`, `"VS_GUEST_FAULT_UNKNOWN_OPCODE"`. `[VERIFIED: include/virtuasaturn/core.h:47-54]`

### Security boundary

Treat guest data/addresses as untrusted: profile gate, overflow checks, full-span preflight, no unchecked host pointers. ASVS V5 applies; V4 narrowly; V2/V3/V6 do not. `[ASSUMED; rights VERIFIED: AGENTS.md:44-47]`

## Remaining Gate and Assumptions

The probe validates only the candidate link address, not final tracer or stack fit. Confirm the fixture map and add only source-required generic operations. Cache, interrupt resume and hardware timing/faults remain unqualified. `[VERIFIED: .planning/ROADMAP.md:48-50; .planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-TOOLS-RESEARCH.md:55,69-75] [ASSUMED: fixture coverage]`

## Validation Architecture

Use CMake/CTest and `scripts/check.sh`; extend execution-contract checks; keep tool build out of recurring tests. `[VERIFIED: 06-CONTEXT.md; tests/execution_contract.c; 06-TOOLS-RESEARCH.md:69-75]`

## Sources

- [Renesas Rev.5.00 SH-2 manual](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual); [Sega SCU Manual](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf).

**Confidence:** HIGH sources/code; MEDIUM pending stack map.
