# Phase 28: Boundary, research gate and CRAM seam - Pattern Map

**Mapped:** 2026-12-09
**Files analyzed:** 14 new/modified entries (8 white-box tests grouped as one mechanical entry)
**Analogs found:** 13 / 14 (only the pure CRAM decode/sampler has no exact analog)

All analog paths below are git-tracked source (verified with `git ls-files`). New files
(`src/vdp2.c`, `src/vdp2.h`, `tests/tile_profile_cram_contract.c`, `docs/tile-profile.md`)
have no on-disk analog of their own; their pattern sources are the tracked files named.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `include/virtuasaturn/core.h` | public header / config | request-response (query) | `include/virtuasaturn/core.h` (existing audio/raster profile blocks) | self / exact |
| `src/vdp2.h` | private device seam header | config + state | `src/scsp.h`, `src/scu.h` | exact |
| `src/vdp2.c` | service / device state | CRUD + transform | `src/scsp.c`, `src/scu.c` | exact (window/write/read), partial (decode) |
| `src/core.c` | controller / integration | request-response + state | `src/core.c` (SCU/SCSP branches), `src/scsp.c` | self / exact |
| `CMakeLists.txt` | build config | batch | existing library + test blocks | exact |
| `scripts/check.py` | config / gate | batch | existing REQUIRED/HEADLESS/files literals | self / exact |
| `tests/tile_profile_cram_contract.c` | test (public API) | CRUD + request-response | `tests/audio_access_contract.c`, `tests/graphics_profile_contract.c` | exact |
| `tests/profile6_contract.c` | test (public API) | request-response | itself, line 84 update | self |
| `tests/qualification_evidence_contract.py` | test (negative control) | transform | `Profile6PublicEvidence` class | exact |
| `tests/installed_consumer.py` | test harness / identity | batch | `source_identities()` | exact |
| `README.md` | docs | — | line 23 count prose | self |
| `docs/qualification.md` | docs | — | Phase 27 delta section | exact |
| `docs/tile-profile.md` | docs (new) | — | `docs/graphics-profile.md` | role-match |
| eight white-box tests (grouped) | test (textual include) | batch | their own include blocks | exact |

## Pattern Assignments

### `include/virtuasaturn/core.h` (public header, append-only)

**Analog:** itself — append only, never renumber.

**Fault enum append** (lines 130-135; append CRAM kinds after SCU, values 21-22):
```c
    /* Profile-6 SCU register-window faults, values 17-20. */
    VS_GUEST_FAULT_SCU_ACCESS_WIDTH,
    VS_GUEST_FAULT_SCU_UNADMITTED,
    VS_GUEST_FAULT_SCU_WRITE_PROTECTED,
    VS_GUEST_FAULT_SCU_UNIMPLEMENTED
} vs_guest_fault_kind;
```

**Profile enum append** (lines 159-169; append `VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7`):
```c
typedef enum {
    ...
    /* Provisional: built on profile 4 (graphics, no audio); modeled synthetic
     * interrupts are available, hardware timing is unavailable and the hardware
     * is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2 = 6
} vs_profile_id;
```

**Unavailable-mask convention** (lines 46-61; mirror the `VS_AUDIO_UNAVAILABLE_*` bit layout):
```c
/* Audio features the profile-5 model does not provide (unavailable_features bits). */
#define VS_AUDIO_UNAVAILABLE_SLOT_PLAYBACK UINT32_C(0x0001)
...
#define VS_AUDIO_UNAVAILABLE_HARDWARE_TIMING UINT32_C(0x1000)
```

**Profile-info struct + query** (lines 324-343; mirror field ordering and the refusal-order comment):
```c
typedef struct {
    vs_audio_format format;
    uint32_t channels;
    vs_audio_time_policy time_policy;
    uint32_t unavailable_features;
    uint64_t ticks_per_frame;
    ...
} vs_audio_profile_info;

/* Profile 5 only: the required pointer precedes the profile check and output is
 * unchanged on refusal. ... */
vs_status vs_audio_profile_get(vs_profile_id profile_id, vs_audio_profile_info *out_info);
```
Also see `vs_raster_profile_info` (lines 235-247) for the `hardware_timing_qualified = 0`
field comment. Add `vs_vdp2_tile_profile_info` and `vs_vdp2_tile_profile_get` beside these.

