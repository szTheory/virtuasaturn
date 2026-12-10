# Roadmap: VirtuaSaturn

## Milestones

- 🚧 **v1.8 VDP1 command record and per-sprite priority** — Phases 38-42 (in progress)
- ✅ **v1.7 Indexed-colour sprites, priority, and a visible frame** — Phases 32-37 (completed 2026-12-10)
- ✅ **v1.6 Colour RAM and tile background plane** — Phases 28-31 (completed 2026-12-09)
- ✅ **v1.5 Interrupts and synthetic raster** — Phases 24-27 (completed 2026-12-09)
- ✅ **v1.4 SH-2 instruction set** — Phases 19-23 (completed 2026-12-09)
- ✅ **v1.3 Guest-driven SCSP audio** — Phases 15-18 (completed 2026-11-25)
- ✅ **v1.2 Guest-driven VDP1 graphics and play** — Phases 11-14 (completed 2026-11-11)
- ✅ **v1.1 Rights-cleared playable Saturn route** — Phases 6-10 (completed 2026-11-10)
- ✅ **v1.0 Diagnostic Proof** — Phases 1-5 (completed 2026-11-10)

## Current milestone: v1.8 VDP1 command record and per-sprite priority

**Goal:** Decode the VDP1 command record's control flow and priority fields in profile 9: JP next/assign/skip-next/skip-assign with validated `CMDLINK` targets, and per-sprite priority registers (`SPTYPE`/`PRISA`-`PRISD`) so sprites can sit above and below NBG0 in one frame.

**Shape:** Five phases, 38-42. A research gate that pins the facts and lands profile 9 identity plus the owed contract truth-up, then command-list control, per-sprite priority, the original guest with an independent oracle and mutant ladder, and finally proof and closure. Call/return, 8bpp sprites, NBG1, the timing model, boot Tier 0 and the full observability route are deferred with their blockers named.

**Scope decisions (owner, 2026-12-10):** the VDP1 command record was selected over NBG1 and the observability route; the 142 local commits stay local (no push, tag or release). See [scope synthesis](research/v1.8-scope/SUMMARY.md) and [adversarial review](research/v1.8-scope/ADVERSARIAL.md).

## Phases

- [x] **Phase 38: Research gate, contract truth-up and profile 9 identity** - Pin the command-record and priority facts, land the no-behavior-change contract truth-up, measure the sanitizer load sensitivity, and add profile 9 as a one-way public identity. (completed 2026-12-10)
- [x] **Phase 39: Command-list control** - JP next/assign/skip-next/skip-assign with validated `CMDLINK` targets, decode-time advance, distinct typed faults and one enforced bound. (completed 2026-12-10)
- [ ] **Phase 40: Per-sprite priority** - `SPTYPE` types 0/1, PR bits read from the sprite data, `PRISA`-`PRISD` admission and a per-pixel comparator that places sprites above and below NBG0.
- [ ] **Phase 41: Original guest, independent oracle and mutant ladder** - An original assembly guest drives a jump/skip list and two priorities, an independent Python oracle recomputes the frames, and a copy-tree ladder falsifies each named rule.
- [ ] **Phase 42: Proof and closure** - Final headless/sanitizer gates, preservation digests, `--frame` profile-9 admission, installed fit-or-de-scope, the qualification record and the unobserved boundary.

## Phase Details

### Phase 38: Research gate, contract truth-up and profile 9 identity

**Goal**: Pin the command-record and priority facts before any oracle freezes, land the owed contract truth-up with no behavior change, measure the sanitizer load sensitivity, and add profile 9 as a one-way public identity that preserves profiles 1-8.
**Depends on**: Nothing (first phase of v1.8)
**Requirements**: BND-01, BND-02, BND-03, BND-04, CMD-01
**Success Criteria** (what must be TRUE):
  1. The gate record states the `SPTYPE` types 0/1 and their PR bit positions, the `PRISA`-`PRISD` 3-bit fields, the JP bits 14-12 semantics and the `CMDLINK` address/8 target rule (32-byte aligned, at most `0x7FFE0`) as cited to the manual or labelled model policy, and every remaining unknown is labelled before any oracle freezes; 8bpp and call/return are recorded out with their blockers named.
  2. Profile 9 is a public enum, one-way name and query built on profile 8, and profiles 1-8 keep their behavior and preservation digests except the deliberate identity and test-literal updates.
  3. The contract truth-up lands with no behavior change: the public header comments name profiles 7 and 8, the README test count matches the actual headless gate, and the qualification `--frame` profile list matches the CLI.
  4. The `original_graphics_game_contract` sanitizer load sensitivity is measured and isolated, or recorded with an exact trigger; no time, size or tick bound is raised.
  5. The same-cycle ordering contract and the open timing questions are recorded as documentation only, with no behavior change.
