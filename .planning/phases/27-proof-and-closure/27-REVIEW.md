---
phase: 27-proof-and-closure
reviewed: 2026-12-09T14:25:48Z
depth: standard
files_reviewed: 16
files_reviewed_list:
  - src/core.c
  - include/virtuasaturn/core.h
  - tests/profile6_interrupt_contract.c
  - tests/profile6_mutant_contract.py
  - tests/kernels/profile6_interrupt.c
  - tests/fixtures/profile6-interrupt/program.s
  - tests/fixtures/profile6-interrupt/expected.json
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - scripts/build_sh2_kernels.py
  - scripts/check.py
  - scripts/capture_cpu_baseline.py
  - tests/qualification_evidence_contract.py
  - CMakeLists.txt
  - docs/api-contract.md
  - docs/qualification.md
findings:
  critical: 0
  warning: 2
  info: 4
  total: 6
  necessity: 1
status: issues_found
---

# Phase 27: Code Review Report

**Reviewed:** 2026-12-09T14:25:48Z
**Depth:** standard
**Files Reviewed:** 16
**Status:** issues_found

## Summary

I reviewed the Phase 27 proof-and-closure implementation adversarially: the original
assembly interrupt guest and its expected record, the public-API contract, the
compiled-C additive oracle, the twelve-mutant copy-tree harness, the installed
`--profile6-interrupt-state` observation, the source-policy enum/field, the
`check.py` W4 binding and 46-test count, the throughput script repair, and the
supporting docs.

I independently verified the load-bearing claims rather than accepting the
summaries:

- The fixture digest, layout, 936-byte image, and the contract's 538646 ticks /
  9085 instructions / `[0, 2, 526, 2]` accepted counters all reproduce. Running
  `profile6_interrupt_guest` produced the documented report, and running the
  twelve-mutant harness passed the baseline plus all twelve mutants.
- The gate sets are consistent: `HEADLESS` is 46, `NATIVE` is 7, they are disjoint
  and union to `REQUIRED`; the README and docs say 46.
- The installed headless record contains the exact expected interrupt tuple
  (`accepted_hblank=1`, `last_tick_in_line=773`, `sleep_ticks=754`, `ticks=774`)
  and the same harness-computed header/archive identities cited in the docs.
- The archived `20-QUAL01-RECHECK.json` and `qual01-baseline.json` exist with the
  pinned SHA-256 values, and the `27-QUAL03-FINAL.json` record is internally
  consistent and matches the documented throughput table.
- The `tests/installed/consumer.c` change is a comment/whitespace compaction plus
  two inserted functions and one dispatch line; the existing `profile6_state`
  code is token-identical.

I found no correctness or security blocker. The findings below are evidence-binding
and validator-coverage gaps plus one minor redundant guard. The most material is
that the headless gate's source-identity map does not fingerprint the new compiled-C
guest or the mutant harness.

No structural (fallow) findings were supplied; every finding below is from direct
code review.

## Warnings

### WR-01: Headless source-identity map omits the new compiled-C guest and mutant harness

**File:** `scripts/check.py:437-469`
**Issue:** `report["identities"]` is built from a fixed `files` list plus
`tests/*.c` and `tests/fixtures/*/*` globs. `tests/profile6_interrupt_contract.c`
is picked up by the `.c` glob, but `tests/kernels/profile6_interrupt.c` and
`tests/profile6_mutant_contract.py` are in neither the explicit list nor a glob.
Consequently `build/<mode>/headless-evidence.json` does not bind either Phase 27
source. A change to the compiled-C oracle or to the mutation harness (for example,
weakening an owning-assertion check while still passing) would leave every recorded
identity unchanged. This breaks the project's convention that the headless record
fingerprints the sources that produced its outcomes.
**Fix:** Add both paths to the explicit `files` list, for example after the
existing kernel entries:

```python
"tests/kernels/noncontrol_results.c", "tests/kernels/profile6_interrupt.c",
"tests/profile6_mutant_contract.py",
```

and add a `require("tests/kernels/profile6_interrupt.c" in report["identities"], ...)`
style guard if the count is expected to be pinned.

### WR-02: Impossible-state guard — redundant advance-budget bounds check