---

### `src/vdp2.h` (private device seam, new)

**Analog:** `src/scsp.h` (lines 1-10, 74-119) and `src/scu.h` (lines 1-10, 39-71).

**Header framing / linkage convention** (`src/scsp.h` lines 1-10):
```c
#ifndef VIRTUASATURN_SCSP_H
#define VIRTUASATURN_SCSP_H

/* Private SCSP seam for profile 5; this header is not installed. The functions
 * still have external linkage in the installed archive, so they carry the
 * project's vs_scsp_ prefix; they are not public API. */
#include <stddef.h>
#include <stdint.h>

#include "virtuasaturn/core.h"
```

**Window macros** (`src/scsp.h` lines 15-21; same shape for the two CRAM bases + capacity):
```c
#define VS_SCSP_RAM_BASE UINT32_C(0x25a00000)
#define VS_SCSP_RAM_BYTES UINT32_C(0x80000)
```

**State struct** (`src/scsp.h` lines 74-87; the new struct holds `uint16_t cram[2048]`):
```c
typedef struct {
    int16_t fifo[VS_AUDIO_FIFO_FRAMES][VS_AUDIO_CHANNELS];
    uint32_t count, carry;
    ...
    uint8_t ram[VS_SCSP_RAM_BYTES];
    ...
} vs_scsp;
```

**API comment style** (`src/scsp.h` lines 103-119) — state the fault order and no-state-change
guarantee on each declaration, e.g.:
```c
/* Guest store inside a window, after the core's alignment check, in literal
 * fault-table order ... Returns VS_GUEST_FAULT_NONE on commit; a refusal sets
 * *fault_address and changes no state. Word stores use the low 16 bits. */
vs_guest_fault_kind vs_scsp_write16(vs_scsp *s, uint32_t address, size_t size, uint32_t value,
                                    uint32_t *fault_address);
```

---

### `src/vdp2.c` (private device seam, new)

**Analog:** `src/scsp.c` (state reset, classify/refuse, write/read, host peek) and
`src/scu.c` (window check, width/alignment gate).

**File-scope prefix comment** (`src/scsp.c` lines 5-7):
```c
/* Every file-scope static here carries the scsp_ prefix: three tests include
 * this file textually beside core.c. External functions carry vs_scsp_ because
 * they land in the installed archive. Integer-only; no allocation. */
```
Use `vdp2_`/`vs_vdp2_` prefixes for the same reason (eight white-box tests will include the file).

**Refusal helper** (`src/scsp.c` lines 17-22):
```c
static vs_guest_fault_kind scsp_refuse(uint32_t *fault_address, uint32_t address,
                                       vs_guest_fault_kind kind)
{
    *fault_address = address;
    return kind;
}
```

**Reset** (`src/scsp.c` lines 209-212):
```c
void vs_scsp_reset(vs_scsp *s)
{
    (void)memset(s, 0, sizeof(*s));
}
```
`vs_vdp2_reset` must zero `cram[2048]` (and later the latched tile config).

**Window predicate** (`src/scsp.c` lines 254-258 or `src/scu.c` lines 76-80):
```c
int vs_scsp_in_window(uint32_t address)
{
    return address - VS_SCSP_RAM_BASE < VS_SCSP_RAM_BYTES ||
           address - VS_SCSP_REG_BASE < VS_SCSP_REG_BYTES;
}
```

**Width/alignment + typed refusal ordering** (`src/scsp.c` lines 265-283):
```c
static vs_guest_fault_kind scsp_classify(const vs_scsp *s, uint32_t address, size_t size,
                                         int write, uint16_t word)
{
    ...
    if ((size == 2U || size == 4U) && (address & (uint32_t)(size - 1U))) return VS_GUEST_FAULT_DATA_ALIGNMENT;
    if (!vs_scsp_in_window(address)) return VS_GUEST_FAULT_DATA_RANGE;
    if (size != 2U) return VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH;
    ...
}
```
`src/scu.c` lines 82-99 show the simpler four-register shape; copy the
"validate before any mutation" comment and typed-return style for `CRAM_ACCESS_WIDTH`
and `CRAM_UNSUPPORTED`.

