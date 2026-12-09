---
gsd_state_version: "1.0"
milestone: v1.6
milestone_name: Colour RAM and tile background plane (Phases 28–31) — in progress
current_phase: 30
current_phase_name: Original guest and literal oracles
status: executing
stopped_at: Phase 29 complete, ready to plan Phase 30
last_updated: "2026-12-09T23:01:29.730Z"
last_activity: 2026-12-09
last_activity_desc: Phase 29 complete, transitioned to Phase 30
state_head: e5edf038569e432e9622b87148c7ae1b526674d4
progress:
  total_phases: 4
  completed_phases: 2
  total_plans: 6
  completed_plans: 4
  percent: 50
---

# Project State

## Project Reference

See [PROJECT.md](PROJECT.md) (updated 2026-12-09), [roadmap](ROADMAP.md), [v1.6 requirements](REQUIREMENTS.md) and [milestone records](MILESTONES.md).

**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Current focus:** Phase 29 — Cell plane decode and composition

## Current Position

Phase: 30 (Original guest and literal oracles) — READY TO EXECUTE
Plan: Not started
Status: Ready to execute
Last activity: 2026-12-09 — Phase 29 complete, transitioned to Phase 30


## Boundaries

Normal firmware/CD/retail boot, audible/hardware-accurate audio, sound-CPU behavior, other hosts, physical input/scanout and Saturn hardware timing remain unqualified. Protected content, owner hardware/files, paid services, license/visibility/first publication/hosted CI/release and historical diagnostic stops stay in [AUTONOMY.md](AUTONOMY.md). No tag or push was created.

## Accumulated Context

- Phase 28 is complete (2/2 plans, verified, 6/6 requirements: CRAM-01..03, PROF-01/02, DEBT-01). Profile 7 (`direct-load-sh2-tile-provisional`) and the typed colour-RAM window at `0x05F00000`/`0x25F00000` are in place with the pinned 04EF/FFFF contract recorded in `docs/tile-profile.md`; profiles 1-6 are preserved except the deliberate `profile6_contract` 7 -> 8 update. WARNING-2 closed; WARNING-1 mitigated and deliberately open. Tracked: `28-VALIDATION.md` is still draft (nyquist audit not run) and no `28-SECURITY.md` (the security audit was not run); the code review found no critical issue and its three warnings were fixed ([verification](phases/28-boundary-research-gate-and-cram-seam/28-VERIFICATION.md), [review](phases/28-boundary-research-gate-and-cram-seam/28-REVIEW.md)).
- v1.6 scope and roadmap are recorded 2026-12-09: colour RAM and a 16-colour cell-mode NBG0 plane under RGB sprites, headless; new profile 7 built on profile 6; per-dot priority deferred to v1.7; 04EF/FFFF is the labelled cycle-tuple fallback. Phases 28–31 map all 19 requirements (CRAM/PROF/DEBT → 28, TILE/COMP → 29, GUEST/QUAL-01 → 30, QUAL-02..04 → 31). Phase 28 is a research gate and the CRAM seam. See [research/v1.6-scope/SUMMARY.md](research/v1.6-scope/SUMMARY.md) and [REQUIREMENTS.md](REQUIREMENTS.md).
- Owner approved the v1.5 scope on 2026-12-08: interrupts and synthetic raster, Phases 24–27, profile 6 extension with its one-way name unchanged, headless-only. See [research/v1.5-scope/SUMMARY.md](research/v1.5-scope/SUMMARY.md). The v1.4 scope and roadmap were approved 2026-12-01: CPU route, test-only SH-2 compiler (trial passed) and headless-default check ([AUTONOMY.md](AUTONOMY.md)).
- The trial compiler and the binutils tree live in ignored `build/` directories; a cleanup removes them. Rebuild steps: [COMPILER-TRIAL.md](research/v1.4-scope/COMPILER-TRIAL.md).
- Order: floor (19), seam and oracles (20), non-control forms (21), branches and exceptions (22), proof and qualification (23). Kernels and native results come before the instructions; ORC-03/04 close in Phase 22.
- The automatic test gate is `./scripts/check.sh --headless`; a bare macOS check refuses, native tests register only with `VS_ENABLE_NATIVE_TESTS=ON` (default OFF), and new launch/selection paths must be reviewed before first execution.
- Phase 20 captures the pre-change classification table and throughput baseline before the CPU moves, and ends with a measured check-time and size go/no-go.
- Phase 20 is complete (10/10 plans). CPU-01, CPU-02, ORC-01 and ORC-02 are validated; final plain and sanitized headless gates passed 40 checks each, all five QUAL-01 guests match the retained baseline, and the independent security audit has zero open threats. T-20-27 is closed after the approved handoff deletion and checkpoint cleanup ([Phase 20 verification](phases/20-cpu-seam-and-oracles/20-VERIFICATION.md), [security](phases/20-cpu-seam-and-oracles/20-SECURITY.md)).
- Phase 21 is complete (7/7 plans). ISA-01 through ISA-05 passed goal verification; all 129 non-control forms and the compiled-C kernel oracle passed the final plain and sanitizer headless gates. The independent security audit has zero open threats. Evidence remains software-only and non-canonical ([verification](phases/21-non-control-instructions/21-VERIFICATION.md), [validation](phases/21-non-control-instructions/21-VALIDATION.md), [security](phases/21-non-control-instructions/21-SECURITY.md)).
- Phase 23 is complete (5/5 plans, verified on frozen source `89aca68`). 23-01 exposes the public CPU-state query and bounded developer runner; 23-04 validates the final-source measurement comparison; 23-02 proves the original assembly exception guest and the compiled-C guest through the public CLI and rejects three one-field controls; 23-03 proves the relocated installed consumer's profile-6 branch state through the installed public header; 23-05 records the frozen-source plain/focused sanitizer ladder, installed evidence, independent review/security closure and qualification record. All six Phase 23 requirements are verified. The headless gate is 43 tests ([verification](phases/23-proof-and-qualification/23-VERIFICATION.md), [qualification](../docs/qualification.md), [final measurement](phases/23-proof-and-qualification/23-QUAL01-FINAL.json)).
- Last measured budgets (Phase 23 frozen source): plain headless 6.039 of 300 s, focused sanitizer 7.18 s, installed plain 5.967 and sanitize 16.434 of 40 s (below the 36 s owner trigger), copy 219,609 of 262,144 B, tracer builder 51,459 of 65,536 B. The 58 s canonical deadline is unchanged but not remeasured under headless-only authority.
- Every phase needs an explicit security audit step. Carried debt is fixed in Phase 19, folded into a later change or accepted with triggers ([DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md)).
- The owner declined native authority on 2026-12-09 after the frozen-source headless checks. The qualification stays headless-only; native/AppKit behavior, hardware timing and production interrupts remain unobserved.

