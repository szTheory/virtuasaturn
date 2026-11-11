---
phase: 14-installed-and-background-host-qualification
plan: "01"
subsystem: host
tags: [appkit, background, graphics, compile-preflight]
requires:
  - phase: 13-vdp2-composition-and-original-graphics-play
    provides: Canonical completed graphics frames and original graphics guest
provides:
  - Compiled windowless production view/timer with explicit profile selection
  - Compiled compact background smoke and safe automated launch defaults
affects: [14-02, 14-03]
tech-stack:
  added: []
  patterns: [Shared production view and timer, Prohibited automation before launch]
key-files:
  created: [tests/appkit_background_smoke.m]
  modified: [CMakeLists.txt, src/host/macos/appkit_host.h, src/host/macos/appkit_host.m, src/host/macos/main.m, tests/appkit_host_integration.m, tests/appkit_host_runner.py]
key-decisions:
  - Compile-only preparation leaves all native runtime acceptance to the parent-reviewed 14-03 gate.
  - Historical focus diagnostics remain compiled but have no executable entry dispatch.
requirements-completed: []
actuals:
  tokens: 10873
  tasks: 2
  commits: 2
plan_head_before: 3e39d439f5c960b436e49246653f13bd640883b0
plan_head_after: 559c2cc13ba145897644426c71445a608e35317c
coverage:
  - id: D1
    description: Production host and compact smoke compile for explicit background graphics routing
    verification:
      - kind: other
        ref: cmake --build build/background-preflight --target appkit_background_smoke virtuasaturn-appkit original_graphics_game_fixture
        status: pass
    human_judgment: false
  - id: D2
    description: Safe launch defaults and quarantined legacy integration compile; wrapper parses
    verification:
      - kind: other
        ref: cmake --build build/background-preflight --target virtuasaturn-appkit appkit_background_smoke appkit_host_integration; Python AST parse
        status: pass
    human_judgment: false
duration: 7min
completed: 2026-11-11
status: complete
---

# Phase 14 Plan 01: Background host preparation Summary

**Compiled shared production rendering/timer with explicit graphics profile, windowless automation and a compact bounded smoke. Runtime qualification remains pending.**

## Accomplishments

- Shared view layout, labels, RGB555 conversion, input mapping and timer remain production code. Ordinary interactive open retains its window/focus behavior. Background open requires Prohibited policy and creates only the detached production view/timer. Profile 3 retains periodic identity; profile 4 uses copied transaction identity and treats `VS_NOT_READY` as waiting.
- The compact smoke compiles real timer/copy/state/bitmap capture, independent literal samples, play/win/replay, waiting/reset, fault handling, own-process safety counters and cleanup. It includes explicit profile-3 initial timer/view/pixel parity. It refuses and counts unsafe requests rather than deliberately performing them.
- Production `--close-after` implies background intent; explicit `--automation-background` is available, and every wrapper native child passes explicit intent/profile. The legacy integration executable returns a quarantine failure for every invocation. Collector/reap/privacy behavior and 14/11/4/2/.3-second wrapper limits remain unchanged.

## Task Commits

| Task | Name | Commit |
| --- | --- | --- |
| 1 | Compile the windowless production timer-to-view path | `17050f1` |
| 2 | Make every automated launch and control safe by default | `559c2cc` |

## Verification

Both plan compile commands completed successfully under `build/background-preflight`; the graphics and legacy original fixture dependencies built with their existing source admission checks. `appkit_background_smoke`, `virtuasaturn-appkit` and retained `appkit_host_integration` linked successfully. Python AST parsing and `git diff --check` passed. No app, native test, CTest or installed fixture launched.

The first compile caught an incorrect return type on the current AppKit `activate` override; it was corrected before the successful build. API reference: [Apple cacheDisplay documentation](https://developer.apple.com/documentation/appkit/nsview/cachedisplay(in:to:)?language=objc). This documents the chosen capture mechanism, not detached-view runtime success.

Timing covers the first recorded implementation timestamp (05:50:59Z) through final compile/commit (05:58:07Z); initial context-loading time was not measured. Token actuals are realized task diff characters divided by four, rounded up; commits are measured from the persisted plan ledger before summary bookkeeping.

## Decisions and Evidence Limits

The wrapper now requires graphics `--fixture/--manifest` plus `--legacy-fixture/--legacy-manifest`; its runner is `appkit_background_smoke`. The native record is `appkit-background` schema 2, with 12 positive observations and `initial`, `win`, `replay`, `fault`, `legacy-initial` PNG captures. Source-built fixture identity binds provenance; literal native samples remain the oracle.

Fault-retained rendering uses a controlled call to the existing production error seam after a real completed frame. A separate malformed-image reload exercises an actual timer-driven guest fault. These are distinct planned observations, neither executed here. Detached AppKit caching, timer delivery, safety counters, pixels, production close and deadlines remain unproven until 14-03.

Unchanged key mapping, repeat suppression and focus-loss clearing retain prior source/evidence dispositions; no old focus diagnostics were replayed and no physical input/scanout claim is made. Revisit on mapping, dispatch, sampling, responder, conversion/layout, platform/toolchain or package-closure changes, as specified in [validation](14-VALIDATION.md).

## Deviations from Plan

None. Compile-only tracer verification was the plan's explicit prerequisite gate; no requirement was marked complete.

## Bookkeeping

The initial STATE plan position was still `Not started` with zero plans, which the SDK refused to advance. Restored the numbered position from the three plans on disk, then the SDK advanced it to plan 2. ROADMAP records one of three plans complete; Phase 14 remains in progress.

## Next Action

Continue 14-02, then have the parent review current source and exact invocations before 14-03's bounded smoke. Preserve the native stop until that review. No user action is needed; this plan does not complete Phase 14.

## Self-Check: PASSED

Created files exist, both task commits are ancestors of HEAD, and whitespace validation passes. All runtime evidence remains pending as recorded above.
