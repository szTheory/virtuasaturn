# Phase 38: Research gate, contract truth-up and profile 9 identity - Pattern Map

**Mapped:** 2026-12-10
**Files analyzed:** 13 (11 modified, 2 new) + 4 read-only anchors
**Analogs found:** 13 / 13

Every analog path below is git-tracked source. `git ls-files -- <path>` was checked
for each file named here; none is a gitignored install/runtime mirror.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `.planning/phases/38-.../38-GATE.md` | gate record / planning doc | static fact table (no runtime) | `.planning/milestones/v1.7-phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-GATE.md` | exact |
| `include/virtuasaturn/core.h` | public header / API contract | request-response (declarations) | its own profile-8 blocks (`:216-233`, `:439-489`) | exact |
| `src/core.c` | core implementation | request-response (query) | its own profile-8 seams (`:119-140`, `:706-733`, `:980-1019`) | exact |
| `tests/command_profile_contract.c` | test (C unit) | request-response + transform (digest) | `tests/sprite_profile_contract.c` | exact |
| `tests/profile6_contract.c` | test (C unit) | request-response (refusal) | its own `p6_unknown_ids` (`:82-105`) | exact |
| `tests/qualification_evidence_contract.py` | test (Python static/doc) | transform (text assertions) | its own `HeadlessGate` + `test_phase21_...` (`:864-884`, `:1755-1789`) | exact |
| `tests/process_brakes_contract.py` | test (Python static/doc) | transform (text assertions) | its own `check_phase_evidence` api-contract assertions (`:62-66`) | exact |
| `scripts/check.py` | config / harness selection | batch (literal sets) | its own `REQUIRED`/`HEADLESS` (`:21-74`) | exact |
| `CMakeLists.txt` | build config | event-driven (test registration) | `sprite_profile_contract` block (`:786-793`), `original_graphics_game_contract` (`:478-485`) | exact |
| `README.md` | doc | static literal | its own line 23 (Phase 34 count pattern) | exact |
| `docs/qualification.md` | doc | static narrative | Phase 33/34/35 delta sections (`:2413-2510`) | exact |
| `docs/api-contract.md` | doc (contract table) | static table row | `vs_vdp1_sprite_profile_get` row (`:32`) and `vs_instance_create` row (`:19`) | exact |
| `docs/graphics-profile.md` | doc (profile contract) | static table | "Profile-8 call sites" table (`:378-397`) | exact |

### Read-only anchors (do not modify)

| File | Why it is an anchor |
|------|---------------------|
| `tests/sprite_profile_contract.c` | Preservation digest `0x13d34bad` over profiles 1-7 (`:1763-1767`, `:1843`) must stay byte-identical. |
| `src/headless.c` | `--frame` profile usage stays `5|6|7`; profile-9 admission is Phase 42 (QUAL-04). Only the doc (`docs/qualification.md:2416`) changes. |
| `tests/original_graphics_game_runner.py` | Child deadline `deadline=10` (`:156`, `:205`) is a fixed bound; BND-03 never edits it. |
| `tests/original_graphics_game_contract.c` | BND-03 measures scheduling, not this file's content. |

## Pattern Assignments

### `.planning/phases/38-.../38-GATE.md` (gate record, static fact table)

**Analog:** `.planning/milestones/v1.7-phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-GATE.md`

**Header pattern** (analog lines 1-13):
```markdown
# Phase 34 Research Gate — Frozen Record

**Run ID:** `gate-34-7f3a9c2b1d4e`
**Frozen commit SHA:** `861a82c2c685360f1f58c2a8e23cee86be718c30`
**Date:** 2026-12-10
**Status:** FROZEN

This record freezes the seven indexed-sprite gate items before any oracle,
requirement or implementation contract is fixed. ... Each row carries its primary-source citation
`[S]`, repo observation `[O]`, or inference/model-policy label `[I]`.
```

**Fact-table pattern** (analog lines 15-27) — the shape to copy verbatim:
```markdown
| # | Gate item | Frozen value | Label / citation |
|---|-----------|--------------|------------------|
| 1 | Surface encoding | The drawing surface holds the raw 16-bit colour-bank word; composition decodes it through CRAM to RGB555 | [S] VDP1 `p02_11`, `p06_40`; VDP2 `p09_10`, `p10_10`. [O] profiles 1–7 surface is RGB555 (`docs/graphics-profile.md:46-50`) |
```

