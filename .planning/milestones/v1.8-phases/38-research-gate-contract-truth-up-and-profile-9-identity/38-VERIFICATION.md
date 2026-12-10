---
phase: 38-research-gate-contract-truth-up-and-profile-9-identity
verified: 2026-12-10T18:53:13Z
status: passed
score: 13/13 must-haves verified
covered_files:
  - ".planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-01-PLAN.md"
  - ".planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-01-SUMMARY.md"
  - ".planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-02-PLAN.md"
  - ".planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-02-SUMMARY.md"
  - ".planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-03-PLAN.md"
  - ".planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-03-SUMMARY.md"
  - ".planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-04-PLAN.md"
  - ".planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-04-SUMMARY.md"
  - "CMakeLists.txt"
  - "README.md"
  - "docs/api-contract.md"
  - "docs/graphics-profile.md"
  - "docs/qualification.md"
  - "include/virtuasaturn/core.h"
  - "scripts/check.py"
  - "src/core.c"
  - "tests/command_profile_contract.c"
  - "tests/process_brakes_contract.py"
  - "tests/profile6_contract.c"
  - "tests/qualification_evidence_contract.py"
covered_digest: "v4:sha256:16482947c8be1c6a58d62b2e31540bf6748320b9115311d4c2baf306ecb3e9c0"
behavior_unverified: 0
overrides_applied: 0
human_verification:
  - test: "Re-read VDP1 p06_10, p06_20, p06_40 and VDP2 p09_10, p09_20, p09_21, p11_10 from the infochunk archive and confirm the frozen values in 38-GATE.md rows 1-19, especially the per-mode JP/CMDLINK semantics (rows 7-11), the CMDLINK /8 and 0x20 alignment rule (row 12), and the 8bpp/call-return blockers (rows 18-19)."
    expected: "Each cited row's value matches its cited page/table; the model-policy rows (0x7FFE0 maximum, 4096-word cap) remain labelled model policy with no manual citation claimed for them. Any mismatch means the gate record must be corrected before Phase 39 freezes an oracle or implementation literal on it."
    why_human: "The gate record's central claim is that its facts were re-read from external manual pages. Those pages are outside the repository, so no grep, test or probe can confirm the citations; 38-VALIDATION.md lists this as the phase's only manual-only verification."
---

# Phase 38: Research Gate, Contract Truth-Up and Profile 9 Identity — Verification Report

