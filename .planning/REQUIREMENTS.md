# Requirements: VirtuaSaturn v1.7

**Defined:** 2026-12-09
**Core Value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.

**Scope:** Owner-approved hybrid, 2026-12-09. Indexed-colour sprites, sprite-vs-background priority and a visible frame, plus verified cross-project advice folded in. Headless-only. Command-list control, 8bpp, per-sprite priority-register selection and the full observability CLI route are deferred to v1.8.

## v1 Requirements

### Boundary and Process

- [x] **BOUND-01**: v1.6's missing security and Nyquist audits for Phases 28-31 are closed or explicitly re-dispositioned with a recorded reason.
- [x] **BOUND-02**: The profile-7 public-contract rows and the cheap v1.6 folds (five-offset refusal test, PNCN0 render/admission assertion, orphan decode helper, fixture recipe, baseline HEAD/counts) are corrected with no behavior change.
- [x] **BOUND-03**: Two fresh processes produce identical frame/PCM/CPU/interrupt digests; a one-byte mutation twin fails; a no-mutable-globals lint passes; the time units are named and versioned with one per-profile tick-to-frame table.
- [x] **BOUND-04**: The v1.7 baseline HEAD, headless/native test counts and installed payload are recorded; no time, size or tick bound is raised.
- [x] **BOUND-05**: Process brakes land: STATE is a short digest with history archived; planning prose leaves `covered_digest`; retries use a diagnosis-bounded stop; gate records carry an opaque run ID; bookkeeping stays below 45% of milestone commits.
- [x] **BOUND-06**: `docs/libfuturo-fit.md` is refreshed from the current pinned header and the extension requests (RGB555 video, Saturn time unit, richer input, multi-span/disc media) are recorded; no dependency or adapter is added.

### Visible Result

- [x] **OBS-01**: A build-tree headless frame path runs an existing original guest on profile 7 and writes a bounded PPM (<=215,040 bytes) with profile, tick, frame-id, geometry and stride metadata; optional profile-5 WAV.
- [x] **OBS-02**: The PPM equals the `vs_instance_copy_video_frame` bytes under a pinned RGB555-to-8-bit rule; a wrong-pixel and a truncated-frame control fail closed.

### Indexed Sprites

- [x] **SPR-01**: Profile 8 (`direct-load-sh2-indexed-provisional`) is a public enum/name/query, inherits profile 7, and preserves profiles 1-7 behavior and digests except the deliberate identity/test-literal updates.
- [x] **SPR-02**: `CMDPMOD` admits mode 0 (16-colour colour bank, 4bpp) only; other modes fault before publication.
- [x] **SPR-03**: `CMDCOLR` supplies a pinned palette bank; the CRAM index is `bank*16+code`; an out-of-range bank or code faults atomically.
- [x] **SPR-04**: 4bpp source decodes as 2 pixels/byte, high nibble left; source address and span rules are pinned and one source read per pixel keeps the existing caps meaningful.
- [x] **SPR-05**: Code 0 is transparent; end code `0xF` ends a row on its second occurrence; `ECD`/`SPD` combinations are admitted only as pinned; `ECD=0` with `SPD=1` is refused.
- [x] **SPR-06**: The profile-8 surface encoding is pinned in the research gate and documented; indexed pixels reach RGB555 through the pinned CRAM lookup, and the public raw-surface contract is profile-8-specific.

### Priority and Clipping

- [x] **PRI-01**: `PRINA` admits 0-7; `PRISA=2` stays fixed; 0 is transparent.
- [x] **PRI-02**: Priority is compared per pixel; the larger number wins; equal priority gives the sprite the tie; transparent pixels fall through, and opaque black is distinguishable from transparent.
- [x] **PRI-03**: Literal `PRINA=0/1/2/3` frames pin transparent/above/tie/below at the same coordinates, including an opaque-black case.
- [x] **PRI-04**: Out-of-surface coordinates clip to 0..511/0..255 for profile 8; profiles 1-7 keep faulting.

### Guest, Oracle and Proof

