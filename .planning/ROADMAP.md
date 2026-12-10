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

## Phases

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

Researched recommendations, not commitments; each milestone is rescoped per the [scoping protocol](wiki/milestone-scoping-protocol.md) and needs owner approval. v1.6 is complete (2026-12-09); the next candidate is v1.7 (indexed-colour sprites and per-dot priority), pending a new-milestone scoping pass. Ratings are 1-5: **V** value, **H** headless verifiability, **R** risk (5 highest). Full detail: [v1.6 scope synthesis](research/v1.6-scope/SUMMARY.md) and [horizons](research/v1.6-scope/ROADMAP-HORIZONS.md).

| Horizon | Milestone idea | Goal | V/H/R | Change trigger |
|---|---|---|---|---|
| **Immediate (v1.6)** | Colour RAM and tile background plane | CRAM + 16-colour cell NBG0 + scroll under RGB sprites, headless; folds v1.5 debt | 4/3/3 | Fresh source contradicts the cell tuple or PNT form; owner wants visible progress first |
| **Near (v1.7)** | Indexed-colour sprites + per-dot priority | CRAM-bank palette sprites, command-list control, priority against the tile plane | 3/4/3 | A source contradicts priority tie order or flip anchor |
| **Near (v1.8)** | VDP2 second plane / rotation — or profile-6 host admission (headless half) | Extend the CRAM seam, or make existing work host-observable | 3/3/3 | Owner grants native authority; owner prefers timing first |
| **Mid** | Deterministic timing model | Cycle/state, cache, on-chip peripherals, address errors, SCU DMA | 4/2/4 | A primary cycle table or authorized hardware evidence appears |
| **Mid** | 68000 sound CPU + driver-style audio | 68K core, driver-style audio, SCSP DSP/FM/LFO | 3 now / 4 long / 2 / 5 | A primary driver protocol or a licensed hardware-referenced 68K suite |
| **Mid** | Boot/media Tier 0 | Authored disc, area code, open HLE boot | 2/2/4 | Owner call on hardware-ID string; a lawful firmware-free boot route |
| **Mid** | Host breadth and performance baseline | Second local platform; named correct-workload baseline | 3/3/3 | Owner provides a second host; canonical bound pressure |
| **Long / owner-gated** | Guest-visible CD block and backup memory; retail boot and compatibility; hardware timing qualification; LibFuturo adoption; license/visibility/publication/release; paid services/hosted CI | Requires authority the project does not have | n/a | Owner supplies authority, hardware, files or budget |

**Accepted debt:** WARNING-2 (installed interrupt validator negative control) closed in Phase 28; WARNING-1 (non-UNIX SH-2 proof registration) stays open with its trigger. v1.6 adds: no Nyquist or security audit ran for Phases 28–31; the full sanitizer gate is load-sensitive on the pre-existing `original_graphics_game_contract`; `tile_mutant_contract`/`profile6_mutant_contract` refuse a canonical AppKit-ON cache; and the out-of-range `GRAPHICS_RANGE`/flip/non-zero-SCY/wrap edges are seam-only. WR-01 (headless-only canonical tests) stays accepted until native authority is granted. Earlier debt keeps its triggers in [DEBT-VERIFICATION.md](research/v1.4-scope/DEBT-VERIFICATION.md) section 3.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 28. Boundary, research gate and CRAM seam | 2/2 | Complete    | 2026-12-09 |
| 29. Cell plane decode and composition | 2/2 | Complete    | 2026-12-09 |
| 30. Original guest and literal oracles | 2/2 | Complete    | 2026-12-09 |
| 31. Proof and closure | 2/2 | Complete    | 2026-12-09 |

**Coverage:** 19/19 v1.6 requirements satisfied.
