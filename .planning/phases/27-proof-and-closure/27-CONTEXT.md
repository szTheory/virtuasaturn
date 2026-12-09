# Phase 27: Proof and closure - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

The interrupt milestone is proven headlessly through an original assembly guest and an additive compiled-C guest, qualified through the installed consumer and the full mutant/partition/throughput ladder, and published through the interrupt profile contract that resolves profile 6's provisional feature condition while keeping its one-way name. Profiles 1-5 unchanged; no native/AppKit authority.

</domain>

<decisions>
## Implementation Decisions

### Original assembly guest
- New fixture `tests/fixtures/profile6-interrupt/` with an original GNU-assembled `program.s` and `expected.json`; the guest sleeps, wakes per frame, counts HBlanks, marks one line with Timer 0 and completes with literal counters. — **Reversibility:** reversible — new test fixture.
- The guest runs through a C contract that calls `vs_instance_advance` in chunks of at most 4096 ticks; the public runner is used only for fragments below its 200,000-tick cap. — **Reversibility:** reversible — test vehicle.
- Build with the kernels builder or a new bounded script, not the tracer builder (its effective cap is 55,000 B). — **Reversibility:** reversible — build script choice.
- The fixture is original and rights-cleared; no protected assets, no third-party program. — **Reversibility:** reversible — provenance.

### Compiled-C guest
- Additive compiled-C guest using the existing pinned sh-elf GCC; it sleeps/wakes and produces a distinct literal result, cross-checked against the assembly guest's counters. — **Reversibility:** reversible — additive oracle.
- The compiler stays test-only, uncommitted and in ignored build trees; no new dependency. — **Reversibility:** reversible — existing toolchain.
- If the compiled-C path is unreliable, keep it additive and the assembly guest remains the required deliverable. — **Reversibility:** reversible — fallback.

### Installed consumer and identities
- Extend the installed profile-6 consumer to exercise the interrupt path through the installed public header; re-record the bound header/archive identities because the public header and archive change. — **Reversibility:** reversible — installed observation.
- Use the headless `--no-native` route; the native installed consumer remains not run. — **Reversibility:** reversible — authority boundary.
- Profiles 1-5 digests and profile-6 exception words stay byte-identical. — **Reversibility:** reversible — preservation invariant.

### Mutants
- Implement the twelve required mutants: wrong vector, inverted mask, accept-in-slot, missing inhibit, T0C off-by-one, no wake, no IST clear, wrong HBlank count, clear-all-IST-bits, masked event dropped, same-tick order reversed, clear-only-on-mask-change. — **Reversibility:** reversible — test harness.
- Use a bounded mutation runner that patches the source, compiles and runs the owning test, and expects failure; in-contract sensitivity assertions may cover the mutants that are cheaper to express that way. — **Reversibility:** reversible — test harness.
- The headless count may rise to accommodate the new tests; update `scripts/check.py`, `tests/qualification_evidence_contract.py` and the prose counts deliberately. No time, size or tick-cap bound is raised. — **Reversibility:** reversible — deliberate count update.

### Throughput and API closure
- Measure five-guest throughput before and after on the final source with identical output digests; no speed claim. — **Reversibility:** reversible — measurement.
- The interrupt profile reports `interrupts_available=1`, `hardware_timing_qualified=0`, a named raster/source policy and the not-modelled mask; the work query publishes raised/accepted counts per source, sleep ticks and last line; no new stop reason or status. — **Reversibility:** reversible — existing API.
- The one-way name `direct-load-sh2-provisional` is unchanged; the provisional feature condition (interrupts unavailable) is resolved. — **Reversibility:** one-way — the name is an owner decision; the feature condition is the milestone exit.
- Bind W4 (oracle-coverage) with the evidence closure; WR-01 remains deferred with its trigger. — **Reversibility:** reversible — evidence binding.

### Verification
- New assembly and compiled-C guest tests, the mutant ladder, the installed observation and the throughput comparison; keep the partition case. — **Reversibility:** reversible — test suite.
- All evidence headless and non-canonical; the security audit closes on the frozen source. — **Reversibility:** reversible — authority boundary.

### Decided autonomously
- [Guest] Q: "New fixture or reuse?" → Selected: "New `tests/fixtures/profile6-interrupt/` with original `program.s` and `expected.json`." — new test fixture.
- [Guest] Q: "Which runner?" → Selected: "A C contract in <=4096-tick chunks; the public runner only for fragments." — test vehicle.
- [Guest] Q: "Which builder?" → Selected: "The kernels builder or a new bounded script; not the 55,000 B tracer builder." — build script choice.
- [Compiled-C] Q: "Required or additive?" → Selected: "Additive; the assembly guest is required." — oracle fallback.
- [Installed] Q: "Native or headless?" → Selected: "Headless `--no-native`; re-record the bound identities." — authority boundary.
- [Mutants] Q: "How are the twelve implemented?" → Selected: "A bounded mutation runner plus in-contract sensitivity assertions where cheaper." — test harness.
- [Count] Q: "Keep 44?" → Selected: "May rise; update the gate literals deliberately; no bound raised." — deliberate count update.
- [Throughput] Q: "Before/after source?" → Selected: "Phase 23 baseline vs the final source; identical output digests; no speed claim." — measurement.
- [API] Q: "Does the name change?" → Selected: "No; resolve the feature condition only." — one-way owner decision.

### Claude's Discretion
None — every question was technical or already owner-approved.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `scripts/build_sh2_kernels.py` and the pinned sh-elf GCC; `tests/kernel_runner.c`; `tests/fixtures/sh2-noncontrol/`.
- `tests/scu_raster_contract.c` for the partition and acceptance cases.
- `tests/installed/consumer.c` and `tests/installed_consumer.py --no-native`.
- `scripts/capture_cpu_baseline.py` and `23-QUAL01-FINAL.json`.
- `tests/illegal_slot_mutation_contract.py` as the mutation-runner precedent.

### Established Patterns
- Original fixtures with pinned provenance; literal expected values; headless C contracts; no bound raise; profile-6 gating.

### Integration Points
- `vs_instance_advance`; `vs_instance_interrupt_work_get`; `vs_profile_get`/`vs_graphics_profile_get`; the installed public header; the headless gate.

</code_context>

<specifics>
## Specific Ideas

- The assembly guest should enable VBlank-OUT (or sleep early enough) so the frame-scoped wake predicate can see a future source; a guest that masks VBlank-OUT and sleeps late is terminal by policy.
- The twelve mutants are the required sensitivity ladder; a simultaneous-source test shows HBlank accepted while Timer 0 remains pending.
- The installed observation re-records the bound header/archive identities; the profile-6 public observation stays semantically unchanged.

</specifics>

<deferred>
## Deferred Ideas

- Native/AppKit authority, hardware timing, retail/firmware boot and audio remain unobserved.
- WR-01 remains deferred with its trigger (native authority not granted).

</deferred>