**Boundary pattern** (analog lines 29-35):
```markdown
## Boundary — cannot be verified headlessly

Exact VDP1/VDP2 bus and scanout timing, the physical CRAM read point, ... are not observable in this
repository's headless evidence. No item above claims them.
```

**Phase-38 adaptations (required by CONTEXT.md and RESEARCH.md):**
- Header gains `**Status:** FROZEN` plus the re-read date; add an explicit statement that the five key manual pages were re-read this phase (AGENTS.md recheck rule).
- Table needs four label columns, not three: **value**, **label** (`[S]`/`[O]`/`[I]`/`[U]`), **exact page/table reference**, and a **"what would falsify it"** column (RESEARCH Pitfall 6).
- Bounds that are project policy must say "model policy" in the label cell, not just `[I]`: the 4,096 fetched-word cap, `CMDLINK` max `0x7FFE0` (derived from `0x80000` VRAM / `0x20` alignment — RESEARCH Pitfall 7 / A6).
- Add the required out-of-scope rows with named blockers: 8bpp (blocker: sprite-to-CRAM mapping `[U]`), call/return (blocker: return-target storage `[U]`). The analog's "Boundary" section is the template for this.
- Do **not** write it as narrative; the gate exit condition fails without value + label + reference per row.

---

### `include/virtuasaturn/core.h` (public header, request-response)

**Analog:** the same file's profile-8 additions.

**Enum-append pattern** (lines 216-233):
```c
typedef enum {
    VS_PROFILE_DIRECT_DIAGNOSTIC = 1,
    ...
    VS_PROFILE_DIRECT_LOAD_SH2 = 6,
    VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7,
    /* Provisional: built on profile 7; adds 4bpp indexed colour-bank sprites.
     * Hardware timing is unavailable and the hardware is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8
} vs_profile_id;
```
Append after line 232, with a trailing comma on 8 and a matching comment block:
```c
    /* Provisional: built on profile 8; adds the VDP1 command-record control seam
     * and per-sprite priority. Hardware timing is unavailable and the hardware
     * is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9
```

**Info-struct + query-declaration pattern** (lines 439-489) — the exact template for
`vs_vdp1_command_profile_info` + `vs_vdp1_command_profile_get`:
```c
typedef struct {
    uint32_t indexed_mode_available;     /* 1 */
    ...
    vs_vdp1_surface_encoding surface_encoding;       /* INDEXED_BANK_WORD */
    ...
    uint32_t unavailable_features;       /* see VS_VDP1_SPRITE_UNAVAILABLE_* */
    uint32_t hardware_timing_qualified;  /* 0 */
    uint32_t time_model_version;         /* VS_TIME_MODEL_VERSION */
} vs_vdp1_sprite_profile_info;

/* Profile 8 only: the required pointer precedes the profile check and output is
 * unchanged on refusal. */
vs_status vs_vdp1_sprite_profile_get(vs_profile_id profile_id,
                                     vs_vdp1_sprite_profile_info *out_info);
```
Copy the style: flat `uint32_t` fields with a trailing value comment per field, enum-typed
sub-policies where one exists, `unavailable_features` + `hardware_timing_qualified` +
`time_model_version` as the last three fields, and a one-line doc comment naming the
profile gate and refusal contract.

**Truth-up comment fixes (BND-02, comments only):**
- `:95-97` "Copied architectural view of the profile-6 master SH-2" → profiles 6-9.
- `:285-287` "Profiles 6 and 7: the synthetic raster policy..." → profiles 6-9 (raster is inherited).
- `:325-326` "Profiles 6 and 7; required pointers precede the profile check" → profiles 6-9.
- `:435-436` "Profile 7 only" for `vs_vdp2_tile_profile_get` → profiles 7-9 (predicate already admits 8; RESEARCH Pitfall 3).
- `:553-556` "Profiles 6 and 7: copies the master CPU's architectural state" → profiles 6-9.
- `:571-575` "Direct-load profiles 3, 4, 5 and provisional profile 6" → 3-9.
- `:622-631` "Copies the latest completed profile-3, 4 or 5 frame" → profiles 3-9.
- Leave `:486-489` "Profile 8 only" **unchanged** — the sprite query stays exact-equality 8.

