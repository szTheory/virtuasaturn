# Requirements: VirtuaSaturn v1.8

**Defined:** 2026-12-10
**Core Value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.
**Milestone:** v1.8 — VDP1 command record and per-sprite priority (profile 9, headless only)

## v1.8 Requirements

### Boundary and contract truth (BND)

- [x] **BND-01**: The research gate pins `SPTYPE` types and their PR bit positions, the `PRISA`-`PRISD` register fields, the JP/`CMDLINK` semantics, and the jump-target validation rule; every remaining unknown is labelled model policy before any oracle freezes.
- [x] **BND-02**: The public contract truth-up lands with no behavior change: the header comments name profiles 7 and 8, the README test count matches the gate, and the qualification `--frame` profile list matches the CLI.
- [x] **BND-03**: The sanitizer load sensitivity on `original_graphics_game_contract` is measured and isolated, or recorded with an exact trigger; no bound is raised.
- [x] **BND-04**: The same-cycle ordering contract and the open timing questions are recorded as documentation only, with no behavior change.

### Command-list control (CMD)

- [x] **CMD-01**: Profile 9 is a public enum, name and query built on profile 8; profiles 1-8 preserve behavior and digests except deliberate identity and test literals.
- [x] **CMD-02**: JP next, assign, skip-next and skip-assign execute from `CMDCTRL` bits 14-12; `CMDLINK` is a VRAM address/8 on a 32-byte boundary.
- [x] **CMD-03**: A jump target is validated before any fetch; an invalid target and list exhaustion are distinct typed faults.
- [x] **CMD-04**: The 4,096-fetched-word cap is the sole enforced list bound and is documented as model policy; the next command address is computed at record decode, not at pixel finish.

### Per-sprite priority (PRS)

- [x] **PRS-01**: `SPTYPE` admits types 0 and 1 with their documented PR bit positions; other types fault.
- [x] **PRS-02**: `PRISA`-`PRISD` admit their 3-bit fields; sprite priority is read from the surface word's PR bits per `SPTYPE`.
- [x] **PRS-03**: Composition compares the selected sprite priority per pixel against NBG0; larger wins, equal priority gives the sprite the tie, and priority 0 is transparent.
- [x] **PRS-04**: Literal frames pin one sprite above and one below NBG0 in the same frame, a tie case, and a priority-0 case.

### Proof and closure (QUAL)

- [ ] **QUAL-01**: An original assembly guest drives a jump/skip list and two sprites at different priorities through the public C contract.
- [ ] **QUAL-02**: An independent Python oracle recomputes the frames with its own address arithmetic; its self-check mutates one row and requires disagreement.
- [ ] **QUAL-03**: A copy-tree mutant ladder falsifies each named rule; compile failures and timeouts never count as detected.
- [ ] **QUAL-04**: Final headless and focused sanitizer gates pass on frozen source; preservation digests are recorded; `--frame` admits profile 9 and writes a PPM; installed evidence fits or records a measured de-scope; the unobserved boundary is stated.

## Future Requirements (deferred)

- **Call/return and skip-call/skip-return** — return-target storage and depth are unknown; revisit with a hardware test or a documented stack.
- **8bpp / 256-colour sprites** — the sprite-to-CRAM index mapping is unobservable in the current gate boundary.
- **NBG1 second plane** — a second copy of the existing cell-plane class; parallax and inter-plane occlusion.
- **Timing model** — cycles, cache, SCU DMA; no permitted oracle.
- **Full observability route** — installed run mode, PNG, terminal preview, example consumer.
- **Boot/media Tier 0** — authored disc and HLE boot; rights-exposed, weak oracle.
- **LibFuturo adapter** — needs an owner integration direction.
- **Host breadth / performance baseline** — needs an owner-provided second host.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Sprite-vs-sprite priority | Not a VDP1 hardware field; overlap is command order (later wins), already implemented. |
| Gouraud, HSS, mesh, colour calculation | Outside the admitted command set; no source gate in v1.8. |
| NBG2/NBG3/RBG0 | No consumer and no second-plane prerequisite in this milestone. |
| Native/AppKit, audio in profile 9 | Native authority declined; profile 9 is headless-only. |
| Any new dependency (libpng/zlib/stb) | PPM is canonical; a presentation feature does not justify a dependency. |
| Any bound raise | 300 s headless, 58 s canonical, 40,000 B installed guard and the builder cap stay fixed. |
| Push, tag, release, publication | Owner kept the 142 local commits local on 2026-12-10. |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| BND-01 | Phase 38 | Complete |
| BND-02 | Phase 38 | Complete |
| BND-03 | Phase 38 | Complete |
| BND-04 | Phase 38 | Complete |
| CMD-01 | Phase 38 | Complete |
| CMD-02 | Phase 39 | Complete |
| CMD-03 | Phase 39 | Complete |
| CMD-04 | Phase 39 | Complete |
| PRS-01 | Phase 40 | Complete |
| PRS-02 | Phase 40 | Complete |
| PRS-03 | Phase 40 | Complete |
| PRS-04 | Phase 40 | Complete |
| QUAL-01 | Phase 41 | Pending |
| QUAL-02 | Phase 41 | Pending |
| QUAL-03 | Phase 41 | Pending |
| QUAL-04 | Phase 42 | Pending |

**Coverage:**
- v1.8 requirements: 16 total
- Mapped to phases: 16
- Unmapped: 0

---
*Requirements defined: 2026-12-10*
*Last updated: 2026-12-10 after v1.8 roadmap creation (16/16 mapped)*
