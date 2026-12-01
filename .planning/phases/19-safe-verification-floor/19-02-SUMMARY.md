---
phase: 19-safe-verification-floor
plan: 02
subsystem: verification-gate
status: complete
tags: [headless, independent-review, test-command, docs, ver-01, ver-02]
requires:
  - phase: 19-01
    provides: check.sh --headless/--native, HEADLESS allowlist, refusal, VS_ENABLE_NATIVE_TESTS
provides:
  - 19-LAUNCH-CHECK.md with reviewed commit, verdict, findings and first-run observations
  - workflow.test_command is ./scripts/check.sh --headless
  - one headless/native boundary in AGENTS.md, README.md and both fixture READMEs
  - Invocation note (v1.4) in docs/qualification.md
affects: [19-03, 19-04, 19-05, 19-06, 19-07]
tech-stack:
  added: []
  patterns: [commit-bound independent review before first execution, config switch only after both reviewed runs pass]
key-files:
  created:
    - .planning/phases/19-safe-verification-floor/19-LAUNCH-CHECK.md
  modified:
    - .planning/config.json
    - AGENTS.md
    - README.md
    - tests/fixtures/sh2-diagnostic/README.md
    - tests/fixtures/sh2-tracer/README.md
    - docs/qualification.md
key-decisions:
  - "19-02: README states a bare Linux command is the canonical check on an unqualified host, which is the single remaining bare-command mention in live docs (a description, not a macOS instruction)"
requirements-completed: [VER-01, VER-02]
duration: "about 10 min (Task 2 and 3 only; start time not captured)"
completed: 2026-12-01
actuals:
  tokens: 12000
  tasks: 3
  commits: 2
commits: 2
plan_head_before: cc7c018b120e697dd92e58c266730232c95a426b
plan_head_after: 5218086a721905a706f122a819a62f7158b6582e
---

# Phase 19 Plan 02: Review, first headless runs and doc alignment Summary

**An independent read-only reviewer approved commit cc7c018 on all eight items. `./scripts/check.sh --headless` (33 tests, 9.55 s) and `--headless --sanitize` (33 tests, 22.14 s) each passed once with 7 native tests recorded as not run and `canonical: false`. Only then did `workflow.test_command` become `./scripts/check.sh --headless`, and the five documents were aligned on one boundary.**

## Tasks

| Task | Name | Commit | Files |
| ---- | ---- | ------ | ----- |
| 1 | Independent native-launch review (checkpoint, resolved by the orchestrator) | none | verdict approved at cc7c018 |
| 2 | Record verdict, run plain then sanitize headless check once each | 02e340c | 19-LAUNCH-CHECK.md |
| 3 | Switch test command, align documents | 5218086 | config.json, AGENTS.md, README.md, two fixture READMEs, docs/qualification.md |

## Verification

- Precondition re-checked by the executor: `git diff --exit-code cc7c018 -- scripts tests src include CMakeLists.txt` exit 0, HEAD equal to cc7c018, branch main, before the first run.
- `./scripts/check.sh --headless`: `VirtuaSaturn headless: pass` (stages all 0; ctest 4.31 s, parallel 4 at load 10.69 below 18 CPUs). `./scripts/check.sh --headless --sanitize`: `VirtuaSaturn headless-sanitize: pass` (ctest 16.01 s). Neither was repeated. The plan's record assertion (status pass, canonical false, 33 tests, 7 not run) exited 0. Details and SHA-256 values are in 19-LAUNCH-CHECK.md.
- Config assertion: test_command equals `./scripts/check.sh --headless`; a JSON comparison against HEAD showed only `workflow.test_command` differs.
- Plan grep checks (--headless in AGENTS/README/both fixture READMEs, --native in README, VS_ENABLE_NATIVE_TESTS in AGENTS and README, Invocation note in qualification.md): all pass.
- Additional required gates:
  - Negative check: `grep -nE 'scripts/check\.(sh|py)' README.md AGENTS.md tests/fixtures/sh2-diagnostic/README.md tests/fixtures/sh2-tracer/README.md | grep -vE -- '--(headless|native)'` printed one line, `README.md:32`, the tail of the sentence "On Linux a bare `./scripts/check.sh` is the canonical check on an unqualified host". It is a Linux description inside a paragraph that says a macOS command without a mode flag is refused, not an instruction to run it on macOS. No other bare invocation exists in those four files.
  - `git diff --numstat -- docs/qualification.md` before the commit: `4 0` (4 added, zero deleted).
  - `git diff --numstat .planning/config.json`: `1 1`; the one changed line is `workflow.test_command`; a Python comparison of the parsed JSON against `git show HEAD:.planning/config.json` confirmed only that key differs.

## Observations

- Headless parallel level was 4 on this host (load about 11 on 18 CPUs); the serial fallback under real load was not observed.
- `build/native` and `build/sanitize` were not touched. Reviewer note: those trees still hold old generated CTest registrations that would launch the app, so the ctest ban on them stays.
- Several unrelated system AppKit XPC service processes were present on the host; none belong to this project and no project appkit process existed.

## Deviations from Plan

None - plan executed as written. The generic requirement mark step covered VER-01 and VER-02 because plan 19-02 completes the documents and first reviewed run those requirements waited on.

## Known Stubs

None.

## Threat Flags

None.