---

### `src/core.c` (core implementation, request-response query)

**Analog:** the same file's profile-8 seams.

**Predicate-extension pattern** (lines 119-140):
```c
static int is_sh2_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2 ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_TILE ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED;
}
...
static int is_indexed_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED;
}
```
Add `|| profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY;` to all three. Do not
add a new predicate per call site. `is_graphics_profile`, `is_direct_load_profile`,
`profile_exists` (`:142-158`) then admit 9 automatically.

**Name/machine switch pattern** (lines 706-733):
```c
    } else if (is_direct_load_profile(profile_id)) {
        out_info->name = profile_id == VS_PROFILE_DIRECT_LOAD ? "direct-load-sh2-tracer" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ? "direct-load-sh2-indexed-provisional" :
            is_tile_profile(profile_id) ? "direct-load-sh2-tile-provisional" :
            is_sh2_profile(profile_id) ? "direct-load-sh2-provisional" :
            is_audio_profile(profile_id) ? "direct-load-scsp-audio" : "direct-load-vdp1-graphics";
        out_info->machine = profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ?
            "Sega Saturn target; provisional master SH-2 profile built on profile 7; graphics, no audio; "
            ...
```
Insert the exact-equality 9 branch **before** the profile-8 branch in both chains
(name first: `profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY ? "direct-load-sh2-command-priority-provisional" :`).
Order matters: the exact-equality branch must precede `is_tile_profile`/`is_sh2_profile`
or the new name is shadowed.

**Query implementation pattern** (lines 980-1019):
```c
/* Profile 8 indexed-sprite capability: the pinned contract frozen in 34-GATE.md
 * and recorded in 34-RESEARCH.md. ... */
vs_status vs_vdp1_sprite_profile_get(vs_profile_id profile_id,
                                     vs_vdp1_sprite_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (profile_id != VS_PROFILE_DIRECT_LOAD_SH2_INDEXED) return VS_UNSUPPORTED;
    *out_info = (vs_vdp1_sprite_profile_info){
        .indexed_mode_available = 1,
        ...
        .time_model_version = VS_TIME_MODEL_VERSION
    };
    return VS_OK;
}
```
Copy this exactly for `vs_vdp1_command_profile_get`: required pointer first
(`VS_INVALID_ARGUMENT`), then **exact equality to 9** (`VS_UNSUPPORTED`), then a
designated-initializer assignment, then `VS_OK`. The assignment must come after both
checks so caller storage is untouched on refusal. **Do not** gate it on
`is_indexed_profile` — that would admit profile 9 to the sprite query semantics.

**Do not change** line 987 (`profile_id != VS_PROFILE_DIRECT_LOAD_SH2_INDEXED`) — the
locked "sprite query stays profile-8-only" decision (RESEARCH A5).

**Naming/placement:** put the new query next to `vs_vdp1_sprite_profile_get` (after
`:1019`), with a comment naming `38-GATE.md` as the frozen source, mirroring the
profile-8 comment's reference to `34-GATE.md`.

---

### `tests/command_profile_contract.c` (new C test, request-response + digest)

**Primary analog:** `tests/sprite_profile_contract.c`
**Secondary analog:** `tests/profile6_contract.c` (refusal-sentinel style)

**File header + harness pattern** (`sprite_profile_contract.c:1-18`):
```c
/* Public-API contract for provisional profile 8
 * (direct-load-sh2-indexed-provisional): the indexed-sprite capability query,
 * the public identity and profile-7 inheritance, a preservation digest over
 * profiles 1-7, and the profile-8 indexed draw contract. ... It
 * asserts every pinned field against the frozen gate record (34-GATE.md) and
 * the literal values in 34-RESEARCH.md. */
#include "virtuasaturn/core.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "sprite_profile_contract:%d: %s\n", __LINE__, #c); return 0; } } while (0)
```
Replace the prefix string with `command_profile_contract` and the header comment with
the profile-9 description. Keep `#include "virtuasaturn/core.h"` only — the new test is
public-API only and does not need `../src/vdp2.h`.

