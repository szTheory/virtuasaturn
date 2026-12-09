# Phase 21: Non-control instructions - Context

**Gathered:** 2026-12-04
**Status:** Ready for planning

<domain>
## Phase Boundary

Implement and verify every non-control SH-2 integer form on provisional profile 6: data transfers, arithmetic and logic, shifts and rotates, system-register operations, multiply and multiply-accumulate, divide-step, and read-modify-write forms. Results follow the public SH-2 manual and use independent host or manual-derived expectations. A refused access must leave the instruction's register, flag, and memory effects uncommitted. Profiles 1-5 keep their current behavior. Branches and exceptions remain in Phase 22; interrupts, timing, new devices, retail boot, and hardware-accuracy claims stay outside v1.4.

</domain>

<decisions>
## Implementation Decisions

### CPU state and status register
- **D-01:** Store SR as the canonical status word and derive T from its documented bit. Define the documented writable SR mask from the SH-2 manual and use it consistently for status-register loads and arithmetic flags; avoid a separate mutable T field that can disagree with SR.
- **D-02:** Initialize SR, GBR, VBR, MACH, MACL, and PR to explicit zero values after reset and load. Preserve existing PC and R15 initialization. Document these as deterministic profile-6 model values, without claiming hardware power-on or reset behavior.

### Compound access and refusal atomicity
- **D-03:** Snapshot source/base operands and stage instruction results. Use `vs_core_read` and `vs_core_write` for all guest memory and mapped-device access. Commit register, SR, MACH/MACL, and auto-update effects only after all required accesses succeed; a refused final write must leave guest memory unchanged. Determine same-register post-increment/decrement cases from the manual and pin each relevant case with vectors. Keep the solution in CPU execution rather than adding a general bus transaction API.

### Division oracle domain
- **D-04:** State the fixed dividend/divisor vectors used to compare DIV1 sequences with host quotients. Divisors are nonzero, and signed vectors exclude `INT32_MIN / -1`, which C does not define. Include both signs and boundary values; use manual-derived expectations for instruction-step flags and cases outside this host-quotient domain.

### Oracle coverage and historical first-failure evidence
- **D-05:** Extend the original freestanding C kernels and their host-sanitized expectations where they provide useful compiled coverage. Add manual-derived vectors for forms the compiler does not emit. The full per-form oracle inventory remains an ORC-03 Phase 22 deliverable.
- **D-06:** Preserve Phase 20 first-failure record contents and source/image digest checks. In the same commit as the first newly executable form, change only `outcome_pinned` to `false`; historical outcomes remain observations while current outcomes stop being pinned to the old refusal point.
- **D-07:** Keep added tests in the explicit headless allowlist and update the corresponding test and source-identity sets. Do not enable or run native tests in this phase.

### the agent's Discretion
- Internal helper names and grouping of instruction cases, plan count and ordering, division vector values within D-04, and the organization of manual-derived vector files.
- Use portable C17 bit-vector arithmetic with defined unsigned wrap and explicit masks; avoid signed overflow, out-of-range shifts, and implementation-defined conversions.
- Reuse the existing kernel recipe and size limits. If expanded checks approach a current per-test or phase deadline, split the check or justify a narrowly bounded test timeout from measurements; do not raise the project check deadline or image cap.

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.** The phase researcher must add public primary-source citations for the SH-2 semantics it verifies.

### Project scope and requirements
- `.planning/ROADMAP.md` §Phase 21 — boundary, requirements, and success criteria.
- `.planning/REQUIREMENTS.md` — ISA-01 through ISA-05; ORC-03 is scheduled for Phase 22.
- `.planning/PROJECT.md` — current milestone and deterministic machine boundary.
- `.planning/AUTONOMY.md` — owner-approved milestone scope, headless boundary, and rights/privacy stops.
- `AGENTS.md` — workspace and project operating constraints, including the mandatory headless-only verification boundary.
- `.planning/STATE.md` — current phase, inherited decisions, and unchanged budgets.
- `.planning/research/v1.4-scope/COMPILER-TRIAL.md` — approved local, test-only compiler recipe and pin.

