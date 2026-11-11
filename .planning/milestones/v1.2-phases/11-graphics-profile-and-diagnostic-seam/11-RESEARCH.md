# Phase 11 implementation research synthesis

**Recommendation:** Proceed with the context decisions. Source facts and model choices are separated in [lifecycle research](11-LIFECYCLE-RESEARCH.md); current source observations and the preservation table are in [compatibility research](11-COMPATIBILITY-RESEARCH.md). [Adversarial findings](11-ADVERSARIAL.md) are accepted through explicit device progress while sleeping, live-memory ordering, word-only registers and private publication staging.

## Decisions and rejected alternatives

| Question | Selected default | Rejected alternative / reason |
|---|---|---|
| Identity | New profile 4, canonical shared implementation | Extending profile 3 risks changing time/frame/fault behavior |
| Lifecycle | Explicit start, END, manual erase-front, then completed change | Unconditional scratch clear hides guest controls |
| Work | Resumable one-unit-per-timestamp device progress and finite list/pixel caps | Whole render inside CPU dispatch hides work and can strand sleeping CPU |
| Publication | Stage complete frame; replace bytes and identity together | Incremental public writes destroy retained good output on fault |
| Register widths | Explicit word-only VDP1 register contract | Implicit adjacent longword effects are difficult to validate transactionally |
| Fixture | Original independent diagnostic; keep v1.1 game unchanged | One fixture cannot demonstrate reusable device behavior |

The provisional one-unit quota in compatibility research is selected as the simplest reviewable finite model; hardware timing is unqualified. Exact per-list limits are implementation policy to freeze in typed metadata and docs in Phase 11, before engine implementation.

## Validation Architecture

Use CMake/CTest with VS_ENABLE_APPKIT=OFF in build/graphics-headless; no new dependency. Quick checks cover profile discovery/preservation and public diagnostic markers/refusal sentinels; the existing selected headless regression route covers CPU, input, VDP2 and media invariants. Drawing vectors are retained but explicitly inactive until Phase 12. Fixture builds run offline with repeat-build/provenance verification. Test zero/max/over-limit tick requests and unsupported profile/output sentinels. Existing installed controls are reused in Phase 14 after background-safe automation.

## Edge probe and prohibition recall

The deterministic GPROF probe classified discovery and preservation as unclassified; keep both as explicit flagged planning assumptions until their typed metadata/preservation rows are enumerated. Diagnostic boundary/precision edges resolve to copied-size/alignment/cap admission, zero/max/over-limit advancement and integer-only counters. The planner must carry these predicates into must_haves without silent drops.

Recall considered misleading hardware claims, protected diagnostic assets, implicit publication, private data, lost old profiles, unbounded work, fixture recognition, output mutation, host focus and ABI promises. Existing project scope/authority constraints own claims/rights/publication/privacy/focus; ordinary correctness owns compatibility/bounds/mutation. No additional bespoke prohibition beyond the explicit project constraints was minted. Keep source/manual facts distinct from model policies in the delivered public docs.

## Scope and evidence limits

No new API service, AI integration, UI or schema is involved in Phase 11. LibFuturo remains an experimental future consumer consideration; use the existing copied RGB555 C API and add no dependency or stable ABI promise. No protected asset/hardware/native check is needed. Source-backed interface behavior is not measured Saturn timing or hardware accuracy.