**Pinned-value query test pattern** (`sprite_profile_contract.c:1606-1659`):
```c
static int check_query_contract(void)
{
    vs_vdp1_sprite_profile_info info, before;

    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED == 8);
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &info) == VS_OK);
    CHECK(info.indexed_mode_available == 1);
    ...
    CHECK(info.time_model_version == VS_TIME_MODEL_VERSION);

    /* Required pointer first, then the profile check; output unchanged on refusal. */
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, NULL) ==
          VS_INVALID_ARGUMENT);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_sprite_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_TILE, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);

    memset(&info, 0xa5, sizeof info);
    memcpy(&before, &info, sizeof info);
    CHECK(vs_vdp1_sprite_profile_get((vs_profile_id)99, &info) == VS_UNSUPPORTED);
    CHECK(memcmp(&info, &before, sizeof info) == 0);
    return 1;
}
```
Replicate for the command query: assert enum `== 9`, every gate-pinned literal, NULL →
`VS_INVALID_ARGUMENT`, profile 8 and `99` → `VS_UNSUPPORTED`, sentinel `0xa5` +
`memcmp` unchanged on both refusals.

**Identity test pattern** (`sprite_profile_contract.c:1664-1733`):
```c
static int check_identity(void)
{
    ...
    CHECK(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED == 8);
    CHECK(vs_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &p8) == VS_OK);
    CHECK(p8.name != NULL && strcmp(p8.name, "direct-load-sh2-indexed-provisional") == 0);
    CHECK(p8.machine != NULL && strstr(p8.machine, "built on profile 7") != NULL);
    CHECK(!p8.retail_ipl_available && !p8.firmware_boot_available && !p8.disc_boot_available);

    CHECK(vs_vdp2_tile_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &tile) == VS_OK);
    ...
    CHECK(vs_raster_profile_get(VS_PROFILE_DIRECT_LOAD_SH2_INDEXED, &raster) == VS_OK);
    ...
```
For profile 9: exact name `strcmp`, `strstr(machine, "built on profile 8")`, then prove
inheritance by asserting `vs_vdp2_tile_profile_get(9, …) == VS_OK`,
`vs_raster_profile_get(9, …) == VS_OK`, `vs_graphics_profile_get(9, …)` interrupts
available, `vs_video_capability(9, …)` RGB555 320x224, and `vs_instance_create(9, …)`
succeeds. Also assert `vs_vdp1_sprite_profile_get(9, &info) == VS_UNSUPPORTED` — this is
the locked "sprite query stays profile-8-only" check.

**Preservation-digest pattern** (`sprite_profile_contract.c:1736-1846`) — copy
`digest_append`/`digest_text`/`digest_scalar`/`preservation_digest`/`check_preservation_digest`
verbatim and keep `CHECK(first == UINT32_C(0x13d34bad));`. The profiles array must remain
`{1,2,3,4,5,6,7}` — **do not add 8 or 9** (locked decision; RESEARCH anti-pattern 3).

**Runner pattern** (`sprite_profile_contract.c:1848-1899`):
```c
typedef struct { const char *name; int (*run)(void); } check_case;

int main(void)
{
    static const check_case cases[] = {
        {"query_contract", check_query_contract},
        {"identity", check_identity},
        {"preservation_digest", check_preservation_digest},
        ...
    };
    const size_t count = sizeof cases / sizeof cases[0];
    int passed = 1;

    printf("1..%zu\n", count);
    for (size_t i = 0; i < count; ++i) {
        const int ok = cases[i].run();
        printf("%sok %zu - %s\n", ok ? "" : "not ", i + 1, cases[i].name);
        passed = passed && ok;
    }
    if (passed) puts("sprite_profile_contract: PASS");
    return passed ? 0 : 1;
}
```
Keep the TAP-ish output and the exact `command_profile_contract: PASS` final line — the
CMake `PASS_REGULAR_EXPRESSION` depends on it.

**Unknown-id sentinel pattern** (`profile6_contract.c:82-105`) — the style for the
unknown-profile checks if the new test needs the multi-query sweep:
```c
static int p6_unknown_ids(void)
{
    const vs_profile_id ids[] = {(vs_profile_id)9, (vs_profile_id)99};
    for (size_t i = 0; i < sizeof ids / sizeof ids[0]; ++i) {
        ...
        memset(&info, 0xa5, sizeof info); memcpy(&info_sentinel, &info, sizeof info);
        CHECK(vs_profile_get(ids[i], &info) == VS_UNSUPPORTED && memcmp(&info, &info_sentinel, sizeof info) == 0);
        ...
    }
    return 1;
}
```
Use `10` (not `9`) for the first id in any new test — 9 is now a real profile.

