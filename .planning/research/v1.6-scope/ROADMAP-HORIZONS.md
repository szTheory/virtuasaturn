# Roadmap horizons — VirtuaSaturn (post-v1.5)

**Prepared:** 2026-12-09. **Status:** read-only recommendation; every future milestone still needs fresh scoping and owner approval. Ratings 1-5: **V** = value, **H** = headless-verifiability, **R** = risk (5 = highest). Labels: [O] repo observation, [I] inference/recommendation, [U] unknown. All table rows are [I] recommendations grounded in [O] unless marked. Headless-only qualification; native authority declined; no rights, hardware, publication, paid-service or release authority is implied.

**Ambition:** full Saturn fidelity. This ladder sequences verifiable slices; it does not lower the goal. v1.6 would start at Phase 28.

## Horizon ladder

| Horizon | Milestone idea | One-line goal | V/H/R | Depends on | Headless now? | Change trigger |
|---|---|---|---|---|---|---|
| **Immediate (v1.6)** | Tile background plane: CRAM + 16-colour cell NBG0 | Add colour RAM and a 16-colour cell-mode background plane under RGB sprites, VBlank-paced, with literal-pixel oracles; Phase 28 folds the v1.5 debt. | 4/3/3 | v1.5 (done); CRAM seam (built here); profile-6 cell admission or a new profile 7 | Yes (frame dumps + literal oracles); app-visible no, profile 6 is not host-admitted | Fresh primary source on the cell-mode cycle tuple; owner wants indexed sprites first; native authority granted |
| **Near (v1.7)** | Indexed-colour sprites + per-dot priority | Add CRAM-bank 4/8bpp palette sprites, command-list control and per-dot priority against the tile plane. | 3/4/3 | v1.6 CRAM + tile plane | Yes (literal lookup + priority table) | After v1.6; a source contradicting priority tie order or flip corner |
| **Near (v1.8)** | VDP2 second plane and rotation | Add NBG1 and rotation/scroll parameters composing with NBG0 and sprites. | 3/3/3 | v1.6 CRAM + cell admission; v1.7 priority | Yes (literal addressing), medium timing | Primary source or owner-authorized hardware evidence for rotation sampling; owner prefers timing first |
| **Near alt (v1.8)** | Profile-6 host admission (headless route) | Admit profile 6 to the headless/installed host route so existing CPU/interrupt/graphics work is observable; the AppKit observation stays owner-gated. | 4/3/2 | Headless route now; native authority for AppKit | Partially (headless/installed yes; AppKit no) | Owner grants native authority; owner wants visible progress |
| **Mid** | 68000 sound CPU + driver-style audio; SCSP DSP/FM/LFO | Add a 68K sound CPU, a driver-style audio path and SCSP DSP/FM/LFO. | 3 now / 4 long / 2 / 5 | Timing model; v1.5 (done); rights review for tools and vectors | No (no compiled-C 68K oracle; no primary driver protocol) | Primary source for the driver protocol; a licensed hardware-referenced 68K suite; timing model lands |
| **Mid** | Deterministic timing model: cycle/state, cache, on-chip peripherals, address errors, SCU DMA | Replace one-tick-per-dispatch with a documented cycle/state model plus cache, peripherals, address-error delivery and SCU DMA. | 4/2/4 | v1.5 (done); primary cycle tables | Partial (model predicates, not hardware truth) | Primary source or owner-authorized hardware evidence for cycle timing; owner prefers fidelity over visible slices |
| **Mid** | Boot/media Tier 0: authored disc, area code, open HLE boot | Add an authored 2048-byte-sector disc, area code in INTBACK and an open HLE boot stub. | 2/2/4 | Timing model; v1.5 (done); owner call on hardware-ID string | Yes but weak/unqualified | Owner call on IP.BIN/area-code/hardware-ID string; a lawful firmware-free boot route |
| **Mid** | Host breadth and performance baseline | Qualify a second local platform and a named correct-workload performance baseline. | 3/3/3 | A second local host; unchanged canonical bounds | Partial (needs a host) | Owner provides a second host/OS; canonical bound pressure |
| **Long / owner-gated** | Guest-visible CD block and backup memory | Model the CD block and durable backup memory. | 4/2/4 | Boot/media Tier 0; timing model; owner authority | No (needs rights/hardware or a lawful HLE route) | Owner supplies authority/files or approves a lawful HLE route |
| **Long / owner-gated** | Retail boot and broad compatibility | Boot retail discs and broaden compatibility. | 5/1/5 | CD block; timing model; hardware | No | Documented permission, hardware access, rights |
| **Long / owner-gated** | Hardware timing/accuracy qualification | Qualify the model against real Saturn hardware. | 4/1/4 | Owner hardware | No | Owner authorizes hardware measurement |
| **Long / owner-gated** | LibFuturo adoption and API alignment | Evaluate current LibFuturo source/revision and adopt only with a real consumer. | 3/3/3 | Current LibFuturo source; a real consumer | Partial (evaluation yes; adoption needs owner) | LibFuturo publishes a Saturn profile/consumer; owner approves adoption |
| **Long / owner-gated** | License, visibility, first publication, release channel | Choose license, visibility, first publication and release channel. | 3/n-a/3 | Owner decision | n/a | Owner decision |
| **Long / owner-gated** | Paid services / hosted CI | Authorize paid services or hosted CI beyond local. | 2/n-a/3 | Owner budget | n/a | Owner budget |

