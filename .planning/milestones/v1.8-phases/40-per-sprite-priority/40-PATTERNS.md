# Phase 40: Per-sprite priority - Pattern Map

**Mapped:** 2026-12-10
**Files analyzed:** 6 (5 modified, 1 reference-only)
**Analogs found:** 6 / 6 (no new files; every change lands in an existing seam)

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `src/core.c` | core device model (state machine + per-pixel transform) | event-driven (FETCH/ERASE/COMPOSING jobs) + transform | `src/core.c` profile-8 seams (admission `:1446`, trigger latch `:1536`, compositor `:1708-1766`, command decode `:1824-1833`, register mask `:1284-1291`) | exact (in-place) |
| `include/virtuasaturn/core.h` | public contract header (comment only) | request-response (query struct) | existing `vs_vdp1_command_profile_info` block `:507-558`; profile-8 comment `:502-505` | exact (in-place) |
| `tests/command_profile_contract.c` | test (TAP-style CTest binary) | batch / literal-frame request-response | `tests/sprite_profile_contract.c` `run_indexed_tile_priority` `:1045-1072`, `write_indexed_tile_tuple` `:632-658`, `frame_word` `:85-89`; plus its own harness `:22-63` | role-match + exact harness |
| `docs/graphics-profile.md` | docs | n/a | "Profile-8 per-pixel priority" `:331-373` and "Profile 9 command-record and priority contract" `:408-436` | exact (in-place) |
| `docs/api-contract.md` | docs | n/a | existing `vs_vdp1_command_profile_get` row `:33` | exact (in-place) |
| `src/vdp2.c` | pure comparator (reference only, DO NOT modify) | transform | `vs_vdp2_priority_sprite_wins` `:119-134` | exact (reuse) |

**No new files.** Research (`40-RESEARCH.md` "Recommended Project Structure") confirms the phase is a source-selection change in existing seams.

## Pattern Assignments

### `src/core.c` (core device model, event-driven + transform)

The single analog is the file itself. Copy each profile-8 seam and add a profile-9 branch; never replace the profile-8 expression.

**1. Profile predicate — the only profile-9 gate** (`src/core.c:149-152`):
```c
/* Profile 9 only: admits the JP control flow, CMDLINK and the decode-time
 * next-command address. Profiles 1-8 keep the flat single-list behavior. */
static int is_command_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY;
}
```
Every new behavior goes behind this predicate. `is_indexed_profile` (`:141-145`) stays the outer gate for the shared profile-8/9 branch.

**2. Instance state field + reset** (`src/core.c:44-46`, `:531-534`):
```c
uint32_t graphics_published, graphics_pixel, graphics_display, graphics_background;
uint32_t graphics_tile_mode;
uint32_t graphics_prina;
```
Add `uint32_t graphics_sptype;` beside `graphics_prina`; zero it in the reset block (`instance->graphics_prina = 0;` at `:534`).

**3. Register write mask** (`src/core.c:1284-1291`):
```c
static int vdp2_register_write_mask(const vs_instance *m, size_t offset, uint16_t *out_mask)
{
    if (is_graphics_profile(m->profile_id)) {
        if (offset == 0xe0) {*out_mask=0x073f; return 1;}
        if (offset == 0xec) {*out_mask=0xffff; return 1;}
        if (offset == 0xf0) {*out_mask=0x7777; return 1;}
    }
    switch (offset) { ... }
}
```
Add a profile-9 branch **before** the `is_graphics_profile` block so profile 8 keeps `0x7777` on `0xf0` and refusal on `0xf2`/`0xf4`/`0xf6`:
```c
if (is_command_profile(m->profile_id) &&
    (offset == 0xf0U || offset == 0xf2U || offset == 0xf4U || offset == 0xf6U)) {
    *out_mask = UINT16_C(0x0707); /* two 3-bit fields: bits 2-0 and 10-8 */
    return 1;
}
```
Reserved bits fault at the store because `prepare_passive_guest_write` refuses any bit outside the mask (`src/core.c:2014-2022`):
```c
if (!vdp2_register_write_mask(instance, offset + half, &mask) ||
    (word & (uint16_t)~mask) != 0U) {
    return 0;
}
```

