---
phase: 16-scsp-pcm-slot-engine
plan: 01
subsystem: audio
tags: [scsp, sh2, guest-faults, sound-ram, c17, headless]

requires:
  - phase: 15-audio-profile-stream-seam-and-oracle-provenance
    provides: profile 5, the vs_scsp frame clock and FIFO, the drain API and the NOT_READY preflight
provides:
  - four appended guest fault kinds (13-16) and their headless names
  - the profile-5 SCSP access seam (sound RAM, raw slot register file, init gate, KYONEX start/latch, total renderer)
  - core.c data-path hooks (store, load, host read, SNDON) and the profile-5-only SCSP reset
  - tests/audio_access_contract.c and the audio_access_contract CTest
affects: [16-02, 16-03, 16-05, 16-07, phase-17]

actuals:
  tokens: 14697
  tasks: 2
  commits: 2
plan_head_before: 4c24af7289cceb52f99460b7443f6bb7b1338b56
plan_head_after: 059b9ccf200e0a6a0c00fdf0caa5fce25d62d21e

tech-stack:
  added: []
  patterns:
    - "scsp_classify: one function applies literal fault-table rows 3-7 to both stores and loads"
    - "value-returning vs_scsp_read16 feeds the load path through a 2-byte big-endian scratch word"
    - "refused KYONEX restores the staged +00 word, so the store commits nothing"

key-files:
  created:
    - tests/audio_access_contract.c
  modified:
    - include/virtuasaturn/core.h
    - src/headless.c
    - src/scsp.h
    - src/scsp.c
    - src/core.c
    - tests/execution_overflow.c
    - CMakeLists.txt

key-decisions:
  - "KYONEX memory-safety subset checks each slot it would start in offset order: +02 (odd 16-bit SA), +04 (LSA >= LEA with LPCTL=1), +06 (LEA 0 or SA + LEA*bytes > 0x80000); lowest slot wins"
  - "The host view reads holes, +400 and the unmodeled common words as 0; zero-length reads at a window end are admitted (window_valid semantics)"
  - "The renderer checks the unreachable full-FIFO guard before touching slot state, so a refused push also leaves positions unadvanced"
  - "ENDED keyed slots stay ENDED on KYONEX (only IDLE slots start), consistent with 16-CONTEXT D-07"

patterns-established:
  - "Test guests in audio_access_contract.c use store/fetch/pad/program_slot helpers and the expect_fault runner (pre-access snapshot, sticky fault, frames == floor(ticks/512))"
  - "Slots in tests carry the EG stub (+08=0x001F, +0A=0x3C1F) and valid +16 so Plan 03's full validator does not change their results"

requirements-completed: [AUD-04, AUD-05]

