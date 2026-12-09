# Phase 23 Research Synthesis

**Gathered:** 2026-12-05
**Basis:** Reused decision-focused runner/consumer, public snapshot, and qualification research completed for this phase; no new native work or project tests were run for this synthesis.

## Findings

### Public API

- **Existing code pattern:** `vs_instance_get_state` and profile-specific copied queries are adjacent to the profile API in `include/virtuasaturn/core.h` and `src/core.c`.
- **Recommendation:** Add a small public `vs_cpu_state` value type and `vs_instance_get_cpu_state(const vs_instance *, vs_cpu_state *)`; copy fields explicitly rather than expose `vs_cpu`. Validate null pointers first, then profile availability. Stage locally and publish only on success.
- **Owner decision:** Include general registers, control registers, and the pending delay flag/target. Keep private interrupt bookkeeping out of the public shape.
- **Expected contract:** `VS_INVALID_ARGUMENT` for null arguments; `VS_UNSUPPORTED` for profiles other than 6; no ticks or machine mutation; caller output unchanged on refusal. Add sentinel and machine-snapshot tests.

### Runner and installed consumer

- **Observation:** `tests/kernel_runner.c` is test-only, fixed-address/fixed-budget, and textually includes core sources; it is not a suitable public developer route.
- **Recommendation:** Add a small public-API runner whose filesystem and CLI boundary validates regular files, nonempty/even images, profile-6 admission, image/address caps, and bounded requested-memory ranges before execution. Keep path access out of the deterministic core. Emit a single stable JSON result with stop/fault/CPU and requested-memory data.
- **Observation:** The installed-consumer harness already relocates a copied install and has a headless `--no-native` route. Add a small C consumer compiled against installed public headers and exercise the new profile-6 state query there.
- **Limits:** Keep the installed copies at or below 65,536 bytes per file and 262,144 bytes aggregate; do not raise deadlines or builder caps. Last measured installed payload was 215,665 bytes and the existing tracer builder was 51,459 bytes; remeasure after edits.

### Independent guest proof

- **Observation:** Phase 22 exception evidence is primarily white-box; it does not supply a standalone original assembly guest that drives guest exception delivery to independently authored results.
- **Recommendation:** Add a small assembly exception guest with a public runner path and independently pinned expected values; retain a separate compiled-C guest. Mutate vector, saved-PC, and result expectations to prove the corresponding checks reject errors.
- **Evidence boundary:** The SH-2 manuals are CPU sources; these guest checks establish emulator behavior against the chosen model and software expectations, not Saturn hardware behavior.

### Qualification

- **Observation:** `tests/fixtures/cpu-baseline/qual01-baseline.json` retains five-run medians: `sh2-tracer` 2,000 ns/94 ticks (clock-resolution noise), `vdp2-frame` 653,829,000 ns, `original-game` 610,594,000 ns, `original-four-cell-graphics` 1,818,467,000 ns, and `audio-four-cell-game` 2,189,559,000 ns. The later Phase20 recheck matched the five guests' outputs/digests but has no after-run median and predates Phase 21/22 source.
- **Requirement:** Measure the same guests on the final frozen source, retain output identity and digest comparisons, and describe values as measurements without a speed claim.
- **Latest headless evidence:** 41/41 in 7.722 seconds, non-canonical. Re-record final source. A prior sanitizer aggregate stopped on the known `original_graphics_game_contract` child timeout; do not retry the aggregate. Phase 22 CPU-specific sanitizer evidence passed.
- **Authority boundary:** No native authority is granted. Ask only after implementation, review, and headless checks on frozen sources, using the full terms in `.planning/research/v1.4-scope/DEBT-VERIFICATION.md` §6. Unclear/delegated means headless-only.

## Adversarial pass

- A runner that bypasses the public API or relies on white-box core inclusion would fail the developer-facing and installed-consumer requirements; keep one public execution path and make input limits explicit.
- A matching output digest can coexist with an incorrect state query or exception vector. Check those separately and use independent negative controls.
- Repeating the small tracer throughput run is dominated by timer resolution. Preserve it as a reported observation, make no comparative performance claim from it, and include the larger-budget guests for measurable runs.
- A relocated consumer can still accidentally use build-tree headers or native fixtures. Verify the copied include/install path and inspect the headless selection before execution.
- The native qualification stop must not be mistaken for a blocker to headless qualification or milestone closure; report the unobserved boundary accurately.

## Sources and retained records

- `.planning/REQUIREMENTS.md` — RUN-01/02, PRF-01/02, QUAL-01/02.
- `.planning/ROADMAP.md` — Phase 23 goal, five acceptance criteria, dependency and no-native note.
- `.planning/AUTONOMY.md` and `AGENTS.md` — authority, headless selection, bounds, and privacy constraints.
- `.planning/phases/20-cpu-seam-and-oracles/20-CONTEXT.md`, `20-QUAL01-RECHECK.json`, and `tests/fixtures/cpu-baseline/qual01-baseline.json` — public CPU seam and retained before data.
- `.planning/phases/21-non-control-instructions/21-CONTEXT.md` and `.planning/phases/22-branches-and-exceptions/22-CONTEXT.md` — refusal atomicity, semantic oracle, and branch/exception state patterns.
- `include/virtuasaturn/core.h`, `src/core.c`, `tests/kernel_runner.c`, `tests/installed_consumer.py`, `tests/installed/`, `scripts/check.py`, and `scripts/build_sh2_kernels.py` — integration points.

