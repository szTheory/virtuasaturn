# Route research takeaways (v1.4 scoping, 2026-12-01)

Distilled from the reports in [../research/v1.4-scope/](../research/v1.4-scope/). Several manual pages are machine translations or converted text. Re-read primary documents at phase research. Archived Sega manuals are cited, never reproduced.

## CPU
- [O] The core admitted 23 of 142 SH-2 integer forms before v1.4.
- [O] Pinned `objdump -m sh2` over all 65,536 words matches the 142-form set with no FPU, DSP or SH-3 leakage. It checks decoding only, not semantics, slot rules or exceptions.
- [U] Without hardware: not-taken delayed-branch slot rules, address-error side effects, MAC with the same register twice, stacked PC after SLEEP.

## Interrupts (for the next scope)
- [S] SCU vectors and levels, mask reset value and the Timer 0 line table have literal sources; Sega precautions prohibit writing the status register.
- [U] Central gap: no source read says the status bit clears when the CPU accepts the interrupt. Modelling that is policy.
- [I] A free-running raster in the existing tick unit suffices; cycle timing is not needed first. It does not fit the 512-tick audio cadence.

## Graphics
- [S] Closed since v1.3: equal priority puts sprite above NBG0; flips mirror in place from vertex A.
- [S, disputed project claim] The manual table appears to need four bitmap reads per cycle for 32,768 colours; the admitted profile 3-5 tuple encodes two. No scan seen. v1.4 Phase 19 rechecks it.

## Tooling and verification
- [O] A C-only `sh-elf` GCC 16.2.0 builds locally in about two minutes with installed GMP/MPFR/MPC; see [COMPILER-TRIAL.md](../research/v1.4-scope/COMPILER-TRIAL.md).
- [O] On macOS `scripts/check.sh` forces AppKit ON, and GSD runs the configured test command automatically during execution.
- [O] Sanitizers were built in recover mode, so a report did not fail a run (fixed in v1.4 Phase 19 scope).
- [I] Outside oracles with clean rights beat borrowed test files: compile your own C with a third-party compiler.

## Process
- [O] A cross-route adversarial reviewer changed the recommendation's conditions, the outside oracle and the phase balance. Use one at every scoping.

Provenance: CPU-FIDELITY, INTERRUPTS-TIMING, GRAPHICS, DEBT-VERIFICATION, PRODUCT-ROUTES, ADVERSARIAL, COMPILER-TRIAL (2026-12-01). MEDIUM confidence; no emulator build or test ran during scoping.
