---
phase: 13-vdp2-composition-and-original-graphics-play
plan: "01"
subsystem: graphics
tags: [c17, vdp1, vdp2, composition, deterministic, headless]
requires:
  - phase: 12-bounded-vdp1-drawing-and-framebuffer-lifecycle
    provides: Bounded drawing, erase/change ownership and retained transaction counters
provides:
  - Charged canonical sprite/NBG0 composition with atomic copied-frame publication
  - Public retention, live sampling, latch, cancellation and refusal evidence
  - Source-built active composed diagnostic with failure-sensitive assertion owners
affects: [13-02, 14-installed-background-host-qualification]
tech-stack:
  added: []
  patterns: [private candidate output slots, one visible pixel per post-CPU unit, latched configuration with live unread background]
key-files:
  created: []
  modified: [include/virtuasaturn/core.h, src/core.c, tests/graphics_profile_contract.c, tests/graphics_work_overflow.c, tests/vdp1_diagnostic_contract.c, tests/vdp1_diagnostic_contract_runner.py, tests/fixtures/vdp1-diagnostic/program.s, tests/fixtures/vdp1-diagnostic/manifest.json, tests/fixtures/vdp1-diagnostic/expected-vectors.json, scripts/build_sh2_tracer.py, CMakeLists.txt, docs/graphics-profile.md]
key-decisions:
  - "TVMD=0000 composes black; with TV on, BGON=0000 disables only NBG0 and still requires admitted sprite/color controls."
  - "Validate configuration before accepted change effects; latch admitted controls, sample unread NBG0 after CPU, and publish by output-slot switch only after the final charged pixel."
requirements-completed: [COMP-01, COMP-02, COMP-03, GPLAY-03]
coverage:
  - id: D1
    description: Complete charged composition and truthful discovery
    requirement: COMP-01
    verification:
      - kind: integration
        ref: "tests/graphics_profile_contract.c#drawing_tracer"
        status: pass
    human_judgment: false
  - id: D2
    description: Literal pixels, disabled modes, latching, live sampling and partition equality
    requirement: COMP-02
    verification:
      - kind: integration
        ref: "tests/graphics_profile_contract.c#composed_partitions,composition_latch_live,composition_retention"
        status: pass
    human_judgment: false
  - id: D3
    description: Last-good bytes and identity, refusal canaries and numerical bounds
    requirement: COMP-03
    verification:
      - kind: integration
        ref: "tests/graphics_profile_contract.c#composition_retention"
        status: pass
      - kind: unit
        ref: "tests/graphics_work_overflow.c#composition_numerical_limits"
        status: pass
    human_judgment: false
  - id: D4
    description: Reset/reload cancellation and distinct source-built diagnostic composition
    requirement: GPLAY-03
    verification:
      - kind: integration
        ref: "tests/graphics_profile_contract.c#composition_cancellation"
        status: pass
      - kind: integration
        ref: "tests/vdp1_diagnostic_contract_runner.py"
        status: pass
    human_judgment: false
actuals:
  tokens: 20889
  tasks: 3
  commits: 3
plan_head_before: 432bc660f8ace2c9de4478d92c8fbf9d9b024c80
plan_head_after: de07384a5a65304cb10d031ae1b09d198b48c6ec
duration: 16min
completed: 2026-11-11
status: complete
---

# Phase 13 Plan 01: Bounded Composition and Diagnostic Summary

**Profile 4 composes one visible RGB555 pixel per charged device unit and publishes complete bytes and identity together, retaining prior output through faults.**

## Accomplishments

- Configuration validates before ownership/register effects. Valid controls latch at change; unread NBG0 samples live after CPU. Private alternate output slots publish in constant work after exactly 71680 pixels, retaining all drawing/erase transaction categories.
- Independent public literals distinguish transparency, opaque black, second end code, ordered overlap, crop adjacency, sprite priority, TV-off and NBG0-off. Full-frame/counter equality holds across one/eight/4096/irregular partitions. Last-good output survives partial work, bad active configuration, encoded pixels, command/CPU/busy faults and reachable exhaustion; reset/reload cancel both initial and post-publication staging.
- The diagnostic's baseline remains 75 CPU attempts with no device work. Its drawing entry now sets the guest-owned tuple/background and observes literal composed output. Actual wrong guest pixels and omitted change fail with dedicated mismatch signals; missing/fabricated assertion owners are rejected.