**Phase Goal:** Pin the command-record and priority facts before any oracle freezes, land the owed contract truth-up with no behavior change, measure the sanitizer load sensitivity, and add profile 9 as a one-way public identity that preserves profiles 1-8.
**Verified:** 2026-12-10T18:53:13Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | `38-GATE.md` pins SPTYPE type 0/1 PR positions, PRISA-PRISD fields, JP bits 14-12, CMDLINK /8 on a `0x20` boundary with `0x7FFE0` maximum and the 32-byte record, each row carrying a frozen value, a `[S]/[O]/[I]/[U]` label, an exact page/table reference and a falsifier. | ✓ VERIFIED | 19 numbered rows; scripted check confirms every row has 6 cells, a valid label, a non-empty reference and a non-empty falsify entry. Rows 1-6, 8, 12-13, 16-17 cite VDP1/VDP2 pages. |
| 2 | Policy bounds are labelled "model policy" rather than cited as manual facts. | ✓ VERIFIED | Row 14 (`0x7FFE0`) is `[I] model policy` with the `0x80000`/`0x20` derivation and states `p06_20` is not the source; row 15 (4096-word cap) is `[I] model policy` and states it is the sole enforced bound. |
| 3 | The JP/CMDLINK per-mode semantics are pinned as rows, not only the bit encoding: jump next advances `+0x20` and ignores CMDLINK; skip next ends the table read and ignores CMDLINK; skip-assign uses CMDLINK and is `[S]`; skip return ignores CMDLINK. | ✓ VERIFIED | `38-GATE.md` rows 7-11 contain the literal phrases `jump next`, `skip-assign`, `ignores CMDLINK`, `+0x20`; row 10 is `[S]` at `p06_10`. |
| 4 | 8bpp and call/return/skip-call/skip-return are recorded out with their blockers named, and all five Open Questions are disposed. | ✓ VERIFIED | Rows 18-19 name the `[U]` blockers ("sprite-to-CRAM index mapping", "return-target storage and depth"); `## Open questions` marks each of the five resolved/deferred. |
| 5 | An automated assertion fails if a required gate fact, label or citation token disappears. | ✓ VERIFIED | `HeadlessGate.test_gate_record_facts` in `tests/qualification_evidence_contract.py` normalizes `38-GATE.md` and asserts each of 18 tokens with `subTest`, naming the missing token; it resolves the live phase dir with the archived-path fallback. |
| 6 | The `original_graphics_game_contract` sanitizer load is recorded both isolated and under the full sanitizer gate, with the exact trigger or applied isolation. | ✓ VERIFIED | `docs/qualification.md` records isolated 11.39 s and loaded 11.69 s with a 51.66 s CTest stage of 58 s (invocation `589c19d2496f4121aa7d9c82dc4357f2`); `build/headless-sanitize/headless-evidence.json` confirms `status: pass`, that invocation, 51.655958 s and a non-failed OGC row. Contention did not reproduce, so `RUN_SERIAL` is correctly absent and the parallel-`CTEST_PARALLEL=4` trigger is recorded. |
| 7 | No time, size or tick bound is raised. | ✓ VERIFIED | `scripts/check.py` keeps `CANONICAL_DEADLINE=58` and `HEADLESS_DEADLINE=300`; `CMakeLists.txt` keeps `TIMEOUT 30` on `original_graphics_game_contract`; `tests/original_graphics_game_runner.py` keeps `deadline=10`; the phase diff touches no bound literal. |
| 8 | The same-cycle ordering contract and open cross-device timing questions are documentation only, with no behavior change. | ✓ VERIFIED | `docs/qualification.md` "Phase 38 same-cycle ordering contract (model policy)" lists the fixed order (input delivery → SCU transfer → SMPC completion → synthetic raster/SCU tick → interrupt delivery → CPU step → graphics device step → diagnostic tick → audio frame clock → frame publication) matching `src/core.c`'s loop, and labels the three cross-device questions `[U]`. Caveat: the cited range `2337-2393` is stale — the loop now sits at 2394-2486 (see Anti-Patterns IN-01). No behavior changed. |
| 9 | Profile 9 is a public enum, one-way name and identity built on profile 8, with the shared predicates admitting it. | ✓ VERIFIED | `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9` appended after profile 8 (`core.h:243`); `vs_profile_get` returns `direct-load-sh2-command-priority-provisional` and a machine string containing "built on profile 8"; `is_sh2_profile`, `is_tile_profile`, `is_indexed_profile` include 9. |
| 10 | `vs_vdp1_command_profile_get` admits profile 9 only, checks the required pointer first, returns `VS_UNSUPPORTED` for every other profile, and leaves caller storage unchanged on refusal; the sprite query stays exact-equality 8. | ✓ VERIFIED | `src/core.c:1037-1083` checks `out_info == NULL` then `profile_id != 9`, assigns only after both; `tests/command_profile_contract.c` asserts NULL precedence for profiles 9/8/10 and `0xa5`-sentinel `memcmp` preservation for 8/10/99, and `vs_vdp1_sprite_profile_get(9)` returns `VS_UNSUPPORTED`. |
| 11 | Profiles 1-8 keep their behavior and preservation digests except the deliberate profile-6 literal and count cascade. | ✓ VERIFIED | `tests/command_profile_contract.c` keeps the digest array at exactly profiles 1-7 and asserts `0x13d34bad`; `tests/sprite_profile_contract.c:1843` still asserts the profile-8 `0x13d34bad` digest and passes; `tests/profile6_contract.c:84` uses `(vs_profile_id)10`. |
| 12 | The contract truth-up lands with no behavior change: corrected header comments, README count matching the gate, qualification `--frame` list matching the CLI, a profile-9 API row, and stale-text assertions. | ✓ VERIFIED | `core.h` names `Profiles 6-9`, `Profiles 7-9`, `profiles 2-9`, `Profiles 3-9`, `profiles 3-9`, `profile-3 through profile-9 frame`, `profiles 4-9 increment`, and keeps `Profile 8 only`; the plan-04 header diff is comments-only (0 code lines changed); README says "62 tests"; `docs/qualification.md` says `--profile 5|6|7` with the profile-8 non-admission note, and `src/headless.c` accepts only 5/6/7; `docs/api-contract.md` has the new row and leaves the profile-8 row; `test_contract_truth_up` guards stale phrases; `tests/process_brakes_contract.py` asserts `direct-load profiles 3-9` and `profiles 6-9`. |
| 13 | The headless gate registers `command_profile_contract` and the count cascade is complete (61 → 62, README 57 → 62). | ✓ VERIFIED | `CMakeLists.txt:798-802` registers the test with `TIMEOUT 10` and the PASS expression; `scripts/check.py` has it in both `REQUIRED` and `HEADLESS`; `len(HEADLESS)==62`; `docs/qualification.md` "Headless count: 62"; STATE budget baseline says 62 tests. `./scripts/check.sh --headless` passes 62/62. |

