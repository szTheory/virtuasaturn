---
phase: "09"
slug: "original-game-and-appkit-play"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-10"
---

# Phase 9 — Validation Strategy

Reuse C17 CTest/Python and offline GNU fixture infrastructure. Canonical native
and sanitizer commands are `./scripts/check.sh` and `./scripts/check.sh --sanitize`.
The planner supplies exact task commands and required test registration before
execution. Focused real behavior checks follow code tasks, full native each
wave and sanitizer after final code fixes; reuse passed evidence through prose
edits. No three consecutive tasks lack useful automated observation.

| Requirement | Required independent observation |
|---|---|
| EVID-02 | Final original source/tool/layout/provenance manifest and reproducible image admission; manual rights reasoning remains explicit |
| PLAY-02/03 | Public guest memory/raw pixels for initial/move/wrong/duplicate collection, hold, win and guest Start restart |
| HOST-02/03/04 | Actual AppKit application/window/responder synthetic key events, actual view bitmap, focus clearing, fault and bounded close |
| HOST-05 | Fixed logical event/time schedules preserve guest state/raw frames under varied pacing/render/scaling and advance chunks |

Wave 0 creates the original game/public contract, then the actual native host
and responder/view test; no SDK, protected input or new dependency. New generic
TST admission, if used, has literal opcode/operand oracles from `09-SH2-NOTES.md`.
Useful failure controls reject wrong semantics/pixels, absent input effect,
malformed/missing frames, launch/fault/timeout/crash/cleanup failure. Later Phase
10 extends the real copied installed route rather than replacing these checks.

Manual-only evidence: source/provenance and implementation review. Physical
keyboard delivery, monitor scanout, hardware timing and unavailable rights stay
unobserved; software automation does not require owner UAT for those limits.

## Exact task map

All commands run from repository root. Tests are created in the owning tracer
before expansion tasks depend on them; there is no separate foundation wave.
`wave_0_complete: true` records that execution created and ran these checks.
`nyquist_compliant: true` now records the observed implementation coverage. Phase 8 passed before execution.

| Task | Wave | Requirements | Automated command | Required failure observation |
|---|---|---|---|---|
| 09-01-1 | 1 | EVID-02, PLAY-02 | `cmake -G "Unix Makefiles" -S . -B build/native -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DVS_ENABLE_SANITIZERS=OFF && cmake --build build/native --target original_game_contract && build/native/original_game_contract --fixture build/native/fixtures/original-game/program.bin` | Missing readiness/source image, no real guest input effect, wrong RAM/pixel or deadline fails |
| 09-01-2 | 1 | EVID-02, PLAY-02, PLAY-03 | `python3 scripts/build_sh2_tracer.py --fixture original-game --output-dir build/native/fixtures/original-game --verify --self-test && cmake --build build/native --target original_game_contract execution_contract && build/native/original_game_contract --fixture build/native/fixtures/original-game/program.bin && ctest --test-dir build/native -R '^execution_contract$' --output-on-failure` | Wrong collection/hold/conflict/bounds/win/restart, stale identity, unequal splits or conditional TST literal fails |
| 09-01-3 | 1 | EVID-02, PLAY-02, PLAY-03 | `./scripts/check.sh && ./scripts/check.sh --sanitize` | Real wrong semantic/pixel/no-input/frame/profile/fault/launch/timeout/crash/cleanup controls cannot pass |
| 09-02-1 | 2 | HOST-02, HOST-03, HOST-04 | `cmake -G "Unix Makefiles" -S . -B build/native -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DVS_ENABLE_SANITIZERS=OFF && cmake --build build/native --target virtuasaturn-appkit appkit_host_integration && build/native/appkit_host_integration --fixture build/native/fixtures/original-game/program.bin` | Missing real window/responder/timer/guest effect/capture or close fails |
| 09-02-2 | 2 | PLAY-02, PLAY-03, HOST-02, HOST-03, HOST-04, HOST-05 | `./scripts/check.sh` | Held input after focus/reset/fault, wrong capture, altered event ticks or changed raw guest results fails |
| 09-02-3 | 2 | HOST-02, HOST-03, HOST-04, HOST-05 | `./scripts/check.sh && ./scripts/check.sh --sanitize` | Wrong native oracle, absent event/frame/capture, launch/fault/timeout/crash/reap failures remain explicit |

## Registration and evidence contract

Plan 09-01 Task 1 creates the public runner executable and fixture target;
Task 3 adds aggregate CTest `original_game_contract` and the matching
`scripts/check.py` REQUIRED entry together. Plan 09-02 Task 1 creates the real
AppKit app/integration targets; Task 2 registers aggregate CTest
`appkit_host_integration` and the same macOS-conditioned REQUIRED name together;
Task 3 wraps that same aggregate in the existing bounded process framework.
Both aggregates have 15-second CTest timeouts. The existing 58-second canonical
deadline is preserved; current approximately 13/21-second native/sanitizer
baselines are historical observations to compare with actual new measurements.
Do not add a duplicate builder, process harness or redundant installed route.
The final Phase 10 harness extends these copied public consumer sources.

The original game manifest is the sole final content/provenance record. Public
game and native tests independently author literal semantic and pixel oracles;
digests identify artifacts only. The semantic record includes ready/layout,
player, cell-mask/count, phase, previous controls and completed sample count.
Native capture is the actual production NSView, separate from public raw frame
and guest RAM checks. Host-policy variants retain identical logical events and
requested guest time. Every task has `automated` and `fails_when` criteria.

## Review and remaining boundaries

Independent implementation/security/goal review and native UI audit remain
required before phase acceptance. Source/provenance/manual comparison is review
evidence, never automated ownership or redistribution proof. Source hardware
facts, synthetic policy, measured software observations and unknowns remain
separate. No owner UAT is required for the software route automation can observe;
physical keyboard, monitor scanout and Saturn timing remain unobserved. Public
license/publication stops remain unchanged. Sign-off awaits actual execution
evidence and independent review dispositions.

## Execution coverage audit — 2026-11-10

All six task rows are COVERED by the named public/native CTest aggregates and current passing native/sanitizer records. The current reports identify the frozen source and record 16.675/31.505-second canonical runs; both required aggregates ran, including real negative controls. `tests/original_game_contract.c` independently checks guest semantic/raw-frame behavior; `tests/appkit_host_integration.m` separately checks actual responder/production-view behavior and equal-time host-policy invariance. `scripts/build_sh2_tracer.py` verifies final source/layout/repeat-build admission, and the manifest plus manual source review retain the rights distinction. No missing behavioral automation was found. Physical keyboard, scanout, hardware timing and redistribution remain outside qualification, not unperformed owner UAT. Final goal and UI review are separate gates.

Final reviewed-source native/sanitizer canonical runs passed in 18.951/39.727 seconds after the scoped fixes. Every prior-phase registered check also ran successfully; these fresh runs satisfy the phase regression gate without duplicating unchanged work. Review dispositions and bounded harness changes are in `09-REVIEW-FIX.md`; no behavioral assertion or deadline was removed.
