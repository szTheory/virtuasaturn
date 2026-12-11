# Autonomous operation policy

**Owner direction:** 2026-11-09. The owner asked for a new Saturn emulator
project prepared like the recent emulator starts, carrying forward the
portfolio's lessons and considering LibFuturo from the beginning. Routine,
reversible GSD work should progress autonomously after project kickoff, with a
rolling roadmap and source-grounded milestone discussions.

## Delegated workflow

- During $gsd-new-project --auto, research the product, machine profiles,
  API/host boundaries, verification, dependencies and project options. Create
  a rolling roadmap that preserves the full Saturn goal while sequencing
  verifiable milestones.
- For each milestone, discuss, research decision-relevant questions, compare
  credible options, include an adversarial pass, plan, execute, verify, audit
  and close. Use $gsd-autonomous for the authorized milestone work.
- At each discussion, read the current project state, active roadmap,
  requirements, decisions, lessons, source, tests, CI and outstanding
  qualification evidence. Recheck only sibling or LibFuturo evidence that can
  change the decision. Fan out across independent research questions when it
  saves time; synthesize rather than voting by agent count.
- Choose reversible defaults when evidence is sufficient. Record owner
  decisions, recommendations, defaults, and unresolved material choices
  separately. Do not re-ask settled choices without materially new evidence.
- Treat the core API as a first-class design topic from the first requirements
  and architecture work. Compare it with the current LibFuturo contract and
  the needs of a real Saturn machine. If needed, record exact mismatches and
  propose a narrowly justified profile/API extension. Do not add a dependency
  or claim qualification merely because an adapter compiles.
- Keep the roadmap rolling. A narrow first profile is sequencing, not a
  permanent feature ceiling.

## Owner clarification — milestone autonomy and research

The owner explicitly requested the rest of the current milestone through
`$gsd-autonomous`, including all remaining phase discussions, research, plans,
implementation, reviews, useful automated checks, scoped fixes, bounded retests,
local commits on `main`, milestone audit and local closeout. Routine phase
boundaries are progress points, not approval gates. Continue through the selected
milestone; starting a new milestone remains a separate scope boundary. Context
can be compacted or handed off using durable project state; a context clear is
not a prerequisite or a reason to stop authorized work.

At discussion, enumerate decision-relevant questions and fan out independent
questions to subagents for context efficiency. Apply relevant stakeholder lenses
(product, security, core architecture, CPU/timing, rendering/audio, media,
portability, integration and developer operations) to compare credible options,
tradeoffs, examples, patterns, antipatterns and failure modes. Use reputable
primary sources for factual claims; distinguish inference from source evidence.
Include an adversarial pass, then synthesize a coherent recommendation and apply
reversible defaults. Stop extending research when new evidence no longer changes
the recommendation, acceptance criteria or material risks. Reuse fresh evidence
and avoid duplicating whole reviews; broad role lists are prompts for relevance,
not a required roster for every decision.

Prefer a small, flat dependency tree. A small, maintainable local implementation
or rights-cleared copy may be preferable to a new dependency; assess update and
security ownership, provenance and license obligations as well as code size.
Adopt a dependency when its demonstrated capability justifies its maintenance,
portability, security and licensing cost. This preference grants no license or
permission to copy protected code.

## Owner clarification — playable-route milestone, 2026-11-10

The owner started “Rights-cleared playable Saturn route” and requested upstream
research fan-out, coherent recommendations followed autonomously, and
`$gsd-autonomous` for the whole selected milestone. Use v1.1 as the reversible
engineering identifier and continue phase numbering from Phase 6. This grants
local milestone scoping, requirements/roadmap preparation, discussion, planning,
implementation, reviews, useful verification, scoped fixes, bounded retests,
local commits and audit/closeout. Research and recommend the smallest credible
playable Saturn route before fixing its implementation scope. Routine scope and
roadmap recommendations may proceed under this delegation; materially new
rights, authority, risk, cost or goal changes still require an owner decision.

