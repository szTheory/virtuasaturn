# Phase 40: Per-sprite priority - Research

**Researched:** 2026-12-10
**Domain:** Saturn VDP1 command record + VDP2 per-sprite priority composition (profile 9, headless C emulator core)
**Confidence:** HIGH

## Summary

Profile 9 already inherits the profile-8 indexed surface and command-list control. The
only missing behavior is the priority source: profile 8 uses a fixed `PRISA` field
(`sprite_priority = vdp2_register_word(m, 0x0f0U) & 7U`), while profile 9 must read the
sprite's `PR2-PR0` from the raw surface word, select one of the eight `PRISA`-`PRISD`
fields, and compare that live per-pixel value against NBG0's latched `PRINA`. The
existing comparator `vs_vdp2_priority_sprite_wins` already implements "larger wins, tie
to sprite, priority 0 transparent", so the composition rule itself needs no change.

The one non-obvious fact is **where the PR bits enter the model**. The drawing surface
word is built as `(CMDCOLR & 0xFFF0) | code` (`src/core.c:1870`). Profile 8's CMDCOLR
admission requires bits 15-11 zero, so profile-8 surface words carry PR=0 and the fixed
`PRISA` supplies priority. Profile 9 must therefore admit the PR bits through CMDCOLR's
high bits (the VDP1 16-color color-bank field is bits 15-4 per the VDP1 manual), and
then interpret them per `SPTYPE` at composition. Everything else is a profile-gated
additive branch.

**Primary recommendation:** Add a profile-9-only path that (1) admits `SPCTL` SPTYPE
0/1, (2) widens the profile-9 CMDCOLR admission to admit bits 15-13 while still refusing
CC bits 12-11 and low bits 3-0, (3) makes `PRISA`-`PRISD` writable with mask `0x0707`,
(4) latches `SPTYPE` at the FBCR=3 trigger, and (5) extracts the selected field live in
the existing compositor branch, reusing `vs_vdp2_priority_sprite_wins`. Keep every
branch behind `is_command_profile` so profiles 1-8 and `0x13d34bad` are byte-identical.

## User Constraints

<user_constraints>
### Locked Decisions (from 40-CONTEXT.md)

**SPTYPE and PR extraction (from 38-GATE.md rows 1-5, 16)**
- `SPTYPE` is the VDP2 `SPCTL` field: types 0 and 1 are admitted; types 2-F fault before publication. Profiles 1-8 keep the existing `SPCTL=0x0000` admission. — **Reversibility:** reversible — profile-gated internal check.
- Type 0 carries `PR1-PR0` in sprite-data bits 15-14; type 1 carries `PR2-PR0` in bits 15-13; missing high-order bits read 0. — **Reversibility:** reversible — pinned by gate rows 1-3.
- `PR2-PR0` select the eight priority fields: 000 → `PRISA` bits 2-0, 001 → `PRISA` bits 10-8, 010 → `PRISB` bits 2-0, 011 → `PRISB` bits 10-8, 100 → `PRISC` bits 2-0, 101 → `PRISC` bits 10-8, 110 → `PRISD` bits 2-0, 111 → `PRISD` bits 10-8. — **Reversibility:** reversible — pinned by gate row 5.

**Composition**
- The selected 3-bit priority is compared per pixel against NBG0's `PRINA`: the larger value wins, an equal priority gives the sprite the tie, and priority 0 is transparent. — **Reversibility:** reversible — pinned by gate row 16.
- The selected priority field is read live at each composition pixel, matching profile 8's live `PRISA` read; `SPTYPE` is latched at the trigger with the rest of the admitted frame state. — **Reversibility:** reversible — internal model policy.
- Profiles 1-8 keep their exact frozen priority behavior and `0x13d34bad` digest; every new branch is gated on `is_command_profile`. — **Reversibility:** reversible — profile-gated.

**Tests and query**
- Literal frames pin one sprite above and one below NBG0 in the same frame, a tie, and a priority-0 case; extend `tests/command_profile_contract.c` so the 62-test count does not cascade. — **Reversibility:** reversible — test layout.
- The profile-9 query's `sptype_*`/`pr_*`/`priority_*` fields are the already-declared target contract; Phase 40 implements them and updates the comment from "target" to "implemented in Phase 40". No new public struct or field. — **Reversibility:** reversible — comment-only contract update.

