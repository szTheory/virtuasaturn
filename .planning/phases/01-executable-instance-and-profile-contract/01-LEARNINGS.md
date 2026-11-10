# Phase 1 Learnings

- A lifecycle-only executable is useful evidence for ownership and refusal semantics, but cannot qualify guest CPU/RAM isolation or Saturn hardware.
- Keep unavailable output descriptors and future API requirements visibly distinct from executable support. Unknown current LibFuturo source must block adoption only.
- Generated MVP roadmaps need user-story-formatted goals before final verification; validate that format at creation rather than discovering it at closeout.
- Keep source-to-plan coverage separate from the external API COVERAGE.md applicability artifact. The latter requires a recognized no-integration declaration when no external API is consumed.
- Reuse focused independent source review when code is unchanged. Document semantic review honestly instead of manufacturing prose tests to label everything automated.
- Resolve authorization conflicts against the concrete action. Explicit owner approval permitted local Phase 1 main-branch commits; it did not authorize publication or future scope. Preserve real history rather than reconstructing nonexistent RED/GREEN commits.
- Research and review output took substantially longer than native checks. For later small C slices, cap investigations to decision-relevant evidence and concise artifacts, avoid duplicate role/context loading, and measure before adding caches or concurrency. Native check durations are test evidence, not an emulator performance benchmark.
