# Phase 38: Research gate, contract truth-up and profile 9 identity — Research

**Researched:** 2026-12-10
**Domain:** Sega VDP1 command-record control flow, VDP2 per-sprite priority, public C profile identity, CTest/CMake verification harness
**Confidence:** HIGH for the in-repo seams and the locked decisions; MEDIUM for the manual facts until `38-GATE.md` re-reads the cited pages.

Label key used throughout (matches the project's scope memos): **[S]** explicit in a cited source, **[O]** repo observation read this session, **[I]** inference or model policy, **[U]** unknown / not observed. The agent provenance tags are also used where a claim is not an in-repo value: `[VERIFIED: path:lines]` means the file was opened this session and the value is quoted verbatim; `[CITED: …]` means referenced from a research record or official documentation; `[ASSUMED]` means training knowledge or a plan assumption that needs confirmation.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Research gate record
- The gate record is `${phase_dir}/38-GATE.md` with a fact table: each BND-01 fact gets a value, a label (`[S]` explicit in a cited source, `[O]` repo observation, `[I]` inference/model policy, `[U]` unknown), and an exact page/table reference. Bounds that are project policy are labelled "model policy" explicitly. — **Reversibility:** reversible — planning artifact.
- Re-read the cited manual pages for the five key facts (`SPTYPE` types 0/1 and PR positions, `PRISA`-`PRISD` 3-bit fields, JP bits 14-12, `CMDLINK` address/8 target rule, priority tie order); reuse the 2026-12-10 scope memo for supporting detail. Dated research is rechecked before it becomes a requirement or support claim (AGENTS.md). — **Reversibility:** reversible — planning record.
- Gate exit condition: every BND-01 fact is cited or labelled model policy; 8bpp and call/return are recorded out with their blockers named; every remaining `[U]` is labelled before any oracle freezes. — **Reversibility:** reversible — planning record.

#### Contract truth-up (no behavior change)
- Correct every public header comment that omits or misstates profiles 7 and 8; no struct, enum or signature change beyond appending profile 9. — **Reversibility:** reversible — comments only.
- README test count moves from 57 to the actual headless count once Phase 38 tests register; update the literal once, deliberately. — **Reversibility:** reversible — doc literal.
- Qualification `--frame` profile list changes from `6|7` to match the CLI (`5|6|7`), and records that profile 8 is not admitted. — **Reversibility:** reversible — doc.
- `docs/api-contract.md` gains profile-9 rows when the enum and query land; no retroactive change to the profile-8 contract. — **Reversibility:** reversible — doc.

#### Sanitizer load sensitivity
- Measure `original_graphics_game_contract` per-test elapsed under the existing sanitizer gate and identify whether the overrun is parallel CTest load. — **Reversibility:** reversible — observation only.
- If a reproducible trigger exists, apply the minimum CTest isolation (serial or resource-lock) without raising the 58 s canonical deadline; otherwise record the exact trigger and leave scheduling unchanged. — **Reversibility:** reversible — local config.
- No time, size or tick bound is raised: 300 s headless and 58 s canonical stay fixed; a timeout is a failure, not a bound change. — **Reversibility:** reversible — constraint.

#### Docs-only same-cycle ordering contract
- Add the fixed loop order (input → SCU transfer → raster → delivery → CPU → audio) as model policy and list the open cross-device same-cycle ordering questions as `[U]` in a docs-only section of `docs/qualification.md`. No behavior change. — **Reversibility:** reversible — doc.

#### Profile 9 public identity
- Name: `direct-load-sh2-command-priority-provisional`; enum `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9`; built on profile 8. — **Reversibility:** one-way — the enum value and name string are a published identity; changing them later breaks consumers and preservation records.
- Query: new additive `vs_vdp1_command_profile_info` + `vs_vdp1_command_profile_get(vs_profile_id, vs_vdp1_command_profile_info *)`, profile 9 only; `vs_vdp1_sprite_profile_get` stays profile-8-only. — **Reversibility:** one-way — a public API addition and its profile gate become a contract.
- Inheritance: profile 9 satisfies `is_sh2_profile`, `is_tile_profile` and `is_indexed_profile`; a new command-profile predicate gates the Phase 39/40 behavior. The profile-6 unknown-id literal moves 9 → 10; the profiles 1-7 preservation digest stays `0x13d34bad`. — **Reversibility:** reversible — internal predicates and test literals.

### Claude's Discretion
Exact gate-record field order, helper names, test file layout, the literal vector arrangement, and the precise CTest isolation mechanism are at Claude's discretion. Reuse the existing `src/core.c` predicates, `tests/profile6_contract.c` preservation pattern and `tests/qualification_evidence_contract.py` count check; do not invent a framework.

### Deferred Ideas (OUT OF SCOPE)
8bpp/256-colour sprites (sprite-to-CRAM mapping unknown), call/return and skip-call/skip-return (return-target storage unknown), sprite-vs-sprite priority (not a hardware field), NBG1, the timing model, boot Tier 0, the LibFuturo adapter, host breadth, native/AppKit, audio in profile 9, any new dependency, and any bound raise.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| BND-01 | The research gate pins `SPTYPE` types and PR bit positions, the `PRISA`-`PRISD` register fields, the JP/`CMDLINK` semantics, and the jump-target validation rule; every remaining unknown is labelled model policy before any oracle freezes. | Gate fact table below (11 facts), manual page citations, `38-GATE.md` structure, 8bpp and call/return blockers named. |
| BND-02 | The public contract truth-up lands with no behavior change: the header comments name profiles 7 and 8, the README test count matches the gate, and the qualification `--frame` profile list matches the CLI. | Exact stale header comments and literals enumerated with line quotes; no code path change; verification via `qualification_evidence_contract.py` doc assertions. |
| BND-03 | The sanitizer load sensitivity on `original_graphics_game_contract` is measured and isolated, or recorded with an exact trigger; no bound is raised. | Measurement plan, existing evidence (8.8 s under load vs ~0.6 s idle; 10.14 s child timeout; 3/3 isolation passes), `RUN_SERIAL` mechanism, explicit no-bound-raise rule. |
| BND-04 | The same-cycle ordering contract and the open timing questions are recorded as documentation only, with no behavior change. | Exact loop order read from `src/core.c:2337-2393`; insertion point and section shape in `docs/qualification.md`; `[U]` cross-device questions from the timing memo. |
| CMD-01 | Profile 9 is a public enum, name and query built on profile 8; profiles 1-8 preserve behavior and digests except deliberate identity and test literals. | Enum/predicate/name-switch/query seams; required-pointer-first refusal contract; preservation digest `0x13d34bad`; profile-6 unknown-id 9→10; headless count cascade. |
</phase_requirements>

## Summary

Phase 38 has five separable deliverables: (1) a labelled research-gate record that freezes the VDP1 command-record and VDP2 priority facts before any oracle exists; (2) a comments-and-literals-only contract truth-up; (3) a measured, bounded sanitizer-load investigation on one pre-existing test; (4) a docs-only same-cycle ordering contract; and (5) the profile-9 public identity. Only deliverable 5 touches executable behavior, and it is append-only: a new enum value, a new name string, a new query, and predicate extensions that make profile 9 inherit profile 8. Profiles 1-8 must keep their behavior and the `0x13d34bad` preservation digest.

The code seams are small and already have a proven pattern. Profile 8 was added in v1.7 exactly this way: append `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8`, extend `is_sh2_profile`/`is_tile_profile`, add the name/machine branch, add a required-pointer-first query, move the profile-6 unknown-id literal, and update the headless count. Profile 9 repeats that recipe with one important difference: the existing `vs_vdp1_sprite_profile_get` must stay profile-8-only, so the new `vs_vdp1_command_profile_get` is a separate query gated on exact equality to 9.

**Primary recommendation:** Land profile 9 as `VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9`, name `direct-load-sh2-command-priority-provisional`, extend the three predicates to include 9, add `vs_vdp1_command_profile_info` + `vs_vdp1_command_profile_get` (profile 9 only, required pointer first, `VS_UNSUPPORTED` otherwise, output unchanged on refusal), add one `command_profile_contract` CTest, move `tests/profile6_contract.c` unknown-id 9→10, and update the count cascade deliberately (61→62 if one test is added). Keep `0x13d34bad` untouched. For the sanitizer item, measure the child in isolation and under the full gate, and apply `RUN_SERIAL TRUE` only if the contention reproduces; never raise the 10 s child deadline, the 30 s CTest timeout, the 58 s canonical deadline or the 300 s headless deadline.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Research-gate fact record (BND-01) | Planning / phase documentation (`38-GATE.md`) | In-repo research memos | A labelled evidence artifact, not runtime behavior. |
| Contract truth-up (BND-02) | Public header comments + README + qualification docs | — | Comments and literals only; no struct/enum/signature change except the profile-9 append. |
| Sanitizer load measurement and isolation (BND-03) | Build/test harness (`CMakeLists.txt`, `scripts/check.py`, CTest) | Qualification record | Scheduling and measurement, not product behavior. |
| Same-cycle ordering contract (BND-04) | Documentation (`docs/qualification.md`) | `docs/api-contract.md` future-row | Docs-only; the loop order already exists in `src/core.c`. |
| Profile-9 enum/name/query (CMD-01) | Core public API (`include/virtuasaturn/core.h`, `src/core.c`) | Test harness (`CMakeLists.txt`, `scripts/check.py`, `tests/`) | The only executable change; append-only identity plus a profile-gated query. |
| `--frame` profile-9 admission | Headless CLI (`src/headless.c`) — **deferred to Phase 42** | — | Phase 38 only fixes the qualification doc to match the current CLI (`5|6|7`); admission is QUAL-04. |

## Standard Stack

### Core

| Library / tool | Version | Purpose | Why standard |
|----------------|---------|---------|--------------|
| C | C17 (`CMAKE_C_STANDARD 17`, extensions off) | Core, header, tests | Existing project standard; no new language or runtime. |
| CMake | 4.4.3 (observed host) | Build and test registration | Existing build system; `project(VirtuaSaturn LANGUAGES C)`. |
| CTest | 4.4.3 (observed host) | Test runner and scheduling | Existing harness; `add_test` / `set_tests_properties`. |
| Apple clang / GNU C | Apple clang 21.0.0 (observed host) | Compiler with `-Wall -Wextra -Wpedantic -Werror` | Existing strict-warning build. |
| Python 3 | 3.15.2 (observed host) | `scripts/check.py`, `tests/*.py`, doc/source contracts | Existing verification harness; `unittest` only. |

### Supporting

| Tool | Purpose | When to use |
|------|---------|-------------|
| `scripts/check.sh --headless` | Headless gate | The phase gate; `workflow.test_command` in `.planning/config.json`. |
| `scripts/check.sh --headless --sanitize` | ASan/UBSan variant | Focused sanitizer measurement and the Phase 42 gate. |
| `ctest --test-dir build/headless-sanitize -R '^original_graphics_game_contract$'` | Isolated child measurement | BND-03; no native work. |
| `tests/qualification_evidence_contract.py` | Doc/source/selection assertions | Add gate-record and truth-up assertions here (no new CTest count). |

### Alternatives Considered

| Instead of | Could use | Tradeoff |
|------------|-----------|----------|
| A new CTest executable for the profile-9 query | Extend `tests/sprite_profile_contract.c` | Extending keeps the count at 61 but mixes profile-8 and profile-9 concerns and risks the preservation digest. A new `command_profile_contract` is cleaner and makes the count bump explicit (61→62). |
| `RUN_SERIAL TRUE` for the load-sensitive child | A dedicated `RESOURCE_LOCK` group | `RESOURCE_LOCK` only serializes against tests that share the same lock; `RUN_SERIAL` is the minimum mechanism that prevents overlap with every test. Use `RUN_SERIAL` unless measurement shows a narrower lock suffices. |
| A new Python test file for the gate record | Add test methods to `qualification_evidence_contract.py` | A new file adds another CTest/count; adding methods to the existing file gives automated doc assertions without moving the count. |

**Installation:** none. No new dependency, package, or external tool is required.

**Version verification:** `cmake --version` → `cmake version 4.4.3`; `ctest --version` → `ctest version 4.4.3`; `python3 --version` → `Python 3.15.2`; `cc --version` → `Apple clang version 21.0.0 (clang-2100.1.1.101)`. All observed this session; no package registry lookup applies.

## Package Legitimacy Audit

**No packages are installed or added by this phase.** The phase is C source, headers, docs and the existing CTest/Python harness. The Package Legitimacy Gate is not applicable; there is no npm/PyPI/crates install and no new dependency. No `[ASSUMED]` package names appear in this research.

## Architecture Patterns

### System Architecture Diagram

```text
BND-01 gate
  v1.8 scope memo + 34-RESEARCH/34-GATE
        |
        v
  38-GATE.md fact table  --->  labels [S]/[O]/[I]/[U]
        |                          |
        |                          +--> 8bpp out (blocker: sprite->CRAM mapping [U])
        |                          +--> call/return out (blocker: return-target storage [U])
        v
CMD-01 profile-9 identity
  core.h enum append (9)
        |
        v
  core.c predicates: is_sh2 / is_tile / is_indexed include 9
        |
        +--> vs_profile_get name/machine branch
        +--> vs_vdp1_command_profile_get (profile 9 only)
        +--> inherited profile-8 behavior (indexed surface, CRAM, raster)
        |
        v
  tests: command_profile_contract + profile6 unknown-id 9->10 + count cascade
        |
        v
BND-02 truth-up (comments / README / qualification)   BND-04 ordering doc   BND-03 sanitizer measurement
        |                                                     |                     |
        +------------------------- no behavior change --------+---------------------+
```

### Recommended Project Structure (files touched)

```text
include/virtuasaturn/core.h        # enum append, query decl, stale comment fixes
src/core.c                         # predicates, name/machine switch, new query
src/headless.c                     # unchanged in Phase 38; Phase 42 admits 9
tests/command_profile_contract.c   # NEW: profile-9 identity/query/refusal + preservation
tests/profile6_contract.c          # unknown-id 9 -> 10
tests/sprite_profile_contract.c    # unchanged: digest 0x13d34bad stays
tests/qualification_evidence_contract.py  # count 61 -> 62; doc/gate assertions
scripts/check.py                   # REQUIRED + HEADLESS literal sets add the new test
CMakeLists.txt                     # add_executable/add_test/TIMEOUT for the new test
README.md                          # 57 -> actual count
docs/qualification.md              # --profile 5|6|7, count, Phase 38 delta, ordering contract
docs/api-contract.md               # profile-9 rows; no profile-8 retro-change
docs/graphics-profile.md           # profile-9 inheritance note (optional, additive)
.planning/phases/38-.../38-GATE.md # NEW: labelled fact table
```

### Pattern 1: Append-only profile enum with predicate inheritance

**What:** Add the new enum value at the end; extend the shared predicates rather than branching at every call site. This is how profile 7 and profile 8 were added.

**When to use:** Any new one-way profile that is built on the previous profile.

**Verified source excerpts (read this session):**

`include/virtuasaturn/core.h:216-233`:
```c
typedef enum {
    VS_PROFILE_DIRECT_DIAGNOSTIC = 1,
    VS_PROFILE_SHARED_DIAGNOSTIC = 2,
    VS_PROFILE_DIRECT_LOAD = 3,
    VS_PROFILE_DIRECT_LOAD_GRAPHICS = 4,
    VS_PROFILE_DIRECT_LOAD_AUDIO = 5,
    /* Provisional: built on profile 4 (graphics, no audio); modeled synthetic
     * interrupts are available, hardware timing is unavailable and the hardware
     * is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2 = 6,
    /* Provisional: built on profile 6 (graphics, no audio, modeled interrupts);
     * adds the colour-RAM and tile capability seam; hardware timing unavailable
     * and the hardware is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_TILE = 7,
    /* Provisional: built on profile 7; adds 4bpp indexed colour-bank sprites.
     * Hardware timing is unavailable and the hardware is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_INDEXED = 8
} vs_profile_id;
```
`[VERIFIED: include/virtuasaturn/core.h:216-233]`

`src/core.c:119-140`:
```c
static int is_sh2_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2 ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_TILE ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED;
}

/* Profiles 7 and 8 own the colour-RAM window; this is the tile gate, not the
 * profile-6 inheritance predicate. */
static int is_tile_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_TILE ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED;
}

/* Profile 8 is the only indexed-sprite profile. The command admission, 4bpp
 * source decode, raw-word surface and live-CRAM composition branches are gated
 * on this predicate so profiles 1-7 keep their RGB555 draw behavior. */
static int is_indexed_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED;
}
```
`[VERIFIED: src/core.c:119-140]`

**Proposed profile-9 append (not implemented):**
```c
/* Provisional: built on profile 8; adds the VDP1 command-record control seam
 * and per-sprite priority. Hardware timing is unavailable and the hardware is
 * unqualified. */
VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9
```
and add `|| profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY` to all three predicates. The enum value and name are locked by CONTEXT.md. Because `is_graphics_profile`, `is_direct_load_profile` and `profile_exists` derive from `is_sh2_profile`/`is_direct_load_profile`, extending the three predicates admits profile 9 to lifecycle, load, video, input, raster, graphics and tile queries automatically.

**Critical subtlety:** `vs_vdp1_sprite_profile_get` is gated on exact equality, not `is_indexed_profile`:

`src/core.c:986-987`:
```c
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (profile_id != VS_PROFILE_DIRECT_LOAD_SH2_INDEXED) return VS_UNSUPPORTED;
```
`[VERIFIED: src/core.c:986-987]`

Do **not** change this to `is_indexed_profile`, or profile 9 would be admitted to the profile-8 query and break the locked "stays profile-8-only" decision.

### Pattern 2: Required-pointer-first public query with `VS_UNSUPPORTED` refusal

**What:** Every public query checks the output pointer first (`VS_INVALID_ARGUMENT`), then the profile (`VS_UNSUPPORTED`), and preserves caller storage on both refusals. This is the contract in `vs_vdp1_sprite_profile_get`.

**When to use:** The new `vs_vdp1_command_profile_get`.

**Verified source excerpt:** `include/virtuasaturn/core.h:486-489`:
```c
/* Profile 8 only: the required pointer precedes the profile check and output is
 * unchanged on refusal. */
vs_status vs_vdp1_sprite_profile_get(vs_profile_id profile_id,
                                     vs_vdp1_sprite_profile_info *out_info);
```
`[VERIFIED: include/virtuasaturn/core.h:486-489]`

**Proposed query shape (not implemented):**
```c
typedef struct {
    /* Command-record control, pinned by 38-GATE.md. */
    uint32_t command_list_available;        /* 1 */
    uint32_t jp_next;                       /* 1 */
    uint32_t jp_assign;                     /* 1 */
    uint32_t jp_skip_next;                  /* 1 */
    uint32_t jp_skip_assign;                /* 1 */
    uint32_t jp_call;                       /* 0, deferred */
    uint32_t jp_return;                     /* 0, deferred */
    uint32_t cmdctrl_jp_first_bit;          /* 12 */
    uint32_t cmdctrl_jp_last_bit;           /* 14 */
    uint32_t cmdlink_vram_divisor;          /* 8 */
    uint32_t cmdlink_alignment;             /* 0x20 */
    uint32_t cmdlink_max_target;            /* 0x7FFE0, model policy */
    uint32_t fetched_word_cap;              /* 4096, model policy */
    uint32_t command_record_bytes;          /* 32 */
    /* Per-sprite priority, pinned by 38-GATE.md. */
    uint32_t sptype_type0_available;        /* 1 */
    uint32_t sptype_type1_available;        /* 1 */
    uint32_t pr_type0_first_bit;            /* 15 */
    uint32_t pr_type0_last_bit;             /* 14 */
    uint32_t pr_type1_first_bit;            /* 15 */
    uint32_t pr_type1_last_bit;             /* 13 */
    uint32_t priority_registers;            /* 4: PRISA-PRISD */
    uint32_t priority_fields_per_register;  /* 2 */
    uint32_t priority_bits;                 /* 3 */
    uint32_t priority_min;                  /* 0 */
    uint32_t priority_max;                  /* 7 */
    uint32_t priority_transparent;          /* 0 */
    uint32_t priority_larger_wins;          /* 1 */
    uint32_t priority_tie_sprite;           /* 1 */
    /* Inherited profile-8 surface facts. */
    vs_vdp1_surface_encoding surface_encoding;       /* INDEXED_BANK_WORD */
    vs_vdp1_cram_write_policy cram_write_policy;     /* LIVE */
    vs_vdp1_raster_sample_policy raster_sample_policy; /* TILE_LATCHED_BITMAP_LIVE */
    uint32_t bits_per_pixel;                /* 4 */
    uint32_t cram_entries;                  /* 2048 */
    uint32_t unavailable_features;          /* see VS_VDP1_COMMAND_UNAVAILABLE_* */
    uint32_t hardware_timing_qualified;     /* 0 */
    uint32_t time_model_version;            /* VS_TIME_MODEL_VERSION */
} vs_vdp1_command_profile_info;

/* Profile 9 only: the required pointer precedes the profile check and output is
 * unchanged on refusal. */
vs_status vs_vdp1_command_profile_get(vs_profile_id profile_id,
                                      vs_vdp1_command_profile_info *out_info);
```
Every value in this proposal must trace to the gate fact table (or be an inherited profile-8 value quoted above). The exact field names and mask bits are Claude's discretion; the refusal order and profile gate are locked.

**Implementation shape:**
```c
vs_status vs_vdp1_command_profile_get(vs_profile_id profile_id,
                                      vs_vdp1_command_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (profile_id != VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY) return VS_UNSUPPORTED;
    *out_info = (vs_vdp1_command_profile_info){ /* gate-pinned literals */ };
    return VS_OK;
}
```

### Pattern 3: Name/machine switch branch, ordered before the broad predicates

**What:** `vs_profile_get` uses a ternary chain. The profile-8 exact-equality branch must precede `is_tile_profile`/`is_sh2_profile`; the profile-9 branch must be added in the same position.

**Verified source excerpt:** `src/core.c:706-726`:
```c
    } else if (is_direct_load_profile(profile_id)) {
        out_info->name = profile_id == VS_PROFILE_DIRECT_LOAD ? "direct-load-sh2-tracer" :
            profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ? "direct-load-sh2-indexed-provisional" :
            is_tile_profile(profile_id) ? "direct-load-sh2-tile-provisional" :
            is_sh2_profile(profile_id) ? "direct-load-sh2-provisional" :
            is_audio_profile(profile_id) ? "direct-load-scsp-audio" : "direct-load-vdp1-graphics";
        out_info->machine = profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ?
            "Sega Saturn target; provisional master SH-2 profile built on profile 7; graphics, no audio; "
            "interrupts available; colour RAM and the tile plane render available; 4bpp indexed colour-bank "
            "sprites; hardware timing unavailable; hardware unqualified" :
            is_tile_profile(profile_id) ?
            ...
```
`[VERIFIED: src/core.c:706-726]`

Add `profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY ? "direct-load-sh2-command-priority-provisional" :` before the profile-8 branch, and a profile-9 machine string before the profile-8 machine branch. The name is locked by CONTEXT.md.

### Pattern 4: Preservation digest and deliberate test-literal move

**What:** Profiles 1-7 are hashed in `tests/sprite_profile_contract.c`; the digest is pinned. Profile 9 must not change it. The profile-6 unknown-id list deliberately moves 9→10.

**Verified source excerpts:**

`tests/sprite_profile_contract.c:1763-1767`:
```c
    static const vs_profile_id profiles[] = {
        VS_PROFILE_DIRECT_DIAGNOSTIC, VS_PROFILE_SHARED_DIAGNOSTIC, VS_PROFILE_DIRECT_LOAD,
        VS_PROFILE_DIRECT_LOAD_GRAPHICS, VS_PROFILE_DIRECT_LOAD_AUDIO,
        VS_PROFILE_DIRECT_LOAD_SH2, VS_PROFILE_DIRECT_LOAD_SH2_TILE
    };
```
`[VERIFIED: tests/sprite_profile_contract.c:1763-1767]`

`tests/sprite_profile_contract.c:1843`:
```c
    CHECK(first == UINT32_C(0x13d34bad));
```
`[VERIFIED: tests/sprite_profile_contract.c:1843]`

`tests/profile6_contract.c:84`:
```c
    const vs_profile_id ids[] = {(vs_profile_id)9, (vs_profile_id)99};
```
`[VERIFIED: tests/profile6_contract.c:84]`

Move the first literal to `(vs_profile_id)10`; 99 stays. Do not add profile 9 to the preservation digest array: the locked decision keeps `0x13d34bad` for profiles 1-7.

### Pattern 5: Literal headless selection sets and count assertion

**What:** `scripts/check.py` holds literal `REQUIRED`/`HEADLESS` sets; `tests/qualification_evidence_contract.py` asserts the count and that the sets are literals, never derived. A new test must be added to both sets and the count updated.

**Verified source excerpts:**

`scripts/check.py:54-74` begins:
```python
HEADLESS={"headless_interaction_record","lifecycle_headless","headless_diagnostic_record",
    "lifecycle_contract","profile_contract","output_capabilities","execution_contract",
    ...
    "process_brakes_contract","headless_frame_artifact"}
```
`[VERIFIED: scripts/check.py:54-74]`

`tests/qualification_evidence_contract.py:873`:
```python
        self.assertEqual(len(HEADLESS),61)
```
`[VERIFIED: tests/qualification_evidence_contract.py:873]`

`README.md:23`:
```text
AppKit OFF and runs the 57 tests that launch no native program:
```
`[VERIFIED: README.md:23]`

`docs/qualification.md:2425`:
```text
- Headless count: 57. `headless_frame_artifact` runs the CLI PPM path, the
```
`[VERIFIED: docs/qualification.md:2425]`

**Count cascade if one new test is added:** CMake registration → `scripts/check.py` `REQUIRED` + `HEADLESS` → `tests/qualification_evidence_contract.py` 61→62 → `README.md` 57→62 → `docs/qualification.md` 57→62 and the delta section → `.planning/STATE.md` "headless gate 61 tests" → 62. Update all in the same task; a partial update fails `qualification_evidence_contract` or leaves the README wrong.

### Anti-Patterns to Avoid

- **Deriving `HEADLESS` from `REQUIRED`.** The evidence contract explicitly forbids it: `HEADLESS` must be a literal set. Add the new test name by hand to both sets.
- **Changing `vs_vdp1_sprite_profile_get` to `is_indexed_profile`.** It must stay exact-equality to profile 8; profile 9 uses the new command query.
- **Adding profile 9 to the `0x13d34bad` digest array.** The locked decision keeps the digest for profiles 1-7; profile 9 is verified by the new test.
- **Raising a bound to make the sanitizer pass.** The 10 s child deadline, 30 s CTest timeout, 58 s canonical deadline and 300 s headless deadline are fixed. Isolation is scheduling, not a bound change.
- **Using `RESOURCE_LOCK` without a shared lock partner.** It has no effect unless another test declares the same lock. `RUN_SERIAL TRUE` is the minimum mechanism that prevents overlap with every test.
- **Editing the profile-8 row in `docs/api-contract.md` retroactively.** Add profile-9 rows; do not rewrite the profile-8 contract.
- **Writing `38-GATE.md` as narrative.** It must be a fact table with value, label and exact page/table reference, or the gate exit condition is not met.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Profile inheritance | A new per-call-site profile check | Extend `is_sh2_profile` / `is_tile_profile` / `is_indexed_profile` | One predicate change covers lifecycle, load, video, input, raster, graphics and tile queries; matches profiles 6-8. |
| Query refusal order | A custom validation helper | Copy `vs_vdp1_sprite_profile_get`'s pointer-first/profile-second order | The contract is already published and tested; consistency is the value. |
| Test selection | A derived or scanned test list | Literal `REQUIRED`/`HEADLESS` sets in `scripts/check.py` | The evidence contract forbids derivation and tests the literal. |
| Count consistency | A script that rewrites counts | Deliberate one-line edits at each known literal, then run `qualification_evidence_contract` | The project treats the count as a reviewed artifact, not generated output. |
| Sanitizer isolation | A custom scheduler or a raised deadline | CTest `RUN_SERIAL` (or a shared `RESOURCE_LOCK`) | The harness already supports it; no new framework. |
| Gate record facts | Re-deriving from training memory | Re-read the cited manual pages; reuse the 2026-12-10 memo for supporting detail | AGENTS.md requires dated research to be rechecked before it becomes a requirement or support claim. |

**Key insight:** Every seam in this phase already has a v1.7 precedent. The risk is not missing capability; it is a partial update (one literal moved, one predicate extended, one comment left stale) that passes locally and fails the evidence contract.

## Common Pitfalls

### Pitfall 1: Partial count cascade
**What goes wrong:** The new test is registered but `README.md`, `docs/qualification.md`, `tests/qualification_evidence_contract.py` or `.planning/STATE.md` still says 57/61.
**Why it happens:** The count lives in at least five places and no single test reads them all.
**How to avoid:** Make the cascade one task; run `python3 -B tests/qualification_evidence_contract.py` after the edit; grep for `57` and `61` in README/docs/STATE.
**Warning signs:** `qualification_evidence_contract` fails `test_invariants_on_the_real_sets`; README says 57 while the gate lists 62.

### Pitfall 2: Unknown-id literal moved in only one test
**What goes wrong:** `tests/profile6_contract.c:84` still uses 9, so `vs_profile_get(9, …)` now returns `VS_OK` and the test fails.
**Why it happens:** Only one test uses 9 as an unknown id; it is easy to miss when adding the enum.
**How to avoid:** Change `(vs_profile_id)9` to `(vs_profile_id)10` in the same commit as the enum append; grep all tests for `(vs_profile_id)9`.
**Warning signs:** `profile6_contract` fails with a non-`VS_UNSUPPORTED` result.

### Pitfall 3: `vs_vdp2_tile_profile_get` header comment is already stale
**What goes wrong:** The header says "Profile 7 only" but `is_tile_profile` already admits 8; extending it to 9 makes the comment more wrong.
**Why it happens:** Phase 34 extended the predicate but left the comment.
**How to avoid:** Include this comment in the BND-02 truth-up; state "profiles 7-9" (or "tile profiles") and keep the refusal order.
**Warning signs:** A reader believes profile 8 (or 9) is unsupported by the tile query when it is admitted.

### Pitfall 4: Confusing the sanitizer child deadline with the aggregate deadline
**What goes wrong:** The plan treats "50.9-53.0 s of 58 s" as the child's timeout and tries to fix it by raising a bound.
**Why it happens:** Two numbers are involved: the child's internal 10 s deadline (`tests/original_graphics_game_runner.py`) and the aggregate CTest/canonical wall (58 s).
**How to avoid:** Record both: per-test elapsed from the JUnit XML, child deadline from the runner, aggregate CTest stage from the evidence JSON. Isolate scheduling only; never raise the 10 s, 30 s, 58 s or 300 s bounds.
**Warning signs:** A proposal to change `deadline=10` or `CANONICAL_DEADLINE=58`.

### Pitfall 5: `RUN_SERIAL` increases the aggregate wall
**What goes wrong:** Serializing the load-sensitive child removes contention but may add several seconds to the aggregate CTest stage, which is already ~52.96 s of 58 s (Phase 37 residual WR-02).
**Why it happens:** `RUN_SERIAL` prevents overlap with every other test, not just the heavy ones.
**How to avoid:** Measure the aggregate before and after; if `RUN_SERIAL` pushes the aggregate over 58 s, record the exact trigger and leave scheduling unchanged instead. The requirement permits "recorded with an exact trigger".
**Warning signs:** A full sanitizer run fails `overall_deadline` after the isolation change.

### Pitfall 6: Writing the gate record without labels
**What goes wrong:** `38-GATE.md` states values but does not label them `[S]/[O]/[I]/[U]` or give exact page/table references; the gate exit condition is unmet.
**Why it happens:** The facts feel obvious after the scope memo.
**How to avoid:** Use the fact table shape below; every row has value, label, exact citation and a "what would falsify it" column.
**Warning signs:** A row with a value but no page/table or label.

### Pitfall 7: Treating `CMDLINK`'s maximum as a manual fact
**What goes wrong:** `0x7FFE0` is derived from the 0x80000-byte VDP1 VRAM and the 0x20 alignment, not stated on the fetched page.
**Why it happens:** The scope memo states it alongside the `/8` rule.
**How to avoid:** Label the `/8` rule `[S]` (`p06_20`) and the maximum `[I]` model policy derived from the 512 KiB VRAM bound; record the derivation.
**Warning signs:** A gate row cites `p06_20` for `0x7FFE0` itself.

## Code Examples

### Profile-9 enum append and predicate extension (proposed)
```c
/* include/virtuasaturn/core.h */
    /* Provisional: built on profile 8; adds the VDP1 command-record control seam
     * and per-sprite priority. Hardware timing is unavailable and the hardware
     * is unqualified. */
    VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY = 9

/* src/core.c */
static int is_sh2_profile(vs_profile_id profile_id)
{
    return profile_id == VS_PROFILE_DIRECT_LOAD_SH2 ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_TILE ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_INDEXED ||
           profile_id == VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY;
}
/* same addition to is_tile_profile and is_indexed_profile */
```
The existing predicate bodies are quoted verbatim above (`src/core.c:119-140`); the new `||` line is the only change. The enum value is locked by CONTEXT.md.

### Profile-9 query declaration and refusal order (proposed)
```c
/* include/virtuasaturn/core.h */
/* Profile 9 only: the required pointer precedes the profile check and output is
 * unchanged on refusal. */
vs_status vs_vdp1_command_profile_get(vs_profile_id profile_id,
                                      vs_vdp1_command_profile_info *out_info);

/* src/core.c */
vs_status vs_vdp1_command_profile_get(vs_profile_id profile_id,
                                      vs_vdp1_command_profile_info *out_info)
{
    if (out_info == NULL) return VS_INVALID_ARGUMENT;
    if (profile_id != VS_PROFILE_DIRECT_LOAD_SH2_COMMAND_PRIORITY) return VS_UNSUPPORTED;
    *out_info = (vs_vdp1_command_profile_info){ /* gate-pinned literals */ };
    return VS_OK;
}
```
This copies the verified order from `src/core.c:986-987`; the profile gate is exact equality to 9, not `is_indexed_profile`.

### Test registration and count cascade (proposed)
```cmake
# CMakeLists.txt, next to sprite_profile_contract (verified pattern at :789-793)
add_executable(command_profile_contract tests/command_profile_contract.c)
target_link_libraries(command_profile_contract PRIVATE virtuasaturn)
add_test(NAME command_profile_contract COMMAND command_profile_contract)
set_tests_properties(command_profile_contract PROPERTIES TIMEOUT 10
    PASS_REGULAR_EXPRESSION "command_profile_contract: PASS")
```
```python
# scripts/check.py: add "command_profile_contract" to REQUIRED and HEADLESS literals
# tests/qualification_evidence_contract.py:873
self.assertEqual(len(HEADLESS),62)
# README.md:23 and docs/qualification.md:2425
# "62 tests" / "Headless count: 62"
```

### Sanitizer measurement (bounded, no full gate in research)
```sh
# 1. Isolated child, sanitizer tree (no native work)
ctest --test-dir build/headless-sanitize -R '^original_graphics_game_contract$' \
      --output-on-failure --output-junit /tmp/ogc-isolated.xml
# 2. Full headless sanitizer gate once, on an idle host
./scripts/check.sh --headless --sanitize
# 3. Per-test elapsed and aggregate from the JUnit/evidence records
#    build/headless-sanitize/headless-ctest.xml  (testcase time)
#    build/headless-sanitize/headless-evidence.json (ctest stage elapsed)
```
The child's internal deadline is `deadline=10` in `tests/original_graphics_game_runner.py:156,205` `[VERIFIED: tests/original_graphics_game_runner.py:156,205]`; the CTest timeout is `TIMEOUT 30` `[VERIFIED: CMakeLists.txt:485]`; the canonical deadline is `CANONICAL_DEADLINE=58` `[VERIFIED: scripts/check.py:77]`; the headless deadline is `HEADLESS_DEADLINE=300` `[VERIFIED: scripts/check.py:78]`. No value changes.

### Same-cycle ordering doc (proposed insertion in `docs/qualification.md`)
```markdown
## Phase 38 research gate delta

### Same-cycle ordering contract (model policy)

The fixed loop order in `vs_instance_advance` is: input delivery -> SCU transfer
(shared) -> SMPC completion (direct-load) -> synthetic raster/SCU tick ->
interrupt delivery -> CPU step -> graphics device step -> diagnostic tick
increment -> audio frame clock (profile 5) -> frame publication quantum
(profile 3). This is model policy, not hardware timing.

Open same-cycle cross-device questions ([U]): ordering between a VDP2 register
write, a raster event and an SCU DMA start at the same cycle; bus arbitration
between the two SH-2s, the SCU and the VDPs; VDP1 draw completion versus a CPU
write at the same cycle. None is observed by the current gate.
```
The loop order is read from `src/core.c:2337-2393`: input at `:2338-2347`, SCU transfer at `:2348-2354`, SMPC at `:2356`, raster/SCU tick at `:2359-2363`, delivery at `:2370`, CPU at `:2372-2385`, graphics step at `:2386-2387`, tick increment at `:2388`, audio at `:2393` `[VERIFIED: src/core.c:2337-2393]`.

## State of the Art

| Old approach | Current approach | When changed | Impact |
|--------------|------------------|--------------|--------|
| One flat VDP1 list ending in END; `CMDCTRL` other than 0x0000/0x8000 faults | Profile 9 will decode JP next/assign/skip-next/skip-assign (Phase 39) | v1.8 | The command record becomes a control-flow structure, not just a draw tuple. |
| One fixed sprite priority (`PRISA=2`) for the whole surface | Profile 9 will read PR bits from the sprite data and select PRISA-PRISD (Phase 40) | v1.8 | Sprites can sit above and below NBG0 in one frame. |
| Profile-8 exact-equality query only | Profile 9 adds a separate command-profile query; the sprite query stays profile-8-only | v1.8 | Append-only identity; no retroactive profile-8 change. |
| Stale header comments and 57/61 count mismatch | Truth-up in this phase | v1.8 | Docs match the code and the gate. |

**Deprecated/outdated:**
- `include/virtuasaturn/core.h:95-97` "Copied architectural view of the profile-6 master SH-2" — profiles 7 and 8 also expose CPU state.
- `include/virtuasaturn/core.h:553-556` "Profiles 6 and 7: copies the master CPU's architectural state" — omits profile 8.
- `include/virtuasaturn/core.h:571-575` "Direct-load profiles 3, 4, 5 and provisional profile 6" — omits profiles 7 and 8.
- `include/virtuasaturn/core.h:622-631` "Copies the latest completed profile-3, 4 or 5 frame" — omits profiles 6-8.
- `include/virtuasaturn/core.h:435-436` "Profile 7 only" for `vs_vdp2_tile_profile_get` — the predicate admits 8, and will admit 9.
- `README.md:23` "57 tests"; `docs/qualification.md:2425` "Headless count: 57".
- `docs/qualification.md:2416` "`--profile 6|7`" — the CLI accepts `5|6|7` (`src/headless.c:1516-1519`, `:1163`, `:1957`).

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The manual facts in the gate table are correct as cited by the 2026-12-10 memo; this research did not re-fetch the pages. `38-GATE.md` must re-read the five key pages. | Gate fact table | A wrong `SPTYPE`/PR/JP/`CMDLINK` fact freezes into Phase 39/40 and the oracle. Mitigation: the gate record is the authority; if the re-read contradicts, the gate record wins and Phase 39 planning changes. |
| A2 | The phase adds exactly one new CTest (`command_profile_contract`), so the count is 62. | Count cascade | If the plan adds more tests or extends an existing one, the count and every literal differ. Mitigation: compute the count after registration, then update once. |
| A3 | `RUN_SERIAL TRUE` is the minimum isolation that prevents overlap with every test; it may increase aggregate wall time. | BND-03 | If the aggregate exceeds 58 s, the isolation is not viable; record the trigger instead. Mitigation: measure before/after; the requirement permits a recorded trigger. |
| A4 | Extending `is_tile_profile` to 9 should admit profile 9 to `vs_vdp2_tile_profile_get`; the header comment is stale and must be corrected, not the behavior. | CMD-01 / BND-02 | If the intended contract is profile-7-only, the predicate should not be used there. Mitigation: the locked decision says profile 9 satisfies `is_tile_profile`; the comment is the artifact to fix. |
| A5 | `vs_vdp1_sprite_profile_get` stays exact-equality profile 8 and is not extended to 9. | CMD-01 | If it were extended, profile 9 would expose the profile-8 contract and the locked "stays profile-8-only" decision would break. Mitigation: keep the exact equality at `src/core.c:987`. |
| A6 | `CMDLINK` maximum `0x7FFE0` is model policy derived from the 0x80000 VRAM and 0x20 alignment, not a manual-stated value. | Gate fact table | If the manual states a different maximum, the gate record must change it. Mitigation: label `[I]` and record the derivation; re-read `p06_20`. |
| A7 | The Phase 37 sanitizer aggregate (`52.96 s` of 58 s for 61 tests) is the relevant headroom context, separate from the named child's 10 s deadline. | BND-03 | Treating them as one number leads to a bound raise. Mitigation: record both numbers separately. |

## Open Questions

1. **Exact skip-assign semantics.**
   - What we know: `CMDCTRL` bits 14-12 encode 100 skip-next and 101 skip-assign; skip-next ends the table read and is not processed, `CMDLINK` ignored `[S] p06_10`.
   - What's unclear: whether skip-assign uses `CMDLINK` to assign the next table after skipping, and the exact next-address rule.
   - Recommendation: re-read `p06_10`/`p06_20` in `38-GATE.md`; if the page does not state it, label the skip-assign `CMDLINK` use `[I]` model policy and pin it in Phase 39.

2. **Call/return return-target storage.**
   - What we know: nesting by jump call is first level; jump calls in subroutines are prohibited `[S] p06_10`.
   - What's unclear: where the return address is stored, unmatched-return behavior, depth >1.
   - Recommendation: record call/return out with the named blocker; do not implement it in v1.8.

3. **8bpp sprite-to-CRAM mapping.**
   - What we know: `SPCLMD=1` is prohibited with 8-bit/dot `[S] p09_21`; colour mode 100 is 8bpp; transparent 0x00, end code 0xFF.
   - What's unclear: how the 16-bit bank word maps to the 2048-entry CRAM.
   - Recommendation: record 8bpp out with the named blocker; keep profile 9 at 4bpp/16-colour mode 0.

4. **Sanitizer isolation mechanism.**
   - What we know: the child has a 10 s internal deadline; under load it measured 8.8 s vs ~0.6 s idle and timed out at 10.14 s under full-suite sanitizer; it passed 3/3 in isolation at 11.0-11.2 s.
   - What's unclear: whether `RUN_SERIAL` keeps the aggregate under 58 s.
   - Recommendation: measure isolated + full gate; apply `RUN_SERIAL` only if the contention reproduces and the aggregate stays under 58 s; otherwise record the exact trigger.

5. **Profile-9 query field set.**
   - What we know: the query is profile-9 only and additive; the values must trace to the gate record.
   - What's unclear: the exact field names and mask bits (Claude's discretion).
   - Recommendation: mirror the `vs_vdp1_sprite_profile_info` style; include command-record control, priority, inherited profile-8 surface facts and an `unavailable_features` mask.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| CMake | Build/configure | ✓ | 4.4.3 | — |