Reuse retained primary-source facts and section references when a question does
not require fresh inspection. The bootstrap already records reproduction and
confidentiality notices on archived Sega technical references; do not repeatedly
turn the same known notice into a new owner acknowledgment. This is no rights
grant: retain source limits, do not reproduce manuals or incorporate protected
SDK/software/assets, and preserve concrete access, content and publication stops.

For this milestone and future discussions, enumerate decision-relevant questions,
fan out independent research to subagents for context efficiency, compare credible
alternatives across relevant product, security, architecture, CPU/timing,
rendering/audio, host UX, media, portability, integration and developer-operations
lenses, and perform an adversarial pass before synthesis. Prefer reputable
primary sources; label observations, inference, recommendations and unknowns.
Apply one coherent set of evidence-supported reversible recommendations. Stop
research at diminishing returns rather than filling every possible role or
repeating reviews. Prefer small, flat dependency trees; a maintained local
implementation or rights-cleared copy can be preferable to another dependency.

Automate useful verification at the earliest practical seam, integration,
end-to-end, package and smoke boundaries. Aim for no human UAT when automation
can observe the behavior reliably. Throwaway verification is acceptable; retain
CI checks only when their recurring feedback justifies cost. Before any human
handoff, exhaust useful authorized automation, state exactly what cannot be
observed and why a human is essential, and retain the disposition/change trigger
so later phases do not churn on settled questions. Bound each research task by
its decision, owned output and a concise deliverable size up front; reuse primary
source facts and stop exploring rejected alternatives once the rejection reason
is sufficient. Preserve useful interim findings honestly if a report fails to
materialize; do not represent them as a completed independent review. At every CI run and CI/release
step, inspect measured bottlenecks and duplicate work and apply low-risk efficiency
improvements without weakening distinct failure coverage.

This direction does not grant protected-asset permissions, hardware access,
publication, hosted CI, license choice, paid services or release authority, and
does not turn source availability or a repository license into content clearance.

## Owner reaffirmation — next-milestone scoping, 2026-11-10

For new-milestone scoping and subsequent phase discussions, the owner explicitly
requests decision-focused subagent research, relevant stakeholder lenses,
credible alternatives and an adversarial pass, followed by one coherent set of
recommendations. Enumerate the questions that can change scope or design; fan
out further only while new evidence can change the decision. Prefer reputable
primary sources and concise owned outputs. Apply reversible recommendations
within the selected scope without repeated acknowledgments. A request to scope
the next milestone does not itself start implementation; preserve the real
milestone boundary and all existing concrete stops and exhausted budgets.

Verification should move to the earliest useful component, seam, integration,
end-to-end, installed-package and smoke boundaries. Aim for no owner UAT when
automation can observe the behavior reliably. Throwaway checks are welcome;
retain CI work only for demonstrated recurring feedback. Record dispositions
and change triggers so settled questions do not churn. At CI and release steps,
inspect measured critical paths and remove low-risk duplicate work while
preserving distinct failure coverage. Prefer a small, flat dependency tree;
local code or a rights-cleared copy still needs maintenance and provenance.
The substantive policies below already apply; this reaffirmation adds no rights,
publication, hosted-CI, hardware, paid-service or execution-budget authority.

Automated applications and tests launch in the background by default so the
shared computer remains usable. Use foreground only for a specific observation
that requires focus, explain that need before activation, and bound its interval.
Diagnose background failures within existing limits; a timeout alone never
authorizes taking focus. Preserve ordinary interactive application behavior.

## Owner approval — v1.2 graphics milestone setup, 2026-11-10

The owner approved the researched “Guest-driven VDP1 graphics and play” scope:
Phases 11–14, with source-backed buffer lifecycle, bounded device work, preserved
v1.1 behavior, a separate diagnostic and original graphics-play fixture, and
installed/background-host qualification. Complete milestone setup, requirement
mapping, roadmap and local planning commits on `main` without repeated scope
acknowledgments. Use the approved synthesis at
`research/v1.2-scope/SUMMARY.md`; its decisions supersede conflicting preliminary
research recommendations. `$gsd-autonomous` remains the next execution entry
point; this approval does not renew closed repair allowances or authorize
foreground testing, protected assets, hardware, publication or paid services.