**Pure write/read seam** (`src/scsp.c` lines 300-348):
```c
vs_guest_fault_kind vs_scsp_write16(vs_scsp *s, uint32_t address, size_t size, uint32_t value,
                                    uint32_t *fault_address)
{
    const vs_guest_fault_kind kind = scsp_classify(s, address, size, 1, word);
    if (kind != VS_GUEST_FAULT_NONE) return scsp_refuse(fault_address, address, kind);
    ...
}
```
For CRAM: `vs_vdp2_cram_write` applies `if (index < 1024) cram[index + 1024] = value;`
then `cram[index] = value;` per half-word (research "Mirror semantics"). Reads return
`cram[index]`. Add pure `vs_vdp2_cram_decode` (CC/B/G/R) and `vs_vdp2_palette_index`
(`palette * 16 + dot`) here — **no exact analog**; the bitmap path in
`src/core.c:382-407` is the nearest pixel-format precedent (bit 15 clear, big-endian words).

---

### `src/core.c` (integration, modified)

**Analog:** itself — extend existing predicates and branches; gate every new branch on
`is_tile_profile`, not `is_sh2_profile`.

**Predicates** (lines 105-132):
```c
static int is_audio_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_AUDIO;
}

/* Profile 6 is provisional and built on profile 4: every graphics path, no audio. */
static int is_sh2_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2;
}

static int is_graphics_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_GRAPHICS || is_audio_profile(profile_id) ||
           is_sh2_profile(profile_id);
}
```
Extend `is_sh2_profile` to include 7 (inheritance: raster/interrupts/CPU/graphics) and add
a separate `is_tile_profile` (CRAM gate). `profile_exists` (128-132) inherits via
`is_direct_load_profile`.

**Struct field** (lines 34-89; add `vs_vdp2 vdp2;` beside `vs_scsp scsp; vs_scu scu;`):
```c
    vs_scsp scsp;
    vs_scu scu;
};
```
Also add `#include "vdp2.h"` at the top (lines 1-4).

**Profile name/machine ternaries** (lines 559-569) — add the profile-7 branch:
```c
    } else if (is_direct_load_profile(profile_id)) {
        out_info->name = profile_id == VS_PROFILE_DIRECT_LOAD ? "direct-load-sh2-tracer" :
            is_sh2_profile(profile_id) ? "direct-load-sh2-provisional" :
            is_audio_profile(profile_id) ? "direct-load-scsp-audio" : "direct-load-vdp1-graphics";
```

**Reset/zeroing seam** (lines 425-482) — zero CRAM inside `clear_execution_state`, mirroring:
```c
    (void)memset(instance->vdp2_vram, 0, sizeof(instance->vdp2_vram));
    (void)memset(instance->vdp2_registers, 0, sizeof(instance->vdp2_registers));
    ...
    if (is_audio_profile(instance->profile_id)) vs_scsp_reset(&instance->scsp);
    if (is_sh2_profile(instance->profile_id)) { vs_scu_reset(&instance->scu); ... }
```
Add `if (is_tile_profile(...)) vs_vdp2_reset(&instance->vdp2);` (or an unconditional zero).

**Window helpers** (lines 933-963):
```c
static int window_valid(uint32_t address, size_t size, uint32_t base, size_t capacity)
{
    return address >= base && (uint64_t)address - base <= capacity &&
           size <= capacity - (size_t)(address - base);
}

static int vdp2_vram_offset(uint32_t address, size_t size, size_t *out_offset)
{
    static const uint32_t bases[] = {UINT32_C(0x05e00000), UINT32_C(0x25e00000)};
    ...
}
```
Add `vdp2_cram_offset` with bases `{0x05F00000, 0x25F00000}` and capacity `0x1000`.

