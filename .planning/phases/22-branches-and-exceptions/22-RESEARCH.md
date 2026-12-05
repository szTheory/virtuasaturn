# Phase 22: Branches and exceptions - Research

**Researched:** 2026-12-05
**Domain:** SH-2 integer instructions, branch delay slots, exception entry, and CPU oracles
**Confidence:** MEDIUM

<user_constraints>
## User Constraints

### Locked Decisions
- **D-01:** For a not-taken `BT/S` or `BF/S`, leave no pending delay slot; the next sequential instruction executes as ordinary flow. The profile policy is explicit and labeled as such. A taken delayed conditional branch latches its target before the next instruction. Independently, the documented interrupt no-accept window still covers the instruction immediately following either delayed conditional branch, including the not-taken path.
- **D-06:** `MOV.W @(disp,PC),Rn` and `MOV.L @(disp,PC),Rn` are legal in a delayed slot. When the branch target is `T`, the slot's PC-relative base is `T+2`; `MOV.W` adds `2*disp`, and `MOV.L` aligns `T+2` down to four bytes before adding `4*disp`. This is SH-2 manual-defined behavior, not an owner policy.

### Exception entry and failure state
- **D-02:** If exception stack writes or vector fetch fail, do not expose a partial exception entry. Preserve CPU architectural state and stack memory as they were before entry, then stop with one typed terminal fault. Address errors remain typed faults and are listed as not modeled.
- **D-03:** Use one synthetic tick per attempted instruction dispatch, including the dispatch that enters an exception. This is existing profile model policy, not a claim about SH-2 or Saturn cycle timing.
- **D-07:** Use the SH-2 documented exception mapping: general illegal vector 4 (`VBR+0x10`), slot-illegal vector 6 (`VBR+0x18`), and `TRAPA #imm` vector address `VBR + 4*imm`. Save the next sequential instruction address for TRAPA, the faulting instruction address for a general illegal instruction, and the latched delayed-branch target for a slot-illegal instruction. At the final stack pointer, PC is the first 32-bit entry and SR the second; entry writes SR before PC. Map the manuals' pipeline-relative PC notation to the core's current-instruction PC.
- **D-08:** On successful `RTE`, restore PC and SR and execute the restored-PC delay slot with the restored SR visible. If either stack read fails, do not partially restore: preserve PC, SR, R15, and branch-delay state, then stop with one typed terminal fault at the refused address. This failure rule is an owner-selected profile policy.

### Internal interrupt seam
- **D-04:** The owner explicitly authorized Phase 22 discussion and work including the already-roadmapped internal interrupt seam on 2026-12-05. Implement only the internal entry primitive, acceptance refusal, documented no-accept points, and a test-injected pending-source input to the waiting check. Do not add a production source or guest-visible delivery/wake path; profile 6 continues to report interrupts unavailable. This grants no hardware, native-test, or timing authority.
- **D-09:** Keep interrupt acceptance separate from `delay_pending`. The manual's no-accept window covers the instruction immediately following every delayed branch, even when not-taken `BT/S` or `BF/S` has no architectural delay slot. It also covers the instruction immediately following `LDC`, `LDC.L`, `STC`, `STC.L`, `LDS`, `LDS.L`, `STS`, and `STS.L`. This behavior is source-defined and is exercised only through the authorized internal test seam.

### Semantic and compiled-C oracles
- **D-05:** Follow ORC-03: map every form to its compiled-kernel coverage and manual-derived vectors, and list any form without a semantic check. Follow ORC-04: every comparison kernel must agree between native expectations and profile 6; wrong-expectation and withheld-kernel controls must fail. The report/vector organization and exact test construction are implementation decisions.

### the agent's Discretion
- Follow the Renesas SH-2 manuals for instruction-defined branch, exception, stack order, vector, RTE delay-slot, interrupt masking, and acceptance semantics; map manual PC notation carefully to the core's current-instruction PC.
- Keep exception/frame work inside the CPU and existing bounded bus unless research finds a necessary, narrowly scoped integration point. Use portable C17 arithmetic and preserve the existing fault/commit discipline.
- Preserve the headless-only verification boundary and profiles 1–5. Helper names, test layout, and oracle report organization remain implementation choices.

### Deferred Ideas (OUT OF SCOPE)
- Actual interrupt sources, SCU interrupt controller, raster timeline, and SLEEP wake/resume remain in the next, separately scoped milestone.
- Address-error exception delivery, hardware timing, and hardware/native qualification remain outside Phase 22.
</user_constraints>