- [x] **QUAL-01**: An original assembly guest reaches literal indexed/priority frames through the public C contract in <=4096-tick chunks.
- [x] **QUAL-02**: An independent Python oracle recomputes the frame with its own address arithmetic; its self-check mutates one row and requires disagreement.
- [x] **QUAL-03**: A copy-tree mutant ladder falsifies each named rule with an owning assertion; compile failures and timeouts never count.
- [x] **QUAL-04**: Final headless and focused sanitizer gates pass on frozen source; preservation digests are recorded; installed evidence fits or records a measured de-scope; a final PPM artifact is produced; the unobserved boundary is stated.

## v2 Requirements

Deferred to a future release; not in the current roadmap.

### VDP1 Breadth

- **CMD-01**: JP next, assign and skip-next command-list control.
- **CMD-02**: `CMDLINK` target validation and call/return refusal.
- **SPR-07**: 8bpp/256-colour sprites if the sprite-to-CRAM mapping is pinned.
- **SPR-08**: Per-sprite priority-register selection (`PRISB`-`PRISD`) and sprite-vs-sprite priority.

### Host and Integration

- **OBS-03**: Full headless observability route: installed CLI run mode, PNG/terminal preview and an `examples/` consumer.
- **LIB-01**: LibFuturo adapter spike on a public synthetic fixture, with an owner-chosen integration direction and licensing posture.
- **NBG-01**: NBG1 second plane plus the priority comparator.

### Mid-Term

- Deterministic timing model; 68K sound CPU and driver-style audio; boot/media Tier 0; host breadth and performance baseline.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Command-list control in v1.7 | Infrastructure with no standalone picture; cut to keep the milestone coherent |
| 8bpp/256-colour sprites | Sprite-to-CRAM mapping is not pinned; conditional and deferred |
| Per-sprite priority-register selection and sprite-vs-sprite priority | PR bit layout under `SPTYPE` is unpinned; deferred |
| User clipping, `Pclp=1`, mesh, HSS, Gouraud, colour calculation | Not needed for the minimal priority slice |
| CRAM modes 1-3; NBG1/RBG rotation | Separate capabilities with weaker oracles |
| Native/AppKit behavior | Native authority declined 2026-12-09; `appkit_host.m` untouched |
| Audio in profile 8 | Out of scope for this graphics slice |
| Hardware timing, retail/firmware/disc boot | No hardware oracle or rights; explicit owner stops |
| LibFuturo adapter or dependency | Docs-only fit refresh; adoption needs a real consumer and owner decision |
| Any new dependency or protected asset | Small-flat-dependency preference and rights stops |

## Traceability

Which phases cover which requirements. Filled by roadmap creation.

| Requirement | Phase | Status |
|-------------|-------|--------|
| BOUND-01 | Phase 32 | Complete |
| BOUND-02 | Phase 32 | Complete |
| BOUND-03 | Phase 32 | Complete |
| BOUND-04 | Phase 32 | Complete |
| BOUND-05 | Phase 32 | Complete |
| BOUND-06 | Phase 32 | Complete |
| OBS-01 | Phase 33 | Complete |
| OBS-02 | Phase 33 | Complete |
| SPR-01 | Phase 34 | Complete |
| SPR-02 | Phase 34 | Complete |
| SPR-03 | Phase 34 | Complete |
| SPR-04 | Phase 34 | Complete |
| SPR-05 | Phase 34 | Complete |
| SPR-06 | Phase 34 | Complete |
| PRI-01 | Phase 35 | Complete |
| PRI-02 | Phase 35 | Complete |
| PRI-03 | Phase 35 | Complete |
| PRI-04 | Phase 35 | Complete |
| QUAL-01 | Phase 36 | Complete |
| QUAL-02 | Phase 36 | Complete |
| QUAL-03 | Phase 37 | Complete |
| QUAL-04 | Phase 37 | Complete |

**Coverage:**
- v1 requirements: 22 total
- Mapped to phases: 22
- Unmapped: 0

---
*Requirements defined: 2026-12-09*
*Last updated: 2026-12-09 after owner scope approval*