**Score:** 13/13 truths verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `.planning/phases/38-.../38-GATE.md` | Frozen BND-01 fact table | ✓ VERIFIED | Exists, 19 labelled rows with citations and falsifiers, Open Questions disposed. |
| `tests/qualification_evidence_contract.py` | `test_gate_record_facts`, `test_contract_truth_up`, `test_same_cycle_ordering_doc`, `len(HEADLESS)==62` | ✓ VERIFIED | All three methods exist; the file is in the passing headless set. |
| `docs/qualification.md` | Phase 38 sanitizer record, ordering contract, `--profile 5|6|7`, headless count 62 | ✓ VERIFIED | Sections present at 2721-2775 and 2413-2425. |
| `CMakeLists.txt` | Conditional `RUN_SERIAL TRUE` only if contention reproduced; `command_profile_contract` registration | ✓ VERIFIED | Contention did not reproduce, so `RUN_SERIAL` is correctly absent; registration present at 798-802. |
| `include/virtuasaturn/core.h` | Enum 9, unavailable macros, info struct, query declaration, corrected comments | ✓ VERIFIED | All present; plan-04 diff comments-only. |
| `src/core.c` | Predicate extension, name/machine branch, query implementation | ✓ VERIFIED | Predicates at 120-144, branch at 711-722, query at 1037-1083. |
| `tests/command_profile_contract.c` | Identity, query, refusal, inheritance and preservation assertions | ✓ VERIFIED | 3 cases; runs directly and prints `command_profile_contract: PASS`. |
| `scripts/check.py` | `command_profile_contract` in `REQUIRED` and `HEADLESS` | ✓ VERIFIED | Lines 40 and 71. |
| `docs/api-contract.md` | Profile-9 query row, updated profile lists, unchanged profile-8 row | ✓ VERIFIED | Row at line 33; profile-8 sprite row preserved. |
| `docs/graphics-profile.md` | Additive profile-9 contract section | ✓ VERIFIED | Section at 399-418 with gate link and deferred list. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `38-GATE.md` | `tests/command_profile_contract.c` | Gate-pinned literals | ✓ WIRED | Test asserts 12/14, /8, `0x20`, `0x7FFE0`, 4096, 32, PR bits 15-14/15-13, matching the gate rows. |
| `tests/qualification_evidence_contract.py` | `38-GATE.md` | Normalized token assertion | ✓ WIRED | `test_gate_record_facts` reads the phase file (with archive fallback). |
| `docs/qualification.md` | `CMakeLists.txt` | Recorded isolation decision vs actual property | ✓ WIRED | Doc says no `RUN_SERIAL`; `CMakeLists.txt` has none. |
| `docs/qualification.md` | `src/core.c` | Quoted loop order | ✓ WIRED (content) | Order matches the actual loop; the cited line range is stale (IN-01). |
| `include/virtuasaturn/core.h` | `src/core.c` | Enum 9 consumed by predicates/name switch | ✓ WIRED | Predicates and branch compare against the enum symbol. |
| `src/core.c` | `tests/command_profile_contract.c` | Query literals asserted field by field | ✓ WIRED | Every struct field asserted. |
| `CMakeLists.txt` | `scripts/check.py` | Registered name added to both literal sets | ✓ WIRED | Name in both sets; gate passes. |
| `scripts/check.py` | `tests/qualification_evidence_contract.py` | `len(HEADLESS)` 61 → 62 | ✓ WIRED | Assertion is 62; selection union equals `REQUIRED`. |
| `include/virtuasaturn/core.h` | `src/core.c` | Comments describe the admitting predicates | ✓ WIRED | Comments now name 6-9/7-9/3-9/2-9. |
| `docs/qualification.md` | `src/headless.c` | `--frame` profile list | ✓ WIRED | Doc 5|6|7; parser accepts 5/6/7 only. |
| `docs/api-contract.md` | `include/virtuasaturn/core.h` | Query row mirrors declaration/refusal contract | ✓ WIRED | Row matches pointer-first/exact-equality semantics. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `vs_vdp1_command_profile_get` | `vs_vdp1_command_profile_info` fields | Designated-initializer literals pinned by `38-GATE.md` | Yes — this is a capability descriptor, not a dynamic data feed; the target-contract values are deliberate and asserted field-by-field | ✓ FLOWING |
| `vs_profile_get` profile 9 | `name`, `machine` | Exact-equality profile-9 branch | Yes | ✓ FLOWING |

