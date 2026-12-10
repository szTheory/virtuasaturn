# Phase 39: Command-list control - Pattern Map

**Mapped:** 2026-12-10
**Files analyzed:** 10 (5 core code/docs files certain, 4 conditional on the new-test choice, 1 test file certain)
**Analogs found:** 10 / 10 (every file has a same-file region or a sibling in-repo analog)

All analog paths below are git-tracked source (verified with `git ls-files --`). None is a
generated or capability-synced mirror.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `src/core.c` (modify) | service (core device state machine) | event-driven / stepped state machine | same file: `graphics_step` fetch/admit block `:1728-1768`, `finish_sprite_pixel` `:1623-1632`, `graphics_fault` `:1588-1594` | exact (same file, adjacent regions) |
| `include/virtuasaturn/core.h` (modify) | model (public API contract) | transform (enum/struct definition) | same file: `vs_guest_fault_kind` `:139-166`; append precedent `:153-165` | exact |
| `src/headless.c` (modify) | utility (diagnostic name formatter) | transform | same file: `fault_kind_name` `:372-423` | exact |
| `tests/command_profile_contract.c` (modify, recommended) | test (public-API contract) | request-response (guest-driven integration) | same file + `tests/graphics_profile_contract.c:202-237, 739-776` | exact |
| `tests/command_list_contract.c` (new, alternative) | test (public-API contract) | request-response | `tests/command_profile_contract.c` skeleton + `graphics_profile_contract.c` guest harness | role-match |
| `CMakeLists.txt` (modify, only if new test) | config (build registration) | batch | existing block `:795-802` | exact |
| `scripts/check.py` (modify, only if new test) | config (test selection) | batch | `REQUIRED`/`HEADLESS` sets `:21-76` | exact |
| `tests/qualification_evidence_contract.py` (modify, only if new test) | test (meta-contract) | batch | count assertions `:873`, `:1819` | exact |
| `README.md` (modify, only if new test) | docs | transform | headless count `:23` | exact |
| `docs/graphics-profile.md`, `docs/api-contract.md` (modify) | docs | transform | existing profile-9 sections `graphics-profile.md:399-418`, `api-contract.md:33, 755-765` | exact |

**Recommendation from RESEARCH:** extend `tests/command_profile_contract.c` rather than
register a new test. That keeps the 62-test headless count and avoids touching
`CMakeLists.txt`, `scripts/check.py`, `tests/qualification_evidence_contract.py` and
`README.md`. The conditional rows are included only so the planner can execute the cascade
if it chooses a dedicated owner.

## Pattern Assignments

### `src/core.c` (service, state machine)

**Analog:** same file — the existing profile-gated graphics state machine. Phase 39 is an
extension of these regions, not a new module.

#### 1. Profile predicate (copy the shape, add profile 9 only)