**4. Composition admission** (`src/core.c:1446-1478`, key lines `1451-1463`):
```c
const uint16_t expected_spctl = is_indexed_profile(m->profile_id) ?
    UINT16_C(0x0000) : UINT16_C(0x0020);
if (tv == 0) return 1;
if (tv != 0x8000 ||
    vdp2_register_word(m, 0xe0) != expected_spctl ||
    vdp2_register_word(m, 0xf0) != 2 || vdp2_register_word(m, 0xec) != 0) return 0;
if (is_indexed_profile(m->profile_id) &&
    vdp2_register_word(m, 0x0f8U) > UINT16_C(7)) return 0;
```
Profile 9 must: admit `SPCTL` 0/1 (types 0/1, all other SPCTL bits zero) and skip the `PRISA == 2` pin. Shape (from research Code Example 2):
```c
const uint16_t spctl = vdp2_register_word(m, 0xe0);
const int spctl_ok = is_command_profile(m->profile_id)
    ? (spctl <= UINT16_C(0x0001))
    : (spctl == expected_spctl);
const int prisa_ok = is_command_profile(m->profile_id)
    ? 1
    : (vdp2_register_word(m, 0xf0) == 2);
if (tv != 0x8000 || !spctl_ok || !prisa_ok ||
    vdp2_register_word(m, 0xec) != 0) return 0;
```
Keep the existing `PRINA 0-7` whole-word check (`:1462-1463`) for both indexed profiles.

**5. Trigger latch** (`src/core.c:1536-1551`):
```c
if (w->job != VS_GRAPHICS_JOB_ERASED) goto refuse;
failure = VS_GUEST_FAULT_GRAPHICS_CONFIGURATION;
if (!graphics_composition_admitted(m)) goto refuse;
m->graphics_tile_mode = (uint32_t)(is_tile_profile(m->profile_id) &&
                                   vdp2_register_word(m, 0x028U) == 0x0000U);
m->graphics_display = vdp2_register_word(m, 0) == 0x8000;
m->graphics_prina = vdp2_register_word(m, 0x0f8U) & UINT16_C(7);
```
Add after the PRINA latch:
```c
if (is_command_profile(m->profile_id))
    m->graphics_sptype = vdp2_register_word(m, 0x0e0U) & UINT16_C(0x0f);
```
The `goto refuse` + `failure = VS_GUEST_FAULT_GRAPHICS_CONFIGURATION` structure is the fault pattern; reuse it (do not invent a new fault kind).

**6. Compositor — the one line to branch** (`src/core.c:1708-1747`, line `1722`):
```c
if (is_indexed_profile(m->profile_id)) {
    ...
    const uint32_t sprite_priority = vdp2_register_word(m, 0x0f0U) & 7U;
    const uint32_t nbg0_priority = m->graphics_prina;
    const int sprite_opaque = (sprite & UINT16_C(0x000F)) != 0U;
    ...
    if (vs_vdp2_priority_sprite_wins(sprite_priority, sprite_opaque,
                                     nbg0_priority, nbg0_raw_opaque)) {
        color = m->vdp2.cram[((sprite >> 4U) & UINT16_C(0x007F)) * 16U +
                             (sprite & UINT16_C(0x000F))];
    } else if (nbg0_raw_opaque && nbg0_priority != 0U) {
        color = (uint16_t)(nbg0_word & UINT16_C(0x7fff));
    } else {
        color = 0U;
    }
}
```
Replace **only** the `sprite_priority` line with a profile branch; everything below (opacity, NBG0 word, comparator call, CRAM decode, bit-15 mask) is unchanged:
```c
uint32_t sprite_priority;
if (is_command_profile(m->profile_id)) {
    const uint32_t pr = (m->graphics_sptype == 0U)
        ? (((uint32_t)sprite >> 14U) & UINT32_C(0x3))
        : (((uint32_t)sprite >> 13U) & UINT32_C(0x7));
    const size_t pr_offset = 0x0f0U + (size_t)(pr >> 1U) * 2U;
    const uint32_t pr_shift = (pr & 1U) ? 8U : 0U;
    sprite_priority = ((uint32_t)vdp2_register_word(m, pr_offset) >> pr_shift) & 7U;
} else {
    sprite_priority = vdp2_register_word(m, 0x0f0U) & 7U; /* profile 8, unchanged */
}
```
`vdp2_register_word` is the private read helper (`src/core.c:365-368`); it reads the register array directly, so `PRISB`-`PRISD` need no `vdp2_register_readable` change.