| CTest | Test runner | ✓ | 4.4.3 | — |
| C compiler (Apple clang / GNU) | Build | ✓ | Apple clang 21.0.0 | — |
| Python 3 | `scripts/check.py`, tests | ✓ | 3.15.2 | — |
| ASan/UBSan runtime | Sanitizer measurement | ✓ (part of clang) | — | Focused `ctest -R` only; no full gate in research |
| Native/AppKit | — | ✗ (not authorized) | — | Not needed; headless-only phase |

**Missing dependencies with no fallback:** none.
**Missing dependencies with fallback:** native/AppKit is not authorized and not needed; the phase is headless-only.

## Validation Architecture

`workflow.nyquist_validation` is `true` in `.planning/config.json`; this section is required.

### Test Framework

| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 + Python 3 `unittest` (3.15.2 observed) |
| Config file | `CMakeLists.txt` (test registration); `scripts/check.py` (selection/deadlines) |
| Quick run command | `ctest --test-dir build/headless -R '^(command_profile_contract|profile6_contract|sprite_profile_contract|qualification_evidence_contract)$' --output-on-failure` |
| Full suite command | `./scripts/check.sh --headless` |
| Sanitizer command | `./scripts/check.sh --headless --sanitize` |

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| BND-01 | `38-GATE.md` has a labelled fact table for the five key facts; 8bpp and call/return out with blockers | doc/static assertion | Add a `test_gate_record_facts` method to `tests/qualification_evidence_contract.py` that reads `38-GATE.md` and asserts the required rows/labels; run `python3 -B tests/qualification_evidence_contract.py` | ❌ Wave 0 (`38-GATE.md` + assertion) |
| BND-02 | No stale `57`, no `--profile 6|7`, header comments name profiles 7/8 | doc/static assertion | Same file: `test_contract_truth_up` greps `README.md`, `docs/qualification.md`, `include/virtuasaturn/core.h` | ❌ Wave 0 (assertion) |
| BND-03 | Sanitizer measurement recorded; no bound raised | observation | `ctest --test-dir build/headless-sanitize -R '^original_graphics_game_contract$'` + one full sanitizer gate; record in `38-GATE.md`/qualification delta | ❌ Wave 0 (measurement record) |
| BND-04 | `docs/qualification.md` has the fixed loop order and `[U]` questions | doc/static assertion | Same file: `test_same_cycle_ordering_doc` asserts the section and order strings | ❌ Wave 0 (assertion) |
| CMD-01 | Profile 9 enum/name/query; profiles 1-8 preserved; profile-6 unknown-id 10 | unit | `ctest --test-dir build/headless -R '^(command_profile_contract|profile6_contract|sprite_profile_contract)$' --output-on-failure` | ❌ Wave 0 (`tests/command_profile_contract.c`) |