- Phase 19 complete 2026-12-01 (7/7 plans, verified, all 8 VER requirements met). The automatic test gate is now `./scripts/check.sh --headless`; a bare macOS check refuses; native tests register only with `VS_ENABLE_NATIVE_TESTS=ON` (default OFF). No native authority used or granted.
- Carry into Phase 20: (1) code-review WR-01 (check_headless_selection inspects only argv[0]) is deferred to the first plan, needs a new independent launch review before its first run ([disposition](phases/19-safe-verification-floor/19-REVIEW-DISPOSITION.md)); (2) the VDP2 recheck confirmed the admitted NBG0 tuple 44EF FFFF selects two reads where the manual lists four, so profile 6 admits only a compliant tuple and the GRAPHICS.md candidate 04EF was for cell format, not bitmap; (3) shell python3 (3.15) and CMake's Python (3.14) differ, now handled by passing check.py's interpreter to CMake; (4) review gate rule: any change to launch or selection logic is not run before a recorded independent review ([record](phases/19-safe-verification-floor/19-LAUNCH-CHECK.md)).

## Next Action

Run `/gsd-plan-phase 28` to plan Phase 28 (boundary, research gate and CRAM seam), then execute. The roadmap maps all 19 v1.6 requirements across Phases 28–31 (CRAM/PROF/DEBT → 28, TILE/COMP → 29, GUEST/QUAL-01 → 30, QUAL-02..04 → 31); profile 7 is built on profile 6 and profiles 1–6 keep their behavior. All work is headless.

## Session Continuity

**Last session:** 2026-12-09T15:44:10.000Z
**Stopped at:** Phase 29 complete, ready to plan Phase 30
**Resume file:** None

v1.3 executed by `/gsd-autonomous` 2026-11-23..25; milestone archived, no tag or push. Native allowances used in Phase 18 are spent.

## Deferred Items

Items acknowledged and deferred at milestone close, most recent first:

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| deferred_items | 21/deferred-items.md: unknown `preferences` key in the owner-modified `.planning/config.json` (file preserved unchanged) | acknowledged | 2026-12-09 | v1.4 |