**Register admission** (lines 965-1001) — untouched in Phase 28 except adding nothing new;
Phase 29 adds PNCN0/PLSZ/MPABN0/CRAOFA. Keep the fall-through style:
```c
    case 0x018U: /* fall through */
    case 0x01aU: /* CYCB0L/U: writable for profile 6 only (see VDP2_P6_CYCB0L) */
        if (!is_sh2_profile(m->profile_id)) return 0;
        *out_mask = UINT16_C(0xffff); return 1;
```

**Guest access seam** — device branches in `write_guest_data` (lines 1438-1454) and
`vs_core_read` (lines 1582-1607):
```c
        if (is_sh2_profile(instance->profile_id) && vs_scu_in_window(address)) {
            uint32_t fault_address;
            const vs_guest_fault_kind kind =
                vs_scu_write(&instance->scu, address, size, value, &fault_address);
            if (kind == VS_GUEST_FAULT_NONE) return 1;
            set_data_fault(instance, kind, fault_address);
            return 0;
        }
```
Copy this shape for `is_tile_profile && vs_vdp2_cram_in_window(address)` on both the
store and load paths. Note `vdp2_access_pointer` (lines 1003-1035) already rejects
non-2/4 sizes and misalignment but returns no typed fault, so the CRAM branch must call
`set_data_fault` itself.

**Passive-write enum** (lines 1351-1360) — add `CORE_PASSIVE_WRITE_CRAM` and a CRAM case in
`prepare_passive_guest_write` (1365-1414) / `commit_passive_guest_write` (1416-1431):
```c
typedef enum {
    CORE_PASSIVE_WRITE_BYTES,
    CORE_PASSIVE_WRITE_VDP2_REGISTERS
} core_passive_write_kind;
```

**Interrupt eligibility literal** (lines 1717-1726) — replace the literal with the predicate:
```c
    if (instance == NULL || cpu == NULL || instance->profile_id != VS_PROFILE_DIRECT_LOAD_SH2 ||
```

---

### `CMakeLists.txt` (build config, modified)

**Library source list** (line 29):
```cmake
add_library(virtuasaturn STATIC src/core.c src/scsp.c src/scu.c src/sh2.c src/sh2_decode.c)
```
Add `src/vdp2.c`.

**Public-API test registration, linked to the library** (lines 384-388 / 691-694):
```cmake
    add_executable(audio_access_contract_tests tests/audio_access_contract.c)
    target_link_libraries(audio_access_contract_tests PRIVATE virtuasaturn)
    add_test(NAME audio_access_contract COMMAND audio_access_contract_tests)
    set_tests_properties(audio_access_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "audio_access_contract: PASS")

    add_executable(profile6_contract tests/profile6_contract.c)
    target_link_libraries(profile6_contract PRIVATE virtuasaturn)
    add_test(NAME profile6_contract COMMAND profile6_contract)
    set_tests_properties(profile6_contract PROPERTIES TIMEOUT 10)
```
Register `tile_profile_cram_contract` inside `if(BUILD_TESTING)` with **no** `if(UNIX)` or
`if(TARGET virtuasaturn-sh2-run)` guard, above the final sanitizer block (lines 778-783).
The v1.5 guards at lines 71-75 and 719-740 stay exactly as they are (WARNING-1 mitigation).

---

### `scripts/check.py` (gate config, modified)

**REQUIRED / HEADLESS literals** (lines 21-61) — add the new name to both, never NATIVE:
```python
REQUIRED.update({"profile6_contract","cpu_classification_sweep","sh2_decode_oracle","sh2_kernel_incomplete_control",
          "sh2_kernel_oracle","sh2_noncontrol_contract","profile6_runner_contract","profile6_guest_proof",
          "scu_raster_contract","profile6_interrupt_guest","profile6_mutant_contract"})
...
HEADLESS={"headless_interaction_record", ... "profile6_interrupt_guest","profile6_mutant_contract"}
```