**7. CMDCOLR admission — widen for profile 9 only** (`src/core.c:1824-1833`):
```c
if (indexed) {
    /* Mode 0 (16-colour colour bank) with ECD 0/1 and SPD 0; CMDCOLR's
     * PR bits 15-14, CC bits 13-11 and low 4 bits must be zero, leaving
     * the 7-bit palette (bits 10-4). CMDSRCA is 0x20-aligned. */
    if ((c[2] & UINT16_C(0xFF7F)) != 0 ||
        (c[3] & UINT16_C(0xF80F)) != 0 ||
        (c[4] & 3U) != 0 || (c[5] & 0xC000U) != 0) goto command_fault;
}
```
Change the `c[3]` mask to a profile-conditional (research Code Example 4):
```c
const uint16_t cmdcolr_mask = is_command_profile(m->profile_id)
    ? UINT16_C(0x180F)   /* admit PR 15-13; refuse CC 12-11 and low 3-0 */
    : UINT16_C(0xF80F);  /* profile 8: unchanged */
if ((c[2] & UINT16_C(0xFF7F)) != 0 ||
    (c[3] & cmdcolr_mask) != 0 ||
    (c[4] & 3U) != 0 || (c[5] & 0xC000U) != 0) goto command_fault;
```

**8. Surface word construction — reuse, do not change** (`src/core.c:1870`):
```c
m->vdp1_pending=(uint16_t)((m->vdp1_command[3] & UINT16_C(0xFFF0)) | code);
```
This is where the PR bits ride into the drawing surface word; no change needed.

**9. Machine string truth-up** (`src/core.c:728-733`):
```c
out_info->machine = profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY ?
    "Sega Saturn target; provisional master SH-2 profile built on profile 8; graphics, no audio; "
    ...
    "skip-next/skip-assign); per-sprite priority remains the Phase 40 target; "
```
Replace `per-sprite priority remains the Phase 40 target` with the implemented-in-Phase-40 wording. The test asserts this string (see below), so change both together.

**10. Query comment truth-up** (`src/core.c:1043-1047`):
```c
/* Profile 9 command-record and priority capability: the pinned contract frozen
 * in 38-GATE.md. The command-list control is implemented in Phase 39; only the
 * per-sprite priority fields remain the Phase 40 target. ... */
```
Change "remain the Phase 40 target" to implemented-in-Phase-40 wording.

### `include/virtuasaturn/core.h` (public contract header, comment only)

**Analog:** the existing profile-9 block `:507-558` (itself). No struct/field changes.

**Comment to update** (`include/virtuasaturn/core.h:507-511`):
```c
/* Profile-9 command-record and priority contract pinned by the frozen gate record
 * (38-GATE.md). The command-list control (command_list_available and the JP
 * fields) is implemented in Phase 39; only the per-sprite priority fields remain
 * the Phase 40 target. The inherited profile-8 surface facts are the profile-8
 * values profile 9 builds on. */
```
Also `:554-556`:
```c
/* Profile 9 only: the required pointer precedes the profile check and output is
 * unchanged on refusal. The command-list control is implemented in Phase 39;
 * only the per-sprite priority fields remain the Phase 40 target. */
```
And the profile-9 profile comment at `:243-244`. The priority fields themselves (`:528-542`) are already declared; do not add fields.

### `tests/command_profile_contract.c` (test, literal-frame)

**Analog:** `tests/sprite_profile_contract.c` literal-frame harness; reuse its helpers verbatim where possible. The local harness (`:22-63`) already has `put`/`imm`/`op`, `launch`/`launch_profile8`, `drain`, and `sprite9`.

**Frame assertion helper** (`tests/sprite_profile_contract.c:85-89`):
```c
static int frame_word(const uint8_t *pixels, size_t x, size_t y, uint16_t expected)
{
    const size_t offset = y * 640U + x * 2U;
    return pixels[offset] == (uint8_t)(expected >> 8U) && pixels[offset + 1U] == (uint8_t)expected;
}
```