**Decided autonomously**
- [SPTYPE admission] Q: "Which types are admitted?" → Selected: "SPCTL SPTYPE 0 and 1 only; types 2-F fault; profiles 1-8 keep SPCTL=0x0000" — profile-gated internal check.
- [PR extraction] Q: "Where are the priority bits?" → Selected: "Type 0 = bits 15-14; Type 1 = bits 15-13; missing bits read 0" — pinned by gate rows 1-3.
- [Register selection] Q: "How is PR mapped?" → Selected: "PR index 0-7 to the PRISA-PRISD fields per gate row 5" — pinned by gate row 5.
- [Composition] Q: "How is priority compared?" → Selected: "Selected field vs NBG0 PRINA per pixel; larger wins; tie to sprite; 0 transparent" — pinned by gate row 16.
- [Sampling] Q: "Live or latched field?" → Selected: "Read the selected field live per pixel, matching profile 8; latch SPTYPE at the trigger" — internal model policy.
- [Preservation/tests] Q: "How are profiles 1-8 and frames covered?" → Selected: "Profiles 1-8 frozen; literal above/below/tie/zero frames; extend command_profile_contract" — test layout.

### Claude's Discretion
Exact helper names, the PR-extraction structure, the literal scene arrangement and the test case layout are at Claude's discretion. Reuse the existing profile-8 compositor and `tests/command_profile_contract.c` patterns; do not invent a framework.

### Deferred Ideas (OUT OF SCOPE)
8bpp/256-colour sprites, call/return and skip-call/skip-return, sprite-vs-sprite priority (not a hardware field), NBG1, the timing model, boot Tier 0, the LibFuturo adapter, host breadth, native/AppKit, audio in profile 9, any new dependency, and any bound raise.
</user_constraints>

## Phase Requirements

<phase_requirements>
| ID | Description | Research Support |
|----|-------------|------------------|
| PRS-01 | `SPTYPE` admits types 0 and 1 with their documented PR bit positions; other types fault. | `SPCTL` SPTYPE is bits 3-0 (store mask `0x073f`); profile 9 admits `0x0000`/`0x0001`, faults `>1` at the FBCR=3 trigger with `VS_GUEST_FAULT_GRAPHICS_CONFIGURATION`. See Seam 1 and 2. |
| PRS-02 | `PRISA`-`PRISD` admit their 3-bit fields; sprite priority is read from the surface word's PR bits per `SPTYPE`. | Add `0xf0`/`0xf2`/`0xf4`/`0xf6` write masks for profile 9 (`0x0707`); the surface word is `(CMDCOLR & 0xFFF0) \| code`, so widen the profile-9 CMDCOLR admission to admit bits 15-13. Extract PR per latched SPTYPE. See Seam 3 and 4. |
| PRS-03 | Composition compares the selected sprite priority per pixel against NBG0; larger wins, equal gives the sprite the tie, priority 0 transparent. | `vs_vdp2_priority_sprite_wins` already implements the rule (`src/vdp2.c:119-134`); only the `sprite_priority` argument changes for profile 9. See Seam 5. |
| PRS-04 | Literal frames pin one sprite above and one below NBG0 in the same frame, a tie case, and a priority-0 case. | Extend `tests/command_profile_contract.c` with tile/bitmap tuple + CMDCOLR PR + source nibbles + CRAM; reuse the `sprite_profile_contract.c` `run_indexed_tile_priority` pattern. One CTest binary, so the 62-test headless count is unchanged. See Validation Architecture. |
</phase_requirements>

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| SPTYPE admission, PR extraction, register selection | Deterministic core (`src/core.c`) | — | The core is the single canonical machine; the priority source is internal device state. |
| PRISA-PRISD register admission | Deterministic core (VDP2 register write mask, `src/core.c:1284`) | — | Guest stores are validated in the core's passive-write preflight; no host path. |
| Per-pixel priority comparison | Deterministic core compositor (`src/core.c:1708-1766`) | `src/vdp2.c` comparator | Composition is device work inside `graphics_step`; the pure comparator lives in `vdp2.c`. |
| Literal-frame observation | Headless test (`tests/command_profile_contract.c`) | — | Only the public API (`vs_instance_copy_video_frame`) observes the published frame; no private injection. |
| Contract truth-up | Public headers/docs (`include/virtuasaturn/core.h`, `docs/graphics-profile.md`, `docs/api-contract.md`) | — | Comment-only; the profile-9 struct already declares the fields. |

## Standard Stack