**Identity file list** (lines 437-467) — add `src/vdp2.c`, `src/vdp2.h`, `docs/tile-profile.md`
and `tests/tile_profile_cram_contract.c` (the latter also auto-globs via line 468):
```python
        files=["CMakeLists.txt","cmake/VirtuaSaturnConfig.cmake.in","src/core.c","src/scsp.c",
               "src/scsp.h","src/sh2.c","src/sh2.h","src/sh2_decode.c","src/sh2_decode.h",
               "src/scu.c","src/scu.h","src/headless.c",
               "include/virtuasaturn/core.h","scripts/check.sh","scripts/check.py", ...
```

---

### `tests/tile_profile_cram_contract.c` (new, public API)

**Analogs:** `tests/audio_access_contract.c` (public-API header + fault table + main TAP loop)
and `tests/graphics_profile_contract.c` (metadata/query refusal controls).

**Header comment + CHECK macro** (`audio_access_contract.c` lines 1-18):
```c
/* Public-API contract for profile-5 SCSP access: ... Links only the public library;
 * guest programs are hand-encoded opcode streams ... */
#include "virtuasaturn/core.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr,"audio_access_contract:%d: %s\n",__LINE__,#c); return 0; } } while (0)
```

**Pinned fault ordinals** (`audio_access_contract.c` lines 132-141) — assert 21/22:
```c
/* Appended after GRAPHICS_LIMIT; values are pinned literally. */
static int check_fault_ordinals(void)
{
    CHECK(VS_GUEST_FAULT_GRAPHICS_LIMIT == 12);
    CHECK(VS_GUEST_FAULT_AUDIO_ACCESS_WIDTH == 13);
    ...
}
```

**Fault-table rows** (`audio_access_contract.c` lines 297-342) — the exact shape for
byte-width and misaligned CRAM rows:
```c
    static const fault_row rows[] = {
        /* 1: misaligned for its width, any state */
        ROW(PRE_NONE, STORE, W_WORD, RAM + 1U, 0x1234, DATA_ALIGNMENT),
        ...
        /* 3: byte or aligned long inside a window, any state */
        ROW(PRE_NONE, STORE, W_BYTE, RAM, 0x12, AUDIO_ACCESS_WIDTH),
```

**Metadata + refusal controls** (`graphics_profile_contract.c` lines 28-84) — literal field
checks, then output-unchanged refusal and NULL-pointer precedence:
```c
    memset(&info,0xa5,sizeof info); memcpy(&before,&info,sizeof info);
    for (int id=1;id<=3;++id) {
        CHECK(vs_graphics_profile_get((vs_profile_id)id,&info)==VS_UNSUPPORTED);
        CHECK(memcmp(&info,&before,sizeof info)==0);
    }
    CHECK(vs_graphics_profile_get((vs_profile_id)99,NULL)==VS_INVALID_ARGUMENT);
```
Apply to profiles 1-6 and unknown ids for `vs_vdp2_tile_profile_get`.

**Main TAP loop** (`audio_access_contract.c` tail):
```c
int main(void)
{
    static const check_case cases[] = { {"fault_ordinals", check_fault_ordinals}, ... };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;
    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    if (passed) puts("audio_access_contract: PASS");
    return passed ? 0 : 1;
}
```

CRAM read-back must be proven through a guest store to WorkRAM or a CRAM host-read branch:
`vs_instance_read_memory` does not route VDP2 windows (verified `src/core.c:1534-1555`).

---

### `tests/profile6_contract.c` (deliberate update)

**Analog:** itself.

**Unknown-id list** (lines 82-105) — change 7 to 8 (7 is now supported):
```c
static int p6_unknown_ids(void)
{
    const vs_profile_id ids[] = {(vs_profile_id)7, (vs_profile_id)99};
```
Add positive profile-7 assertions (name/machine/query) using the metadata style at lines 28-80;
keep every profile-6 assertion byte-identical.

---

### `tests/qualification_evidence_contract.py` (WARNING-2 negative controls)

**Analog:** `Profile6PublicEvidence` (lines 1344-1396).

