## ISSUES FOUND

**Phase:** Original Game and AppKit Play  
**Plans checked:** 2  
**Issues:** 0 blockers, 1 warning, 0 info

### Coverage Summary

| Requirement | Plan(s) | Status |
|---|---|---|
| EVID-02 | 09-01 | Covered: offline original build, final manifest and independent expectations |
| PLAY-02, PLAY-03 | 09-01, 09-02 | Covered: guest-owned rules and public/native play, win and restart |
| HOST-02, HOST-03, HOST-04, HOST-05 | 09-02 | Covered: actual AppKit route, lifecycle, capture and guest-time invariance |

### Plan Summary

| Plan | Tasks | Max files/task | Wave | Structure |
|---|---:|---:|---:|---|
| 09-01 | 3 | 5 | 1 | Valid |
| 09-02 | 3 | 5 | 2 | Valid; depends on 09-01 |

Goal-backward review found guest rules, state, pixels, terminal result and restart assigned to SH-2/RAM; public-C checks use literal semantic and pixel expectations. Native work uses the production `NSApplication` → `NSWindow` → `NSView` responder route and captures that view, while checking guest memory/raw frames separately. Focus loss, reset, fault disablement, close/reap, fixed guest-time variants and actual app launch are planned. AppKit/Objective-C is Apple-only; the portable core remains C-only. Phase 10 installed relocation and the recorded rights, physical input/display and hardware boundaries stay out of scope.

The dependency graph is acyclic and wave-consistent. Must-have links are implemented by task actions. Context decisions are covered; deferred ideas are excluded. The research responsibility map, UI contract, existing project instructions and pattern map are reflected. Validation has automated commands and stated failure directions for every task; the three-task waves have no sampling gap. No open research questions or review feedback artifact was present. Estimates are 43k/44k against a 100k budget, both low confidence; no over-budget result.

### Warning — bounded

**[scope_sanity] Each plan stays within the per-plan file/context target.** Plan 09-01 lists 10 distinct `files_modified`, at the documented 10-file warning threshold. Its three sequential tasks each own at most five files, and its 43k estimate is below the 100k budget (low confidence). The practical concern is added per-plan context/review load; splitting this cohesive sequence would add a handoff without creating an independent boundary. **Disposition:** warning recorded; retain the current sequence under the task-level five-file bound.

### Structured Issues

```yaml
issues:
  - plan: "09-01"
    dimension: "scope_sanity"
    severity: "warning"
    required_property: "Each plan stays within the per-plan file/context target"
    description: "The plan declares 10 distinct files_modified, reaching the documented warning threshold; tasks are sequential and each owns at most five files, with a low-confidence 43k estimate against a 100k budget."
    fix_hint: "If implementation shows the file footprint increases context load, reduce the plan footprint or split at an independent boundary."
```

### Recommendation

No goal, requirement, wiring or execution-structure blocker found. The scope warning is bounded by the sequential three-task structure and per-task file cap; the orchestrator records it without adding a plan split.
