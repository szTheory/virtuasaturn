# Phase 13: VDP2 Composition and Original Graphics Play — Research

**Researched:** 2026-11-10  
**Domain:** Bounded VDP2 composition, copied RGB555 output, original guest interaction  
**Confidence:** HIGH for project contract/source; MEDIUM for archived hardware documentation

## Project Constraints (from AGENTS.md)

- No Phase 13 CONTEXT.md was present; reuse locked Phase 11/12 tuple, order, quota, refusal, reset, and compatibility decisions. [VERIFIED: `11-CONTEXT.md:15-34`; `12-CONTEXT.md:15-29`]
- Preserve profiles 1–3; keep deterministic core/host separation, C portability, rights-safe authored fixtures, and public evidence limits. Enum quote: `VS_PROFILE_DIRECT_DIAGNOSTIC = 1, VS_PROFILE_SHARED_DIAGNOSTIC = 2, VS_PROFILE_DIRECT_LOAD = 3, VS_PROFILE_DIRECT_LOAD_GRAPHICS = 4`; stage quote: `VS_GRAPHICS_STAGE_BASELINE = 0, VS_GRAPHICS_STAGE_DRAWING = 1`. Append a composition stage; set composition/video available only when implemented. [VERIFIED: `include/virtuasaturn/core.h:105-112`; recommendation]
- Headless only: AppKit OFF, exclude automatic CTest fixtures, omit installed validators. No new runtime dependency by default. [VERIFIED: `AGENTS.md`]

## Summary

Phase 13 extends profile 4 after Phase 12's accepted erase/change: the new immutable front surface and NBG0 feed a resumable RGB555 compositor. Quote: `| Drawing/display surface | 512 × 256 |` and `| Visible copied output | 320 × 224 |`. Charge one output pixel per existing post-CPU device step, including disabled output; do no frame-sized synchronous composition at ownership transition. Publish candidate and identity together after the last charged pixel. [VERIFIED: `docs/graphics-profile.md:153-165,215-240`; `11-CONTEXT.md:29-34`]

Latch and validate the admitted VDP2 register tuple when FBCR change is accepted; sample each not-yet-composed NBG0 pixel after that timestamp's CPU attempt. Thus register writes during a composition take effect for the next transaction, while live background writes affect only unread pixels. This deterministic synthetic rule avoids an uncharged whole-frame snapshot and is an explicit project policy, not a hardware-timing claim. [RECOMMENDATION]

**Primary recommendation:** Stage into a private alternate output buffer, use a cursor and the existing category/transaction accounting, then atomically switch the published-buffer index and increment profile-4 frame identity at completion.

## Phase Requirements (verbatim from `.planning/REQUIREMENTS.md:27-35`)

| ID | Description | Research Support |
|---|---|---|
| COMP-01 | The admitted VDP2 sprite/background configuration composes RGB sprites and NBG0 according to source-supported priority behavior. | Tuple and pixel selection below. |
| COMP-02 | Literal expectations distinguish transparent pixels, opaque RGB black, background visibility and sprite overlap; disabled and unsupported active configurations have explicit outcomes. | Activate retained vectors and add disabled/fault controls. |
| COMP-03 | The copied RGB555 frame API exposes only completed frames with correct identity; host refusals preserve caller storage and the last valid frame retains its identity after a drawing fault. | Private staging, final index swap, sentinels/canaries and fault-after-valid-frame control. |
| GPLAY-01 | A separate original guest or named graphics variant uses guest-owned sprite commands, input, interaction, an ending and replay without host-side rules or drawing. | New source-built guest; host schedules logical input and observes guest state/frame. |
| GPLAY-02 | Equal logical input schedules at equal guest boundaries produce equal semantic results and complete raw frames under regular and irregular advance partitions. | Compare semantic state and full raw bytes across partitions. |
| GPLAY-03 | Reset/reload clears in-flight device work and stale sprite state; at least one diagnostic command sequence is absent from gameplay and works without fixture recognition. | Cancel-stage/output vectors and diagnostic-only sequence. |

## Architecture Patterns

```mermaid
flowchart LR; G[Guest CPU writes VDP1 / VDP2] --> A[Accepted change] --> S[Latch config / swap]; S --> C[Post-CPU pixel cursor: front + NBG0] --> P[Private candidate RGB555] -->|last charged pixel| O[Published bytes + identity]
```

### Composition and sampling