coverage:
  - id: D1
    description: "Fault kinds AUDIO_ACCESS_WIDTH=13, AUDIO_UNADMITTED=14, AUDIO_UNINITIALIZED=15, AUDIO_UNSUPPORTED=16 appended and named in headless.c"
    requirement: AUD-04
    verification:
      - kind: unit
        ref: "tests/audio_access_contract.c#fault_ordinals"
        status: pass
    human_judgment: false
  - id: D2
    description: "Tracer guest initializes, stores two samples, keys slot 0 with one KYONEX and drains 8 frames alternating 0x1234/0x5678 from frame 0; pre-init store faults AUDIO_UNINITIALIZED"
    requirement: AUD-05
    verification:
      - kind: integration
        ref: "tests/audio_access_contract.c#tracer_keyon"
        status: pass
    human_judgment: false
  - id: D3
    description: "Literal fault table rows 1-7 (31 programs) with kind, pc, opcode, address, stickiness, frame count and unchanged host view"
    requirement: AUD-04
    verification:
      - kind: integration
        ref: "tests/audio_access_contract.c#fault_table"
        status: pass
    human_judgment: false
  - id: D4
    description: "Write-only read-back (+400 and KYONEX read 0), raw slot and RAM words, low-16-bit word stores"
    requirement: AUD-04
    verification:
      - kind: integration
        ref: "tests/audio_access_contract.c#read_back"
        status: pass
    human_judgment: false
  - id: D5
    description: "Profile-5 host reads of sound RAM and the guest-view register file; window-crossing spans refused; profile 4 unchanged"
    requirement: AUD-04
    verification:
      - kind: integration
        ref: "tests/audio_access_contract.c#host_read"
        status: pass
    human_judgment: false
  - id: D6
    description: "SNDON/SNDOFF COMREG stores fault AUDIO_UNSUPPORTED at 0x2010001F on profile 5; profile 4 keeps DATA_RANGE"
    requirement: AUD-04
    verification:
      - kind: integration
        ref: "tests/audio_access_contract.c#sndon"
        status: pass
    human_judgment: false
  - id: D7
    description: "Reset and reload clear sound RAM, registers, slot state and FIFO; guest read after either faults AUDIO_UNINITIALIZED"
    requirement: AUD-04
    verification:
      - kind: integration
        ref: "tests/audio_access_contract.c#stale_state"
        status: pass
    human_judgment: false
  - id: D8
    description: "KYONEX memory-safety refusal names the offending word, commits nothing (including the staged +00 word); exact-bound spans admitted"
    requirement: AUD-04
    verification:
      - kind: integration
        ref: "tests/audio_access_contract.c#kyonex_refusal"
        status: pass
    human_judgment: false
  - id: D9
    description: "No stack-resident instance copy; textual-include tests and audio_access_contract pass under ASan/UBSan"
    requirement: AUD-04
    verification:
      - kind: other
        ref: "ctest --test-dir build/audio-headless-san -R '^(audio_access_contract|execution_overflow|graphics_work_overflow|smpc_contract)$'"
        status: pass
    human_judgment: false

duration: 18min
completed: 2026-11-24
status: complete
---

# Phase 16 Plan 01: SCSP Access Path Summary

**Profile-5 guests now reach 512 KiB sound RAM and the slot register words through MOV.W. A single KYONEX starts slot 0, and the drained frames equal the hand-written sample sequence. Every other access stops with a typed fault (kinds 13-16, appended after GRAPHICS_LIMIT) at the accessed address, in the order of the literal table, and the faulting instruction commits nothing.**

## Performance

- **Duration:** 18 min (2026-11-24T02:32:44Z to 2026-11-24T02:50:31Z)
- **Tasks:** 2 | **Files:** 8 (1 created, 7 modified)

## Instance size

Measured with a scratch program outside the repository that includes src/core.c and src/scsp.c textually (Apple clang, default flags):

sizeof(vs_instance) before: 2804528
sizeof(vs_instance) after: 3330616
sizeof(vs_scsp) before: 1040
sizeof(vs_scsp) after: 527128

The growth is 526,088 bytes: RAM 524,288, slot_reg 768, initialized/mvol 8, slot state 1,024. Both former stack snapshots in tests/execution_overflow.c (`test_shared_preflight`, `test_media_counter_limits`) are now heap copies. They are NULL-checked and freed on every path, and every assertion is unchanged.

## Accomplishments
- core.h appends AUDIO_ACCESS_WIDTH/UNADMITTED/UNINITIALIZED/UNSUPPORTED (13-16), and headless.c names them in the exhaustive switch.
- scsp.c/.h:
  - window macros, sound RAM, `slot_reg[32][12]`, the init gate and `mvol`;
  - per-slot IDLE/PLAYING/ENDED state latched at KYONEX;
  - `vs_scsp_in_window`, `vs_scsp_write16`, `vs_scsp_read16` and `vs_scsp_peek`;
  - a total renderer at the 512th tick. It has no fault path, masks every RAM index with 0x7FFFF, wraps loops modularly and clamps once.
- core.c:
  - `graphics_access_fault` is renamed `data_access_fault`, with `data_fault_address` and `set_data_fault`. Graphics refusals pass their own address, so their reports are unchanged.
  - The store hook and SNDON check sit at the top of the direct-load block. The load hook runs before `data_pointer`.
  - `vs_instance_read_memory` serves both windows on profile 5.
  - `vs_scsp_reset` runs only for profile 5.
