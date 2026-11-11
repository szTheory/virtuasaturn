---
phase: 09-original-game-and-appkit-play
plan: "02"
subsystem: native-host
tags: [appkit, objective-c, public-api, native-automation, determinism]
requires:
  - phase: 09-01
    provides: Original guest image, final manifest and independent game checkpoints
provides:
  - Native AppKit public consumer with bounded timer, input, copied frames and close
  - Real responder, guest, raw-frame and production-view evidence with failure controls
affects: [10-installed-playable-qualification]
tech-stack:
  added: [system AppKit and Foundation on Apple host targets]
  patterns: [main-thread serialized public consumer, fixed guest-time native event schedule]
key-files:
  created: [src/host/macos/appkit_host.h, src/host/macos/appkit_host.m, src/host/macos/main.m, tests/appkit_host_integration.m, tests/appkit_host_runner.py]
  modified: [CMakeLists.txt, scripts/check.py, docs/qualification.md]
key-decisions:
  - Keep native timing, key mapping, frame conversion and presentation outside the canonical machine.
  - Group compatible real native negative controls in one child to remove repeated AppKit startup while retaining every failure mechanism.
requirements-completed: [PLAY-02, PLAY-03, HOST-02, HOST-03, HOST-04, HOST-05]
coverage:
  - id: D1
    description: Actual native responder reaches guest win and Start replay and captures the production view
    requirement: HOST-04
    verification:
      - kind: automated_ui
        ref: tests/appkit_host_integration.m; build/native/appkit-evidence.json
        status: pass
    human_judgment: false
  - id: D2
    description: Equal-time semantics and full raw frames remain identical across host policies
    requirement: HOST-05
    verification:
      - kind: integration
        ref: tests/appkit_host_integration.m; build/sanitize/appkit-evidence.json
        status: pass
    human_judgment: false
  - id: D3
    description: Native focus, reload, fault, resize and process lifetime fail closed
    requirement: HOST-03
    verification:
      - kind: e2e
        ref: tests/appkit_host_runner.py; ./scripts/check.sh; ./scripts/check.sh --sanitize
        status: pass
    human_judgment: false
actuals:
  tokens: 13763
  tasks: 3
  commits: 7
plan_head_before: 714e9d2322c3bd0a875510eb79ddcb75a4c7d9cd
plan_head_after: 9f99e87c90569a75afe19951c32985a70fdceebf
duration: 32min
completed: 2026-11-10
status: complete
---

# Phase 9 Plan 2: Native AppKit Play Summary

**A real AppKit responder drives guest-owned play, win and Start replay while the production view presents independently checked copied pixels.**

## Accomplishments

- Apple-only Objective-C host targets share the production window/responder/view implementation and consume only the public core API. Explicit image arguments are bounded regular-file reads; portable C-only builds remain available with AppKit disabled.
- The fixed 49-step native schedule checks movement, held/repeated/released/opposing input, wrong/duplicate collection, both wins and Start replay. Two timer/render/chunk/window policies agree on all eight semantic words and full raw frame bytes/identity at 50 equal-time checkpoints. Actual production-view captures independently check player, token, progress and terminal pixels.
- Actual key-window transitions clear Left/A/Start. Reload clears held and queued input; faults disable dispatch and expose relaunch guidance; reload after a fault restores a timer. Resize checks retain exterior copy and raster separation/aspect at minimum/default/maximum sizes. Close invalidates the timer and destroys the instance idempotently.
- The wrapper retains six native failure observations in one real child plus real guest-fault, launch, malformed-output, timeout/descendant-reap, crash and cleanup-refusal controls. The production executable separately launches with the explicit image and closes normally.

## Task Commits

| Task | Name | Commit | Files |
|---|---|---|---|
| 1 | Production key event, guest response and native view tracer | `7efa861` (RED), `34bfb45` (GREEN) | host header/implementation/main, native integration, CMake |
| 2 | Full native play, lifecycle and deterministic policies | `621f331` (RED), `2b47eac` (GREEN) | native integration/host, CMake, canonical check |
| 3 | Bounded native evidence and real failure controls | `562d732` (RED), `9f99e87` (GREEN) | native wrapper/integration, CMake, canonical check, qualification |

The measured seven-commit ledger interval also contains the separately owned
`d04d12a` provenance correction; it is not an additional native task. Actual token
cost uses changed-plan-file diff characters divided by four. Duration is the
retained execution window, including the recovered executor session.

## Validation Evidence

Final exact-source `./scripts/check.sh` and `./scripts/check.sh --sanitize`
passed in **16.675/31.505 seconds**. Native aggregates took **6.228/9.893 seconds**
under the unchanged 15-second aggregate and 58-second canonical limits. No
required graphical observation was skipped. The final source changes preceded
these runs; subsequent edits were qualification/summary bookkeeping only.

Records: `build/native/check-evidence.json`, `build/sanitize/check-evidence.json`,
`build/native/appkit-evidence.json` and `build/sanitize/appkit-evidence.json`.
Eight current-run hashed PNGs per mode in
`appkit-captures/` retain play, win, large-window and fault states. Observed
backing scale was 2×. Software capture permits four 8-bit channel levels of
AppKit color conversion tolerance; raw guest pixels compare exactly.

The [qualification delta](../../../../docs/qualification.md) records observed
software scope. Independent implementation/security/coverage/goal reviews and
UI audit are orchestrator-owned follow-up evidence, not implied by this test
result. No physical keyboard, monitor scanout, Saturn timing, firmware/CD boot,
installed playable route, public license or publication claim is made.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Uneven request budget could underflow.**
The second native policy exposed double evaluation of `chunks[index++%4]` in
AppKit's `MIN` macro. Evaluating the iterator once before the macro restores a
finite final request and equal-time results. Fixed in `2b47eac`; canonical
native/sanitizer observations verify the bounded policy. Recorded fixed in the
cross-phase windows ledger.

**2. [Rule 3 - Blocking issue] Native control startup exhausted the wrapper budget.**
A sanitizer run observed all negative controls but reached the internal
14-second collector bound before production launch. Grouping compatible native
failures into one real child removed repeated AppKit startup. The final record
retains each rejected observation, separate process mechanisms and normal
production close; deadlines and assertions were preserved. Fixed in `9f99e87`.

## Issues Encountered

Graphical access was unavailable in the shell sandbox; the authorized local
graphical run used the available session and failed closed when absent. A
targeted sample of the current native test identified the uneven-budget bug;
only that test process was terminated and reaped. No unrelated test processes
were cleaned up. AppKit sRGB conversion produced a three-level zero-channel
variation; a four-level capture tolerance preserves independent color checks
and the wrong-pixel negative control. Raw pixels remain exact.

## Next Phase Readiness

The host sources and runner are ready for the orchestrator's independent phase
reviews, then Phase 10's relocated public-package playable qualification.
No owner action or UAT is needed for the observed software route. Existing
rights, hardware, paid-service, publication, license and release stops remain.

## Self-Check: PASSED

All five created source/test files exist; all six task commits are ancestors of
the recorded plan head. No task-created deletions, blocking stubs, skipped tests
or unrun required automated checks remain. Native and sanitizer evidence status
is pass. The untracked independently owned review artifact was preserved.
