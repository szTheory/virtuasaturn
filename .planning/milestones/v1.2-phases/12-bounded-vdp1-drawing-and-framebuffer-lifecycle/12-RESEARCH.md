# Phase 12 research synthesis

**Recommendation:** Implement the frozen contract with resumable one-unit cursors and the narrow source-backed CPU drawing-framebuffer read seam. [Engine research](12-ENGINE-RESEARCH.md) pins the [VDP1 map/ownership source](https://www.infochunk.com/saturn/segahtml_en/hard/vdp1/hon/p02_10.htm), concrete integration and [patterns](12-PATTERNS.md). [Adversarial review](12-ADVERSARIAL.md) is accepted with the clarifications below. This is a delta to Phase11 research, not a repeated hardware survey.

| Question | Selected reversible policy | Alternative rejected |
|---|---|---|
| Observe actual sprite pixels before compositor | Guest/public raw READ of bounded CPU drawing framebuffer 05c80000..05cbffff, following drawing owner | Counters/status alone do not establish literal pixels; a private renderer bypass would weaken public evidence |
| Change vs host output | Phase12 swaps ownership; Phase13 alone composes/publishes | Fake composition or available complete frames in12 would misstate capability |
| Resumability | Persist command words/read latch/write/erase cursor and charge one eligible unit afterCPU | Bulk command/render/erase hides work and can strand sleep |
| Fault attribution | Appended typed graphics/device causes with truthful address/provenance | Async device faults must not pretend a CPU instruction failed |
| Limit controls | Exercise reachable exhaustion and prove redundant bound relationships | A separate impossible max+1 guest for each redundant counter is not evidence |

The framebuffer window reads only the current drawing side; after swap it reads the cleared former front. Assertions must not claim direct CPU display-side access. It is raw diagnostic memory, so it does not alter the completed-frame API's atomicity contract. WORD-only register rules remain separate from admitted VRAM/framebuffer data widths; document/test the exact read windows and rejection edges. No CPU framebuffer write path is needed by this scope.

Counter relationships are part of the proof: 16 fetched words/record; writes<=reads; one erase<=surface capacity; total<=sum category caps. Test max/over-limit reachable list/source work and exact maximum erase; retain cross-stage totals. Composition and its final aggregate publication are Phase13 acceptance. Any adversarial wording demanding independently unreachable overflows is resolved by these relationships plus real reachable controls, without reducing the finite envelope.

## Validation Architecture

Use existing C17 CMake/CTest, offline twice-built authored fixture, bounded runner and new/extended public contracts in build/graphics-headless with VS_ENABLE_APPKIT=OFF. Activate independent surface/lifecycle and work/drain/mutation/reset assertions; preserve composition as pending13 and old profile/original-game regressions. Test literal words through actual guest loads/public memory reads and fail-sensitive wrong-pixel controls. Existing test-only near-uint64 counter setup can isolate overflow; guest rendering must use real guest paths. Map DRAW01..05 to exact automated commands/failure signals in plans. No routine human UAT or native launch is required.

## Edge and prohibition disposition

The compiled edge probe produced DRAW01/02/03 unclassified; retain flagged assumptions until exact bus/lifecycle/literal pixel predicates are enumerated and observed. DRAW04 interruption/concurrency resolves to serialized caller ownership, persisted cursors and chunk equivalence; no concurrent-instance API safety promise is added. DRAW05 adjacency/empty/ordering resolves to last valid/misaligned/crossing spans, END-only/zero-dimension/missingEND and overlap/first-fault ordering. Planner lifts each into explicit truths; no silent drops. Recall candidates (unboundedwork, hiddenpartialframes, oldprofilechanges, fixturebypass, unsafeaccess) are ordinary correctness/security covered by contracts/review; existing rights/privacy/publication/focus and synthetic-evidence constraints remain explicit. No additional bespoke prohibition or authority is minted.

## Evidence limits

Source-backed addresses/control meanings remain distinct from synthetic progress/latch/quota policy. No hardware arbitration, scanout, audio, normalboot, general interrupts, broader commands or new runtime dependency is introduced. Phase11 source facts are fresh and reused; research stops because further alternatives do not change this recommendation.