- The `audio_access_contract` CTest (TIMEOUT 10, no FIXTURES) has 8 TAP cases: fault_ordinals, tracer_keyon, fault_table, read_back, host_read, sndon, stale_state and kyonex_refusal.

## Task Commits

1. **Task 1: Tracer (fault kinds, SCSP state, KYONEX, renderer, write hook, heap snapshots)** - `80d30cc` (feat)
2. **Task 2: Literal fault table, read hook, host read, SNDON, gated reset, stale-state control** - `059b9cc` (feat)

## TDD evidence (test-first, one commit per task as instructed)

- **Task 1 RED:** the new test failed to compile against HEAD (`use of undeclared identifier 'VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH'` and three more). A scratch build mapped the four names to 13-16 and linked the HEAD library. In that build `tracer_keyon` failed on its planned assertion: `tracer stop 3 kind 4 pc 06004004 address 25b00400 ticks 3`, so the init store was DATA_RANGE at HEAD. **Semantic assessment:** the target case failed on the planned behavior, not on setup. GREEN: 2/2.
- **Task 2 RED:** against the Task 1 core, cases 3-7 failed: `not ok` for fault_table, read_back, host_read, sndon and stale_state. A scratch run with host snapshots stubbed showed the row-level reasons. Rows 3, 4, 6 and 7, the loads and SNDON reported kind 4 (DATA_RANGE). Row 4's store hole reported 15, because Task 1 checked the init gate before holes. Rows 1-2 and the pre-init stores already passed. **Semantic assessment:** each failure matches behavior that Task 2 had not yet implemented. GREEN: 7/7, then 8/8 with kyonex_refusal.
- **Mutation spot-checks** (scratch copies, not committed). Each mutation was caught by the named case:
  - reset not called: tracer_keyon and stale_state
  - holes checked after the init gate: fault_table
  - KYONEX bit stored: read_back, host_read and stale_state
  - SNDON check removed: sndon
  - MVOL readable: read_back and host_read
  - wrong fault address: four cases
  - staged +00 word not restored: kyonex_refusal
  - range check removed: kyonex_refusal
  - slots validated in descending order: kyonex_refusal

## Verification (observed)

- Task 1 `<automated>`: configure and build OK. `-N` listed 5 tests and the run passed 5/5. `audio_profile_contract_tests` printed `audio_profile_contract: PASS`. The tracer feedback gate (auto mode) re-ran this command, it passed, and Task 2 followed.
- Task 2 `<automated>`: build OK. `-N` listed 7 tests and the run passed 7/7 in 0.31 s. `audio_profile_contract: PASS`.
- **Sanitizer subset (plan gate, W6):** `build/audio-headless-san` has `VS_ENABLE_SANITIZERS=ON`. `-N` listed 4 tests and the run passed 4/4. No `ERROR: AddressSanitizer`, `stack-overflow` or `runtime error:` lines appeared.
  - Final run: configure, incremental build and both ctest calls took **1.56 s wall** (`/usr/bin/time -p`). The ctest stage took 0.79 s.
  - The first run, which rebuilt the Task 2 sources, took 3.28 s wall.
- Full headless selection (extra; `-N` lists 27 tests with no installed_/original_game_contract/appkit_ name): 27/27 in 7.77-9.17 s.
  - An earlier 14.50 s run was traced to host variance. Alternating runs of the two slowest tests against a scratch baseline build at 4c24af7 gave matching times: headless_interaction_record 1.82-2.44 s and original_graphics_game_contract 2.39-3.00 s on both.
- Acceptance greps:
  - core.h `VS_GUEST_FAULT_AUDIO_` 4; headless.c names 4
  - `graphics_access_fault` 0; `data_access_fault` 5
  - `vs_instance before;` 0
  - `vs_scsp_write16` in core.c 1; `vs_scsp_read16` 1; `vs_scsp_peek` 1; `is_audio_profile` 15
  - unprefixed scsp.c statics 0; FIXTURES near the new test 0
  - build_sh2_tracer.py 63088 bytes; `git diff --quiet 2af5861 -- scripts/build_sh2_tracer.py src/host` exit 0
  - REQUIREMENTS.md untouched

