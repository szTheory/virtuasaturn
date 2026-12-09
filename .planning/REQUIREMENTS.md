# Requirements: VirtuaSaturn

**Defined:** 2026-12-08
**Milestone:** v1.5 Interrupts and synthetic raster
**Core Value:** Run Saturn software faithfully through one deterministic machine whose behavior and host integration can be independently verified.

## v1 Requirements

All v1.5 evidence is headless and non-canonical. Native/AppKit authority was declined on 2026-12-09 and is not requested.

### Synthetic raster

- [x] **TIM-01**: A public query reports the synthetic raster constants (263 lines, 224 effective, ticks per line and phase anchors), the synthetic time policy and the not-modelled source mask; `hardware_timing_qualified` stays 0; a build with a wrong constant fails the contract.
- [x] **TIM-02**: Over one frame a guest-visible counter observes exactly 263 HBlank-IN events, one VBlank-IN after 224 effective lines and one VBlank-OUT at line 262 at literal tick numbers; with TVMD.DISP=1, TVSTAT bits 3 and 2 agree at sampled ticks; with DISP=0, VBLANK reads 1.
- [x] **TIM-03**: Timer 0 sets its IST bit at T0C values 0, 1, 2, 224, 225 and 263 at literal lines; 264 and 1023 never fire; TENB=0 suppresses it; the counter clears at VBlank-OUT.

### SCU register window

- [x] **SCU-01**: IMS resets to `0x0000BFFF` with 1 = masked and the four modeled bit-to-source assignments stated; IST resets to 0 and is read-only to the guest; only longword cache-through access is admitted; a wrong width or address, an IST write, or clearing an unimplemented IMS bit is a typed fault with no partial commit; the reset-unmasked unimplemented bit never fires.
- [x] **SCU-02**: A masked event remains set while masked; an IMS write also writes its value to IST (source-backed mask-change clear): enabled sources' pending bits clear and masked bits maintain; only the accepted bit clears on acceptance (model policy, no primary source); a simultaneously pending source remains pending.
- [x] **SCU-03**: Within one tick, HBlank-IN is processed before Timer 0; an IMS write takes effect at the next tick boundary.

### SH-2 acceptance and wake

- [x] **INT-01**: An interrupt is accepted only if its level exceeds SR I3-I0; the frame pushes SR then PC (PC at SP, SR at SP+4, SP -= 8), sets I3-I0 to the accepted level, and jumps to `VBR + 4n` without a delay slot; RTE resumes the exact saved PC.
- [x] **INT-02**: No interrupt is accepted in the delay slot of a delayed branch, nor immediately after LDC/LDC.L/STC/STC.L/LDS/LDS.L/STS/STS.L; a not-taken BT/S or BF/S has no delay slot in this model but still inhibits the following instruction; the next eligible instruction accepts.
- [x] **INT-03**: The wake predicate returns the highest level of a source pending now or able to occur later this frame above the mask; with mask 15 it returns 0 and sleep is terminal; with mask 0 the raster advances and the CPU wakes at the next source; the saved PC is the instruction after SLEEP; a masked source does not wake.
- [x] **INT-04**: Acceptance costs one tick and zero instructions, wake adds zero ticks, and clearing the accepted IST bit prevents handler re-entry on RTE.

### Invariance and qualification

- [x] **PART-01**: Schedules of 1, 17, 211, 997 and 4096 ticks with cuts at event ticks, branch/slot, post-LDC, entry, sleep and RTE produce identical CPU, RAM, IST, IMS, T0C, counter, count and stop state.
- [x] **QUAL-01**: Profiles 1-5 digests and the profile-6 exception words are byte-identical to v1.4; the installed profile-6 public observation is unchanged; its bound header and archive identities are re-recorded because the public header and archive change.
- [x] **QUAL-02**: Each required mutant fails its owning test: wrong vector, inverted mask, accept in slot, missing inhibit, T0C off by one, no wake, no IST clear, wrong HBlank count, clear-all-IST-bits, masked event dropped, same-tick order reversed and clear-only-on-mask-change; a simultaneous-source test shows HBlank accepted while Timer 0 remains pending.
- [x] **QUAL-03**: Five-guest throughput is measured before and after on the final source with identical output digests; no speed claim is made.

### Guest and public contract

- [x] **GAME-01**: An original GNU-assembled guest sleeps, wakes per frame, counts HBlanks, marks one line with Timer 0 and completes with literal counters; it runs through a C contract that calls `vs_instance_advance` in chunks of at most 4096 ticks, with the public runner used only for fragments below its 200,000-tick cap.
- [x] **API-01**: The interrupt profile reports `interrupts_available=1`, `hardware_timing_qualified=0`, a named raster and source policy, and a not-modelled mask covering slave CPU, NMI, SMPC, SCU DMA and sprite-end; a work query publishes raised and accepted counts per source, sleep ticks and last line; no new stop reason or status is added.

## Future Requirements

- Audio cadence under the raster (the 512-tick audio cadence does not fit the 1024-tick line).
- Cycle/state timing, cache and bus contention.
- SMPC/PAD interrupts, slave CPU, SCU DMA, NMI and sprite-end delivery.
- Native/AppKit host admission and frame-per-callback pacing for profile 6.
- Boot/media Tier 0 and any retail or firmware behavior.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Cycle/state timing or latency claims | No checkable source model; the milestone claims a source-ordered model on synthetic time only. |
| Audio in profile 6 | The 1024-tick raster does not fit the existing 512-tick audio cadence; a cadence decision is a separate milestone. |
| Native/AppKit authority | Declined on 2026-12-09; all evidence is headless and non-canonical. |
| Retail/firmware boot | No rights or oracle path; remains owner-gated. |
| Other emulators as oracles | Non-authoritative cross-checks only; no code copying. |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| TIM-01 | Phase 24 | Complete |
| TIM-02 | Phase 24 | Complete |
| TIM-03 | Phase 24 | Complete |
| SCU-01 | Phase 24 | Complete |
| SCU-02 | Phase 24 | Complete |
| SCU-03 | Phase 24 | Complete |
| INT-01 | Phase 25 | Complete |
| INT-02 | Phase 25 | Complete |
| INT-03 | Phase 26 | Complete |
| INT-04 | Phase 25 | Complete |
| PART-01 | Phase 26 | Complete |
| QUAL-01 | Phase 27 | Complete |
| QUAL-02 | Phase 27 | Complete |
| QUAL-03 | Phase 27 | Complete |
| GAME-01 | Phase 27 | Complete |
| API-01 | Phase 27 | Complete |

**Coverage:**
- v1.5 requirements: 16 total
- Mapped to phases: 16 (100%)
- Unmapped: 0

---
*Requirements defined: 2026-12-08*
*Last updated: 2026-12-08 after v1.5 scope approval and roadmap mapping*
