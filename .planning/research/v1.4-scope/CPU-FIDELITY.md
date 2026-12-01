# CPU fidelity slice: SH-2 integer ISA, delayed branches, instruction exceptions

**Researched:** 2026-12-01 | **Confidence:** HIGH for form counts and decode oracle; MEDIUM for manual facts (PDF text layer); LOW for effort.
**Labels:** **[S]** source fact | **[O]** repo or tool observation (nothing built or tested) | **[I]** inference or recommendation | **[U]** unknown.
**Sources:** HW = SH7095 Hardware User Manual, https://retrocdn.net/images/8/88/Hitachi_SH7095_Hardware_User_Manual.pdf . SW = SH-1/SH-2 Programming Manual, 3rd ed. 1995, https://ftp.mirrorservice.org/sites/www.bitsavers.org/components/hitachi/superH/1995_SH1_SH2_Programming_Manual_3rd_Edition.pdf
**[I]** HW is used as the SH7604 primary; the later SH7604 copy (https://chipfind.net/datasheet/html/hitachi/sh7604.html) returned HTTP 403. **[U]** differences between the two.

## Verdict and ratings
**[I]** Feasible and well bounded: 119 missing instruction forms plus instruction exception entry and RTE, about 4 phases. If chosen, close all 142 forms in one new profile 6. As a stand-alone milestone its user value is low; its best use is the first half of the fidelity route.

| User value | Verifiability | Risk (5 = highest) | Project fit |
|---|---|---|---|
| 2 | 4 (decode 5, semantics 4, exceptions 3, hardware 1) | 3 | 4 |

## Baseline
- **[O]** `step_cpu` (src/core.c:1449-1616) implements 23 of 142 SH-2 forms. **[S]** HW §2.4 p.29 totals 142 (61 types; SW says 62 types).

| Group | Have / total | Group | Have / total |
|---|---|---|---|
| Data transfer | 10 / 35 | System and control registers | 1 / 29 |
| Arithmetic | 4 / 23 | Multiply and MAC | 0 / 7 |
| Logic | 1 / 9 | Divide step | 0 / 3 |
| Shift, rotate, swap | 0 / 17 | Read-modify-write (TAS.B, GBR logic) | 0 / 5 |
| Branch | 6 / 11 | TRAPA, RTE, SLEEP | 1 / 3 |

- **[O]** Over all words (core masks restated in a script, not a core run): 27,923 accepted; 561 typed refusals (BT/S, BF/S, JMP, BRAF, BSRF, RTE); 25,268 valid SH-2 words report UNKNOWN_OPCODE; no accepted word is undefined.
- **[O]** CPU state is R0-R15, PC, PR, T, delay and wait (core.c:32-40). Missing: SR (M, Q, I, S), GBR, VBR, MACH, MACL.
- **[O]** TRAPA is absent from the slot list (core.c:430-443), so in a slot it reports UNKNOWN_OPCODE. PC-relative loads and SLEEP in a slot are refused (core.c:1485-1491).

## Manual rules (gaps left by v1.3)
- **[S]** Vectors (HW §4.1.3 pp.55-56): general illegal 4, slot illegal 6, CPU address error 9, DMA address error 10, NMI 11, user break 12, TRAPA range 32-63, IRL auto 64-71; table address is VBR + 4 x vector. TRAPA uses its immediate as the vector (SW p.141).
- **[S]** Entry pushes SR then PC on R15; only interrupts change I3-I0. Reset sets VBR=0 and I=15 (HW §4.1.2 p.54).
- **[S]** Saved PC (HW §4.5, Table 4.11, pp.62-64): TRAPA, next instruction; general illegal, the offending address; slot illegal, the delayed branch's destination; address error and interrupt, the instruction after the last executed one.
- **[S]** Slot illegal: undefined code in a delay slot, or JMP, JSR, BRA, BSR, RTS, RTE, BT, BF, TRAPA, BF/S, BT/S, BSRF or BRAF there (HW §4.5.1 p.62). Any unassigned code is general illegal elsewhere (SW §6.1 p.39).
- **[S]** The branch target is latched before the slot runs (SW §4.1.5 p.7). PC-relative MOV and MOVA in a slot use destination + 2 (SW pp.97, 105).
- **[S]** RTE pops PC then SR (writable mask 0x3F3); the operation code restores SR before the slot runs (SW §6.50 p.120).
- **[S]** Address errors cover odd fetches, misaligned data and some on-chip areas; the bus cycle ends and the instruction finishes before entry (HW §4.3 pp.59-60). Unaligned SP or VBR faults again, with a no-loop rule (§4.8 p.65).
- **[U]** No stated register or memory result for the failing access. Whether the slot after a not-taken BF/S or BT/S obeys slot rules: SW pp.46-47 note and operation code can be read differently.

## CPU-side contract for the interrupt and timing work
- **[S]** No interrupt or address error is accepted between a delayed branch and its slot. No interrupt is accepted right after LDC, LDC.L, STC, STC.L, LDS, LDS.L, STS, STS.L (HW Table 4.10 p.63).
- **[S]** Accept only if level > I3-I0 (NMI always, then I=15); push SR and PC, set I to the level, fetch the vector. A source may supply the vector externally (HW §4.4 pp.60-61, §5.1.1 p.67).
- **[S]** An interrupt cancels SLEEP only if it is acceptable (enabled and above the mask); reset and DMA address error also cancel it (HW §14.3.2 p.379). **[U]** Stacked PC: HW Table 4.11 implies SLEEP+2; SW p.131 `PC-=2` is ambiguous. **[I]** Adopt SLEEP+2 as labelled policy.
- **[I]** Expose one internal call (level, vector) returning accepted or not, an inhibit flag, and a pending-source input to `terminal_waiting` (core.c:1618). No source in this slice; `interrupts_available` stays 0.

## Oracles
- **[O]** Sweep run now (GNU objdump 2.47.20260726, `-z -D -b binary -m sh2 -EB`, synthetic big-endian words 0000-FFFF): 53,752 valid, 11,784 `.word`. The valid set equals the union of the `arch_sh_up`/`arch_sh2_up` rows of opcodes/sh-opc.h (146 rows, 4 alias spellings, 142 forms), none missing or extra. No FPU, DSP or SH-3 leakage, closing the v1.3 unknown. Other `-m` values differ (sh: 13,368 invalid; sh2e: 7,944).
- **[O]** The sweep checks validity, mnemonic and operand fields only: not semantics, state effects, slot legality or exceptions. objdump annotates a slot PC-relative load with the non-slot address. GNU `as` assembles slot-illegal pairs without complaint, so negative guests need no hand patching.
- **[O]/[U]** binutils bfd/coff-sh.c carries branch, delay and register use/set flags; a possible frame check, completeness unverified.
- **[I]** Arithmetic identities give semantics checks independent of manual pseudocode: carry and overflow against 64-bit host math, MUL/DMUL against int64, DIV1 sequences against host division.
- **[I]** Other vectors are hand-derived from SW operation sections, so one reader writes code and expectation (correlated error). **[S]** SW p.37 calls the C operation text a reference aid; read page images where the text layer is noisy (MAC especially).
- **[O]** No local SH simulator or QEMU found on PATH; the binutils tree has no `sim`. v1.3 found SingleStepTests is SH-4 only and GDB sim differs on RTE. https://github.com/StrikerX3/saturn-tests listed only SCU-DMA directories. None is required.
- **[U]** Without hardware: not-taken slot rules, address-error side effects, MAC with n==m, SLEEP stacked PC. Label as policy; claim documented behavior only.

## Core design, portability, performance
- **[I]** Move the CPU to src/sh2.c with a narrow direct-call bus; add a pure word-to-form decoder and `switch` dispatch. No new dependency, JIT, computed goto, or committed table copied from GPL tool output (compare at test time).
- **[O]/[I]** The pure decoder is required: each load clears at least 2.7 MB (core.c:455-506), roughly 180 GB across 65,536 public loads.
- **[O]** tests/execution_overflow.c and tests/graphics_work_overflow.c include core.c; CMakeLists.txt:26, scripts/check.py:229 and tests/installed_consumer.py:286 name the sources.
- **[O]** UBSan runs in recover mode (CMakeLists.txt:22-23, no halt option found; v1.3 review WR-01), so CPU undefined behavior can pass sanitizer checks. **[I]** Fix this before adding arithmetic.
- **[I]** Write SHAR, sign extension, signed multiply and MAC saturation without signed overflow or implementation-defined conversion. Performance is unmeasured: record attempts per second on existing games before and after, non-gating, with no real-time claim.

## Profile preservation
- **[I]** New profile 6, a superset of 5. Executing refused words changes documented and tested behavior (docs/api-contract.md:158-168; tests/direct_load_contract.c:493-529; tests/execution_contract.c:616-627; tests/profile_contract.c:247-250). Profiles 1-5 keep identical results and fault kinds.
- **[I]** Do not ship a partial ISA: it would force a profile 7, and raising a guest illegal-instruction exception is honest only when no valid word is unimplemented.

## Smallest credible slice: phases and candidate requirements
| Phase | ID | Testable requirement |
|---|---|---|
| 19 Seam and decode oracle | CPU-01 | Profiles 1-5 unchanged: suite passes and a per-profile 65,536-word classification equals the pre-refactor table |
| | CPU-02 | Profile-6 form and fields equal pinned objdump `sh2` for every word; one altered decoder row fails |
| | CPU-03 | Any sanitizer report fails the run; performance baseline recorded |
| 20 ISA closure, 112 forms (split 97 + 15 MAC, divide, RMW if large) | CPU-04 | Data transfer vectors: sign extension, scaling, R0 and GBR forms, n==m aliasing |
| | CPU-05 | ALU, shift and system-register vectors: T, Q, M, S, SR mask; identity checks |
| | CPU-06 | Multiply, MAC saturation bounds, DIV sequences equal host quotient |
| | CPU-07 | A refused access commits no register, memory or flag change, including two-access and auto-increment forms |
| 21 Branches and exceptions, 7 forms | CPU-08 | BT/S, BF/S, JMP, BRAF, BSRF: latched target, slot PC rule, identical across advance partitions; not-taken policy stated |
| | EXC-01 | TRAPA, general and slot illegal: vector, stack order, saved PC, SR unchanged |
| | EXC-02 | RTE round trip; restored SR visible in its slot |
| | EXC-03 | Failed stacking or vector fetch ends in one typed terminal fault with defined state; address errors stay typed faults, listed unmodelled |
| | EXC-04 | Accept-point refusals tested at the internal seam |
| 22 Guest proof and qualification | PRF-01 | Original assembly guest: divide, MAC dot product, stack, BRAF table, TRAPA service, two recovered illegal traps; results in memory and a pass/fail tile screen on the existing VDP1 path |
| | PRF-02 | Independent expectations; wrong vector, wrong saved PC and altered result controls fail; installed relocated consumer passes |

**Size [I], low confidence:** comparable to v1.3 (4 phases, 26 plans **[O]**); expect 16-24 plans. Phase 20 vectors and Phase 19 preservation dominate.
**Budget risk [O]:** sanitizer check 43.38 of 58 s; installed consumer 32.26 of 40 s; installed copy headroom 1,866 B (v1.3 audit); builder script 63,003 of 65,536 bytes (scripts/build_sh2_tracer.py:76). **[I]** Expect to hit at least one.

## Exclusions
Interrupt sources, INTC and SCU; cycles and timing; address-error delivery; DIVU, FRT, DMAC, WDT, SCI, bus, user-break and cache hardware; reset-vector boot; slave SH-2; SH-DSP, FPU and SH-3/4 forms; public register or debugger API; C compiler toolchain; changes to profiles 1-5; hardware, compatibility or speed claims.

## Strongest argument against doing this next
**[I]** It is 119 forms with almost nothing to see and no consumer demanding most of them: every guest is project-authored and uses the existing subset. A same-team guest proves internal consistency, hardware cannot be consulted, and exceptions without interrupts unlock little. The cheaper habit that added TST (implement when a guest needs it) still works, while indexed-color graphics offers a visible result with strong oracles. A sixth profile also adds preservation load against nearly full check budgets.

## Owner decisions
1. Scope: indexed-color graphics next, CPU only, or CPU plus interrupts. **Recommend** CPU first within a fidelity milestone if interrupts follow; otherwise graphics first.
2. New profile 6 (recommended) or amending profiles 3-5.
3. Phase 22 authority: Phase 18 native allowances are spent. **Recommend** one bounded background-only allowance for installed and canonical native and sanitizer runs, else record those as unobserved.
4. Raising any size or time cap: only after splitting or consolidating, with measurements.
5. Accept labelled model policy for the hardware unknowns. New tools (sh-elf GCC, GDB sim) or third-party test binaries: default no.
Rights: cite manuals only; HW carries a no-reproduction notice. No firmware, games, SDK software or hardware use is needed.

## What would change the recommendation
- Up: owner wants compiled homebrew-class guests and approves a compiler toolchain; interrupt research shows a small interrupt slice ending in a visibly interactive guest; a licensed hardware-captured SH-2 corpus appears.
- Down: owner prioritizes visible features; phase research finds MAC or divide semantics irreconcilable between sources; check budgets cannot absorb a profile without large rework.