### Core
| Library | Version | Purpose | Why Standard |
|---------|---------|---------|--------------|
| C17 (`CMAKE_C_STANDARD 17`) | Apple clang 21.0.0 | Core implementation language | Project rule: portable C; CMakeLists sets C17 required. |
| CMake | 4.4.3 | Build and test registration | Existing build system; `command_profile_contract` is registered at `CMakeLists.txt:798-802`. |
| CTest | 4.4.3 | Headless test runner | Canonical check (`scripts/check.sh --headless`). |
| Python 3 | 3.15.2 | Test runners/contract scripts | Existing runner scripts; not needed for the C test itself. |

### Supporting
| Library | Version | Purpose | When to Use |
|---------|---------|---------|-------------|
| Ninja | 1.13.2 | Build generator | Existing `build/headless` tree uses it. |

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Extending `command_profile_contract.c` | New `priority_profile_contract.c` CTest | New binary would raise the headless test count; the phase explicitly says "so the 62-test count does not cascade". |
| Union CMDCOLR mask `0x180F` | Type-specific mask from live SPCTL at draw | Type-specific mask can fault a type-0 CC2 bit, but requires a draw-time SPTYPE read that can diverge from the trigger-latched value; the union mask is simpler and latch-consistent. |
| `PRISA`-`PRISD` mask `0x0707` | `0x7777` (like `PRINA`/profile-8 `PRISA`) | `0x7777` admits unused reserved bits; `0x0707` makes "admit their two 3-bit fields" literal and refuses reserved bits at the store. |

**Installation:** none. No new dependency is added (project rule: small flat tree; deferred list forbids any new dependency).

**Version verification:** toolchain probed this session: `Apple clang version 21.0.0`, `cmake version 4.4.3`, `ctest version 4.4.3`, `Python 3.15.2`, `ninja 1.13.2`. No package registry lookup is applicable.

## Package Legitimacy Audit

No external packages are installed in this phase. The phase is a profile-gated C change plus a test extension; the deferred list forbids any new dependency. Not applicable.

## Architecture Patterns

### System Architecture Diagram

```
guest SH-2 stores
      |
      v
+---------------------------+     +------------------------------+
| VDP1 command record       |     | VDP2 registers               |
| CMDCTRL/CMDLINK/CMDCOLR   |     | SPCTL (SPTYPE 3-0)           |
| CMDPMOD/CMDSRCA/CMDSIZE   |     | PRISA/PRISB/PRISC/PRISD      |
| CMDXA/CMDYA               |     | PRINA                        |
+-------------+-------------+     +---------------+--------------+
              |                                   |
              v                                   |
  command decode (draw phase)                     |
  - admit CMDCOLR per profile                     |
  - build surface word                            |
    (CMDCOLR & 0xFFF0) | code                     |
              |                                   |
              v                                   |
  +---------------------------+                   |
  | drawing surface (raw word)|                   |
  +-------------+-------------+                   |
                |                                 |
      FBCR=3 trigger: admit SPCTL/PRISA/PRINA/CCCTL,
      latch SPTYPE + PRINA + tile/bitmap mode
                |                                 |
                v                                 v
  +-------------------------------------------------------+
  | compositor per pixel (graphics_step COMPOSING)        |
  |  sprite = surface word                                |
  |  sprite_opaque = (sprite & 0xF) != 0                  |
  |  profile 8: priority = PRISA & 7                      |
  |  profile 9: pr = SPTYPE==0 ? (sprite>>14)&3           |
  |                          : (sprite>>13)&7             |
  |             priority = field(pr) live                 |
  |  vs_vdp2_priority_sprite_wins(priority, opaque,       |
  |                               PRINA, nbg0_opaque)     |
  |  decode CRAM[(sprite>>4 & 0x7F)*16 + (sprite & 0xF)]  |
  +---------------------------+---------------------------+
                              |
                              v
                 published RGB555 frame (320x224)
```

### Recommended Project Structure

No new files. The change lands in existing seams:
```
src/core.c                              # admission, trigger latch, compositor
src/vdp2.c                              # comparator (unchanged)
include/virtuasaturn/core.h             # comment truth-up only
tests/command_profile_contract.c        # new literal-frame cases
docs/graphics-profile.md                # implemented-in-Phase-40 text
docs/api-contract.md                    # implemented-in-Phase-40 text
```

