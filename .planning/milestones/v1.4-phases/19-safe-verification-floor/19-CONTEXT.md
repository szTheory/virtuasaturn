# Phase 19: Safe verification floor - Context

**Gathered:** 2026-12-01
**Status:** Ready for planning

<domain>
## Phase Boundary

A developer can verify the project without launching native targets by accident, and a passing check can no longer hide a sanitizer report, an unclassified test or an unaudited threat. Requirements VER-01 to VER-08. No new CPU behavior, no profile 6, no change to profiles 1–5 results, no native run.

Item detail, measured sizes and proposed sizes of work are in `.planning/research/v1.4-scope/DEBT-VERIFICATION.md` (dated input; recheck against HEAD).

</domain>

<decisions>
## Implementation Decisions

### Ordering and safety
- Land the allowlist gate and the `--native` refusal first, then move `workflow.test_command` to the new headless check, only after the new path has been reviewed for native launches.
- No new check or consumer path is first executed before that review. No `scripts/check.sh` without headless mode and no `ctest` on an AppKit-ON tree. Inspect any new selection with `ctest -N` first.
- Restore size headroom before any copied file or image grows.

### Decided autonomously
- [Headless check] Q: "How is the headless check invoked?" → Selected: "scripts/check.sh --headless, with --sanitize as the variant" — flag handling is local to check.sh and check.py.
- [Headless check] Q: "What does a bare command do on macOS?" → Selected: "Exit non-zero before configuring, naming both --headless and --native; Linux unchanged (VER-02 and roadmap criterion 1)" — a few lines to change if the owner would rather a bare command ran headless, which the 2026-12-01 option label 'Headless default' could also suggest.
- [Headless check] Q: "How is the selection defined?" → Selected: "Explicit HEADLESS set; assert it and NATIVE are disjoint and together equal REQUIRED; require the ctest json-v1 selection to equal HEADLESS before running; keep automatic fixtures excluded" — local check logic.
- [Headless check] Q: "Where does its evidence go?" → Selected: "Separate build trees with AppKit forced OFF, a distinct mode name and evidence file, native tests listed as not_run, rejected by canonical validation" — internal record shape with no external consumer.
- [Headless check] Q: "What happens under high load?" → Selected: "Headless falls back to serial when 1-minute load exceeds CPU count; native may refuse before configuring if that is cheap" — one threshold.
- [Sanitizers] Q: "How does a sanitizer report fail a run?" → Selected: "No-recover flags in both CMake files, a failure pattern on output-matched tests, runner gates, and one must-fail undefined-behavior control" — build and test settings only.
- [Sanitizers] Q: "What if halting sanitizers expose existing undefined behavior?" → Selected: "Fix in this phase preserving profile 1–5 results; stop and ask the owner if a fix would change guest-visible behavior" — a behavior-preserving fix is ordinary code.
- [Host record] Q: "How are WR-02, WR-03 and the headless part of P18 IN-04 closed?" → Selected: "Assert input-touch and configuration-change counters with failing mutations; register the runner self-test as a headless test; update REQUIRED and HEADLESS counts from HEAD" — test-only edits; do not touch src/host/macos or appkit smoke sources.
- [Size headroom] Q: "How is installed-copy headroom restored?" → Selected: "Split the two helpers the copied wrappers use out of interaction_record.py; raise no bound" — internal file layout.
- [Size headroom] Q: "How is builder-script headroom restored?" → Selected: "Move per-fixture dispatch into admission modules (folds P17 IN-06); raise no bound" — internal file layout.
- [Installed route] Q: "How does the installed consumer run without native targets?" → Selected: "A no-native mode of installed_consumer.py taking the existing non-Darwin branches, evidence marked non-canonical; register it in the headless set only if measured time fits" — an additive script mode.
- [Audits] Q: "How are the Phase 15–18 audits done?" → Selected: "Run /gsd-secure-phase 15..18 from the orchestrator so an independent gsd-security-auditor reads HEAD even when the register shows nothing open; confirm the resolved archive directory first; write SECURITY.md only, no edits to archived PLAN, SUMMARY or VERIFICATION; an open high threat is fixed before Phase 20" — additive records.
- [VDP2 recheck] Q: "What does the cycle-pattern recheck change?" → Selected: "Re-read the best reachable primary source, record result and limits, correct any wrong 'source-backed' wording, and keep profiles 3–5 behavior; a compliant tuple is applied only to profile 6 in Phase 20" — documentation and a recorded finding.
- [Installed route] Q: "Is an additive no-native mode enough? (research)" → Selected: "No. On macOS installed_consumer.py requires --native or --no-native, the copied consumer CMake builds AppKit targets only when an option that defaults to OFF is set, and CTest passes --native only for AppKit-ON" — stricter than 'additive mode' wording; local flags.
- [Headless check] Q: "Which overall deadline does headless use? (research)" → Selected: "Its own, recommended 300 s, a new bound under the 600 s GSD gate; the canonical 58 s and every per-test timeout stay unchanged" — one constant.
- [Headless check] Q: "Which Python do CTest scripts use? (research)" → Selected: "check.py passes its own interpreter to CMake so recorded tool identity matches" — one configure argument.
- [Native opt-in] Q: "A plain macOS configure and ctest still registers native tests because VS_ENABLE_APPKIT defaults ON (plan check W-3). How is that closed?" → Selected: "Keep the app building by default; register AppKit tests, and pass --native to the installed route, only when a separate native-tests CMake option that defaults OFF is set; check.py --native sets it" — one option; closes the phase goal without changing how the app is built, and undoing it is one default flip.