**Tile tuple + literal-frame scene** (`tests/sprite_profile_contract.c:632-658`, `:1045-1072`):
```c
/* The profile-8 tile tuple: the profile-7 tile tuple with SPCTL=0x0000. */
static void write_indexed_tile_tuple(void)
{
    store(REG + 0x000U, 0x8000, W_WORD); /* TVMD: display on */
    ...
    store(REG + 0x0f8U, 0x0001, W_WORD); /* PRINA */
    store(REG + 0x0e0U, 0x0000, W_WORD); /* SPCTL: profile-8 tuple */
    store(REG + 0x0f0U, 0x0002, W_WORD); /* PRISA */
    store(REG + 0x0ecU, 0x0000, W_WORD); /* CCCTL */
}
```
```c
static int run_indexed_tile_priority(uint16_t prina, uint16_t tile_char_word,
                                     uint16_t source_word, uint16_t cram_tile,
                                     uint16_t cram_sprite, uint8_t *pixels,
                                     vs_video_frame_info *info)
{
    begin();
    write_indexed_tile_tuple();
    store(CRAM + 2U, cram_tile, W_WORD);    /* CRAM[1] tile colour */
    store(CRAM + 34U, cram_sprite, W_WORD); /* CRAM[17] sprite colour */
    store(VRAM + 0x2000U, tile_char_word, W_WORD); /* char 0x100 */
    store(VRAM + 0x20U, 0x0100, W_WORD);           /* PNT cell 16 */
    write_indexed_sprite_command(0x0010, 0x0000, 0x0100, 0x0101, 0, 0);
    store(VDP1 + 0x800U, source_word, W_WORD);
    store(VDP1 + 0x802U, 0x0000, W_WORD);
    write_indexed_erase_span();
    drive_fetch_erase_wait();
    store(REG + 0x0f8U, prina, W_WORD); /* override PRINA after the tuple */
    store(UINT32_C(0x05d00002), 0x0003, W_WORD); /* trigger composition */
    nops(4U);
    ...
    if (run_to_frame(m, pixels, info)) ok = 1;
    ...
}
```
Copy this shape into `command_profile_contract.c`. Profile 9 differs only in the tuple: `SPCTL` = `0x0000`/`0x0001`, `PRISA`-`PRISD` values, and `CMDCOLR` carrying the PR bits (`0x4000`/`0x8000`/`0xC000` for type 0 PR 1/2/3; up to `0xE000` for type 1). Keep the profile-8 tile/bitmap tuple values as the non-vacuous control.

**Erase/drive pattern** (`tests/sprite_profile_contract.c:136-152`) — required or FBCR=3 faults `GRAPHICS_TRANSITION`:
```c
static void write_indexed_erase_span(void)
{
    store(UINT32_C(0x05d00006), 0x0000, W_WORD); /* EWDR */
    store(UINT32_C(0x05d00008), 0x0000, W_WORD); /* erase left/top */
    store(UINT32_C(0x05d0000a), 0x0200, W_WORD); /* erase right: 8x1 */
}
static void drive_fetch_erase_wait(void)
{
    store(UINT32_C(0x05d00004), 0x0001, W_WORD); /* FETCH */
    bounded_wait(40U);
    store(UINT32_C(0x05d00002), 0x0002, W_WORD); /* ERASE */
    bounded_wait(40U);
}
```

**Case registration** (`tests/command_profile_contract.c:564-598`): add `check_case` entries to the `cases[]` array. The binary prints `1..<count>` from `sizeof cases`, so adding cases does **not** change the CTest count (still one CTest binary; headless selection stays 62).

**Machine-string assertion to update together with `src/core.c:728-733`** (`tests/command_profile_contract.c:161-166`):
```c
CHECK(p9.machine != NULL &&
      strstr(p9.machine, "implements the Phase 39 VDP1 command-list control") != NULL);
CHECK(p9.machine != NULL &&
      strstr(p9.machine, "per-sprite priority remains the Phase 40 target") != NULL);
```

**Preservation digest** (`tests/command_profile_contract.c:195-244`): hashes profiles 1-7 metadata only (`profiles[]` at `:222-226` excludes 8/9). Do not add profile 9; the `0x13d34bad` digest must stay.

### `docs/graphics-profile.md` (docs)