## Decisions Made
See key-decisions. Every refusal comes from one classifier. The design choices beyond the plan text are:
- the order of the KYONEX memory-safety subset;
- the host view reading holes and common words as 0;
- the renderer's full-FIFO guard coming before any slot update.

## Deviations from Plan

**1. [Rule 3 - Blocking] `fetch` helper moved from Task 1 to Task 2**
- **Found during:** Task 1 build.
- **Issue:** Task 1 has no load case, so `-Werror` rejected an unused static `fetch`.
- **Fix:** `fetch` landed with its first use in Task 2.
- **Files:** tests/audio_access_contract.c. **Commit:** 059b9cc.

**2. [Rule 2 - Missing critical verification] Added the `kyonex_refusal` case (8th TAP case)**
- **Found during:** Task 2.
- **Issue:** the threat register mitigates T-16-02 and T-16-03 through the KYONEX memory-safety refusal and its no-commit restore, but no planned case exercised them.
- **Fix:** five single-slot offenders (+02, +04, +06 LEA 0, +06 16-bit span, +06 8-bit span), one two-slot ascending-order case, and admitted exact-bound controls for both sample widths. The test slots use valid EG-stub words, so Plan 03's full validator should leave the results unchanged.
- **Files:** tests/audio_access_contract.c. **Commit:** 059b9cc.

**3. [Plan-conformant interim] Task 1 returned DATA_RANGE for window accesses it did not yet type**
- These were byte and long accesses, holes, common words and other +400 values. Task 1 also checked the init gate before holes. Task 2 replaced both with the literal order. This followed the plan's staging and is recorded so the Task 1 commit is not read as final behavior.

**Total deviations:** 2 auto-fixed (1 blocking, 1 missing verification) and 1 interim note. **Impact:** test-only additions; no assertion was weakened, no bound was raised and no expectation was edited to fit core output.

## Issues Encountered
- A scratch mutation script first wrote its binaries onto same-named directories and failed to link. Distinct binary names fixed it; it is scratch only.
- A scratch baseline tree at 4c24af7 failed `headless_tracer_record` because of its relocated source path. That tree was used only to compare timings, and nothing in the repository is affected.

## Known Stubs
None introduced. `vs_scsp_busy` still returns 0 by design until Plan 03 (its Phase 15 comment says so). The core.h drain comment "idle zeros until slot playback exists" is owned by Plan 03 (16-03 read_first) and the api-contract.md wording by Plan 07.

## User Setup Required
None.

## Next Phase Readiness
- Plan 02 (wave 1, docs and runner) shares no files with this plan.
- Plan 03 can grow `scsp_unsafe_word`/`scsp_kyonex` into the full validator, add gains, pitch and key-off to `vs_scsp_slot` and `scsp_render`, and add engine cases using `store`/`fetch`/`pad`/`program_slot`/`expect_fault`. Under Plan 03 gain rules the tracer's slot (DISDL 7, centre, TL 0) keeps unity gain.
- New statics in scsp.c must stay `scsp_`-prefixed. Test helpers in audio_access_contract.c are public-API only, so they cannot collide with core statics.

## Self-Check: PASSED
- Files: tests/audio_access_contract.c, src/scsp.c, src/scsp.h, src/core.c, include/virtuasaturn/core.h, src/headless.c, tests/execution_overflow.c and CMakeLists.txt all exist.
- Commits 80d30cc and 059b9cc are ancestors of HEAD. `git rev-list --count 4c24af7..059b9cc` = 2.
- Every Task 1 and Task 2 acceptance criterion was re-run after the final code. The SUMMARY `sizeof(vs_instance)` grep prints 2.

---
*Phase: 16-scsp-pcm-slot-engine*
*Completed: 2026-11-24*