### Owner answers (plan check, 2026-12-01)
- [Load test] Asked: "The Phase 19 plans test the headless check under real heavy load: 36 busy processes (twice your Mac's 18 CPUs) for a few minutes, in two steps. Your standing rule is that automated tests keep the Mac usable. What should the plans do?" Selected "Simulate load (Recommended)": "Test the one-at-a-time fallback with a fake load value. The Mac stays usable; timing under real load stays unproven." So no plan or verify command generates real host load.
- [Plan revision] Asked how to proceed after the second plan check (1 blocker, 8 warnings); selected "Fix them (Recommended)": "One more revision and recheck, the last round allowed."
- [Plan revision] Asked what next after the third plan check (2 blockers, 3 warnings); selected "Fix and recheck (Recommended)": "I give the planner exact guidance for all 5 issues, then one more recheck. About 25 minutes."
- [Plan revision] Asked what next after the fourth plan check (0 blockers, 2 warnings); selected "Build, with fixes in the task briefs (Recommended)": "Start now. I hand both fixes to the builders of those two plans as required extra checks, and the phase review verifies them. Saves another ~25-minute plan round."

### Carried plan-check warnings (executors of 19-02 and 19-03 must apply; the phase verifier checks them)
- [19-02 Task 3, docs boundary] Add a negative check over README.md, AGENTS.md, tests/fixtures/sh2-diagnostic/README.md and tests/fixtures/sh2-tracer/README.md: no live instruction runs scripts/check.sh or scripts/check.py without a mode flag (exempt the new Invocation note and historical docs/qualification.md rows, e.g. line 92); add `git diff --numstat` gates showing docs/qualification.md changes are additions only and .planning/config.json changes only workflow.test_command.
- [19-03 Task 2, builder launch gate] The builder's real process starts are `run_bounded(...)` calls (about build_sh2_tracer.py:752-766, imported from scripts/sh2_admission.py), which the plan's predicate does not match, so its comparison counts zero on both sides. Extend the predicate to include `run_bounded` and compare the `ast.dump` of each launch call site (callee, arguments and values, keywords) against the base commit for every edited builder and runner file; the gate must fail on a changed argv element or deadline value.

### Clarifications (orchestrator, reversible, 2026-12-01)
- [VDP2 wording] The 'correct any wrong source-backed wording' decision means: replace the wrong current-claim sentence in docs (docs/qualification.md around line 302, and any live doc claiming the admitted tuple is manual-supported) in place with the corrected statement, quote the superseded sentence in a dated delta, and leave archived milestone records, other historical rows and fixtures untouched.
- [VER-03 control] The must-fail control must include an output-matched test (PASS_REGULAR_EXPRESSION) whose output carries a sanitizer report and which must fail; the recorded failing observation may come from a reviewed recover-mode run (scratch project or the control), never WILL_FAIL and never a permanently red registered test.

### Claude's Discretion
None: no question was delegated by the owner in this phase.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `scripts/check.py`: REQUIRED set, `validate_required_tests`, stage and cost records, 58 s deadline; Darwin forces `VS_ENABLE_APPKIT=ON` and requires both AppKit tests.
- `tests/installed_consumer.py` already has non-Darwin branches that avoid native targets.
- `workflow.test_command` in `.planning/config.json` holds the interim name-based headless selection.

### Established Patterns
- `scripts/check.sh` accepts only `--sanitize` and execs `check.py`.
- Sanitizers are enabled at `CMakeLists.txt` `VS_ENABLE_SANITIZERS` in recover mode.
- Bounds are literals asserted by tests: copy cap 262,144 bytes, builder source 65,536 bytes, sanitizer deadline 58 s, installed consumer 40 s (above 36 s goes to the owner).

### Integration Points
- CTest registrations and RESOURCE_LOCK groups in `CMakeLists.txt`.
- `tests/qualification_evidence_contract.py` and evidence identity lists in `check.py` name the files that may be split.
- README.md and AGENTS.md describe the check commands and must state the same boundary.

</code_context>

<specifics>
## Specific Ideas

Owner, 2026-12-01 ("Headless default"): the check runs without native app tests; the full Mac check needs an explicit `--native` flag; the safety wording in AGENTS.md is updated.

</specifics>

<deferred>
## Deferred Ideas

- Native authority: not granted; ask only in Phase 23.
- Accepted debt with triggers stays open (WR-04, P18 IN-01/02/03/05/06/07 and others listed in DEBT-VERIFICATION.md section 3).

</deferred>
