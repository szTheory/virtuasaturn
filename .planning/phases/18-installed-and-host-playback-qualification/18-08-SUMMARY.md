---
phase: 18-installed-and-host-playback-qualification
plan: 08
subsystem: qualification-records
status: complete
tags: [qualification, retained-evidence, v1.3, validation-sign-off, aud-14, aud-12, aud-13, documentation-only]
requires:
  - phase: 18-07
    provides: evidence/N-c/check-summary.json and evidence/N-d/check-summary.json (both pass), stage tables, lever dispositions
  - phase: 18-05
    provides: N-a records (first run failed, renewed run passed) and the background preflight
  - phase: 18-06
    provides: N-b record (serial, pass) and the copy byte ledger
provides:
  - .planning/milestones/v1.3-evidence/ (native.json, sanitize.json, README.md)
  - docs/qualification.md `## Phase 18 installed and host playback delta`
  - 18-VALIDATION.md confirmed and signed off (status validated, wave_0_complete true)
affects: [phase-18-verification, v1.3-milestone-audit]
tech-stack:
  added: []
  patterns: [retained canonical records copied byte for byte and checked by sha256, additions-only qualification delta checked by numstat]
key-files:
  created:
    - .planning/milestones/v1.3-evidence/native.json
    - .planning/milestones/v1.3-evidence/sanitize.json
    - .planning/milestones/v1.3-evidence/README.md
  modified:
    - docs/qualification.md
    - .planning/phases/18-installed-and-host-playback-qualification/18-VALIDATION.md
key-decisions:
  - "18-08: 18-VALIDATION.md is set to validated because every gate passed and every native stage passed. N-a passed on its one owner-approved renewed run, and the failed first run is recorded and does not count as passing"
  - "18-08: the 18-05-03 validation row is amended to record the renewed N-a run. No other row changed"
requirements-completed: [AUD-12, AUD-13, AUD-14]
duration: "about 7 min (21:01Z to 21:08Z)"
completed: 2026-11-25
actuals:
  tokens: 25756
  tasks: 2
  commits: 2
commits: 2
plan_head_before: a8865e50d6a6130b60c9535dd6d59354247121bc
plan_head_after: 5b74c0d0679248d8435d56ee2fff87aa6a52a38f
---

# Phase 18 Plan 08: Qualification delta, retained v1.3 evidence and validation sign-off Summary

**The N-c and N-d records are now retained as byte-identical copies in `.planning/milestones/v1.3-evidence/`, with a README in the v1.2 style. `docs/qualification.md` gains an additions-only Phase 18 delta (379 lines added, 0 removed). It covers the new owners, both N-a runs and N-b to N-d, a stage table per canonical mode beside v1.2, the levers, lock groups and bounds, AUD-14 met, the fourteen readings and the unobserved list. `18-VALIDATION.md` is confirmed and signed off.** No native binary, installed_* test or canonical check ran. The only test run was the plan's headless `audio_profile_contract` check (AppKit OFF, fixtures excluded, `-N` first), which passed 1/1.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | Tracer: retained v1.3 evidence copied from the N-c and N-d records, with README, re-parsed | c426e41 | .planning/milestones/v1.3-evidence/{native.json, sanitize.json, README.md} |
| 2 | Qualification delta, VALIDATION confirmation and sign-off | 5b74c0d | docs/qualification.md, 18-VALIDATION.md |
| 2 | For verification readings (this SUMMARY) | docs commit | 18-08-SUMMARY.md |

## What was recorded

- **Retained copies.** native.json (sha256 `cb1dcaf8…34b4ec865`) and sanitize.json (sha256 `1dfd9e6f…9eece7e5d`) equal the 18-07 records byte for byte; the full values are in the self-check. Neither file has a run id or an absolute path. The README lists what is preserved and what is omitted, the totals beside v1.2, where the N-a and N-b records live, the claim boundary, and the fact that no foreground diagnostic ran.
- **Qualification delta.** It cites `.planning/milestones/v1.3-evidence/` for both stage tables. The AUD-14 disposition is met, because both canonical walls were under the unchanged 58 s (21.31 s and 43.38 s) and so no owner decision was needed. `sound-CPU behavior` now appears 4 times (3 at 60c80f8) and `speaker audibility` once.
- **VALIDATION.** All 18 per-task rows are green. Row 18-05-03 now records the renewed N-a run, and the first run is shown as red and retained. The Wave 0 list and the sign-off are ticked, with the basis written under the sign-off.

## Deviations from Plan

1. **[Record accuracy] Row 18-05-03 amended.** The row said the smoke ran once. It actually ran twice: the first run failed, and the owner approved one renewed run. The row now says so. No other row's command changed.
2. **[Ordering] The SUMMARY-dependent verify ran after the Task 2 commit.** Task 2's verify greps 18-08-SUMMARY.md for `## For verification`, and that file holds the Task 2 commit hash. So the rest of the verify ran before commit 5b74c0d, and the full command ran again after this SUMMARY was written.
3. **[Constraint] Requirements not marked.** The orchestrator forbids editing `.planning/REQUIREMENTS.md`, so `requirements.mark-complete` was not run. `git diff --quiet 60c80f8 -- .planning/REQUIREMENTS.md` exits 0.
4. **[Process] STATE.md and ROADMAP.md.** These are updated by the normal state tooling in a separate docs commit, outside the plan's `files_modified`. No code, CMake or check.py file changed.

**Total deviations:** 4. No bound, assertion, expectation or coverage changed.

