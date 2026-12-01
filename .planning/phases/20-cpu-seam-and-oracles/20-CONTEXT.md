# Phase 20: CPU seam and oracles - Context

**Gathered:** 2026-12-01
**Status:** Ready for planning

<domain>
## Phase Boundary

Profile 6 exists as a provisional public profile (built on profile 4: graphics, no audio) on a CPU moved into its own translation unit with a pure decoder. Independent expectations are in place before any new instruction behavior: a 65,536-word decode sweep against the pinned `objdump -m sh2`, and original freestanding C kernels built reproducibly with the pinned local `sh-elf` compiler, each with native sanitized expected results and a recorded first failing run on profile 6. Profiles 1-5 are unchanged. Ends with a measured check-time and size go/no-go against unchanged bounds, and a security audit step. No new instruction forms are implemented here (Phase 21 onward). Requirements: CPU-01, CPU-02, ORC-01, ORC-02.

</domain>

<decisions>
## Implementation Decisions

### Profile 6 public contract
- Public enum `VS_PROFILE_DIRECT_LOAD_SH2 = 6`, profile name string `direct-load-sh2-provisional` — **Reversibility:** one-way — a public enum value and name string in the installed header and consumer tests cannot be withdrawn without breaking installed consumers; accepted by the owner 2026-12-01 as the recommended answer.
- "Provisional, interrupts and timing unavailable" is reported through the existing `vs_profile_get` strings and the `vs_graphics_profile_info` fields (`interrupts_available=0`, `hardware_timing_qualified=0`, `audio_available=0`); no new public struct field in this phase — **Reversibility:** costly — a new public field would change the installed struct layout; the copied CPU-state query is Phase 23 (RUN-02) and stays additive there.
- Profile 6 builds on profile 4 and admits only the VDP2 cycle tuple that Phase 19's recheck found compliant (the manual lists four reads for the 32,768-colour bitmap case; the admitted 44EF FFFF tuple selects two). Profiles 3-5 keep their behavior and corrected claim. See STATE.md carry item (2).
- Profiles 1-5 give identical results and fault kinds; the evidence is a per-profile 65,536-word classification table captured before the CPU moves and compared after.

### Decided autonomously
- [CPU seam] Q: "File split" → Selected: "src/sh2.c holds execution; a pure decoder sits beside it behind an internal header; direct-call bus" — internal files and symbols only
- [CPU seam] Q: "Dispatch style" → Selected: "switch on the decoded form; no JIT, computed goto or committed table copied from tool output" — local to one file
- [CPU seam] Q: "Pre-change evidence" → Selected: "a script captures the per-profile classification table and the QUAL-01 throughput and output digests before the CPU moves, committed as small text records" — records only
- [Oracles] Q: "Decoder oracle" → Selected: "a test runs the pinned objdump -m sh2 over all 65,536 words and compares validity, mnemonic and operand fields; a mutation control alters one decoder row and must fail" — test-only code
- [Oracles] Q: "Kernel layout" → Selected: "fresh original kernels under tests/kernels/ built by a script with the pinned compiler from ignored build/ trees" — test files only
- [Oracles] Q: "Committed artifacts" → Selected: "commit kernel sources, build recipe, toolchain digests and image digests; do not commit images because they carry libgcc" — a policy about files, reviewable later
- [Oracles] Q: "Missing compiler" → Selected: "the check exits with a distinct incomplete code that CTest maps to SKIPPED, never pass" — test script only
- [Oracles] Q: "Native expected results" → Selected: "each kernel is also built with the host compiler under non-recovering sanitizers and its result words are the expectation" — test code only
- [Oracles] Q: "First failing run" → Selected: "recorded in the phase directory as a log with exit status and digest, made before the instructions exist" — record only
- [Budget] Q: "Go/no-go" → Selected: "measure sanitizer time, installed-consumer time, copy headroom and builder size at phase end against unchanged bounds (58 s, 40 s with 36 s owner trigger, 65,536 B); no-go stops before Phase 21" — measurement only
- [Hygiene] Q: "WR-01" → Selected: "first plan fixes check_headless_selection and gets an independent launch review before any run, per the Phase 19 gate rule" — script change

### Claude's Discretion
Exact file and symbol names inside the internal seam, plan count and ordering, and the form of the classification-table record, within the decisions above.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `step_cpu` in `src/core.c` (about lines 1449-1616) implements 23 of 142 forms; CPU state is `vs_cpu` (R0-R15, PC, PR, T, delay, wait).
- Pinned binutils 2.47 `sh-elf` tools in `build/research-sh2-toolchain/work/sh-elf` (CMakeLists.txt:150); local GCC 16.2.0 trial tree in `build/research-sh2-gcc` (ignored, rebuild steps in COMPILER-TRIAL.md).
- Existing admission and tracer scripts (`scripts/sh2_*admission.py`, `scripts/build_sh2_tracer.py`) for assembler-built guests; builder script at 63,003 of 65,536 B.
- `scripts/check.sh --headless` and `scripts/check.py` from Phase 19; `tests/sanitizer_halt_contract.py` with a must-fail control.

### Established Patterns
- Profile helpers `is_direct_load_profile`, `is_graphics_profile`, `profile_exists` gate behavior per profile; profile 5 is profile 4 plus the SCSP seam.
- Tests include `src/core.c` directly (`tests/execution_overflow.c`, `tests/graphics_work_overflow.c`); `CMakeLists.txt:29`, `scripts/check.py` and `tests/installed_consumer.py` name sources, so a new translation unit must be added in all three.
- Public API additions are additive; refusals leave caller storage and machine state unchanged.

### Integration Points
- `include/virtuasaturn/core.h` profile enum (line ~139) and `vs_graphics_profile_get`; `docs/api-contract.md` and the profile contract tests (`tests/profile_contract.c`, `tests/execution_contract.c`, `tests/direct_load_contract.c`) pin current refusals of unimplemented words for profiles 1-5.
- Installed-copy size headroom is 1,866 B, so a new source file must not push the installed copy cap; split before raising any bound.

</code_context>

<specifics>
## Specific Ideas

No specific requirements beyond the roadmap. Write kernels fresh; the compiler-trial kernels were only a toolchain probe. Review libgcc license terms before any guest binary containing it is committed. Every phase carries a security audit step.

</specifics>

<deferred>
## Deferred Ideas

None — discussion stayed within phase scope. Instruction forms, exceptions, the CPU-state query and native evidence belong to Phases 21-23.

</deferred>