### Phase 20 decisions and observations
- `.planning/phases/20-cpu-seam-and-oracles/20-CONTEXT.md` — profile 6 contract, CPU seam, kernel oracle policy, and budgets.
- `.planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.md` and `.planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json` — historical observations and the outcome-pin transition rule.
- `.planning/phases/20-cpu-seam-and-oracles/20-LAUNCH-CHECK.md` — current headless timing and evidence limits.

### CPU and bus implementation
- `src/sh2.h` and `src/sh2.c` — internal CPU state, execution switch, and fault-commit behavior.
- `src/sh2_decode.h` and `src/sh2_decode.c` — canonical form names and decoded operand fields.
- `src/core.c` — reset/load state, direct-load memory map, and the bounded guest read/write bus.
- `tests/execution_contract.c` — existing refused-store atomicity contract.

### Kernel oracles and headless test integration
- `tests/kernels/README.md`, `tests/kernels/kernel.h`, and `tests/kernels/expected-vectors.json` — original-kernel recipe, host expectations, size bounds, and evidence handling.
- `tests/kernels/arith_logic.c`, `tests/kernels/narrow_memory.c`, and `tests/kernels/multiply_divide.c` — existing arithmetic, memory, and quotient comparison coverage patterns.
- `scripts/build_sh2_kernels.py` — compiler admission, vectors, first-failure pin, and runner constraints.
- `CMakeLists.txt` and `scripts/check.py` — test registration, headless classification, and source identity lists.

</canonical_refs>

<code_context>
## Existing Code Insights

### Reusable Assets
- `vs_sh2_step` already dispatches decoded forms through a switch and gates new execution through `sh2_form_enabled`; the profile rules identify profile 6 as direct-load.
- The pure decoder already names all 142 forms and extracts signed/unsigned immediate and displacement fields. Phase 21 need not change decode scope unless research finds a documented decode defect.
- `vs_core_read` and `vs_core_write` preserve the memory-map/device boundary and report per-access success. The existing CPU delays a destination-register write until a single read succeeds.
- Seven original freestanding kernels have 17-word host-sanitized result vectors. Their recipe checks reproducible images, compiler provenance, a 4 KiB image limit, and a tripwire for currently unexecuted forms.

### Established Patterns
- The CPU state is internal in `src/sh2.h`; `clear_execution_state` zeroes it, and direct load sets PC and R15. Profiles 1-5 behavior and public headers must remain unchanged.
- Guest bus writes validate supported spans before committing. Compound instructions still need to stage CPU state until every access succeeds, especially two-read MAC and read-modify-write forms.
- Current faulting instructions leave PC and CPU operands unchanged while recording one typed guest fault. Preserve this order for newly implemented forms.
- The host comparison source avoids undefined C divisions and uses unsigned operations, bounded shifts, and explicit widening for sanitizer-backed expectations.
- Headless test selection is explicit. New registrations, test-list sets, and source identity lists must stay synchronized.

### Integration Points
- `src/sh2_decode.h` form enum, `src/sh2.c` execution and gating, `src/sh2.h` internal machine state, and `src/core.c` bus/reset integration.
- `tests/kernels/` and `scripts/build_sh2_kernels.py` for compiled C and host-sanitized results; manual-derived vectors cover forms the compiler does not emit.
- `CMakeLists.txt` and `scripts/check.py` for test registration, limits, and the headless allowlist.

</code_context>

<specifics>
## Specific Ideas

- The zero register defaults are software-profile policy; no Saturn hardware reset state has been observed.
- Phase 20's first-failure record remains a historical record. Its old runner outcome stops being pinned when Phase 21 first makes an instruction executable; source and image digests remain checked.
- All source-derived instruction claims should be tied to the named public SH-2 manual and checked with independent vectors. The compiler output is not a hardware oracle.

</specifics>

<deferred>
## Deferred Ideas

None — discussion stayed within Phase 21 scope.

</deferred>

---

*Phase: 21-non-control-instructions*
*Context gathered: 2026-12-04*
