# Phase 3: Shared-Machine Interaction Evidence - Context

**Gathered:** 2026-11-09
**Status:** Ready for planning
**Selection mode:** Owner-authorized autonomous reversible defaults; no new owner decision.

<domain>
## Phase Boundary
CORE-04, INPUT-01, RUN-02/03/04: original dual-SH2 shared-memory and narrow SCU transfer observations, fixed logical digital input, repeatability and complete failure-sensitive evidence. No protected files, retail boot, hardware cycles, interrupt resume, renderer/audio or media implementation.
</domain>

<decisions>
## Implementation Decisions

### Profile and scheduler
- Preserve Phase2 direct-diagnostic behavior, tick meaning, fixture and tests. Add a separately named shared-machine diagnostic profile within the same canonical opaque machine implementation; profile-local assumptions/limits are explicit, not a second emulator core.
- Two real SH2 execution contexts share instance-owned RAM and the common decoder. Public observations remain guest memory and typed outcomes, not exposing CPU internals.
- Prefer a simple bounded fixed per-timestamp schedule (logical input, SCU, master, slave) with at most one admitted instruction per runnable CPU per synthetic machine tick and constant bounded event work, over a general event framework. Explicit integer timestamp/budget and same-time order are model policy, not Sega arbitration or clocks. Keep exact chunking invariance, zero/overflow/preflight refusals and no host callbacks/I/O.
- Treat this as a source API extension with no stable ABI or LibFuturo adoption. Concrete API/result layouts and queue caps remain planner discretion.

### Legal narrow SCU interaction
- Use source-supported SCU direct DMA from a bounded WorkRAM-H window to a small VDP1 VRAM window, with the narrow aligned transfer size confirmed by primary research. The common scheduler reads actual guest-produced source memory and writes actual destination bytes; guest code reads back and stores a semantic observation.
- A typed host admission transaction stages source/destination/count/time configuration, never an expected output value. Actual guest SCU MMIO programming, full bus modes/arbitration and VDP rendering remain unsupported; refuse unsupported routes/counts atomically. A small VRAM memory window is not video output.
- Use actual source-justified MOV.W/PC-relative MOV.L only if needed to reach/observe the windows; record manual encodings and independently maintained expectations. No fabricated opcode or host-injected semantic answer.
- No interrupts or SLEEP wake/resume. Phase2 verifier's private-PC/source-pseudocode nuance is an explicit stop/change trigger before any such extension.

### Logical input
- One bounded digital-pad logical bitmask schedule at named absolute guest boundaries, sampled before same-time guest reads. Reject invalid bits, past/duplicate same-time entries and capacity overflow with state/output preservation.
- Guest reads a documented diagnostic latch and stores its observation. This is a logical diagnostic bridge, not SMPC/physical-pad wire protocol emulation or an input value merely echoed by the host.

### Evidence and automation
- Reuse existing C17/libc core, CMake/CTest and Python standard-library host tooling. No runtime packages, generic event dependency, external service, protected content or hosted CI needed.
- Retain three fresh isolated public runner processes with identical content/profile/input/budgets; compare independently justified semantics, timestamp/work accounting and any implemented raw artifacts. Unavailable A/V stays unavailable, and repeatability is not hardware accuracy.
- One actual process/record classifier distinguishes wrong expectation, missing/malformed output, timeout, guest failure (boot bypass remains explicit), crash, harness failure and required skip/incomplete. Controls must exercise the real classifier through real runner output or attributable process failures; returning hardcoded labels is not evidence.
- Bound child stdout/stderr during collection and clean up timed-out children; preserve partial evidence without private paths. Every complete record carries build/profile/source/fixture/rights/recipe/expected-origin/input/time/unsupported fields. Required skips cannot aggregate to pass.
- Meaningful public native contract tests, harness controls and sanitizer checks join the canonical command. Manual semantic/source review remains honest evidence; no human UAT is needed for observable automated paths.

### the agent's Discretion
Exact new API names/bounds, fixture layout, result schema, helper decomposition and event representation are reversible. Apply the smallest coherent source-supported path. Current source/fixture evidence is reused without duplicating whole reviews.
</decisions>

<code_context>
## Existing Code Insights
### Reusable Assets
`src/core.c` opaque fixed4KiB memory and private SH2 subset, copied load/read/finite advance, typed sticky wait/fault. `src/headless.c` public runner; original fixture and stdlib admission/record harness; strict CMake and native/sanitizer canonical command.
### Established Patterns
Validate complete ranges before mutation, big-endian guest bytes, independent literals, atomic refusal, profile-scoped honesty, no core host I/O. Independent reviews repaired host bounds/output delivery/optimized validation.
### Integration Points
Extend decoder/memory dispatch/scheduler within canonical machine, add interaction fixture/mode and classifier tests. The prior pattern map remains a fresh analog for the same files; no duplicated whole-repo map is needed.
</code_context>

<specifics>
## Specific Ideas
Research separates legal hardware transfer/ISA facts from synthetic scheduling/input/evidence policy. Source causal chain: producer store at an earlier boundary, scheduled DMA transfer, consumer readback afterward. A same-time priority table alone does not prove that chain. Product/core/CPU/security/integration/developer-operations lenses apply; A/V/media remain deferred.
</specifics>

<deferred>
## Deferred Ideas
Actual SCU guest register programming, full bus timing/arbitration/caches, interrupt vectors/wake, SMPC pad protocol and VDP rendering are unqualified. Media/refusal lifecycle is Phase4; installed qualification is Phase5; playable route next milestone. Publication/license/hardware stops remain.
</deferred>
