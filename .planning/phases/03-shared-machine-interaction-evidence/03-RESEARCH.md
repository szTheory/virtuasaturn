# Phase 3 Research Synthesis

Read `03-SCU-RESEARCH.md` for legal Sega transfer and corrected Renesas PC-relative facts and `03-EVIDENCE-RESEARCH.md` for input/evidence alternatives and controls.

## Applied recommendation
Use a separate shared-diagnostic profile sharing the same core/decoder, two CPU contexts, bounded WorkRAM-H and VDP1-VRAM windows, a typed scheduled aligned SCU direct transfer and a diagnostic logical-pad latch. Producer guest stores -> timestamped source-memory transfer -> guest consumer word loads is the independent semantic chain. Real bus timing, SCU MMIO, interrupts/resume, SMPC protocol and A/V generation stay unqualified.

Fixed per-timestamp input/SCU/master/slave ordering with constant bounded work per synthetic machine tick is preferred to a general event framework; input/event queue sizes and supported transfer shape are explicit caps. This is selected model policy, not hardware source fact. Preserve the existing single-master profile and its exact tick semantics. Validate full requests atomically, including timestamp overflow/past/duplicate/capacity and unsupported route/count.

## Validation Architecture
Retain C public-boundary tests for both CPUs and independently stored memory, legal actual-byte SCU transfer and rejected routes/alignment/ranges, same-time input-before-read and producer-before-DMA/consumer-after-DMA, partitioned budgets, refusal preservation, reset and instance isolation. Preserve all Phase1/2 checks. New ISA tests must independently pin MOV.W sign extension and PC-relative MOV.L `A+4` alignment semantics.

Use the public headless interaction path plus Python stdlib bounded child capture/classifier. Three fresh runs must match semantics/time/input/raw-output availability. Wrong expected result, missing/malformed stdout, timeout, actual invalid guest, process crash and harness-launch/validator failures must exercise the actual classifier. Required missing/skipped evidence aggregates incomplete/nonzero. Records carry build/profile/source/recipe/content/rights/input/budget/expectation origin and explicit unsupported dimensions. Negative controls must not merely return hardcoded labels. Keep canonical native/sanitizer CTest command and configured GSD regression command.

## Diminishing returns
Primary evidence establishes the needed legal route and actual ISA facts; no further hardware research changes this small synthetic-profile recommendation. Exact API/bounds/layout are reversible planner decisions. Reuse fresh Phase2 analogs/review evidence by identity and assess only changed code.
