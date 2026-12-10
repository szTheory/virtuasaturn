# Phase 39: Command-list control - Research

**Researched:** 2026-12-10
**Domain:** C17 deterministic emulator core; VDP1 command-record control flow (profile 9)
**Confidence:** HIGH for in-repo seams and frozen gate facts; MEDIUM for the proposed state-machine edge-case policy

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Command-record semantics (from 38-GATE.md rows 6-13; do not re-open)
- Jump next (000): process the current record, then advance to current + 0x20; `CMDLINK` ignored.
- Jump assign (001): process the current record, then jump to `CMDLINK`; `CMDLINK` supplies the next record address.
- Skip-next (100): do not process the current record; end this table read and advance to current + 0x20; `CMDLINK` ignored.
- Skip-assign (101): do not process the current record; jump to `CMDLINK`.
- `CMDLINK` is the 16-bit field at record + 0x02; its value is a VRAM address / 8; the target is 0x20-aligned (low 2 bits zero) and at most `0x7FFE0`.
- The record is 32 bytes; `CMDCTRL` is +0x00, `CMDLINK` +0x02, `CMDCOLR` +0x06.

#### Advance and validation
- The next command address is computed at record decode into a `next_command_address` field; `finish_sprite_pixel` uses it for profile 9. Profiles 1-8 keep the unconditional `command_address += 32` flat advance. — **Reversibility:** reversible — internal field, profile-gated.
- Before any fetch, a profile-9 jump target is validated: `CMDLINK * 8` is 32-byte aligned and at most `0x7FFE0`, and the 16-word record fetch fits inside the `vdp1_vram` array. A failure raises the link-target fault without reading VRAM. — **Reversibility:** reversible — local check, profile-gated.
- The 4,096-fetched-word cap remains the sole enforced list bound and is documented as model policy; `command_records` stays reported work info, never an independent bound. — **Reversibility:** reversible — reporting only.

#### Fault taxonomy
- Append two public `vs_guest_fault_kind` values, `VS_GUEST_FAULT_GRAPHICS_LINK_TARGET` (bad or out-of-range jump target) and `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED` (4,096-word cap reached), at the **end** of the enum after `VS_GUEST_FAULT_CRAM_UNSUPPORTED`, so every existing numeric value stays unchanged; the two are named in the graphics family. — **Reversibility:** one-way — the public fault enum is a published contract; appending at the end preserves existing values and is the owner-approved route.

#### Gating and tests
- A new internal `is_command_profile` predicate (profile 9 only) gates the JP decode, target validation and decode-time advance; profiles 1-8 keep their exact behavior. — **Reversibility:** reversible — internal predicate.
- The new cases live in `tests/command_profile_contract.c` or a new `command_list_contract` test, registered and counted; the planner chooses the layout. Profiles 1-7 keep `0x13d34bad`; the profile-6 unknown-id literal and the headless count cascade are updated only if a new test registers. — **Reversibility:** reversible — test layout.

#### Decided autonomously
- [JP semantics] Q: "Re-open the gate?" → Selected: "No — use 38-GATE.md rows 6-13 verbatim" — frozen record; edit only with new evidence.
- [Advance rule] Q: "Where is the next address computed?" → Selected: "At record decode into a next_command_address field; finish_sprite_pixel uses it for profile 9, profiles 1-8 keep +=32" — internal field, profile-gated.
- [Target validation] Q: "What is checked before fetch?" → Selected: "CMDLINK*8 32-byte aligned and <= 0x7FFE0; the 16-word fetch fits vdp1_vram" — local check, profile-gated.
- [Bound] Q: "Is the record counter a bound?" → Selected: "No — the 4,096-word cap is the sole enforced bound; the counter stays reported work info" — reporting only.
- [Predicate] Q: "How is the behavior gated?" → Selected: "A new is_command_profile predicate (profile 9 only); profiles 1-8 unchanged" — internal predicate.
- [Tests] Q: "Where do the cases live?" → Selected: "Extend command_profile_contract or add command_list_contract; planner's discretion" — test layout.

### Claude's Discretion
Exact field/helper names, the JP decode structure, the test file layout, and the literal vector arrangement are at Claude's discretion. Reuse the existing `src/core.c` graphics state machine and `tests/command_profile_contract.c` patterns; do not invent a framework.

### Deferred Ideas (OUT OF SCOPE)
Call/return and skip-call/skip-return (return-target storage unknown), 8bpp sprites, per-sprite priority (Phase 40), the guest/oracle (Phase 41), proof/closure (Phase 42), the timing model, NBG1, boot Tier 0, the LibFuturo adapter, host breadth, native/AppKit, and any new dependency or bound raise.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| CMD-02 | JP next, assign, skip-next and skip-assign execute from `CMDCTRL` bits 14-12; `CMDLINK` is a VRAM address/8 on a 32-byte boundary. | JP decode at `src/core.c:1728-1767`; `is_command_profile` gate; `CMDLINK = c[1] * 8`; skip transitions; `finish_sprite_pixel` uses `next_command_address` (sections below). |
| CMD-03 | A jump target is validated before any fetch; an invalid target and list exhaustion are distinct typed faults. | Decode-time target validation plus a fetch-site bounds guard; append `VS_GUEST_FAULT_GRAPHICS_LINK_TARGET` and `VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED`; `fault_stage_for_kind` and `src/headless.c` updates. |
| CMD-04 | The 4,096-fetched-word cap is the sole enforced list bound and is documented as model policy; the next command address is computed at record decode, not at pixel finish. | Existing cap at `src/core.c:1653-1664`; no `command_records` bound exists; store `next_command_address` at decode; docs truth-up in `docs/graphics-profile.md` and `docs/api-contract.md`. |
</phase_requirements>