## Carried debt [O]

| Item | State | Trigger / disposition |
|---|---|---|
| v1.5 WARNING-1 | Non-UNIX SH-2 proof tests register only under UNIX+runner, but `check.py` names them unconditionally | Non-UNIX host or changed registration guard; fold into v1.6 Phase 1 |
| v1.5 WARNING-2 | Installed interrupt validator lacks a synthetic negative-control class | Any change to that validator; fold into v1.6 Phase 1 |
| WR-01 | Canonical native/sanitize set still requires headless-only tests (native-gate inconsistency) | Native authority granted or native route re-validated; accept until then |
| 24-01 SUMMARY count note | Says 44; final count is 46 | Historical; no action |
| Earlier debt | WR-05 copy cap, WR-02 counters, WR-03 self-test, WR-04 audio reload, P18 IN-*, P15/P17 IN-* | Many folded in v1.4/v1.5; retained triggers in [DEBT-VERIFICATION.md](../v1.4-scope/DEBT-VERIFICATION.md) §3 |

## Unobserved boundaries [O/U]

- Saturn hardware behavior, accuracy and timing; production interrupt delivery and wake latency — addressed only by the hardware-qualification long item.
- Native/AppKit behavior and canonical evidence (still bound to the historical v1.3 source) — near-alt v1.8 or owner-gated.
- Audio on the interrupt path — mid 68K/timing items.
- Retail/firmware/disc boot — long CD-block and retail-boot items.
- Other hosts and behavior under other host loads — mid host-breadth item.
- Profile 6 is not host-admitted, so every graphics/interrupt payoff remains a headless byte array until near-alt v1.8.
- No owner UAT is needed for headless software predicates; missing hardware/rights evidence stays missing rather than invented.

## Ordering rationale [I]

- **v1.6 graphics first** because it is the most headless-visible slice and builds the CRAM seam that sprites and the second plane reuse; it also exercises the new interrupt path (VBlank pacing) end-to-end. Fold the small v1.5 debt into Phase 28 rather than spending a milestone on it.
- **v1.7 sprites** share CRAM and are the smallest visible delta; per-dot priority only becomes observable once v1.6 gives a second plane to prioritize against.
- **v1.8 second plane/rotation** extends the same seam. The profile-6 host-admission alternative is the strongest "visible" move and closes a real unobserved boundary, but its AppKit half needs native authority.
- **Timing model and 68K audio wait** because they have the weakest oracles (no hardware timing truth; no compiled-C 68K oracle) and depend on the graphics/interrupt seams; they strengthen every later device claim but produce no new picture.
- **Boot waits** because its oracle is weak and rights-exposed; **host breadth** is orthogonal and can interleave; **long items** need authority the project does not have.

## Strongest case against this ordering [I]

The graphics-first ladder spends milestones on synthetic device slices on a machine that still cannot run ordinary Saturn software; the cell-mode cycle tuple is a fresh source-reading risk right after the project got the bitmap tuple wrong once; and with native authority declined, every "visible" payoff is a headless byte array because profile 6 is not host-admitted. A timing-model-first ordering would make every later device claim stronger and unblock audio driver behavior and boot, at the cost of no new picture and a documented-model-only oracle. A profile-6 host-admission milestone would make the existing work visible and is arguably the real gap, but it needs native authority the owner has declined. The counter is that the tile plane is a schedule cost, not a truth cost, and it builds the seam the rest of the graphics ladder needs.

## Provenance

[O] Repo read at HEAD `448f2a0` (v1.5 closed), 2026-12-09: [PROJECT.md](../../PROJECT.md), [ROADMAP.md](../../ROADMAP.md), [rolling-priorities.md](../../wiki/rolling-priorities.md), [route-takeaways-2026-11.md](../../wiki/route-takeaways-2026-11.md), [route-takeaways-2026-12-v1.5.md](../../wiki/route-takeaways-2026-12-v1.5.md), [v1.5-MILESTONE-AUDIT.md](../../milestones/v1.5-MILESTONE-AUDIT.md), [qualification.md](../../../docs/qualification.md), [AUTONOMY.md](../../AUTONOMY.md), [v1.5 ROUTE-COMPARISON.md](../v1.5-scope/ROUTE-COMPARISON.md), [DEBT-VERIFICATION.md](../v1.4-scope/DEBT-VERIFICATION.md). No build, test, app, hardware or external fetch ran. Ratings are recommendations, not commitments; [I] unless a row is marked [U] or [O].
