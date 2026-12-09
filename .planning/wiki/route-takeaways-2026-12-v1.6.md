# Route research takeaways (v1.6 scoping, 2026-12-09)

Distilled from [../research/v1.6-scope/](../research/v1.6-scope/). Archived Sega manuals are cited, never reproduced. Re-read primary documents at phase research.

## Route

- [O] The tile background plane is the most headless-visible next slice and builds the CRAM seam indexed sprites need. Profile 6 already composes a frame headlessly, so no new frame API is needed.
- [O] Profile 6 is not host-admitted (`appkit_host.m` admits 3/4/5 only), so every graphics payoff is a headless frame dump while native authority is declined.
- [I] New profile 7 built on profile 6 is the owner-approved shape: it preserves 1-6 behavior, keeps VBlank-paced scroll, and avoids turning profile 6 into the everything-profile. "Built on 6" means editing the profile predicates, not free inheritance; `tests/profile6_contract.c` must be deliberately updated because it asserts profile 7 is unsupported.
- [O] Priority is deferred: the current composition path ignores PRINA/PRISA, so the tile plane stays strictly under sprites and per-dot priority moves to v1.7.

## Source facts

- [S] CHCTLA `N0CHCN` 000 = 16 colours, `N0BMEN` 0 = cell, `N0CHSZ` 0 = 1x1 cell (8x8 dots).
- [S] CRAM 4 KB = 2048 x 16-bit at `0x05F00000`; mode 0 = 1024 colours; entry bit 15=CC, 14-10=B, 9-5=G, 4-0=R; mode 0 mirrors the first half.
- [S] 4bpp cell = 32 bytes, 16 words, row-major, high nibble leftmost (MEDIUM: converted figure).
- [S] CRAM index = 7-bit palette (PNT P[3:0] + PNCN0 P[6:4]) + 4-bit dot; CRAOFA adds a 3-bit offset x 200H.
- [S] Dot code 0 transparent when `N0TPON`=0; PRINA 0 = transparent, larger wins.
- [S] 16-colour at 1x = 1 character read; PN read = 1. Candidate tuple 04EF/FFFF (T0 PN, T1 CG, T2 CPU, T3 NA); 44EF has no PN read and is wrong for tile.
- [U] Table 3.4 timing limits, character-number x20H unit, PNT base formula, CRAM mirror on hardware, PNCN0 polarity, PNT 1-word vs 2-word layout.

## Verification

- [I] Strongest oracles: pinned literal rows for CRAM order/mirror, cell nibbles, PNT fields, exact row-0 pixels, scroll/wrap and admission. A second Python oracle with independent address arithmetic plus a mutating self-check avoids a same-team assumption.
- [I] The developer runner cannot run a profile-7 guest: `src/sh2_run.c` hard-codes profile 6 and its record asserts `profile == 6`. Use a public-API C contract in <=4096-tick chunks.
- [I] 14 candidate mutants collapse to 12 after priority is deferred; add owners for CRAM window/byte refusal, power-on zero, per-register admission, PROF metadata, preservation and last-good retention.
- [O] The headless deadline is 300 s (`scripts/check.py`); the 58 s figure is native-only. Projection: 50 tests, ~15-18 s plain, ~30-36 s sanitized.

## Process

- [I] The dedicated adversarial pass caught real defects the draft missed: a false "existing owners unchanged" claim, mixed PNT formats in the oracle rows, two mutants for an excluded feature, and contradictory budget figures. Use one at every scoping.
- [I] Fold small debt (WARNING-2) into the milestone; do not spend a milestone on debt-only work, and do not claim WARNING-1 closed without a non-UNIX host.

Provenance: [ROUTE-COMPARISON](../research/v1.6-scope/ROUTE-COMPARISON.md), [VDP2-TILE-SOURCE](../research/v1.6-scope/VDP2-TILE-SOURCE.md), [INTEGRATION](../research/v1.6-scope/INTEGRATION.md), [VERIFICATION-DESIGN](../research/v1.6-scope/VERIFICATION-DESIGN.md), [ROADMAP-HORIZONS](../research/v1.6-scope/ROADMAP-HORIZONS.md), [ADVERSARIAL](../research/v1.6-scope/ADVERSARIAL.md) (2026-12-09). MEDIUM-HIGH confidence; no build or test ran during scoping.
