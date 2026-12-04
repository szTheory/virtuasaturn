---
phase: 20-cpu-seam-and-oracles
plan: 09
subsystem: cpu-execution
tags: [CPU-01, CPU-02, sh2, decode-and-switch, classification-equality]
requires: [20-01, 20-03, 20-05]
provides:
  - vs_sh2_step decodes with vs_sh2_decode and dispatches with a switch on the decoded form
  - sh2_form_enabled, sh2_is_direct_control, sh2_is_unsupported_control in src/sh2.c
  - src/sh2_decode.c in the library source list and in the five textual-include translation units
  - the four sh2 source names in the check.py evidence list, installed-consumer source identities and audio-oracle reference list
affects: [20-07, 20-08]
tech-stack:
  added: []
  patterns: [form-gating switch separated from the dispatch switch, white-box mutation control]
key-files:
  modified:
    - src/sh2.c
    - CMakeLists.txt
    - tests/execution_overflow.c
    - tests/graphics_work_overflow.c
    - tests/audio_fault_contract.c
    - tests/smpc_contract.c
    - tests/cpu_classify_sweep.c
    - scripts/check.py
    - tests/installed_consumer.py
    - tests/audio_profile_contract_runner.py
key-decisions:
  - "Gating is its own switch (sh2_form_enabled) evaluated after the illegal-slot and unsupported checks and before dispatch, which keeps the old check order and puts every non-listed form into UNKNOWN_OPCODE"
  - "The decoded imm and disp fields replace the mask arithmetic; the old sign_extend_disp12 helper is gone because the decoder returns the sign-extended 12-bit displacement"
requirements-addressed: [CPU-01, CPU-02]
status: complete
commits: 2
plan_head_before: 2b13e3e
plan_head_after: fcb491b9150c3046c32db92eef075115ee5fa3e3
actuals:
  tokens: 14000
  tasks: 3
  commits: 2
---

# Phase 20 Plan 09: Decode-and-switch execution Summary

SH-2 execution now goes through the pure decoder and a switch on the decoded form, with the 23-form gating table preserved; public and white-box classification of all 65,536 words and the QUAL-01 output digests are identical to the pre-change records for profiles 1-5.

Launch or selection change: no (data edits to source lists only). No `add_test`, no selection, mode, deadline or launch edit; check.py, installed_consumer.py and CTest were not executed beyond the pure forms the plan names.

## What changed