### Pattern 1: Profile-gated additive seam
**What:** Every new behavior is guarded by `is_command_profile(m->profile_id)`, the
exact-equality predicate for profile 9. Profiles 1-8 keep their existing branch.
**When to use:** Any change that touches shared admission/composition code.
**Example:**
```c
/* src/core.c:149-152 — the only profile-9 predicate */
static int is_command_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY;
}
```

### Pattern 2: Trigger-latched frame state
**What:** The FBCR=3 trigger validates the tuple, then latches the values composition
must not see change mid-frame (`graphics_tile_mode`, `graphics_display`,
`graphics_prina`). Profile 9 adds `graphics_sptype`.
**When to use:** Any value composition reads once per frame but the guest could rewrite
between trigger and publish.
**Example:**
```c
/* src/core.c:1544-1548 — existing latch pattern */
m->graphics_display = vdp2_register_word(m, 0) == 0x8000;
m->graphics_prina = vdp2_register_word(m, 0x0f8U) & UINT16_C(7);
```

### Pattern 3: Literal-frame test harness
**What:** A guest program stores the VDP2 tuple, CRAM entries, VDP1 command record,
source nibbles and erase span; the test advances until the frame publishes, then asserts
exact pixels with `frame_word`.
**When to use:** Any composition behavior that must be observed, not inferred.
**Example:** `tests/sprite_profile_contract.c:1045-1072` (`run_indexed_tile_priority`).

### Anti-Patterns to Avoid
- **Changing `sprite_priority` for all indexed profiles:** profile 8 must stay
  byte-identical; branch on `is_command_profile`, do not replace line 1722 globally.
- **Reading SPTYPE per pixel:** the context pins SPTYPE as trigger-latched; only the
  selected priority field is live per pixel.
- **Validating PR bits at the store only:** the surface word's PR bits come from
  CMDCOLR at command decode, so the CMDCOLR admission is the gate, not the VDP2
  register store.
- **Adding a new CTest binary:** it would raise the 62-test count; extend the existing
  `command_profile_contract` cases.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Priority comparison | A new per-pixel comparator | `vs_vdp2_priority_sprite_wins` (`src/vdp2.c:119-134`) | Already encodes larger-wins, tie-to-sprite, priority-0-transparent, and the raw-opacity flags. |
| PR register selection | A table of 8 cases | `offset = 0x0f0 + (pr >> 1) * 2; shift = (pr & 1) ? 8 : 0` | Derives gate row 5 directly; fewer branches, no mismatch. |
| Surface word construction | A new sprite-data encoder | Existing `(CMDCOLR & 0xFFF0) \| code` (`src/core.c:1870`) | The model already builds the VDP2 sprite-data word; PR bits ride in CMDCOLR's high bits. |
| Frame observation | Private state injection | `vs_instance_copy_video_frame` | Public API; preserves the "no host write path into private device state" rule. |
| Test harness | A new guest assembler | `tests/command_profile_contract.c` `put`/`imm`/`op` and `sprite_profile_contract.c` tuple helpers | Reuse the established SH-2 store harness. |

**Key insight:** The comparator and surface-word construction already exist; Phase 40 is
a *source-selection* change (where `sprite_priority` comes from), not a new rendering
algorithm.

## Runtime State Inventory

Not a rename/refactor/migration phase. Omitted.

## Common Pitfalls

### Pitfall 1: Assuming CMDCOLR carries no PR bits
**What goes wrong:** Implementing PR extraction without widening CMDCOLR admission leaves
every surface word's PR bits zero, so every sprite reads priority 0 and is transparent.
**Why it happens:** 38-GATE row 17 says CMDCOLR "has no priority field"; the PR bits are
the high bits of the VDP1 16-color color-bank field that VDP1 copies into the framebuffer
word. Profile 8 deliberately requires them zero; profile 9 must admit them.
**How to avoid:** For profile 9, admit CMDCOLR bits 15-13 (the union of type-0 PR 15-14
and type-1 PR 15-13) and still require CC bits 12-11 and low bits 3-0 zero.
**Warning signs:** All sprites transparent; literal frames show only NBG0.

### Pitfall 2: Leaving the `PRISA == 2` admission in place
**What goes wrong:** `graphics_composition_admitted` currently returns 0 when
`vdp2_register_word(m, 0xf0) != 2` (`src/core.c:1458`). Profile 9 needs `PRISA` field
values other than 2 (and the high field too), so the trigger would fault every frame.
**Why it happens:** The check was written for profiles 1-8.
**How to avoid:** Gate the `PRISA == 2` check on `!is_command_profile`; profile 9 admits
any two-field value via the `0x0707` mask.
**Warning signs:** `VS_GUEST_FAULT_GRAPHICS_CONFIGURATION` at FBCR=3 for profile 9.