### Sampling Rate

- **Per task commit:** the quick run command above.
- **Per wave merge:** `./scripts/check.sh --headless`.
- **Phase gate:** full headless suite green before `/gsd-verify-work`; the sanitizer variant is the focused measurement, not a new bound.

### Wave 0 Gaps

- [ ] `tests/command_profile_contract.c` — covers CMD-01 (enum 9, name, query refusal order, profile-8-only sprite query, profile-6 unknown-id 10, profile-8 preservation).
- [ ] `CMakeLists.txt` registration for `command_profile_contract` (`TIMEOUT 10`, `PASS_REGULAR_EXPRESSION`).
- [ ] `scripts/check.py` `REQUIRED` and `HEADLESS` literal additions.
- [ ] `tests/qualification_evidence_contract.py` count 61→62 and the doc/gate assertion methods.
- [ ] `README.md` and `docs/qualification.md` count updates (57→62).
- [ ] `38-GATE.md` fact table.
- [ ] `docs/qualification.md` Phase 38 delta section (ordering contract + sanitizer record).
- [ ] No framework install needed; CTest/Python already present.

## Security Domain

`security_enforcement` is `true` (ASVS level 1) in `.planning/config.json`; this section is required.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | No authentication surface in the core. |
| V3 Session Management | no | No sessions; opaque handles only. |
| V4 Access Control | no | No access-control boundary; the API is not a sandbox. |
| V5 Input Validation | yes | Profile id admission (`VS_UNSUPPORTED` for unknown), required-pointer-first (`VS_INVALID_ARGUMENT`), output preserved on refusal. |
| V6 Cryptography | no | No cryptography. |

