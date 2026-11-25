---
phase: 15-audio-profile-stream-seam-and-oracle-provenance
fixed_at: 2026-11-24T00:55:39Z
review_path: .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-REVIEW.md
iteration: 1
findings_in_scope: 5
fixed: 5
skipped: 0
status: all_fixed
---

# Phase 15: Code Review Fix Report

**Fixed at:** 2026-11-24T00:55:39Z
**Source review:** .planning/phases/15-audio-profile-stream-seam-and-oracle-provenance/15-REVIEW.md (committed `f14df64`)
**Iteration:** 1

**Summary:**
- Findings in scope: 5 (WR-01..WR-05; the orchestrator explicitly scoped in WR-05, a necessity finding)
- Fixed: 5
- Skipped: 0
- Info findings IN-01..IN-05 are out of scope and unchanged. The WR-05 push guard also makes WR-02's `count <= FIFO` invariant hold locally.

## Fixed Issues

### WR-01: Unprefixed global `scsp_*` symbols are now exported from the installed static library

**Files modified:** `src/scsp.h`, `src/scsp.c`, `src/core.c`
**Commit:** e2c28c1
**Applied fix:** Renamed the seven external seam functions to `vs_scsp_reset`, `vs_scsp_tick`, `vs_scsp_would_overflow`, `vs_scsp_pending`, `vs_scsp_first_frame_id`, `vs_scsp_drain` and `vs_scsp_busy`, and updated all 8 call sites in `core.c`. The static `scsp_push_idle` and the `SCSP_FIFO_FRAMES` macro keep the `scsp_` prefix used for the textual-include tests. The header comments state that the functions have external linkage but are not public API. `nm -g --defined-only` on the rebuilt archive shows 0 symbols without the `vs_` prefix (36 with it). `smpc_contract`, `graphics_work_overflow` and `execution_overflow` build and pass. No docs, CMake or `check.py` entry named these functions. File lists in `check.py` and `installed_consumer.py` compute digests at run time, so nothing had to be re-admitted. The optional installed-package `nm` check the review suggested was not added.

### WR-02: The drain's overlap check is sized by `READ_FRAMES_PER_CALL`, but the write is sized by the FIFO count

**Files modified:** `src/core.c`
**Commit:** 877166c
**Applied fix:** Added `_Static_assert(VS_AUDIO_FIFO_FRAMES <= VS_AUDIO_READ_FRAMES_PER_CALL, ...)`. `vs_instance_audio_read` now sizes its overlap check as `min(capacity_frames, VS_AUDIO_FIFO_FRAMES) * 4`, which bounds what the all-or-nothing drain can write. Both constants are 256, so behavior is unchanged. Refusal order is unchanged: NULL, then profile, then overlap, then capacity. The header and `docs/api-contract.md` text ("min(capacity_frames, 256) * 4") is still accurate. Negative control: compiling `core.c` against a scratch header with `VS_AUDIO_FIFO_FRAMES` set to 512 fails on the new assertion.

### WR-03: The oracle "independence" scan is a syntax lint that is easy to get around

**Files modified:** `tests/audio_profile_contract_runner.py`, `docs/audio-profile.md`
**Commit:** a1031ad
**Applied fix:** `check_oracle_source` is still a static AST lint, and it now refuses much more:
- aliased or dotted imports, and from-imports of names outside a per-module allow-list;
- module attributes outside `ORACLE_MODULE_ATTRIBUTES`, the allow-list derived from `oracle.py`'s actual use. This catches `sys.modules` and `pathlib.os`;
- module names used other than as an attribute base;
- `open`, `getattr`, `setattr`, `delattr`, `globals`, `locals`, `vars`, `breakpoint`, `input`, and the names `os`, `subprocess`, `ctypes`, `importlib`, `builtins`, `io`, `shutil` and `socket`;
- dunder names other than `__file__`, `__name__` and `__doc__`, and dunder attributes other than `__name__`;
- frame-introspection attributes and file or path-navigation attributes the oracle does not use;
- any `.parent` other than `pathlib.Path(__file__).resolve().parent`, the oracle's one real filesystem step besides opening paths it is given;
- any str or bytes literal inside `pathlib.Path(...)`;
- literals that contain `include/`, `src/`, `core.h` or `core.c`, or that have a `build`, `src`, `include` or `..` path segment.

`oracle.py` and `program.s` are unchanged, so no manifest or admission digest moved.

