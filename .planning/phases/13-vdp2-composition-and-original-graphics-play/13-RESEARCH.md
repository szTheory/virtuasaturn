# Phase 13 research synthesis

**Recommendation:** Implement the [bounded compositor](13-COMPOSITION-RESEARCH.md) and a separate named original-four-cell graphics variant, following the [play/adversarial pass](13-PLAY-ADVERSARIAL.md), [patterns](13-PATTERNS.md) and independently checked [UI contract](13-UI-SPEC.md). All changes remain within the approved scope and shared canonical machine.

| Question | Selected default | Rejected alternative / consequence |
|---|---|---|
| Compositor work/publication | One charged row-major visible pixel/timestamp into private alternate output; O(1) buffer-index publication plus identity at final pixel | Whole-frame pass/copy at guest transition hides work; partial writes corrupt previous good output |
| Sampling | Validate/latch active register tuple before accepted change; background pixels live afterCPU; later register writes apply next transaction | Full background snapshot adds uncharged work; uncontrolled live config changes make admission ambiguous |
| Disabled outcomes | TV display off -> complete black; NBG0 off plus valid sprites -> sprite-only; active unsupported tuple faults | Blank success for unsupported active modes misstates support |
| Graphics play | Separate source/manifest graphics variant reuses original project-owned four-cell rules and authors actual sprite commands/artwork | Editing legacy fixture loses preservation; host rendering/rules violate core boundary |
| Input/work schedule | Fixed absolute first boundary2097152 and step524288 recommended; prove guest stage waits/action completion fit it | Deriving timestamps from completion/wall time prevents independent partition comparisons |

The fixed active sprite priority2 over NBG0 priority1 remains the source-backed tuple. Do not add palette, tie-priority, blending or broader layer support. RGB bit15 selects opaque sprite; 8000 is black and0000 transparent. Validate unsupported active encoded pixels/config before new publication. Existing profile3 frame cadence/refusals remain unchanged. Profile4's planned capability progression updates stage/video availability without renumbering IDs or changing profiles1–3.

The guest uses finite explicit waits for erase/composition and EDSR for drawing where useful; choose measured instruction-derived waits for each stage, not an arbitrary whole-transaction delay that exceeds input spacing. A checkpoint's semantics and complete frame must agree at the fixed boundary. Reuse existing public record and negative-control patterns, not an extra host state machine. At least one diagnostic row-end/overlap sequence stays absent from gameplay and succeeds through the same generic engine.

## Validation Architecture

C17 CMake/CTest, existing offline repeat-build tooling, actual guest/public paths. Headless guard: AppKit OFF, fixture exclusions and inspected -N list; omit installed validators, use graphics_legacy_game directly. Public compositor tests activate retained literal vectors, exact completion/identity/cursor bounds, disabled/unsupported distinction, after-valid-frame faults/canaries, live unread background mutation/config latching and reset/reload cancellation. New graphics-game consumer uses independent literal state/pixels and complete raw frame equality at equal boundaries under regular/irregular partitions; actual wrong semantic/pixel controls fail sensitively. Provenance records bind source/product/recipe and actual measurements without making hashes correctness or rights grants. No native UI launch or routine human UAT in13.

## Edge and UI-state coverage

Compiled requirement probe: COMP01 and GPLAY01/02/03 unclassified stay explicit flagged assumptions until concrete composition/guest/partition/reset predicates pass. COMP02 adjacency/empty/ordering resolves to crop/overlap, transparent-vs-black/disabled layers and sequential sprite/priority semantics. COMP03 interruption/concurrency resolves to serialized handles, persisted staging/cursors and refusal/partial/fault publication invariants. All8 surfaced rows must be authored as truths or visible assumptions. The compiled UI probe's23 rows are explicitly resolved in UI-SPEC, including loading/error/partial/zero-one-many; no backstop/dismissal. Recall found no extra bespoke prohibition beyond explicit rights/privacy/background/synthetic-evidence scope and ordinary correctness/security constraints.

## Evidence limits

Primary VDP1/VDP2 interface facts are fresh from11/12 and cited directly in compositor research; no repeat survey is needed. Sampling/cadence/reset/disabled subset are declared model policies, not hardware timing/scanout. Installed/native/background acceptance remains14. No new dependency, protected content, audio, normalboot or publication authority is introduced.