## Summary

Phase 39 turns the frozen JP/`CMDLINK` facts in `38-GATE.md` rows 6-13 into profile-9 behavior in the existing `graphics_step` state machine. The change is narrow and profile-gated: a new `is_command_profile` predicate (profile 9 only) admits `CMDCTRL` bits 14-12 and the `CMDLINK` word at record index 1, computes the next record address at decode into a private instance field, validates every computed target before any fetch, and lets `finish_sprite_pixel` consume that field instead of the flat `+= 32` advance. Skip modes transition at decode and never draw. Two public fault kinds are appended to the end of `vs_guest_fault_kind`, and the 4,096-fetched-word cap remains the sole enforced list bound.

The existing machine already has every seam needed: the fetch/admission block (`src/core.c:1728-1767`), the shared pixel tail (`src/core.c:1623-1632`), the device-fault helper (`src/core.c:1588-1594`), the fault-stage map (`src/core.c:579-614`), the public enum (`include/virtuasaturn/core.h:139-166`), and the work-info struct (`include/virtuasaturn/core.h:281-289`). The main risks are ordering (validate before the read at `src/core.c:1729`), exhaustiveness (`-Wswitch -Werror` forces updates in `src/core.c` and `src/headless.c`), and preserving profiles 1-8 by keeping every new branch behind the new predicate.

**Primary recommendation:** extend `tests/command_profile_contract.c` with guest-driven command-list cases instead of registering a new test. Extending avoids the 62→63 headless count cascade in `README.md`, `tests/qualification_evidence_contract.py`, `CMakeLists.txt` and `scripts/check.py` while still giving CMD-02/03/04 an executable owner. If a dedicated owner is preferred, the exact cascade is listed below.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Fetch 16 command words and admit the record | Core state machine (`src/core.c`) | — | The device model owns fetch/decode/admission; the guest only supplies VRAM bytes. |
| Decode JP bits 14-12 and compute the next address | Core state machine | — | Decode-time transition; must not depend on pixel finish. |
| Validate `CMDLINK` targets before any fetch | Core state machine | — | The read at `src/core.c:1729` is the security boundary; validation must precede it. |
| Typed fault taxonomy | Public header (`include/virtuasaturn/core.h`) | Core raising site, docs | The enum is a published contract; appending preserves values. |
| Work reporting (`command_records`, `command_words`) | Public work-info struct | Core counters | Reported work info, not a bound. |
| Behavior verification | C contract test (`tests/command_profile_contract.c`) | CTest / `scripts/check.py` | Guest-driven public-API observation, headless only. |
| Contract truth-up | `docs/graphics-profile.md`, `docs/api-contract.md` | `include/virtuasaturn/core.h` comments | Public claims must match implemented behavior. |

## Standard Stack

### Core

| Library | Version | Purpose | Why Standard |
|---------|---------|---------|--------------|
| C17 (`CMAKE_C_STANDARD 17`, required ON) | Project standard | Emulator core | Existing project convention; no new language feature needed. |
| CMake | 4.4.3 (verified this session) | Build and CTest registration | Existing build system. |
| CTest | 4.4.3 (verified this session) | Headless test execution | Existing test runner; `scripts/check.py` drives the selection. |
| Apple clang | 21.0.0 (clang-2100.1.1.101, verified this session) | Host compiler | Existing host toolchain; supports ASan/UBSan for the sanitizer variant. |
| Python 3 | 3.15.2 (verified this session) | Test orchestration and qualification contracts | Existing `scripts/check.py` and `tests/*.py` tooling. |

### Supporting

No new library is needed. The phase reuses the existing `graphics_step` state machine, the existing guest-program test pattern (`op`/`put`/`launch`/`drain`), and the existing CTest registration.

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Extending `graphics_step` | A separate command-list interpreter module | A new module would duplicate fetch/admission, work accounting, fault provenance and reset behavior; the existing state machine already owns all of it. |
| A private `next_command_address` field | A field in public `vs_graphics_work_info` | Public struct layout and ABI change for internal state; the context says "internal field". |
| Extending `tests/command_profile_contract.c` | A new `command_list_contract` test | A new test is clearer but forces the 62→63 count cascade; extending keeps the headless count and the existing CTest owner. |

**Installation:** no package installation. Build and check with the existing commands:

```sh
./scripts/check.sh --headless
./scripts/check.sh --headless --sanitize
```

**Version verification:** the toolchain versions above were probed this session with `cmake --version`, `cc --version`, `python3 --version` and `ctest --version`. No package registry lookup is relevant because the phase adds no dependency.

## Package Legitimacy Audit

Not applicable. Phase 39 installs no external package and adds no dependency. It uses only the existing C17/CMake/CTest/Python toolchain and the in-repo library. No package-name provenance issue exists.

## Architecture Patterns

### System Architecture Diagram