## Performance Metrics

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 15 P01 | 13 min | 2 tasks | 11 files |
| Phase 15 P05 | 9 min | 2 tasks | 6 files |
| Phase 15 P02 | 9 min | 2 tasks | 4 files |
| Phase 15 P03 | 18 min | 2 tasks | 8 files |
| Phase 15 P04 | 11 min | 2 tasks | 5 files |
| Phase 16 P01 | 18 min | 2 tasks | 8 files |
| Phase 16 P02 | 11 min | 2 tasks | 2 files |
| Phase 16 P03 | 12 min | 2 tasks | 8 files |
| Phase 16 P04 | 10min | 2 tasks | 8 files |
| Phase 16 P05 | 14 min | 2 tasks | 1 files |
| Phase 16 P06 | 9min | 2 tasks | 5 files |
| Phase 16 P07 | 9min | 2 tasks | 5 files |
| Phase 17 P01 | 35min | 3 tasks | 9 files |
| Phase 17 P02 | 10min | 2 tasks | 7 files |
| Phase 17 P03 | 8 min | 2 tasks | 2 files |
| Phase 17 P04 | 11 min | 2 tasks | 2 files |
| Phase 17 P05 | 10 min | 2 tasks | 8 files |
| Phase 17 P06 | 7 min | 2 tasks | 6 files |
| Phase 18 P01 | 10 min | 2 tasks | 3 files |
| Phase 18 P02 | 12 min | 2 tasks | 3 files |
| Phase 18 P03 | 12 min | 2 tasks | 4 files |
| Phase 18 P04 | 10 min | 3 tasks | 8 files |
| Phase 18 P05 | 45 min | 3 tasks | 9 files |
| Phase 18 P06 | 8 min | 3 tasks | 8 files |
| Phase 18 P07 | 13 min | 2 tasks | 7 files |
| Phase 18 P08 | 7 min | 2 tasks | 5 files |
| Phase 19 P01 | 25min | 2 tasks | 5 files |
| Phase 19 P02 | 10min | 3 tasks | 7 files |
| Phase 19 P03 | 11min | 2 tasks | 10 files |
| Phase 19 P04 | 30min | 3 tasks | 9 files |
| Phase 19 P05 | 45min | 3 tasks | 7 files |
| Phase 19 P06 | 20min | 3 tasks | 6 files |
| Phase 19 P07 | 25min | 3 tasks | 2 files |
| Phase 20 P01 | 20min | 2 tasks | 2 files |
| Phase 20 P02 | 40min | 3 tasks | 9 files |
| Phase 20 P03 | 40min | 3 tasks | 6 files |
| Phase 20 P04 | ~1h | 2 tasks | 9 files |
| Phase 20 P05 | 40min | 2 tasks | 9 files |
| Phase 20 P10 | 35min | 2 tasks | 10 files |
| Phase 20 P09 | 25min | 3 tasks | 10 files |
| Phase 20 P06 | 40min | 4 tasks | 11 files |
| Phase 20 P07 | 75min | 3 tasks | 7 files |
| Phase 21 P01 | 35min | 2 tasks | 11 files |
| Phase 21 P02 | 34min | 2 tasks | 4 files |
| Phase 21 P03 | 42min | 2 tasks | 5 files |
| Phase 21 P04 | 36min | 2 tasks | 3 files |
| Phase 21 P05 | 40min | 3 tasks | 3 files |
| Phase 21 P06 | 25 min | 2 tasks | 4 files |
| Phase 21 P07 | 30min | 2 tasks | 8 files |
| Phase 22 P01 | 29 | 3 tasks | 6 files |
| Phase 22 P02 | 42min | 3 tasks | 3 files |
| Phase 22 P03 | 27min | 3 tasks | 5 files |
| Phase 22 P04 | 17min | 2 tasks | 4 files |
| Phase 22 P05 | 36 min | 3 tasks | 5 files |
| Phase 23 P03 | 46 min | 2 tasks | 4 files |
| Phase 23 P05 | 13min | 3 tasks | 5 files |
| Phase 24 P01 | 5 min | 3 tasks | 14 files |
| Phase 24 P02 | 12 | 3 tasks | 6 files |
| Phase 24 P03 | 4 min | 3 tasks | 10 files |
| Phase 25 P01 | 3min | 2 tasks | 4 files |
| Phase 25 P02 | 2min | 2 tasks | 1 files |
| Phase 25 P03 | 3min | 2 tasks | 3 files |
| Phase 26 P01 | 8min | 2 tasks | 4 files |
| Phase 26-wake-and-terminal-policy P02 | 15min | 2 tasks | 6 files |
| Phase 26 P03 | 5min | 2 tasks | 3 files |
| Phase 27 P01 | 18min | 3 tasks | 6 files |
| Phase 27 P02 | 10min | 3 tasks | 8 files |
| Phase 27 P03 | 10min | 2 tasks | 2 files |
| Phase 27 P04 | 20min | 3 tasks | 8 files |

## Decisions