`src/core.c:140-144`:
```c
/* Profiles 8 and 9 are the indexed-sprite profiles. The command admission, 4bpp
 * source decode, raw-word surface and live-CRAM composition branches are gated
 * on this predicate so profiles 1-7 keep their RGB555 draw behavior. */
static int is_indexed_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY;
}
```
Add `is_command_profile` beside it (the research's proposed body):
```c
static int is_command_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY;
}
```
Note: `is_indexed_profile` already includes profile 9, so the new predicate must be
*additional* and narrower — do not edit `is_indexed_profile`.

#### 2. Private instance field + reset initialization

Struct fields at `src/core.c:59-60`:
```c
    uint16_t vdp1_command[16], vdp1_pending;
    uint32_t vdp1_word, vdp1_source, vdp1_width, vdp1_height;
```
Add `uint32_t vdp1_next_command_address;` to this group (internal only; NOT in the public
`vs_graphics_work_info`). Initialize it in `clear_execution_state` beside the existing
word/source reset at `src/core.c:543`:
```c
    instance->vdp1_word = instance->vdp1_source = instance->vdp1_width = instance->vdp1_height = 0;
```
and at the FBCR trigger reset (`src/core.c:1501-1507`), which sets `command_address` to
`0x05c00000` and `vdp1_word = 0`. Pitfall 8 in RESEARCH: missing either init makes the
first advance non-deterministic after reset/load.

#### 3. Decode-time JP branch (replace/extend `src/core.c:1728-1768`)

Existing fetch/admission block, `src/core.c:1728-1738`:
```c
    if (w->job == VS_GRAPHICS_JOB_FETCH) {
        m->vdp1_command[m->vdp1_word++]=read_u16_be(m->vdp1_vram+(address-0x05c00000U));
        if (m->vdp1_word != 16) return;
        ++w->command_records;
        const uint16_t *c=m->vdp1_command;
        const int indexed = is_indexed_profile(m->profile_id);
        if (c[0] != 0 && c[0] != 0x8000) goto command_fault;
        for (unsigned i=1;i<16;++i) {
            const int used = (i==2 || i==4 || i==5 || i==6 || i==7) || (i==3 && indexed);
            if ((c[0] == 0x8000 || !used) && c[i]) goto command_fault;
        }
        if (c[0] == 0x8000) {
            w->edsr |= 2; write_u16_be(m->vdp1_registers+0x10,(uint16_t)w->edsr);
            w->job=VS_GRAPHICS_JOB_DRAWN; return;
        }
```
The new work is gated on `is_command_profile` and must preserve the END check first
(RESEARCH Pitfall 6). The planner should follow the proposed shape in
`39-RESEARCH.md` "Decode-time JP branch" (`:319-368`), with these hard constraints:

- Keep the END test (`c[0] & 0x8000`) before JP decode.
- JP = `(c[0] >> 12) & 7`; admit only `0` (next), `1` (assign), `4` (skip-next), `5` (skip-assign); `2/3/6/7` stay `GRAPHICS_COMMAND`.
- `next = w->command_address + 32` for next/skip-next, `next = 0x05C00000 + (uint32_t)c[1] * 8` for assign/skip-assign.
- Validate `(target & 0x1F) == 0` and `target <= 0x7FFE0` **before** any fetch; on failure `graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LINK_TARGET, address, 1); return;`.
- Store `m->vdp1_next_command_address = next` at decode.
- Skip modes set `w->command_address = next; m->vdp1_word = 0; w->job = VS_GRAPHICS_JOB_FETCH; return;` and must not fall through to sprite admission (Pitfall 5).
- Extend the "used field" loop: `(i == 1 && command)` admits `CMDLINK` for profile 9 only (Pitfall: never admit it for profiles 1-8).

Existing sprite admission tail to leave unchanged for profiles 1-8, `src/core.c:1743-1767`
(profile-9 records reach it only for JP 0/1):
```c
        if (indexed) {
            if ((c[2] & UINT16_C(0xFF7F)) != 0 ||
                (c[3] & UINT16_C(0xF80F)) != 0 ||
                (c[4] & 3U) != 0 || (c[5] & 0xC000U) != 0) goto command_fault;
        } else if (c[2] != 0x0028 || (c[5]&0xc000U)) {
            goto command_fault;
        }
        ...
        w->job=VS_GRAPHICS_JOB_READ; return;
```
`command_fault:` label is at `src/core.c:1817-1818`:
```c
command_fault:
    graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_COMMAND, w->command_address, 1);
```

#### 4. Fetch-site bounds guard (new, before `src/core.c:1729`)

The read at `:1729` has no bounds check (RESEARCH Pitfall 1). Add a profile-9 guard before
`++*category` and before `read_u16_be` — proposed shape in RESEARCH `:399-407`:
```c
if (w->job == VS_GRAPHICS_JOB_FETCH && is_command_profile(m->profile_id)) {
    const uint32_t offset = w->command_address - UINT32_C(0x05C00000);
    if ((offset & UINT32_C(0x1F)) != 0U || offset > UINT32_C(0x7FFE0)) {
        graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LINK_TARGET, w->command_address, 1);
        return;
    }
}
```
It must run after the cap check and before the actual `read_u16_be`.

#### 5. Cap fault split (edit `src/core.c:1662-1664`)

Existing:
```c
    if (*category >= cap || w->transaction_units >= VS_GRAPHICS_UNITS_PER_TRANSACTION) {
        graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LIMIT, address, address != 0); return;
    }
```
Split so the fetched-word cap on a profile-9 FETCH raises `LIST_EXHAUSTED`; everything else
keeps `GRAPHICS_LIMIT` (proposed shape in RESEARCH `:382-395`). Do **not** add a
`command_records >= VS_GRAPHICS_COMMAND_RECORDS_PER_LIST` check (Pitfall 4).

#### 6. `finish_sprite_pixel` advance (edit `src/core.c:1627-1628`)

Existing:
```c
    if (m->vdp1_pixel == m->vdp1_width * m->vdp1_height) {
        w->command_address += 32; m->vdp1_word = 0; w->job = VS_GRAPHICS_JOB_FETCH;
    } else {
```
Change the first statement to a profile-gated assignment (RESEARCH `:370-380`):
```c
        if (is_command_profile(m->profile_id))
            w->command_address = m->vdp1_next_command_address;
        else
            w->command_address += 32;
```

#### 7. Fault-stage map (edit `src/core.c:593-598`)

Existing graphics group:
```c
    case VS_GUEST_FAULT_GRAPHICS_COMMAND:
    case VS_GUEST_FAULT_GRAPHICS_CONFIGURATION:
    case VS_GUEST_FAULT_GRAPHICS_RANGE:
    case VS_GUEST_FAULT_GRAPHICS_TRANSITION:
    case VS_GUEST_FAULT_GRAPHICS_LIMIT:
        return VS_FAULT_STAGE_GRAPHICS;
```
Add `VS_GUEST_FAULT_GRAPHICS_LINK_TARGET` and `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED` to
this group. This switch has no `default:` and is compiled with `-Wswitch -Werror`; omitting
either new case fails the build (RESEARCH Pitfall 3).

---

### `include/virtuasaturn/core.h` (model, public contract)

**Analog:** same file, `vs_guest_fault_kind` at `:139-166`. The append precedent is the
audio (13-16), SCU (17-20) and CRAM (21-22) groups, each appended after the previous last
value with a comment.

Existing tail (`:158-166`):
```c
    /* Profile-6 SCU register-window faults, values 17-20. */
    VS_GUEST_FAULT_SCU_ACCESS_WIDTH,
    VS_GUEST_FAULT_SCU_UNADMITTED,
    VS_GUEST_FAULT_SCU_WRITE_PROTECTED,
    VS_GUEST_FAULT_SCU_UNIMPLEMENTED,
    /* Profile-7 colour-RAM window faults, values 21-22. */
    VS_GUEST_FAULT_CRAM_ACCESS_WIDTH,
    VS_GUEST_FAULT_CRAM_UNSUPPORTED
} vs_guest_fault_kind;
```
Append after `VS_GUEST_FAULT_CRAM_UNSUPPORTED` (values 23-24), matching the comment style:
```c
    /* Profile-9 command-list faults, values 23-24. */
    VS_GUEST_FAULT_GRAPHICS_LINK_TARGET,
    VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED
```
This is the one one-way decision in the phase: never renumber existing values. Existing
tests pin 0-22 (`tests/tile_profile_cram_contract.c:133-140` pins 20/21/22); the new test
pins 23/24.

Optional truth-up: the profile-9 query struct comments at `:502-554` and the work-info
struct at `:281-289` describe the Phase 39-40 target contract. If the planner changes the
profile-9 machine string wording, the identity assertion at
`tests/command_profile_contract.c:111` must change in lockstep (RESEARCH A9). The work-info
struct itself does **not** change — `next_command_address` is private.

---

### `src/headless.c` (utility, name formatter)

**Analog:** same file, `fault_kind_name` at `:372-423`. Exhaustive switch over
`vs_guest_fault_kind`, no `default:`, `-Wswitch -Werror`. Existing tail (`:417-423`):
```c
    case VS_GUEST_FAULT_CRAM_ACCESS_WIDTH:
        return "cram_access_width";
    case VS_GUEST_FAULT_CRAM_UNSUPPORTED:
        return "cram_unsupported";
    }
    return "unknown";
```
Add, before the closing brace:
```c
    case VS_GUEST_FAULT_GRAPHICS_LINK_TARGET:
        return "graphics_link_target";
    case VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED:
        return "graphics_list_exhausted";
```
The string names are asserted by the docs table; keep them stable.

---

### `tests/command_profile_contract.c` (test, guest-driven contract) — recommended path

**Analog:** same file for the skeleton; `tests/graphics_profile_contract.c:202-237, 739-776`
for the guest harness and cap case.

#### Harness (copy verbatim from `tests/graphics_profile_contract.c:202-237`)

```c
static uint8_t guest[65536];
static size_t gp;
static void op(uint16_t value) { guest[gp++]=(uint8_t)(value>>8);guest[gp++]=(uint8_t)value; }
static void imm(unsigned reg,uint32_t value)
{
    if(gp&3U) op(9);
    op((uint16_t)(0xd000U|(reg<<8)|1));op(0xa003);op(9);op(9);
    op((uint16_t)(value>>16));op((uint16_t)value);
}
static void put(uint32_t address,uint32_t value,unsigned width)
{imm(1,address);imm(0,value);op((uint16_t)(0x2100U|width));}
...
static int launch(vs_instance **m)
{
    CHECK(gp<=sizeof guest);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_GRAPHICS,m)==VS_OK);
    CHECK(vs_instance_load_direct(*m,guest,gp,BASE,BASE)==VS_OK);return 1;
}
static int drain(vs_instance *m,unsigned chunk,vs_advance_result *r)
{
    for(unsigned calls=0;calls<1000000;++calls) {
        CHECK(vs_instance_advance(m,chunk,r)==VS_OK);
        CHECK(r->total_ticks<=1000000);
        if(r->stop_reason!=VS_ADVANCE_STOP_BUDGET_EXHAUSTED) return 1;
    }
    CHECK(0);return 0;
}
```
`launch` must create `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY` (not
`VS_PROFILE_DIRECT_LOAD_GRAPHICS`) for the profile-9 cases. `BASE`/`DEST` are defined in
the analog header region of `graphics_profile_contract.c`; reuse them.

#### Sprite record writer — profile-9 variant

`graphics_profile_contract.c:216-220` writes the profile-4 `CMDPMOD=0x0028`:
```c
static void sprite(unsigned record,uint16_t source,uint16_t size,uint16_t x,uint16_t y)
{
    const uint32_t a=0x05c00000U+record*32;
    put(a+4,0x0028,1);put(a+8,source,1);put(a+10,size,1);put(a+12,x,1);put(a+14,y,1);
}
```
For profile 9, write `CMDPMOD = 0x0000` (or `0x0080` with ECD=1) and 4bpp source data
(RESEARCH Pitfall 7). Add a `cmdlink`/`jp` helper that writes `CMDCTRL` at `a+0` and
`CMDLINK` at `a+2`.

#### Case skeleton (same file, `tests/command_profile_contract.c`)

`check_case` table and TAP loop at `:252-272`:
```c
typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"query_contract", check_query_contract},
        {"identity", check_identity},
        {"preservation_digest", check_preservation_digest},
    };
    ...
}
```
Add new `check_*` functions and append them to this table. Every case returns `1` on
success and uses the `CHECK` macro (`:15`), which returns `0` and prints the line number.

#### Cases to add (from RESEARCH "Wave 0 Gaps" `:537`)

- jump next: record draws, advances `+0x20`, `CMDLINK` ignored.
- jump assign: record draws, next fetch is the `CMDLINK` target; place a trap record at the
  sequential address and assert it is not fetched/drawn.
- skip-next: no draw, advances `+0x20`.
- skip-assign: no draw, jumps to `CMDLINK`.
- invalid link target: misaligned and out-of-range `CMDLINK` → `VS_GUEST_FAULT_GRAPHICS_LINK_TARGET`, `fault_address_valid == 1`, `fault_pc_valid == 0`, no VRAM read.
- max valid target `0x7FFE0` admitted.
- sequential overflow (`0x7FFE0 + 0x20`) → `LINK_TARGET`.
- self-loop list exhaustion → `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED`, `command_records == 256`, `command_words == 4096`.
- profile-8 preservation: JP bit and nonzero `CMDLINK` both fault `GRAPHICS_COMMAND`.
- enum ordinals 23/24 pinned (mirror `tests/tile_profile_cram_contract.c:133-140`):
```c
    CHECK(VS_GUEST_FAULT_CRAM_UNSUPPORTED == 22);
    CHECK(VS_GUEST_FAULT_GRAPHICS_LINK_TARGET == 23);
    CHECK(VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED == 24);
```

#### Observation pattern for the fault

Copy `tests/fault_history_contract.c:123-141`: assert `result.stop_reason == VS_ADVANCE_STOP_GUEST_FAULT`, the `fault_kind`, `fault_pc_valid == 0`, and (via `vs_instance_fault_history_get`) `stage == VS_FAULT_STAGE_GRAPHICS`.

#### Cap-count assertion pattern

`graphics_profile_contract.c:747-749`:
```c
        CHECK(vs_instance_graphics_work_get(m,&w)==VS_OK && w.command_records==256 && w.command_words==4096 &&
            ...);
        if(!end) CHECK(r.fault_kind==VS_GUEST_FAULT_GRAPHICS_LIMIT && r.fault_address==0x05c02000 && !r.fault_pc_valid);
```
Use the same shape but expect `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED` for profile 9.

---

### `tests/command_list_contract.c` (new test) — alternative only

If a dedicated owner is chosen: copy the whole skeleton of `tests/command_profile_contract.c`
(header comment, `CHECK`, `check_case` table, TAP `main`), plus the guest harness above.
Then execute the cascade:

- `CMakeLists.txt:795-802` (existing block, copy verbatim):
```cmake
    add_executable(command_profile_contract tests/command_profile_contract.c)
    target_link_libraries(command_profile_contract PRIVATE virtuasaturn)
    add_test(NAME command_profile_contract COMMAND command_profile_contract)
    set_tests_properties(command_profile_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "command_profile_contract: PASS")
```
- `scripts/check.py:22-76`: add the name to both `REQUIRED` and `HEADLESS` (the sets must
  stay disjoint-from-`NATIVE` and union-equal to `REQUIRED`).
- `tests/qualification_evidence_contract.py:873` (`self.assertEqual(len(HEADLESS),62)` →
  `63`) and `:1819` (`"62 tests"` → `"63 tests"`).
- `README.md:23` ("the 62 tests" → "the 63 tests").

---

## Shared Patterns

### Typed device fault before side effects
**Source:** `src/core.c:1588-1594`
**Apply to:** every new fault raise in `src/core.c`
```c
static void graphics_fault(vs_instance *m, vs_guest_fault_kind kind, uint32_t address, uint32_t valid)
{
    /* Device faults have no CPU program counter; the ring must agree with the
     * advance result, which clears fault_pc_valid for the same faults. */
    record_fault(m, kind, 0, 0, 0, address, valid, 0);
    m->fault_device=1;
}
```
All Phase 39 faults pass `valid = 1` for the attempted/refused VRAM address and
`pc_valid = 0`.

### Append-only public enum
**Source:** `include/virtuasaturn/core.h:139-166` (audio 13-16, SCU 17-20, CRAM 21-22 precedents)
**Apply to:** the two new `vs_guest_fault_kind` values
Existing numeric values are frozen; append at the end. Two consumers must be updated
atomically: `fault_stage_for_kind` (`src/core.c:579-614`) and `fault_kind_name`
(`src/headless.c:372-423`), both `-Wswitch -Werror`.

### Profile gate (additive, earlier profiles byte-identical)
**Source:** `src/core.c:140-144` (`is_indexed_profile`), `:111-156` (predicate family)
**Apply to:** every new decode/validation/advance/fault-split branch
Every Phase 39 behavior change sits behind `is_command_profile`. Profiles 1-8 keep the flat
`command_address += 32`, `GRAPHICS_LIMIT` on the cap, and the existing END admission.

### Guest-driven public-API test (no host write path into device state)
**Source:** `tests/graphics_profile_contract.c:202-237`
**Apply to:** all new test cases
The guest assembles an SH-2 program that stores VDP1 VRAM/registers, writes FBCR (`0x05d00004 = 1`), delays, and sleeps (`op(0x001b)`); the test then observes `vs_graphics_work_info`, surface bytes via `vs_instance_read_memory`, and the fault ring. Never add a host-side device injection.

### Preservation digest
**Source:** `tests/command_profile_contract.c:165-250`
**Apply to:** the existing `preservation_digest` case
Profiles 1-7 must keep `0x13d34bad`. Phase 39 must not add profile-9 fields into that
digest stream; the new behavior is covered by new cases, not by editing the digest.

### Contract documentation truth-up
**Source:** `docs/graphics-profile.md:399-418` (profile-9 section) and `docs/api-contract.md:33, 755-765` (query row, appended-fault table)
**Apply to:** `docs/graphics-profile.md` and `docs/api-contract.md`
Add a Phase 39 subsection stating the command-list control is now implemented (JP
next/assign/skip-next/skip-assign, decode-time next address, validated `CMDLINK`), that
per-sprite priority remains the Phase 40 target, and that the 4,096-word cap is the sole
enforced list bound while `command_records` is reported work info. Update the appended-fault
table with values 23/24 and the stage (`GRAPHICS`).

## No Analog Found

None. Every file has a same-file region or a sibling analog in the tracked tree.

## Metadata

**Analog search scope:** `src/`, `include/virtuasaturn/`, `tests/`, `docs/`, repository root
(`CMakeLists.txt`, `README.md`, `scripts/check.py`)
**Files scanned:** 12 source/test/doc files plus targeted greps for the new predicate,
private field, and count anchors (none pre-exist)
**Tracked-source gate:** all named analog paths confirmed by `git ls-files --`
**Pattern extraction date:** 2026-12-10