The fix adds 15 exact-predicate controls, including the review's four bypass variants:
- `open('include/virtuasaturn/core.h')` is rejected with `oracle_forbidden_name:open`;
- `pathlib.Path('build')/...` is rejected with `oracle_path_literal`;
- `sys.modules.get('subprocess')` is rejected with `oracle_forbidden_attribute:sys.modules`;
- `getattr(__builtins__, '__imp'+'ort__')` is rejected with `oracle_forbidden_name:getattr`.

The runner's control count went from 72 to 87, and all controls pass. A scratch harness ran the previous HEAD runner and the new runner on all four variants: the old one accepted them and the new one rejects them. Mutation checks weakened each new rule set in turn (names, attributes, segments, module attributes, dunders), and each weakening made the runner fail.

The runner docstring no longer says it "proves" anything. It now says the runner lints the oracle's syntax tree, that the lint is not a sandbox, and that code which assembles names or paths at run time could evade it. The preservation-map row in `docs/audio-profile.md` now reads "a static lint of the oracle source (...; not a sandbox)" where it used to say "oracle independence". The review's stronger option, running the oracle in an isolated `python3 -I` child, was not implemented. The oracle still runs in the runner's process, and the docstring says so.

### WR-04: The installed header does not say what unit `cadence_numerator`/`cadence_denominator` use

**Files modified:** `include/virtuasaturn/core.h`
**Commit:** 68eaee5
**Applied fix:** Added a comment on the two fields. It says they are synthetic ticks per audio frame as numerator/denominator, not a sample rate or frames per tick. It says profile 5 reports 512/1 (`VS_AUDIO_TICKS_PER_FRAME`) as synthetic model policy, and that both fields are zero when audio is unavailable. This matches `docs/api-contract.md:30`. The header still compiles cleanly as C99 with `-Wpedantic -Werror`.

### WR-05: Generality without instantiation: the FIFO ring `head` is always 0

**Files modified:** `src/scsp.h`, `src/scsp.c`
**Commit:** 017f54f
**Status:** fixed: requires human verification (necessity finding; removes code and adds a defensive bound)
**Applied fix:** Removed `head` from `vs_scsp` and switched to linear indexing: `fifo[count]` on push and `fifo[i]` on drain. Linear indexing would write out of bounds on an overflowing push, where the old modulo wrapped in bounds. So `scsp_push_idle` now refuses a push when `count >= SCSP_FIFO_FRAMES`. It also does not advance `produced`, which keeps the stored frame IDs contiguous. That path is unreachable behind the `vs_instance_advance` preflight, and the comment says so. A throwaway ASan/UBSan probe in the scratchpad called `vs_scsp_tick` directly for 300 frames' worth of ticks, bypassing the preflight. Results: pending stayed 256 with `first_frame_id` 0, the drain emptied the FIFO, and the next 3 frames got IDs starting at 256. Human check: confirm that refusing (rather than wrapping) is the wanted behavior if a future caller ever ticks without the preflight.

## Verification

All gates ran in the **main checkout** (`workflow.use_worktrees: false`, so no worktree was created), in `build/audio-headless` and `build/audio-headless-san`, both configured with `VS_ENABLE_APPKIT=OFF`. Before each rebuild that could hit a same-second timestamp, the stale `libvirtuasaturn.a`, the `core.c.o`/`scsp.c.o` objects and the dependent executables were deleted. After the last source change every executable's timestamp was later than the change.

- After each fix, a narrow headless selection (`audio_profile_contract`, `profile_contract`, `graphics_work_overflow`, `execution_overflow`, `smpc_contract`) was inspected with `ctest -N` and then run: 5/5 each time.
- Full headless selection: `ctest -N --fixture-exclude-any '.*' -E '^(installed_.*|original_game_contract|appkit_.*)$'` listed 26 tests, none of them installed, native or `original_game_contract`. The run passed 26/26 in 7.61 s.
- Sanitizer build: the same inspected selection passed 26/26 in 22.56 s.
- No installed, AppKit or native test was selected or launched. `./scripts/check.sh` was not run, because it includes installed and native stages.

These checks observe software predicates only (symbols, refusal order, cadence counts, lint rejections). They establish no audible output or hardware behavior.

---

_Fixed: 2026-11-24T00:55:39Z_
_Fixer: Claude (gsd-code-fixer)_
_Iteration: 1_
