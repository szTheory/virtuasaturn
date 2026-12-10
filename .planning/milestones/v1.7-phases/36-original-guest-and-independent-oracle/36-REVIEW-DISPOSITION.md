# Phase 36: Review Finding Dispositions

**Review:** `36-REVIEW.md`
**Fixed at:** 2026-12-10
**Scope:** Warning WR-01 fixed; Info findings applied when cheap and safe.

| Finding | Severity | Disposition | Commit |
|---------|----------|-------------|--------|
| WR-01 | Warning | Fixed — added reachable tie and zero-priority comparator cases to the oracle self-check | `ae12933` |
| IN-01 | Info | Fixed — removed unused `HERE`/`VECTORS` constants | `8e94871` |
| IN-02 | Info | Fixed — corrected the stale 60000-byte comment to 73728 | `68fad2e` |
| IN-03 | Info | Not fixed — see below | — |
| IN-04 | Info (necessity) | Fixed — dropped the dead measurements truthiness guard | `561fe3e` |

## IN-03: command 0 relies on implicit zeroed VDP1 VRAM

**Not fixed.** Writing `CMDCTRL` explicitly for command 0 is a behavior-neutral
change (the value is already zero from `vs_instance_create`'s `calloc`), but it
changes the guest source and therefore both the source digest and the assembled
image identity. It also shifts the observed second-frame tick from `471816` to
`471824` because the added instructions move the composition start across an
observation boundary.

Adopting it would require re-pinning a deliberately frozen measurement in
`scripts/build_sh2_kernels.py`, `tests/original_indexed_game_runner.py`,
`tests/fixtures/original-indexed-game/manifest.json` and
`tests/fixtures/original-indexed-game/expected.json`, plus the source and image
digests in the provenance manifest and expected record. That is a multi-file
re-pin of a pinned qualification measurement for a cosmetic robustness nit, not
a cheap or safe review fix. The record's determinism is already guaranteed by
the core's zero-initialized VDP1 VRAM, and the review classed the finding as
informational.

## Verification

- `python3 -I tests/fixtures/original-indexed-game/oracle.py --self-check` — TAP
  `1..7`, all `ok`, `# indexed oracle self-check: PASS`.
- `--check-vectors expected-vectors.json` — byte-for-byte match.
- Adversarial mutation of the oracle (tie `>=` -> `>`, delete the `prisa` guard,
  delete the `prina` guard) each fails the new `comparator` self-check point.
- `ctest --test-dir build/headless -R '^(original_indexed_game_contract|indexed_oracle_self_check)$'`
  — 2/2 passed.
- `./scripts/check.sh --headless` — 60/60 selected tests passed.
