# Phase 31: Proof and closure - Context

**Gathered:** 2026-12-09
**Status:** Ready for planning

<domain>
## Phase Boundary

The frozen source passes the mutant ladder, the conditional installed tile observation, preservation digests and the final headless/sanitizer gates, with the unobserved boundary recorded. This phase closes v1.6: it adds the tile mutant ladder, decides the installed tile branch (or records a de-scope), runs the final gates on frozen source, and records the qualification boundary and the 46 -> 47 -> 48 -> 50 -> 51 count.

</domain>

<decisions>
## Implementation Decisions

### Mutant ladder
- Add a copy-tree mutant contract for the tile rules, mirroring `tests/profile6_mutant_contract.py`: copy the source tree, apply one textual mutant at a time, compile and run the owning assertion, and require the assertion to fail. A mutant that fails to compile is a ladder failure, never a pass.
- Named rules to falsify: the 4bpp nibble order, the PNT palette/flip/character fields, the palette index (`palette*16+dot`), the dot-0 transparency, the integer scroll wrap, the per-cell flips, the CHCTLA tile/bitmap selection, and the tile tuple admission.
- Each mutant names its owning test/assertion so a surviving mutant is attributable.

### Installed tile branch
- Extend the installed graphics consumer with a tile branch: a positive literal pixel and a wrong-pixel control, only if the copy payload fits the projected ~28-30 KB headroom and the installed-time budget. If it does not fit, record an explicit de-scope with the measured reason. Do not raise the copy or installed-time bound.

### Final gates and record
- Run `./scripts/check.sh --headless` and `./scripts/check.sh --headless --sanitize` on the frozen source; record preservation digests (the changed-file identities and the source tree state). No time, size or tick-cap bound is raised.
- `docs/qualification.md` records the Phase 31 delta: the mutant ladder result, the installed tile branch or de-scope, the final gate results, the unobserved boundaries (native/AppKit, Saturn hardware timing, retail boot), and the deliberate headless count 46 -> 47 -> 48 -> 50 -> 51 (Phase 31 adds `tile_mutant_contract`).
- The milestone audit follows this phase; this phase does not archive the milestone.

### Decided autonomously
- [Mutant harness] Q: "New file or extend the profile-6 ladder?" → Selected: "A separate tile mutant contract mirroring the profile-6 harness" — keeps the ladders attributable, reversible.
- [Installed branch] Q: "Add the tile branch or de-scope?" → Selected: "Add it if the measured copy/time budget fits; otherwise record a de-scope" — the roadmap's conditional.
- [Frozen source] Q: "What is the frozen source?" → Selected: "The HEAD at the final gate run; record the digests" — matches QUAL-04.
- [Count] Q: "Which count?" → Selected: "51 headless tests (46 -> 47 -> 48 -> 50 -> 51 across the milestone)" — the roadmap's deliberate update. Superseded 2026-12-09: Phase 31 adds `tile_mutant_contract`, so the earlier "50 headless tests (46 -> 47 -> 48 -> 50)" wording is superseded by 51 / 46 -> 47 -> 48 -> 50 -> 51.

### Claude's Discretion
- Exact mutant set, installed-branch placement and digest format.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `tests/profile6_mutant_contract.py` (copy-tree mutant harness), `tests/installed_consumer.py` and `tests/installed_graphics_contract.py`/`installed_graphics_public`.
- `tests/tile_plane_contract.c` (18 cases), `tests/fixtures/original-tile-game/` and `tests/tile_oracle_self_check.py`.
- `src/vdp2.c` tile decode/render; `src/core.c` CHCTLA dispatch and composition.
- `scripts/check.py` gates; `docs/qualification.md`.

### Established Patterns
- Copy-tree mutants with owning assertions; compile failure is a failure.
- Installed consumer positive + wrong-pixel controls; measured copy/time budgets.
- Qualification records with explicit unobserved boundaries.

### Integration Points
- `CMakeLists.txt`, `scripts/check.py` (registration/count), `docs/qualification.md`.
- `tests/installed_consumer.py` for the tile branch.

</code_context>

<specifics>
## Specific Ideas

- Keep the mutant ladder's owning assertion explicit per rule so a survivor is attributable.
- Record the installed copy payload measurement before deciding the branch.

</specifics>

<deferred>
## Deferred Ideas

- Milestone audit, archive and cleanup (post-phase lifecycle).
- v1.7 per-dot priority, indexed sprites, other tile modes.

</deferred>