### Pitfall 3: Changing profile 8's compositor line
**What goes wrong:** Replacing `vdp2_register_word(m, 0x0f0U) & 7U` globally changes
profile 8's published frames and breaks `sprite_profile_contract`.
**Why it happens:** The line is in the shared `is_indexed_profile` branch.
**How to avoid:** Compute `sprite_priority` with a profile-9 branch and keep the exact
profile-8 expression in the else arm.
**Warning signs:** `sprite_profile_contract` priority rows fail; `0x13d34bad` preserved
but profile-8 frame literals change.

### Pitfall 4: Wrong PR bit shift or missing-bit handling
**What goes wrong:** Type 0 uses bits 15-14 (2 bits) and type 1 uses bits 15-13 (3 bits).
Using `(sprite >> 14) & 7` for type 0 reads bit 13 (CC2) as PR2.
**Why it happens:** The two types have different widths.
**How to avoid:** Type 0: `(sprite >> 14) & 0x3` (PR2=0); type 1: `(sprite >> 13) & 0x7`.
**Warning signs:** A type-0 sprite selects register 4-7 when bit 13 is set.

### Pitfall 5: Forgetting that `PRISA`-`PRISD` are write-refused today
**What goes wrong:** `vdp2_register_write_mask` returns 0 for `0xf2`/`0xf4`/`0xf6`
(default case), so a guest store to `PRISB` faults before composition.
**Why it happens:** Only `PRISA` (`0xf0`) and `PRINA` (`0xf8`) are writable for graphics
profiles today.
**How to avoid:** Add profile-9 `0xf0`/`0xf2`/`0xf4`/`0xf6` masks *before* the
`is_graphics_profile` block so profile 8 keeps `0x7777`/refusal.
**Warning signs:** Data fault on a `PRISB` store in the new test.

### Pitfall 6: Erasing the surface before composing
**What goes wrong:** FBCR=3 refuses unless `w->job == VS_GRAPHICS_JOB_ERASED`
(`src/core.c:1537`). A literal-frame test that jumps from draw to FBCR=3 faults.
**Why it happens:** The composition trigger requires the erase step.
**How to avoid:** Follow `sprite_profile_contract.c`'s `drive_fetch_erase_wait` pattern:
FBCR=1, wait, ERASE (offset 2, value 2), wait, then FBCR=3.
**Warning signs:** `VS_GUEST_FAULT_GRAPHICS_TRANSITION` at the composition trigger.

## Code Examples

### 1. Current admission seam (to modify)
```c
/* src/core.c:1453-1458 — profiles 1-8 fixed tuple; profile 9 needs 0/1 and no PRISA==2 */
const uint16_t expected_spctl = is_indexed_profile(m->profile_id) ?
    UINT16_C(0x0000) : UINT16_C(0x0020);
if (tv != 0x8000 ||
    vdp2_register_word(m, 0xe0) != expected_spctl ||
    vdp2_register_word(m, 0xf0) != 2 || vdp2_register_word(m, 0xec) != 0) return 0;
```

### 2. Recommended profile-9 admission shape
```c
/* Profile 9 admits SPTYPE 0/1 only; everything else in SPCTL must be zero.
 * Profiles 1-8 keep the exact existing expectation. */
const uint16_t spctl = vdp2_register_word(m, 0xe0);
const int spctl_ok = is_command_profile(m->profile_id)
    ? (spctl <= UINT16_C(0x0001))          /* 0x0000 type 0, 0x0001 type 1 */
    : (spctl == expected_spctl);
const int prisa_ok = is_command_profile(m->profile_id)
    ? 1
    : (vdp2_register_word(m, 0xf0) == 2);
if (tv != 0x8000 || !spctl_ok || !prisa_ok ||
    vdp2_register_word(m, 0xec) != 0) return 0;
/* profile-9 PRINA 0-7 check stays as the existing is_indexed_profile check */
```

### 3. Register write mask (to extend)
```c
/* src/core.c:1284-1321 — add before the is_graphics_profile block */
if (is_command_profile(m->profile_id) &&
    (offset == 0xf0U || offset == 0xf2U || offset == 0xf4U || offset == 0xf6U)) {
    *out_mask = UINT16_C(0x0707); /* two 3-bit fields: bits 2-0 and 10-8 */
    return 1;
}
```
`prepare_passive_guest_write` refuses any bit outside the mask
(`(word & (uint16_t)~mask) != 0U`, `src/core.c:2018-2021`), so reserved bits fault at
the store.