**Plans**: 4/4 plans complete
**Wave 1**
- [x] 38-01-PLAN.md — Freeze the BND-01 command-record and priority facts in `38-GATE.md` with labels, citations and an automated assertion
- [x] 38-02-PLAN.md — Measure the sanitizer load sensitivity and record the docs-only same-cycle ordering contract

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 38-03-PLAN.md — Land profile 9 as an append-only enum, name and query with the registered contract test and count cascade

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 38-04-PLAN.md — Land the comments/docs contract truth-up with no behavior change and add truth-up assertions

### Phase 39: Command-list control

**Goal**: Profile 9 executes JP next/assign/skip-next/skip-assign from the command record, validates `CMDLINK` targets before any fetch, advances at decode time, and reports distinct typed faults within one enforced bound.
**Depends on**: Phase 38
**Requirements**: CMD-02, CMD-03, CMD-04
**Success Criteria** (what must be TRUE):
  1. A profile-9 list executes JP next, assign, skip-next and skip-assign from `CMDCTRL` bits 14-12, with `CMDLINK` interpreted as a VRAM address/8 on a 32-byte boundary.
  2. Every jump target is validated before any fetch (32-byte aligned and at most `0x7FFE0`); an invalid target raises a typed fault distinct from list exhaustion, and neither fault reads outside the `vdp1_vram` array.
  3. The next command address is computed at record decode rather than at pixel finish, so a jump mid-list cannot be advanced by the flat 32-byte rule.
  4. The 4,096-fetched-word cap is the sole enforced list bound and is documented as model policy; the record counter remains reported work info, not an independent bound.
  5. Profiles 1-8 keep the flat single-list END behavior and their preservation digests.
**Plans**: 2/2 plans complete
**Wave 1**
- [x] 39-01-PLAN.md — Decode-time JP next/assign/skip-next/skip-assign with validated `CMDLINK` targets, the two appended fault kinds, and the fetch-site bounds guard

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 39-02-PLAN.md — Sole 4,096-word bound with `LIST_EXHAUSTED`, no record-count bound, and the Phase 39 docs truth-up

### Phase 40: Per-sprite priority

**Goal**: Profile 9 reads per-sprite priority from the sprite data and composes each sprite against NBG0 per pixel, so one frame can place a sprite above and another below the background.
**Depends on**: Phase 39
**Requirements**: PRS-01, PRS-02, PRS-03, PRS-04
**Success Criteria** (what must be TRUE):
  1. `SPTYPE` admits types 0 and 1 with their documented PR bit positions (Type 0 = PR1-PR0 at bits 15-14, Type 1 = PR2-PR0 at bits 15-13), and any other type faults before publication.
  2. `PRISA`-`PRISD` admit their two 3-bit fields, and the selected sprite priority is read from the surface word's PR bits per `SPTYPE`, with missing bits reading zero.
  3. Composition compares the selected sprite priority per pixel against NBG0: the larger value wins, an equal priority gives the sprite the tie, and priority 0 is transparent.
  4. Literal frames pin one sprite above and one below NBG0 in the same frame, plus a tie case and a priority-0 case.
  5. Profiles 1-8 keep their frozen priority behavior and preservation digests.
**Plans**: 2/2 plans executed
**Wave 1**
- [x] 40-01-PLAN.md — Profile-9 priority seams plus literal-frame and admission-fault cases

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 40-02-PLAN.md — Implemented-in-Phase-40 contract truth-up and model-policy carrier docs

### Phase 41: Original guest, independent oracle and mutant ladder