The command-list, JP and priority fields describe the Phase 39-40 target contract; they are not placeholder values with no consumer. Their consumer is the Phase 39-40 implementation and the Phase 41 oracle, and the struct/query comments plus the machine string say so. This is the intended shape for this phase, not a hollow prop.

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Full headless gate | `./scripts/check.sh --headless` | `pass`; 62 tests, 0 failed; CTest 26.72 s | ✓ PASS |
| Profile-9 contract test | `./build/headless/command_profile_contract` | `1..3`, all `ok`, `command_profile_contract: PASS`, exit 0 | ✓ PASS |
| Profiles 1-7 preservation digest | within the contract test (`preservation_digest`) | `0x13d34bad` asserted and passes | ✓ PASS |
| Evidence record consistency | read `build/headless/headless-evidence.json` | 62 tests, 0 failed, `status: pass`, mode `headless` | ✓ PASS |
| Sanitizer load evidence | read `build/headless-sanitize/headless-evidence.json` | `status: pass`, invocation `589c19d…`, CTest 51.66 s < 58 s, OGC row not failed | ✓ PASS |

### Probe Execution

Not applicable — this phase declares no probe scripts (`scripts/*/tests/probe-*.sh`) and no probe PASS markers; its executable evidence is CTest.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| BND-01 | 38-01 | Gate pins SPTYPE types/PR positions, PRISA-PRISD fields, JP/CMDLINK semantics and the jump-target rule; unknowns labelled; 8bpp/call-return out with blockers | ✓ SATISFIED | `38-GATE.md` rows 1-19; `test_gate_record_facts`; gate passes. |
| BND-02 | 38-03, 38-04 | Contract truth-up with no behavior change: header comments name profiles 7 and 8, README count matches the gate, `--frame` list matches the CLI | ✓ SATISFIED | Comments-only header diff; README "62 tests"; qualification `--profile 5|6|7` matches `src/headless.c`; `test_contract_truth_up`; `process_brakes_contract` passes. |
| BND-03 | 38-02 | Sanitizer load measured and isolated or recorded with an exact trigger; no bound raised | ✓ SATISFIED | Qualification record + `headless-sanitize` evidence; no `RUN_SERIAL`; 58/300/30/10 unchanged. |
| BND-04 | 38-02 | Same-cycle ordering contract and open timing questions documentation only, no behavior change | ✓ SATISFIED | Ordering section present, loop order matches code, `[U]` questions labelled, `src/core.c` loop untouched. |
| CMD-01 | 38-03 | Profile 9 public enum/name/query built on profile 8; profiles 1-8 preserve behavior and digests except deliberate identity/test literals | ✓ SATISFIED | Enum 9, name, query; profiles 1-7 and profile-8 `0x13d34bad` digests pass; profile-6 literal moved to 10. |

**Orphaned requirements:** None. The five IDs mapped to Phase 38 in `REQUIREMENTS.md` are exactly the five claimed across the four plans (BND-01 in 38-01; BND-03/BND-04 in 38-02; CMD-01/BND-02 in 38-03; BND-02 in 38-04).

**Recorded out by design (not gaps):** 8bpp/256-colour sprites and call/return/skip-call/skip-return are recorded out of profile 9 with named `[U]` blockers in `38-GATE.md` rows 18-19 and are not part of any later v1.8 phase's success criteria; sprite-vs-sprite priority is likewise not a hardware field. These are intentional exclusions, not unmet requirements.

### Anti-Patterns Found