- `src/sh2.c`: `vs_sh2_decode(opcode)` then one `switch (insn.form)`; no computed goto, no mask chain (`grep -c 'goto \*'` and `grep -c 'opcode & UINT16_C'` both print 0), no table. Order preserved: fetch alignment, fetch range, illegal-slot, unsupported, form gating (UNKNOWN_OPCODE), execution, delay-slot completion.
- `sh2_form_enabled` lists exactly 23 enabled forms: 7 on every profile (MOV #imm, MOV Rm,Rn, ADD #imm, MOV.L Rm,@Rn, MOV.L @Rm,Rn, NOP, SLEEP), 2 more on shared and direct-load (MOV.W @Rm,Rn, MOV.L @(disp,PC)), 14 on direct-load only (ADD Rm,Rn, CMP/EQ, CMP/GE, TST #imm, BT, BF, BRA, BSR, JSR, RTS, MOV.B store, MOV.W store, MOV.B load, MOV.W @(disp,PC)).
- `CMakeLists.txt` library line reads `add_library(virtuasaturn STATIC src/core.c src/scsp.c src/sh2.c src/sh2_decode.c)`; `#include "../src/sh2_decode.c"` precedes the sh2.c include in the five textual-include units (header guard prints 1; build under -Werror passes).
- Source lists: `scripts/check.py` `files`, `tests/installed_consumer.py` `source_identities` (COPY_MANIFEST untouched), and `ORACLE_REFERENCES` in `tests/audio_profile_contract_runner.py` gain the sh2 names.

## Evidence

CPU-02 is proven in two layers: the decoder agrees with the pinned objdump for all 65,536 words (plan 20-03, decoder level), and this plan shows execution through that decoder preserves every profile 1-5 result. The execution gating is the 23-form switch, not a decoder claim.

| Profile | Digest (white-box and public, equal to the committed record) |
| ------- | ------------------------------------------------------------ |
| 1 | 0d58ee2004dce1a3d172faeeacb8114107f87afa8c20ab7351e104352604395c |
| 2 | be03c4236a6f4bd5f98269dd4131af4463f1fffed3392565d7a5def2e80e47e8 |
| 3 | 220ac6406cf0e690bae1ff6fbbf346cd2957b7ef49fa1c02f5fc503bf74cf76d |
| 4 | a721588e846f5c6abbd4fca66cd8838acf383136ab5dc762a67fe6ab44b5f0ff |
| 5 | 0352a542217f2abb6569f713c4f730abd841dd0205c4a7e2a88415527ee8060e |

- `classify-whitebox --all-profiles --compare`: 5 of 5 match. `classify-public --all-profiles --compare --deadline-s 1800`: 5 of 5 match (1.5 to 2.3 s per profile, load1 about 9 of 18 cpus).
- `qual01 --compare`: 5 of 5 guests match (sh2-tracer, vdp2-frame, original-game, original-four-cell-graphics, audio-four-cell-game); wall times recorded by the tool for information only and not compared.
- `ctest -N` inspected, then the 12 named tests with `--fixture-exclude-any '.*'` on build/phase20-move (AppKit OFF, native tests OFF): 12 of 12 passed.
- `git diff --exit-code HEAD -- tests/fixtures/cpu-baseline` exits 0 (records untouched). `tests/launch_guard_scan.py` passed (files=4) before the tool runs.

### Mutation control (scratch copies under build/phase20-move/mutant, not committed)

| Mutation | Run | Digest | Result |
| -------- | --- | ------ | ------ |
| MOV.B Rm,@Rn enabled for every profile in `sh2_form_enabled` | profile 1 | 976a11a8fd93c98b496fc482c4c80e8fced0e69a10ac26e378b949692a08e8e9 | differs from the record |
| RTE removed from `sh2_is_unsupported_control` | profile 3 | ccb11d981991a0a6adaee079f63fbe0566f91efeae0c01c2bf0ccbd134940b0d | differs from the record |

The plan asked for a change to the illegal-slot rule to alter a profile 3 digest. I tried it (RTS removed from `sh2_is_direct_control`) and the profile 3 digest stayed `220ac6...f76d`: the classification image is `[w, NOP, NOP, SLEEP]`, so only the first word varies and the slot instruction is always a NOP. The illegal-slot and in-slot unsupported conditions are therefore outside what the sweep can see; they remain pinned by `direct_load_contract` (which passed). The second control above substitutes the unsupported-control rule, which the sweep does reach. See Deviations.

### Symbol audit

`nm -g` of the archive lists the new globals `vs_core_data_fault`, `vs_core_fetch16`, `vs_core_read`, `vs_core_record_fault`, `vs_core_rules`, `vs_core_write`, `vs_sh2_decode`, `vs_sh2_step`; all start with `vs_core_` or `vs_sh2_`, and none appears in `include/virtuasaturn/core.h` (0 matches). `git ls-files --others --exclude-standard src` is empty (no stray new source).

### `grep -rn scsp.c` audit (scripts tests CMakeLists.txt docs README.md cmake)

| Hit | Action or reason |
| --- | ---------------- |
| CMakeLists.txt:29 library line | Updated in Task 1 (sh2.c, sh2_decode.c present) |
| scripts/check.py:431 evidence `files` | Updated (four sh2 names added) |
| tests/installed_consumer.py:297 source_identities | Updated (four sh2 names added) |
| tests/audio_profile_contract_runner.py:73 ORACLE_REFERENCES | Updated ("sh2.c", "sh2.h", "sh2_decode" added) |
| scripts/capture_cpu_baseline.py:37 and 302 | Already names sh2.c and sh2_decode.c (plan 20-02); line 302 hashes the scsp.c file for the record, no change needed |
| tests/execution_overflow.c, graphics_work_overflow.c, smpc_contract.c, cpu_classify_sweep.c, audio_fault_contract.c includes | Updated (decoder include added before sh2.c) |
| tests/audio_fault_contract.c:9 comment | Prose about static-name collisions; no list; unchanged |
| tests/audio_profile_contract_runner.py:126-135, 651, 807-808 | Metric names (`scsp_clock`) and a forbidden-reference test probe string; not source lists; unchanged |
| docs/audio-profile.md:22-24, 215 | Prose and the textual-include test table; stays true; unchanged |

`tests/original_audio_game_runner.py` src scan globs `src/*.c` and `src/*.h`; the four sh2 files contain none of its forbidden tokens and no 64-hex run (checked with the same token list).

## Deviations from Plan

**1. [Documented limit] Illegal-slot mutation cannot change a classification digest.** Found during Task 3. The sweep image fixes the slot instruction to NOP, so the illegal-slot rule is invisible to the digest. Substituted the unsupported-control mutation (reached by the first word), recorded both controls above. In-slot rules remain covered by `direct_load_contract` (12 of 12 tests pass). No file change.

## Security audit correction

The initial BRA substitution did not satisfy the plan's required mutation evidence: the direct-load contract uses BRA followed by BT in the delay slot, so removing BRA from the slot-classification switch did not alter the assertion. The Phase 20-08 control now removes BT from a scratch copy of `sh2_is_direct_control`, rebuilds the existing `direct_load_contract`, requires the baseline to pass, and requires the mutant to exit 1 with the exact `branch_in_slot` assertion failure. This uses the direct behavioral check because the classification sweep always places NOP in the delay slot. The independent review and current gate results are recorded in `20-LAUNCH-CHECK.md` and `20-SECURITY.md`.

At source commit `7ef8ba1`, the seven focused contracts passed, and both the full plain and sanitized headless gates passed. Their JUnit rows include `direct_load_contract` and the five Phase 20 CPU/oracle tests. `scripts/check.py` now includes the mutation wrapper in each headless evidence identity list.

**2. [Procedure] Plan commit ledger (0c) not created before the first commit.** Base recorded by hand from the parent of the first plan commit (2b13e3e); `git rev-list --count 2b13e3e..HEAD` was 2 before the docs commit.

Otherwise the plan executed as written.

## Known Stubs

None.

## Threat Flags

None. No new endpoint, auth path or trust-boundary surface; T-20-30 and T-20-31 mitigated as planned (equality evidence plus mutation control; source lists updated and audited).

## Commits

- 94819f7 feat(20-09): execute through vs_sh2_decode with a switch on the decoded form
- fcb491b chore(20-09): add sh2 sources to evidence, installed identity and oracle-reference lists

## Self-Check: PASSED

src/sh2.c, CMakeLists.txt and the three edited scripts present; commits 94819f7 and fcb491b are ancestors of HEAD; baseline records unchanged.