```
Guest SH-2 stores
      |
      v
VDP1 VRAM 0x05C00000..0x05C7FFFF
  record = 32 bytes: CMDCTRL(+00) CMDLINK(+02) CMDPMOD(+04) CMDCOLR(+06)
                     CMDSRCA(+08) CMDSIZE(+0A) CMDXA(+0C) CMDYA(+0E)
      |
      v
FBCR start (register +04 = 1)
  graphics_work.job = FETCH
  command_address = 0x05C00000
      |
      v
graphics_step FETCH: 16 words -> vdp1_command[16]; command_words++; command_records++
      |
      +-- END bit15? --yes--> require c[0]==0x8000 and zero payload -> DRAWN (CEF)
      |
      +-- profile 9? --no--> existing flat admission (profiles 1-8 unchanged)
      |
      +-- yes: JP = (c[0] >> 12) & 7
             |
             +-- 000 next / 001 assign
             |      compute next (current+32 or CMDLINK*8)
             |      validate next (32-byte aligned, <= 0x7FFE0)
             |      store next_command_address
             |      sprite admission -> READ/WRITE -> finish_sprite_pixel
             |      finish_sprite_pixel: command_address = next_command_address
             |
             +-- 100 skip-next / 101 skip-assign
             |      compute next; validate (assign)
             |      command_address = next; vdp1_word = 0; job = FETCH
             |      no sprite admission, no draw
             |
             +-- 010/011/110/111 call/return/skip-call/skip-return
             |      GRAPHICS_COMMAND fault (deferred modes)
             |
             +-- invalid target -- LINK_TARGET fault, no VRAM read
             |
             +-- command_words >= 4096 -- LIST_EXHAUSTED fault, no VRAM read
```

### Recommended Project Structure

```text
src/core.c                         # state machine: fetch/admit/decode/advance/fault
include/virtuasaturn/core.h        # public fault enum, work info, profile query comments
src/headless.c                     # fault-kind name switch (must stay exhaustive)
tests/command_profile_contract.c   # extended with guest-driven command-list cases (recommended)
CMakeLists.txt                     # test registration (only if a new test registers)
scripts/check.py                   # REQUIRED/HEADLESS sets (only if a new test registers)
docs/graphics-profile.md           # profile-9 behavior contract
docs/api-contract.md               # fault kinds and profile-9 query truth-up
```

### Pattern 1: Profile-gated additive state machine

**What:** Every new branch is guarded by a predicate that is true only for profile 9; profiles 1-8 execute the old code path byte-for-byte.
**When to use:** Any behavior change in a shared emulator core that must preserve earlier profiles.
**Example (existing pattern):**

```c
/* src/core.c:140-144, read this session */
static int is_indexed_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY;
}
```

Add the new predicate beside it:

```c
/* Proposed: profile 9 only; profiles 1-8 keep the flat list behavior. */
static int is_command_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY;
}
```

### Pattern 2: Typed fault before side effects

**What:** Validate guest-controlled addresses before the read/write that would consume them; record the typed fault and return without touching device memory.
**When to use:** Any device model that reads an address derived from guest data.
**Example (existing pattern):**

```c
/* src/core.c:1662-1664, read this session */
if (*category >= cap || w->transaction_units >= VS_GRAPHICS_UNITS_PER_TRANSACTION) {
    graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LIMIT, address, address != 0); return;
}
```

The new link-target guard follows the same shape and runs before the read at `src/core.c:1729`.

### Pattern 3: Guest-driven public-API contract test

**What:** The test assembles a tiny SH-2 program that writes VDP1 VRAM/registers, triggers FBCR, sleeps, and then observes the public work info, surface bytes and fault history.
**When to use:** Behavior that cannot be observed through a query-only contract.
**Example (existing pattern, `tests/graphics_profile_contract.c:202-237`):**

```c
static uint8_t guest[65536];
static size_t gp;
static void op(uint16_t value) { guest[gp++]=(uint8_t)(value>>8);guest[gp++]=(uint8_t)value; }
static void put(uint32_t address,uint32_t value,unsigned width)
{imm(1,address);imm(0,value);op((uint16_t)(0x2100U|width));}
static int launch(vs_instance **m)
{
    CHECK(gp<=sizeof guest);
    CHECK(vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY,m)==VS_OK);
    CHECK(vs_instance_load_direct(*m,guest,gp,BASE,BASE)==VS_OK);return 1;
}
```

The command-list test uses the same helpers with an indexed sprite helper (`CMDPMOD` 0x0000 or 0x0080, not the profile-4 0x0028).

### Anti-Patterns to Avoid

- **Advancing at pixel finish with `+= 32` for profile 9:** a jump-assign record would fall through to the sequential record. Store `next_command_address` at decode and consume it in `finish_sprite_pixel`.
- **Reading the target before validating:** the read at `src/core.c:1729` has no bounds check. Validate at decode and guard the fetch site.
- **Changing the cap fault for all profiles:** gate `LIST_EXHAUSTED` on `is_command_profile` and `job == FETCH`; profiles 1-8 keep `GRAPHICS_LIMIT`.
- **Admitting `CMDLINK` for profiles 1-8:** gate the `i == 1` "used" bit on `is_command_profile`.
- **Treating `command_records` as a bound:** do not add a `command_records >= 256` check; the word cap is the sole bound.
- **Letting skip modes fall through to sprite admission:** return immediately after the skip transition so the skipped record cannot draw.
- **Checking JP before the END bit:** an END record must be recognized by bit 15 first; otherwise `0x9000`-style words are misread as jump-assign.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Command-list control flow | A separate interpreter or a new module | The existing `graphics_step` fetch/admit/advance state machine | It already owns fetch charging, work accounting, fault provenance, reset and preservation behavior. |
| Guest test harness | A new test framework or a host-side device injection API | The existing `op`/`put`/`launch`/`drain` guest-program pattern | The project deliberately has no host write path into private device state; the guest path is the established observable seam. |
| Fault taxonomy | A new error struct or string | The existing `vs_guest_fault_kind` enum and `graphics_fault` helper | The public enum and fault ring are the published contract; appending preserves every existing value. |
| List bound | A record-count or address-range bound | The existing `VS_GRAPHICS_COMMAND_WORDS_PER_LIST` cap | The 4,096-word cap is the sole enforced list bound and the frozen model policy. |
| Target arithmetic | Saturating or wide-arithmetic helpers | `(uint32_t)c[1] * 8` | A 16-bit `CMDLINK` times 8 is at most `0x7FFF8`, which fits `uint32_t` with no overflow. |

