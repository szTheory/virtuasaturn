---
phase: 20-cpu-seam-and-oracles
plan: 06
subsystem: cpu-profiles
tags: [CPU-01, profile-6, vdp2-cycle-tuple, public-contract]
requires: [20-09]
provides:
  - VS_PROFILE_DIRECT_LOAD_SH2 = 6, name direct-load-sh2-provisional (graphics, no audio)
  - recorded VDP2 cycle tuple for profile 6 (Result A) in docs/qualification.md
  - tests/profile6_contract.c (public-consumer contract, standalone until registered in plan 20-07)
  - capture_cpu_baseline.py --profile 6 and --equals-profile P
affects: [20-07, 20-08]
tech-stack:
  added: []
  patterns: [profile-dependent expected-register table, profile-only write-list extension]
key-files:
  created:
    - tests/profile6_contract.c
  modified:
    - docs/qualification.md
    - include/virtuasaturn/core.h
    - src/core.c
    - tests/profile_contract.c
    - tests/host_audio_sink_contract.c
    - tests/installed/consumer.c
    - tests/cpu_classify_sweep.c
    - docs/api-contract.md
    - README.md
    - scripts/capture_cpu_baseline.py
key-decisions:
  - "Profile 6 admits CYCA0L 4444, CYCA0U FFFF, CYCB0L FFFF, CYCB0U FFFF (Result A); profiles 3-5 keep 44EF/FFFF"
  - "Bank B cycle registers (offsets 018 and 01A) are writable for profile 6 only"
requirements-addressed: [CPU-01]
status: complete
commits: 3
plan_head_before: 1994f644517ce273e94c9503eaa595e7f5f12766
plan_head_after: 49af7214751f01c0f3c2a3d199be3bdeac9b7a5b
actuals:
  tokens: 28000
  tasks: 4
  commits: 3
---

# Phase 20 Plan 06: Profile 6 Summary

Tuple outcome: Result A. A compliant VDP2 cycle tuple was derived from the primary tables and is pinned for profile 6 only; Task 2 (owner decision) was not applicable.

Launch or selection change: no. No add_test, no check.py selection, no installed-route argv; check.main(), check.sh, installed_consumer.py and every registration were not executed. Only the pure and in-process forms the plan names ran.

## Tuple decision (Task 1, commit 54cf9a7)

The retained Phase 19 facts hold only the result (four reads required, 44EF/FFFF selects two), the page scope and the unknown bank B point. They hold no cycle-pattern code table, no legal timing positions for the RGB555 512x256 bitmap at 1x with RAM undivided, and no per-nibble register layout, so no word could be computed from them. That is why the manual was fetched.

The `Access decision:` line was written into docs/qualification.md (subsection "Profile 6 cycle tuple decision" under a new "Phase 20 CPU seam and oracles delta" heading) before the fetch. One `curl -q --fail --silent --show-error --proto '=https' --max-filesize 67108864 --max-time 300`, no redirect, single URL on antime.kapsi.fi. Result: 5,183,615 bytes, SHA-256 3de07da7cad665a07ab3671b31e6751a9dd5f407b05d75211b560ef886835d79, 440 PDF pages, kept in the session scratchpad and never committed. Printed pages 31-40 were read as page images.

Readings (page references only): Table 3.5 (page 40) code 0100 is the NBG0 character or bit map pattern read and 1111 is no access; the register nibble layout is on page 39; Table 3.3 (printed page 34 in this scan; the Phase 19 text cited page 31) requires four reads for 32,768 colours at 1x; page 32 requires no access in the remaining timings. Tuple: CYCA0L 4444, CYCA0U FFFF, CYCB0L FFFF, CYCB0U FFFF. Inference stated in the record: Table 3.4's limits key on pattern name timing and a bitmap has none; T0-T3 sits inside every pattern-name column from T0 to T4, so the choice does not depend on that inference. Bank B must be written because its reset value 0 selects a pattern name read, not no access. Limits and unknowns (hardware behavior, A1/B1 registers, the 44EF/FFFF tuple) are recorded; the class is a provisional model policy, not an owner decision.

Task 2: not applicable, Result A.

## Implementation (Task 3, commit 2b8f5a9)