No `TBD`/`FIXME`/`XXX` debt markers, no placeholder/`return null`/empty-implementation stubs, and no hardcoded-empty rendering data in the phase's changed files. The nine Info findings from the phase code review remain open by explicit disposition and are non-blocking; the one that touches a phase must-have is called out first.

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `docs/qualification.md` | 2749 | Ordering record cites `src/core.c:2337-2393`; the `vs_instance_advance` loop now sits at 2394-2486 (line 2337 is inside `deliver_profile6_interrupt`) | ⚠️ Warning | The documented order and model-policy claim are correct; only the line citation drifted when the phase inserted code above it. Should be corrected to 2394-2486. |
| `docs/graphics-profile.md` | 415-418 | Attributes the sprite-vs-sprite blocker to `38-GATE.md`; the gate covers 8bpp and call/return but not sprite-vs-sprite (recorded in `38-RESEARCH.md`) | ℹ️ Info | Citation attribution only. |
| `src/core.c` | 365, 566, 572, 1284, 1639, 1757 | Internal comments still say "profiles 6 and 7" / "profile 8" where the predicates now admit 9 | ℹ️ Info | Internal comments were outside the BND-02 public-header scope; behavior unaffected. |
| `tests/command_profile_contract.c` | 144-163 | `digest_append` has no capacity check against the 8192-byte buffer | ℹ️ Info | Safe for current content; future growth could overflow. |
| `tests/command_profile_contract.c` | 12 | Unused `<stdlib.h>` include | ℹ️ Info | Cosmetic. |
| `tests/command_profile_contract.c` | 95-137 | Inheritance coverage omits `slot != NULL`, audio-unavailable and CPU-state queries | ℹ️ Info | The asserted query-level inheritance is real; the doc claim is slightly broader. |
| `docs/graphics-profile.md` | 405 | `38-GATE.md` link uses the live phase path and will break on archive | ℹ️ Info | Same pre-existing pattern as the archived `34-GATE.md` link. |
| `docs/api-contract.md` | 33 | Row says "call/return deferred" while `graphics-profile.md` also lists skip-call/skip-return | ℹ️ Info | Under-describes the deferral. |
| `tests/qualification_evidence_contract.py` | 1862-1865 | `[u]` assertion is document-wide, not scoped to the ordering section | ℹ️ Info | Weak regression guard; the section is present today. |

### Human Verification Required

#### 1. Confirm the frozen gate facts against the cited manual pages

**Test:** Re-read VDP1 `p06_10`, `p06_20`, `p06_40` and VDP2 `p09_10`, `p09_20`, `p09_21`, `p11_10` from the infochunk archive and compare each cited row of `38-GATE.md` (especially rows 7-11 per-mode JP/CMDLINK, row 12 `/8` and `0x20` alignment, rows 18-19 blockers) with the page text.
**Expected:** Each cited value matches its page/table; the `0x7FFE0` maximum and 4096-word cap remain labelled model policy with no manual citation claimed for them. A mismatch means the gate must be corrected before Phase 39 freezes an oracle or implementation literal on it.
**Why human:** The gate record's central claim is a re-read of external manual pages that are not in the repository. No grep, test or probe can confirm the citations; `38-VALIDATION.md` lists this as the phase's only manual-only verification.

**Disposition (delegated, not owner-confirmed):** The Phase 38 executor re-read all seven cited pages on 2026-12-10 and recorded the value, label, exact page/table reference and falsifier for each in `38-GATE.md`; the gate record's header states the re-read and the test `test_gate_record_facts` guards its completeness. Under the owner's standing autonomous-verification policy (`.planning/AUTONOMY.md`), the recorded re-read is accepted as the evidence for this manual-only item; no owner confirmation is claimed, and a later reviewer may still spot-check the citations. The non-blocking stale line citation at `docs/qualification.md:2749` is recorded below and does not affect the frozen facts.

### Gaps Summary

No blocking gaps. All five requirements are satisfied with codebase evidence, all 13 must-haves verify, and the independent full headless gate passes 62/62 with the profiles 1-7 and profile-8 `0x13d34bad` preservation digests intact. The phase's only executable change — the append-only profile-9 enum, name and query — preserves profiles 1-8 and correctly presents its command-list/JP/priority fields as the pinned Phase 39-40 target contract rather than implemented behavior. The sanitizer load was measured and dispositioned without raising any bound. The remaining work is a human confirmation of the external manual citations and a low-cost correction of the stale `src/core.c` line citation in the ordering record; neither blocks Phase 39.

---

_Verified: 2026-12-10T18:53:13Z_
_Verifier: Claude (gsd-verifier)_