**Key insight:** this phase is a state-machine extension, not a new subsystem. The value is in the ordering and the profile gate, not in new machinery.

## Common Pitfalls

### Pitfall 1: Reading the target before validating it

**What goes wrong:** The fetch at `src/core.c:1729` computes `m->vdp1_vram + (address - 0x05C00000)` and reads a word. A `CMDLINK` of `0x7FFF8` or a sequential advance from `0x7FFE0` to `0x80000` reads outside the 0x80000-byte `vdp1_vram` array.
**Why it happens:** The existing list is flat and starts at 0, so the address can never approach the end; the code has no fetch-site bounds check.
**How to avoid:** Validate every computed next address at decode and add a profile-9 fetch-site guard before the read. The guard must run before `++*category` and before `read_u16_be`.
**Warning signs:** ASan reports a heap-buffer-overflow in `read_u16_be`; the fault address is `0x05C80000` or a misaligned `0x05C00008`.

### Pitfall 2: Flat `+= 32` survives for profile 9

**What goes wrong:** A jump-assign record draws, then `finish_sprite_pixel` advances to the sequential record at `+0x20` instead of `CMDLINK`.
**Why it happens:** `finish_sprite_pixel` at `src/core.c:1628` unconditionally does `w->command_address += 32`.
**How to avoid:** For profile 9, assign `w->command_address = m->vdp1_next_command_address`; keep `+= 32` for profiles 1-8.
**Warning signs:** A trap record placed at the sequential address is fetched or drawn; `command_records` is one higher than expected.

### Pitfall 3: A new enum value breaks `-Wswitch -Werror`

**What goes wrong:** The build fails at `src/core.c:581` or `src/headless.c:374` with "enumeration value not handled in switch".
**Why it happens:** Both switches are exhaustive over `vs_guest_fault_kind` and have no `default:`; the project compiles with `-Wall -Wextra -Wpedantic -Werror`.
**How to avoid:** Add the two new cases to both switches. `src/core.c` maps them to `VS_FAULT_STAGE_GRAPHICS`; `src/headless.c` returns `"graphics_link_target"` and `"graphics_list_exhausted"`.
**Warning signs:** The compiler names the switch line; the test binary links but the library target fails.

### Pitfall 4: The record counter becomes a second bound

**What goes wrong:** A `command_records >= VS_GRAPHICS_COMMAND_RECORDS_PER_LIST` check is added, creating a bound independent of the word cap.
**Why it happens:** The constant exists and is reported in `vs_graphics_profile_info`; it looks like a quota.
**How to avoid:** Do not add the check. The 4,096-word cap implies 256 records of 16 words; the record count stays reported work info. Document this in `docs/graphics-profile.md`.
**Warning signs:** A list with fewer than 4,096 words faults at 256 records; the fault kind is not `LIST_EXHAUSTED`.

### Pitfall 5: Skip modes draw

**What goes wrong:** A skip-next or skip-assign record falls through to the indexed sprite admission and draws its sprite.
**Why it happens:** The skip branch computes the next address but does not return before the shared sprite decode.
**How to avoid:** After the skip transition, set `command_address`, `vdp1_word = 0`, `job = FETCH`, and `return`.
**Warning signs:** The skipped record's pixel appears on the drawing surface; `drawing_writes` is nonzero for a skip-only list.

### Pitfall 6: END and JP are confused

**What goes wrong:** A word with bit 15 set and JP bits nonzero (e.g. `0x9000`) is decoded as jump-assign, or an END record is treated as a drawable record.
**Why it happens:** The JP field is bits 14-12 and END is bit 15; checking JP first ignores END.
**How to avoid:** Check `c[0] & 0x8000` first; require exactly `0x8000` and zero payload. Then decode JP only when bit 15 is clear.
**Warning signs:** An END record with JP bits jumps instead of terminating; profiles 1-8 stop rejecting `0x9000`.

### Pitfall 7: The test uses the profile-4 `CMDPMOD`

**What goes wrong:** A profile-9 test record written with `CMDPMOD = 0x0028` faults `GRAPHICS_COMMAND` before drawing.
**Why it happens:** Profile 9 is indexed (`is_indexed_profile` includes 9); the indexed admission requires `(c[2] & 0xFF7F) == 0`, admitting only mode 0 with optional ECD.
**How to avoid:** Use `CMDPMOD = 0x0000` (or `0x0080` with ECD=1) and 4bpp source data. The existing profile-8 fixtures use `0x0000`.
**Warning signs:** The first drawable record faults; `command_records == 1` and no surface pixel.

