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
