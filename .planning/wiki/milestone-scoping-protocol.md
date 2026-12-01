# Milestone scoping protocol (owner standing instruction)

**[D] Owner instruction 2026-11-23:** at every new milestone, do this automatically: do not wait to be asked, and do not ask the owner "what do you want to build next" cold. Scope it by fan-out research, then bring one coherent recommendation for approval. The owner's boilerplate prompt is preserved in intent below; the authoritative policy entry is in [AUTONOMY.md](../AUTONOMY.md).

## Procedure
1. **Clean boundary first.** Consume stale handoffs, commit pending config, reconcile STATE/ROADMAP/PROJECT, run `validate.health` and `audit-open`.
2. **Enumerate decision points and candidate routes**, including the previous milestone's "next" hints, the Future Direction list, the rolling priorities page and unqualified boundaries in qualification docs.
3. **Fan out with subagents** (context-window efficiency), one bounded owned output per question/route (about 100 lines, concise deliverable fixed up front). Keep fanning out while new evidence can change the recommendation; stop at diminishing returns.
4. **Per decision, apply breadth and depth through every relevant stakeholder lens**: security, product, software architecture, CPU/timing, rendering/audio, media, portability, host UX, integration, developer operations, plus language/ecosystem specialists as relevant (C, build tooling, macOS). Consider pros/cons/tradeoffs, examples, patterns, antipatterns, best practices, footguns and lessons learned. Research online and other products/ecosystems when useful.
5. **Prefer reputable primary sources**; label source facts, observations, inference, unknowns. Other emulators are non-authoritative cross-checks only (no copyable code). Think independently; do not vote by agent count.
6. **Adversarial pass** at every material choice: the strongest argument against each route (each researcher must write it), then synthesize.
7. **Synthesize one-shot recommendations** coherent with project goals and with each other; apply reversible defaults; record owner decisions, recommendations, defaults and unresolved choices separately.
8. **UI/UX work** additionally considers existing patterns, principle of least surprise, conventions and elegant design.
9. **Cheap consistency checks before long suites**; step back for bottlenecks and low-hanging fruit instead of repeating a slow failing run.
10. **Dependencies:** "another copy and paste is better than another dep". Prefer small, flat trees; adopt a dependency only when its demonstrated capability beats maintenance, security, license and abstraction cost.
11. **Owner gate:** present the ranked options, recommend one, and obtain owner approval of scope and of the roadmap before committing the milestone start (the workflow's approval steps stay in force). Then record the takeaways in this wiki and refresh [rolling-priorities.md](rolling-priorities.md) and ROADMAP.md.

## How v1.3 used it
Four parallel route researchers (audio, graphics breadth, machine fidelity, boot/media), each with ratings and a strongest-case-against; synthesis recommended Audio; owner approved 2026-11-23. A dedicated cross-route adversarial reviewer and per-lens specialist agents were not used in that run; add them when the routes are closer in rating.

## How v1.4 used it
Five parallel researchers (CPU, interrupts, graphics, carried debt, product routes), then a dedicated adversarial reviewer on the draft synthesis, plus short independent checks of two load-bearing claims. The owner approved scope, a time-boxed tool trial and the safety default in one three-question gate, then the roadmap in a second; both gates marked a recommendation. Scope research stood in for the workflow's generic four-researcher step.

Provenance: owner message 2026-11-23 (pasted boilerplate "general for each fan out prompt"); v1.2 precedent in [AUTONOMY.md](../AUTONOMY.md) and [research/v1.2-scope/SUMMARY.md](../research/v1.2-scope/SUMMARY.md). Confidence: high for intent; steps 1 and 11 are this agent's operationalization.