---

### `tests/profile6_contract.c` (modified test literal, request-response refusal)

**Analog:** itself, `p6_unknown_ids` at lines 82-105.

**Edit pattern** (line 84):
```c
    const vs_profile_id ids[] = {(vs_profile_id)9, (vs_profile_id)99};
```
becomes
```c
    const vs_profile_id ids[] = {(vs_profile_id)10, (vs_profile_id)99};
```
`99` stays. This must land in the same change as the enum append or
`vs_profile_get(9, …)` returns `VS_OK` and the test fails (RESEARCH Pitfall 2). Grep all
tests for `(vs_profile_id)9` before committing.

---

### `tests/qualification_evidence_contract.py` (modified Python static/doc test)

**Analog:** its own `HeadlessGate.test_invariants_on_the_real_sets` (`:872-884`) and
`test_phase21_vectors_and_public_evidence_keep_the_hardware_boundary` (`:1755-1789`).

**Count assertion pattern** (lines 872-884):
```python
    def test_invariants_on_the_real_sets(self):
        self.assertEqual(len(HEADLESS),61)
        self.assertTrue({"sanitizer_halt_contract","appkit_audio_runner_self_test","profile6_runner_contract",
                         "profile6_guest_proof","scu_raster_contract","profile6_interrupt_guest",
                         "profile6_mutant_contract","indexed_mutant_contract"}<=HEADLESS)
        self.assertTrue(HEADLESS.isdisjoint(NATIVE))
        self.assertEqual(set(HEADLESS)|set(NATIVE),set(REQUIRED))
        check_selection_sets(REQUIRED,HEADLESS,NATIVE)
        source=ast.parse(inspect.getsource(check))
        values=[n.value for n in source.body if isinstance(n,ast.Assign) and
                any(isinstance(t,ast.Name) and t.id=="HEADLESS" for t in n.targets)]
        self.assertEqual(len(values),1)
        self.assertIsInstance(values[0],ast.Set,"HEADLESS must be a literal, never derived from REQUIRED")
```
Change `61` to `62` and add `"command_profile_contract"` to the required-subset tuple only
if it is a Phase-38 must-have (it is). Keep the literal-set assertion untouched.

**Doc/static-text assertion pattern** (lines 1755-1789) — the template for the new
`test_gate_record_facts` / `test_contract_truth_up` / `test_same_cycle_ordering_doc`
methods:
```python
        documents = sorted(phase.glob("*.md")) + [installed.ROOT / "docs/api-contract.md"]
        for path in documents:
            with self.subTest(path=path.relative_to(installed.ROOT)):
                self.assertEqual(phase21_unsupported_hardware_claims(path.read_text(encoding="utf-8")), [])

        required_labels = {
            phase / "21-RESEARCH.md": "The manual specifies instruction semantics, not observed Saturn behavior.",
            ...
            installed.ROOT / "docs/api-contract.md": "These are software-model rules, not Saturn timing or hardware observations.",
        }
        for path, label in required_labels.items():
            content = " ".join(path.read_text(encoding="utf-8").casefold().split())
            with self.subTest(label=path.relative_to(installed.ROOT)):
                self.assertIn(" ".join(label.casefold().split()), content,
                              f"{path.relative_to(installed.ROOT)} is missing required policy text")
```
Copy this normalized-whitespace + casefold + `assertIn` idiom for:
- `38-GATE.md` — assert each required gate row/label token is present (e.g. `SPTYPE`, `PRISA`, `CMDLINK`, `[S]`, `[I]`, `model policy`).
- `README.md` / `docs/qualification.md` / `include/virtuasaturn/core.h` — assert the stale
  strings are gone (`"57 tests"`, `"--profile 6|7"`) and the profile-9 name/enum appear.
- `docs/qualification.md` — assert the ordering sentence and the `[U]` markers.