### Known Threat Patterns for the C core/API stack

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Out-of-range profile id reaches a query | Tampering | Exact-equality or predicate gate; return `VS_UNSUPPORTED`; never index an array by the raw id. |
| Null output pointer dereference | Denial of service | Check `out_info == NULL` first; return `VS_INVALID_ARGUMENT`. |
| Output leakage on refusal | Information disclosure | Assign only after both checks; preserve caller storage on refusal. |
| Enum collision / renumbering | Tampering | Append-only enum; never renumber existing values. |
| Unbounded measurement command | Denial of service | `ctest -R` bounded selection; existing 10 s/30 s/58 s/300 s bounds unchanged. |

No new dependency, network access, file write outside the test harness, or privileged operation is introduced.

## Sources

### Primary (HIGH confidence)
- In-repo files read this session: `include/virtuasaturn/core.h` (95-97, 216-233, 435-436, 486-489, 553-556, 571-575, 622-631), `src/core.c` (119-147, 691-735, 983-1019, 2291-2393), `src/headless.c` (1163, 1513-1520, 1957), `CMakeLists.txt` (1-12, 478-485, 789-793), `scripts/check.py` (54-78, 174-178, 314-345), `tests/profile6_contract.c:84`, `tests/sprite_profile_contract.c:1763-1767,1843`, `tests/qualification_evidence_contract.py:873`, `tests/original_graphics_game_runner.py:156,205`, `README.md:23`, `docs/qualification.md:2416,2425`, `docs/api-contract.md:19,22,32,611`, `docs/graphics-profile.md` (283-399).
- `.planning/research/v1.8-scope/SUMMARY.md`, `ROUTE-A-VDP1-COMMAND-LIST.md`, `ROUTE-D-TIMING-MODEL.md`, `ADVERSARIAL.md`.
- `.planning/milestones/v1.7-phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-RESEARCH.md`, `34-GATE.md`.
- `.planning/milestones/v1.6-phases/31-proof-and-closure/31-VERIFICATION.md` (sanitizer disposition); `.planning/milestones/v1.7-phases/32-boundary-process-brakes-and-determinism-floor/32-VERIFICATION.md`, `32-03-SUMMARY.md`.

