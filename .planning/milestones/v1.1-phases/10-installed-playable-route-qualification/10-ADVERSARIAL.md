# Phase 10 Adversarial Check

**Scope:** copied installed consumers and production AppKit route. Reviewed the route research, Phase 9 native plan, current installed harness, process collector, and canonical check deadline. No implementation or tests were changed.

## Material findings

1. **Copied input admission is not bounded against special files or symlinks.** `tests/installed_consumer.py` opens the fixture before validating its file type; a FIFO can block. Its current `shutil.copyfile` calls follow symlinks, and the planned expanded source/resource manifest has no admission check or aggregate cap. For every explicit manifest entry, reject symlinks and non-regular files with `lstat` before opening, enforce per-file and total byte caps, then copy into the isolated root. Keep the image limit consistent with the public loader contract. This is a bounded plan addition that closes a hang and checkout escape.

2. **Final AppKit manifest and failure-control reuse are not yet source-verified.** Phase 9 AppKit/game implementation is absent from the inspected tree; only its plan exists. Lock Phase 10's copied-source list and reuse matrix against the frozen Phase 9 implementation. Require copied host/test sources to compile from the consumer root and confirm compile, link, package, and runtime inputs contain no checkout/build/old-prefix fallback. Until those targets actually build and run from the relocated package, do not claim installed native qualification.

## Controls and evidence disposition

- Retain the current relocated-package checks for missing/restored config, archive, and header; installed include/library resolution; external Release build/run; semantic/input/raw-frame assertions; and the shared 58-second canonical deadline. Do not duplicate their failure controls.
- Reuse `interaction_record.collect` for bounded output, timeout, process-group termination, and reap controls where Phase 9 does not already cover the same mechanism. The installed route must fail on missing GUI/window/capture; raw-frame assertions cannot stand in for capture of the actual production view. Preserve separate guest semantic, raw-frame, and native capture observations.
- Phase 9 specifies real NSApplication dispatch, first responder, timer, and production-view capture. Treat GUI unavailability or a skipped required test as failure, with no headless substitute.
- After implementation is frozen, generate shared final reports once and have verifiers inspect identical report/source identities. Refresh only downstream fingerprints after a source change; never regenerate common reports between verifiers or invent a CLI owner fingerprint.
- Rights-bearing inputs, hardware/physical-input evidence, and publication/release stops remain unchanged. Local software checks need no owner UAT when automation observes the behavior.

**Disposition:** proceed with the route, adding the bounded regular-file/symlink admission rule and a Phase 9 manifest/control reconciliation before Phase 10 acceptance. The second item is a bounded follow-up, not an owner-permission gate.
