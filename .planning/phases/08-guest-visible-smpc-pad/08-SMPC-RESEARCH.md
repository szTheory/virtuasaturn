# Phase 8: Guest-visible SMPC Pad — Research

**Researched:** 2026-11-10  
**Domain:** Saturn SMPC, peripheral-only INTBACK  
**Confidence:** MEDIUM — Sega's primary manual was read through a public archive; timing remains unqualified.

## User Constraints

No phase CONTEXT.md was present. Honor the project constraints below and the one-standard-pad, port-1-only scope in the phase goal.

## Summary

Use the manual's peripheral-only INTBACK route (`IREG0=00H`) for one standard digital pad on port 1, with port 2 in 0-byte mode. This returns the pad through OREG and peripheral-control status through SR without requesting RTC, area, cartridge, SMEM, or reset-mode result data. It avoids the diagnostic input latch as the guest device. [CITED: Sega SMPC User's Manual ST-169-R1, §§1.2, 3.1–3.3, pp.4–6, 47–60, 61–71, 82, https://antime.kapsi.fi/sega/files/ST-169-R1-072694.pdf]

**Primary recommendation:** implement only the transaction tuple below; poll SF for completion; leave device timing and command completion cadence as explicit deterministic profile policy, not Saturn-cycle or interrupt claims.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|---|---|---|---|
| SMPC registers, input sample, SR/OREG report | API / Backend (canonical core) | — | Guest bus transactions and report state belong to the deterministic machine; host supplies logical input only. [INFERENCE from AGENTS.md:27–31, INPUT-02:74–77] |

## Project Constraints (from AGENTS.md)

- Keep one deterministic C core; keep host clocks, physical input mapping and presentation outside it. Define input sampling and bounded guest time before freezing the interface. [VERIFIED: AGENTS.md:27–31, 38–43]
- Make support claims profile-specific; region/firmware and video timing are separate dimensions. [VERIFIED: AGENTS.md:32–34]
- Treat LibFuturo as an architectural consideration only; do not require it before a real Saturn consumer proves fit. Keep dependencies small and justify each one. [VERIFIED: AGENTS.md:23–26, 41–43]
- Treat archived SDK material and test binaries as rights-bearing or untrusted; do not commit or redistribute them without documented permission. [VERIFIED: AGENTS.md:44–47]
- Separate source facts, observations, inference, recommendations and unknowns; emulator agreement is not hardware truth. Keep public artifacts self-contained and cite public sources. [VERIFIED: AGENTS.md:58–68]

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|---|---|---|
| INPUT-02 | “A guest obtains standard digital-pad press/release data through the admitted source-supported SMPC INTBACK command/status/OREG path; the host supplies logical buttons only, and the diagnostic latch is not a substitute controller device.” | Peripheral-only INTBACK tuple, SR and four-byte port-1 report below. [VERIFIED: .planning/REQUIREMENTS.md:74–77] |
| INPUT-03 | “A caller supplies bounded logical input at named guest-time boundaries and observes identical guest state and raw frames across fresh instances and different advance chunking for the same sequence.” | Use absolute synthetic event timestamps and a fixed sample/completion ordering; compare full and split advances. [VERIFIED: .planning/REQUIREMENTS.md:78–80] |
| INPUT-04 | “An independent public-path check observes guest-driven state and pixel changes for press, hold and release, along with reset/no-input and unsupported-command behavior, without host writes to private game state.” | Public guest transaction needs independent expected report bytes and guest/frame effects; reset/no-input and unsupported-command cases remain explicit. [VERIFIED: .planning/REQUIREMENTS.md:81–83] |
</phase_requirements>

## Exact Minimal INTBACK Contract

The SMPC manual's register map uses the `0x201000xx` cache-through view. Sega STN-28 defines cache-through as the target address OR `0x20000000`; canonicalize physical `0x001000xx` and cache-through `0x201000xx` aliases to the same SMPC device, and make the guest use the cache-through alias. [CITED: SMPC §1.2, pp.4–6, same PDF; Sega STN-28 §6.1, https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/info/hon/stn28_1.htm]