### 4. CMDCOLR admission (to widen for profile 9 only)
```c
/* src/core.c:1824-1830 — current profile-8 mask 0xF80F */
if (indexed) {
    const uint16_t cmdcolr_mask = is_command_profile(m->profile_id)
        ? UINT16_C(0x180F)   /* admit PR 15-13; refuse CC 12-11 and low 3-0 */
        : UINT16_C(0xF80F);  /* profile 8: PR 15-14, CC 13-11, low 3-0 zero */
    if ((c[2] & UINT16_C(0xFF7F)) != 0 ||
        (c[3] & cmdcolr_mask) != 0 ||
        (c[4] & 3U) != 0 || (c[5] & 0xC000U) != 0) goto command_fault;
}
```

### 5. Trigger latch (to add)
```c
/* src/core.c:1544-1548 — after the existing latches */
m->graphics_prina = vdp2_register_word(m, 0x0f8U) & UINT16_C(7);
if (is_command_profile(m->profile_id))
    m->graphics_sptype = vdp2_register_word(m, 0x0e0U) & UINT16_C(0x0f);
```
Add `uint32_t graphics_sptype;` beside `graphics_prina` (`src/core.c:46`) and zero it in
the reset block (`src/core.c:533-534`).

### 6. Compositor change (to add)
```c
/* src/core.c:1722 — replace the single line with a profile branch */
uint32_t sprite_priority;
if (is_command_profile(m->profile_id)) {
    /* PR2-PR0 from the raw surface word, per latched SPTYPE; type 0 has PR2=0. */
    const uint32_t pr = (m->graphics_sptype == 0U)
        ? (((uint32_t)sprite >> 14U) & UINT32_C(0x3))
        : (((uint32_t)sprite >> 13U) & UINT32_C(0x7));
    /* PR2-PR0 -> one of PRISA/PRISB/PRISC/PRISD, low or high field. */
    const size_t pr_offset = 0x0f0U + (size_t)(pr >> 1U) * 2U;
    const uint32_t pr_shift = (pr & 1U) ? 8U : 0U;
    sprite_priority = ((uint32_t)vdp2_register_word(m, pr_offset) >> pr_shift) & 7U;
} else {
    sprite_priority = vdp2_register_word(m, 0x0f0U) & 7U; /* profile 8, unchanged */
}
```
Everything after this line (opacity, NBG0 word, `vs_vdp2_priority_sprite_wins`, CRAM
decode, bit-15 mask) is unchanged.

