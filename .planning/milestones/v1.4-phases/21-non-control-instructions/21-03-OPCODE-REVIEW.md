# Phase 21 Plan 21-03: Opcode and Vector Audit

**Verdict:** PASS. No opcode-field or expected-state/memory mismatch was found in the requested scope. The XTRCT manual-section citation noted during review has been corrected in the fixture and plan. This was a read-only audit; no tests were run.

| Opcode/form | Encoded field mapping checked against `src/sh2_decode.c` / `.h` | Vector outcome check | Verdict |
|---|---|---|---|
| `80nd/81nd` and `84md/85md` displaced B/W | `m` (bits 7:4) is base; low `d` is displacement; stores/loads use implicit R0 | Maximum `d=15` scales by 1/2 to `0x06020020`; sign-extended load values and surrounding store sentinels match | PASS |
| `1nmd` / `5nmd` displaced L | Store uses base `n`, source `m`; load uses base `m`, destination `n`; low `d` scales by 4 | `d=15` reaches `0x06020020`; the `n=m` load alias reads from the pre-write base | PASS |
| `0nm4/5/6` and `0nmC/D/E` indexed B/W/L | Stores use base `n`, source `m`; loads use base `m`, destination `n`; R0 is the unscaled index | All widths reach the intended spans; R0 source/index, R0 destination/index, and base/destination aliases are seeded and expected correctly | PASS |
| `C0/C1/C2dd` and `C4/C5/C6dd` GBR-relative B/W/L | Low `d` is unsigned; GBR is implicit; R0 is implicit source/destination | GBR bases plus `255 × width` equal `0x06020020`; sign extension and stores match the spans | PASS |
| `C7dd` MOVA | Low `d` is unsigned; R0 is implicit destination | Normal rows compute aligned `(PC+4)` bases at PC bit 1 clear/set; BRA delay row computes from latched target plus 2 and differs from sequential-PC result | PASS |
| `6nm8/9` SWAP.B/W | Source `m`, destination `n` | Asymmetric SWAP.B preserves source high half and swaps low bytes; aliased SWAP.W exchanges halves | PASS |
| `2nmd` XTRCT | Source `m`, destination `n` | Distinct and aliased operands produce `(Rm << 16) | (Rn >> 16)` | PASS |
| Legacy `2nm0`, `6nm1/2`, `9ndd`, `Dndd` MOV | Direct store uses `n` base/`m` source; indirect and PC-relative loads use documented destination fields | Correct direct byte store, indirect signed word/full long loads, and PC-relative words `0x001b` / `0x001b0009` at aligned target addresses | PASS |

**Citation confirmation:** `tests/fixtures/sh2-noncontrol/vectors.h:853,857` and `.planning/phases/21-non-control-instructions/21-03-PLAN.md:112` now cite Rev. 5 §6.1.72 for XTRCT, matching the [official Renesas Rev. 5 manual table of contents](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706#page=13). No findings remain.