| Step / result | Exact address or byte value | Meaning and scope |
|---|---|---|
| Access | Every SMPC interface register is byte-only at an odd address. `IREG0/1/2 = 0x20100001/03/05`; `COMREG=0x2010001F`; `OREG0..31=0x20100021..5F` in 2-byte address steps; `SR=0x20100061`; `SF=0x20100063`. | Reject unsupported width/alignment as profile behavior; do not reinterpret words as pairs of registers. [CITED: SMPC §1.2, pp.4–6] |
| IREG0 | `0x00` | Peripheral-only INTBACK: omits date/time, cartridge/area, terminal status, SMEM and reset-mode result data. [CITED: SMPC §3.1, Table 3.3, pp.52–53; §3.2, pp.57–58] |
| IREG1 | `0xCA` | `P2MD=11` (0-byte/no port-2 access), `P1MD=00` (15-byte mode), `PEN=1` (return peripheral data), `OPE=1` (collection-time optimization off), bit 0 zero. [CITED: SMPC §3.2, pp.58–59] |
| IREG2 | `0xF0` | Required unconditionally when issuing INTBACK. [CITED: SMPC §3.2, p.60] |
| Issue | Wait for SF clear, write `SF=0x01`, write IREG parameters, then `COMREG=0x10` | INTBACK command code is `10H`; SH-2 writes only `01H` to SF, bit 0 reads busy, and SMPC clears it at command end. Poll SF bit 0; read completed SR/OREG after it clears. [CITED: SMPC §§1.2, 2.1–2.2, especially p.17 Figure 2.4] |
| Completed SR | `0xCC` under the stated single-pad profile policy | Bit 7=1, `PDL=1` (first peripheral), `NPE=0` (no remaining peripheral data), `RESB=0` (profile models reset switch off), P2 mode `11`, P1 mode `00`. If reset-button state is modeled differently, only RESB changes. [CITED: SMPC §3.2, pp.65–67; RESB=0 is profile policy] |
| OREG0 | `0xF1` | Port-1 status: direct connection has multitap ID `F` and connector count `1`; 0-byte port 2 removes its OREG block, so no port-2 status byte is emitted. [CITED: SMPC §3.2, pp.61–67] |
| OREG1 | `0x02` | Standard digital-pad peripheral ID; its data-size nibble denotes two following bytes. [CITED: SMPC §3.2, pp.68–71; §3.3, Table 3.18, p.82] |
| OREG2 | `0xFF` released; clear pressed bits | Bits 7..0 are Right/Left/Down/Up D-pad, Start, A, C, B; each named button bit is active-low. [CITED: SMPC §3.3, Table 3.18, p.82] |
| OREG3 | `0xFF` released; clear pressed bits | Bits 7..0 are R shoulder, X, Y, Z, L shoulder, `1,1,1`; the three low bits remain 1. R/L here are shoulder buttons, distinct from OREG2 Right/Left D-pad. [CITED: SMPC §3.3, Table 3.18, p.82] |
| Continuation / break | Not used for this tuple | One direct pad fits the 15-byte mode and yields four bytes including port status; do not consume OREG4+ as report data or require zero padding. If an OREG-full condition leaves data (`NPE=1`), SH-2 drains the current block then toggles IREG0 bit 7 to continue; set IREG0 bit 6 to break. Both requests together are prohibited/undefined. [CITED: SMPC §§3.1–3.2, pp.48–52, 61–71] |

Recommended host-to-report mapping: active-high input bits Up, Down, Left, Right, Start, A, B, C, X, Y, Z, L, R map to OREG2 bits `4,5,6,7,3,2,0,1` and OREG3 bits `6,5,4,3,7`; clear the corresponding report bit while pressed. The existing header says: “Logical active-high bits: Up,Down,Left,Right,Start,A,B,C,X,Y,Z,L,R (bits 0..12). This latch is diagnostic policy, not SMPC encoding.” [VERIFIED: include/virtuasaturn/core.h:225–229] [RECOMMENDATION]

