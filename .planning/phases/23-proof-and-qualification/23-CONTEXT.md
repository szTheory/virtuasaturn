# Phase 23: Proof and qualification - Context

**Gathered:** 2026-12-05
**Status:** Ready for planning

<domain>
## Phase Boundary

Provide a bounded headless route for running a developer-supplied profile-6 image, expose copied profile-6 CPU state, and prove the route with independent assembly and compiled-C guests plus a relocated public-header consumer. Record final-source throughput, matching output digests, check time, size limits, and the exact evidence boundary. Preserve profiles 1–5. This phase does not add production interrupts, native test authority, hardware or timing claims, protected content, publication, or a new dependency.

</domain>

<decisions>
## Implementation Decisions

### Public CPU-state query
- Include R0–R15, PC, PR, SR, GBR, VBR, MACH, MACL, and the pending branch-delay flag and target in the copied profile-6 snapshot. The owner explicitly selected inclusion of branch-delay state because the installed public header will expose the shape.
- Keep interrupt-inhibit and interrupt-wait bookkeeping private. The query is profile-6-only and copies state through the public API.
- Preserve caller output on refusal and do not advance guest time or mutate the machine. Match the established query/refusal pattern.

### Developer runner and guest proof
- Keep host file loading, path validation, and CLI parsing outside the deterministic core. Use bounded input and output, an explicit tick budget, and machine-readable results that include stop reason, typed fault, CPU state, and requested memory.
- Treat missing, malformed, oversized, or unsupported input as a clear refusal; do not silently fall back to an internal test-only path.
- Use an original assembly guest for exception-vector and saved-PC evidence and a separately authored compiled-C guest for the ordinary execution route. Wrong-vector, wrong-saved-PC, and altered-result controls must fail.
- Exercise the installed consumer after relocation using public headers only and the headless `--no-native` path.

### Qualification and authority
- Compare the final-source instruction-throughput runs to the retained baseline with identical guest outputs and digests. Report measurements without a speed claim.
- Keep existing check-time and installed/builder size limits unchanged. Report current check time and payload sizes.
- Label software checks as headless, non-canonical evidence. Hardware, Saturn timing, production interrupts, and native behavior remain unobserved unless the final frozen-source authority question grants native work; a delegated or unclear answer remains headless-only.

### the agent's Discretion
- Choose the smallest maintainable public C API shape, CLI syntax, JSON schema, memory-range representation, guest layout, and test integration consistent with existing conventions, explicit bounds, and the decisions above.
- Reuse Phase 20 throughput recipes and Phase 21/22 refusal and oracle patterns. Avoid adding runtime dependencies or raising time and size bounds.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `vs_instance_advance`, profile queries, typed fault records, direct-load image admission, and bounded memory access already provide the deterministic execution seam.
- `tests/kernel_runner.c` and the compiled-kernel scripts provide useful oracle and trace patterns, but the test runner is white-box and fixed-purpose.
- Existing installed-consumer machinery copies, relocates, and exercises public-header consumers with a dedicated headless `--no-native` route.
- `tests/fixtures/cpu-baseline/qual01-baseline.json` and Phase 20 qualification records retain the five-guest before measurements and output identities.

### Established Patterns
- Public queries validate pointers, check profile availability, stage snapshots locally, and leave caller storage unchanged on refusal.
- Profile 6 is provisional and profile 6 execution is deterministic with synthetic dispatch ticks; no Saturn cycle timing is represented.
- Headless checks use the explicit allowlist, exclude CTest fixtures, report native tests as not run, and remain non-canonical.
- Installed payload, builder source, wall-time, and sanitizer limits are fixed; do not widen them to fit this phase.

### Integration Points
- Public state API: `include/virtuasaturn/core.h` and `src/core.c`, with CPU fields sourced from `src/sh2.h`/`src/sh2.c`.
- Runner and public API contract: `tests/`, `scripts/check.py`, `CMakeLists.txt`, and user-facing developer documentation.
- Guest proof: existing SH-2 fixture/build helpers, `scripts/build_sh2_kernels.py`, and registered headless test selection.
- Relocated consumer: `tests/installed/` and `tests/installed_consumer.py`.
- Qualification: retained baseline, `docs/qualification.md`, and final non-canonical headless records.

</code_context>

<specifics>
## Specific Ideas

- The public CPU snapshot must preserve the pending branch-delay flag and target so a consumer can inspect the same branch state modeled by the CPU.
- The guest evidence should independently detect a wrong exception vector, wrong saved PC, and a changed expected result.
- Keep the final record explicit that compiled C, assembly vectors, matching digests, and installed-consumer success establish software behavior only; they do not establish hardware truth.
</specifics>

<deferred>
## Deferred Ideas

- Production interrupt sources, guest-visible interrupt wake/resume, and controller/timeline behavior belong to a separately approved milestone.
- Native qualification remains a final frozen-source decision in this phase. No native work is authorized before that point.
- Protected firmware, retail software, hardware testing, and public release remain outside this phase.

</deferred>
