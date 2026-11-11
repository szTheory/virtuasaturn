---
phase: 07-guest-configured-vdp2-frames
plan: "02"
subsystem: video
tags: [c17, installed-package, rgb555, deterministic]
requires:
  - phase: 07-01
    provides: Public copied frame API and admitted original bitmap fixture
provides:
  - Relocated public consumer with independent full-crop pixel and frame observations
  - Authoritative raw-frame API contract and additive qualification delta
affects: [guest-visible-smpc-pad, installed-playable-route-qualification]
tech-stack:
  added: []
  patterns: [single relocated consumer, independent literal pixels, bounded fixture admission]
key-files:
  created:
    - .planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-02-task1-red-evidence.json
  modified:
    - tests/installed/consumer.c
    - tests/installed_consumer.py
    - CMakeLists.txt
    - docs/api-contract.md
    - docs/qualification.md
key-decisions:
  - Keep one installed consumer and one package installation while separately retaining video and legacy diagnostic negative controls.
requirements-completed: [VIDEO-02, VIDEO-03, VIDEO-04]
coverage:
  - id: installed-guest-pixels
    description: Relocated public package produces independently checked guest-written pixels
    requirement: VIDEO-02
    verification:
      - {kind: integration, ref: "tests/installed/consumer.c#video", status: pass}
    human_judgment: false
  - id: installed-copy-refusals
    description: Frame metadata and caller outputs survive invalid and unavailable copies
    requirement: VIDEO-03
    verification:
      - {kind: integration, ref: "tests/installed/consumer.c#frame_refusal", status: pass}
    human_judgment: false
  - id: installed-frame-literals
    description: Full crop, byte order, frame identity, blank, unsupported and chunk invariance
    requirement: VIDEO-04
    verification:
      - {kind: integration, ref: "tests/installed/consumer.c#video", status: pass}
      - {kind: integration, ref: "tests/installed_consumer.py", status: pass}
    human_judgment: false
actuals:
  tokens: 8841
  tasks: 2
  commits: 4
plan_head_before: ebb5b9f9f06d43a0d613e1a63704578167c7f7fa
plan_head_after: eda160b86a29dc63ca4325d2b3c2f397fcfbac56
duration: 7min
completed: 2026-11-10
status: complete
---

# Phase 7 Plan 2: Installed Guest Frames Summary

**One relocated public C consumer checks every guest-produced RGB555 crop word, boundary identity and atomic copy refusal while retaining prior diagnostic/package controls.**

## Accomplishments

- The existing consumer admits the original 308-byte fixture, executes bounded public operations and checks literal colors, 320×224 geometry, 640-byte output stride, crop edges and frame 644 at 659456 attempts. A second fresh instance reaches the same result through uneven chunks. Original minimal guest variants observe black output and unsupported active state; lifecycle, rejected loads and short/null/overlapping copy outputs receive sentinel observations.
- The existing Python harness installs once, relocates, checks actual compile/link inputs and copies only admitted bounded fixture bytes. Video and diagnostic wrong expectations remain separate, alongside missing/truncated/oversized/malformed fixture failures and prior package/child/privacy controls. CMake wires the same fixture builder into normal build dependencies, retaining one installed CTest and its timeout.
- [API contract](../../../../docs/api-contract.md#guest-configured-raw-frames) is authoritative for symbols, byte layout, status order, lifecycle and synthetic time. [Qualification](../../../../docs/qualification.md#phase-7-guest-configured-raw-frame-evidence) appends the current observations. Source facts remain in [the source disposition](07-ADVERSARIAL.md), provenance in [the fixture manifest](../../../../tests/fixtures/vdp2-frame/manifest.json).

## Task Commits

1. **Task 1 RED: require installed frame observations** - `e64fae0` (test); `tests/installed_consumer.py`, retained RED evidence.
2. **Task 1 GREEN: observe guest frames through the relocated package** - `9ef19c2` (feat); `tests/installed/consumer.c`, `tests/installed_consumer.py`, `CMakeLists.txt`.
3. **Task 2: define copied frame contract and observed qualification delta** - `7c11ed4` (docs); `docs/api-contract.md`, `docs/qualification.md`.

## Decisions Made

Reuse the existing consumer/package installation. Change `--wrong-expectation` to the video literal while preserving the original diagnostic control under `--wrong-diagnostic-expectation`. Fixed final cumulative work provides a literal boundary identity independent of host polling or generated digests.

## Deviations from Plan

[Rule 2 - Privacy] Final evidence inspection found automatic host metadata and local console paths in CTest's RED record. The retained portable record omits those incidental fields and records the validated original report's digest and ignored local location; the test outcomes remain unchanged. The portable report also passes the RED evidence classifier. Actual tokens measure diff characters divided by four across all five declared source files and the retained RED record; the measured four-commit snapshot includes the initial metadata commit and precedes this evidence-only correction.

## Evidence Limits and Next Action

The source/document review checked exact declarations and status paths. Tests establish this deterministic software path only; hardware accuracy, timing, broader devices, game/input/AppKit and final playable-route qualification remain later evidence. Local-use provenance leaves publication/license and protected-content/hardware authority stops intact. Independent Phase 7 implementation/security/goal review is the orchestrator's next action; plan execution does not advance to Phase 8. Owner action is unnecessary for this local route.

## Threat Flags

None. Fixture admission and relocated-package execution remain the plan's declared trust boundaries; this plan adds no endpoint, authentication path or schema.

## Observed Checks

| Check | Observation |
|---|---|
| RED installed consumer | The copied consumer configured, compiled, linked and ran; the new `video_result` assertion failed because its semantic record lacked video. The unchanged current JUnit report was accepted as `RED_EVIDENCE_OK`; [retained evidence](07-02-task1-red-evidence.json) includes semantic assessment. |
| Focused installed consumer | Passed in 2.10 s after implementation, through real installed headers/archive and relocated execution. |
| `./scripts/check.sh` | Passed after the final code edit; configure/build/CTest 0.347/0.447/6.370 s. Installed subtest 2.290 s. Local generated reports: `build/native/check-evidence.json`, `build/native/installed-consumer.json`. |
| `./scripts/check.sh --sanitize` | Passed with ASan/UBSan after the final code edit; configure/build/CTest 0.364/0.443/13.569 s. Installed subtest 3.661 s. Local generated reports: `build/sanitize/check-evidence.json`, `build/sanitize/installed-consumer.json`. |
| Documentation | `git diff --check HEAD -- docs/api-contract.md docs/qualification.md` passed; semantic review covered the public symbols, status order and provenance/evidence links. Passed runtime checks were reused for prose-only edits. |
| Scope scan | All five declared source files and RED evidence accounted for; stub and new unmodeled trust-surface scans completed. |

## Self-Check: PASSED

All six listed artifacts exist; all three task commits are ancestors of HEAD. Native, sanitizer, installed semantic controls and documentation checks passed.
