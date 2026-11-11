# Roadmap: VirtuaSaturn

## Completed Milestones

- ✅ **v1.1 Rights-cleared playable Saturn route** — Phases 6–10, nine plans and all 24 requirements completed locally 2026-11-10; [roadmap](milestones/v1.1-ROADMAP.md), [requirements](milestones/v1.1-REQUIREMENTS.md), [audit](milestones/v1.1-MILESTONE-AUDIT.md), [phase records](milestones/v1.1-phases/), [retained observations](milestones/v1.1-evidence/README.md).
- ✅ **v1.0 Diagnostic Proof** — Phases 1–5, eight plans completed locally 2026-11-10; [roadmap](milestones/v1.0-ROADMAP.md), [requirements](milestones/v1.0-REQUIREMENTS.md), [audit](milestones/v1.0-MILESTONE-AUDIT.md), [phase records](milestones/v1.0-phases/).

## v1.2 — Guest-driven VDP1 graphics and play

Owner approved Phases 11–14 on 2026-11-10. Deliver bounded guest-controlled VDP1 RGB sprites and framebuffer lifecycle, compose the displayed sprite surface with VDP2 NBG0, and prove reusable behavior through an independent diagnostic and a distinct original playable guest. Phases 11–13 are implemented and verified; autonomous execution continues at Phase 14. v1.2 is a local engineering identifier, not a software release.

The [approved synthesis](research/v1.2-scope/SUMMARY.md) governs scope and supersedes conflicting preliminary research. The fourteen Phase 11–13 [requirements](REQUIREMENTS.md) are complete; installed/background-host qualification is pending.

## Phases

- [x] **Phase 11: Graphics profile and diagnostic seam** - Discoverable public graphics contract, executable compatibility baseline and reproducible diagnostic seam. (completed 2026-11-10)
- [x] **Phase 12: Bounded VDP1 drawing and framebuffer lifecycle** - Guest-driven normal RGB sprites, source-backed erase/start/swap and finite device work. (completed 2026-11-10)
- [x] **Phase 13: VDP2 composition and original graphics play** - Complete composed frames and a distinct original guest with interaction, ending and replay. (completed 2026-11-11)
- [x] **Phase 14: Installed and background host qualification** - Independent packaged-consumer proof and acceptance of background-safe native automation. (completed 2026-11-11)

## Phase Details

### Phase 11: Graphics profile and diagnostic seam

**Goal**: Public consumers can discover the admitted graphics contract and run a reproducible diagnostic baseline while prior profiles retain their established behavior.
**Depends on**: Phase 10 (completed v1.1)
**Requirements**: GPROF-01, GPROF-02, GPROF-03
**Success Criteria** (what must be TRUE):
  1. A public consumer obtains the implemented graphics profile identity, synthetic time policy, unavailable features and finite CPU/device work limits through discoverable public behavior.
  2. Executable baseline observations reproduce existing profile IDs, v1.1 guest/frame semantics and refusal/accounting policies against an explicit preservation table.
  3. A developer builds the original command diagnostic from recorded source/provenance and exercises its admitted baseline through public load/advance/read calls; independently authored lifecycle and literal pixel vectors are available for drawing assertions activated in Phase 12.
**Plans**: 2/2 plans complete

Plans:
- [x] 11-01-PLAN.md — Public graphics profile, finite work policy and executable preservation.
- [x] 11-02-PLAN.md — Original source-built public diagnostic and independent pending drawing vectors.

Phase 11 resolves exact register admission/widths, lifecycle sequencing, controls, quotas, CPU/device ordering, completion observation and publication cadence through source-backed discussion/research. It delivers running discovery/baseline/build seams, not documentation alone. Drawing behavior is completed in Phase 12. Use a durable named graphics profile if prior observable semantics change; profiles share one canonical implementation.

### Phase 12: Bounded VDP1 drawing and framebuffer lifecycle

**Goal**: Guest code produces bounded normal RGB sprites through admitted VDP1 memory, controls and drawing/display buffers, with deterministic faults and no partial successful output.
**Depends on**: Phase 11
**Requirements**: DRAW-01, DRAW-02, DRAW-03, DRAW-04, DRAW-05
**Success Criteria** (what must be TRUE):
  1. Public diagnostic observations show guest access to bounded VDP1 VRAM and admitted registers with specified width/alignment and initialized reset/reload state.
  2. Guest controls determine source-backed drawing start, erase, drawing/display ownership and buffer switching; idle produces no drawing and incomplete work never becomes displayed.
  3. Sequential normal RGB sprite commands and an end marker produce independently expected pattern pixels for multiple source addresses and sprite instances.
  4. Zero-work, tiny-partition and maximum-work advance requests obey finite CPU/device envelopes covering command traversal, pattern reads, pixel writes and erase, with the composition budget explicitly bounded for Phase 13.
  5. Unsupported active commands/configurations, invalid ranges and exhausted limits produce the specified deterministic guest/device faults without exposing partial work as a new successful frame.
**Plans**: 2/2 plans complete

Plans:
- [x] 12-01-PLAN.md — Canonical bounded VDP1 drawing, raw framebuffer reads and erase/change lifecycle.
- [x] 12-02-PLAN.md — Active source-built diagnostic, independent pixel vectors and bounded failure controls.

