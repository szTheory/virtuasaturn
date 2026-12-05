---
status: clean
files_reviewed:
  - AGENTS.md
  - .planning/AUTONOMY.md
  - .planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json
  - .planning/phases/21-non-control-instructions/21-07-PLAN.md
  - CMakeLists.txt
  - include/virtuasaturn/core.h
  - scripts/build_sh2_kernels.py
  - scripts/check.py
  - tests/kernel_runner.c
  - tests/kernels/README.md
  - tests/kernels/expected-vectors.json
  - tests/kernels/kernel.h
  - tests/kernels/noncontrol_results.c
  - tests/kernels/provenance.json
tests_run: none
findings:
  critical: 0
  warning: 0
  info: 0
  total: 0
---

# Phase 21 Plan 07: Pre-execution Launch Review

**Status:** clean. The current case uses the existing bounded, headless runner path and only launches after the historical and current build/vector checks pass.

`KERNELS` remains the seven historical names; `ALL_KERNELS` adds the current case without changing the historical record set. Verification still checks every historical source/image digest while the Phase 20 record has `outcome_pinned: false`; regeneration refuses a changed historical vector, provenance entry, support digest, or enabled outcome pin (`scripts/build_sh2_kernels.py:66-70, 839-852, 1004-1085, 1125-1200`). The seven historical vector and provenance entries are unchanged in the diff. The current disassembly inventory now matches the function-only parser through the RTS delay slot (`scripts/build_sh2_kernels.py:438-474`; `tests/kernels/provenance.json:207-233`).

Before file/build work, the runner argument must resolve to `build/headless/kernel_runner` or `build/headless-sanitize/kernel_runner`, be a regular executable without symlinked components, and have both native cache switches OFF (`scripts/build_sh2_kernels.py:114-117, 855-932, 1665-1680`). The current comparison reuses `start_runner` with argv arguments and `shell=False`; output is capped at 1 MiB overall and one 64 KiB JSON line, with a 30-second child deadline. The image is capped at 4 KiB by the build verifier, and the runner caps guest ticks at 200,000 (`scripts/build_sh2_kernels.py:92-107, 259-318, 492-497, 928-932`; `tests/kernel_runner.c:29-35, 61-89, 118-194`). The result validator requires profile 6, successful load and exit, wait-for-interrupt, absent fault details, and exactly 17 well-formed words equal to the host vector (`scripts/build_sh2_kernels.py:952-976, 1053-1085`).

The `sh2_kernel_oracle` registration and its 10-second timeout are unchanged; it remains in the existing `REQUIRED` and `HEADLESS` sets. The check change only includes the new C source in headless identities (`CMakeLists.txt:716-723`; `scripts/check.py:35-59, 457-468`). The current source is original C, and the committed provenance contains digests and mnemonic names, not a linked image or protected content (`tests/kernels/noncontrol_results.c:1-91`; `tests/kernels/README.md:76-95`).

No tests, compiler commands, or guest execution were run for this review.