## Summary

Phase 22 should complete the remaining 13 control and exception decoder forms in the existing SH-2 core, deliver exceptions for invalid instruction words, and add manual-derived semantic vectors for behaviors compiled C kernels do not establish. Reuse the canonical decoder, CPU's delayed-target state, bounded core reads/writes, typed faults, and Phase 21's state-snapshot/vector style. Convert the manuals' pipeline-relative PC notation to the core's current-instruction PC at a single boundary; mixing those conventions risks off-by-two/off-by-four frame and PC-relative-load errors. [VERIFIED: src/sh2_decode.h:80-81] Source quote: “/* 142 forms plus VS_SH2_FORM_INVALID. */” and “_Static_assert(VS_SH2_FORM_COUNT == 143, \"the SH-2 has 142 instruction forms\");”

The main implementation risk is preserving atomic state when compound operations fail. Exception entry must validate the vector and both stack locations before making a frame visible; RTE must read both stack words before changing PC, SR, R15, or branch state. Existing writes are performed one bounded access at a time: [VERIFIED: src/core.c:1266-1339] the helper signature is “static int write_guest_data(vs_instance *instance, uint32_t address, size_t size, uint32_t value)”. This does not make a pair of frame writes atomic. Add a narrow internal preflight/staging seam if necessary, while preserving SR-before-PC write order. The owner-set not-taken branch rule also requires interrupt acceptance state separate from architectural slot state.

There is a concrete oracle integration gap. The current non-control test excludes the remaining control/exception forms [VERIFIED: tests/sh2_noncontrol_contract.c:54-69], and the kernel builder's guest comparison loop covers only its current-kernel subset: [VERIFIED: scripts/build_sh2_kernels.py:1089-1097] “for kernel in CURRENT_KERNELS:”. ORC-04 requires every comparison kernel checked on profile 6, plus wrong-expectation and withheld-kernel controls. Make the coverage report explicit per form and per oracle. The project requirement states that matching compiled results “none of these is hardware evidence.” [VERIFIED: .planning/REQUIREMENTS.md:9]

**Primary recommendation:** Implement in existing CPU/core seams without public API or dependency changes; stage exception and RTE transitions until all bounded accesses succeed; add manual-derived vectors and all-kernel guest comparisons with both negative controls; use only the authorized headless check.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Branch and delay-slot execution | Deterministic CPU core | — | The emulated CPU owns instruction semantics and architectural state. |
| Exception frame and vector handling | Deterministic CPU core | Bounded guest memory bus | CPU owns PC/SR/SP transitions; memory stays behind the existing bounded bus. |
| Interrupt acceptance seam | Deterministic CPU core | — | Acceptance and waiting checks are internal model behavior; no production source or public delivery path is in scope. |
| Semantic instruction coverage | Test harness | — | Vectors inspect architectural CPU/memory results through the existing test seam. |
| Compiled-C oracle coverage | Kernel builder and runner | — | Native expectation generation and guest comparisons live in the existing kernel workflow. |

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| ISA-06 | All delayed and conditional branch forms latch their target, apply the documented slot rules including PC-relative operands, and give identical results across advance partitions; the not-taken slot choice is labeled model policy. | Use manuals and D-01/D-06; test latching, slot operand bases, acceptance-window independence, and partitioned advances. |
| EXC-01 | TRAPA, general illegal and slot-illegal instructions enter the guest vector with documented vector number, stack order, saved PC and status register, at a defined tick cost; in profile 6 every valid integer instruction word executes and every invalid word raises the documented exception. | Use Renesas exception tables and D-02/D-03/D-07; exercise decoder forms and invalid words with safe deterministic state. |
| EXC-02 | Return from exception restores PC and status register, with the restored status visible in its delay slot. | Use the RTE operation and D-08; stage both stack reads and assert restored SR is visible in the slot. |
| EXC-03 | A failed stack push or vector fetch ends in one typed terminal fault with defined state; address errors remain typed faults and are listed as not modeled. | Reuse bounded bus fault reporting; test vector and each frame-write refusal with CPU/memory snapshots. |
| EXC-04 | The interrupt seam is present and tested internally: one entry primitive with acceptance refusal, the documented no-accept points, and a pending-source input to the waiting check. No interrupt source exists and interrupts stay reported unavailable. | Implement only D-04's injected internal seam; test refusal and the independent no-accept latch without production source, guest wake, or public availability change. |
| ORC-03 | Forms the compiler does not emit are checked by vectors derived from the manual's operation descriptions, using host arithmetic identities where one applies; a report lists which forms each oracle covers and names any form with no semantic check. | Build a form-by-form matrix for manual vectors and compiled kernels; report uncovered forms instead of treating instruction-name coverage as proof. |
| ORC-04 | Every comparison kernel gives identical results natively and on profile 6, and wrong-expectation and withheld-kernel controls fail. | Expand profile-6 runner execution to every comparison kernel; preserve both negative controls. |
</phase_requirements>

## Project Constraints (from AGENTS.md)

- Treat LibFuturo as an architectural consideration only; it has no Saturn profile and is not a required dependency without a real consumer. [VERIFIED: AGENTS.md:23-26]
- Preserve the deterministic-machine boundary and keep host clocks/files/input/presentation/storage outside it. [VERIFIED: AGENTS.md:27-31]
- Saturn regions/firmware area-code behavior and NTSC/PAL timing are separate; any support claim must name its machine, firmware, media, peripheral, build, and evidence profile. [VERIFIED: AGENTS.md:32-34]
- Prefer portable C, choose the edition/toolchain from evidence, keep dependencies few and justified, and track copied-code provenance. [VERIFIED: AGENTS.md:38-43]
- Do not commit or redistribute protected firmware, games, tracks, saves, test binaries, or SDK material without documented permission; do not use protected content in public CI without permission. [VERIFIED: AGENTS.md:44-47]
- Keep source facts, observations, historical reports, measurements, inference, recommendations, owner decisions, and unknowns distinct; emulator comparison is not independent hardware truth. [VERIFIED: AGENTS.md:58-61]
- Keep verification headless: AppKit off, exclude fixture setup with `--fixture-exclude-any '.*'`, inspect `ctest -N` for the exact selection, and omit installed validators from headless-only selections. Do not enable native tests or run CTest on AppKit-on trees. [VERIFIED: AGENTS.md:65-87]
- The configured developer check is `./scripts/check.sh --headless`. Source quote: `"test_command": "./scripts/check.sh --headless"`. [VERIFIED: .planning/config.json:57]
- Keep private workspace paths, IDs, business plans, credentials, personal names, user disc inventories, firmware, games, and saves out of project files/public artifacts; public docs cite public sources and work without private context. [VERIFIED: AGENTS.md:98-103]

## Standard Stack

### Core

| Component | Version | Purpose | Why Standard |
|-----------|---------|---------|--------------|
| Portable C | C17, required with extensions disabled | SH-2 execution and state transitions | Project direction; CMake fixes the language mode. |
| Existing decoder, CPU, and core bus | In repository | Decoded forms, delayed state, bounded reads/writes, typed faults | Canonical paths already carry Phase 21's commit/refusal discipline. |
| Kernel builder and runner | In repository | Native expected outputs and profile-6 comparisons | Existing freestanding-kernel workflow; no runtime dependency added. |

The C standard is explicit: [VERIFIED: CMakeLists.txt:5-7] “set(CMAKE_C_STANDARD 17)”, “set(CMAKE_C_STANDARD_REQUIRED ON)”, “set(CMAKE_C_EXTENSIONS OFF)”.

### Supporting

| Tool or component | Version observed | Purpose |
|-------------------|------------------|---------|
| Apple Clang | 21 | Host build and native expected kernel outputs |
| GNU SH cross compiler | 16.2.0 | Compile comparison kernels for profile 6 |
| GNU assembler/linker/binutils | 2.47.20260726 | Assemble, link, and inspect freestanding kernels |
| CMake / CTest | 4.4.3 | Headless build and test registration |
| Python | 3.15.2 | Repository check and kernel scripts |

Versions were observed in the research environment on 2026-12-05. [VERIFIED: environment command probes, 2026-12-05] No external package install is required.

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Existing C CPU and bounded bus | New emulator subsystem or generic memory transaction framework | Adds abstraction surface for one phase; use a narrowly scoped private preflight only if necessary. |
| Manuals, semantic vectors, and compiled-C kernels | Third-party emulator as expected-value source | A second emulator is not independent hardware truth and may share assumptions; it can only be supplementary. |

**Installation:** None.

## Architecture Patterns

### System Architecture Diagram

```mermaid
flowchart LR
  Word[Instruction word] --> Decode[Canonical SH-2 decoder]
  Decode -->|valid control form| CPU[CPU branch / slot / exception transition]
  Decode -->|invalid word| CPU
  CPU -->|bounded reads and staged writes| Bus[Existing guest memory bus]
  Bus -->|result or typed refusal| CPU
  CPU -->|result or terminal stop| Tick[Profile-6 tick dispatcher]
  Tick -->|state snapshot| Semantic[Manual-derived vectors]
  Kernel[Freestanding C kernel] -->|compiled image| Guest[Profile-6 runner]
  Kernel -->|native outputs| Expected[Native expectation record]
  Guest --> Compare[Per-kernel comparison]
  Expected --> Compare
  Semantic --> Coverage[Per-form oracle report]
  Compare --> Coverage
```

### Recommended Project Structure

Keep work in the existing CPU/core/test seams:

- CPU execution and internal acceptance state: `src/sh2.c` and `src/sh2.h`.
- Canonical decoded forms: `src/sh2_decode.c` and `src/sh2_decode.h`.
- Bounded accesses, typed faults, tick accounting: `src/core.c` and `include/virtuasaturn/core.h`, only where required.
- Manual-derived state vectors: current SH-2 contract/fixture test area.
- All-kernel profile execution and negative controls: `scripts/build_sh2_kernels.py` and `tests/kernels/`.
- Headless test registration and source identity: `CMakeLists.txt` and `scripts/check.py`.

### Pattern 1: Latch branch effects before the slot

**What:** Compute a delayed destination from pre-slot state, latch it, run the slot as its own instruction dispatch, then commit the target after a successful slot.

**When to use:** Taken delayed branches, subroutine branches, register-indirect delayed branches, RTS, and RTE.

Example pseudocode:

    target = branch_pc + 4 + signed_displacement * 2
    stage delay_target = target
    execute the next instruction
    if the slot succeeds, commit PC = target

For PC-relative word/long loads in a slot, use the slot base T+2; align the longword base down to four bytes before scaling displacement. See the [Hitachi SuperH Assembler User's Manual, §§3.2.2–3.2.3](https://antime.kapsi.fi/sega/files/e702090_superh.pdf), applying the SH-2 row. Existing MOVA code already uses the target-plus-two alignment shape: [VERIFIED: src/sh2.c:1093-1097] exact quote: “((latched_target + UINT32_C(2)) & ~UINT32_C(3))” and “(uint32_t)insn.disp * UINT32_C(4)”.

### Pattern 2: Keep interrupt acceptance separate from the architectural slot

**What:** Track instruction-after-delayed-branch no-accept state independently from `delay_pending`. A not-taken delayed conditional has no architectural pending slot under the locked policy, but its following instruction remains in the manual-defined acceptance restriction. Clear the acceptance latch only after that instruction dispatches.

**When to use:** Every delayed-branch path and after the listed status/control-register transfer forms. The Renesas SH-2 hardware manual documents these points in §5.6; this phase exercises them only through the injected internal seam.

### Pattern 3: Stage compound state transitions

**What:** Read or preflight all required guest values and validate write locations before changing architectural state. Commit CPU state only after all required accesses succeed. Keep required stack bus write order.

**When to use:** Exception entry and RTE. Entry validates vector and full frame before changing stack memory. RTE reads both stack words before changing PC, SR, SP, or delay state.

Example pseudocode:

    snapshot CPU and affected stack memory
    vector = bounded_read(vector_address)
    preflight both frame locations
    if any access refuses:
        record one typed terminal fault
        preserve the snapshot
    else:
        write SR, then PC
        commit SP and handler PC

This is a phase-local rule, not a reason to create a generic memory transaction API.

### Pattern 4: Report oracle coverage by instruction form

**What:** Record manual-vector coverage, compiled-kernel coverage, and whether a semantic check exists for every decoder form.

**When to use:** ORC-03/ORC-04. The existing contract excludes the invalid form and remaining control/exception forms from its successful non-control vectors. [VERIFIED: tests/sh2_noncontrol_contract.c:54-69] Verbatim names from the source:

    VS_SH2_FORM_BF_DISP, VS_SH2_FORM_BF_S_DISP,
    VS_SH2_FORM_BT_DISP, VS_SH2_FORM_BT_S_DISP,
    VS_SH2_FORM_BRA_DISP, VS_SH2_FORM_BRAF_RM,
    VS_SH2_FORM_BSR_DISP, VS_SH2_FORM_BSRF_RM,
    VS_SH2_FORM_JMP_AT_RM, VS_SH2_FORM_JSR_AT_RM,
    VS_SH2_FORM_RTS, VS_SH2_FORM_RTE,
    VS_SH2_FORM_TRAPA_IMM, VS_SH2_FORM_INVALID

The same contract expects 129 successful non-control forms: [VERIFIED: tests/sh2_noncontrol_contract.c:468-470] exact quote: “if (covered != 129U) {” and “expected 129 successful non-control forms”.

### Anti-Patterns to Avoid

- Reuse delay-pending state for interrupt refusal; the not-taken path needs refusal with no slot.
- Apply manual pipeline PC values directly; map them to the core's current-instruction PC once.
- Commit the first exception-frame write before knowing the second can succeed.
- Treat invalid instructions as terminal unsupported instructions; Phase 22 requires guest exception delivery.
- Call kernels covered because a native expectation exists; guest execution is a separate operation.
- Increase image limits/timeouts without a demonstrated need.
- Claim hardware accuracy from native/profile agreement.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Opcode decode | Second control/exception decoder | Canonical SH-2 decoder | Duplicate decode can disagree on valid/invalid words. |
| Guest memory access | Direct array access or bus bypass | Existing bounded bus and typed refusal path | Preserves bounds and fault reporting. |
| Generic memory transaction | Public or whole-core transaction system | Narrow private frame preflight/staging if required | Only this compound operation needs all-or-nothing behavior. |
| Expected semantics | Third-party emulator as ground truth | Manuals, semantic vectors, compiled-C checks | Software agreement does not establish hardware truth. |
| Interrupt subsystem | Production source/controller/wake behavior | Authorized internal injected seam | Sources, controller, and wake/resume are deferred. |

**Key insight:** The hard part is aligning PC, slot, bus-failure, and exception-frame commits. Keep those transitions inside the existing CPU/bus boundary, with explicit refusal state and no partial mutation.

## Common Pitfalls

### Pitfall 1: PC base off by two or four
**What goes wrong:** Slot PC-relative loads use branch address or ordinary sequential PC; MOV.L also uses an unaligned base.
**Why it happens:** Manuals express operations in pipeline-relative terms.
**How to avoid:** Test varied target alignment, positive/negative displacement, and both load widths against the manual formula.
**Warning signs:** MOV.W passes while MOV.L changes only with target alignment, or handler PC differs by a pipeline adjustment.

### Pitfall 2: Slot and acceptance state are coupled
**What goes wrong:** A not-taken delayed conditional clears interrupt refusal too early.
**Why it happens:** One boolean represents distinct architectural and acceptance concepts.
**How to avoid:** Keep a separate acceptance latch; test taken and not-taken forms and the following instruction.
**Warning signs:** No-accept tests pass only for taken paths.

### Pitfall 3: Partial entry or RTE commit
**What goes wrong:** A refused vector or second stack access changes PC, SR, SP, branch state, or stack memory.
**Why it happens:** Per-operation success does not make a pair atomic.
**How to avoid:** Snapshot CPU and stack; inject refusal at vector fetch and each stack access; compare all required unchanged fields.
**Warning signs:** A typed fault is reported but state differs from the snapshot.

### Pitfall 4: Illegal-slot classification uses stale state
**What goes wrong:** General-illegal delivery is selected for an instruction that should be slot-illegal, or acceptance state is mistaken for a real slot.
**Why it happens:** The pending architectural slot and interrupt no-accept latch are conflated.
**How to avoid:** Test invalid and PC-rewriting instructions in a taken slot; test ordinary flow after the locked not-taken path.
**Warning signs:** Vector or saved PC changes with unrelated acceptance state.

### Pitfall 5: Oracle report overstates coverage
**What goes wrong:** A kernel has native expected values but never ran in profile 6, or the withheld-kernel control passes.
**Why it happens:** Native expectation generation and guest execution use separate loops.
**How to avoid:** Run every comparison kernel in profile 6 and enumerate coverage per oracle and form.
**Warning signs:** Guest output lists only the current-kernel subset.

### Pitfall 6: Verification crosses the native boundary
**What goes wrong:** A test selection starts AppKit or an installed native fixture.
**Why it happens:** AppKit-off alone does not remove every fixture or validator.
**How to avoid:** Use the headless check; for direct CTest use an AppKit-off tree, required fixture exclusion, inspect `ctest -N`, and omit installed validators. Never run CTest on AppKit-on.
**Warning signs:** Selected tests include native or installed-consumer validators.

## Code Examples

These are implementation sketches; translate manual pipeline notation to the core's current-instruction PC.

### Delayed branch target and slot base

    target = branch_pc + 4 + signed_disp * 2
    word_slot_base = target + 2
    long_slot_base = align_down(target + 2, 4)
    word_address = word_slot_base + zero_extend(disp) * 2
    long_address = long_slot_base + zero_extend(disp) * 4

Source: Renesas [SH-1/SH-2/SH-DSP Software Manual, §§6.1.7, 6.1.13, 6.1.34](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706); delayed-slot PC rule corroborated by [Hitachi SuperH Assembler User's Manual, §§3.2.2–3.2.3](https://antime.kapsi.fi/sega/files/e702090_superh.pdf). D-06 locks this rule for the profile.

### Exception frame and dispatch tick

    frame_start = old_sp - 8
    stage SR at frame_start
    stage saved_PC at frame_start + 4
    on refused vector/frame access: preserve CPU and memory; report one typed stop
    otherwise write SR, then PC; commit SP = frame_start and PC = fetched_vector
    charge one synthetic dispatch tick for the attempted instruction

Source: [Renesas SH-2 SH7047 Group Hardware Manual, §§5.1.3 and 5.5](https://www.renesas.com/en/document/mah/sh-2-sh7047-group-hardware-manual?r=1054726) for vectors and frame order. Atomic failure and one synthetic tick are D-02/D-03 profile rules, not hardware timing claims.

### All-kernel comparison

    for each comparison kernel:
        expected = native_expectation(kernel)
        actual = run_profile6(kernel)
        require(actual equals expected)
    require(wrong-expectation control fails)
    require(withheld-kernel control fails)

Builder source already separates kernel sets. [VERIFIED: scripts/build_sh2_kernels.py:68-71] Verbatim source values: “KERNELS = (\"arith_logic\", \"shifts_rotates\", \"multiply_divide\", \"narrow_memory\", \"compare_test\", \"call_chain\", \"dense_switch\")”, “CURRENT_KERNELS = (\"noncontrol_results\",)”, and “ALL_KERNELS = KERNELS + CURRENT_KERNELS”. The profile runner currently loops over CURRENT_KERNELS only: [VERIFIED: scripts/build_sh2_kernels.py:1089-1097] source quote: “for kernel in CURRENT_KERNELS:”.

## State of the Art

| Existing approach | Phase 22 target | Impact |
|-------------------|-----------------|--------|
| Phase 21 expects 129 successful non-control forms and excludes the remaining control/exception forms plus invalid words. | Complete control/exception execution and invalid-word exception delivery. | Extend the current contract and vectors. [VERIFIED: tests/sh2_noncontrol_contract.c:54-69, 468-470] |
| Kernel builder has historical and current kernel sets, but profile execution checks only the current subset. | Compare every kernel against profile 6 and add a withheld-kernel failure control. | Make ORC-04 observable for each comparison kernel. [VERIFIED: scripts/build_sh2_kernels.py:68-71, 1089-1097] |
| PC-relative MOV.W/MOV.L are refused in a delay slot. | Permit them in a taken slot using D-06's target-plus-two base. | Remove the refusal only with manual-derived slot vectors. [VERIFIED: src/sh2.c:392-402] |
| CPU state has distinct branch target/pending and wait fields. | Keep those separate and add internal acceptance refusal state. | False conditional paths can have no slot and still retain no-accept behavior. [VERIFIED: src/sh2.h:31-34] |

The current direct-load gate contains the explicit delay-slot refusal: [VERIFIED: src/sh2.c:396-401] “((in_delay_slot && (insn.form == VS_SH2_FORM_MOV_W_AT_DISP_PC_RN ||” and “insn.form == VS_SH2_FORM_MOV_L_AT_DISP_PC_RN ||”. D-06 supersedes this gate for those forms.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | A private injected maskable level and vector can exercise the eligibility/entry path without adding production interrupt state. [RESOLVED IN 22-03-PLAN] | Interrupt seam | No source identity, controller, timing, wake/resume, or public delivery path is modeled. |
| A2 | The full 16-bit sweep can use the canonical decoder plus per-form bounded state and memory seeds to distinguish valid execution from operand refusal. [RESOLVED IN 22-04-PLAN] | EXC-01 | Each word is reset and observed independently; coverage remains a software observation, not hardware evidence. |
| A3 | A private core-side frame operation can preflight bounded accesses and stage the exception frame without changing the public bus API. [RESOLVED IN 22-01-PLAN] | Exception frame | Prepared writes preserve SR-then-PC ordering and leave no partial state on refusal. |
| A4 | Native outputs and profile-6 execution are useful independent software oracles for comparison kernels. [ASSUMED] | ORC-04 | Compiler and emulator assumptions may correlate; retain manual vectors and report oracle boundaries. |
| A5 | SH-2 CPU manual semantics are the right source for the provisional profile absent Saturn hardware observation. [ASSUMED] | Behavior mapping | Later hardware qualification could find Saturn integration differences. |

## Planning Resolutions

The phase plans resolved all three implementation questions without changing the
locked behavior or authority boundary:

1. **Frame preflight — 22-01-PLAN:** Keep CPU semantics and commits in
   `src/sh2.c`; add the narrowly scoped private `vs_core_exception_frame` in
   `src/core.c`, declared in `src/sh2.h`. It validates both write destinations
   and the vector read through bounded bus policy, stages alias-aware values,
   then performs the two writes in SR-before-PC order. No public bus API changes.
2. **Opcode sweep — 22-04-PLAN:** Dispatch all 65,536 instruction words from
   controlled profile-6 state. Reset the CPU and bounded touched spans between
   words, seed operands by decoded form, require valid forms to complete their
   defined dispatch without unrelated data-access faults, and require invalid
   words outside a slot to enter general-illegal vector 4. Keep the exact word
   count distinct from per-form semantic and kernel coverage.
3. **Injected pending source — 22-03-PLAN:** Represent the internal test input
   with a maskable level and vector number; level zero means absent, accepted
   levels are 1–15 and vectors are 0–255. Share the eligibility predicate
   between the private entry primitive and injected waiting check. Production
   paths provide no request and create no source, controller, wake behavior,
   or guest-visible interrupt delivery.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| C compiler | Host build and native kernel expectations | Yes | Apple Clang 21 | None needed |
| SH cross compiler | Comparison kernel build | Yes | GNU SH cross compiler 16.2.0 | None needed |
| GNU assembler/linker/binutils | Freestanding kernel build | Yes | 2.47.20260726 | None needed |
| CMake / CTest | Headless build and registration | Yes | 4.4.3 | None needed |
| Python | Repository check and kernel tooling | Yes | 3.15.2 | None needed |

Versions were observed in the research environment on 2026-12-05. [VERIFIED: environment command probes, 2026-12-05] No external package is missing, and this phase needs no package installation.

## Validation Architecture

Nyquist validation is enabled. [VERIFIED: .planning/config.json:26] Exact source value: `"nyquist_validation": true`.

### Test Framework

| Property | Value |
|----------|-------|
| Framework | CMake/CTest, C contracts, Python kernel tooling |
| Config file | CMakeLists.txt and scripts/check.py |
| Quick run command | `./scripts/check.sh --headless` |
| Full suite command | `./scripts/check.sh --headless` |
| Sanitizer command | `./scripts/check.sh --headless --sanitize` |

Research did not run tests. During implementation, keep AppKit OFF; exclude automatic fixture setup using `--fixture-exclude-any '.*'`; inspect `ctest -N` for the exact selection; omit validators such as `original_game_contract` from headless-only selections. Do not pass `--native`, launch an appkit runner except in self-test mode, or use CTest on AppKit-ON trees.

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| ISA-06 | Branch target/slot rules, PC-relative slot loads, partition equivalence | Unit/contract | `./scripts/check.sh --headless` | Existing contract harness; add Phase 22 vectors |
| EXC-01 | Exception vectors/frame/saved PC, valid and invalid execution, synthetic tick | Unit/contract | `./scripts/check.sh --headless` | Add exception vectors and word sweep |
| EXC-02 | RTE restore and restored SR in slot; atomic refusal | Unit/contract | `./scripts/check.sh --headless` | Add success/refusal vectors |
| EXC-03 | Vector and stack-write refusal, single typed stop, unchanged state | Unit/contract | `./scripts/check.sh --headless` | Reuse typed-fault pattern; add snapshots |
| EXC-04 | Internal acceptance refusal, no-accept points, pending injection | Unit/contract | `./scripts/check.sh --headless` | Add internal-only seam checks |
| ORC-03 | Per-form manual/kernel coverage and uncovered-form report | Contract/report | `./scripts/check.sh --headless` | Extend vector/report inputs |
| ORC-04 | Every comparison kernel matches native; both negative controls fail | Script integration | `./scripts/check.sh --headless` | Builder exists; expand guest loop and add withheld control |

### Sampling Rate

- Per task: run the narrow headless contract or builder check after inspecting its exact selection; keep AppKit OFF and fixture exclusion in force.
- Integration gate: `./scripts/check.sh --headless`.
- Sanitizer gate: `./scripts/check.sh --headless --sanitize`.

### Wave 0 Gaps

- Add manual-derived branch, exception, RTE, refusal, and interrupt-seam vectors as phase implementation work.
- Extend the builder to run every comparison kernel in profile 6 and add the withheld-kernel failure control.
- Add a form/oracle coverage report and a deterministic full-word validity/execution strategy.
- No test framework installation or external package is required.

## Security Domain

Security enforcement is enabled at ASVS level 1, with high as the blocking threshold. [VERIFIED: .planning/config.json:50-52] Exact values: `"security_enforcement": true`, `"security_asvs_level": 1`, and `"security_block_on": "high"`.

For this native C phase, focus on memory bounds, integer arithmetic, decoder validation, and commit/refusal state. OWASP ASVS 5.0.0 was published as the current stable version on 2025-05-30; V1 and V2 address encoding/sanitization and validation/business logic controls. [CITED: https://asvs.owasp.org/; https://github.com/OWASP/ASVS/blob/master/5.0/en/0x11-V2-Validation-and-Business-Logic.md] This is a narrow security lens, not a compliance claim.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V1 Encoding and Sanitization | Yes, narrowly | Bound memory reads/writes; use explicit-width arithmetic and avoid overflow/undefined behavior. |
| V2 Validation and Business Logic | Yes, narrowly | Validate instruction form, guest addresses, and transition preconditions before commit. |
| Web authentication/session, access control, crypto, file handling, and network/API controls | No | No corresponding boundary is added by this C-only phase. |

### Known Threat Patterns for C Emulator Core

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Out-of-range guest stack/vector access | Tampering / Denial of Service | Use bounded bus helpers and typed terminal refusal. |
| Wrap in branch, vector, or stack arithmetic | Tampering | Use explicit-width arithmetic and validate before dereference. |
| Partial state after compound refusal | Tampering | Stage CPU changes and preflight all frame operations before commit. |
| Opcode classification confusion | Tampering | Use canonical decoder and form/word coverage. |
| Protected or adversarial binary fixtures | Information disclosure / execution risk | Use synthetic/manual-derived vectors; do not add protected content. |

## Sources

### Primary (MEDIUM confidence)

- Renesas, [SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706) — §§6.1.7/6.1.13 branch forms, §6.1.34 PC-relative MOV forms, §6.1.51 RTE, §6.1.69 TRAPA.
- Renesas, [SH-2 SH7047 Group Hardware Manual, Rev. 2.00](https://www.renesas.com/en/document/mah/sh-2-sh7047-group-hardware-manual?r=1054726) — §5.1.3 exception vectors and §§5.5–5.6 exception frame, saved-PC, and no-accept behavior. CPU documentation, not Saturn hardware observation.
- OWASP, [Application Security Verification Standard](https://asvs.owasp.org/) and [V2 Validation and Business Logic](https://github.com/OWASP/ASVS/blob/master/5.0/en/0x11-V2-Validation-and-Business-Logic.md) — current taxonomy and applicability lens.

### Secondary (MEDIUM confidence)

- Hitachi, [SuperH RISC Engine Assembler User's Manual, Rev. 4.0](https://antime.kapsi.fi/sega/files/e702090_superh.pdf) — §§3.2.2–3.2.3 delayed-slot PC/alignment behavior; archival mirror, used as corroboration.

### In-repository sources (HIGH confidence for current implementation)

- `src/sh2.h`, `src/sh2.c`, `src/sh2_decode.h`, `src/core.c`, `include/virtuasaturn/core.h` — CPU/decode/bounded bus/typed-fault paths read during research.
- `tests/sh2_noncontrol_contract.c` and `tests/fixtures/sh2-noncontrol/vectors.h` — contract and vector patterns.
- `scripts/build_sh2_kernels.py` and `tests/kernels/README.md` — native expectation/profile comparison.
- `CMakeLists.txt`, `scripts/check.py`, `AGENTS.md`, and `.planning/config.json` — build/test registration and project policy.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing C17 core and tools were inspected/probed; no new package is needed.
- Architecture: MEDIUM — current code and manufacturer CPU manuals were read; Saturn hardware behavior was not observed.
- Pitfalls: MEDIUM — atomicity and oracle gaps are visible in current code and requirements; exact helper placement is an implementation choice.

**Research date:** 2026-12-05
**Valid until:** 2027-01-04 for architecture; re-check sources if scope changes.
