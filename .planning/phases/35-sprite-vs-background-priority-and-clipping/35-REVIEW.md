---
phase: 35-sprite-vs-background-priority-and-clipping
reviewed: 2026-12-10T10:41:44Z
depth: standard
files_reviewed: 7
files_reviewed_list:
  - src/core.c
  - src/vdp2.c
  - src/vdp2.h
  - tests/sprite_profile_contract.c
  - docs/graphics-profile.md
  - docs/api-contract.md
  - docs/qualification.md
findings:
  critical: 0
  warning: 2
  info: 1
  total: 3
status: findings
---

# Phase 35: Code Review Report

**Reviewed:** 2026-12-10T10:41:44Z
**Depth:** standard
**Files Reviewed:** 7
**Status:** findings

## Summary

The Phase 35 delta implements the per-pixel sprite-vs-NBG0 comparator, the
profile-8 PRINA 0-7 admission, the effective-opacity rule, and signed
profile-8 clipping. The core rules check out: the comparator applies the
larger-wins / sprite-tie / zero-priority-transparent truth table
(`src/vdp2.c:119-135`); the compositor passes raw opacity flags and uses the
effective `raw && PRINA != 0` opacity for the NBG0 fallback
(`src/core.c:1600-1633`); clipping maps signed `CMDXA`/`CMDYA` to
`0..511 x 0..255` before any store (`src/core.c:1536-1543`, `:1567-1573`); the
profiles 1-7 rectangle fault is preserved by the `!indexed` guard
(`src/core.c:1684-1688`); and the public mask drops both the priority-comparator
and clipping bits (`src/core.c:1008-1012`, `tests/sprite_profile_contract.c:1519-1524`).

I independently re-ran `./scripts/check.sh --headless`: it passes the 58-test
selection, and `sprite_profile_contract` (29 cases), `tile_plane_contract` and
`graphics_profile_contract` pass. The preservation digest is still
`0x13d34bad`. No product bound, dependency, native/AppKit path or protected
asset was touched.

Two real gaps remain. First, the reserved-PRINA refusal documented as
unconditional is only enforced at the FBCR=3 trigger and only when NBG0 is on;
with `BGON=0` (sprites-only) or a mid-composition PRINA write, a reserved nibble
such as `0x0010` is silently accepted. Second, the profile-8 WRITE store
discards the bounds-check result and relies on a distant top-of-step invariant;
the current code is safe, but the invariant is fragile. One documentation
precision issue is also recorded.

## Narrative Findings (AI reviewer)

### Warnings

#### WR-01: Reserved PRINA refusal is bypassed when NBG0 is off or when PRINA is written mid-composition

**File:** `src/core.c:1384` (early return), `src/core.c:403-405`,
`src/core.c:454-456` (trigger checks), `src/core.c:1609` (live masked read);
contract at `docs/graphics-profile.md:337-341`

**Issue:** The documented contract is unconditional: "a reserved higher nibble
such as `0x0010` passes the register write mask but is refused with
`GRAPHICS_CONFIGURATION` and publishes no frame." In the code the whole-word
`> 7` refusal lives only inside `vdp2_configuration_admitted` /
`vdp2_tile_configuration_admitted`, which `graphics_composition_admitted` calls
only after `if (bg == 0U) return 1;` (`src/core.c:1384`). A sprites-only
composition (`BGON=0`) therefore never validates PRINA. Separately, the
compositor reads PRINA live per composition unit and masks it with `& 7U`
(`src/core.c:1609`), so a PRINA write after the trigger is not re-validated and
a reserved nibble is silently reduced to priority 0 for the remaining pixels.
The `indexed_priority_reserved_prina_fault` case only covers `BGON=1` before the
trigger, so it does not catch either path. This leaves the T-35-04 mitigation
("reserved higher nibbles are refused at the trigger") incomplete.

**Failure scenario:** A guest sets `BGON=0` (the standard sprites-only tuple)
and stores `PRINA=0x0010` at `0x05f800f8`. The store passes the `0x7777` write
mask, the FBCR=3 trigger returns admitted at `src/core.c:1384`, and the frame
publishes with NBG0 effectively absent instead of raising
`VS_GUEST_FAULT_GRAPHICS_CONFIGURATION`. Likewise, a `PRINA=0x0010` store issued
after the trigger changes the priority of later pixels to 0 without a fault.