### Secondary (MEDIUM confidence)
- Manual facts cited via the v1.8 scope memo: VDP1 `p06_10`, `p06_20`, `p06_40`; VDP2 `p09_10`, `p09_20`, `p09_21`, `p11_10`. These were read 2026-12-10 by the memo; this research did not re-fetch them. `38-GATE.md` must re-read the five key pages before any oracle freezes.
- Phase 29/31/32 sanitizer evidence: 8.8 s under load vs ~0.6 s idle; 10.14 s child timeout; 3/3 isolation passes at 11.0-11.2 s; Phase 37 aggregate 52.96 s of 58 s (WR-02).

### Tertiary (LOW confidence)
- None used as a basis for a locked decision. Any training-memory claim about CTest properties is confirmed against the existing `RESOURCE_LOCK` usage in `CMakeLists.txt`; `RUN_SERIAL` is a standard CTest property and should be confirmed with `ctest --show-only=json-v1` after the edit.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing tools observed on the host; no new dependency.
- Architecture / seams: HIGH — every seam was read this session and quoted verbatim.
- Manual facts: MEDIUM — cited to the 2026-12-10 memo, not re-fetched; `38-GATE.md` re-reads them.
- Pitfalls: HIGH — grounded in the v1.7 profile-8 precedent and the Phase 31/32 sanitizer records.
- Sanitizer plan: MEDIUM — the measurement is bounded and evidence-based, but the isolation outcome depends on the host load at execution time.