## Owner standing instruction — milestone scoping protocol, 2026-11-23

For every new milestone, scope it automatically without being asked: clean and
reconcile the boundary, enumerate candidate routes and decision points, fan out
bounded subagent research (stop at diminishing returns), apply every relevant
stakeholder/technical lens with pros, cons, tradeoffs, patterns, antipatterns
and lessons learned, prefer reputable primary sources (other products as
non-authoritative cross-checks), run an adversarial pass, and synthesize one
coherent set of recommendations. Then ask the owner to approve scope and roadmap
before committing the milestone start. Refresh the rolling near/mid/long-term
priorities and record high-signal takeaways with provenance in the planning wiki.
Prefer small copy-paste over a new dependency; run cheap consistency checks before
long suites and look for bottlenecks. Full procedure:
[wiki/milestone-scoping-protocol.md](wiki/milestone-scoping-protocol.md). This
adds no rights, hardware, publication, paid-service or budget authority.

## Owner approval — v1.3 Phase 18 background-only native, 2026-11-25

During `$gsd-autonomous` for v1.3 the owner answered the Phase 18 scope question with
"Authorize background-only native". Phase 18 may run the installed/relocated consumer,
one automated AppKit offline-render host test and the native canonical check (the question put to the owner named scripts/check.sh including its 58 s sanitizer path, so the sanitizer canonical run is covered; each canonical stage runs once), all
background-only: Prohibited/windowless activation policy verified by its actual
postcondition before any observation, no speaker output, no focus change, bounded
time and one bounded diagnosis per failure. A timeout or failure never authorizes
taking focus, a foreground launch or further native retries. Preflight and diagnostic
evidence come first (see the Phase 10/12/14 lessons below). Scope is Phase 18 only;
it renews no historical allowance, adds no rights, hardware, publication, hosted-CI
or paid-service authority, and the AGENTS.md headless boundary still applies to
every other phase and to any native work outside Phase 18.

## Owner approval — one renewed N-a run, 2026-11-25

After N-a (the first appkit_audio_smoke run) failed once on a defect in the test itself,
the owner chose "Fix test, one more run": fix only the test file (input ordering, boolean
type, matching self-test record), reproduce the input order headlessly, redo preflight,
then run the AppKit host test exactly once more under the same background-only rules. A
second failure stops with AUD-13 partly unmet; it authorizes no further native retry of
this test. The other Phase 18 runs (installed route, native and sanitizer canonical
checks) keep their original once-only terms, including any appkit_audio_smoke execution
inside the canonical checks.

## Owner dispositions — Phase 18 verification, 2026-11-25

Asked whether the sanitizer canonical run was covered by the background-only native
approval, the owner replied "idk... follow ur recs figure it out plz" and delegated
the determination. Determination: covered. Basis: the question the owner answered
named "the native canonical scripts/check.sh including its 58 s sanitizer path"; the
selected option's own description said only "the native check.sh", and the extra
sanitizer wording in the earlier entry was added by the agent after the answer. This
is a delegated determination recorded after the single run had passed, not the
owner's independent recollection, and it renews nothing. The owner also accepted the
Phase 18 requirement readings and deferred the code-review warnings (WR-01..WR-05).

## Owner approval — v1.4 scope, compiler trial and headless default, 2026-12-01

After the [v1.4 scope synthesis](research/v1.4-scope/SUMMARY.md), the owner answered
three questions. Wording below is the question and the selected option as shown.

1. "What should the next milestone (v1.4) be? The emulator currently runs only 23
   of the 142 SH-2 CPU instructions." Selected **"CPU instructions
   (Recommended)"**: "All SH-2 instructions, checked against compiled C. Nothing
   new to see or play. Interrupts planned next, approved separately. About 5
   phases."
2. "For the CPU route: may I download GNU GCC source and build a local SH-2 C
   compiler as a test-only tool?" Selected **"Yes, trial first (Recommended)"**:
   "Signature-checked GNU source, built in ignored folders, never committed or
   shipped. If the trial build fails, I come back to you before starting."