### 7. Existing comparator (do not modify)
```c
/* src/vdp2.c:128-133 */
const int sprite_visible = sprite_opaque != 0 && sprite_field != 0U;
const int nbg0_visible = nbg0_opaque != 0 && nbg0_field != 0U;
if (!sprite_visible) return 0;
if (!nbg0_visible) return 1;
return sprite_field >= nbg0_field;
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Profile 8 fixed `PRISA` field 0 for every sprite | Profile 9 reads `PR2-PR0` from each surface word and selects one of eight fields | Phase 40 (this phase) | One frame can place one sprite above and another below NBG0. |
| `SPCTL` pinned to `0x0000` for indexed profiles | Profile 9 admits SPTYPE 0/1 | Phase 40 | Type 1 reaches priorities 0-7 and all eight fields; type 0 reaches 0-3 and four fields. |

**Deprecated/outdated:** none. No API is removed; the profile-9 query struct already
declares the fields.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The VDP1 16-color CMDCOLR color-bank field is bits 15-4, so VDP1 copies CMDCOLR's high bits into the framebuffer word that VDP2 reads as PR/CC/DC. | Summary, Pitfall 1 | If CMDCOLR high bits are not the surface word's PR bits, profile 9 needs a different PR source; the literal frames would all read PR=0. Evidence: VDP1 `p06_40` (16-color bank bits 15-4), VDP2 `p09_10` (PR/CC/DC split), `34-GATE.md` row 4 (which already names CMDCOLR bits 15-14 "PR bits" and 13-11 "CC bits"), and the model's existing `(CMDCOLR & 0xFFF0) \| code` construction. |
| A2 | The union CMDCOLR mask `0x180F` is acceptable: bit 13 is admitted because it is PR2 for type 1 even though it is CC2 for type 0, and a type-0 bit-13 value is ignored. | Code Example 4, Open Questions | If the owner wants type-0 CC2 refused, the draw-time mask must read SPCTL live, which can diverge from the trigger-latched SPTYPE. |
| A3 | `PRISA`-`PRISD` mask `0x0707` is preferred over `0x7777` so reserved bits fault at the store. | Standard Stack, Code Example 3 | If reserved bits should be admitted-and-ignored, use `0x7777`; no composition difference. |
| A4 | The literal-frame test should reuse the profile-8 tile tuple (marked tile opacity) rather than the bitmap tuple. | Validation Architecture | Both are viable; the bitmap tuple is simpler but raw-opaque. The assertion pattern is the same. |

## Open Questions (RESOLVED)

1. **Should profile 9 refuse a nonzero CC bit at CMDCOLR?**
   - What we know: CMDCOLR's high bits become the surface word; type-0 CC is bits 13-11
     and type-1 CC is bits 12-11. CC is out of scope.
   - What's unclear: whether a type-0 bit-13 (CC2) value should fault or be ignored.
   - Recommendation (resolved, adopted): use the union mask `0x180F` (admit 15-13, refuse 12-11), and ignore
     a type-0 bit-13 value. Record it as model policy; do not add a per-pixel fault.

2. **Should `SPTYPE` be latched at the draw trigger or the composition trigger?**
   - What we know: CMDCOLR admission happens during the draw (FETCH) phase; composition
     happens after ERASE at FBCR=3. The context says "latched at the trigger".
   - What's unclear: whether a draw-time SPTYPE read is needed for a type-specific
     CMDCOLR mask.
   - Recommendation (resolved, adopted): no draw-time read; use the type-agnostic union mask and latch
     SPTYPE at FBCR=3. This matches the context and keeps the surface word independent
     of mid-frame SPTYPE changes.

3. **Which NBG0 background should the literal frames use?**
   - What we know: the profile-8 priority test uses the tile tuple with a marked
     opacity; the bitmap tuple is raw-opaque.
   - What's unclear: no correctness difference; only test code size.
   - Recommendation (resolved, adopted): reuse the tile tuple (`write_indexed_tile_tuple` pattern) for
     consistency with `sprite_profile_contract.c`; it also exercises the tile path for
     profile 9.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| C compiler | Core build | ✓ | Apple clang 21.0.0 | — |
| CMake | Build/test registration | ✓ | 4.4.3 | — |
| CTest | Headless test runner | ✓ | 4.4.3 | — |
| Ninja | Build generator | ✓ | 1.13.2 | GNU Make 3.81 |
| Python 3 | Runner scripts (not this test) | ✓ | 3.15.2 | — |
| `build/headless` tree | Quick targeted test | ✓ | CTest test #54 | Reconfigure with CMake |

**Missing dependencies with no fallback:** none.
**Missing dependencies with fallback:** none.

## Validation Architecture

### Test Framework
| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 driving a C17 test binary (TAP-style internal cases) |
| Config file | `CMakeLists.txt:798-802` registers `command_profile_contract` |
| Quick run command | `ctest --test-dir build/headless -R command_profile_contract --output-on-failure` |
| Full suite command | `./scripts/check.sh --headless` |

### Phase Requirements → Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| PRS-01 | SPTYPE 0/1 admitted; 2-F fault at FBCR=3 | unit (literal fault + frame) | `ctest --test-dir build/headless -R command_profile_contract` | ✅ extend `tests/command_profile_contract.c` |
| PRS-02 | PRISA-PRISD two 3-bit fields admitted; PR read from surface word per SPTYPE | unit (register admission + literal pixel) | same | ✅ extend |
| PRS-03 | Per-pixel compare: larger wins, tie to sprite, 0 transparent | unit (literal above/below/tie/zero) | same | ✅ extend |
| PRS-04 | Above + below in one frame, tie, priority 0, SPTYPE 0 and 1 | unit (literal frames) | same | ✅ extend |
| Preservation | Profiles 1-8 keep `0x13d34bad` and profile-8 frames | unit (existing cases) | same | ✅ `check_preservation_digest`, `sprite_profile_contract` |

### Sampling Rate
- **Per task commit:** `ctest --test-dir build/headless -R command_profile_contract --output-on-failure`
- **Per wave merge:** `./scripts/check.sh --headless`
- **Phase gate:** full headless suite green before `/gsd-verify-work`; do not raise the 62-test count or the 300 s deadline.

### Wave 0 Gaps
- [ ] `tests/command_profile_contract.c` — add a profile-9 priority tuple helper (tile or
      bitmap), a `sprite9_priority` helper that writes CMDCOLR, source nibbles and CRAM,
      and a frame-read helper; add cases for above/below (SPTYPE 0 and 1), tie,
      priority-0, SPTYPE fault, and PRISA-PRISD admission.
- [ ] Update `check_identity`'s machine-string assertion from "per-sprite priority remains
      the Phase 40 target" to the Phase-40 implemented wording.
- [ ] No new test binary and no new CTest registration: the headless selection stays at
      62 tests.

## Security Domain

`security_enforcement` is `true` (ASVS level 1). This is a deterministic emulator core;
there is no authentication, session, or network surface.

### Applicable ASVS Categories
| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | No auth surface. |
| V3 Session Management | no | No sessions. |
| V4 Access Control | no | Single-process deterministic machine; no host authority. |
| V5 Input Validation | yes | Guest-controlled command records and register stores are validated by masks, `window_valid` span checks, and typed faults before any device work. |
| V6 Cryptography | no | No cryptography; CRAM decode is integer bit extraction. |

### Known Threat Patterns for this stack
| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Out-of-bounds surface read from guest-controlled coordinates | Tampering | `indexed_surface_index` clips to 0..511 x 0..255 (`src/core.c:1623-1630`). |
| Out-of-range command fetch from CMDLINK | Tampering | Decode-time and fetch-site target validation (alignment, `0x7FFE0`) before any read. |
| Reserved register bits silently accepted | Tampering | `prepare_passive_guest_write` refuses any bit outside the write mask (`src/core.c:2018-2021`). |
| Integer overflow in pixel/priority arithmetic | Tampering | All values are 16-bit words or 3-bit fields; shifts/masks are fixed-width; no allocation. |

## Sources

### Primary (HIGH confidence)
- `.planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-GATE.md`
  rows 1-5, 16, 17 — frozen PR bit positions, register mapping, comparison rule, CMDCOLR
  statement. Read verbatim this session.
- `src/core.c` — `is_command_profile` (149-152), `graphics_composition_admitted`
  (1446-1478), trigger latch (1536-1551), compositor (1708-1766), CMDCOLR admission
  (1824-1833), surface word (1870), register write mask (1284-1321).
- `src/vdp2.c` — `vs_vdp2_priority_sprite_wins` (119-134).
- `tests/command_profile_contract.c` — 17 cases, harness, `main` (566-598).
- `tests/sprite_profile_contract.c` — literal-frame harness (`run_indexed_tile_priority`
  1045-1072, `write_indexed_tile_tuple` 632-657, `frame_word` 85-89).

### Secondary (MEDIUM confidence)
- VDP2 `p09_10` (SPTYPE type 0/1 PR/CC/DC split; 16-bit vs 8-bit type range; missing-bit
  rule), `p09_21` (SPCTL layout: SPTYPE bits 3-0; PR2-PR0 register table), `p09_20`
  (priority register selection). Re-fetched 2026-12-10 from the infochunk archive.
- VDP1 `p06_40` (CMDCOLR: 16-color color bank bits 15-4; no PR/CC field).
- `docs/graphics-profile.md` (profile-8 surface word, per-pixel priority, profile-9
  integration table), `docs/api-contract.md` (profile-9 query row).

### Tertiary (LOW confidence)
- None. No claim in this research relies on WebSearch-only or training-only evidence.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — no new dependency; toolchain probed this session.
- Architecture: HIGH — all seams read in `src/core.c`/`src/vdp2.c` and frozen in
  `38-GATE.md`; the only design choice (union CMDCOLR mask) is labelled.
- Pitfalls: HIGH — each maps to a concrete line or admission check.
- PR provenance (CMDCOLR high bits) : MEDIUM — supported by VDP1 `p06_40` and the model's
  existing surface-word construction; the manual does not label those bits "PR".

**Research date:** 2026-12-10
**Valid until:** 2027-01-09 (30 days; the gate is frozen and the code seams are local).

## RESEARCH COMPLETE

Phase 40 research is complete. The planner can now create PLAN.md files. The change is
bounded to five profile-9-gated seams in `src/core.c`, one existing comparator, one test
file extension, and comment/docs truth-up. No new dependency, no new public struct, no
bound raise, and no native/AppKit work.
