# Phase 22: Branches and exceptions - Context

**Gathered:** 2026-12-05
**Status:** Ready for planning

<domain>
## Phase Boundary

Implement and verify the remaining valid SH-2 integer instruction forms on provisional profile 6: delayed and conditional branches, TRAPA and illegal-instruction exception delivery, return from exception, and the Phase 22 internal interrupt-entry seam. Keep profiles 1–5 unchanged. Preserve the independent semantic and compiled-C oracle requirements. Interrupts remain unavailable to guests: this phase adds no production interrupt source, interrupt wake/resume, controller, raster timing, hardware qualification, or native test authority.

</domain>

<decisions>
## Implementation Decisions

### Branch delay slots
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

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Scope, requirements, and operating policy
- `.planning/ROADMAP.md` §Phase 22 — phase goal, success criteria, dependencies, and limits.
- `.planning/REQUIREMENTS.md` — ISA-06, EXC-01 through EXC-04, ORC-03, and ORC-04.
- `.planning/PROJECT.md` — provisional profile 6, deterministic machine boundary, synthetic dispatch tick policy, and interrupt availability boundary.
- `.planning/AUTONOMY.md` — current milestone authority, explicit stops, headless verification policy, and user-granted limits.
- `.planning/STATE.md` — current phase and accumulated decisions.
- `AGENTS.md` — mandatory headless-only test selection and native-work boundary.

### Prior CPU decisions
- `.planning/phases/20-cpu-seam-and-oracles/20-CONTEXT.md` — profile 6 contract, CPU seam, compiled-C oracle policy, and budgets.
- `.planning/phases/21-non-control-instructions/21-CONTEXT.md` — SR model, typed-fault and refusal atomicity pattern, vector expectations, and headless test integration.
- `.planning/phases/21-non-control-instructions/21-RESEARCH.md` — prior source-grounding and portable C implementation guidance.

### SH-2 semantics and execution path
- [Renesas SH-2 SH7047 Group Hardware Manual, Rev. 2.00](https://www.renesas.com/en/document/mah/sh-2-sh7047-group-hardware-manual?r=1054726) — §5.1.3 Table 5.3 for general-illegal and slot-illegal vector numbers; §§5.5–5.6 for saved-PC rules, stack layout, and interrupt no-accept points. This is SH-2 CPU documentation, not Saturn hardware observation.
- [Hitachi SuperH RISC Engine Assembler User's Manual, Rev. 4.0](https://antime.kapsi.fi/sega/files/e702090_superh.pdf) — §3.2.2–3.2.3, Table 3-11, for PC-relative load behavior in delayed slots. Apply SH-2 rows only.
- [Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706) — §6 branch forms, especially BF/S and BT/S; §6 RTE and TRAPA; §6 general instruction notes on illegal and illegal-slot instructions. Apply SH-2 descriptions only; this manual describes the CPU, not observed Saturn behavior.
- `src/sh2.h` and `src/sh2.c` — CPU state, branch-delay state, instruction execution, and typed-fault commit behavior.
- `src/sh2_decode.h` and `src/sh2_decode.c` — canonical instruction forms and decoded operands.
- `src/core.c` and `include/virtuasaturn/core.h` — bounded guest memory access, fault records, terminal stops, tick accounting, and public profile availability.

### Oracle and verification integration
- `tests/sh2_noncontrol_contract.c` and `tests/fixtures/sh2-noncontrol/vectors.h` — current manual-derived vector and CPU-state contract patterns.
- `tests/kernels/README.md` and `tests/kernels/expected-vectors.json` — original freestanding kernel recipe and native expected results.
- `scripts/build_sh2_kernels.py` — compiler admission, kernel set, comparison path, and oracle controls.
- `CMakeLists.txt` and `scripts/check.py` — test registration, explicit headless allowlist, and source identities.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `vs_cpu.delay_pending` and `vs_cpu.delay_target` already represent a latched delayed-branch destination. Current execution implements `BT`, `BF`, `BRA`, `BSR`, `JSR`, and `RTS`; the remaining decoded control forms are gated or refused.
- `vs_core_read`, `vs_core_write`, `vs_core_record_fault`, and `vs_core_data_fault` provide bounded accesses and typed fault reporting. `vs_instance_advance` counts one synthetic tick per attempted dispatch and stops after a faulting tick.
- The decoder already names all 142 integer forms. `tests/sh2_noncontrol_contract.c` captures architectural state, including pending delay state, and the seven existing comparison kernels and their host expectations provide the oracle baseline.

### Established Patterns
- Phase 21 retained direct-load refusals for PC-relative `MOV.W`/`MOV.L` in delay slots. D-06 supersedes that restriction with the SH-2-defined target-plus-two base; the current refusal is at `src/sh2.c` around the direct-load delay-slot gate.
- Profile 6 is provisional and public behavior continues to report interrupts unavailable. Profiles 1–5 results and fault kinds must remain unchanged.
- Failed instruction operands do not commit CPU state; compound operations stage effects until accesses succeed. Extend that refusal discipline to exception entry as chosen in D-02.
- Use manual-derived vectors where compiled C cannot emit or independently establish an instruction form. The compiler and emulator are software oracles, not hardware truth.
- Headless test selections are explicit and non-canonical. Native tests and `ctest` on an AppKit-ON tree remain prohibited.

### Integration Points
- `src/sh2.c`, `src/sh2.h`, and `src/sh2_decode.*` for branch, exception, return, and internal seam behavior.
- `src/core.c` and `include/virtuasaturn/core.h` for existing typed faults, terminal-stop state, and tick accounting; avoid public API changes in this phase.
- `tests/sh2_noncontrol_contract.c`, `tests/fixtures/sh2-noncontrol/vectors.h`, `tests/kernels/`, `scripts/build_sh2_kernels.py`, `CMakeLists.txt`, and `scripts/check.py` for semantic vectors, compiled comparisons, negative controls, and headless registration.

</code_context>

<specifics>
## Specific Ideas

- On a not-taken `BT/S` or `BF/S`, the following sequential instruction is not marked as a delay slot. The policy follows the manual's 1-cycle not-taken path and remains identified as profile model policy.
- On failed exception setup, preserve the pre-entry CPU and stack state and expose one typed terminal fault; do not leave a partial frame.
- PC-relative `MOV.W` and `MOV.L` are permitted in delayed slots and use the delayed target plus two as their PC base; align the longword base down to four bytes before scaling its displacement.
- The not-taken branch policy does not clear the manual-defined interrupt no-accept window after `BT/S` or `BF/S`; acceptance state is distinct from delay-slot state.
- Test the interrupt seam with an injected pending-source value only. Production interrupt sources, guest-visible wake/resume, and hardware behavior remain unavailable.
- Keep the manual's exception tick cost separate from project timing claims: the profile charges one synthetic dispatch tick, not measured Saturn timing.
</specifics>

<deferred>
## Deferred Ideas

- Actual interrupt sources, SCU interrupt controller, raster timeline, and SLEEP wake/resume remain in the next, separately scoped milestone.
- Address-error exception delivery, hardware timing, and hardware/native qualification remain outside Phase 22.

</deferred>

---

*Phase: 22-branches-and-exceptions*
*Context gathered: 2026-12-05*