Use `installed.ROOT` (already imported) for absolute paths, `encoding="utf-8"`, and
`subTest` per path. Do not add a new Python file (RESEARCH alternatives table: adding
methods keeps the CTest count stable).

---

### `scripts/check.py` (modified harness selection, literal sets)

**Analog:** its own `REQUIRED` / `HEADLESS` literals (`:21-74`).

**Selection-set pattern** (lines 35-43 and 54-74):
```python
REQUIRED.update({"profile6_contract","cpu_classification_sweep",...
          "tile_oracle_self_check","tile_mutant_contract","sprite_profile_contract",
          "indexed_mutant_contract",
          "original_indexed_game_contract","indexed_oracle_self_check",
          "determinism_replay","core_determinism_lint","fault_history_contract",
          "launch_guard_self_test","process_brakes_contract","headless_frame_artifact"})
...
HEADLESS={"headless_interaction_record",...
    "process_brakes_contract","headless_frame_artifact"}
```
Add `"command_profile_contract"` by hand to **both** the `REQUIRED` update and the
`HEADLESS` literal set. Do **not** derive `HEADLESS` from `REQUIRED` (the evidence
contract AST check at `:880-884` forbids it; RESEARCH anti-pattern 1). Keep the sets
disjoint from `NATIVE` and their union equal to `REQUIRED`.

**Deadline literals** (lines 77-78) are untouched:
```python
CANONICAL_DEADLINE=58
HEADLESS_DEADLINE=300
```

---

### `CMakeLists.txt` (build config, test registration)

**Analog A — simple C test registration** (`sprite_profile_contract`, lines 786-793):
```cmake
    # Phase 34 profile-8 indexed-sprite query contract. Registered with no UNIX
    # or virtuasaturn-sh2-run guard; Plan 34-02 registers the CTest and the
    # 58-test headless selection.
    add_executable(sprite_profile_contract tests/sprite_profile_contract.c)
    target_link_libraries(sprite_profile_contract PRIVATE virtuasaturn)
    add_test(NAME sprite_profile_contract COMMAND sprite_profile_contract)
    set_tests_properties(sprite_profile_contract PROPERTIES TIMEOUT 10
        PASS_REGULAR_EXPRESSION "sprite_profile_contract: PASS")
```
Copy for `command_profile_contract`, placed immediately after this block (or after the
profile-6 block at `:691-694`). Keep `TIMEOUT 10` and the PASS regex; no UNIX/guard
condition.

**Analog B — sanitizer-load isolation** (`original_graphics_game_contract`, lines 478-485):
```cmake
    add_test(NAME original_graphics_game_contract COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/original_graphics_game_runner.py"
        --runner $<TARGET_FILE:original_graphics_game_contract>
        --fixture "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/program.bin"
        --manifest "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-four-cell-graphics/manifest.json"
        --admission "${ORIGINAL_GRAPHICS_GAME_FIXTURE_DIR}/build-evidence.json"
        --capture-dir "${CMAKE_CURRENT_BINARY_DIR}/evidence/original-four-cell-graphics")
    set_tests_properties(original_graphics_game_contract PROPERTIES TIMEOUT 30)
```
BND-03 may add `RUN_SERIAL TRUE` to this `set_tests_properties` **only if** the
contention reproduces and the aggregate stays under 58 s. Keep `TIMEOUT 30` unchanged.
Existing `RESOURCE_LOCK` precedent for the property syntax is at `:122-137`:
```cmake
    set_tests_properties(qualification_evidence_contract PROPERTIES TIMEOUT 10 RESOURCE_LOCK vs_build_tree)
```
Prefer `RUN_SERIAL TRUE` over a new `RESOURCE_LOCK` group: a lock with no partner test is
a no-op (RESEARCH anti-pattern 5).

---

### `README.md` (doc literal)

**Analog:** its own Phase 34-updated line 23.
```text
On the observed development host, run the headless check, which builds with
AppKit OFF and runs the 57 tests that launch no native program:
```
Change `57` to the actual post-registration headless count (62 if exactly one test is
added). One deliberate literal edit; do not regenerate.

---

### `docs/qualification.md` (doc, static narrative)

**Analog:** Phase 33/34/35 delta sections (`:2413-2510`).

