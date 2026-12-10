# Roadmap: VirtuaSaturn

## Completed local engineering milestones

- **v1.6 Colour RAM and tile background plane** — Phases 28–31, complete 2026-12-09 (headless-only; installed tile branch de-scoped on a measured headroom shortfall). [Archive](milestones/v1.6-ROADMAP.md) · [Requirements](milestones/v1.6-REQUIREMENTS.md) · [Audit](milestones/v1.6-MILESTONE-AUDIT.md)
- **v1.5 Interrupts and synthetic raster** — Phases 24–27, complete 2026-12-09 (headless-only; profile 6's provisional feature condition resolved). [Archive](milestones/v1.5-ROADMAP.md) · [Requirements](milestones/v1.5-REQUIREMENTS.md) · [Audit](milestones/v1.5-MILESTONE-AUDIT.md)
- **v1.4 SH-2 instruction set** — Phases 19–23, complete 2026-12-09 (headless-only qualification; the owner declined native authority). [Archive](milestones/v1.4-ROADMAP.md) · [Requirements](milestones/v1.4-REQUIREMENTS.md) · [Audit](milestones/v1.4-MILESTONE-AUDIT.md)
- **v1.3 Guest-driven SCSP audio** — Phases 15–18, complete 2026-11-25 (closed with recorded tech debt). [Archive](milestones/v1.3-ROADMAP.md) · [Audit](milestones/v1.3-MILESTONE-AUDIT.md)
- **v1.2 Guest-driven VDP1 graphics and play** — Phases 11–14, complete 2026-11-11. [Archive](milestones/v1.2-ROADMAP.md) · [Audit](milestones/v1.2-MILESTONE-AUDIT.md)
- **v1.1 Rights-cleared playable Saturn route** — Phases 6–10, complete 2026-11-10. [Archive](milestones/v1.1-ROADMAP.md)
- **v1.0 Diagnostic Proof** — Phases 1–5, complete 2026-11-10. [Archive](milestones/v1.0-ROADMAP.md)

Broader goals remain in [PROJECT.md](PROJECT.md); existing authority and qualification stops remain in [AUTONOMY.md](AUTONOMY.md). Local completion is not a software release or publication.

## Current milestone: v1.7 Indexed-colour sprites, priority, and a visible frame

**Goal:** Add profile 8 with 4bpp indexed colour-bank sprites, a real per-pixel priority comparator against NBG0, and clipping, while delivering a bounded headless PPM/WAV visible artifact, a docs-only LibFuturo fit refresh, and verified process brakes.

**Shape:** Six phases, 32–37. Boundary and determinism floor first, then the earliest visible artifact, then the research gate and indexed draw, priority and clipping, the original guest and independent oracle, and finally proof and closure. Command-list control, 8bpp sprites, per-sprite priority-register selection and the full observability CLI route are deferred to v1.8.

**Scope decisions (owner, 2026-12-09):** hybrid shape approved; the verified cross-project advice is folded in; headless only with no bound raised; installed evidence is pre-de-scoped. See [scope synthesis](research/v1.7-scope/SUMMARY.md) and [advice takeaways](wiki/cross-project-advice-2026-12.md).

## Phases

### 🚧 v1.7 Indexed-colour sprites, priority, and a visible frame (In Progress)

- [x] **Phase 32: Boundary, process brakes and determinism floor** - Close v1.6 debt, correct contract drift, and land the replay, time-unit, fault-history and process-brake floor with no graphics behavior change. (completed 2026-12-10)
- [x] **Phase 33: Visible frame artifact** - A build-tree headless frame path runs an existing original guest on profile 7 and writes a bounded PPM with optional profile-5 WAV. (completed 2026-12-10)
- [x] **Phase 34: Research gate, profile 8 and 4bpp indexed draw** - Pin the seven gate facts, then add profile 8 with admitted 4bpp colour-bank sprites through a pinned CRAM lookup. (completed 2026-12-10)
- [x] **Phase 35: Sprite-vs-background priority and clipping** - Replace the fixed order with a per-pixel comparator, distinguish opaque black from transparent, and clip profile-8 coordinates. (completed 2026-12-10)
- [x] **Phase 36: Original guest and independent oracle** - An original assembly guest reaches literal indexed/priority frames and an independent Python oracle recomputes them with a mutating self-check. (completed 2026-12-10)
- [x] **Phase 37: Proof and closure** - Mutant ladder, final headless/sanitizer gates, preservation digests, installed fit-or-de-scope, final PPM artifact and the unobserved boundary. (completed 2026-12-10)

<details>
<summary>✅ v1.6 Colour RAM and tile background plane (Phases 28–31) — complete 2026-12-09</summary>

- [x] Phase 28: Boundary, research gate and CRAM seam (2/2 plans) — completed 2026-12-09
- [x] Phase 29: Cell plane decode and composition (2/2 plans) — completed 2026-12-09
- [x] Phase 30: Original guest and literal oracles (2/2 plans) — completed 2026-12-09
- [x] Phase 31: Proof and closure (2/2 plans) — completed 2026-12-09

Full phase detail: [archive](milestones/v1.6-ROADMAP.md). The 19 requirements are archived in [v1.6-REQUIREMENTS.md](milestones/v1.6-REQUIREMENTS.md); all were satisfied. The milestone audit records `tech_debt` with no critical gap. Evidence is headless and non-canonical; native/AppKit, Saturn hardware timing and retail boot remain unobserved.

</details>

<details>
<summary>✅ v1.5 Interrupts and synthetic raster (Phases 24–27) — complete 2026-12-09</summary>

- [x] Phase 24: Raster and SCU registers (3/3 plans) — completed 2026-12-09
- [x] Phase 25: Acceptance and frame (3/3 plans) — completed 2026-12-09
- [x] Phase 26: Wake and terminal policy (3/3 plans) — completed 2026-12-09
- [x] Phase 27: Proof and closure (4/4 plans) — completed 2026-12-09

Full phase detail: [archive](milestones/v1.5-ROADMAP.md). The 16 requirements are archived in [v1.5-REQUIREMENTS.md](milestones/v1.5-REQUIREMENTS.md); all were satisfied. The milestone audit records `tech_debt` with no critical gap and two non-blocking warnings. Evidence is headless and non-canonical; Saturn hardware timing, production interrupt delivery and native/AppKit behavior remain unobserved.

</details>

<details>
<summary>✅ v1.4 SH-2 instruction set (Phases 19–23) — complete 2026-12-09</summary>

- [x] Phase 19: Safe verification floor (7/7 plans) — completed 2026-12-01
- [x] Phase 20: CPU seam and oracles (10/10 plans) — completed 2026-12-04
- [x] Phase 21: Non-control instructions (7/7 plans) — completed 2026-12-05
- [x] Phase 22: Branches and exceptions (5/5 plans) — completed 2026-12-05
- [x] Phase 23: Proof and qualification (5/5 plans) — completed 2026-12-09

Full phase detail: [archive](milestones/v1.4-ROADMAP.md). The 30 requirements are archived in [v1.4-REQUIREMENTS.md](milestones/v1.4-REQUIREMENTS.md); all were satisfied. The milestone audit records no critical gap and the accepted tech debt. Evidence is headless and non-canonical; native/AppKit behavior, Saturn hardware timing and production interrupts remain unobserved.

</details>

## Phase Details

### Phase 32: Boundary, process brakes and determinism floor
**Goal**: Close v1.6's owed audits and contract drift and land the process and determinism floor, so every later phase rests on a repeatable headless baseline with no graphics behavior change.
**Depends on**: Nothing (first phase of v1.7)
**Requirements**: BOUND-01, BOUND-02, BOUND-03, BOUND-04, BOUND-05, BOUND-06
**Success Criteria** (what must be TRUE):
  1. The owed v1.6 security and Nyquist audits for Phases 28-31 are closed or explicitly re-dispositioned with a recorded reason, and the profile-7 public-contract rows plus the cheap v1.6 folds are corrected with no behavior change.
  2. Two fresh headless processes produce identical frame/PCM/CPU/interrupt digests; a one-byte mutation twin fails; the no-mutable-globals lint passes; and the time units are named, versioned and tabulated per profile.
  3. The v1.7 baseline HEAD, headless/native test counts and installed payload are recorded, with no time, size or tick bound raised.
  4. Process brakes are observable: STATE is a short digest with history archived, planning prose leaves `covered_digest`, retries stop on a diagnosed cause rather than a numeric quota, gate records carry an opaque run ID, and bookkeeping stays below 45% of milestone commits.
  5. `docs/libfuturo-fit.md` reflects the current pinned header and records the RGB555 video, Saturn time unit, richer input and multi-span/disc media extension requests, with no dependency or adapter added.
**Plans**: 3/3 plans complete

Plans:
- [x] 32-01-PLAN.md — v1.6 debt closure: security/Nyquist re-disposition, profile-7 contract rows, cheap folds, baseline HEAD/counts and installed-payload measurement
- [x] 32-02-PLAN.md — Determinism floor: two-process digest replay with a mutation twin, no-mutable-globals lint, versioned time units, irregular-partition test, fault stage/event ring and harness self-tests
- [x] 32-03-PLAN.md — Process brakes and docs: STATE split verification, planning-prose digest exclusion, diagnosis-bounded retry policy, run IDs, build-tree prune and the docs-only LibFuturo fit refresh

### Phase 33: Visible frame artifact
**Goal**: A developer can run a build-tree headless frame path that runs an existing original guest on profile 7 and writes a bounded, inspectable PPM (and optional profile-5 WAV) whose bytes equal the published frame.
**Depends on**: Phase 32
**Requirements**: OBS-01, OBS-02
**Success Criteria** (what must be TRUE):
  1. A build-tree headless frame command runs an existing original guest on profile 7 and writes a PPM of at most 215,040 bytes carrying profile, tick, frame-id, geometry and stride metadata; an optional profile-5 WAV is available.
  2. The PPM pixels equal the `vs_instance_copy_video_frame` bytes under the pinned RGB555-to-8-bit rule.
  3. A wrong-pixel control and a truncated-frame control each fail closed with a typed error.
  4. The artifact stays in `build/`, is not installed or committed, and makes no correctness or release claim.
**Plans**: 2/2 plans complete

Plans:
- [x] 33-01-PLAN.md — Build-tree `--frame` path and PPM writer with metadata, the pinned RGB555-to-8-bit rule and the equality comparator
- [x] 33-02-PLAN.md — Optional profile-5 WAV, typed wrong-pixel/truncated/missing controls, the 57-test registration and the presentation-not-correctness record

### Phase 34: Research gate, profile 8 and 4bpp indexed draw
**Goal**: The research gate settles the seven indexed-sprite facts, and profile 8 draws admitted 4bpp colour-bank sprites through a pinned CRAM lookup while profiles 1-7 keep their behavior and digests.
**Depends on**: Phase 32, Phase 33
**Research gate**: No oracle or requirement freezes until the surface encoding, the per-pixel opacity/priority source, the priority tie order, the `CMDCOLR` bank subset, the `SPCTL`/`SPCLMD`/`SPTYPE` tuple, the CRAM write-effective point and the raster sample point are cited to the manual or labelled model policy. Opaque black is currently indistinguishable from transparent in the trigger-latched tile frame; the gate must name its opacity source.
**Requirements**: SPR-01, SPR-02, SPR-03, SPR-04, SPR-05, SPR-06
**Success Criteria** (what must be TRUE):
  1. The gate record states each of the seven items as cited or labelled model policy before any oracle freezes.
  2. Profile 8 (`direct-load-sh2-indexed-provisional`) is a public enum/name/query that inherits profile 7, and profiles 1-7 keep their behavior and digests except the deliberate identity and test-literal updates.
  3. A profile-8 draw admits only `CMDPMOD` mode 0 (16-colour colour bank, 4bpp); any other mode faults before publication.
  4. A 4bpp source decodes as two pixels per byte with the high nibble left, code 0 is transparent, end code `0xF` ends a row on its second occurrence, the pinned `ECD`/`SPD` combinations are admitted, and `ECD=0` with `SPD=1` is refused.
  5. A sprite pixel's `CMDCOLR` bank and code resolve to `bank*16+code` through the pinned CRAM subset, an out-of-range bank or code faults atomically, and the profile-8 surface encoding is documented.
**Plans**: 3/3 plans complete

Plans:
- [x] 34-01-PLAN.md — Freeze the gate record and the `vs_vdp1_sprite_profile_info`/`get` public contract; document the raw surface and correct the raster sample point
- [x] 34-02-PLAN.md — Profile 8 enum/name/query, profile-7 inheritance, call-site enumeration, deliberate literals and preservation digests
- [x] 34-03-PLAN.md — `CMDPMOD` mode-0 admission, `CMDCOLR` bank, 4bpp decode, transparency/end-code/`ECD`/`SPD`, raw-word surface and live CRAM composition

### Phase 35: Sprite-vs-background priority and clipping
**Goal**: Composition compares sprite and NBG0 priority per pixel, distinguishes opaque black from transparent, and clips profile-8 coordinates instead of faulting.
**Depends on**: Phase 34
**Requirements**: PRI-01, PRI-02, PRI-03, PRI-04
**Success Criteria** (what must be TRUE):
  1. `PRINA` admits 0-7 while `PRISA` stays fixed at 2, and `PRINA=0` is transparent.
  2. Priority is compared per pixel: the larger number wins, an equal priority gives the sprite the tie, transparent pixels fall through, and an opaque-black NBG0 pixel is distinguishable from a transparent one.
  3. Literal `PRINA=0/1/2/3` frames pin transparent/above/tie/below at the same coordinates, including an opaque-black case.
  4. Out-of-surface coordinates clip to 0..511/0..255 on profile 8, while profiles 1-7 keep their typed fault.
**Plans**: 3/3 plans complete

Plans:
- [x] 35-01-PLAN.md — Per-pixel opacity/priority source and the sprite-vs-NBG0 comparator
- [x] 35-02-PLAN.md — `PRINA` 0-7 admission, tie and opaque-black rules, and the literal priority frames
- [x] 35-03-PLAN.md — Profile-8 clipping with profile 1-7 fault preservation

### Phase 36: Original guest and independent oracle
**Goal**: An original assembly guest reaches literal indexed and priority frames through the public C contract, and an independent Python oracle recomputes them with its own address arithmetic and a mutating self-check.
**Depends on**: Phase 35
**Requirements**: QUAL-01, QUAL-02
**Success Criteria** (what must be TRUE):
  1. An original assembly guest reaches literal indexed and priority frames through the public C contract in at most 4096-tick chunks.
  2. An independent Python oracle recomputes the frame using its own address arithmetic.
  3. The oracle's self-check mutates one row and requires disagreement, so a stale or copied expectation fails.
**Plans**: 2/2 plans complete

Plans:
- [x] 36-01-PLAN.md — Original assembly indexed/priority guest through the public C contract in <=4096-tick chunks
- [x] 36-02-PLAN.md — Independent Python oracle with its own address arithmetic, mutating self-check and registration

### Phase 37: Proof and closure
**Goal**: The frozen source passes the mutant ladder and the final headless/sanitizer gates, records preservation digests and installed fit-or-de-scope, produces a final indexed-frame PPM, and states the unobserved boundary.
**Depends on**: Phase 36
**Requirements**: QUAL-03, QUAL-04
**Success Criteria** (what must be TRUE):
  1. A copy-tree mutant ladder falsifies each named rule with an owning assertion, and compile failures and timeouts never count as passing mutants.
  2. Final headless and focused sanitizer gates pass on the frozen source with preservation digests recorded and no time, size or tick bound raised.
  3. Installed evidence either fits the 40,000 B guard or records an exact measured de-scope, and a final indexed-frame PPM artifact is produced.
  4. The qualification record states the unobserved boundary (native/AppKit, Saturn hardware timing, retail boot) and the measured post-change headless time and test count.
**Plans:** 2/2 plans complete

Plans:
- [x] 37-01-PLAN.md — Copy-tree mutant ladder for the eleven named indexed/priority/clipping rules, a compile-failure control and the owning assertions
- [x] 37-02-PLAN.md — Final headless/sanitizer gates, preservation digests, installed fit-or-de-scope, the final indexed-frame PPM, the live bookkeeping ratio and the qualification record

**v1.6 phase details (archived; preserved for history):**

### Phase 28: Boundary, research gate and CRAM seam
**Goal**: Establish profile 7 and a typed colour-RAM window behind a pinned, cited-or-labelled register and cycle contract, while profiles 1–6 keep their exact behavior and the v1.5 debt is dispositioned.
**Depends on**: Nothing (first phase of v1.6)
**Research gate**: No oracle or requirement freezes until the 16-colour cell cycle tuple, the PNT form (default one-word, PNCN0 polarity verified) and the register values are cited to the manual or labelled model policy. 04EF/FFFF is the labelled fallback; 44EF is never a tile-mode fallback.
**Requirements**: CRAM-01, CRAM-02, CRAM-03, PROF-01, PROF-02, DEBT-01
**Success Criteria** (what must be TRUE):
  1. Profile 7 exists as a public enum with a one-way name, and a `vs_vdp2_tile_profile_info`/`get` query reports its tile features and unavailable-feature mask without changing any existing struct, enum or function.
  2. A profile-7 word or longword access to the colour-RAM window at `0x05F00000`/`0x25F00000` succeeds, while a byte or misaligned access raises a typed fault and leaves every byte of state unchanged.
  3. Colour RAM reads zero after reset and direct load, and in mode 0 a first-half write is visible on second-half read-back.
  4. A colour-RAM entry decodes as CC/B/G/R and the palette index is `palette * 16 + dot` for a 7-bit palette and 4-bit dot, with dot 0 transparent when `N0TPON` is 0.
  5. Profiles 1–6 refuse the colour-RAM window and every new register offset with byte-identical preserved behavior, the deliberate `tests/profile6_contract.c` update is the only profile-6 change, WARNING-2 closes through a headless negative-control class covering all seven expected fields, and WARNING-1 is registered without UNIX/TARGET guards and explicitly left open.
**Plans**: 2/2 plans complete

Plans:
- [x] 28-01-PLAN.md — Profile-7 identity and tile query, the private CRAM seam, the core.c wiring, the tile_profile_cram_contract test and the deliberate profile6_contract update
- [x] 28-02-PLAN.md — WARNING-2 negative-control class, WARNING-1 no-guard registration, the 46 -> 47 count literals and the identity-list / white-box-include updates

### Phase 29: Cell plane decode and composition
**Goal**: Profile 7 renders a 16-colour cell-mode NBG0 plane beneath existing sprites at the pinned priority tuple, with atomic publication and last-good retention.
**Depends on**: Phase 28
**Requirements**: TILE-01, TILE-02, TILE-03, TILE-04, TILE-05, COMP-01, COMP-02
**Success Criteria** (what must be TRUE):
  1. A profile-7 frame renders the cell plane only for the admitted CHCTLA cell/16-colour/1x1 value; any other active value is a `GRAPHICS_CONFIGURATION` fault before publication.
  2. Only the pinned PLSZ, MPOFN, MPABN0, PNCN0 and CRAOFA values are admitted, and an unsupported value is refused atomically with no partial commit.
  3. A 4bpp cell decodes as 32 bytes / 16 words, row-major with the high nibble leftmost, and character number n reads at `n * 0x20`.
  4. The pattern-name-table fetch uses the Phase 28-pinned form with the pinned palette, flip and character fields, and integer SCX/SCY scroll with 1x1 wrap produces the literal scrolled pixels at the tested values.
  5. The tile plane composes beneath sprites at the pinned PRINA=1/PRISA=2 tuple, TVMD=0 is black and BGON bit 0 clear is transparent, and an unsupported tuple or out-of-range access retains the last good frame and reports the typed fault.
**Plans**: 2/2 plans complete

Plans:
- [x] 29-01-PLAN.md — Tile configuration admission (CHCTLA select + PNCN0/PLSZ/MPABN0/MPCDN0/CRAOFA offsets), pure 4bpp cell/one-word PNT decode and the end-to-end tracer frame with one literal pixel
- [x] 29-02-PLAN.md — PNT flip, integer SCX/SCY 512x512 wrap, composition beneath sprites (TVMD=0 black, BGON bit 0 transparent), atomic publication and last-good retention, and the docs/qualification records

### Phase 30: Original guest and literal oracles
**Goal**: An original assembly guest and an independent Python oracle reach the same literal tile frames through the public contract, including a VBlank-paced scroll step.
**Depends on**: Phase 29
**Requirements**: GUEST-01, GUEST-02, QUAL-01
**Success Criteria** (what must be TRUE):
  1. An original assembly guest writes colour RAM, character data, the pattern-name table and the register tuple, triggers FBCR 1->2->3, and reaches the literal frame through the public C contract in at most 4096-tick chunks.
  2. The guest advances scroll once per VBlank-IN through the production interrupt path, and two consecutive frames show the literal scroll step.
  3. An independent Python cell-plane oracle computes the same frame from the same register and VRAM data using its own address arithmetic.
  4. The oracle's self-check mutates one table row and requires disagreement, so a stale or copied expectation fails.
**Plans**: 2/2 plans complete

Plans:
- [x] 30-01-PLAN.md — Original assembly guest with the VBlank-IN scroll step and the public-API C contract (GUEST-01, GUEST-02)
- [x] 30-02-PLAN.md — Independent Python cell-plane oracle with the mutating self-check, cross-check, and the 48 -> 50 registration (QUAL-01)

### Phase 31: Proof and closure
**Goal**: The frozen source passes the mutant ladder, the conditional installed tile observation, preservation digests and the final headless/sanitizer gates, with the unobserved boundary recorded.
**Depends on**: Phase 30
**Requirements**: QUAL-02, QUAL-03, QUAL-04
**Success Criteria** (what must be TRUE):
  1. A copy-tree mutant ladder falsifies each named tile rule with an owning assertion, and a mutant that fails to compile never counts as a passing mutant.
  2. The installed graphics consumer gains a tile branch with a positive and a wrong-pixel control, or records an explicit de-scope if the copy payload or installed-time budget does not fit.
  3. The final headless gate and focused sanitizer gate pass on the frozen source with preservation digests recorded, and no time, size or tick-cap bound is raised.
  4. The qualification record states the unobserved boundaries (native/AppKit, Saturn hardware timing, retail boot) and records the deliberate headless test-count update 46 -> 47 -> 48 -> 50 -> 51 (Phase 31 adds `tile_mutant_contract`).
**Plans**: 2/2 plans complete

Plans:
- [x] 31-01-PLAN.md — Tile mutant ladder: twelve mutants over the eight named rules, a compile-failure control, and the 51st headless test
- [x] 31-02-PLAN.md — Installed tile branch or measured de-scope, final headless/sanitizer gates, preservation digests and the Phase 31 qualification record

## Execution and Verification Constraints

### v1.7

- Headless only. `./scripts/check.sh --headless` is the gate; `--sanitize` is the focused sanitizer variant. No native/AppKit work and no `appkit_host.m` change; native authority was declined on 2026-12-09 and profile 8 is not host-admitted.
- No bound is raised: the 300 s headless deadline, the 58 s canonical deadline, the three 200,000-tick caps and the installed 262,144 B cap with the 40,000 B guard all stay unchanged. The headless test-count literal is updated deliberately as new tests register.
- Profiles 1-7 keep their behavior and preservation digests except the deliberate identity and test-literal updates: the new enum value 8, the profile-6 unknown-id literal 8 -> 9, the profile-7 contract-doc corrections and the headless count literal.
- Phase 34 is a research gate: no oracle or requirement freezes before the surface encoding, the per-pixel opacity/priority source, the priority tie order, the `CMDCOLR` bank subset, the `SPCTL`/`SPCLMD`/`SPTYPE` tuple, the CRAM write-effective point and the raster sample point are cited or labelled model policy.
- Installed evidence is pre-de-scoped: measured payload is 221,037 of 262,144 B with 1,107 B slack against the 40,000 B guard, so an installed branch is not planned unless a bounded compaction recovers the guard; record exact numbers either way.
- No new dependency, adapter or protected asset. The LibFuturo refresh is docs-only and its extension requests are proposals; no shared-API change or vendoring.
- New tests register without `UNIX`/`TARGET` guards, and no fourth WARNING-1 instance is created.
- The visible artifact is build-local, at most 215,040 bytes, not installed or committed; it proves presentation, not correctness.
- Each phase has an explicit security audit step; autonomous execution does not run one by itself. Ladder: targeted headless per task, headless check per wave, headless sanitizer check also at each phase end. A headless pass is never reported as canonical evidence.
- The compiler and guest artifacts are test-only, uncommitted and built in ignored trees.
- Push, tag and release remain owner-gated; no tag or release is created. Existing rights, hardware, paid-service, license/visibility/publication/release and exhausted-budget stops remain in [AUTONOMY.md](AUTONOMY.md).

### v1.6 (archived)

- Headless only. `./scripts/check.sh --headless` is the gate; `--sanitize` is the focused sanitizer variant. No native/AppKit work and no `appkit_host.m` change; native authority was declined on 2026-12-09 and profile 7 is not host-admitted.
- No plan runs `scripts/check.sh` without its headless mode, or `ctest` on an AppKit-ON build tree. Inspect any new selection with `ctest -N` first.
- Ladder: targeted headless per task, headless check per wave, headless sanitizer check also at each phase end. A headless pass is never reported as canonical evidence.
- Each phase has an explicit security audit step; autonomous execution does not run one by itself.
- Preserve profiles 1–5 byte-identically. Profile 6 keeps its one-way name `direct-load-sh2-provisional` and its behavior except the deliberate `tests/profile6_contract.c` update that makes profile 7 supported.
- No time, size or tick-cap bound is raised. The headless test-count literal is deliberately updated 46 -> 47 in Phase 28, and the milestone reaches 46 -> 47 -> 48 -> 50 -> 51 in total as Phases 28-31 add the five tests (`tile_profile_cram_contract`, `tile_plane_contract`, `original_tile_game_contract`, `tile_oracle_self_check`, `tile_mutant_contract`); the 300 s headless deadline and the 58 s native-only deadline are unchanged. The three 200,000-tick caps stay unchanged.
- Phase 28 is a research gate: no oracle or requirement freezes before the cycle tuple, PNT form and register values are cited or labelled model policy. 04EF/FFFF is the labelled fallback; 44EF is never a tile-mode fallback.
- The installed tile branch is conditional on fitting the copy payload (projected ~28–30 KB free after the tile growth) and the installed-time budget; de-scope with a record if it does not fit.
- The compiler is test-only, uncommitted and built in ignored trees. No new runtime dependency or third-party test program.
- Existing rights, hardware, paid-service, license/visibility/publication/release and exhausted-budget stops remain in [AUTONOMY.md](AUTONOMY.md).

## Rolling priorities

Researched recommendations, not commitments; each milestone is rescoped per the [scoping protocol](wiki/milestone-scoping-protocol.md) and needs owner approval. v1.7 is approved and in progress (2026-12-09); v1.8 is the next candidate. Ratings are 1-5: **V** value, **H** headless verifiability, **R** risk (5 highest). Full detail: [v1.7 scope synthesis](research/v1.7-scope/SUMMARY.md) and [advice takeaways](wiki/cross-project-advice-2026-12.md).

| Horizon | Milestone idea | Goal | V/H/R | Change trigger |
|---|---|---|---|---|
| **Immediate (v1.7, in progress)** | Indexed-colour sprites, priority and a visible frame | Profile 8 4bpp colour-bank sprites, per-pixel sprite-vs-NBG0 priority, clipping, bounded PPM/WAV, process brakes | 3/4/3 | A gate item cannot be pinned; owner redirects to host observability |
| **Near (v1.8)** | Command-list control, 8bpp and per-sprite priority — or the full observability route | JP next/assign/skip-next, `CMDLINK` refusal, 8bpp and `PRISB`-`PRISD` if pinned; installed CLI run mode, preview and an `examples/` consumer | 3/4/3 | Sprite-to-CRAM or PR bit layout stays unpinned; owner prefers visibility first |
| **Near (v1.8 alternative)** | Profile-6 host admission (headless half) | Make existing work host-observable under a bounded route | 3/3/3 | Owner grants native authority; owner prefers timing first |
| **Mid** | Deterministic timing model | Cycle/state, cache, on-chip peripherals, address errors, SCU DMA | 4/2/4 | A primary cycle table or authorized hardware evidence appears |
| **Mid** | 68000 sound CPU + driver-style audio | 68K core, driver-style audio, SCSP DSP/FM/LFO | 3 now / 4 long / 2 / 5 | A primary driver protocol or a licensed hardware-referenced 68K suite |
| **Mid** | Boot/media Tier 0 | Authored disc, area code, open HLE boot | 2/2/4 | Owner call on hardware-ID string; a lawful firmware-free boot route |
| **Mid** | Host breadth and performance baseline | Second local platform; named correct-workload baseline | 3/3/3 | Owner provides a second host; canonical bound pressure |
| **Long / owner-gated** | Guest-visible CD block and backup memory; retail boot and compatibility; hardware timing qualification; LibFuturo adoption; license/visibility/publication/release; paid services/hosted CI | Requires authority the project does not have | n/a | Owner supplies authority, hardware, files or budget |

**Accepted debt:** WARNING-2 (installed interrupt validator negative control) closed in Phase 28; WARNING-1 (non-UNIX SH-2 proof registration) stays open with its trigger. v1.6 adds: no Nyquist or security audit ran for Phases 28–31; the full sanitizer gate is load-sensitive on the pre-existing `original_graphics_game_contract`; `tile_mutant_contract`/`profile6_mutant_contract` refuse a canonical AppKit-ON cache; and the out-of-range `GRAPHICS_RANGE`/flip/non-zero-SCY/wrap edges are seam-only. v1.7 Phase 32 closes or re-dispositions the owed v1.6 audits. WR-01 (headless-only canonical tests) stays accepted until native authority is granted. Earlier debt keeps its triggers in [DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md) section 3.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 28. Boundary, research gate and CRAM seam | 2/2 | Complete    | 2026-12-09 |
| 29. Cell plane decode and composition | 2/2 | Complete    | 2026-12-09 |
| 30. Original guest and literal oracles | 2/2 | Complete    | 2026-12-09 |
| 31. Proof and closure | 2/2 | Complete    | 2026-12-09 |
| 32. Boundary, process brakes and determinism floor | 3/3 | Complete    | 2026-12-10 |
| 33. Visible frame artifact | 2/2 | Complete    | 2026-12-10 |
| 34. Research gate, profile 8 and 4bpp indexed draw | 3/3 | Complete    | 2026-12-10 |
| 35. Sprite-vs-background priority and clipping | 3/3 | Complete    | 2026-12-10 |
| 36. Original guest and independent oracle | 2/2 | Complete    | 2026-12-10 |
| 37. Proof and closure | 2/2 | Complete    | 2026-12-10 |

**Coverage:** v1.6 — 19/19 requirements satisfied. v1.7 — 22/22 requirements mapped to phases, 0 unmapped.