**File:** `tests/profile6_interrupt_contract.c:106-111`
**Category:** necessity
**Issue:** The loop condition `total < PIC_TOTAL_TICKS` guarantees
`remaining = PIC_TOTAL_TICKS - total >= 1`, and
`budget = min(remaining, PIC_ADVANCE_BUDGET)` therefore always satisfies
`1 <= budget <= 4096`. The check
`if (budget == 0U || budget > PIC_ADVANCE_BUDGET)` can never be true in this
function, so it defends against a state the surrounding code rules out. (The
underlying API cap is still enforced by `vs_instance_advance` returning
`VS_LIMIT_EXCEEDED`.)
**Fix:** Remove the branch and record the invariant in a comment (or turn it into a
plain assertion), leaving the `VS_LIMIT_EXCEEDED` handling as the real guard.

## Info

### IN-01: New interrupt proof report is not bound as a gate artifact

**File:** `scripts/check.py:486-495`
**Issue:** The headless gate requires and digests
`build/<mode>/profile6-proof/profile6-proof.json` and
`build/<mode>/sh2-kernel-oracle/oracle-coverage.json`, but not the new
`build/<mode>/profile6-interrupt/profile6-interrupt.json` written by
`mode_profile6_interrupt`. The CTest outcome is bound through the JUnit hash, but
the report bytes themselves (assembly image, contract run, additive oracle, runner
fragment) are not. This is inconsistent with the two existing analogues.
**Fix:** Mirror the proof-report binding:

```python
interrupt_report = build / "profile6-interrupt/profile6-interrupt.json"
if headless:
    require(interrupt_report.is_file(), "profile6_interrupt_report_missing")
if interrupt_report.is_file():
    report["artifacts"]["profile6_interrupt_report"] = sha(interrupt_report)
```

### IN-02: No synthetic validator control for `validate_profile6_interrupt_state`

**File:** `tests/installed_consumer.py:117-129`; `tests/qualification_evidence_contract.py:1344-1462`
**Issue:** `validate_profile6_public` has a dedicated `Profile6PublicEvidence`
control class with wrong-value, wrong-shape, extra-key, boolean/float and identity
mutations. The new `validate_profile6_interrupt_state` has no equivalent; it is
only exercised by the real headless run. A regression that made the validator
accept a wrong `last_tick_in_line` or a missing/extra key would not be caught by a
synthetic control.
**Fix:** Add a `Profile6InterruptState` control class mirroring the public one:
valid record binds the harness identities; wrong `last_tick_in_line`,
`sleep_ticks`, `accepted_hblank`, missing/extra keys, bool/float values and bad
identities are rejected with the expected `evidence_profile6_interrupt_state_*`
codes; and an AST check pins the one probe call inside the `args.no_native` guard.

### IN-03: New tests extend the accepted WR-01 canonical-gate failure without a doc note

**File:** `scripts/check.py:35-37,60-61`; `docs/qualification.md:1970-1981`
**Issue:** `profile6_interrupt_guest` and `profile6_mutant_contract` are added to
`REQUIRED`, so the canonical `./scripts/check.sh --native`/`--sanitize` run
includes them. Their admission is headless-only:
`require_profile6_public_runner_path` / `require_profile6_contract_path` accept
only `build/headless(-sanitize)` paths, and `profile6_mutant_contract`'s
`check_headless_cache` rejects any cache with `VS_ENABLE_APPKIT=ON`. The canonical
set therefore fails on both, exactly as the accepted WR-01 residual already makes
it fail on `profile6_runner_contract` and `profile6_guest_proof`. The Phase 27 docs
say the tests are in `REQUIRED`/`HEADLESS` "(never NATIVE)", which can read as if
the canonical run is unaffected, and do not extend the WR-01 note.
**Fix:** Add a sentence to the Phase 27 delta (and the residual register) that the
two new tests inherit the WR-01 headless-only admission, so the canonical
`--native`/`--sanitize` set cannot pass while those rules stand; canonical evidence
remains historical/non-claimed.

### IN-04: Mutant harness strips `PATH` from child environments

**File:** `tests/profile6_mutant_contract.py:159-160`
**Issue:** `environment()` returns only `{"LC_ALL": "C"}`. The project's other
child runners use `{"LC_ALL": "C", "PATH": "/usr/bin:/bin"}`. The harness invokes
`/usr/bin/cc` by absolute path, but the compiler driver resolves its assembler and
linker through `PATH` on some toolchains. On a host where `/usr/bin/cc` is not
self-contained (for example a Linux GCC that finds `as`/`ld` via `PATH`), the
compile can fail with a misleading `compile_failed` rather than the intended
assertion. The docs only claim Darwin, so this is a portability robustness issue,
not a current failure.
**Fix:** Return `{"LC_ALL": "C", "PATH": "/usr/bin:/bin"}` from `environment()`,
matching the other harnesses.

---

_Reviewed: 2026-12-09T14:25:48Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_