**Delta-section pattern** (lines 2452-2462):
```markdown
## Phase 34 research gate and profile-8 query delta

The seven indexed-sprite gate items are frozen in
[`34-GATE.md`](../.planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-GATE.md)
with an opaque run ID, the frozen commit SHA and a citation or model-policy label
per item. ...
- Headless count: 58. `sprite_profile_contract` is the 58th test, registered
  with `TIMEOUT 10` and the `sprite_profile_contract: PASS` expression; no time,
  size or tick bound is raised.
```
Add `## Phase 38 research gate, truth-up and profile-9 delta` in the same shape,
containing:
- Gate link to `38-GATE.md` and the label convention.
- Headless count 61→62, the new test name, `TIMEOUT 10`, PASS expression, "no bound raised".
- **Same-cycle ordering contract** (model policy) — quote the loop order from
  `src/core.c:2337-2393`: input delivery → SCU transfer → SMPC completion → synthetic
  raster/SCU tick → interrupt delivery → CPU step → graphics device step → diagnostic tick
  → audio frame clock → frame publication quantum. Then the `[U]` cross-device questions
  (VDP2 register write vs raster vs SCU DMA at one cycle; bus arbitration; VDP1 draw
  completion vs CPU write).
- Sanitizer record: per-test elapsed isolated vs under load, the child 10 s deadline, the
  aggregate CTest stage vs 58 s, and either the applied `RUN_SERIAL` result or the exact
  recorded trigger. State explicitly that no bound changed.
- "Unobserved: native/AppKit, Saturn hardware timing, retail/firmware/disc boot" closer,
  matching lines 2480-2481 / 2503-2504.

**Truth-up edits in the same file:**
- Line 2416: `` `--profile 6|7` `` → `` `--profile 5|6|7` `` and add that profile 8 is not
  admitted (CLI at `src/headless.c:1163`, `:1957`).
- Line 2425: `Headless count: 57` → the actual count (62).
- Grep the file for other `57`/`58`/`61` count literals before committing.

---

### `docs/api-contract.md` (doc contract table)

**Analog:** the profile-8 query row (line 32) and the `vs_instance_create` profile list
(line 19).

**Table-row pattern** (line 32):
```markdown
| `vs_vdp1_sprite_profile_get` | Implemented | Profile 8 only: copies the pinned indexed-sprite contract. The output pointer is required first (`VS_INVALID_ARGUMENT` when null), then any profile other than 8 returns `VS_UNSUPPORTED`; both refusals preserve caller storage. Success reports ... See [Profile 8 indexed surface contract](graphics-profile.md#profile-8-indexed-surface-contract). |
```
Add one new row for `vs_vdp1_command_profile_get` in the same table, same sentence order:
profile gate → refusal order → success field summary → link to the graphics-profile
section. **Do not edit line 32** (no retroactive profile-8 change; RESEARCH anti-pattern 7).

**Profile-list edits** (lines 19, 22, 25, 30, 31):
- Line 19 `vs_instance_create`: append `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY` (profile 9) to the list.
- Line 22 `vs_instance_get_cpu_state`: "profiles 6, 7 and 8" → "profiles 6-9".
- Line 25 `vs_instance_load_direct`: "3, 4, 5, 6, 7 and 8" → "3-9".
- Line 30 `vs_video_capability`: same list update.
- Line 31 `vs_instance_copy_video_frame`: same list update.

Keep the table's `| Declaration | Status | Contract |` columns and the "Implemented"
status. Add a short profile-9 section or paragraph if the row needs more than one
sentence, mirroring the profile-8 anchor link style.

---

### `docs/graphics-profile.md` (doc, additive profile contract)

**Analog:** "Profile-8 call sites" table (lines 378-397).

**Integration-point table pattern** (lines 380-392):
```markdown
Profile 8 is the one-way public profile `direct-load-sh2-indexed-provisional`,
built on profile 7; it has no separate implementation of the inherited paths.

| Integration point | Disposition |
|---|---|
| `is_sh2_profile` / `is_tile_profile` | both predicates include 8, so profile 8 inherits the profile-7 CPU-state, CRAM-reset, tile, raster and direct-load paths |
| CRAM reset (`vs_instance_reset`) | uses `is_tile_profile`, so profile 8 resets the same colour-RAM state as profile 7 |
...
```
Add a `## Profile 9 command-record and priority contract` section (additive; do not
rewrite profile 8) with:
- Identity sentence: `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9`,
  `direct-load-sh2-command-priority-provisional`, built on profile 8.
