# Phase 14 installed and host adversarial pass

## Recommendation

Extend the copied, relocated consumer setup once. Against installed
`VirtuaSaturn::virtuasaturn`, run the Phase 12 VDP1 diagnostic and Phase 13
`original-four-cell-graphics` guest with independent semantic/RGB555 oracles.
Reuse one install, relocation, external Release build, package failure probes,
and collector; validators read its evidence rather than repeat guest runs. Add
no core rebuild, dependency, cache, or parallel matrix.

The installed consumer covers earlier direct/shared, SMPC, VDP2-frame and legacy
game paths, not these guests. `vdp1_diagnostic_contract.c` and
`original_graphics_game_contract.c` contain independent literals; reuse them or
port directly. Never derive expectations from guest reports, manifests or core
frames. Keep full-frame/capture checks for the game and border/overlap/composed
pixels for the diagnostic.

## Integration traps

- Admit only generated diagnostic/game images and needed manifests. Bind their
  source identities; never copy `.s` files or tools into the public consumer.
- Copy limits are 65,536 bytes/file and 196,608 total; Phase 10 closure measured
  164,046 bytes. Full test/runners, manifests/vectors and images may exceed it.
  Measure first; prefer a compact consumer and justify any cap change.
- Keep the graphics profile and `original-four-cell-graphics` name explicit.
  Extend `COPY_MANIFEST`, source/report identities, copy controls, `--validate`
  component map, capture checks, compile-source/target sets and exact artifact
  sets together. Do not overload legacy `original_game`; version changed schema
  semantics and reject stale/missing records.
- `scripts/check.py` requires an exact CTest set but omits `vdp1_diagnostic_baseline`,
  `vdp1_diagnostic_drawing`, `vdp1_diagnostic_contract`, `original_graphics_game`
  and `original_graphics_game_contract`. Reconcile names once, add validators,
  keep one fixture setup, and inspect `ctest -N` before headless selections.
- Preserve relocated-package-only include/link paths, no source/build fallback,
  Release/NDEBUG consumer and sanitizer propagation. New targets need compile,
  link and artifact probes too.

## Controls and native safety

Use the installed collector for wrong diagnostic semantics/pixels and retain its
package/config/header, copy mutation, timeout/reap, crash, malformed output,
launch and cleanup-refusal controls. Keep diagnostic malformed/limit/fault and
game withheld-input/frame/profile controls at their current boundary. Each
negative must fail at its intended predicate, then recover with correct input.

Native acceptance stays stopped until background safety is demonstrated; AppKit
OFF cannot prevent fixture setup from launching copied AppKit targets. Smoke the
relocated production app on the new game through its real window/view/render
path; observe expected pixels/capture and prove the prior frontmost app/window
stayed frontmost. Do not activate or rely on event identity/fixed sleeps. If input
is tested, observe responder receipt and guest-boundary state. Bound/reap children.
If no-focus observation is unreliable, keep native acceptance open and do not run
the native/sanitizer canonical pair.

## Evidence and limits

Bind image/manifest, consumer/installed-target identities, mode, run/CTest
invocation, independent semantic/raw-frame results and controls. Measure configure,
core build, one install/relocation, external configure/build, each guest run,
native smoke, validation, CTest and total time; count installs/builds/guest runs
to expose duplicate work. Reuse current passes after documentation-only edits.

Keep bounds: canonical 58s; installed harness 40s/setup CTest 45s; installed
commands 10s by default (15s only for existing wrapper stage); VDP1/game CTests
30s. VDP1 probes stay 5s; game guest/negative children 10s, timeout/missing
controls 0.25s and crash 1s. AppKit stays 14s total, 11s positive, 4s native
failure control and 2s default control/production launch. Timeout never authorizes
activation/retry; repair allowances stay closed and no renewal is implied.

Append only Phase 14 delta/dispositions to `docs/qualification.md`. Run the
native/sanitizer pair only after background safety passes; retain one pair and
stage/duplicate-work measurements. Local close is authorized; publication,
license, hosted CI, release, hardware, and protected-asset stops remain active.