### Pitfall 8: Stale `next_command_address`

**What goes wrong:** A new list or a reset instance consumes a stale next address.
**Why it happens:** The field is added to `struct vs_instance` but not initialized in `clear_execution_state` or at the FBCR trigger.
**How to avoid:** Initialize it beside `vdp1_word` at `src/core.c:543` and at the FBCR reset (`src/core.c:1501-1506`).
**Warning signs:** A deterministic replay differs after reset; the first record's advance is wrong.

## Code Examples

The following are proposed shapes derived from the existing code read this session. They are a starting point, not verified upstream API.

### Decode-time JP branch (proposed, inside `src/core.c:1728-1767`)

```c
/* Existing read at :1729 must stay after the profile-9 fetch guard. */
m->vdp1_command[m->vdp1_word++]=read_u16_be(m->vdp1_vram+(address-0x05c00000U));
if (m->vdp1_word != 16) return;
++w->command_records;
const uint16_t *c=m->vdp1_command;
const int indexed = is_indexed_profile(m->profile_id);
const int command = is_command_profile(m->profile_id);

/* END is bit 15; require the exact existing word and zero payload. */
if (c[0] & UINT16_C(0x8000)) {
    if (c[0] != UINT16_C(0x8000)) goto command_fault;
    for (unsigned i=1;i<16;++i) if (c[i]) goto command_fault;
    w->edsr |= 2; write_u16_be(m->vdp1_registers+0x10,(uint16_t)w->edsr);
    w->job=VS_GRAPHICS_JOB_DRAWN; return;
}
if (command) {
    const uint32_t jp=(uint32_t)(c[0]>>12)&7U;
    if ((c[0]&UINT16_C(0x0FFF))!=0U ||
        !(jp==0U||jp==1U||jp==4U||jp==5U)) goto command_fault;
    uint32_t next;
    if (jp==1U||jp==5U) {
        const uint32_t target=(uint32_t)c[1]*8U;
        if ((target&UINT32_C(0x1F))!=0U || target>UINT32_C(0x7FFE0)) {
            graphics_fault(m,VS_GUEST_FAULT_GRAPHICS_LINK_TARGET,
                           UINT32_C(0x05C00000)+target,1); return;
        }
        next=UINT32_C(0x05C00000)+target;
    } else {
        next=w->command_address+32U;
    }
    if ((next-UINT32_C(0x05C00000))>UINT32_C(0x7FFE0)) {
        graphics_fault(m,VS_GUEST_FAULT_GRAPHICS_LINK_TARGET,next,1); return;
    }
    m->vdp1_next_command_address=next;
    if (jp==4U||jp==5U) {
        w->command_address=next; m->vdp1_word=0; w->job=VS_GRAPHICS_JOB_FETCH; return;
    }
} else if (c[0] != 0U) {
    goto command_fault;
}
/* Existing unused-field loop, extended for profile 9 index 1. */
for (unsigned i=1;i<16;++i) {
    const int used = (i==2 || i==4 || i==5 || i==6 || i==7) ||
                     (i==3 && indexed) || (i==1 && command);
    if (!used && c[i]) goto command_fault;
}
```

### `finish_sprite_pixel` advance (proposed, replacing `src/core.c:1628`)

```c
if (m->vdp1_pixel == m->vdp1_width * m->vdp1_height) {
    if (is_command_profile(m->profile_id))
        w->command_address = m->vdp1_next_command_address;
    else
        w->command_address += 32;
    m->vdp1_word = 0; w->job = VS_GRAPHICS_JOB_FETCH;
}
```

### Cap fault split (proposed, replacing `src/core.c:1662-1664`)

```c
if (*category >= cap) {
    if (is_command_profile(m->profile_id) && w->job == VS_GRAPHICS_JOB_FETCH)
        graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED, address, 1);
    else
        graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LIMIT, address, address != 0);
    return;
}
if (w->transaction_units >= VS_GRAPHICS_UNITS_PER_TRANSACTION) {
    graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LIMIT, address, address != 0); return;
}
```

### Fetch-site bounds guard (proposed, before the read at `src/core.c:1729`)

```c
if (w->job == VS_GRAPHICS_JOB_FETCH && is_command_profile(m->profile_id)) {
    const uint32_t offset = w->command_address - UINT32_C(0x05C00000);
    if ((offset & UINT32_C(0x1F)) != 0U || offset > UINT32_C(0x7FFE0)) {
        graphics_fault(m, VS_GUEST_FAULT_GRAPHICS_LINK_TARGET, w->command_address, 1);
        return;
    }
}
```

### Public enum append (proposed, after `include/virtuasaturn/core.h:165`)

```c
    /* Profile-9 command-list faults, values 23-24. */
    VS_GUEST_FAULT_GRAPHICS_LINK_TARGET,
    VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED
```

### Fault-stage map (proposed, in `src/core.c:593-598`)

