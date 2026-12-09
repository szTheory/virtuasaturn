---
phase: 26-wake-and-terminal-policy
verified: 2026-12-09T10:17:13Z
status: passed
score: 6/6 must-haves verified
covered_files:
  - ".planning/phases/26-wake-and-terminal-policy/26-01-PLAN.md"
  - ".planning/phases/26-wake-and-terminal-policy/26-01-SUMMARY.md"
  - ".planning/phases/26-wake-and-terminal-policy/26-02-PLAN.md"
  - ".planning/phases/26-wake-and-terminal-policy/26-02-SUMMARY.md"
  - ".planning/phases/26-wake-and-terminal-policy/26-03-PLAN.md"
  - ".planning/phases/26-wake-and-terminal-policy/26-03-SUMMARY.md"
  - "docs/api-contract.md"
  - "docs/qualification.md"
  - "include/virtuasaturn/core.h"
  - "src/core.c"
  - "src/scu.c"
  - "src/scu.h"
  - "src/sh2.c"
  - "src/sh2.h"
  - "tests/scu_raster_contract.c"
covered_digest: "v4:sha256:62c2c9821c07c0f3fd8714b8738efd45382a9d9fa8a672f85d02245292226e64"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: null
  previous_score: null
  gaps_closed: []
  gaps_remaining: []
  regressions: []
---

# Phase 26: Wake and terminal policy Verification Report

**Phase Goal:** SLEEP becomes a defined terminal-or-waking wait: a guest that cannot see any future source above the mask sleeps terminally, one that can wakes at the next source with the correct saved PC, and the whole tick loop is partition-invariant across chunked schedules.
**Verified:** 2026-12-09T10:17:13Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| #   | Truth   | Status     | Evidence       |
| --- | ------- | ---------- | -------------- |
| 1   | `vs_scu_wakeable_level` returns 0 at SR mask 15 and otherwise the highest level (12-15) of a source pending now or able to occur later this frame above the mask; a masked or at-or-below-SR source and an unreachable/disabled Timer 0 do not wake | ✓ VERIFIED | `src/scu.c:178` implements the frame-scoped predicate over `ims/ist/t0c/t1md/timer0_counter/last_line/last_tick_in_line`; `scu_wakeable_predicate_case` (`tests/scu_raster_contract.c:1109`) pins phases 0/768/229376/229377/269056/269057/269311 at masks 0 and 15 plus masked-source, pending-now, TENB=0, T0C 0/1/263/264 and late-frame VBlank-OUT-only rows. Passed in ctest. |
| 2   | The `terminal_waiting` change lands behind the mid-phase gate: profiles 1-5 digests byte-identical and existing profile-6 sleep tests still terminal; full headless gate green at 44 | ✓ VERIFIED | `./scripts/check.sh --headless` reported `status: pass`, 44/44 headless tests run, 0 failed, 0 skipped (`build/headless/headless-evidence.json`). Digest contracts (`original_graphics_game_contract`, `original_audio_game_contract`, `graphics_legacy_game`, `direct_load_assembled`) and profile-6 sleep tests (`profile6_contract`, `profile6_runner_contract`, `sh2_noncontrol_contract`) all passed. |
| 3   | A sleeping profile-6 CPU with mask 0 wakes at the next source through the production loop: entry costs one tick/zero instructions, `waiting_for_interrupt` is cleared, and the saved PC is the instruction after SLEEP | ✓ VERIFIED | `deliver_profile6_interrupt` (`src/core.c:1756`) branches a waiting CPU to `vs_sh2_wake_interrupt`; `vs_sh2_wake_interrupt` (`src/sh2.c:474`) clears waiting only on `VS_SH2_INTERRUPT_ENTERED`. `scu_sleep_wake_case` (`tests/scu_raster_contract.c:1222`) drives `vs_instance_advance`: wake at tick 768, `consumed_instructions == 0`, `waiting_for_interrupt == 0`, saved word at SP `0x06004002` (SLEEP+2), HBlank IST cleared. Passed in ctest. |
| 4   | `sleep_ticks` counts only ticks spent waiting, giving the disjoint invariant consumed = instruction + accepted entry + sleep; mask 15, all-masked IMS, TENB=0 and T0C=264 stay terminal | ✓ VERIFIED | `was_waiting` captured before delivery/CPU step; `sleep_ticks` incremented only when `was_waiting && !accepted_tick` (`src/core.c`). `scu_terminal_sleep_case`, `scu_timer0_wake_case`, `scu_budget_sleep_case` (`tests/scu_raster_contract.c:1290,1341,1419`) assert terminality, the disjoint invariant, and `BUDGET_EXHAUSTED` with 99 sleep ticks. Passed in ctest. |
| 5   | Schedules of 1/17/211/997/4096 ticks with forced cuts at event/branch-slot/post-LDC/entry/sleep/RTE produce identical CPU, RAM, IST, IMS, T0C, counter, count and stop state, plus an identical stop reason for the full-frame sub-case | ✓ VERIFIED | `scu_partition_case` (`tests/scu_raster_contract.c:1548`) drives the sleep/wake guest with forced boundaries at every cut and compares whole-`vs_cpu` memcmp, FNV-1a WorkRAM hash, field-by-field SCU state, totals and stop/fault state; full-frame 997/4096 sub-case stops `WAITING_FOR_INTERRUPT` at exact tick 269066. Passed in ctest. |
| 6   | `docs/api-contract.md` and `docs/qualification.md` state the modeled Phase 26 wake/terminal policy and narrow the Unobserved bullets; headless gate stays green at 44 with byte-identical profiles-1-5 digests and profile-6 exception words | ✓ VERIFIED | `docs/api-contract.md:974` "Profile 6 SLEEP wake and terminal policy (Phase 26)" and `docs/qualification.md:1881` "Phase 26 wake and terminal policy delta" present; required label "These are software-model rules, not Saturn timing or hardware observations." preserved (whitespace-normalized, `docs/api-contract.md:853`); Unobserved bullets narrowed at `docs/qualification.md:1707,1809`; `qualification_evidence_contract` passed. |