- [Phase 15]: 15-01: vs_instance_audio_read refuses a NULL destination at every capacity (no zero-capacity probe); overlap is checked on min(capacity_frames,256)*4 bytes before short capacity
- [Phase 15]: 15-01: Phase-15 audio unavailable mask 0x3fff is a test-pinned literal, not a public macro; core.c ORs the 14 public bits
- [Phase 15]: 15-05: profile 5 inherits every profile-4 graphics path through is_graphics_profile; VS_PROFILE_DIRECT_LOAD_GRAPHICS remains on one core.c line (the predicate)
- [Phase 15]: 15-02: TL bit 4 is recorded as a source-backed nominal -6 dB weight plus a separate model-policy exact halving (0.24 percent / 0.021 dB tolerance); the per-tick order is stated only in api-contract.md
- [Phase 15]: 15-03: audio admission lives in scripts/sh2_audio_admission.py, loaded lazily for --fixture audio-diagnostic, keeping the builder under its 64 KiB source bound; build evidence names the module for that fixture only
- [Phase 15]: 15-03: the builder decodes the 23 register stores from the product and requires them to equal manifest audio_scenario.writes, which equals the oracle SCENARIO the vectors are rendered from
- [Phase 15]: 15-04: the audio_profile_contract runner execs the oracle AST it scanned (spec_from_file_location plus compile of the checked tree), so the executed code is the code that passed the independence scan
- [Phase 15]: 15-04: AUD-15 record rows that are not source-backed must carry exactly 'project record', and every oracle SCENARIO policy_rows key must be a recorded model-policy or inference row
- [Phase 16]: 16-01: KYONEX memory-safety subset validates +02 (odd 16-bit SA), +04 (LSA>=LEA with LPCTL=1), +06 (LEA 0 or span past 0x80000) per started slot, lowest slot first; a refusal restores the staged +00 word
- [Phase 16]: 16-01: profile-5 host view reads slot holes, +400 and unmodeled common words as 0; vs_scsp_reset runs only for profile 5
- [Phase 16]: 16-01: sizeof(vs_instance) 2804528 -> 3330616 and sizeof(vs_scsp) 1040 -> 527128; instance and vs_scsp snapshots in tests must be heap copies
- [Phase 16]: 16-02: slot_register_stride cites Table 4.24 on M p04_27 (the plan wrote p04_24, which holds Table 4.18); record rows carry exactly the Phase 15 carried label or 're-read 2026-11-24 UTC in Phase 16 research', and a re-read row needs a Sources row whose Accessed cell is '2026-11-24 UTC'
- [Phase 16]: 16-02: the literal AUD-04 fault table is nine rows checked by record_fault_table (kind order DATA_ALIGNMENT..AUDIO_UNINITIALIZED then AUDIO_UNSUPPORTED); row 8's fault_address is the offending slot register word; TL bits 0-3 are faults, not weighted
- [Phase 16]: 16-03: EG check split into EG_08/EG_0A so each of the 21 VS_SCSP_CHECK_* bits names one word; VS_SCSP_CHECK_ALL added now for Plan 05
- [Phase 16]: 16-03: DISDL 0 latches shift 0 and DIPAN n=15 latches n>>1 on the muted side, so every latched shift is at most 28
- [Phase 16]: 16-04: the slot case assertion_owner is audio_profile_contract:diagnostic_vector and the runner pins it (vectors_owner:diagnostic_keyon_mix)
- [Phase 16]: 16-04: the player's --image must hash to the manifest image identity (diagnostic_vector:image)
- [Phase 16]: 16-04: the expected diagnostic end line is pinned in full (ticks=134144 frames=262 stop=budget_exhausted fault=none pc=none address=none)
- [Phase 16]: 16-05: a refusal off a frame boundary equals the pre-access heap snapshot except carry+1 (the faulting tick still counts); at the boundary tick vs_scsp equals an exact expected state
- [Phase 16]: 16-05: mutation programs key on at ordinal 607 so the refused stream is one counted zero frame; masked frames must be nonzero and, on the 6 latch-consumed rows, differ from the admitted twin
- [Phase 16]: 16-05: one field apart is checked mechanically: twin and refused images differ only inside one opcode or one aligned literal
- [Phase 16]: 16-06: slot-case expected end omits pc; the runner requires pc=none without a fault and an even in-image pc on a fault
- [Phase 16]: 16-06: KYONEX is written into a slot's already-stored +00 word so key-on/off never depend on same-store KYONB
- [Phase 16]: 16-07: AUD-04..08 owner map stays in docs/audio-profile.md (other docs link it); sanitizer HX ctest 34.42 s (<=45 s), projected canonical sanitizer wall about 55 s of 58 s is a Phase 18 risk (inference)
- [Phase 17]: 17-01: AUDIO hunks are pinned in file order boot, hook-replay, hook-collect, cues, tables
- [Phase 17]: 17-01: sh2_audio_game_admission.py keeps its own recipe/archive constants so builder_sources names every admission source
- [Phase 17]: 17-01: observed cue onsets 2:4 7:4 10:0 13:5 15:2 pinned in the fork manifest as core observations (bound 16)
- [Phase 17]: 17-02: AUDIO hunk register lint has no positional exception; boot copy loop uses r4 (fork image re-pinned 0fad450b, same 9,024 bytes, vectors unchanged)
- [Phase 17]: 17-02: runner pins negative_admission_tests as an exact 41-name list; v1.2 manifest bytes pinned for audio_game_baseline_drift
- [Phase 17]: 17-03: a checkpoint's audio is the segment drained since the previous checkpoint; the window starting at step k is checkpoint k+1's segment and its onset must equal the pinned onset
- [Phase 17]: 17-03: audio_vector_mismatch names the channel L or R; work totals are job, total_cpu_attempts and total_device_units
- [Phase 17]: 17-04: each lifecycle case records the state it interrupted (frames, nonzero frames, last frame, slot +00 words, live zero checks) so during/ENDED is verified, not asserted
- [Phase 17]: 17-04: the scripted preempt places the key-off triple and replay key-on from the first tick of sounding frame 20; both KYONEX stores are asserted in that frame
- [Phase 17]: 17-04: the src scan (src/*.c,*.h, lowercased) is a lint, not proof; no-recognition rests on the patched-table run and the host-scripted register replay
- [Phase 17]: 17-05: D-11 applied: sanitizer ctest stage 50.12 s (> 45 s, load about 12); reload_ended dropped (the other two levers were already in effect); the one rerun measured 41.63 s; no bound raised
- [Phase 17]: 17-05: Phase 18 risk (inference): canonical sanitizer wall projects to about 61 s against the 58 s deadline (Phase 14 50.37 s + about 4.7 s Phases 15-16 + about 5.9 s Phase 17)
- [Phase 17]: 17-06: slot_state_cleared (audio_fault_contract case 14) is the designed AUD-10 cover for slot-internal state after reset and load; stale_state covers the init gate, sound RAM, guest-view registers and FIFO only
- [Phase 17]: 17-06: the host-scripted register replay is a generated SH-2 store program (a different guest program, not a second hand-written game); 17-05-SUMMARY readings 5 and 7 superseded
- [Phase 18]: 18-01: vs_host_audio_advance delegates to vs_host_audio_advance_with_drain(..., vs_host_audio_drain); the drain hook exists only so the contract can prove the refused-retry branch
- [Phase 18]: 18-01: core_not_ready counts every VS_NOT_READY from vs_instance_advance (a recovered retry adds 1, a refused retry adds 2)
- [Phase 18]: 18-01: audio_sink.h measures 17,265 bytes (research estimate about 8 KB); 18-04 must use the measured size in the copy-cap inventory
- [Phase 18]: 18-02: ctest_parallel = 4 by the plan rule (sanitizer -j4/-j3 0.786 <= 0.85; contended installed_consumer inference 31.72 s <= 34 s); projected sanitizer canonical 31.18 s and native 28.37 s (inference, chain-bound); 18-07 applies -j 4
- [Phase 18]: 18-02: RESOURCE_LOCK groups vs_build_tree, vs_sh2_tracer, vs_appkit_process pinned by test_resource_lock_groups (json-v1 registry, importable check_lock_groups); writer audit found no unlocked writer or AppKit launcher
- [Phase 18]: 18-03: every installed audio child's full record is pinned in AUDIO_RUNS; post-run checks run windows, totals, checkpoints, output in that order so --withheld-input fails as audio_cue_window
- [Phase 18]: 18-03: PCM is written only after all checks pass (O_EXCL), children must leave stderr empty, and audio_consumer.c is 26,084 B (copy-cap headroom about 6 KB under 262,144, inference)
- [Phase 18]: 18-03: build-owned temp parent for strict reads not applied; dev path never runs under ctest -j and the installed home must stay outside ROOT/build; 18-06 owns the change
- [Phase 18]: 18-04: TOTAL_CAP = 262144 on a measured 229,097 B copy payload (audio_sink.h and host growth); 18-06 projects 264,205 B with the audio consumer and image, 2,061 B over, so an owner decision is expected there
- [Phase 18]: 18-04: VSAppKitHost exposes audioFailure with fixed details for the 18-05 smoke; out-of-range audio hooks refuse open/reload rather than clamp
- [Phase 18]: 18-05: the smoke runs the host to the schedule start (its own tick-0 input consumed) before admitting the 16 Phase 17 events at exact timestamps; every boolean record field is flag() and the runner self-test lints the smoke serialization
- [Phase 18]: 18-05: N-a passed on the one owner-approved renewed run (run 1 failed on the test's input order); N-c and N-d keep their original once-only terms including appkit_audio_smoke
- [Phase 18]: 18-06: TOTAL_CAP stays 262,144; copied bytes cut by 4,158 B (audio_consumer.c compacted 26,084 to 22,045 B with an identical comment-stripped token stream, CMake foreach), measured actual 260,278 B, headroom 1,866 B
- [Phase 18]: 18-06: N-b passed once serially (7/7, 16.38 s; installed_consumer 14.73 s); contended sanitizer installed_consumer inference 25.33 s <= 36 s, so 18-07 proceeds
- [Phase 18]: 18-07: check.py REQUIRED +3 (40 on Darwin), ctest -j 4 from headless-parallel.json, cost_record keeps ctest wall apart from the per-test sum; 58 s deadline unchanged; installed_graphics_public kept (graphics twin lever rejected)
- [Phase 18]: 18-07: N-c 21.31 s and N-d 43.38 s passed once each under 58 s (AUD-14 observed met); critical path is the vs_appkit_process chain; sanitizer installed_consumer used 32.26 of 40 s internal under -j 4 (recorded, no bound change; trigger: above 36 s goes to the owner)
- [Phase 18]: 18-08: 18-VALIDATION.md validated; N-a passed on its one owner-approved renewal (first run failed on a test defect, retained), N-b/N-c/N-d passed once each; AUD-14 observed met (21.31 s / 43.38 s of 58 s)
- [Phase 18]: 18-08: v1.3 canonical records retained byte-identical in .planning/milestones/v1.3-evidence/; docs/qualification.md Phase 18 delta states speaker audibility, hardware accuracy and sound-CPU behavior unobserved
- [Phase 19]: 19-01: refusal precedes build.mkdir and mkdir stays outside the guarded body; HEADLESS is a literal set; VS_ENABLE_NATIVE_TESTS defaults OFF and gates AppKit registration and --native
- [Phase 19]: 19-02: automatic gate is ./scripts/check.sh --headless after an independent review of cc7c018 and two passing first runs
- [Phase 19]: 19-03: builder admission dispatch is data-keyed (FIXTURE_SPECS admission entry plus function prefix); copied wrappers import only bounded_process; no bound raised
- [Phase 19]: 19-04: sanitizer detector regex requires real report shapes so the FAIL_REGULAR_EXPRESSION text in the json-v1 listing never matches
- [Phase 19]: 19-05: must-fail sanitizer evidence is one recover-mode control build plus a scratch CTest project under ignored build/, never a registered red test or WILL_FAIL
- [Phase 19]: 19-05: the 3.0 s deadline applies only to the self-test's two completing synthetic children; native deadlines and CTest TIMEOUTs unchanged
- [Phase 19]: 19-06: installed_no_native not registered in CTest; sanitize route 15.539 s exceeds the 14.6 s fit bound (D-14)
- [Phase 19]: 19-07: four Phase 15-18 audit records accepted unchanged (no open high threat); only the Phase 7 current-claim sentence was replaced in place
- [Phase 20]: WR-01: native-name rule is a literal frozenset plus extensionless appkit_ shape over every argv basename; --native rejected in all commands; native-test cache asserted OFF
- [Phase 20]: 20-02: white-box classification proxy proven byte-equal to public sweep; public sweep costs about 2 s per profile
- [Phase 20]: 20-03: decoder dispatch is full-constant case rows per high-nibble arm; mutant replaces the unique literal case 0x300cu
- [Phase 20]: 20-03: forms table spells BT/S and BF/S as bt.s and bf.s (objdump mnemonic spelling only)
- [Phase 20]: 20-04: crt0 calls kernel with jsr via literal (assembler refuses bsr to undefined symbol); C symbols carry leading underscore on sh-elf
- [Phase 20]: 20-04: host expectation vectors committed from sanitized host build; script exits 77 when pinned compiler or tool is missing or changed
- [Phase 20]: 20-05: vs_core_read returns zero-extended bytes and keeps the SCSP window special case in the core; sh2.c sign-extends
- [Phase 20]: 20-10: arithmetic right shift built from logical shift plus sign-fill mask; UB probe must halt with report before vectors are trusted
- [Phase 20]: 20-09: gating kept as sh2_form_enabled switch (23 forms) separate from dispatch; illegal-slot rule is outside what the NOP-slot classification sweep can detect
- [Phase 20]: 20-06: profile 6 admits CYCA0L 4444, CYCA0U FFFF, CYCB0L/U FFFF (Result A, primary VDP2 manual re-read); bank B cycle registers writable for profile 6 only; profiles 3-5 keep 44EF/FFFF
- [Phase 20]: 20-07: runner path rule is an exact match of the two headless trees; all five new TIMEOUTs are the 10 s minimum
- [Phase 20]: decoder sign extension uses branchless bounded subtraction; all three call sites mask 8-bit or 12-bit fields
- [Phase 20]: first-failure classification claims are checked against both pinned profile 4 hashes and the supported equality statement; verification does not rerun the sweep
- [Phase 21]: Profile 6 MOVT reads T from canonical SR, with writes constrained by the project's writable SR mask.
- [Phase 21]: The zero values for SR, GBR, VBR, MACH, MACL and PR are explicit software-model defaults, not hardware reset observations.
- [Phase 21]: Manual-derived one-step rows run through the registered fixture-free headless harness with explicit field snapshots and source identities.
- [Phase 21]: Profile 6 masks SR loads and STC SR reads with 0x000003f3 while keeping the other special registers full-width.
- [Phase 21]: Longword special-register forms commit their auto-updated base only after the bounded width-four bus access succeeds.
- [Phase 21]: Commit predecrement and post-increment updates only after the bounded bus access succeeds, using prior snapshots for aliases.
- [Phase 21]: Scale displacements by transfer width with unsigned 32-bit arithmetic and use decoded m for byte/word disp4 bases.
- [Phase 21]: Use the aligned latched target plus two bytes for MOVA in the tested ordinary delay slot while retaining existing MOV.W/L PC-relative slot restrictions.
- [Phase 21]: Profile-6 arithmetic uses defined unsigned operations and sign-bit ordering for overflow and signed comparisons.
- [Phase 21]: Audit literal opcode fields and independently calculated ALU/SR expectations before sanitizer checks.
- [Phase 21]: Leave ISA-02 pending until all Phase 21 instruction coverage is complete.
- [Phase 21]: MAC.W S=1 follows the SH-2-specific operation note: clamp MACL and preserve MACH; no hardware observation is claimed.
- [Phase 21]: Host quotient checks guard nonzero divisors and exclude INT32_MIN/-1 before C division; guest DIV1 follows the documented recurrence.
- [Phase 21]: ISA-02, ISA-04 and ISA-05 remain pending until all Phase 21 plans complete.
- [Phase 21]: Byte RMW uses the serialized core read/write boundary and TAS commits T only after write success.
- [Phase 21]: Coverage counts a form only after its literal case passes expected-result checks; unsupported control forms stay explicit.
- [Phase 21]: Keep the seven historical kernels and their digest records byte-identical while verifying the current kernel through a separate combined set.
- [Phase 21]: Measure current emitted mnemonics through the function return delay slot and exclude literal-pool words.
- [Phase 21]: Keep the existing image, guest-tick, kernel-oracle, headless, and canonical deadlines unchanged.
- [Phase 22]: Branch, exception and RTE behavior is verified; model policy gives not-taken BT/S and BF/S no architectural slot, uses target+2 for PC-relative delay-slot loads, and preserves state on failed exception/RTE access. See [context](phases/22-branches-and-exceptions/22-CONTEXT.md) and [verification](phases/22-branches-and-exceptions/22-VERIFICATION.md).
- [Phase 22]: All 65,536 instruction words and 142 semantic forms are covered; eight compiled-C kernels agree with profile 6. Evidence is software-only and non-canonical; the full sanitizer wrapper still has the separately tracked graphics timeout.
- [Phase 22]: The interrupt seam remains test-injected, with no production source, guest wake path or change to public interrupt availability.
- [Phase 22]: Phase security has zero open threats, and the follow-up code review closed both findings. See [security](phases/22-branches-and-exceptions/22-SECURITY.md) and [review](phases/22-branches-and-exceptions/22-REVIEW.md).
- [Phase 23]: The owner declined native authority on 2026-12-09 after the frozen-source headless checks. The qualification stays headless-only; native/AppKit behavior, Saturn hardware timing and production interrupts remain unobserved. See [verification](phases/23-proof-and-qualification/23-VERIFICATION.md), [review](phases/23-proof-and-qualification/23-REVIEW.md) and [security](phases/23-proof-and-qualification/23-SECURITY.md).
- [Phase 23]: 23-03: the profile-6 probe is an exact argc==2 --profile6-state mode launched only on the no-native route; no copied source or CTest registration was added.
- [Phase 23]: 23-03: the guest branches over a detectable R2 write and every result/snapshot is sentinel-initialized so partial writes and sequential fallthrough fail.
- [Phase 23]: 23-03: the observation is staged and published only after pre/post-build and retained package/executable identities and the overall deadline pass.
- [Phase 23]: 23-03: launch-review residuals are concurrent runs against one build directory (excluded by serial execution) and no mocked-main route test (beyond the plan validator pattern).
- [Phase 23]: 23-05: the throughput observation now records image_sha256; the fix was independently re-reviewed and all frozen-source evidence was rerun
- [Phase 23]: 23-05: qualification is headless-only on source 89aca68; canonical evidence stays bound to v1.3 and native authority is ungranted
- [Phase 23]: 23-05: the focused sanitizer selection is fresh evidence and the Phase 22 aggregate timeout is preserved, not retried
- [Phase 24]: 24-01: Tick 0 is the V-Blank-OUT boundary after line 262; line 0 first; HBlank at line tick 768; VBlank-IN at line 224.
- [Phase 24]: 24-01: Timer 0 clears at V-Blank-OUT, increments at HBlank before the compare, and fires IST bit 3 only at the literal T0C ticks.
- [Phase 24]: 24-01: scu_raster_contract was classified in the headless gate because an unclassified CTest test fails registry_unclassified.
- [Phase 24]: SCU admission lives in src/scu.c; core.c gates on profile 6 and translates the typed fault into set_data_fault.
- [Phase 24]: IMS writes stage pending_ims and commit ims/ist at the next tick, so a refused access mutates nothing.
- [Phase 24]: TVSTAT is a profile-6 word-only read special case in vdp2_access_pointer; a longword read is still refused.
- [Phase 24]: 24-03: vs_scu_accept guards source_index < 4 and clears only that IST bit plus accepted[index]; it is never called by the tick loop.
- [Phase 24]: 24-03: the mask-change clear is pinned through the guest write path in both directions: an enabled bit clears at the next tick, a masked bit is maintained.
- [Phase 24]: 24-03: profile 6 reports interrupts_available 1 for the modeled synthetic sources while hardware_timing_qualified stays 0; production delivery remains Phase 25-26.
- [Phase 24]: 24-03: reset and successful direct load set profile-6 SR to 0xF0 (I=15), leaving profiles 1-5 at zero.
- [Phase 24]: 24-03: W6 removed the stale Phase 22 aggregate by renaming it in the ignored build tree; no tracked file was deleted.
- [Phase 25]: 25-01: vs_scu_select_source scans i=0..3 (level 15-i, vector 0x40+i) and returns the first pending, unmasked source with level > SR; the fixed tie order is the highest level.
- [Phase 25]: 25-01: deliver_profile6_interrupt returns 0 for a waiting CPU and calls vs_scu_accept only on VS_SH2_INTERRUPT_ENTERED, so a failed entry loses no event.
- [Phase 25]: 25-01: the CPU step is guarded by !accepted_tick && fault == NONE while tick increments stay unconditional, giving one tick and zero instructions per accepted tick.
- [Phase 25]: The inhibit rows pre-set cpu->interrupt_inhibit_next = 1 before the first advance so the pending HBlank-IN source is refused on the form-execution tick; otherwise it is accepted on tick 0 and the slot/form asserts are unreachable.
- [Phase 25]: Inhibit rows drive the production vs_instance_advance loop with direct IST setup (no real-event walk) and no production change: the existing eligibility gate refuses when interrupt_inhibit_next is set.
- [Phase 25]: Acceptance costs one tick and zero instructions; the accepted IST bit alone clears so a simultaneous source survives, and the cleared bit prevents re-entry after RTE restores SR.
- [Phase 26]: 26-01: vs_scu_wakeable_level returns the highest level (12-15) of a source pending now or able to occur later this frame, unmasked and above SR I3-I0; 0 means terminal, so mask 15 never wakes.
- [Phase 26]: 26-01: reachability is phase-scoped — VBlank-IN before 229376, VBlank-OUT always at the closing boundary, HBlank-IN while remaining > 0 (last at 269056), Timer 0 while TENB and T0C is 0 or counter < T0C <= counter + remaining.
- [Phase 26]: 26-01: terminal_waiting keeps its signature; profile 6 passes the wakeable level at both call sites, profiles 1-5 and the shared diagnostic keep 0, so no non-profile-6 SCU is read.
- [Phase 26-wake-and-terminal-policy]: vs_sh2_enter_interrupt keeps its waiting refusal via a shared helper with allow_waiting=0; vs_sh2_wake_interrupt passes 1 and clears waiting_for_interrupt only on VS_SH2_INTERRUPT_ENTERED
- [Phase 26-wake-and-terminal-policy]: deliver_profile6_interrupt selects a pending source then branches to the wake variant for a waiting CPU; vs_scu_accept runs only on ENTERED
- [Phase 26-wake-and-terminal-policy]: sleep_ticks increments only when was_waiting && !accepted_tick, so the SLEEP tick and the wake entry tick are excluded and consumed = instruction + accepted entry + sleep
- [Phase 26]: PART-01 is pinned by scu_partition_case comparing cumulative CPU/WorkRAM/SCU/total/stop state across schedules 1/17/211/997/4096 with forced event/entry/RTE/post-LDC/branch/slot cuts, plus a full-frame 997/4096 sub-case that stops WAITING at the same tick.
- [Phase 26]: The partition case reuses the 26-02 scu_make_sleep_instance helper (VBR 0x06000000) because the plan's VBR 0x06002000 puts vector 0x42's slot at the asserted handler PC 0x06002108.
- [Phase 27]: 27-01: original assembly guest proves GAME-01 with 526 HBlanks, 2 VBlank-OUT and 2 Timer 0 through the public C contract in <=4096-tick chunks; the runner fragment is 103186 ticks.
- [Phase 27]: 27-01: raised[VBlank-OUT] is 3 while accepted is 2 because the tick-0 VBlank-OUT is dropped by the staged IMS write; both are pinned.
- [Phase 27]: 27-01: Timer 0 is accepted at tick 103178, not 103169, because the HBlank handler runs at SR level 13 and masks level 12 until RTE; fragment N=103186.
- [Phase 27]: Named source policy is the single enum value VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER = 0, set for profile 6 only; no new stop reason or status.
- [Phase 27]: The additive compiled-C guest is bounded by the 65536 B direct-load cap; a build/run failure records skipped-additive while a counter mismatch fails, so the assembly proof stays required.
- [Phase 27]: The installed interrupt guest uses benign RTE vectors for Timer 0 and derives sleep_ticks as 768 - (13 + 1) = 754; profile6_state and its expected function stay untouched.
- [Phase 27]: QUAL-02: the twelve-mutant ladder is a copy-tree harness; the scratch tree mirrors tests/src/include so the contract's textual includes resolve to the copy and the real src/*.c is never compiled in place.
- [Phase 27]: Row 6 reads the frame-scoped later term through a never-true comparison because the literal deletion trips -Wunused-but-set-variable under -Werror; row 4 keeps sh2_is_interrupt_inhibit_form called and forces both branches to 0.
- [Phase 27]: profile6_mutant_contract TIMEOUT is 30 s: 3x the slowest recorded full serial harness run (9.9 s sanitized, 4.4 s plain), rounded up to 5 s; no existing bound raised.
- [Phase 27]: Headless count deliberately 44->46: both Phase 27 tests named in REQUIRED/HEADLESS (never NATIVE), invariant 46, README prose matched.
- [Phase 27]: W4 bound like the profile6 proof report: headless requires and digests build/<mode>/sh2-kernel-oracle/oracle-coverage.json.
- [Phase 27]: Copied installed consumer compacted (identical comment-stripped token stream) to restore 40000-byte headroom without raising the 262144 cap.
- [Phase 27]: Registry-listing bound normalizes the repository root; the 60000 bound is unchanged and now measures content, not sanitize path length.

### Blockers
None

## Operator Next Steps


- Start the next milestone with /gsd-new-milestone