- include/virtuasaturn/core.h: `VS_PROFILE_DIRECT_LOAD_SH2 = 6` with a provisional comment. No new field in any public struct (`git diff -U0 HEAD -- include | grep -c '^+.*uint32_t'` prints 0).
- src/core.c: `is_sh2_profile` added and OR-ed into `is_graphics_profile` only (not `is_audio_profile`; no `is_audio_profile` line mentions it). `VS_PROFILE_DIRECT_LOAD_SH2` appears in src/core.c once, at line 111 in that predicate; the name chain and machine string use `is_sh2_profile` (lines 553, 555). Profile-6 cycle words are the named `VDP2_P6_*` macros above `vdp2_configuration_admitted`, citing the record. `vdp2_configuration_admitted` swaps the two CYCA0 expectations and also checks 018 and 01A for profile 6; `vdp2_register_write_mask` admits 018 and 01A for profile 6 only (profiles 3-5 write lists untouched).
- tests/profile6_contract.c asserts through the public API: ordinal, exact name and machine text, graphics fields equal profile 4 with audio, interrupts and timing 0, video and audio capability, unknown ids 7 and 99 refused with unchanged storage, create/load/advance/read-memory, graphics work get, audio refusal equal to profile 4, nine instruction words behaving identically on profiles 4 and 6, and the tuple rules both ways: 44EF/FFFF composes on 3, 4, 5 and is refused on 6 (with and without bank B words); 4444/FFFF composes on 6 with bank B no access and is refused on 3-5; wrong or missing bank B words and a wrong CYCA0U are refused on 6; a bank B write faults on 4 and 5.
- Run with the guard first: `launch_guard_scan: pass files=2` (and `files=3` after Task 4 edits). Direct sanitized run (`-fsanitize=address,undefined -fno-sanitize-recover=all -Werror`): `profile6_contract: ok`, first run 0.644 s wall (0.08 s user), a repeat 0.103 s. Running sum of sanitized-time inputs known so far against the 14.6 s cap: 20-02 0.16 s + 20-03 0.93 s + 20-10 verify 1.60 s + this run 0.644 s = 3.33 s. No NO-GO projected.
- Mutation control (scratch copy in the session scratchpad): removing `is_sh2_profile` from `is_graphics_profile` fails the contract at the first check, `vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2, &p6) == VS_OK` (profile 6 becomes an unknown id).

## Documents and regression (Task 4, commit 49af721)

- docs/api-contract.md: a "Profile 6 (Phase 20, provisional)" section, the create, load_direct, video capability and frame rows extended to profile 6, and a file-map row for the internal src/sh2.c, src/sh2.h, src/sh2_decode.c and src/sh2_decode.h. README.md gains a profile 6 paragraph (the README had no profile list). Both link to docs/qualification.md rather than copy it.
- tests/profile_contract.c asserts `VS_PROFILE_DIRECT_LOAD_SH2 == 6`. tests/host_audio_sink_contract.c: the one `(vs_profile_id)6` literal became `(vs_profile_id)7` (`grep -c` prints 0). tests/installed/consumer.c: a `profile6()` function identifies profile 6 through the public header; size 22,476 to 22,870 bytes (+394, under 1,024), `cc -std=c17 -fsyntax-only -Iinclude` passes.
- scripts/capture_cpu_baseline.py: `--profile` accepts 6; `--all-profiles` still means 1-5; `--equals-profile P` rewrites the leading profile column to P and compares with P's recorded digest (it needs `--profile N`, a json `--compare` and the full count; profile 6 without it is a usage error).
- White-box classification, `--all-profiles --compare`: 5 of 5 match the committed record (digests as in 20-09). Profile 6 with `--equals-profile 4`: digest `a721588e846f5c6abbd4fca66cd8838acf383136ab5dc762a67fe6ab44b5f0ff`, equal to profile 4's recorded digest, so profile 6 classifies every word exactly as profile 4 does. Records untouched.
- Headless ctest on build/phase20-move (CMakeCache: AppKit OFF, native tests OFF; sanitizers ON), `ctest -N -R` inspected first (16 names: the seven plus the nine more of the twelve), `--fixture-exclude-any '.*'`: 15 of 16 passed. `host_audio_sink_contract` timed out at the 10 s CTest limit; see Deviations.
- `git diff --exit-code 54cf9a7 -- docs/qualification.md` exits 0 (no edit after Task 1).

## Deviations from Plan

**1. [Rule 3 - Blocking] tests/cpu_classify_sweep.c accepted profiles up to 5 only.** Found during Task 4. The plan asks for a profile 6 white-box run, but the driver's `--profile` range check was 5. Changed the single constant to 6; the five-profile digests are unchanged (5 of 5 match). The file is not in the plan's files_modified list. Commit 49af721.

**2. [Environment, not fixed] host_audio_sink_contract timed out on the sanitized tree.** Under a host load of 25 to 31 on 18 CPUs the test took about 37 s wall (11 s user) directly and printed `host_audio_sink_contract: PASS`, but ctest reports Timeout at its 10 s limit. A differential run with the committed HEAD version of the test (the old `(vs_profile_id)6` literal) timed out identically, so the literal change is not the cause. Logged in deferred-items.md. 6 of the plan's 7 names and 15 of 16 overall pass; the one miss is load-induced and needs a rerun on a quieter host.

**3. [Plan wording] README had no profile list;** a short paragraph was added instead.

Otherwise the plan executed as written. No authentication gates.

## Known Stubs

None.

## Threat Flags

None. T-20-19 (only the recorded tuple, or none, admitted; contract pins both directions), T-20-20 (capability fields asserted 0, no new field) and T-20-21 (one predicate extended; profile 6 classification equals profile 4) are mitigated as planned. The manual PDF stayed in the scratchpad and was not committed.

## Commits

- 54cf9a7 docs(20-06): record profile 6 VDP2 cycle tuple decision from primary tables
- 2b8f5a9 feat(20-06): add provisional profile 6 with the recorded VDP2 cycle tuple
- 49af721 feat(20-06): document profile 6, identify it in the installed consumer, extend capture script

## Self-Check: PASSED

tests/profile6_contract.c, the three edited public-surface files and the SUMMARY exist; commits 54cf9a7, 2b8f5a9 and 49af721 are ancestors of HEAD; baseline records unchanged; no .DS_Store or manual file committed.
