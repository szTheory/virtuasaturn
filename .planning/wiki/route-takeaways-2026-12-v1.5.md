# Route research takeaways (v1.5 scoping, 2026-12-08)

Distilled from [../research/v1.5-scope/](../research/v1.5-scope/). Archived Sega manuals are cited, never reproduced. Re-read primary documents at phase research.

## Interrupts and synthetic timing

- [S] The load-bearing SH7604 facts hold literally: level > SR.I3-I0, decode-time detection, SR-then-PC frame (PC at SP, SR at SP+4), `VBR+4n`, no-delay entry, the inhibit list, SLEEP wake only on an acceptable interrupt, saved PC = next instruction, reset SR mask 15 / VBR 0.
- [S] SCU vectors/levels are 40h/15, 41h/14, 42h/13, 43h/12; IMS resets 0000BFFFh (1 = masked); IST resets 0 (1 = occurred); Timer 0 T0C is 25FE0090h and TENB is T1MD bit 0 at 25FE0098h; the NTSC 263/224-line T0C table is literal.
- [U] The central rule — the SCU clears an IST bit when the CPU accepts the interrupt — has no primary source. Keep it model policy; the only documented clears are write-0-to-IST (prohibited by ST-210 No.07) and the official library's mask-change write (ST-162-R1 §2.1-2.2).
- [S] TVSTAT.VBLANK is valid only when TVMD.DISP=1; with DISP=0 it always reads 1 (Technical Bulletin #13). Add a DISP=0 case.
- [S] SH7604 Table 2.16 p.38 mislabels BT as the delayed branch and omits BT/S; use Table 4.10 / §4.5.1 for the inhibit list.
- [S] AIACK (25FE00A8h) is A-Bus-only. The circulating "Bulletin #7 auto-clear/IACK" claim is false; Bulletin #7 is the disc-format change.
- [S] ST-162-R1 documents that SYS_SETSCUIM writes the mask value to IST: enabled sources' pending bits clear, masked bits maintain. This is source-backed and conflicts with a simple "masked events deliver on unmask" policy.

## Integration

- [O] The entry primitive, eligibility gate, inhibit flag, exception frame, SR/VBR, RTE and SLEEP already exist. The milestone is the source side, tick-loop integration, wake and observability.
- [I] Put raster/IMS/IST/Timer 0/vector selection in a new `src/scu.c`; keep `core.c` for instance state, bus windows and the once-per-tick call; keep the CPU entry in `sh2.c`.
- [I] The wake predicate must return a source pending now **or able to occur later this frame above the mask**; otherwise a sleeping CPU never wakes because `terminal_waiting` stops the loop before the future event.
- [O] The existing `vs_sh2_enter_interrupt` refuses a waiting CPU and `terminal_waiting` is called with level 0. Add a wake-capable internal primitive and pass a wakeable level at the call sites; keep the existing seam and signature for the gate tests.
- [O] Profile-6 reset SR should become `0xF0` (source mask 15) to preserve sleep terminality; the current reset 0 would make future raster sources wake a sleeping CPU.
- [O] The 200,000-tick runner/proof caps are below one 269,312-tick frame; per-frame guests must use a C contract calling `advance` in <=4096-tick chunks, or the caps must be raised.

## Route

- [O/I] The tile background plane is more visible headless (new frame content, literal-pixel oracles); interrupts win on dependency order and unblock audio cadence, VBlank pacing, boot and real software.
- [O] The v1.4 approval was conditioned on interrupts following as v1.5; changing route reopens that condition.
- [O] Profile 6 keeps its one-way name `direct-load-sh2-provisional`; this milestone resolves the feature condition (interrupts unavailable), not the hardware-unqualified label.

## Verification

- [I] The strongest oracle is a manual-derived literal frame/vector/inhibit table exercised by a guest that records SP, SP+4 and the handler PC for every source.
- [I] The weakest claim is IST clear-on-acceptance; a same-team guest encodes the same assumption, so mutants show sensitivity only to imagined mutations.
- [I] Required mutants: wrong vector, inverted mask, accept in slot, missing inhibit, T0C off by one, no wake, no IST clear, wrong HBlank count, clear-all-IST-bits, masked event dropped, same-tick order reversed, clear-only-on-mask-change.

## Process

- [I] The dedicated adversarial pass caught four real defects the draft missed: an undefined wake predicate, a profile-label collision with the one-way name, the mask-change IST clear conflicting with "deliver on unmask," and three requirements with no owning mutant. Use one at every scoping.

Provenance: [INTERRUPT-INTEGRATION](../research/v1.5-scope/INTERRUPT-INTEGRATION.md), [SOURCE-RECHECK](../research/v1.5-scope/SOURCE-RECHECK.md), [ROUTE-COMPARISON](../research/v1.5-scope/ROUTE-COMPARISON.md), [VERIFICATION-DESIGN](../research/v1.5-scope/VERIFICATION-DESIGN.md), [ADVERSARIAL](../research/v1.5-scope/ADVERSARIAL.md) (2026-12-08). MEDIUM-HIGH confidence; no build or test ran during scoping.