**Score:** 6/6 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected    | Status | Details |
| -------- | ----------- | ------ | ------- |
| `src/scu.c` | Frame-scoped wake predicate | ✓ VERIFIED | `vs_scu_wakeable_level` present, pure read, NULL-checks; called from `src/core.c:1812,1857`. |
| `src/scu.h` | Predicate declaration | ✓ VERIFIED | `uint32_t vs_scu_wakeable_level(const vs_scu *s, uint32_t sr_level);` at line 70. |
| `src/core.c` | Wakeable plumbing, wake branch, sleep accounting | ✓ VERIFIED | `wakeable` computed under `is_sh2_profile`; both `terminal_waiting` calls pass it; `deliver_profile6_interrupt` wake branch; `was_waiting`/`sleep_ticks`. |
| `src/sh2.c` | Shared entry helper + wake variant | ✓ VERIFIED | `sh2_enter_interrupt_common(..., allow_waiting)` and `vs_sh2_wake_interrupt`; `vs_sh2_enter_interrupt` unchanged refusal. |
| `src/sh2.h` | Wake variant declaration | ✓ VERIFIED | `vs_sh2_wake_interrupt` declared at line 66. |
| `include/virtuasaturn/core.h` | Updated `sleep_ticks`/`accepted`/enum comments | ✓ VERIFIED | `sleep_ticks /* ticks spent waiting */`, `accepted /* accepted per source (Phase 25+) */`, profile-6 enum comment reflects available interrupts. |
| `tests/scu_raster_contract.c` | Six new cases, registered from `main` | ✓ VERIFIED | `scu_wakeable_predicate_case`, `scu_sleep_wake_case`, `scu_terminal_sleep_case`, `scu_timer0_wake_case`, `scu_budget_sleep_case`, `scu_partition_case` all registered (`main`, lines 1669-1674); no new CTest. |
| `docs/api-contract.md` | Phase 26 policy subsection | ✓ VERIFIED | Present at line 974 with model-policy qualifier; deferral sentences updated. |
| `docs/qualification.md` | Phase 26 delta + narrowed Unobserved | ✓ VERIFIED | Delta at line 1881; Unobserved bullets narrowed to hardware SLEEP behavior/latency and Phase 27. |

### Key Link Verification