**Class shape** — independent literal record, `code()` helper, valid-record test, per-field
mutation controls, shape/identity controls:
```python
class Profile6PublicEvidence(unittest.TestCase):
    """Synthetic validator controls for the relocated profile-6 observation ..."""
    identities={"header_sha256":"1"*64,"archive_sha256":"2"*64}
    valid=dict(schema_version=1,component="profile6-public-state",status="pass", ...)

    def record(self):
        return copy.deepcopy(self.valid)

    def code(self,record,identities=None):
        with self.assertRaises(ValueError) as caught:
            installed.validate_profile6_public(record,self.identities if identities is None else identities)
        return str(caught.exception)
```
Add `class Profile6InterruptState(unittest.TestCase)` mirroring this, driving
`installed.validate_profile6_interrupt_state` (validator at `tests/installed_consumer.py:117-129`).
Its 11 expected keys: `schema_version, component, status, accepted_hblank, handler_count,
last_line, last_tick_in_line, sleep_ticks, expected_sleep_ticks, wake_tick, ticks`. Mutate every
key by +1 and expect `evidence_profile6_interrupt_state_<key>`; missing/extra -> `_shape`;
bool/float -> the key code; bad identities -> `_identity`.

**Count invariant** (line 856) — update with the new HEADLESS entry:
```python
        self.assertEqual(len(HEADLESS),46)
```

---

### `tests/installed_consumer.py` (optional identity binding)

**Analog:** `source_identities` (lines 353-367):
```python
def source_identities(build):
    names = [name for name in COPY_MANIFEST if name not in GENERATED]
    names += ["CMakeLists.txt", "cmake/VirtuaSaturnConfig.cmake.in",
              ...
              "scripts/check.py", "include/virtuasaturn/core.h", "src/core.c",
              "src/scsp.c", "src/scsp.h",
              "src/sh2.c", "src/sh2.h", "src/sh2_decode.c", "src/sh2_decode.h",
```
Add `"src/vdp2.c", "src/vdp2.h"` (not in `COPY_MANIFEST`, so the copy payload is unchanged).

---

### `README.md` (docs count prose)

**Analog:** line 22-23:
```markdown
On the observed development host, run the headless check, which builds with
AppKit OFF and runs the 46 tests that launch no native program:
```
Update the literal to match `len(HEADLESS)` after the new test.

---

### `docs/qualification.md` (docs count paragraph)

**Analog:** Phase 27 delta section (lines 1960-1988), especially:
```markdown
The headless allowlist now has 46 entries and the native set still has 7. ...
The gate literals were updated together: `scripts/check.py` names both tests in
`REQUIRED` and `HEADLESS` (never `NATIVE`), the qualification invariant asserts
`len(HEADLESS) == 46`, and the README prose counts 46 tests.
```
Add a Phase 28 delta subsection in the same style: record the research-gate pinned values
(with page/section citations and `[S]/[I]` labels), the profile-7/CRAM behavior, the
WARNING-2 closure and WARNING-1 open mitigation, and the updated counts.

---

### `docs/tile-profile.md` (new doc)

**Analog:** `docs/graphics-profile.md` (lines 1-15 opening; 111-124 vector table;
143-161 finite-model table). Structure to copy:
```markdown
# Direct-load graphics profile

Profile 4 (`VS_PROFILE_DIRECT_LOAD_GRAPHICS`), named
`direct-load-vdp1-graphics`, is a synthetic, firmware-free model. ...
`vs_graphics_profile_get` copies typed stage, ordering, register and memory
policies plus the exact bounds below. ...
```
Record: profile-7 identity, tile capability fields, the pinned cycle tuple
(CYCA0L `04EF`, CYCA0U `FFFF`, CYCB0L/U `FFFF`; 44EF explicitly wrong), PNT form
(`PNCN0 0x8000`), CRAM window/mirror/decode, and a labelled `[S]/[I]` citation table.
Do not reproduce long manual passages — cite printed page/section only.

---

### Eight white-box tests (mechanical include addition)

**Analog:** each file's own include block; all include the same five sources in this order.