**Analog:** "Profile-8 per-pixel priority" `:331-373` (prose + literal-frame table) and "Profile 9 command-record and priority contract" `:408-436` (integration-point table).

Update the sentence at `:419` (`Per-sprite priority remains the Phase 40 target.`) and add a short profile-9 priority subsection modelled on the profile-8 section: PR bit positions, PR2-PR0 → register/field selection (38-GATE row 5), per-pixel comparison rule (row 16), the CMDCOLR model-policy carrier paragraph (context decision), and a literal-frame table like the profile-8 table at `:359-368`. The existing style is a markdown table with a "Rule" column and an "executable in ..." sentence.

### `docs/api-contract.md` (docs)

**Analog:** the existing row `:33`. Edit only the tail clause `the per-sprite priority fields remain the Phase 40 target` to the implemented-in-Phase-40 wording; keep the fault-kind values (23/24) and the anchor link unchanged.

### `src/vdp2.c` (reference only — do not modify)

**Analog:** `vs_vdp2_priority_sprite_wins` (`src/vdp2.c:119-134`):
```c
int vs_vdp2_priority_sprite_wins(uint32_t sprite_priority, int sprite_opaque,
                                 uint32_t nbg0_priority, int nbg0_opaque)
{
    const uint32_t sprite_field = sprite_priority & 7U;
    const uint32_t nbg0_field = nbg0_priority & 7U;
    const int sprite_visible = sprite_opaque != 0 && sprite_field != 0U;
    const int nbg0_visible = nbg0_opaque != 0 && nbg0_field != 0U;
    if (!sprite_visible) return 0;
    if (!nbg0_visible) return 1;
    return sprite_field >= nbg0_field;
}
```
Phase 40 changes only the `sprite_priority` argument; the comparator already encodes larger-wins, tie-to-sprite, and priority-0-transparent.

## Shared Patterns

### Profile gating
**Source:** `src/core.c:149-152` (`is_command_profile`)
**Apply to:** every new branch in `src/core.c`. Profiles 1-8 must remain byte-identical; the `0x13d34bad` digest and `sprite_profile_contract` frames are the guard.

### Trigger-latched frame state
**Source:** `src/core.c:1536-1551`
**Apply to:** `graphics_sptype` (latch at FBCR=3, not per pixel). `PRINA` and tile mode are already latched the same way.

### Typed faults, not new kinds
**Source:** `src/core.c:1538` (`failure = VS_GUEST_FAULT_GRAPHICS_CONFIGURATION; ... goto refuse`) and `:1898` (`command_fault:` → `VS_GUEST_FAULT_GRAPHICS_COMMAND`)
**Apply to:** SPTYPE 2-F rejection at the trigger (CONFIGURATION) and CMDCOLR PR-bit rejection at decode (COMMAND). Do not append a fault enum value.

### Reserved-bit refusal at the store
**Source:** `src/core.c:2014-2022` via `vdp2_register_write_mask` (`:1284-1291`)
**Apply to:** `PRISA`-`PRISD` profile-9 mask `0x0707`; any bit outside the mask is a data fault before composition.

### Literal-frame observation through the public API
**Source:** `tests/sprite_profile_contract.c:167-181` (`run_to_frame` → `vs_instance_copy_video_frame`) and `:85-89` (`frame_word`)
**Apply to:** all new test cases. No private state injection; the harness drives a guest SH-2 program and observes only the published frame.

### Preservation digest
**Source:** `tests/command_profile_contract.c:195-244`
**Apply to:** verify `check_preservation_digest` still returns `0x13d34bad`; it covers profiles 1-7 metadata and must not be extended.

## No Analog Found

None. Every modified file has an in-place analog; no new file is created.

## Metadata

**Analog search scope:** `src/`, `include/virtuasaturn/`, `tests/`, `docs/`, `CMakeLists.txt` (registration only, unchanged).
**Files scanned:** `src/core.c` (targeted ranges), `src/vdp2.c`, `tests/command_profile_contract.c`, `tests/sprite_profile_contract.c`, `include/virtuasaturn/core.h`, `docs/graphics-profile.md`, `docs/api-contract.md`, `CMakeLists.txt:790-810`.
**Tracked-source gate:** all named analog paths verified git-tracked via `git ls-files`.
**Pattern extraction date:** 2026-12-10.
