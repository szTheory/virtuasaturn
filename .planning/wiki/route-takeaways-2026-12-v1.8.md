# Route takeaways — v1.8 scoping (2026-12)

**Purpose:** Facts, corrections and process lessons found while scoping v1.8 (VDP1 command record and
per-sprite priority). Not a spec. Re-read the cited primary sources before turning anything here into
a requirement. Labels: `[S]` source fact, `[O]` project observation, `[I]` inference, `[U]` unknown,
`[D]` owner decision.

## The priority field (a correction to the route memo)

- `[S]` `CMDCOLR` (`p06_40`) names **no priority field**. It is the colour bank: 16 bits with the
  lower 4 fixed to zero, 12/10/9/8 bits by colour mode. In 16-colour mode the bank is bits 15-4.
- `[S]` Priority lives in the **sprite data** (the 16-bit words VDP1 writes). `SPTYPE` (`SPCTL`
  bits 3-0) sets how many PR bits exist: Type 0 = PR1-PR0 at bits 15-14; Type 1 = PR2-PR0 at bits
  15-13; missing bits read as 0. RGB data selects sprite register 0.
- `[S]` The PR value selects one of **eight** VDP2 sprite priority registers: PRISA `1800F0H`,
  PRISB `F2`, PRISC `F4`, PRISD `F6`, each holding two 3-bit values at bits 2-0 and 10-8. Value 0 is
  transparent; larger wins; a tie goes to the sprite (`p11_10` Table 11.1: Sprite > RBG0 > NBG0 >
  NBG1 > NBG2 > NBG3).
- `[S]` `SPCLMD=1` is prohibited with 8-bit/dot data (`p09_21`).
- `[O]` The repo's profile-8 `CMDCOLR` mask forcing bits 15-14 to zero (`src/core.c:1684`) is
  **correct** for profile 8, not a misreading. Profile 9 changes the reading, not the mask's meaning.
- `[I]` The route memo cited `vdp1/hon/p09_20.htm`, which 404s; the real section 9.2 is under
  `vdp2/hon/`. A direct primary read resolved the ambiguity in about one minute and changed the
  recommendation's risk rating. Lesson: a cited page that does not load is not evidence.

## Command-list control

- `[S]` `CMDCTRL` bits 14-12: 000 next, 001 assign, 010 call, 011 return, 100 skip-next, 101
  skip-assign, 110 skip-call, 111 skip-return (`p06_10`).
- `[S]` `CMDLINK` is a 16-bit VRAM address/8 at +0x02; tables are 0x20-aligned so the low 2 bits are
  zero (`p06_20`). Jump-next advances to the table at +0x20 and ignores `CMDLINK`.
- `[S]` Nesting by jump call is one level; calls inside subroutines are prohibited (`p06_10`).
- `[U]` Return-address storage, unmatched-return behaviour and depth>1 are not stated. Call/return
  is therefore deferred to v1.9 with the unknown named; v1.8 admits next/assign/skip-next/skip-assign.
- `[O]` The engine today accepts exactly one flat list: fetch starts at VRAM 0, advances
  `command_address += 32`, END is `0x8000`, and any other `CMDCTRL` faults (`src/core.c:1664-1677`).
- `[O]` The 4,096-fetched-word cap is the **only** enforced list bound; every record costs 16 words,
  so a loop faults after 256 records regardless of revisits. The 256-record counter is reported work
  info, not an independent bound (`src/core.c:1667`).
- `[O]` A `CMDLINK` target is not validated today; an unvalidated link can address past
  `vdp1_vram` (`0x80000`). v1.8 must validate: 32-byte aligned and at most `0x7FFE0`.
- `[O]` `finish_sprite_pixel` advances by 32 unconditionally (`src/core.c:1564`); jumps require the
  next address at record decode, not at pixel finish.

## 8bpp sprites

- `[S]` Colour mode 4 is 256 colours, 8 bits/dot, end code `0xFF`, transparent `0x00`; `CMDCOLR`
  carries the top 8 bits of the colour bank and the lower 8 bits are written (`p06_36`, `p06_40`).
- `[U]` The sprite-to-CRAM index formula is not on the fetched pages. v1.8 cuts 8bpp; it is deferred
  with this blocker named.

## Repo and process observations

- `[O]` Contract drift is real and cheap to fix: `README.md:23` says 57 tests against the 61-test
  gate; `include/virtuasaturn/core.h:571,623` still names profiles "3, 4, 5 and provisional 6";
  `docs/qualification.md:2416` says `--profile 6|7`; `--frame` admits `5|6|7` and excludes profile 8
  (`src/headless.c:1163`).
- `[O]` Budget: 61 headless tests, 300 s deadline; installed copy 221,037 of 262,144 B (1,107 B slack
  against the 40,000 B guard); tracer builder 51,459 of 65,536 B. No bound is raised in v1.8.
- `[O]` The full sanitizer gate is load-sensitive on `original_graphics_game_contract` (50.9-53.0 s
  of 58 s). v1.8 measures and isolates it or records the exact trigger.
- `[I]` Process lesson: the adversarial pass caught a double standard (cutting 8bpp for a `[U]`
  while shipping call/return with one). Adopting its amendments before the owner gate was cheaper
  than discovering the inconsistency in a phase plan.

## Owner decisions

- `[D]` 2026-12-10: v1.8 is the VDP1 command record and per-sprite priority, selected over NBG1 and
  the observability route.
- `[D]` 2026-12-10: the 142 local commits stay local; no push, tag or release.

## Provenance

Route memos and synthesis in [research/v1.8-scope](../research/v1.8-scope/), including
[ADVERSARIAL.md](../research/v1.8-scope/ADVERSARIAL.md). Primary pages read 2026-12-10: VDP1
`p06_10`, `p06_20`, `p06_40`; VDP2 `p09_10`, `p09_20`, `p09_21`, `p11_10`. Repo at `48c2191`.
No build, test or app ran. Confidence MEDIUM-HIGH; the register/priority facts are HIGH, the
cost estimates MEDIUM.