**Research date:** 2026-12-10
**Valid until:** 2027-01-09 (30 days for the in-repo seams); the manual facts are valid only until the `38-GATE.md` re-read, per AGENTS.md.

## RESEARCH COMPLETE

**Phase:** 38 — Research gate, contract truth-up and profile 9 identity
**Confidence:** HIGH for the in-repo seams; MEDIUM for the manual facts until the gate re-read.

### Key Findings
- Profile 9 repeats the proven profile-8 recipe: append enum 9, extend `is_sh2_profile`/`is_tile_profile`/`is_indexed_profile`, add the name/machine branch, add a required-pointer-first query, move the profile-6 unknown-id literal 9→10, and update the headless count cascade.
- `vs_vdp1_sprite_profile_get` is exact-equality profile 8 and must stay that way; the new `vs_vdp1_command_profile_get` is profile-9-only.
- The preservation digest `0x13d34bad` covers profiles 1-7 and must not change; profile 9 is verified by the new test.
- The sanitizer issue has two numbers: the child's 10 s internal deadline (8.8 s under load vs ~0.6 s idle; 10.14 s timeout under contention) and the aggregate CTest stage (~52.96 s of 58 s in Phase 37). Isolate scheduling only; never raise a bound.
- The same-cycle loop order is already in `src/core.c:2337-2393`; the docs-only contract can quote it verbatim.

### File Created
`/Users/example/projects/virtuasaturn/.planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity/38-RESEARCH.md`

### Confidence Assessment
| Area | Level | Reason |
|------|-------|--------|
| Standard Stack | HIGH | Existing C17/CMake/CTest/Python tools observed; no new package. |
| Architecture | HIGH | Enum, predicates, name switch, query, digest and count seams read and quoted. |
| Pitfalls | HIGH | Grounded in the v1.7 profile-8 precedent and the Phase 31/32 sanitizer records. |
| Manual facts | MEDIUM | Cited to the 2026-12-10 memo; the gate record must re-read the pages. |

### Open Questions
- Exact skip-assign `CMDLINK` semantics; pin in `38-GATE.md` or label `[I]`.
- Whether `RUN_SERIAL` keeps the sanitizer aggregate under 58 s; measure before applying.
- The exact profile-9 query field names/mask bits (Claude's discretion).

### Ready for Planning
Research complete. The planner can now create the Phase 38 PLAN.md files: gate record, profile-9 identity/query + count cascade, contract truth-up, sanitizer measurement/isolation, and the docs-only ordering contract.