**Fix:** Validate the reserved bits independently of the NBG0 tuple, for
example in `graphics_composition_admitted` before the `bg == 0` early return
(for profile 8), and latch PRINA at the trigger (or re-validate it before each
composition unit if live sampling is intended). Add a sprites-only
reserved-PRINA fault case and a mid-composition PRINA case. If live sampling is
the intended model, scope the doc claim to "when NBG0 is enabled at the
trigger".

#### WR-02: Profile-8 WRITE store ignores the bounds-check result and relies on a distant guard

**File:** `src/core.c:1725-1732` (store path), invariant established at
`src/core.c:1567-1573` (top-of-step guard)

**Issue:** The profile-8 store path calls
`(void)indexed_surface_index(m, m->vdp1_pixel, &index);` and then uses `index`
unconditionally. Safety currently depends on the top-of-step guard having run
for the same `w->job == VS_GRAPHICS_JOB_WRITE` and `m->vdp1_pixel`; because the
two calls are identical and nothing mutates the cursor between them, the helper
cannot return 0 today. But the return value is discarded and the invariant is
non-local and undocumented at the store site beyond a comment. Any future
change that reaches the WRITE branch without the guard (a new job transition, a
reordered guard, a moved charge) turns `index` into an uninitialized value used
as a write offset.

**Failure scenario:** If a later refactor adds a WRITE transition that skips
the top guard, `write_u16_be(m->vdp1_surfaces[w->drawing_surface] + index*2, ...)`
uses an indeterminate `index` and writes outside the drawing surface — the
exact out-of-bounds write PRI-04 is meant to prevent.

**Fix:** Consume the return value at the store site:
```c
if (is_indexed_profile(m->profile_id)) {
    if (!indexed_surface_index(m, m->vdp1_pixel, &index)) {
        finish_sprite_pixel(m, w);
        return;
    }
} else {
    index = (m->vdp1_y + m->vdp1_pixel / m->vdp1_width) * 512U +
            m->vdp1_x + m->vdp1_pixel % m->vdp1_width;
}
```
This makes the write safe independently of the guard and self-documents the
bounds check.

### Info

#### IN-01: "Any other PRISA value faults the same way" overstates the fault path

**File:** `docs/graphics-profile.md:340`

**Issue:** The text says "`PRISA` stays fixed at 2; any other value faults the
same way", i.e. with `GRAPHICS_CONFIGURATION` at the composition trigger. Only
values that pass the register write mask (such as `3`) do that. A value with a
reserved mask bit (for example `0x000A`, bit 3) is refused at the register store
by `prepare_passive_guest_write`'s `word & ~mask` check, so it faults as a data
range fault at the store address, not at `0x05d00002` with
`GRAPHICS_CONFIGURATION`. The behavior is acceptable; the doc wording is
imprecise.

**Fix:** Scope the claim to values admitted by the write mask, or state that
writes with reserved bits fault at the store while admitted non-2 values fault
at the trigger.

---

_Reviewed: 2026-12-10T10:41:44Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: standard_

---

## Re-review (iteration 2)

**Scope:** fix commits `d6cfc59` (WR-01), `0194bfa` (WR-02), `bb07879` (IN-01),
base `650fb6a`. Depth: quick, focused on the fix delta.
**Delta:** `src/core.c`, `tests/sprite_profile_contract.c`,
`docs/graphics-profile.md` only.

### Verdict: all three iteration-1 findings are genuinely closed; no new
Critical or Warning introduced.

#### WR-01 (reserved PRINA) — CLOSED

- The reserved-word refusal now runs in `graphics_composition_admitted`
  **before** the `bg == 0U` early return, gated on `is_indexed_profile`
  (`src/core.c:1384-1388`). A sprites-only tuple (`BGON=0`) therefore still
  reaches the whole-word `> 7` comparison.
- `PRINA` is latched into `graphics_prina` at the FBCR=3 trigger
  (`src/core.c:1469-1472`), after the admission check, and the compositor reads
  the latched field (`src/core.c:1620`) instead of the live register. A
  post-trigger write cannot change the remaining pixels. The latch is reset in
  `clear_execution_state` (`src/core.c:522`) and re-latched on every trigger, so
  no stale carry-over between frames.