### Phase 13: VDP2 composition and original graphics play

**Goal**: Consumers can view complete RGB555 sprite/background composition and reproduce a distinct original guest's input-driven interaction, ending and replay.
**Depends on**: Phase 12
**Requirements**: COMP-01, COMP-02, COMP-03, GPLAY-01, GPLAY-02, GPLAY-03
**Success Criteria** (what must be TRUE):
  1. The admitted VDP2 configuration composes the displayed VDP1 RGB sprite surface with NBG0 using source-supported priority; literal pixels distinguish transparency, opaque RGB black, background visibility and sprite overlap, with explicit disabled/unsupported-active outcomes.
  2. Copied RGB555 output contains only completed frames with correct identity; host refusals leave caller storage unchanged and drawing faults retain the last valid frame and its identity.
  3. A distinct original guest or named graphics variant owns sprite commands, input-driven interaction, an ending and replay without host-side rules or drawing.
  4. Equal logical input schedules at equal guest boundaries reproduce equal semantic results and complete raw frames across regular and irregular advance partitions, within the admitted work envelope.
  5. Reset/reload discards in-flight device work and stale sprite state; an independently expected diagnostic command sequence absent from gameplay also succeeds, demonstrating behavior without fixture recognition.
**Plans**: 2/2 plans complete
**UI hint**: yes

Plans:
- [x] 13-01-PLAN.md — Bounded composition, atomic copied output and active independent diagnostic.
- [x] 13-02-PLAN.md — Separate original graphics guest, fixed-input play/replay and public deterministic evidence.

### Phase 14: Installed and background host qualification

**Goal**: Independent packaged consumers reproduce diagnostic and graphics-play behavior, and necessary native host observations run without taking focus under measured acceptance checks.
**Depends on**: Phase 13
**Requirements**: GQUAL-01, GQUAL-02, GQUAL-03, GQUAL-04
**Success Criteria** (what must be TRUE):
  1. One installed/relocated public consumer route reproduces independent diagnostic and graphics-play expectations against the packaged canonical core.
  2. Wrong-pixel/semantic and malformed/limit/fault controls detect the intended failures; existing package/process controls retain their distinct coverage without duplicate setup.
  3. Automated host/test launch defaults to background operation, ordinary interactive use remains usable, and the necessary production-view smoke observes the new route without taking focus.
  4. Relevant native/sanitizer canonical checks establish prior-route regression and new-route acceptance, with measured stage costs, coverage dispositions and concrete triggers for revisiting omitted checks retained.
**Plans**: 3/3 plans complete

Plans:
- [x] 14-01-PLAN.md — Compile windowless production-view automation and safe launch defaults
- [x] 14-02-PLAN.md — Integrate compact installed graphics consumers and current canonical evidence
- [x] 14-03-PLAN.md — Observe guarded background smoke and qualify native/sanitizer installed routes
**UI hint**: yes

## Execution and Verification Constraints

- Background launch is standing policy from the first phase. Until AppKit automation is background-safe, Phases 11–13 use focused headless checks. Adapt activation before any native/canonical check that could take focus; full native checks require background capability. Phase 14 accepts the adaptation; it does not postpone the policy. A timeout never authorizes activation, and old diagnostic repair budgets remain closed.
- Preserve prior profile IDs, v1.1 fixture behavior and existing refusal/accounting contracts. Keep one canonical deterministic machine separate from host clocks, files, physical input and presentation; no new runtime dependency by default.
- Automate useful component/public/guest-to-frame observations early with independent literal expectations. Reuse existing package/process controls and unchanged input/responder evidence. Retain recurring checks for useful feedback; measure costs before adding caches, concurrency or matrices.
- No routine human UAT is expected for automatable software claims. Hardware accuracy, physical keyboard/scanout, broader hosts, normal firmware/CD/retail boot and audio remain unqualified. Rights, owner files/hardware, paid services, hosted CI, license/visibility/publication/release and other material authority stops remain in [AUTONOMY.md](AUTONOMY.md).
- Exact admission, control and accounting choices remain Phase 11 work. Materially broader timing or scope needs a scope decision. No polygons, scaled/distorted sprites, palette/CRAM, blending, general branching/interrupts, cycle accuracy, stable ABI or mandatory LibFuturo adoption is added.

## Progress

Execution order: 11 → 12 → 13 → 14. Phases 11–12 are verified complete; Phase 13 has both plans executed, with parent reviews and independent verification next.

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 11. Graphics profile and diagnostic seam | 2/2 | Complete    | 2026-11-10 |
| 12. Bounded VDP1 drawing and framebuffer lifecycle | 2/2 | Complete    | 2026-11-10 |
| 13. VDP2 composition and original graphics play | 2/2 | Complete    | 2026-11-11 |
| 14. Installed and background host qualification | 3/3 | Complete    | 2026-11-11 |

**Coverage:** 18/18 requirements mapped exactly once; no orphaned or duplicate mappings.
**Next entry:** Parent reviews current source and exact invocations before 14-03 bounded background smoke and installed/native qualification. Keep the native gate closed until that review; no further roadmap approval is required.