```c
    case VS_GUEST_FAULT_GRAPHICS_COMMAND:
    case VS_GUEST_FAULT_GRAPHICS_CONFIGURATION:
    case VS_GUEST_FAULT_GRAPHICS_RANGE:
    case VS_GUEST_FAULT_GRAPHICS_TRANSITION:
    case VS_GUEST_FAULT_GRAPHICS_LIMIT:
    case VS_GUEST_FAULT_GRAPHICS_LINK_TARGET:
    case VS_GUEST_FAULT_GRAPHICS_LIST_EXHAUSTED:
        return VS_FAULT_STAGE_GRAPHICS;
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Flat single list; every record advances `+0x20`; END terminates (profiles 1-8) | JP-controlled list: next/assign/skip-next/skip-assign; decode-time next address; validated links (profile 9) | Phase 39 | New behavior for profile 9; profiles 1-8 unchanged. |
| One `GRAPHICS_LIMIT` fault for every cap | `LIST_EXHAUSTED` for the profile-9 fetched-word cap; `LINK_TARGET` for invalid next addresses | Phase 39 | Distinct typed faults; profiles 1-8 keep `GRAPHICS_LIMIT`. |
| `command_records_per_list` reads like a quota | The 4,096-word cap is the sole enforced list bound; the record count is derived/reported work info | Phase 39 | No new bound; the counter stays observable work info. |

**Deprecated/outdated:**
- The Phase 38 wording "the command-list, JP and priority fields declare the Phase 39-40 target contract, not behavior implemented in this phase" is historically true but now incomplete. `docs/graphics-profile.md` and `docs/api-contract.md` should add a Phase 39 section that says the command-list control is implemented; the per-sprite priority remains the Phase 40 target.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | A skip record must carry `CMD = 0` (low 12 bits of `CMDCTRL` zero); a nonzero CMD on a skip record faults `GRAPHICS_COMMAND`. | Decode-time JP branch | If the intended semantics ignore the CMD field on skip records, a valid skip record with a nonzero CMD would fault. The gate does not state the skip record's CMD field. |
| A2 | END is admitted only as exactly `0x8000`; an END bit with any JP or payload bits faults `GRAPHICS_COMMAND`. | Decode-time JP branch | If hardware/software uses END plus JP bits, the model rejects a record the oracle may emit. The gate does not state END+JP. |
| A3 | An invalid link target on a jump-assign record faults at decode before the current record is drawn. | Advance and validation | The gate says "process the current record, then jump"; if the oracle expects the current record's pixels and work counters before the fault, the observation differs. |
| A4 | A sequential advance from the last valid record (`0x7FFE0 + 0x20 = 0x80000`) faults `LINK_TARGET`, not `GRAPHICS_LIMIT`. | Advance and validation | The requirement names "jump target"; the sequential case is a safety extension to prevent an OOB read. |
| A5 | The new fault kinds map to `VS_FAULT_STAGE_GRAPHICS`, carry the refused/attempted address with `address_valid = 1`, and have `pc_valid = 0`. | Fault taxonomy | Model metadata; if the project wants a different stage/validity convention, the fault-history test expectations change. |
| A6 | Extending `tests/command_profile_contract.c` is preferable to a new registered test. | Gating and tests | A new test is more discoverable but forces the 62→63 count cascade. The planner owns the layout. |
| A7 | The `0x7FFE0` maximum check is redundant with 32-byte alignment for a 16-bit `CMDLINK` (the largest 32-aligned value at or below `0x7FFF8` is `0x7FFE0`), but both checks are implemented as required. | Advance and validation | No behavioral risk; the redundant check is defense in depth and matches the frozen requirement. |
| A8 | `command_records` is never enforced; `VS_GRAPHICS_COMMAND_RECORDS_PER_LIST` remains a reported value derived from the word cap. | CMD-04 | If a later change enforces the record count, the "sole bound" requirement breaks. |
| A9 | The profile-9 machine string's "(not implemented in Phase 38)" wording is a historical statement and remains accurate; no identity change is required in Phase 39. | Docs truth-up | If the planner updates the machine string, the `command_profile_contract` identity assertion at line 111 must change too. |
| A10 | A profile-9 drawable test record uses indexed `CMDPMOD = 0x0000` (or `0x0080` with ECD=1) and 4bpp source data, not the profile-4 `0x0028`. | Test pattern | A wrong CMDPMOD makes every drawable test record fault before the list behavior is observed. |

## Open Questions (RESOLVED)

1. **Invalid-link fault ordering (assign modes)**
   - What we know: The gate says jump assign "processes the current record, then jumps"; the requirement says validate before any fetch and fault without reading VRAM.
   - What's unclear: Whether "process the current record" must happen before the link fault is raised.
   - RESOLVED: Fault at decode before drawing, adopted in Plan 39-01 Task 1 (`check_invalid_link` asserts no source read); documented as model policy in 39-01-PLAN.md `<planner_assumptions>`. If the Phase 41 oracle expects the current record's pixels, revisit as a deferred fault at pixel finish.

2. **Skip-record CMD field**
   - What we know: The gate defines the JP modes and says a skip record is not processed.
   - What's unclear: Whether the low 12 `CMD` bits must be zero on a skip record.
   - RESOLVED: Require zero, consistent with the model's single admitted command; adopted in Plan 39-01 Task 2 (`check_skip_cmd_rejected`) and documented as model policy.

3. **END with JP bits**
   - What we know: END is bit 15; JP is bits 14-12; the existing model admits only `0x8000`.
   - What's unclear: Whether END+JP is legal.
   - RESOLVED: Keep the exact `0x8000` admission and reject any other bit-15 word as `GRAPHICS_COMMAND`; adopted in Plan 39-01 Task 1 (END checked before JP) and Task 2 (`check_end_jp_rejected`). This preserves profiles 1-8 and avoids inventing semantics.

4. **Test layout**
   - What we know: Extending keeps the 62-test headless count; a new test is a clearer owner but forces the cascade.
   - What's unclear: Which the planner prefers.
   - RESOLVED: Extend `tests/command_profile_contract.c`; adopted by Plans 39-01 and 39-02, keeping the 62-test headless count. If a new test is chosen instead, the exact cascade is: `CMakeLists.txt:795-802` (new block), `scripts/check.py:40` and `:71` (add to `REQUIRED`/`HEADLESS`), `tests/qualification_evidence_contract.py:873` (`62`→`63`) and `:1819` (`"62 tests"`→`"63 tests"`), `README.md:23` (`62`→`63`).

5. **Sequential overflow fault kind**
   - What we know: `0x7FFE0 + 0x20 = 0x80000` would read outside `vdp1_vram`.
   - What's unclear: Whether this is a "link target" fault or a range fault.
   - RESOLVED: `LINK_TARGET`; adopted in Plan 39-01 Task 1 (`check_sequential_overflow`), because the next address is invalid and no fetch occurs.

6. **Profile-8 cap preservation test**
   - What we know: The existing `graphics_profile_contract` covers the profile-4 cap and `GRAPHICS_LIMIT` at `0x05C02000`.
   - What's unclear: Whether Phase 39 should add a 256-record profile-8 cap case.
   - RESOLVED: Add the cheap profile-8 admission-preservation cases (Plan 39-01 Task 2: JP bit and nonzero `CMDLINK` both fault) and include the profile-8 cap-kind case (Plan 39-02 Task 1: `GRAPHICS_LIMIT`, not `LIST_EXHAUSTED`); the cap-kind gate is `is_command_profile` and is visible in code.

7. **Sanitizer timing**
   - What we know: The requirement is "neither fault reads outside the `vdp1_vram` array"; the sanitizer variant is the direct observation.
   - What's unclear: Whether Phase 39 runs the focused sanitizer or defers it to Phase 42.
   - RESOLVED: Run `./scripts/check.sh --headless --sanitize` in Plan 39-02 Task 2 within the 300 s headless deadline (`HEADLESS_DEADLINE`; the 58 s canonical bound is for the non-headless run).

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| C17 compiler (Apple clang) | Core build | Yes | 21.0.0 (clang-2100.1.1.101) | — |
| CMake | Build/CTest registration | Yes | 4.4.3 | — |
| CTest | Headless test execution | Yes | 4.4.3 | — |
| Python 3 | `scripts/check.py`, qualification contracts | Yes | 3.15.2 | — |
| ASan/UBSan (Clang) | Sanitizer variant | Yes | Bundled with Apple clang 21 | — |
| Existing `build/headless` tree | Incremental rebuild | Yes | Present | Reconfigure with `scripts/check.sh --headless` |

**Missing dependencies with no fallback:** none.

**Missing dependencies with fallback:** none.

## Validation Architecture

### Test Framework

| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 + C public-API contracts + Python 3 orchestration |
| Config file | `CMakeLists.txt` (test registration); `scripts/check.py` (`REQUIRED`/`HEADLESS` sets) |
| Quick run command | `cmake --build build/headless --target command_profile_contract && ctest --test-dir build/headless -R '^command_profile_contract$' --output-on-failure` |
| Full suite command | `./scripts/check.sh --headless` |
| Sanitizer command | `./scripts/check.sh --headless --sanitize` |

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| CMD-02 | JP next draws the current record and advances `+0x20`; jump assign draws and jumps to `CMDLINK`; skip-next/skip-assign do not draw and advance/jump. | integration (guest-driven C contract) | `ctest --test-dir build/headless -R '^command_profile_contract$' --output-on-failure` | Yes (extend `tests/command_profile_contract.c`) |
| CMD-03 | Misaligned/out-of-range target raises `LINK_TARGET`; the 4,096-word cap raises `LIST_EXHAUSTED`; both are distinct, have `pc_valid=0`, stage GRAPHICS, and do not read outside `vdp1_vram`. | integration + sanitizer | same quick command; then `./scripts/check.sh --headless --sanitize` | Yes (extend) |
| CMD-04 | A self-loop reaches 4,096 fetched words and faults `LIST_EXHAUSTED` with `command_records == 256`; no record-based bound exists; the next address is computed at decode. | integration | same quick command | Yes (extend) |
| Preservation | Profiles 1-8 keep the flat END behavior; profiles 1-7 keep `0x13d34bad`; profile 8 still rejects JP bits and nonzero `CMDLINK`. | contract | same quick command | Yes (existing cases plus new profile-8 cases) |

### Sampling Rate

- **Per task commit:** `./scripts/check.sh --headless` (or the focused `ctest -R '^command_profile_contract$'` during the edit loop).
- **Per wave merge:** `./scripts/check.sh --headless`.
- **Phase gate:** full headless suite green, plus the focused sanitizer run for the boundary cases; record the observed fault kinds/addresses and the unobserved boundary.

### Wave 0 Gaps

- [ ] Extend `tests/command_profile_contract.c` with the guest helpers (`op`/`imm`/`put`/`launch`/`drain`), an indexed sprite helper, and the cases: jump next, jump assign with a trap, skip-next, skip-assign with a trap, invalid link target, max valid target (`0x7FFE0`), sequential overflow, self-loop list exhaustion, profile-8 JP/`CMDLINK` preservation, and the new enum ordinals 23/24.
- [ ] If a new `command_list_contract` test is chosen instead: add the CMake block, the `REQUIRED`/`HEADLESS` names, the `len(HEADLESS)` and README count updates, and the docs preservation-map row.
- [ ] No framework install is needed; the existing CTest/CMake/Python stack covers the phase.

## Security Domain

> `security_enforcement` is true (ASVS level 1) in `.planning/config.json`.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | No | No authentication surface in the deterministic core. |
| V3 Session Management | No | No session concept. |
| V4 Access Control | No | No host access-control surface. |
| V5 Input Validation | Yes | Guest-controlled `CMDCTRL`/`CMDLINK`; validate the target before the fetch, bound the address, and cap the list at 4,096 words. |
| V6 Cryptography | No | No cryptography in this path. |

### Known Threat Patterns for C17 / VDP1 command model

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Out-of-bounds read via `CMDLINK` (`0x7FFF8`) or a sequential advance past `0x7FFE0` | Information Disclosure / Tampering | Decode-time target validation plus a fetch-site bounds guard before `read_u16_be`; ASan boundary test. |
| Infinite jump loop (self-loop) | Denial of Service | The 4,096-fetched-word cap faults `LIST_EXHAUSTED`; no unbounded loop. |
| Integer overflow in `CMDLINK * 8` | Tampering | `uint16_t` × 8 ≤ `0x7FFF8`, fits `uint32_t`; no overflow. |
| Public ABI break by renumbering the fault enum | Tampering | Append at the end; existing tests pin values 0-22; the new test pins 23-24. |
| Fault-address information leak | Information Disclosure | The fault address is a VRAM address; the ring carries numeric machine state only, no host pointer. |

## Sources

### Primary (HIGH confidence)

- `.planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-GATE.md:29-38` (rows 6-15) — frozen JP/`CMDLINK` semantics, `0x7FFE0` and 4,096-word cap as model policy; read this session.
- `src/core.c:111-156` — profile predicates; read this session.
- `src/core.c:505-563` — `clear_execution_state`; read this session.
- `src/core.c:579-614` — `fault_stage_for_kind`; read this session.
- `src/core.c:1588-1594` — `graphics_fault`; read this session.
- `src/core.c:1623-1632` — `finish_sprite_pixel`; read this session.
- `src/core.c:1649-1668` — cap/transaction checks and charge; read this session.
- `src/core.c:1728-1767` — fetch/admission/decode block; read this session.
- `src/core.c:1496-1507` — FBCR trigger reset; read this session.
- `include/virtuasaturn/core.h:32-33` — `VS_GRAPHICS_COMMAND_RECORDS_PER_LIST` 256 and `VS_GRAPHICS_COMMAND_WORDS_PER_LIST` 4096; read this session.
- `include/virtuasaturn/core.h:139-166` — `vs_guest_fault_kind`; read this session.
- `include/virtuasaturn/core.h:281-289` — `vs_graphics_work_info`; read this session.
- `include/virtuasaturn/core.h:502-554` — profile-9 query contract; read this session.
- `src/headless.c:372-423` — `fault_kind_name` exhaustive switch; read this session.
- `tests/command_profile_contract.c:19-272` — existing query/identity/digest test; read this session.
- `tests/graphics_profile_contract.c:202-237, 733-776` — guest harness and 256-record cap pattern; read this session.
- `tests/fault_history_contract.c:60-141` — device-fault history pattern; read this session.
- `tests/tile_profile_cram_contract.c:136-138` — fault ordinal pinning; read this session.
- `CMakeLists.txt:795-802` — existing profile-9 test registration; read this session.
- `scripts/check.py:21-76` — `REQUIRED`/`HEADLESS` sets; read this session.
- `tests/qualification_evidence_contract.py:872-885, 1816-1820` — headless count and README assertions; read this session.
- `README.md:22-24` — "62 tests" headless count; read this session.
- `docs/graphics-profile.md:149-156, 236-259, 399-418` — quota table, fault prose and profile-9 contract; read this session.
- `docs/api-contract.md:33, 244-263, 755-765` — profile-9 query row, fault-stage prose and appended-fault table; read this session.

### Secondary (MEDIUM confidence)

- None. The phase is bounded to the frozen gate and the in-repo code; no external library or current-version question is involved.

### Tertiary (LOW confidence)

- None.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — no new dependency; toolchain versions probed this session.
- Architecture: HIGH for the existing seams (read this session); MEDIUM for the proposed edge-case policy (A1-A4, Q1-Q5 are design choices the gate does not pin).
- Pitfalls: HIGH — derived directly from the read code, the `-Werror` switch exhaustiveness, and the existing test patterns.
- JP/`CMDLINK` semantics: HIGH — frozen `38-GATE.md` rows 6-13, read this session.

**Research date:** 2026-12-10
**Valid until:** the Phase 39 implementation changes `src/core.c:1623-1767`, the fault enum, or the test registration; recheck those seams if the code moves.

## RESEARCH COMPLETE

Phase 39 research is complete. The planner can now create PLAN.md files for CMD-02, CMD-03 and CMD-04 using the decode-time JP branch, the private `next_command_address` field, the two appended fault kinds, the fetch-site bounds guard, and the extended `command_profile_contract` test described above.