- New cases `indexed_sprites_only_reserved_prina_fault`
  (`tests/sprite_profile_contract.c:1182`) and
  `indexed_priority_midcomposition_prina`
  (`tests/sprite_profile_contract.c:1311`) were compiled against the pre-fix
  `650fb6a:src/core.c` and both fail (`not ok 25`, `not ok 27`); against the
  current source both pass. The pre-fix failure is direct evidence the tests
  exercise the fixed paths, not just the happy path.
- The only remaining `PRINA` bypass is `TVMD=0000`, where
  `graphics_composition_admitted` returns admitted at `src/core.c:1380`. That is
  consistent with the separately documented rule that `TVMD=0000` "ignores
  inactive controls and composes complete black" (`docs/graphics-profile.md:443`),
  so it is intentional, not a hole in this fix.

#### WR-02 (profile-8 store bounds) — CLOSED

- The WRITE store now consumes the `indexed_surface_index` result and routes an
  out-of-surface pixel through the shared `finish_sprite_pixel` tail instead of
  using an unchecked `index` (`src/core.c:1735-1745`). The store no longer
  depends on the distant top-of-step guard at `src/core.c:1578-1584`.
- The branch is unreachable today (the top guard uses identical inputs and
  nothing mutates `vdp1_pixel` between the two calls), so there is no
  double-advance and no charge-accounting skew on the live path; the new
  `finish_sprite_pixel` call only fires on the hypothetical future path the
  finding described. Behavior on the reachable path is unchanged.
- `build/headless-sanitize/sprite_profile_contract` passes all 31 cases, so the
  new branch is memory-safe under ASan/UBSan.

#### IN-01 (PRISA/PRINA wording) — CLOSED

- The rewritten paragraph (`docs/graphics-profile.md:337-348`) now separates the
  two fault paths correctly: an admitted non-2 `PRISA` (e.g. `3`) passes the
  `0x7777` write mask and faults `GRAPHICS_CONFIGURATION` at the trigger, while
  a value with a reserved mask bit (e.g. `0x000A`, bit 3) is refused at the
  register store. Verified against `vdp2_register_write_mask`
  (`src/core.c:1214`) and `prepare_passive_guest_write`'s
  `word & ~mask` check (`src/core.c:1873-1875`); the store refusal surfaces as
  `VS_GUEST_FAULT_DATA_RANGE` via `sh2.c:1312-1316`, so "data fault" is
  accurate. The PRINA claim now correctly says "regardless of whether NBG0 is
  enabled" and describes the latch.

#### Regression checks

- `./scripts/check.sh --headless`: pass, all 58 selected tests
  (`build/headless/headless-evidence.json`, `tests` length 58).
- `sprite_profile_contract`: 31/31 (was 29; two added), including
  `preservation_digest` (profiles 1-7 unchanged).
- `build/headless-sanitize/sprite_profile_contract`: 31/31 pass.
- The delta touches no dependency manifest, product bound, native host, AppKit
  source, or public header (`struct vs_instance` stays opaque, so the new
  `graphics_prina` field is not an ABI change).

### New findings

#### IN-02: PRINA "publishes no frame" is not literally true under `TVMD=0000`

**File:** `docs/graphics-profile.md:337-340`
**Issue:** The sentence says a reserved PRINA "is refused with
`GRAPHICS_CONFIGURATION` and publishes no frame" without the `TVMD=0000`
qualifier. With `TVMD=0000`, `graphics_composition_admitted` returns admitted at
`src/core.c:1380` before the new check, and the compositor still publishes a
black frame. This is the documented `TVMD=0000` behavior
(`docs/graphics-profile.md:443`), so it is not a code bug and not a regression
from this fix — only a wording refinement so the two paragraphs read
consistently.
**Fix:** Scope the PRINA sentence to the display-on case, e.g. "with `TVMD`
enabled, the whole word is compared ...", or add a parenthetical pointing to the
`TVMD=0000` rule.

---

_Re-reviewed: 2026-12-10T11:05:00Z_
_Reviewer: Claude (gsd-code-reviewer)_
_Depth: quick (focused fix re-review)_
