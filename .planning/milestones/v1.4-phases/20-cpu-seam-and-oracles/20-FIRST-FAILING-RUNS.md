# Phase 20 first failing runs (narrative)

The authoritative record of every kernel outcome is
[20-FIRST-FAILING-RUNS.json](20-FIRST-FAILING-RUNS.json). This file holds no copy of its per-kernel values.

- Commit: the record names reviewed commit 5987498e663afa1cd190bb6c45a2e5d7d72d7e40 (D-13).
- Made once, with the command approved in 20-LAUNCH-CHECK.md, after the review verdict and before any new instruction form exists.
- Equality statement: the profile 6 white-box classification digest equals the recorded profile 4 digest (both stored in the JSON under `classification`). Profile 6 therefore executes no form that profile 4 does not, so no kernel can run past its first unexecuted form.
- No kernel passed. Each of the seven stopped at its first form the core does not execute, with a typed fault.

## Limits

- Headless proxy only: a host-built `kernel_runner` in `build/headless`. No native claim, no hardware evidence.
- The failures are observations of the current core, not a statement about SH-2 behavior.
- Kernels fail at the first form the core does not execute; the stop reason and fault tuple are not an oracle of correct behavior.

## Phase 21 trigger

The first plan of Phase 21 that makes any form executable on profile 6 sets `outcome_pinned` to false in the JSON in the same commit, editing only that key. Digests stay compared.
