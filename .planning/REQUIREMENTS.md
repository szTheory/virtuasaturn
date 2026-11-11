# Requirements: VirtuaSaturn v1.2

**Defined:** 2026-11-10
**Milestone:** Guest-driven VDP1 graphics and play
**Core value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.

## v1.2 Requirements

Owner approved these requirements and the four-phase scope. Completion requires implementation and relevant independent verification; approval is not an execution result.

### Graphics profile and diagnostic

- [x] **GPROF-01**: A public consumer identifies the admitted graphics profile, synthetic time, unavailable features and finite work limits.
- [x] **GPROF-02**: A compatibility table and executable baseline checks preserve existing profile IDs, v1.1 frame/semantic behavior and refusal/accounting policies.
- [x] **GPROF-03**: An original source-built command diagnostic has provenance and independently authored lifecycle/pixel expectations; it uses the public load/advance/read boundary.

### Guest-driven VDP1 drawing

- [x] **DRAW-01**: Guest memory accesses reach bounded VDP1 VRAM and the admitted registers with specified width/alignment and reset/reload initialization.
- [x] **DRAW-02**: Guest controls determine admitted drawing start, erase, drawing/display ownership and buffer switching; idle does not draw and incomplete work does not become displayed.
- [x] **DRAW-03**: Sequential normal RGB sprite commands and an end marker produce expected pattern pixels for multiple source addresses and sprite instances.
- [x] **DRAW-04**: Command traversal, pattern reads, pixel writes, erase and composition have finite limits and a documented work envelope per advance request, including zero work and tiny partitions.
- [x] **DRAW-05**: Unsupported active commands/configurations, invalid ranges and exhausted limits produce specified deterministic guest/device faults without publishing a partial/new successful frame.

### VDP1 and VDP2 composition

- [x] **COMP-01**: The admitted VDP2 sprite/background configuration composes RGB sprites and NBG0 according to source-supported priority behavior.
- [x] **COMP-02**: Literal expectations distinguish transparent pixels, opaque RGB black, background visibility and sprite overlap; disabled and unsupported active configurations have explicit outcomes.
- [x] **COMP-03**: The copied RGB555 frame API exposes only completed frames with correct identity; host refusals preserve caller storage and the last valid frame retains its identity after a drawing fault.

### Original graphics play

- [x] **GPLAY-01**: A separate original guest or named graphics variant uses guest-owned sprite commands, input, interaction, an ending and replay without host-side rules or drawing.
- [x] **GPLAY-02**: Equal logical input schedules at equal guest boundaries produce equal semantic results and complete raw frames under regular and irregular advance partitions.
- [x] **GPLAY-03**: Reset/reload clears in-flight device work and stale sprite state; at least one diagnostic command sequence is absent from gameplay and works without fixture recognition.

### Installed and background host qualification

- [x] **GQUAL-01**: One installed/relocated public consumer route reproduces both diagnostic and graphics-play expectations against the packaged canonical core.
- [x] **GQUAL-02**: Required wrong-pixel/semantic and malformed/limit/fault controls fail sensitively; existing package/process controls are reused instead of duplicated.
- [x] **GQUAL-03**: Automated host/test launch runs in the background by default, preserving ordinary interactive use; necessary production-view smoke observes the new route without taking focus.
- [x] **GQUAL-04**: Relevant native/sanitizer canonical checks establish regression and new-route acceptance; measured stage costs, coverage dispositions and concrete change triggers are retained.

## Future Requirements

- Audio generation and host playback with guest-time sample evidence.
- Lawful disc/firmware boot after media, device and fixture prerequisites are resolved.
- Broader graphics modes, interrupts/timing, platforms and current-consumer LibFuturo fit when a concrete workload justifies them.

These directions are deferred, not committed requirements or permission to start another milestone.

## Out of Scope

| Feature | Reason |
|---|---|
| Audio, CD/firmware/retail boot | Separate output/device/fixture and rights prerequisites. |
| Polygons, scaled/distorted sprites, palette/CRAM, blending and general command branching | Keep the admitted normal RGB sprite/lifecycle path verifiable. |
| General interrupts, cycle accuracy and physical hardware claims | Synthetic model policy and software evidence do not establish hardware timing. |
| Extra host platforms, stable ABI and mandatory LibFuturo | No demonstrated consumer or platform requirement for this scope. |
| Publication, hosted CI, protected assets, owner hardware and paid services | Existing owner stops remain unchanged. |

## Execution Constraints

- Preserve v1.1 fixture/profile behavior. Prefer a durable named graphics profile if lifecycle/work accounting changes observable semantics; share the canonical machine implementation.
- Source-backed guest start/erase/draw/swap behavior replaces the preliminary automatic scratch-clear recommendation.
- Bound command, pattern, drawing, erase and composition work under documented advance accounting. Define fault and last-completed-frame postconditions.
- Run useful focused checks early; adapt automated AppKit activation before any native check. Until background operation exists, use focused headless checks rather than starting focus-taking canonical tests. GQUAL-03 is final acceptance of that behavior, not permission to defer the activation policy.
- Historical repair allowances remain closed. Ordinary approved checks retain existing deadlines; new diagnostics cannot borrow old allowances or foreground the app after a timeout.
- No new runtime dependency by default; copied code still needs rights, provenance and maintenance ownership.
- The approved `$gsd-autonomous` run implemented and qualified the scoped software routes; local milestone verification/closeout does not authorize a new milestone.

## Traceability

| Requirement | Phase | Status |
|---|---|---|
| GPROF-01 | Phase 11 | Complete |
| GPROF-02 | Phase 11 | Complete |
| GPROF-03 | Phase 11 | Complete |
| DRAW-01 | Phase 12 | Complete |
| DRAW-02 | Phase 12 | Complete |
| DRAW-03 | Phase 12 | Complete |
| DRAW-04 | Phase 12 | Complete |
| DRAW-05 | Phase 12 | Complete |
| COMP-01 | Phase 13 | Complete |
| COMP-02 | Phase 13 | Complete |
| COMP-03 | Phase 13 | Complete |
| GPLAY-01 | Phase 13 | Complete |
| GPLAY-02 | Phase 13 | Complete |
| GPLAY-03 | Phase 13 | Complete |
| GQUAL-01 | Phase 14 | Complete |
| GQUAL-02 | Phase 14 | Complete |
| GQUAL-03 | Phase 14 | Complete |
| GQUAL-04 | Phase 14 | Complete |

**Coverage:** 18 milestone requirements; 18 mapped; 0 unmapped.

## Sources and Decisions

- [Approved scope synthesis and research](research/v1.2-scope/SUMMARY.md).
- [Standing autonomy and verification policy](AUTONOMY.md).
- [Completed v1.1 requirements](milestones/v1.1-REQUIREMENTS.md).

---
*Last updated: 2026-11-11 after implementation, current canonical qualification and focused reviews; all 18 requirements remain mapped exactly once. Final goal verification and local milestone audit/closeout follow.*