| File | Include lines |
|---|---|
| `tests/execution_overflow.c` | 1-5 |
| `tests/scu_raster_contract.c` | 4-8 |
| `tests/cpu_classify_sweep.c` | 12-16 |
| `tests/smpc_contract.c` | 1-5 |
| `tests/audio_fault_contract.c` | 10-14 |
| `tests/sh2_noncontrol_contract.c` | 4-8 |
| `tests/kernel_runner.c` | 25-29 |
| `tests/graphics_work_overflow.c` | 1-5 |

Current block (`tests/scu_raster_contract.c` lines 4-8):
```c
#include "../src/core.c"
#include "../src/scu.c"
#include "../src/scsp.c"
#include "../src/sh2_decode.c"
#include "../src/sh2.c"
```
Add `#include "../src/vdp2.c"` (before `scu.c` or after `core.c`; `core.c` will include
`vdp2.h`, whose guard makes order safe). Missing this is a link break that only appears at
build time.

## Shared Patterns

### Typed fault + no state change
**Source:** `src/scsp.c:17-22,265-283` and `src/scu.c:82-141`
**Apply to:** `src/vdp2.c` CRAM write/read, `src/core.c` CRAM branches.
```c
static vs_guest_fault_kind scsp_refuse(uint32_t *fault_address, uint32_t address,
                                       vs_guest_fault_kind kind)
{
    *fault_address = address;
    return kind;
}
```

### Prepare-then-commit (no partial write)
**Source:** `src/core.c:1365-1431`
**Apply to:** the CRAM passive-write path.
```c
/* Prepare a side-effect-free RAM, VRAM, or admitted VDP2-register write. Both
 * ordinary guest stores and exception-frame preflight use this policy so a
 * frame cannot pass an address/value check that a normal store would refuse. */
static int prepare_passive_guest_write(...)
```

### Query refusal order
**Source:** `src/core.c:609-612` and `655-658`
**Apply to:** `vs_vdp2_tile_profile_get` — NULL output -> `VS_INVALID_ARGUMENT`;
wrong profile -> `VS_UNSUPPORTED`; output unchanged on refusal.
```c
vs_status vs_graphics_profile_get(vs_profile_id profile_id, vs_graphics_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (!is_graphics_profile(profile_id)) return VS_UNSUPPORTED;
```

### Window span validation
**Source:** `src/core.c:933-937`
**Apply to:** `vdp2_cram_offset` (both bases, capacity `0x1000`).
```c
static int window_valid(uint32_t address, size_t size, uint32_t base, size_t capacity)
{
    return address >= base && (uint64_t)address - base <= capacity &&
           size <= capacity - (size_t)(address - base);
}
```

### Private-seam linkage
**Source:** `src/scsp.h:1-10`, `src/scu.h:1-10`
**Apply to:** `src/vdp2.h` — not installed, `vs_vdp2_` prefix on external symbols,
`vdp2_` prefix on file-scope statics.

### Append-only enums and one-way names
**Source:** `include/virtuasaturn/core.h:125-135`, `159-169`; `src/core.c:559-562`
**Apply to:** fault kinds 21-22, `VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7`,
`direct-load-sh2-tile-provisional`.

## No Analog Found

| File | Role | Data Flow | Reason |
|---|---|---|---|
| `src/vdp2.c` CRAM decode / palette index helpers | utility (pure) | transform | No existing palette/CRAM decode; nearest precedent is the RGB555 bitmap path at `src/core.c:382-407`. Use RESEARCH.md "CRAM" and "Cell decode" rows. |

## Metadata

**Analog search scope:** `src/`, `include/`, `tests/`, `docs/`, `scripts/`, `CMakeLists.txt`
**Files scanned:** 20+ (core.h, core.c, scsp.c/.h, scu.c/.h, 4 test C files, 3 Python tests,
CMakeLists.txt, check.py, README.md, qualification.md, graphics-profile.md)
**Tracked-source check:** all analog paths verified with `git ls-files`
**Pattern extraction date:** 2026-12-09