3. "The standard check script on your Mac always runs native app tests, which are
   not currently authorized. How should this be fixed?" Selected **"Headless
   default (Recommended)"**: "The check runs without native app tests; the full
   Mac check needs an explicit --native flag. The safety wording in AGENTS.md is
   updated."

Scope approval is not roadmap approval: the roadmap is approved separately before
the milestone start is committed. No native authority was requested or granted;
ask in the final phase on frozen sources with full terms, and treat a delegated or
unclear answer as headless-only. Interrupts (planned v1.5) are not started or
authorized by this approval. This adds no rights, hardware, publication,
hosted-CI or paid-service authority.

Roadmap approval, same day: asked "Approve the v1.4 roadmap? Phases: 19 safe
checks and security audits, 20 CPU seam and comparison programs, 21 most
instructions, 22 branches and exceptions, 23 proof and a headless runner (30
requirements).", the owner selected **"Approve (Recommended)"**: "I commit the
milestone start and give you the command to run it. No phase work starts yet, and
no native app tests are authorized." The compiler trial had passed
([record](research/v1.4-scope/COMPILER-TRIAL.md)).

## Efficiency correction — 2026-11-10

After the owner questioned elapsed time beyond four hours, inspection found
current native and sanitizer runs took about 9 and 16 seconds; slow delegated
passes and expanding historical qualification paperwork dominated the delay.
Keep subsequent planning, review and closeout records concise and additive.
Preserve completed milestone tables, measurements and artifact identities; record
the current phase delta and link them. Keep one authoritative provenance/API/
coverage record per topic instead of duplicating it across summaries and reports.
Reuse current passed checks through documentation-only edits. Repeat or broaden
checks only for relevant code changes, failures, unresolved concerns or a required
independent observation. Retain required reviews and truthful evidence boundaries;
reduce repeated reading, old-scope re-audits and narrative reconciliation rather
than weakening verification. Use canonical task-commit rows and concise final
self-check sections so tooling can read the records without extra repair loops.

## Verification automation and CI/release feedback (standing policy)

### Consequential implementation routing pilot — 2026-11-10

Phase 6 execution plans recorded 37/40/42 minutes, its settled final verifier
took about ten minutes, and Phase 7's executor took about twelve minutes to its
first committed failing assertion. Luna remains preferred for lightweight
research, mapping and bounded checks. The next complex executor and goal
verifier dispatches, including consequential code-fixer continuations, use
supported per-agent project overrides for GPT-6.1 Sol
with high effort. This reversible local efficiency pilot does not interrupt
active implementation, remove reviews, or predict a speedup; assess subsequent
latency and observed quality before treating it as a general policy. No paid
service authority changes.

**Superseded for Claude — owner direction 2026-12-01:** GSD work now runs on
Claude with the adaptive profile: light Haiku 5.5 at xhigh effort, standard
Sonnet 5.5 at medium, heavy Sonnet 5.5 at high. The pilot's per-agent model and
effort overrides are removed. `.planning/config.json` holds the live routing.

**Current direction — owner instruction 2026-12-04:** Use the Codex runtime for
OpenGSD until the owner switches runtimes again. Keep the adaptive profile and
route the tiers as follows: light and standard use `gpt-6-luna`; heavy uses
`gpt-6.2-sol`. Effort is xhigh for light and standard, and high for heavy.
`.planning/config.json` is the live routing source of truth.

Automate useful component, seam, integration, end-to-end and smoke checks as early
as practical. Aim to require no human UAT for behavior that automation can observe
reliably. Exercise real public/native/package/installed-consumer paths as they
exist, with independent expectations and meaningful negative controls. Temporary
or throwaway verification is acceptable; retain a recurring check in the canonical
local command or CI when its ongoing feedback justifies maintenance and runtime.
Do not invent low-value tests merely to label manual reasoning automated.

Before handing verification to the owner, exhaust useful authorized automation
and record what it observes, what remains unobserved, and the concrete reason a
human is essential. Manual semantic review can remain explicit evidence; missing
hardware, rights or platform evidence stays missing. Record durable verification
dispositions and their change triggers so later phases do not repeat settled
questions without new evidence.