## For verification

These readings are for verification. REQUIREMENTS.md and the ROADMAP success criteria were not edited.

1. The offline claim is "documented manual-rendering contract + ordering proof + zero realtime starts". Contact with system audio services or hardware below the framework is not observable in process, and it stays unobserved (correction 2).
2. "Rendered frames equal produced frames" is shown with three independent counters: the sum of frameLength, manualRenderingSampleTime and source-block frames. Each equals produced and the core's frame id (10,240 in every native run). They are checked against a test-owned reference instance on a different partition, with underrun and overrun controls that move. Lock-step rendering makes the equality expected, which is why the reference and controls exist (18-DISCUSS-host adversarial 1).
3. 44100 Hz is a nominal playback label, with no resampling. At the default pace the core produces about 7,680 frames/s, so live playback would underrun by design. The live path is owner-optional, refused in automation and unobserved (D-04, D-06).
4. Installed partition invariance is a prefix only, through 1,835,008 ticks (3,584 frames). Full-schedule invariance stays with `original_audio_game_contract` (D-08, an owner-visible tradeoff).
5. `installed_audio_contract` DEPENDS on `original_audio_game_contract` for the digest tie. The pinned literal and the image identity are cross-checks (correction 6).
6. The aggregate copy cap was raised to 262,144 on a measured payload of 229,097 bytes. The Phase 18 actual is 260,278 bytes: 18-06 compacted `audio_consumer.c` rather than raise the cap again. The per-file cap of 65,536 is unchanged (D-10).
7. The profile 3/4 text is pinned headless (`host_audio_sink_contract`) and at runtime (`appkit_audio_smoke`), because the pin in `appkit_host_integration.m` never runs (correction 3).
8. The `--audio-live` refusal is launched only with a valid image and a background flag, and it is identified by its own stderr marker. The profile-only branch is a source-order check and is never launched.
9. The sanitized AppKit audio smoke was first observed in N-d (pass, 3.43 s). Its non-AppKit parts, `audio_sink.h` and `tests/audio_reference.h`, ran headless under ASan/UBSan first. N-a observed the native build. Its first run failed on two test defects, and the one owner-approved renewed run passed (3.02 s). The smoke ran again inside N-c (pass, 1.74 s).
10. Concurrency is capacity, not consolidation. N = 4 on 18 CPUs is recorded, serial remains the documented fallback, and no coverage was removed (18-DISCUSS-installed adversarial 1).
11. No native stage was recorded unobserved for desktop-service access. The one failed stage was N-a's first run (ctest exit 8 after 0.53 s, `audio_main_child:fail:guest_time_or_fault`). Its one diagnosis: the smoke pre-filled the 16-slot input queue, so the host's own tick-0 event overflowed it, and a boxed comparison serialized as integer `1`. Both were test defects. The owner chose "Fix test, one more run", and the renewed run passed. Both records are retained.
12. N-b ran serially (`-j1`, 7/7 in 16.38 s). Under `ctest -j N`, `RESOURCE_LOCK vs_appkit_process` keeps the installed route's AppKit wrapper and `appkit_audio_smoke` apart. A headless CTest lock probe and read-only registry checks prove it. In N-c and N-d the two ran back to back as the critical path (corrections_2).
13. The coverage-reducing graphics-twin lever was rejected, and `installed_graphics_public` remains. The projection was inference, from measured AppKit-OFF headless walls plus read-only v1.2 costs: 31.18 s sanitizer and 28.37 s native, against 43.38 s and 21.31 s observed. No pre-consolidation canonical run happened, and no AppKit-ON tree was measured or tested outside N-a to N-d (corrections_2).
14. The probe's leading offset and int16 round-trip error are recorded observations: offset 0 and 0 LSB in every native run. The engine-vs-pulled comparison is bounded equality after the offset (bound 1 LSB). Every frame-count identity stays an exact gate (18-RESEARCH.md C).

**Also for verification.**

- Under `-j 4` the sanitizer installed_consumer used 32.26 s of its own 40 s internal deadline, leaving 7.74 s. The change trigger is an internal time above 36 s.
- The sanitizer build took 7.22 s, against the 8 s build-parallelism trigger.
- The `$TMPDIR`/`copy_changed` residual risk is about 0.2 % per canonical run. This is an inference, the risk was accepted, and it did not occur.
- **Unobserved:** speaker audibility, hardware accuracy (including 44.1 kHz output timing and the DAC), sound-CPU behavior, device or audio-service contact below AVFAudio, the live path, the profile-only refusal branch, and foreground behavior.
- Every Phase 18 native allowance is consumed.

## Known Stubs

None.

## Self-Check: PASSED

- The three v1.3-evidence files exist. Their sha256 values equal the 18-07 records: native `cb1dcaf83a84604d01fc8395e18e2d1ddeb8ff95a41020d34fed2bd34b4ec865`, sanitize `1dfd9e6f9a704f8f270a81e459e3bdd70920dff73a3a7102504543f9eece7e5d`. Both parse with status pass, and the path gate found 0 files.
- Commits c426e41 and 5b74c0d are ancestors of HEAD. `git rev-list --count a8865e5..HEAD` printed 2 before this docs commit.
- The qualification numstat is 379 added and 0 removed against 60c80f8. REQUIREMENTS.md and the protected paths are unchanged since 60c80f8. `audio_profile_contract` passed 1/1 in `build/audio-headless`, after its `-N` listing (#12).