**Goal**: An original assembly guest drives a jump/skip list and two priority levels through the public C contract, an independent Python oracle recomputes the frames with a mutating self-check, and a copy-tree mutant ladder falsifies each named rule.
**Depends on**: Phase 40
**Requirements**: QUAL-01, QUAL-02, QUAL-03
**Success Criteria** (what must be TRUE):
  1. An original assembly guest drives a jump/skip list and two sprites at different priorities through the public C contract, reaching literal frames in bounded tick chunks.
  2. An independent Python oracle recomputes the frames with its own address arithmetic, and its self-check mutates one row and requires disagreement.
  3. A copy-tree mutant ladder falsifies each named jump/skip, target-validation, decode-advance, bound, `SPTYPE`, PR-field and comparator rule with an owning assertion; compile failures and timeouts never count as detected.
**Plans**: TBD

### Phase 42: Proof and closure

**Goal**: The frozen source passes the final headless and focused sanitizer gates with preservation digests, `--frame` admits profile 9 and writes a PPM, installed evidence fits or records a measured de-scope, and the qualification record states the unobserved boundary.
**Depends on**: Phase 41
**Requirements**: QUAL-04
**Success Criteria** (what must be TRUE):
  1. Final headless and focused sanitizer gates pass on the frozen source with no time, size or tick bound raised: 300 s headless, 58 s canonical, the 40,000 B installed guard and the 51,459 B builder cap stay fixed.
  2. Preservation digests for profiles 1-8 are recorded and match their prior values except the deliberate identity and test literals.
  3. `--frame` admits profile 9 and writes a PPM from the new original guest, and the installed consumer either fits the 40,000 B guard or records an exact measured de-scope.
  4. The qualification record states the unobserved boundary (native/AppKit, Saturn hardware timing, retail boot) and the measured post-change headless time and test count.
**Plans**: TBD

## Execution and Verification Constraints

### v1.8

- Headless only. `./scripts/check.sh --headless` is the gate; `--sanitize` is the focused sanitizer variant. No native/AppKit work and no `appkit_host.m` change; native authority was declined on 2026-12-09 and profile 9 is not host-admitted.
- No bound is raised: the 300 s headless deadline, the 58 s canonical deadline, the 40,000 B installed guard and the 51,459 B builder cap stay fixed. The headless test-count literal is updated deliberately as new tests register.
- Profiles 1-8 keep their behavior and preservation digests except the deliberate identity and test-literal updates: the new enum value 9, the profile-6 unknown-id literal, the profile-7/8 contract-doc corrections and the headless count literal.
- Phase 38 is a research gate: no oracle or requirement freezes before the `SPTYPE` types and PR positions, the `PRISA`-`PRISD` fields, the JP/`CMDLINK` semantics and the target-validation rule are cited or labelled model policy.
- `CMDCOLR` carries no priority field (it is the colour bank); priority is read from the sprite data. The profile-8 `CMDCOLR` mask is correct as written and stays unchanged.
- The 4,096-fetched-word cap is the sole enforced command-list bound and is model policy; a bad target and exhaustion are distinct typed faults; the next address is computed at decode.
- No new dependency, adapter or protected asset. PPM stays canonical (no libpng/zlib/stb). The `--frame` artifact is build-local, git-ignored, not installed or committed.
- The visible artifact proves presentation, not correctness. Each phase has an explicit security audit step; autonomous execution does not run one by itself. Ladder: targeted headless per task, headless check per wave, headless sanitizer check also at each phase end. A headless pass is never reported as canonical evidence.
- Push, tag and release remain owner-gated; the 142 local commits stay local. Existing rights, hardware, paid-service, license/visibility/publication/release and exhausted-budget stops remain in [AUTONOMY.md](AUTONOMY.md).

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 38. Research gate, contract truth-up and profile 9 identity | 4/4 | Complete    | 2026-12-10 |
| 39. Command-list control | 2/2 | Complete    | 2026-12-10 |
| 40. Per-sprite priority | 2/2 | In Progress | - |
| 41. Original guest, independent oracle and mutant ladder | 0/TBD | Not started | - |
| 42. Proof and closure | 0/TBD | Not started | - |

**Coverage:** v1.8 — 16/16 requirements mapped to phases, 0 unmapped.