## Task Commits

| Task | Name | Commit | Files |
|---|---|---|---|
| 1 | Publish one real composed transaction through the copied public API | `7ed9f22` | core/header, public graphics contract |
| 2 | Preserve last-good output across faults and interrupted live composition | `1c4511a` | public graphics/overflow contracts, graphics authority |
| 3 | Activate composed diagnostic evidence and preserve the old routes | `de07384` | diagnostic source/manifest/vectors/consumer/runner, strict builder, CMake wiring, final contract/docs |

## Verification

- Test-first metadata/public final-pixel assertions failed against the drawing-only implementation; the new diagnostic composed literal failed before guest VDP2 setup was added. Each task's focused headless checks then passed.
- `cmake -S . -B build/graphics-headless -DVS_ENABLE_APPKIT=OFF -DCMAKE_BUILD_TYPE=Debug` and `cmake --build build/graphics-headless` passed for all targets.
- Every CTest selection was inspected with `-N --fixture-exclude-any '.*'` before execution. The final selected 17 tests passed in 8.93 seconds: diagnostic baseline/drawing/strict contract; graphics profile/overflow; profile/output capabilities; execution/overflow/shared machine; direct load/assembled; direct headless `graphics_legacy_game`; SMPC; VDP2 frames; media; persistence. No installed validator, automatic fixture or native/AppKit test was selected or launched.
- After the final vector wording update, the guarded strict diagnostic contract passed again. That runner executes the real diagnostic, public graphics and private overflow children, plus wrong-marker/surface/overlap/composed-pixel, missing-completion/owner, malformed records and process failure controls.
- The strict offline builder built the diagnostic twice, verified matching ELF/raw identities and passed 19 admission controls. Actual drawing observations are 197538 CPU attempts, 269196 ticks and 202844 device units, including 71680 composition pixels, under all four partitions. Source/product identities and bounds remain canonical in the fixture manifest.
- `git diff --check` passed. No tracked file deletions or generated untracked files remain. No unfinished implementation stubs or new unmodeled trust boundary was introduced.

## Decisions Made

The exact disabled subset and sampling/publication rules are recorded once in [graphics-profile.md](../../../../docs/graphics-profile.md#composition-sampling-and-disabled-subset). These are synthetic model policies; passing software checks do not qualify hardware timing or scanout.

## Deviations from Plan

**[Rule 3 - Blocking] Update strict fixture admission and overflow observation wiring.** The plan omitted `scripts/build_sh2_tracer.py` and `CMakeLists.txt`, which pinned the old diagnostic product and did not supply an overflow child. Task 3 narrowly updates VDP1 diagnostic admission constants and adds the existing overflow target as a dependency/runner argument. Other fixture branches and independent runtime literal oracles remain unchanged. The parent approved this attributable omission; the full headless build and strict runner verify it.

**[Rule 3 - Blocking] Restore numeric plan position for bookkeeping.** STATE still said “Not started” and zero plans; the SDK refused advancement. Set the actual plan position to 1 of 2, then used `state.advance-plan` to retain Phase 13 at plan 2. No phase transition occurred.

## Issues Encountered

An initial test copied a full frame on every partial tick and hit its existing ten-second deadline. Stage/cursor sampling preserves the partial-output assertions and complete-frame comparisons while avoiding redundant copies; the final public contract completes within its bound. Git metadata writes required sandbox escalation for the already authorized local commits and succeeded.

## Next Plan Readiness

Ready for 13-02 and parent review/goal verification. Phase 13 remains active. Shared COMP-02/COMP-03/GPLAY-03 requirement bookkeeping waits for the sibling plan; this summary records this plan's delivered predicates. The old original-game source/manifest remain unchanged. Native/installed/background-host qualification stays in Phase 14 with all historical stops intact. No user action is needed.

## Self-Check: PASSED

All 12 changed implementation/evidence files and this summary exist; all three task commits are ancestors of HEAD. The persisted pre-task ledger measures three task commits, and realized diff characters divided by four measure 20889 estimated tokens. No required plan verification remains unrun.