- The pinned tuple is SPCTL `05F800E0=0020`, PRISA `05F800F0=0002`, PRINA `05F800F8=0001`, CCCTL `05F800EC=0000`; other layers/color calculation are inactive. The implementation quote is `Admit SPCTL at 05F800E0 = 0020 (SPCLMD=1, SPTYPE=0, SPCCCS=0, SPCCN=0, SPWINEN=0); PRISA at 05F800F0 = 0002; PRINA at 05F800F8 = 0001; CCCTL at 05F800EC = 0000.` [VERIFIED: `docs/graphics-profile.md:267-269`]. Underlying sprite encoding and priority selection cite the archived [VDP2 sprite format](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_10.htm), [priority rules](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p09_20.htm), and [register fields](https://www.infochunk.com/saturn/segahtml_en/hard/vdp2/hon/p15_30.htm); these are source facts, not hardware observations.
- Use each front-surface RGB word when its opaque marker is set; otherwise use the corresponding NBG0 bitmap word. The source says `RGB selects sprite priority register zero; sprite priority 2 is above NBG0 priority 1.` Quoted budget: `| Composition pixels per transaction | 71680 |` and `| Total units per transaction | 468992 |`. [VERIFIED: `docs/graphics-profile.md:153-165,267-275`]
- Disabled behavior recommendation: display disabled publishes a completed all-zero frame; NBG0 disabled with the valid sprite tuple produces sprite-only output. Unsupported active sprite/layer/color-calculation tuples fault before ownership change or publication and retain the previous frame. Exercise these as separate outcomes; do not treat an unimplemented active mode as disabled. [RECOMMENDATION; disabled case is not otherwise pinned by an active vector]
- Composition begins only after accepted change, never on PTMR END or erase completion. Use a persistent row-major cursor; after input/SMPC and the CPU attempt, sample live unread NBG0, charge and write one candidate pixel, and increment `composition_pixels` with `transaction_units`. The pinned scheduler quote is `The scheduler performs due input, due SMPC, at most one CPU attempt, then at most one charged device unit per timestamp.` Also: `Zero calls perform no unit.` [VERIFIED: `docs/graphics-profile.md:221-229`]

### Publication, failures, and lifecycle

- Keep the previously published frame separate from in-progress output. Allocate/select a candidate buffer at accepted change; the commit is an O(1) published-buffer index swap plus one identity increment after the final pixel. Any draw/device/config/limit fault discards the candidate and preserves published bytes and identity. [VERIFIED: `docs/graphics-profile.md:215-240`; storage implementation is recommendation]
- Increment profile-4 identity once per completed composition, not by profile-3's dispatch cadence; the retained decision states `its frame ID advances per successful publication`. Reset/reload clears cursor, candidate, VDP1 surfaces and published availability. Existing reset coverage quotes `CHECK(vs_instance_copy_video_frame(instance, pixels, FRAME_BYTES, &info) == VS_NOT_READY);`. Host copy refusals leave caller storage untouched. [VERIFIED: `11-COMPATIBILITY-RESEARCH.md:60`; `tests/vdp2_frame_contract.c:297-304`; `include/virtuasaturn/core.h:325-334`]
- Current code allows guest VDP2 VRAM/register stores through profile-4 memory dispatch, while VDP1 controls already refuse pending graphics jobs. Keep VDP2 writes legal during composition; latch only the validated control tuple at accepted change, and let ordered live NBG0 reads see same-timestamp CPU writes if that pixel has not passed. [VERIFIED: `src/core.c:810-905,953-1018,1490-1510`; recommended busy-write rule above]

## Don't Hand-Roll / Common Pitfalls

- Keep one small compositor in `src/core.c`; no renderer dependency, host surface, or whole-frame synchronous pass. [RECOMMENDATION; project prefers a small dependency tree]
- Do not overwrite the published frame while staging; do not increment identity on swap acceptance, END, partial composition, or fault. [VERIFIED: `docs/graphics-profile.md:215-240`]
- Do not confuse opaque RGB black `8000` with transparency `0000`, or mask bit 15 before opacity selection. Retained expected literals are `["8000","0000"]` over `4210` → `["0000","4210"]`; second-end-code surface `["801f","0000","0000","0000","0000"]` over `4210` → `["001f","4210","4210","4210","4210"]`. [VERIFIED: `tests/fixtures/vdp1-diagnostic/expected-vectors.json:126-165`]
- A fault after a valid frame must keep both prior bytes and identity; reset/reload instead makes output unavailable. Include caller canaries, refusal sentinels, exact completion boundary, one/tiny/irregular/max partitions, composition limit, unsupported active tuple, disabled output, and one post-change background mutation before/after its pixel cursor. [VERIFIED: `expected-vectors.json:378-418`; added controls are recommendations]

## Sources and Confidence

- Primary retained sources: `docs/graphics-profile.md`, Phase 11 lifecycle/compatibility records and archived Sega VDP2 citations, Phase 12 source, independent pending vectors. Software inspection covered `include/virtuasaturn/core.h`, `src/core.c`, and both public contracts. [VERIFIED: cited in sections above]
- Hardware claims remain MEDIUM: archived manuals do not establish physical accuracy. Sampling, disabled rendering, staging, reset identity and work timing are emulator policy. No tests/apps were run.

## Security and Validation

- Guest-controlled memory/work remains bounded by existing access checks and pixel quotas; use public CTest contracts with authored fixtures and negative controls. Headless selection must follow AGENTS.md fixture exclusions. [VERIFIED: `docs/graphics-profile.md:158-165`; `AGENTS.md`]