## Deterministic Profile Policy (Recommendation)

Sega describes peripheral collection around V-BLANK and notes collection timing depends on connected devices; this phase has no hardware-accurate V-BLANK/SMPC clock model, so those timings cannot be claimed. [CITED: SMPC §3.1, pp.54–57; §3.2, pp.57–59]

- Preserve the public event contract: apply due absolute synthetic input events before same-time CPU work. At the guest's COMREG write, snapshot the current logical state once; publish SR/OREG and clear SF at one fixed named synthetic device boundary before later guest work. A split advance must observe the same boundary and bytes as one combined advance. The sampling-at-issue and completion boundary are profile policy, not hardware facts. [VERIFIED: include/virtuasaturn/core.h:225–229] [ASSUMED]
- Poll SF for this minimal guest path. The manual reports an SMPC interrupt request at peripheral result completion; do not synthesize a guessed interrupt or cycle delay unless a later profile adds source-grounded support. [CITED: SMPC §3.1, pp.48–53] [ASSUMED]
- Limit admitted behavior to this INTBACK tuple, port-1 standard digital pad, and the mapped button inputs. Other SMPC commands/devices and unsupported access forms must report the chosen explicit profile refusal; do not imply general SMPC emulation. [RECOMMENDATION]

## Validation and Security Notes

- Independently assert `F1 02 FF FF` for no input, then exact active-low bytes for press, hold and release; test the source-built guest path, public API, reset/no-input, unsupported command, and same input sequence across fresh instances and split/combined advancement. Pixels must change through guest behavior; report-byte agreement alone is not hardware qualification. [RECOMMENDATION from INPUT-02..04]
- Bound SMPC mapping to the named window, enforce byte-only odd-address access, and keep guest-written command/parameter handling deterministic. Unknown commands and unsupported accesses are untrusted guest input and must not partially mutate modeled state. [RECOMMENDATION from SMPC §1.2 and AGENTS.md:44–47]
- No package is required by this research. Nyquist validation is enabled in `.planning/config.json`; no test/build was run in this research-only task. [VERIFIED: .planning/config.json]

## Rights and Source Limits

The retained bootstrap records that the archive's Sega documentation notice restricts reproduction and grants no implied IP license; this research does not reproduce manuals or use SDK material, protected assets, owner files, hardware or fixtures. The known notice is not new owner confirmation or a rights grant. [VERIFIED: .planning/bootstrap/EMULATOR-DNA.md:43–59, 67–69]

## Assumptions Log

| # | Claim | Risk if Wrong |
|---|---|---|
| A1 | Input is sampled at COMREG issue and reported at the next fixed synthetic device boundary; reset switch is modeled off for the `SR=0xCC` vector. | Changes report visibility/status timing; these are deterministic profile choices, not hardware facts. |
| A2 | Polling SF is sufficient for this profile without a modeled SMPC interrupt. | If the guest requirement later needs interrupt delivery, it needs separately grounded timing and interrupt behavior. |

## Open Questions

1. Confirm the synthetic sampling/completion rule and SF-polling-only guest path as profile decisions before locking the implementation plan. No source evidence resolves hardware timing for this synthetic profile.

## Sources

- Sega SMPC User's Manual ST-169-R1, §§1.2, 2.1–2.2, 3.1–3.3; especially register map pp.4–6, issue/continuation pp.47–60, result/status pp.61–71, standard-pad Table 3.18 p.82: https://antime.kapsi.fi/sega/files/ST-169-R1-072694.pdf
- Sega Bulletin STN-28, §6.1 cache-through addressing: https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/info/hon/stn28_1.htm
- Sega archive reproduction notice: https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/index.htm

**Research date:** 2026-11-10  
**Valid until:** Stable historical protocol facts; recheck only if the manual revision or admitted transaction changes.