Whenever CI runs, and during CI/CD or release preparation, inspect measured
critical-path time, duplicate setup/build/test work, fetches and matrix cost.
Apply low-risk improvements that retain distinct failure coverage; add caches,
concurrency or permanent jobs only for demonstrated recurring value. Publication,
paid services and releases remain governed by the explicit stops below.

## Verification and performance

- Automate useful checks at component, headless-runner, package and installed
  consumer boundaries as each exists. Keep one canonical fast local command
  aligned with the fast CI path.
- Use pinned and rights-reviewed diagnostics, fresh isolated state, fixed
  logical input at named guest-time boundaries, bounded execution, semantic
  guest-progress assertions, and separate guest time, raw video, raw audio,
  and host presentation.
- Include negative controls for wrong expected results, missing or malformed
  output, timeout, boot/guest failure, crash, and harness failure. Report
  skipped evidence distinctly.
- Maintain fixture provenance: source and revision, build recipe/toolchain,
  digest, boot/profile prerequisites, license/notices, redistribution rights,
  and expected-result source. A digest or repository license is not a rights
  grant for generated binaries or embedded material.
- Measure correctness and performance separately. Benchmark named workloads
  with correct outputs held constant. After CI, inspect measured critical-path
  time, duplicate setup/builds, fetches, matrix cost and redundant evidence.
  Change caches or concurrency only when measured gains preserve distinct
  failure coverage.
- At milestone close, keep main green, triage open PRs, update roadmap and
  lessons, and target a release from the exact tested artifact when the
  project's license, visibility, content rights, qualification and release
  authority allow it. GSD milestone numbers and software versions are
  separate.

## Process brakes

These brakes are adopted so later phases do not re-litigate evidence scope or retry
blindly. They are recorded in the phase's
[process-brakes measurement](phases/32-boundary-process-brakes-and-determinism-floor/32-PROCESS-BRAKES.md).

- **Diagnosis-bounded retries.** A retry is authorized only after a diagnosis names the failure cause.
  The numeric repair budget is a hard ceiling and never the stop rule; a retry that has no named
  cause is not authorized even when budget remains.
- **Gate identity.** Gate records carry an opaque run UUID (`invocation_id`), the commit
  SHA the gate ran against, and the measured elapsed time. The same opaque ID is passed
  to headless children as `VS_CHECK_RUN_ID` so an evidence record identifies its exact
  invocation.
- **Evidence scope.** The project verification digest excludes planning prose and keeps a
  separate immutable plan digest. STATE stays a short digest with its history archived;
  bookkeeping is measured against the 45% milestone-close rule.

## Explicit owner stops

- Protected firmware/boot ROMs, commercial discs/tracks, saves, cartridge
  dumps, test fixtures, or SDK material without documented permission.
- Physical console measurement or testing with owner-held hardware or files.
- PII, credentials, private paths, destructive public-history rewrites, or
  deleting a repository or release.
- Paid services beyond an explicitly authorized budget.
- First publication, repository visibility, license, release channel, and any
  other material choice that remains open in project-owned decisions.
- Any new action outside delegated scope that materially changes goals,
  authority, rights, risk, or cost.

Research and local implementation can continue while a material publication or
qualification decision is open. Preserve each concrete stop and identify its
owner and next action; do not let one blocked route stop unrelated authorized
work.

## Diagnostic repair lessons — Phase 10

The first owner-renewed cycle was consumed by a strict compiler failure and an
incorrect test oracle requiring NSEvent object identity. Actual held-input change
was observed while identity matching reported no receipt. Retain exact failed
predicate operands and event/guest-boundary observations before extending native
synchronization checks. A fixed wall-clock wait and an event-object identity
assumption do not establish actual responder delivery. Prefer the observed
production state change plus stable receipt fields across AppKit dispatch paths.

Define a renewed budget's counted unit before starting it; never narrow its
meaning retroactively after a failure. A proposed future cycle may distinguish
compile preparation from end-to-end diagnostic runs only with explicit owner
authority. Preserve all exhausted records and stops. Repeated approval friction
is a reason to improve preflight and diagnostic evidence, not bypass a limit.