| From | To  | Via | Status | Details |
| ---- | --- | --- | ------ | ------- |
| `src/core.c` | `src/sh2.c` | `deliver_profile6_interrupt` branches waiting → `vs_sh2_wake_interrupt`, non-waiting → `vs_sh2_enter_interrupt`; waiting cleared only on `ENTERED` | WIRED | Confirmed in source and by the key-link verb (`verified: true`). |
| `src/core.c` | `src/scu.c` | Both `terminal_waiting` call sites pass the wakeable level for profile 6 and 0 for profiles 1-5 | WIRED | `src/core.c:1812` (pre-loop) and `:1857` (per tick); calls at `:1823` and `:1885`; profiles 1-5 literal 0. Self-referential link not detected by the heuristic verb; verified manually. |
| `src/core.c` | `src/core.c` | `was_waiting` captured before delivery/CPU step; `sleep_ticks` increments on `was_waiting && !accepted_tick` | WIRED | Confirmed in the tick loop; `is_sh2_profile`-gated. |
| `tests/scu_raster_contract.c` | `src/core.c` | `scu_partition_case` drives `vs_instance_advance` in varying chunks and compares cumulative state | WIRED | Confirmed by the key-link verb (`verified: true`). |
| `src/scu.c` | `src/scu.c` | Predicate reads only `ims/ist/t0c/t1md/timer0_counter/last_line/last_tick_in_line` | WIRED | Confirmed by reading the function; no other state read, no mutation. |
| `docs/api-contract.md` | `docs/api-contract.md` | Required verbatim software-model label preserved; no unsupported hardware claim | WIRED | Label present (whitespace-normalized); `qualification_evidence_contract` hardware-boundary scan passes. |

### Data-Flow Trace (Level 4)

Not applicable. This phase adds deterministic emulator-core state-machine logic (predicate, interrupt entry, tick accounting); no rendered dynamic UI data is produced.

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Wake predicate table, wake entry, terminal/timer/budget, partition invariance | `ctest --test-dir build/headless -R '^scu_raster_contract$'` | Passed (0.05 s) | ✓ PASS |
| Pinned seam waiting-refusal unchanged | `ctest --test-dir build/headless -R '^sh2_noncontrol_contract$'` | Passed (0.03 s) | ✓ PASS |
| Existing profile-6 sleep contracts terminal | `ctest ... -R '^(profile6_contract|profile6_runner_contract)$'` | Passed (0.01 s / 0.08 s) | ✓ PASS |
| Full preservation gate (44 headless tests, digests byte-identical) | `./scripts/check.sh --headless` | `status: pass`; 44 run, 0 failed, 0 skipped | ✓ PASS |

### Probe Execution

No probes are declared or implied by this phase (no `scripts/*/tests/probe-*.sh` and no probe references in PLAN/SUMMARY). Step 7c: SKIPPED.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ---------- | ----------- | ------ | -------- |
| INT-03 | 26-01, 26-02 | Wake predicate returns highest pending-or-future level above the mask; mask 15 → 0/terminal; mask 0 → raster advances and CPU wakes at next source; saved PC after SLEEP; masked source does not wake | ✓ SATISFIED | Predicate (`src/scu.c`), wake entry (`src/sh2.c`), delivery (`src/core.c`), `sleep_ticks`; proven by `scu_wakeable_predicate_case`, `scu_sleep_wake_case`, `scu_terminal_sleep_case`, `scu_timer0_wake_case`, `scu_budget_sleep_case`. REQUIREMENTS.md marks INT-03 complete. |
| PART-01 | 26-03 | Schedules of 1/17/211/997/4096 ticks with cuts at event, branch/slot, post-LDC, entry, sleep and RTE produce identical CPU, RAM, IST, IMS, T0C, counter, count and stop state | ✓ SATISFIED | `scu_partition_case` compares cumulative CPU/RAM/SCU/total/stop state across five schedules plus the full-frame sub-case. REQUIREMENTS.md marks PART-01 complete. |

No orphaned requirements: REQUIREMENTS.md maps only INT-03 and PART-01 to Phase 26, and both are claimed by the plans.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| — | — | No `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/`PLACEHOLDER` debt markers, empty implementations or hollow data in any of the nine phase-modified files | — | None |

Code-review findings WR-01..WR-03 and IN-01..IN-03 were all dispositioned `fixed` (`26-REVIEW-DISPOSITION.md`) and independently confirmed in the code: stale enum/`accepted` comments updated, T0C 0/263 predicate rows added, dead `hblanks_done` clamp replaced with an invariant comment, qualification bullet reworded to source-verified, and the exact 269066 terminal tick asserted.

### Decision Coverage

No trackable decisions in CONTEXT.md (gate returned `skipped: true`, `reason: "no trackable decisions"`).

### Human Verification Required

N/A — infrastructure/foundation phase (deterministic emulator core) with no user-facing elements, and no truth is `PRESENT_BEHAVIOR_UNVERIFIED` or abstained; every behavior-dependent truth has a passing behavioral test.

### Gaps Summary

No gaps. All six must-have truths are verified by passing behavioral tests or the full headless gate; all nine artifacts exist, are substantive and wired; both requirement IDs are satisfied. No deferred items and no advisory findings.

---

_Verified: 2026-12-09T10:17:13Z_
_Verifier: Claude (gsd-verifier)_