- The same integration-point table naming the three predicates now including 9, the
  name/machine branch, and the separate `vs_vdp1_command_profile_get` (exact equality 9)
  versus `vs_vdp1_sprite_profile_get` (stays 8).
- Gate link to `38-GATE.md`, matching lines 295-299.
- Explicit deferred list: 8bpp, call/return, sprite-vs-sprite priority.

Optional for this phase; the locked requirement is the api-contract rows. If omitted,
record why in the plan.

---

## Shared Patterns

### Profile-gated additive change
**Source:** `src/core.c:119-158` (predicates + derived gates)
**Apply to:** `src/core.c`, `include/virtuasaturn/core.h`, `tests/command_profile_contract.c`
Extend the shared predicates once; let `is_graphics_profile` / `is_direct_load_profile` /
`profile_exists` derive admission. Never add a per-call-site profile equality except the
two published queries, which gate on exact equality by design.

### Required-pointer-first refusal with preserved output
**Source:** `src/core.c:986-987`, `:934-937`, `:956-959`
**Apply to:** `vs_vdp1_command_profile_get`
```c
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (profile_id != <exact profile>) return VS_UNSUPPORTED;
```
Assign the output only after both checks. Tests prove it with `0xa5` sentinel + `memcmp`.

### Literal harness sets (never derived)
**Source:** `scripts/check.py:21-74`; enforced by `tests/qualification_evidence_contract.py:880-884`
**Apply to:** `scripts/check.py`, `tests/qualification_evidence_contract.py`
Add the new test name to `REQUIRED` and `HEADLESS` by hand. The AST check rejects a
computed `HEADLESS`.

### Deliberate count cascade (one task, all literals)
**Source:** `tests/qualification_evidence_contract.py:873`, `README.md:23`, `docs/qualification.md:2425`, `.planning/STATE.md`
**Apply to:** all count-bearing files
Update CMake registration → `check.py` sets → evidence count → README → qualification
doc → STATE together. Partial updates fail the evidence contract (RESEARCH Pitfall 1).

### Preservation digest as a regression guard
**Source:** `tests/sprite_profile_contract.c:1736-1846`
**Apply to:** `tests/command_profile_contract.c`
Copy the FNV-1a helpers and keep `0x13d34bad` over profiles 1-7 exactly. New behavior is
verified by explicit field assertions, not by adding profiles to the digest.

### Docs-only contract sections
**Source:** `docs/qualification.md:2413-2510`, `docs/api-contract.md:17-35`
**Apply to:** `docs/qualification.md`, `docs/api-contract.md`, `docs/graphics-profile.md`
New phase deltas are appended as dated sections; existing profile rows are not rewritten.
Model policy is labelled, and the "unobserved" boundary closes each section.

### No bound raise
**Source:** `scripts/check.py:77-78`, `CMakeLists.txt:485`, `tests/original_graphics_game_runner.py:156,205`
**Apply to:** BND-03
`CANONICAL_DEADLINE=58`, `HEADLESS_DEADLINE=300`, `TIMEOUT 30` and `deadline=10` are
fixed. Isolation is a scheduling property (`RUN_SERIAL TRUE`), never a bound edit.

## No Analog Found

Files with no close match in the codebase (planner should use RESEARCH.md patterns instead):

| File | Role | Data Flow | Reason |
|------|------|-----------|--------|
| — | — | — | None. Every Phase 38 file has a direct in-repo precedent; this phase is deliberately a repeat of the profile-8 recipe. |

## Metadata

**Analog search scope:** `include/virtuasaturn/`, `src/`, `tests/`, `scripts/`, `docs/`,
`CMakeLists.txt`, `README.md`, `.planning/milestones/v1.7-phases/`
**Files scanned:** 13 read in full or targeted (core.h, core.c, sprite_profile_contract.c,
profile6_contract.c, qualification_evidence_contract.py, check.py, CMakeLists.txt,
api-contract.md, graphics-profile.md, qualification.md, README.md, 34-GATE.md,
original_graphics_game_runner.py references)
**Pattern extraction date:** 2026-12-10