## Diagnostic selection lesson — Phase 12

A headless-only review-fix CTest selection accidentally included an installed
validator whose required setup inserted `installed_consumer`. That setup attempted
an AppKit observation before background-safe automation existed. The selection
was interrupted, the failed child was reported reaped, and process inspection
found no attributable test/app process remaining. Activation/focus was not
observed and no native success or renewed allowance is claimed.

AppKit OFF controls the source build, not every copied consumer created by a
fixture. Headless-only selections now exclude automatic fixtures, omit installed
validators and are inspected with `ctest -N` first, as recorded in AGENTS.md.
Native work stays stopped until the authorized background adaptation is in place;
headless implementation, review and scoped checks continue. Preserve existing
rights, authority, deadline and historical-budget stops.

## Verification efficiency lessons — Phase 14

- Prefer actual AppKit policy postconditions over a policy setter's return alone.
  Unavailable desktop-service policy is a failed prerequisite; it never permits
  an activatable fallback. Preserve Prohibited/windowless automation.
- Give offline mutable test trees a quiet, build-owned temporary parent when
  strict descriptor walks snapshot ancestor metadata. Shared temporary-directory
  churn was measured to preempt leaf reads; keep protected-reader checks intact.
- Confirm apparent missing capture content against decoded artifact bytes before
  changing rendering. A preview discrepancy alone did not establish missing PNG
  content. Keep independent ready-status, raster, shell and bounded PNG checks.
- After a known failure, reversible archival of exact attributable stale generated
  artifacts and a bounded relevant retest proceed within existing authority.
  Confirm no live owner first. Do not hand routine cleanup back for approval.
  Source/invocation safety changes still require the current-source preflight;
  historical stops and exact deadlines remain unchanged.

## Owner approval — public release cadence and libretro priority, 2026-12-10

The owner directed a public Linux x86_64 preview delivered as a **libretro core for
RetroArch** (the Steam Deck route), licensed **Apache-2.0**, with the full local history
published to the existing public GitHub repository (`szTheory/virtuasaturn`) after a
privacy/secret/rights audit. The owner clarified the release cadence: **at the end of every
milestone, clean up and publish a release**, so each milestone delivers incremental value and
the releases are exercised. The first release is special (LICENSE/NOTICE, full-history audit,
first libretro core); later releases are incremental.

Each release gate: milestone audit and verification passed; clean tree; public-release audit
of the new diff (full-history audit once, then incremental); release artifact(s); `SHA256SUMS`;
install/launch instructions; honest limits in the notes. The honest limits for the first core:
no retail Saturn disc, BIOS/firmware, or commercial-game compatibility until the disc path
exists; the core runs the authored direct-load demo. The owner will smoke-test their own Saturn
discs only once the disc path exists. No firmware, disc image, save, or other rights-bearing
content is committed, shipped, or put in public CI. This direction authorizes the first
publication, push, tag and release; existing rights, hardware, paid-service and
protected-content stops remain in force.

Release versioning is separate from the GSD milestone id; the first preview is `v0.1.0` with
the milestone mapping stated in its notes.

## Owner approval — pre-publication history scrub, 2026-12-11

Asked how the first release should handle private home paths in local-only history — 6 tracked
planning files at HEAD and local-only commits containing the owner's absolute home path,
while `origin/main` holds only a benign `/Users/example/...` placeholder — the owner selected
**"Scrub history, then publish"**: before the first push, rewrite the local-only history to
replace the owner's absolute home-path prefix with `/Users/example/...`, keep a backup bundle outside the repository,
then push the scrubbed full history and create `v0.1.0`. This authorizes one destructive local
history rewrite limited to private-path replacement; it does not authorize rewriting
`origin/main`, deleting refs or releases, or publishing protected content. Pre-scrub commit SHAs
are historical; planning records cite them as pre-scrub identifiers, and the backup bundle is
the mapping source. Existing rights, hardware, paid-service and protected-content stops remain.

