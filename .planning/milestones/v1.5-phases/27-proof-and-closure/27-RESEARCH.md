# Phase 27: Proof and closure — Research

**Researched:** 2026-12-09
**Domain:** Original SH-2 guest proof, compiled-C oracle, installed headless observation, twelve-mutant sensitivity ladder, five-guest throughput and the profile-6 interrupt API closure
**Confidence:** HIGH for repo integration and the existing source facts; MEDIUM-HIGH for the guest programs, the mutation harness and the headless count; LOW/U for the compiled-C `interrupt_handler` path and the exact public "named source policy" shape

**Labels:** `[S]` source fact (manual section/page, via the 2026-12-08 `SOURCE-RECHECK.md` recheck); `[O]` repo observation (`file:line`, with the discrete value quoted verbatim); `[I]` inference/recommendation; `[U]` unknown. Every in-repo value quoted below was read this session. No build, test, app or hardware was run, and no source file was edited. The primary manual PDFs were not re-downloaded this session; the manual facts are the dated recheck. External search providers are disabled in `.planning/config.json` (`brave_search`, `exa_search`, `firecrawl`, `tavily_search`, `ref_search`, `perplexity`, `jina` all false), so no external fetch was used.

<user_constraints>

## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Original assembly guest
- New fixture `tests/fixtures/profile6-interrupt/` with an original GNU-assembled `program.s` and `expected.json`; the guest sleeps, wakes per frame, counts HBlanks, marks one line with Timer 0 and completes with literal counters. — **Reversibility:** reversible — new test fixture.
- The guest runs through a C contract that calls `vs_instance_advance` in chunks of at most 4096 ticks; the public runner is used only for fragments below its 200,000-tick cap. — **Reversibility:** reversible — test vehicle.
- Build with the kernels builder or a new bounded script, not the tracer builder (its effective cap is 55,000 B). — **Reversibility:** reversible — build script choice.
- The fixture is original and rights-cleared; no protected assets, no third-party program. — **Reversibility:** reversible — provenance.

#### Compiled-C guest
- Additive compiled-C guest using the existing pinned sh-elf GCC; it sleeps/wakes and produces a distinct literal result, cross-checked against the assembly guest's counters. — **Reversibility:** reversible — additive oracle.
- The compiler stays test-only, uncommitted and in ignored build trees; no new dependency. — **Reversibility:** reversible — existing toolchain.
- If the compiled-C path is unreliable, keep it additive and the assembly guest remains the required deliverable. — **Reversibility:** reversible — fallback.

#### Installed consumer and identities
- Extend the installed profile-6 consumer to exercise the interrupt path through the installed public header; re-record the bound header/archive identities because the public header and archive change. — **Reversibility:** reversible — installed observation.
- Use the headless `--no-native` route; the native installed consumer remains not run. — **Reversibility:** reversible — authority boundary.
- Profiles 1-5 digests and profile-6 exception words stay byte-identical. — **Reversibility:** reversible — preservation invariant.

#### Mutants
- Implement the twelve required mutants: wrong vector, inverted mask, accept-in-slot, missing inhibit, T0C off-by-one, no wake, no IST clear, wrong HBlank count, clear-all-IST-bits, masked event dropped, same-tick order reversed, clear-only-on-mask-change. — **Reversibility:** reversible — test harness.
- Use a bounded mutation runner that patches the source, compiles and runs the owning test, and expects failure; in-contract sensitivity assertions may cover the mutants that are cheaper to express that way. — **Reversibility:** reversible — test harness.
- The headless count may rise to accommodate the new tests; update `scripts/check.py`, `tests/qualification_evidence_contract.py` and the prose counts deliberately. No time, size or tick-cap bound is raised. — **Reversibility:** reversible — deliberate count update.

#### Throughput and API closure
- Measure five-guest throughput before and after on the final source with identical output digests; no speed claim. — **Reversibility:** reversible — measurement.
- The interrupt profile reports `interrupts_available=1`, `hardware_timing_qualified=0`, a named raster/source policy and the not-modelled mask; the work query publishes raised/accepted counts per source, sleep ticks and last line; no new stop reason or status. — **Reversibility:** reversible — existing API.
- The one-way name `direct-load-sh2-provisional` is unchanged; the provisional feature condition (interrupts unavailable) is resolved. — **Reversibility:** one-way — the name is an owner decision; the feature condition is the milestone exit.
- Bind W4 (oracle-coverage) with the evidence closure; WR-01 remains deferred with its trigger. — **Reversibility:** reversible — evidence binding.

#### Verification
- New assembly and compiled-C guest tests, the mutant ladder, the installed observation and the throughput comparison; keep the partition case. — **Reversibility:** reversible — test suite.
- All evidence headless and non-canonical; the security audit closes on the frozen source. — **Reversibility:** reversible — authority boundary.

#### Decided autonomously
- [Guest] Q: "New fixture or reuse?" → Selected: "New `tests/fixtures/profile6-interrupt/` with original `program.s` and `expected.json`." — new test fixture.
- [Guest] Q: "Which runner?" → Selected: "A C contract in <=4096-tick chunks; the public runner only for fragments." — test vehicle.
- [Guest] Q: "Which builder?" → Selected: "The kernels builder or a new bounded script; not the 55,000 B tracer builder." — build script choice.
- [Compiled-C] Q: "Required or additive?" → Selected: "Additive; the assembly guest is required." — oracle fallback.
- [Installed] Q: "Native or headless?" → Selected: "Headless `--no-native`; re-record the bound identities." — authority boundary.
- [Mutants] Q: "How are the twelve implemented?" → Selected: "A bounded mutation runner plus in-contract sensitivity assertions where cheaper." — test harness.
- [Count] Q: "Keep 44?" → Selected: "May rise; update the gate literals deliberately; no bound raised." — deliberate count update.
- [Throughput] Q: "Before/after source?" → Selected: "Phase 23 baseline vs the final source; identical output digests; no speed claim." — measurement.
- [API] Q: "Does the name change?" → Selected: "No; resolve the feature condition only." — one-way owner decision.

### Claude's Discretion

None — every question was technical or already owner-approved.

### Deferred Ideas (OUT OF SCOPE)

- Native/AppKit authority, hardware timing, retail/firmware boot and audio remain unobserved.
- WR-01 remains deferred with its trigger (native authority not granted).

</user_constraints>

## Project Constraints (from CLAUDE.md)

- Read the root `AGENTS.md` and `.planning/AUTONOMY.md` before phase work; project-owned GSD decisions and state are authoritative once created. Dated research must be rechecked before it becomes a requirement or support claim.
- Preserve the headless verification boundary: `./scripts/check.sh --headless` (with `--sanitize` for the focused sanitizer). No native/AppKit run, no `ctest` on an AppKit-ON tree, no `--native`, and no installed-validator launch. Native authority is not granted.
- Do not raise any time, size or tick-cap bound. The 4096-tick per-call cap, the three 200,000-tick caps, the 300 s headless deadline, the 58 s canonical deadline (not claimed here), the 40 s installed overall limit (36 s owner trigger) and the 10 s minimum CTest timeout all stay unchanged. The headless test-count literal is updated deliberately only when a test is added.
- The compiler is test-only, uncommitted and built in ignored trees. No new runtime dependency or third-party test program.
- Keep source facts, project observations, inference, recommendations and unknowns separate; a passing test proves only what that check observes. All Phase 27 evidence is headless and non-canonical.
- Original fixtures only; no protected assets or third-party guest programs.
- Every phase has an explicit security audit step; autonomous execution does not run one by itself.

<phase_requirements>

## Phase Requirements

| ID | Description (from `REQUIREMENTS.md`) | Research support |
|----|--------------------------------------|------------------|
| API-01 | The interrupt profile reports `interrupts_available=1`, `hardware_timing_qualified=0`, a named raster and source policy, and a not-modelled mask covering slave CPU, NMI, SMPC, SCU DMA and sprite-end; a work query publishes raised and accepted counts per source, sleep ticks and last line; no new stop reason or status is added. | The metadata and work query already exist (Phase 24-26); the missing "named source policy" is a public enum/field, plus docs. Contract rows in `profile6_contract`/`scu_raster_contract` and the installed capability assertion. |
| GAME-01 | An original GNU-assembled guest sleeps, wakes per frame, counts HBlanks, marks one line with Timer 0 and completes with literal counters; it runs through a C contract that calls `vs_instance_advance` in chunks of at most 4096 ticks, with the public runner used only for fragments below its 200,000-tick cap. | New `tests/fixtures/profile6-interrupt/` fixture, a kernels-builder mode, a public-API C contract, and a sub-200,000-tick runner fragment. |
| QUAL-01 | Profiles 1-5 digests and the profile-6 exception words are byte-identical to v1.4; the installed profile-6 public observation is unchanged; its bound header and archive identities are re-recorded because the public header and archive change. | Existing digest contracts + `profile6_guest_proof`; the installed `--no-native` route keeps the `profile6_state` record and adds an interrupt record; the harness computes the new identities. |
| QUAL-02 | Each required mutant fails its owning test: wrong vector, inverted mask, accept in slot, missing inhibit, T0C off by one, no wake, no IST clear, wrong HBlank count, clear-all-IST-bits, masked event dropped, same-tick order reversed and clear-only-on-mask-change; a simultaneous-source test shows HBlank accepted while Timer 0 remains pending. | New bounded mutation harness patching `src/scu.c`/`src/core.c`/`src/sh2.c`, compiling and running `scu_raster_contract`; the existing `scu_accounting_ist_case` already pins the simultaneous-source rule. |
| QUAL-03 | Five-guest throughput is measured before and after on the final source with identical output digests; no speed claim is made. | `scripts/capture_cpu_baseline.py qual01` against the retained baseline, run on a clean committed source; new normalized record in the phase directory. |

</phase_requirements>

## Summary

Phase 27 is the **proof and closure** half of the interrupt milestone. The code is already in place: profile-6 synthetic raster and SCU registers (Phase 24), production acceptance/frame/RTE (Phase 25), and frame-scoped SLEEP wake plus partition invariance (Phase 26). Phase 27 adds no new device or CPU semantics. It adds the evidence that the existing semantics are exercised by real guest programs, sensitive to the twelve named mutations, observable through the installed public package, and not a throughput regression for profiles 1-5. It also closes the public contract: a named raster/source policy, the already-resolved provisional feature condition, and the W4 oracle-coverage binding.

The work splits into five independent evidence lanes: (1) an original GNU-assembled guest that sleeps, wakes on HBlanks, marks line 100 with Timer 0, and completes after two frames with literal counters, driven through a public-API C contract in <=4096-tick chunks and observed as a sub-200,000-tick fragment through the developer runner; (2) an additive compiled-C guest built with the pinned sh-elf GCC, producing a distinct marker but the same HBlank/VBlank/Timer counters; (3) an installed `--no-native` observation of the interrupt path through the installed public header, with the existing `profile6_state` record kept byte-identical and the header/archive identities re-recorded; (4) a bounded mutation harness that patches one source anchor per mutant, recompiles `scu_raster_contract`, and requires the owning assertion to fail; (5) the five-guest throughput comparison against the retained baseline with identical output digests. API-01, W4 and the docs/qualification record close last on the frozen source, followed by the independent security audit.

The main risks are mechanical and concentrated. The C guest's `interrupt_handler` attribute is unverified (`[U]`) and stays additive. The mutant harness must copy the textual-include contract into a scratch tree rather than compile the real sources. The throughput script only accepts an output under `build/phase23-qualification/` and requires clean committed measurement sources, so it must run last. The headless count moves from 44 to **46**, and every current literal/prose location must be updated deliberately.

**Primary recommendation:** add `profile6_interrupt_contract` (public-API C contract) + one `profile6_interrupt_guest` CTest (kernels-builder mode that assembles the fixture, builds the additive C guest, runs the contract on both, and runs one runner fragment), add one `profile6_mutant_contract` CTest (twelve source-patch mutants against `scu_raster_contract`), extend the installed consumer with a new `--profile6-interrupt-state` mode on the `--no-native` route while leaving `profile6_state` unchanged, bind `oracle-coverage.json` in `scripts/check.py` (W4), and run the throughput comparison last on the committed source.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Original guest fixture and provenance | Repo test fixture (`tests/fixtures/profile6-interrupt/`) | Builder (`scripts/build_sh2_kernels.py`) | The fixture is authored source + pinned expected values; the builder admits the pinned toolchain and checks layout/symbols. |
| Guest execution (GAME-01) | Public C contract (test executable) | Core tick loop / public API | The contract is a public-API consumer; the machine owns time and acceptance. |
| Compiled-C oracle | Test-only toolchain + builder | C contract | Additive; produces a distinct literal result cross-checked against the assembly counters. |
| Installed observation | Installed consumer (`tests/installed/consumer.c`) | Installed harness (`tests/installed_consumer.py`) | The consumer links the installed archive and includes the installed header; the harness binds identities and validates the record. |
| Mutation sensitivity | Host compiler (`/usr/bin/cc`) + harness | Owning contract (`tests/scu_raster_contract.c`) | The harness patches a source anchor, compiles the owning test and requires its assertion to fail. |
| Throughput | Measurement driver (`scripts/capture_cpu_baseline.py`) | Public throughput guest | The driver runs the five fixed guests and compares normalized outputs to the retained baseline. |
| Public contract closure | Public header + `docs/api-contract.md` | `profile6_contract` / `scu_raster_contract` | The profile metadata and queries are the public surface; the docs state the claim boundary. |
| Evidence closure (W4) | `scripts/check.py` | `docs/qualification.md` | The gate binds the oracle-coverage report digest; the qualification record cites it. |

## Standard Stack

### Core
| Library | Version | Purpose | Why Standard |
|---------|---------|---------|--------------|
| C17 (project compiler) | AppleClang 21.0.0.21000101 (documented) | Core, contracts, C guest | Existing project language; libc only. `[O] docs/qualification.md:70-79` (not re-probed). |
| CMake / CTest | 4.4.3 (documented) | Build and test registration | Existing gate. `[O] docs/qualification.md:70-79`. |
| Python 3 | 3.14.4 (documented) | `scripts/check.py`, builder, mutation harness | Host orchestration only. `[O] docs/qualification.md:70-79`. |
| Pinned sh-elf GCC | `xgcc (GCC) 16.2.0` | Test-only assembly and compiled-C guest | Existing pinned toolchain; `[O] scripts/build_sh2_kernels.py:92` — `GCC_VERSION_LINE = "xgcc (GCC) 16.2.0"`. Uncommitted, ignored build tree. |

### Supporting
| Library | Version | Purpose | When to Use |
|---------|---------|---------|-------------|
| Existing `scripts/build_sh2_kernels.py` | current (132,963 B) | Tool admission, assemble/link/objcopy, symbol/layout checks, report publication | Extend with one new guest mode; do not duplicate the admission recipe. |
| Existing `tests/kernel_runner.c` / `tests/scu_raster_contract.c` | current | Runner and white-box contract patterns | Model the new C contract and the mutant harness on them. |
| Existing `tests/illegal_slot_mutation_contract.py` | current (144 lines) | Mutation-runner precedent | Reuse the confined-path, compile-and-run, exact-failure pattern. |
| Existing `tests/installed_consumer.py` / `tests/installed/consumer.c` | current | Installed observation and identity binding | Add one mode; do not change the existing `profile6_state` record. |

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Extend `scripts/build_sh2_kernels.py` with one guest mode | A new bounded builder script | A new script duplicates the pinned-tool admission and layout checks; the kernels builder is not under the tracer builder's 55,000 B effective cap. |
| Public-API C contract | A white-box contract that textual-includes `src/*.c` | The white-box form cannot be mutated cleanly and does not prove the public route; GAME-01 names `vs_instance_advance`. |
| One new guest CTest (assembly + C guest + fragment) | Two or three CTests | One test keeps the count at 46; splitting raises it and duplicates the builder run. |
| Copy-tree mutation harness | In-contract comparator controls only | QUAL-02 requires each mutant to fail its owning test; comparator controls do not patch the source. |

**Installation:** none. No external package or runtime dependency is added.

**Version verification:** the project toolchain versions are documented at `docs/qualification.md:70-79`; the sh-elf compiler version is pinned at `scripts/build_sh2_kernels.py:92`. They were not re-probed this session (no build was run). Training-data versions are not used as a claim.

## Package Legitimacy Audit

Not applicable: this phase installs no external package and adds no dependency. It uses the existing C17/CMake/CTest/Python toolchain and the already-pinned test-only sh-elf GCC. The package-legitimacy gate is not run.

## Architecture Patterns

### System Architecture Diagram

```
repo fixture + builder                         public C contract                retained evidence
-------------------------                     -----------------                ----------------
tests/fixtures/profile6-interrupt/            tests/profile6_interrupt_contract.c
  program.s  (original, GNU as)  --assemble-->  image  --load--> vs_instance
  expected.json (literal words)                 |                       |
                                                +--> vs_instance_advance(<=4096) chunks
                                                |       SCU raster -> acceptance -> wake -> CPU
                                                +--> vs_instance_read_memory (result words)
                                                +--> vs_instance_interrupt_work_get
                                                +--> vs_instance_get_cpu_state
                                                |
tests/kernels/profile6_interrupt.c --pinned GCC--> image (additive)
                                                |
virtuasaturn-sh2-run --ticks <200000> --memory 0x06020000:N   (fragment only)

mutant harness (host cc)                       installed --no-native route
------------------------                       ---------------------------
scu_raster_contract + one patched source  -->  installed-consumer --profile6-interrupt-state
  expect the owning assertion to fail            (installed header + archive)
                                                 -> record validated by installed_consumer.py
                                                 -> header/archive identities re-recorded

throughput (last, clean committed source)
scripts/capture_cpu_baseline.py qual01 --compare retained baseline
  -> five-guest digests identical; no speed claim
```

### Recommended Project Structure

```
tests/
├── fixtures/profile6-interrupt/
│   ├── program.s            # original GNU-assembled guest
│   ├── expected.json        # layout, word order, literal words, final CPU, counters
│   └── README.md            # provenance, rights, design and tick derivation
├── kernels/profile6_interrupt.c   # additive compiled-C guest (or tests/guest/)
├── profile6_interrupt_contract.c  # public-API C contract (new CTest executable)
├── profile6_mutant_contract.py    # twelve-mutant bounded harness
├── scu_raster_contract.c          # EXTEND: source-policy query, simultaneous-source row
├── installed/consumer.c           # EXTEND: --profile6-interrupt-state (existing record unchanged)
└── installed_consumer.py          # EXTEND: validate the new record, bind identities
scripts/
├── build_sh2_kernels.py           # EXTEND: one guest mode (assemble + C guest + contract + fragment)
└── check.py                       # EXTEND: two new HEADLESS names; bind oracle-coverage.json (W4)
docs/
├── api-contract.md                # Phase 27 profile contract; close "installed qualification remains Phase 27"
└── qualification.md               # Phase 27 delta, counts, cost rows, W4, Unobserved
```

### Pattern 1: Public-API contract over a fixture image
**What:** The C contract creates profile 6, loads the raw image at `0x06004000`, advances in <=4096-tick chunks until a non-budget stop, then reads the result block, CPU state and work query. It never includes `src/*.c`.
**When to use:** GAME-01 and the additive C guest.
**Why:** It proves the public route and keeps the contract compilable against the installed archive (the same pattern the installed consumer uses).

### Pattern 2: Builder-owned fixture admission
**What:** Extend `scripts/build_sh2_kernels.py` with one mode that admits the pinned toolchain, assembles `program.s`, links with `tests/fixtures/sh2-tracer/workram-h.ld`, runs `objcopy`, checks `elf32-sh`/`sh2`/entry, checks section names and symbols against `expected.json`, builds twice for reproducibility, then runs the contract and the runner fragment.
**When to use:** the guest CTest; skip 77 when the pinned toolchain is absent.
**Why:** The existing `profile6_guest_proof` mode already implements every check; the new mode is a sibling, not a new script.

### Pattern 3: Copy-tree source mutation
**What:** The mutant harness copies `tests/scu_raster_contract.c` and the five `src/*.c` sources plus `include/` into a scratch tree under `build/`, applies exactly one literal patch, compiles with `/usr/bin/cc`, and requires the owning assertion to fail.
**When to use:** all twelve QUAL-02 mutants.
**Why:** `scu_raster_contract.c` textual-includes `../src/core.c` etc. (`[O] tests/scu_raster_contract.c:4-8` — `#include "../src/core.c"`), so the illegal-slot pattern of passing a mutant `.c` on the command line does not apply.

### Pattern 4: Additive installed mode
**What:** Add `--profile6-interrupt-state` beside `--profile6-state`; both are launched only under `--no-native`. The new record is validated by a new expected function; the old record and its expected function are untouched.
**When to use:** the installed observation.
**Why:** QUAL-01 requires the existing profile-6 public observation to be unchanged while the interrupt path is exercised.

### Anti-Patterns to Avoid
- **Reusing the public runner for the full guest:** its cap is 200,000 ticks (`[O] src/sh2_run.c:39` — `#define VS_RUN_TICK_LIMIT UINT64_C(200000)`), below one 269,312-tick frame.
- **Compiling the real `src/*.c` for a mutant:** the contract's textual includes resolve to the real tree; copy the tree instead.
- **Mutating the existing `profile6_state` record:** it is the QUAL-01 preservation invariant.
- **Changing the profile name or adding a stop reason/status:** both are one-way/forbidden.
- **Running the throughput measurement before the source is committed:** the driver refuses dirty measurement sources (`[O] scripts/capture_cpu_baseline.py:1053-1057` — `git status --porcelain` on `MEASUREMENT_SOURCE_FILES`).
- **Writing the throughput record outside `build/phase23-qualification/`:** the output root is hard-coded (`[O] scripts/capture_cpu_baseline.py:968-977`, `QUALIFICATION_OUTPUT = build/phase23-qualification`).
- **Using the C guest as required:** it is additive; a failed compiler path must not fail the phase.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Toolchain admission and assembly | A new assembler/linker driver | `scripts/build_sh2_kernels.py` `admit()`/`build_profile6_assembly()` | Pinned paths, digests, versions, double-build reproducibility and symbol checks already exist. |
| Guest tick loop | A custom scheduler | `vs_instance_advance` in <=4096 chunks | The API enforces the per-call cap (`[O] include/virtuasaturn/core.h:12` — `VS_DIRECT_LOAD_TICKS_PER_CALL UINT64_C(4096)`) and owns acceptance/wake. |
| Result and CPU observation | A new white-box accessor | `vs_instance_read_memory`, `vs_instance_get_cpu_state`, `vs_instance_interrupt_work_get` | Public, bounded, tested. |
| Mutation process control | `subprocess.run(shell=True)` | The `illegal_slot_mutation_contract.py` pattern: argv, process group, timeouts, bounded output | Existing security-reviewed pattern. |
| Installed identity binding | A new hashing path | `tests/installed_consumer.py` pre-build identities and publication checks | Already binds header/archive/executable and re-reads at publication. |
| Throughput measurement | A new benchmark | `scripts/capture_cpu_baseline.py qual01` | Fixed five guests, retained baseline, digest equality, atomic publish, no speed claim. |
| W4 binding | A new evidence format | `scripts/check.py` artifact digest (the proof-report analogue) | `[O] scripts/check.py:485-489` already binds `profile6-proof/profile6-proof.json`. |

**Key insight:** the hard parts are the guest's deterministic tick arithmetic, the copy-tree mutation harness and the sequencing of the clean-source measurement; every other piece already exists and should be reused.

## Focus Question Answers

### 1. The original assembly guest

**Program design [I].** Image base `0x06004000`, VBR `0x06004100`, result block `0x06020000` (17 words), stack `0x06100000`. The guest:
1. Sets SP/VBR, clears 17 result words, sets SR 0, writes `IMS = 0x0000BFF1` (VBlank-IN masked; VBlank-OUT, HBlank-IN and Timer 0 enabled), `T0C = 101` (mark line 100; the counter increments before the compare, so `T0C = N` fires at line `N - 1`), `T1MD = 1`.
2. Sleeps in a loop; the instruction after `SLEEP` is a `BRA` to a check that reads a done word and loops back.
3. Handlers at `VBR + 4*n` (the **vector entries** are at `0x06004200/204/208/20C`; place the handler **code** after the table, e.g. `0x06004300`):
   - VBlank-IN (`0x40`, level 15): should never run; writes an error marker and halts (defence against a mask bug).
   - VBlank-OUT (`0x41`, level 14): increments the frame count; on frame 2 sets the done word.
   - HBlank-IN (`0x42`, level 13): increments the HBlank counter.
   - Timer 0 (`0x43`, level 12): increments the Timer counter and writes a literal marker (e.g. `0x54304D4B`).
4. On done: writes the completion marker, sets SR `0xF0` (I=15) and executes a terminal `SLEEP`.

**Why this shape works [S]/[O]/[I]:**
- `IMS = 0xBFF1` is the only kind of value admitted: the window requires the upper bits to stay `0x0000BFF0` (`[O] src/scu.c:124` — `if ((value & UINT32_C(0xfffffff0)) != UINT32_C(0x0000bff0))`), so only the low nibble is writable.
- The tick-0 VBlank-OUT is cleared by the staged IMS write at the next tick (`[O] src/scu.c:36-40` — `s->ims = s->pending_ims; s->ist &= s->ims;`), so the first counted VBlank-OUT is at tick 269,312.
- HBlank is at line tick 768 and Timer 0 increments before the compare (`[O] src/scu.c:55-65`), so `T0C = 101` fires at line 100, phase `100*1024 + 768 = 103168`, and again one frame later. (`T0C = N` fires at line `N - 1`: `T0C = 1` first fires at tick 768, the line-0 HBlank; `[O] tests/scu_raster_contract.c:71-77`.)
- VBlank-OUT is always wakeable at the closing boundary (`[O] src/scu.c:170-177` comment and the predicate), so a guest that masks VBlank-IN and sleeps after line 224 is still woken by VBlank-OUT. The guest must enable VBlank-OUT or sleep early; this design does both.
- The simultaneous-source rule is exercised naturally: at the Timer 0 tick the HBlank (level 13) is accepted first and the Timer 0 (level 12) remains pending until after `RTE` restores SR to 0.

**Literal counters [I].** Two frames: HBlank = 526 (263 x 2), VBlank-OUT = 2, Timer 0 = 2, completion marker and a distinct Timer marker. The work query should report `raised[TIMER0] == 2`, `accepted[TIMER0] == 2`, `accepted[HBLANK] == 526`, `accepted[VBLANK_OUT] == 2`, and the disjoint invariant `total_ticks == instructions + accepted_total + sleep_ticks` (`accepted_total = 530`). The exact final PC and `sleep_ticks` are derived from the model and pinned in `expected.json`; do not guess them in the plan.

**Builder placement [O]/[I].** Extend `scripts/build_sh2_kernels.py` with a sibling of `mode_profile6_proof` (`[O] scripts/build_sh2_kernels.py:1607-1754`). It already has the exact assemble/link/objcopy/objdump recipe (`[O] :1546-1584`), the symbol/layout checks and the double-build reproducibility check. Do not use the tracer builder: its effective cap is 55,000 B and it is not the kernels builder.

**C contract [O]/[I].** New `tests/profile6_interrupt_contract.c`, linked against `virtuasaturn`, using only the public header:
- `vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, ...)`
- `vs_instance_load_direct(instance, image, size, 0x06004000, 0x06004000)` (`[O] include/virtuasaturn/core.h:420-424`)
- loop: `vs_instance_advance(instance, 4096, &r)` until `r.stop_reason` is `WAITING_FOR_INTERRUPT` or `GUEST_FAULT`, with a deterministic total of 2 frames + 1 frame margin (807,936 ticks); the total is a harness run length, not a raised cap.
- read the 17 result words (`vs_instance_read_memory`, `[O] :447-450`), the CPU state (`[O] :406`) and the work query (`[O] :256-258`); print one JSON line.
- Refuse a call budget > 4096 and any `VS_LIMIT_EXCEEDED`.

**Fragment through the public runner [I].** Run `virtuasaturn-sh2-run --image <bin> --ticks N --memory 0x06020000:16`, with `N` chosen just after the Timer 0 entry so the handler's marker store has executed. The HBlank at phase 103,168 is accepted on that tick and Timer 0 remains pending; Timer 0 is accepted on the next tick, and the handler's first instruction (the marker store) runs one tick later. Derive the exact `N` from the model's tick indexing and pin the memory words; do not use a guessed number. The fragment stays below the 200,000 cap.

### 2. The compiled-C guest

**Build [O]/[I].** Add `tests/kernels/profile6_interrupt.c` (or `tests/guest/profile6_interrupt.c`), compiled with the same pinned recipe as the kernels: `-m2 -mb -O2 -ffreestanding -fno-builtin -fno-pic -fno-asynchronous-unwind-tables -fno-ident`, linked with `tests/kernels/crt0.S` and `libgcc.a` (`[O] scripts/build_sh2_kernels.py:279-281, 675-694`). Add a dedicated `build_compiled_guest()` path rather than reusing the kernel mnemonic check.

**Program [I].** `kernel_main` writes four handler addresses into a WorkRAM vector table (e.g. `0x06001000`), sets VBR to it, writes IMS/T0C/T1MD through `volatile` pointers, sets SR 0 with inline `ldc`, and loops `__asm__ volatile("sleep")` + a done-word check. Handlers are C functions declared `__attribute__((interrupt_handler))`; each increments its counter in the result block and returns (the attribute emits `rte`). Use no writable globals (the linker script admits only `.text`/`.rodata`; `[O] scripts/build_sh2_kernels.py:286` — `EXPECTED_SECTIONS = frozenset({".text", ".rodata"})`).

**Distinct result [I].** Same HBlank/VBlank/Timer counts as the assembly guest (526/2/2) but a distinct completion marker (e.g. `0x432B4D4B`). The builder cross-checks `c.hblank == assembly.hblank` and `c.vblank_out == assembly.vblank_out`, while requiring the markers to differ.

**Risks and fallback [U]/[I].**
- `[U]` Whether the pinned GCC 16.2 SH backend accepts `interrupt_handler` and emits a frame compatible with the model's `RTE`. Verify at execution with a minimal handler build before writing the full guest.
- `[U]` Whether the C guest fits the applicable image cap. The kernel proof's cap is 4096 B (`[O] scripts/build_sh2_kernels.py:85` — `IMAGE_MAX_BYTES = 4096`); the direct-load cap is 65,536 B (`[O] include/virtuasaturn/core.h:11` — `VS_DIRECT_LOAD_IMAGE_CAPACITY ((size_t)65536)`). The C guest is a guest, not a kernel; use the 65,536 B direct-load cap and record that choice rather than raising the kernel cap.
- **Fallback:** if the attribute or the build is unreliable, keep the C guest additive and record a skipped-additive status; the assembly guest remains the required deliverable. Do not let an additive failure fail `profile6_interrupt_guest`.

### 3. The installed consumer

**What to add [O]/[I].** A new `--profile6-interrupt-state` mode in `tests/installed/consumer.c`, launched only when `--no-native` is set (the existing `--profile6-state` launch is at `[O] tests/installed_consumer.py:1067-1093`). The mode:
- creates profile 6, loads a hand-encoded guest (like `profile6_state`, `[O] tests/installed/consumer.c:388-447`) with `IMS = 0xBFF1`, `T0C = 1`, `T1MD = 1`, a vector table, a handler that increments a WorkRAM counter and `RTE`s, and a `SLEEP` loop;
- advances in <=4096 chunks to the first HBlank wake and the following handler/RTE;
- asserts `accepted[HBLANK] == 1`, the handler counter, the work query's `last_line`, and a `sleep_ticks` literal derived from the setup length (the SLEEP tick is later than 0 because of the IMS/T0C/T1MD writes; `sleep_ticks` is `768 - (sleep_tick + 1)` under the Phase 26 disjoint accounting — derive it, do not assume 767);
- prints a new closed record (e.g. `profile6-interrupt-state`) with literal fields.

**Identities bound and re-recorded [O].** The existing `profile6_public` record binds `header_sha256` and `archive_sha256` (`[O] tests/installed_consumer.py:86-105`), computed pre-build and compared to the sources and published artifacts (`[O] :1071-1093, 1161-1181`). The Phase 27 header change (API-01) and archive change mean those values change; the harness computes them, so no literal digest is updated. The qualification record must cite the new values from `installed-headless.json`. The existing `profile6_state` expected record (`[O] tests/installed_consumer.py:73-83`) is **not** changed.

**Route [O].** The headless route is `python3 -B tests/installed_consumer.py ... --no-native` (plain) and `--no-native --sanitize`; it writes `installed-headless.json` (mode headless/headless-sanitize, canonical false) and is not registered in CTest (`[O] AGENTS.md` headless boundary section; `[O] README.md:110-115`). The 40 s overall limit and 36 s owner trigger are unchanged.

### 4. The twelve mutants

**Harness [O]/[I].** New `tests/profile6_mutant_contract.py`, modeled on `tests/illegal_slot_mutation_contract.py` (`[O] :16-19` fixed anchors and flags; `:104-134` patch, compile, run, exact failure; `:119-121` the `--sanitize` compile flags). Because `scu_raster_contract.c` textual-includes the sources (`[O] tests/scu_raster_contract.c:4-8`), the harness must copy the contract, `src/core.c`, `src/scu.c`, `src/sh2.c`, `src/sh2_decode.c`, `src/scsp.c` and `include/` into a scratch tree under `build/` and compile the copied contract. Register the CMake `--sanitize` argument from `VS_ENABLE_SANITIZERS` as the illegal-slot registration does (`[O] CMakeLists.txt:421-430`).

**Mutant map [O].** Each row is one literal patch and the owning assertion. Anchors must be unique; the executor verifies the occurrence count before patching.

| # | Mutant | Source anchor (read this session) | Owning assertion |
|---|--------|-----------------------------------|------------------|
| 1 | Wrong vector | `src/core.c:1767,1770` — `UINT32_C(0x40) + source_index` | `scu_level_vector_case`: handler PC per source |
| 2 | Inverted mask | `src/scu.c:161` — `(s->ims & (UINT32_C(1) << i)) == 0U` | `scu_accept_delivery_case` / `scu_level_vector_case` |
| 3 | Accept in slot | `src/core.c:1725` — `\|\| cpu->interrupt_inhibit_next != 0U` | `scu_inhibit_slot_case` |
| 4 | Missing inhibit | `src/sh2.c:1302-1303` — force both ternary branches to `UINT32_C(0)` while keeping the call (avoids `-Wunused-function` under `-Werror`) | `scu_inhibit_slot_case` / `scu_notaken_conditional_case` |
| 5 | T0C off-by-one | `src/scu.c:60` — `if (s->timer0_counter == s->t0c)` | `scu_timer0_case`: literal first tick |
| 6 | No wake | `src/scu.c:220` — `if (pending || later) return level;` | `scu_sleep_wake_case` / `scu_timer0_wake_case` |
| 7 | No IST clear | `src/scu.c:146` — `s->ist &= ~(UINT32_C(1) << source_index);` | `scu_accounting_ist_case`: re-entry |
| 8 | Wrong HBlank count | `src/scu.c:55` — `if (in_line == UINT32_C(768))` | `scu_raster_case`: 263 HBlanks |
| 9 | Clear-all-IST-bits | `src/scu.c:146` → `s->ist = 0U;` | `scu_accounting_ist_case`: simultaneous source survives |
| 10 | Masked event dropped | `src/scu.c:38` — `s->ist &= s->ims;` → `s->ist = 0U;` | `scu_admission_case`: mask-change both directions |
| 11 | Same-tick order reversed | `src/scu.c:55-65` block swap (HBlank before Timer 0) | `scu_timer0_case`: T0C=1 first tick 768 |
| 12 | Clear-only-on-mask-change | `src/core.c:1773` — `vs_scu_accept(&instance->scu, source_index);` removed | `scu_accounting_ist_case`: re-entry |

**Simultaneous source [O].** `scu_accounting_ist_case` already sets `ims = 0x0000BFF3`, `ist = HBLANK | TIMER0`, accepts HBlank and asserts Timer 0 survives (`[O] tests/scu_raster_contract.c:755+`; summary 25-03). The guest also exercises it at the Timer 0 tick. Add an explicit "Timer 0 delivers next" assertion if the existing case does not already show it.

**Runtime [I].** Twelve compiles of one translation unit (the contract includes five sources) plus runs. Estimate 2-4 s per compile on the observed host; budget 30-60 s. Register with a measured TIMEOUT (3x the slowest measurement, rounded to 5 s, never below 10 s) and `RESOURCE_LOCK vs_build_tree`. This fits the 300 s headless deadline; the 58 s canonical aggregate is not claimed.

### 5. The headless count

**Recommendation: 44 -> 46 [I].** Add exactly two CTests: `profile6_interrupt_guest` (assembly + additive C guest + runner fragment) and `profile6_mutant_contract`. The installed observation and the throughput measurement are manual/phase-gate runs, not CTests.

**Literals and prose to update deliberately:**
- `scripts/check.py`: add both names to `REQUIRED` and `HEADLESS` (`[O] :21-37, 48-60`); keep `NATIVE` unchanged. Add the W4 oracle-coverage artifact binding.
- `tests/qualification_evidence_contract.py:853`: `len(HEADLESS) == 46` (`[O]` — currently `self.assertEqual(len(HEADLESS),44)`); optionally add the new names to the required-member set at `:854-855`.
- `CMakeLists.txt`: register the new executable and the two tests (TIMEOUT, `SKIP_RETURN_CODE 77` for the builder test, `RESOURCE_LOCK vs_build_tree`).
- `README.md:23`: "runs the 44 tests" -> the new count (`[O]` — "runs the 44 tests that launch no native program").
- `docs/qualification.md`: the new Phase 27 delta states the new count and adds new cost rows. Do **not** rewrite the historical Phase 23/24/25/26 cost rows (`[O] docs/qualification.md:1792, 1871, 1947` all record `44` for those phases); they are historical observations.
- The registry listing bound `len(raw) <= 60000` (`[O] tests/qualification_evidence_contract.py:768`) has ~2.4 KB headroom; two registrations add roughly 150 B, so it holds.

### 6. Five-guest throughput

**Command [O].** On the final committed source, in the headless tree:
```sh
python3 -B scripts/capture_cpu_baseline.py qual01 \
  --tree build/headless \
  --compare tests/fixtures/cpu-baseline/qual01-baseline.json \
  --runs 5 \
  --measurement-output build/phase23-qualification/qual01-phase27.json
```
The fixed guests are `sh2-tracer` (profile 3), `vdp2-frame` (3), `original-game` (3), `original-four-cell-graphics` (4) and `audio-four-cell-game` (5) (`[O] scripts/capture_cpu_baseline.py:449-450`).

**Constraints [O].**
- The output must be under `build/phase23-qualification/` (hard-coded `QUALIFICATION_OUTPUT`; `[O] :968-977`); name it `qual01-phase27.json` and copy the normalized record to the phase directory (e.g. `27-QUAL03-FINAL.json`).
- `--tree` must resolve exactly to `build/headless` (`[O] :1025-1041`).
- `--runs 5` and `--deadline-s 120.0` are enforced (`[O] :1060-1068`).
- The measurement source files must be clean in git (`[O] :1053-1057`), so run after all source commits.
- The record compares each observation's `image_sha256`, stop/fault, counts and video/PCM/WRAM digests to the retained baseline (`[O] :594-630`); identical digests are enforced.
- The record is "measurement only, no speed claim" (`[O] :527-529`). Do not claim a speedup.

**What to record:** the new JSON, the five guest digests, the before/after median walls and the statement that profiles 1-5 are unchanged. Do not claim canonical evidence or a speed improvement.

### 7. API-01

**Already present [O].**
- `interrupts_available` is `1` for profile 6: `[O] src/core.c:618` — `.interrupts_available = (uint32_t)is_sh2_profile(profile_id),`.
- `hardware_timing_qualified` is `0`: `[O] src/core.c:673` — `.hardware_timing_qualified = UINT32_C(0)`.
- The not-modelled mask names the five sources: `[O] include/virtuasaturn/core.h:225-229` — `VS_RASTER_NOT_MODELLED_SLAVE_CPU`, `_NMI`, `_SMPC`, `_SCU_DMA`, `_SPRITE_END`.
- The work query publishes raised/accepted per source, sleep ticks and last line/tick: `[O] include/virtuasaturn/core.h:244-252`; `[O] src/core.c:678-693`.
- The one-way name is unchanged: `[O] src/core.c:561` — `"direct-load-sh2-provisional"`.
- No new stop reason/status: the enum has four values (`[O] include/virtuasaturn/core.h:102-109`).

**The gap [I].** "A named raster and source policy" — the raster policy is named (`[O] include/virtuasaturn/core.h:223` — `typedef enum { VS_RASTER_TIME_SYNTHETIC = 0 } vs_raster_time_policy;`), but the source-selection policy is not a named public value. Add `typedef enum { VS_INTERRUPT_SOURCE_POLICY_HIGHEST_LEVEL_FIXED_ORDER = 0 } vs_interrupt_source_policy;` and a `source_policy` field in `vs_raster_profile_info` (or a new profile-info field), set in `vs_raster_profile_get` and asserted in `scu_raster_query_case`. This is the change that makes the public header and archive change, matching QUAL-01's premise. **Alternative [I]:** if the owner reads "named" as documentation-only, no header change occurs and the archive changes only if source changes; then QUAL-01's identity re-record still applies to any changed archive/header, but the "named source policy" claim rests on docs. Recommend the enum/field.

**Provisional feature condition [O]/[I].** "Interrupts unavailable" was already resolved by `interrupts_available=1` in Phase 24. The remaining Phase 27 action is documentary: state that the feature condition is resolved, the name is one-way and unchanged, and "synthetic, hardware-unqualified" is permanent. Do not rename the profile or edit the machine string unless the owner asks; the machine string (`[O] src/core.c:563-565`) already says "interrupts available; hardware timing unavailable".

**W4 binding [O]/[I].** Add the oracle-coverage report digest to the headless evidence, following the proof-report analogue: `[O] scripts/check.py:485-489` binds `build/profile6-proof/profile6-proof.json` with `require(proof_report.is_file(), "profile6_proof_report_missing")` and `report["artifacts"]["profile6_proof_report"]=sha(proof_report)`. Add the same for `build/sh2-kernel-oracle/oracle-coverage.json` and require it in headless mode. The report currently has 142 forms and 0 without a semantic check (`[O] build/headless/sh2-kernel-oracle/oracle-coverage.json`, read-only inspection).

### 8. Docs, qualification and the security audit

**`docs/api-contract.md` [I].**
- Add "Profile 6 interrupt profile contract (Phase 27)": `interrupts_available=1`, `hardware_timing_qualified=0`, the named raster/source policy, the `0x1F` not-modelled mask, the work-query fields, no new stop reason/status, the one-way name unchanged, the provisional feature condition resolved, and the permanent hardware-unqualified caveat.
- Replace the two "installed qualification remains Phase 27" deferrals (`[O] :943-945` and `:1004-1005`) with the closed statement.
- Keep the existing Phase 24/25/26 subsections; add Phase 27 after them.

**`docs/qualification.md` [I].**
- Add "Phase 27 proof and closure delta": observed behavior (assembly guest counters, C guest cross-check, installed interrupt record, twelve mutants, throughput), model policy (the guest's tick derivation and the C guest's additive status), sensitivity controls (the twelve mutants), the new counts, the cost rows, the W4 closure, and the narrowed Unobserved list.
- State that profiles 1-5 digests and the profile-6 exception words are byte-identical to v1.4; cite the retained Phase 23 record and the new throughput record.
- Cite the new installed header/archive identities from `installed-headless.json`.
- Narrow the Unobserved bullets to hardware timing, hardware interrupt/wake behavior, native/AppKit, audio, retail/firmware boot and other hosts.
- The old requirement table uses v1.0 IDs (`[O] :172, :191-192`); label the Phase 27 rows explicitly as v1.5 to avoid the ID collision.

**Security audit [O]/[I].** The phase ends with an independent ASVS L1 audit on the frozen source, following `23-SECURITY.md` (threat register, accepted risks, audit trail, `threats_open: 0`). The audit is a separate deliverable; autonomous execution does not run it itself.

### 9. Validation Architecture

See the dedicated section below.

## Common Pitfalls

1. **Using the public runner for the full guest.** Its cap is 200,000 ticks; one frame is 269,312. The runner is for the fragment only.
2. **Calling `vs_instance_advance` with more than 4096 ticks.** The API returns `VS_LIMIT_EXCEEDED` (`[O] src/core.c:1793-1794`). Chunk at exactly 4096.
3. **Writing an IMS value that changes bits 4-31.** The window requires `(value & 0xfffffff0) == 0x0000bff0`; only the low nibble is free. `0xBFF1` enables VBlank-OUT/HBlank/Timer 0 and masks VBlank-IN.
4. **Sleeping late with VBlank-IN as the only enabled source.** The frame-scoped predicate makes that terminal. Enable VBlank-OUT or sleep early; the recommended guest does both.
5. **Expecting the tick-0 VBlank-OUT to be counted.** The staged IMS write clears it at the next tick. The first counted VBlank-OUT is at 269,312.
6. **Counting Timer 0 before HBlank.** At the Timer 0 tick the HBlank (level 13) wins and Timer 0 (level 12) stays pending until after `RTE` restores SR to 0. That is the intended simultaneous-source behavior.
7. **Compiling the real `src/*.c` for a mutant.** The contract textual-includes the sources; copy the tree and patch the copy.
8. **Non-unique mutation anchors.** `UINT32_C(0x40) + source_index` appears twice (wake and non-wake branches); require both or use a unique context.
9. **A mutant that fails to compile instead of failing its assertion.** The harness compiles with `-Werror`; a patch that removes the only call to `sh2_is_interrupt_inhibit_form` trips `-Wunused-function`. Keep the call and force the value (row 4), and require a successful compile before accepting a test failure.
10. **Mutating the existing installed `profile6_state` record.** It is the preservation invariant; add a new mode.
11. **Running the throughput measurement on a dirty tree.** The driver refuses uncommitted measurement sources; run last.
12. **Writing the throughput record outside `build/phase23-qualification/`.** The output root is hard-coded.
13. **Raising a bound to fit the new tests.** The 4096 per-call cap, the three 200,000-tick caps, the 300 s headless deadline and the 40 s installed limit stay; the new tests' TIMEOUTs and the contract's total run length are new harness settings, measured and recorded, not raised caps.
14. **Rewriting historical cost rows.** The Phase 23-26 rows record the count at that time; only the current statements and the new Phase 27 rows change.
15. **Making the additive C guest required.** A compiler-path failure must not fail the required assembly proof.
16. **Adding a stop reason or status for the guest.** The guest completes with the existing `WAITING_FOR_INTERRUPT` stop; no new enum value.

## Code Examples

### 1. Assembly guest skeleton (original, `tests/fixtures/profile6-interrupt/program.s`)
```asm
/* [I] Original guest; values are the model policy pinned by Phases 24-26. */
	.section .text
	.balign 4
	.global _start
_start:
	mov.l	.L_stack,r15          /* 0x06100000 */
	mov.l	.L_vbr,r0             /* 0x06004100 */
	ldc	r0,vbr
	/* clear 17 result words at 0x06020000 ... */
	mov.l	.L_sr,r0              /* 0 */
	ldc	r0,sr
	mov.l	.L_ims,r1             /* 0x25FE00A0 */
	mov.l	.L_ims_value,r0       /* 0x0000BFF1 */
	mov.l	r0,@r1
	mov.l	.L_t0c,r1             /* 0x25FE0090 */
	mov.l	.L_t0c_value,r0       /* 101 (fires at line 100) */
	mov.l	r0,@r1
	mov.l	.L_t1md,r1            /* 0x25FE0098 */
	mov.l	.L_t1md_value,r0      /* 1 (TENB) */
	mov.l	r0,@r1
	mov.l	.L_result,r4          /* 0x06020000 */
_sleep_loop:
	sleep
_after_sleep:
	bra	_check
	nop
_check:
	mov.l	@(16,r4),r0           /* done word */
	cmp/eq	#1,r0
	bt	_done
	bra	_sleep_loop
	nop
_done:
	mov.l	.L_done_marker,r0
	mov.l	r0,@(12,r4)
	mov.l	.L_mask,r0            /* 0xF0 */
	ldc	r0,sr
	sleep
	bra	.
	nop
	/* vector entries at VBR + 4*0x40..0x43 = 0x06004200/204/208/20C;
	   handler code starts after the table, e.g. 0x06004300 */
```

### 2. Public-API C contract sketch (`tests/profile6_interrupt_contract.c`)
```c
/* [I] Public route only; no ../src include. */
vs_instance *m = NULL;
vs_advance_result r = {0};
uint8_t image[65536]; size_t size = read_image(argv[1], image, sizeof image);
if (vs_instance_create(VS_PROFILE_DIRECT_LOAD_SH2, &m) != VS_OK) return 1;
if (vs_instance_load_direct(m, image, size, UINT32_C(0x06004000), UINT32_C(0x06004000)) != VS_OK) return 1;
uint64_t total = 0;
while (total < UINT64_C(807936)) {
    if (vs_instance_advance(m, UINT64_C(4096), &r) != VS_OK) return 1;
    total = r.total_ticks;
    if (r.stop_reason != VS_ADVANCE_STOP_BUDGET_EXHAUSTED) break;
}
uint8_t words[68];
if (vs_instance_read_memory(m, UINT32_C(0x06020000), words, sizeof words) != VS_OK) return 1;
vs_interrupt_work_info work; vs_cpu_state cpu;
if (vs_instance_interrupt_work_get(m, &work) != VS_OK) return 1;
if (vs_instance_get_cpu_state(m, &cpu) != VS_OK) return 1;
/* print one JSON line: stop, ticks, instructions, 17 words, work, cpu */
```

### 3. Mutation harness shape (`tests/profile6_mutant_contract.py`)
```python
# [I] Copy-tree mutation; model on tests/illegal_slot_mutation_contract.py.
TREE = {"tests/scu_raster_contract.c": ..., "src/core.c": ..., "src/scu.c": ...,
        "src/sh2.c": ..., "src/sh2_decode.c": ..., "src/scsp.c": ...,
        "include/virtuasaturn/core.h": ...}
MUTANTS = [
  ("wrong_vector", "src/core.c", "UINT32_C(0x40) + source_index",
                   "UINT32_C(0x41) + source_index", 2),
  ("inverted_mask", "src/scu.c", "(s->ims & (UINT32_C(1) << i)) == 0U",
                                 "(s->ims & (UINT32_C(1) << i)) != 0U", 1),
  # ... ten more rows
]
# run baseline (exit 0, "scu_raster_contract: ok"); per mutant copy, patch,
# compile with -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -I <scratch>/include,
# run, require exit != 0 and a "scu_raster_contract:" diagnostic.
```

### 4. W4 binding (`scripts/check.py`)
```python
# [I] Proof-report analogue at scripts/check.py:485-489.
coverage = build/"sh2-kernel-oracle/oracle-coverage.json"
if headless:
    require(coverage.is_file(), "oracle_coverage_report_missing")
if coverage.is_file():
    report["artifacts"]["oracle_coverage_report"] = sha(coverage)
```

### 5. Throughput command (run last, clean source)
```sh
python3 -B scripts/capture_cpu_baseline.py qual01 \
  --tree build/headless \
  --compare tests/fixtures/cpu-baseline/qual01-baseline.json \
  --runs 5 \
  --measurement-output build/phase23-qualification/qual01-phase27.json
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Test-injected interrupt seam only | Production acceptance through the tick loop | Phase 25 | Guests can actually be interrupted. |
| A waiting CPU never accepts | Frame-scoped wake entry | Phase 26 | SLEEP is a defined wait. |
| 44 headless tests, no guest proof of the interrupt path | 46 tests including the assembly guest and the mutant ladder | Phase 27 | The interrupt model is exercised by a real guest and falsified by twelve mutants. |
| `oracle-coverage.json` unbound | Digest bound in headless evidence (W4) | Phase 27 | The coverage report is part of the evidence closure. |
| No v1.5 throughput comparison | Five-guest comparison on the final source | Phase 27 | Profiles 1-5 outputs are shown unchanged; no speed claim. |
| Installed profile-6 observation is sleep-only | Adds an interrupt-path record while keeping the sleep record | Phase 27 | The installed public header is observed on the interrupt path. |

**Deprecated/outdated:**
- "installed qualification remains Phase 27" (`docs/api-contract.md:943-945, 1004-1005`) — close it.
- "Compiled source mutation stays Phase 27 QUAL-02" (`docs/qualification.md:1865, 1941`) — replace with the delivered harness.
- "W4 stays deferred to Phase 27" (`docs/qualification.md:1785`) — close it.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | "A named source policy" requires a new public enum/field, which is why the header/archive change. | Focus Q7 | If docs-only is intended, the header need not change; QUAL-01's identity re-record still applies to any changed artifact, but the "named" claim rests on docs. |
| A2 | The pinned GCC 16.2 SH backend supports `interrupt_handler` and emits a model-compatible frame. | Focus Q2 | The additive C guest cannot be built; keep it additive/skip and rely on the assembly guest. |
| A3 | The C guest fits the 65,536 B direct-load image cap (not the 4,096 B kernel-proof cap). | Focus Q2 | A too-large C guest is dropped (additive) or the plan must justify a different existing cap; do not raise the kernel cap. |
| A4 | Two frames (526 HBlanks, 2 VBlank-OUT, 2 Timer 0) complete within the contract's 807,936-tick total and the CTest timeout. | Focus Q1 | Reduce to one frame or adjust the total; measure before pinning. |
| A5 | Twelve compiles of `scu_raster_contract` fit the headless deadline and a measured TIMEOUT. | Focus Q4 | Reduce to a cheaper mix (in-contract assertions for the cheapest rows) only if measured too slow. |
| A6 | The installed new stage fits the 40 s limit / 36 s trigger. | Focus Q3 | Drop the new stage to the plain route only or reduce its ticks; do not raise the limit. |
| A7 | The headless count becomes 46. | Focus Q5 | If the C guest is split into its own CTest, it becomes 47; update every literal consistently. |
| A8 | The profile-6 machine string and `profile6_contract` literal stay unchanged. | Focus Q7 | If the owner wants the string changed, it is a deliberate edit and a new literal. |
| A9 | The throughput output must live under `build/phase23-qualification/`. | Focus Q6 | Changing the script would edit a measurement source; prefer the hard-coded path. |
| A10 | The guest's Timer 0 mark line (100) and fragment ticks are derived from the model, not guessed. | Focus Q1 | Wrong literals fail the contract; derive from `vs_scu_tick` and pin after a first run. |

**If this table is empty:** not applicable; several claims above need confirmation.

## Open Questions (RESOLVED)

> Resolved by the Phase 27 plans (27-01 … 27-04): the chosen answers below are what the plans implement.

1. **Should the C guest be a separate CTest?** — Resolved: one test. The additive compiled-C guest stays inside the single `profile6_interrupt_guest` CTest (count stays 46); its success/skipped status is recorded as a field in the builder report rather than a separate test.
2. **Is the `interrupt_handler` attribute the right compiled-C mechanism?** — Resolved: use `__attribute__((interrupt_handler))` with a minimal handler build first; if it is unsupported or unreliable, record a `skipped-additive` status and the assembly guest remains the required deliverable (the additive path must never fail the required proof).
3. **Should the installed interrupt mode run one HBlank wake or a full frame?** — Resolved: one HBlank wake (768 ticks) plus the following handler/RTE, with `sleep_ticks` derived as `768 - (sleep_tick + 1)`; keep it well under the 40 s limit / 36 s trigger.
4. **Does the throughput comparison need both the Phase 23 and Phase 27 records in the phase directory?** — Resolved: keep both. Cite the retained `23-QUAL01-FINAL.json` side-by-side with the new `27-QUAL03-FINAL.json`, and state the five-guest digests match with no speed claim.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| C17 compiler | Core, contracts, C guest | ✓ (documented) | AppleClang 21.0.0.21000101 | Existing toolchain. |
| CMake / CTest | Build and registration | ✓ (documented) | 4.4.3 | — |
| Python 3 | `check.py`, builder, harness | ✓ (documented) | 3.14.4 | — |
| `/usr/bin/cc` | Mutant harness | ✓ (existing precedent) | host clang | The illegal-slot contract already requires exactly `/usr/bin/cc`. |
| Pinned sh-elf GCC | Assembly and C guests | ✓ if the ignored build tree is present | `xgcc (GCC) 16.2.0` | Exit 77 (skip) when absent; the evidence run must record it was present. |
| `objcopy`/`objdump`/`ld-new` | Builder | ✓ with the pinned tree | pinned | Exit 77. |

**Missing dependencies with no fallback:** none identified for the headless route. The pinned toolchain is a prerequisite for the guest proof; its absence is an incomplete run (77), not a pass.

## Validation Architecture

> `workflow.nyquist_validation` is `true` in `.planning/config.json`; this section is required.

### Test Framework
| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 + CMake; C17 contracts; Python 3.14.4 check scripts |
| Config file | `CMakeLists.txt`; `scripts/check.py`; `tests/qualification_evidence_contract.py` |
| Quick run command | `ctest --test-dir build/headless -R '^(profile6_contract\|scu_raster_contract\|profile6_interrupt_guest\|profile6_mutant_contract\|profile6_guest_proof)$' --output-on-failure --no-tests=error` |
| Full suite command | `./scripts/check.sh --headless` |
| Focused sanitizer | `./scripts/check.sh --headless --sanitize` (or a named selection) |

### Phase Requirements -> Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| API-01 | Metadata, named raster/source policy, not-modelled mask, work-query fields, no new stop/status, name unchanged | unit (C contract) | `ctest -R '^(profile6_contract\|scu_raster_contract)$'` | ✅ extend both; installed `--no-native` capability assertion |
| GAME-01 | Assembly guest sleeps/wakes, counts HBlanks, marks Timer 0, completes with literal counters through <=4096 chunks; runner fragment | unit (C contract + builder) | `ctest -R '^profile6_interrupt_guest$'` | ❌ Wave 0 |
| QUAL-01 | Profiles 1-5 digests and profile-6 exception words byte-identical; installed observation unchanged; identities re-recorded | regression + installed | `./scripts/check.sh --headless`; `installed_consumer.py --no-native` | ✅ existing + new record |
| QUAL-02 | Twelve mutants fail their owning test; simultaneous source | mutation (host cc) | `ctest -R '^profile6_mutant_contract$'` | ❌ Wave 0 |
| QUAL-03 | Five-guest throughput before/after with identical digests | manual measurement | `python3 -B scripts/capture_cpu_baseline.py qual01 ...` | ✅ script; new record |

### Sampling Rate
- **Per task commit:** the targeted CTest command above.
- **Per wave merge:** `./scripts/check.sh --headless`.
- **Phase gate:** full headless suite green; focused sanitizer reported; profiles 1-5 digests and profile-6 exception words byte-identical; installed plain/sanitizer `--no-native` pass; throughput record with identical digests; new count literal consistent; no bound raised; security audit closed.

### Wave 0 Gaps
- [ ] `tests/fixtures/profile6-interrupt/program.s`, `expected.json`, `README.md` — original guest and literal expectations.
- [ ] `tests/kernels/profile6_interrupt.c` — additive compiled-C guest (or record a skip).
- [ ] `tests/profile6_interrupt_contract.c` — public-API C contract executable.
- [ ] `scripts/build_sh2_kernels.py` — one guest mode (assemble, build C guest, validate, run contract, run fragment).
- [ ] `tests/profile6_mutant_contract.py` — twelve-mutant harness.
- [ ] `tests/scu_raster_contract.c` — source-policy assertion and explicit simultaneous-source "Timer 0 delivers next" row.
- [ ] `tests/installed/consumer.c` + `tests/installed_consumer.py` — new `--profile6-interrupt-state` mode and validation.
- [ ] `CMakeLists.txt`, `scripts/check.py` (REQUIRED/HEADLESS + W4), `tests/qualification_evidence_contract.py:853`, `README.md:23`.
- [ ] `docs/api-contract.md`, `docs/qualification.md` — Phase 27 contract and delta.
- [ ] No framework install; no bound raise.

### What Remains Unobservable Headlessly
- Whether Saturn hardware produces these raster/source timings and acceptance/wake latency.
- Whether the SCU clears IST on acceptance (the central `[U]`; the model clears one bit by policy).
- Whether hardware SLEEP resumes at the instruction after SLEEP in every slot case.
- Mid-frame `TENB`/`T0C`/IMS effects and the frame-scoped wake policy.
- The not-taken `BT/S`/`BF/S` hardware rule.
- Native/AppKit behavior, canonical evidence, audio, retail/firmware boot and other hosts.

## Security Domain

> `security_enforcement` is `true` and `security_asvs_level` is `1`; this section is required.

### Applicable ASVS Categories
| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | No authentication surface. |
| V3 Session Management | no | No sessions. |
| V4 Access Control | no | No principals or roles. |
| V5 Input Validation | yes | The C contract validates the image (regular file, even, <=65,536 B) and uses only bounded public calls; the builder admits only the pinned toolchain; the mutation harness confines paths and bounds child output; the installed consumer validates the closed record. |
| V6 Cryptography | no | No cryptography. |

### Known Threat Patterns for this Stack
| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Untrusted guest image enters the C contract | Tampering / DoS | Regular-file check, even size, 65,536 B cap, bounded read; the core validates load range and entry. |
| Guest-controlled SR/IMS/T0C makes a loop run long | DoS | The 4096 per-call cap and the contract's deterministic total; the tick loop is bounded. |
| Mutation harness escapes the build tree | Elevation of privilege | Confined paths, no symlinks, copies verified against ROOT, process groups, timeouts, output caps. |
| Builder admits a changed tool | Tampering | Pinned paths, digests, versions and the existing admission checks. |
| Stale or false evidence | Repudiation | Double-build reproducibility, expected-word equality, exact failure reasons, atomic report publication, clean-source measurement. |
| Installed identity mismatch | Spoofing / Tampering | Pre-build header/archive/executable identities, re-read at publication. |
| Profile bleed into 1-5 | Tampering | Every new path is profile-6-gated; the full headless gate checks the digests. |
| Throughput claim overstated | Repudiation | The record says "measurement only, no speed claim"; digests, not speed, are the comparison. |
| Package supply | Tampering | No dependency install; only the already-pinned local toolchain and `/usr/bin/cc`. |

**Security audit step:** ASVS L1 review of the guest fixture provenance, the builder admission, the C contract's image handling, the mutation harness's path/child bounds, the installed new mode and identity binding, and the throughput record integrity. No open high finding expected; the review is a phase gate, not an automated test.

## Sources

### Primary (HIGH confidence)
- Sega SH7604 Hardware Manual (ADE-602-085C): §4.4.3 p.73 (level > SR I3-I0), Table 4.10 p.75-76 and §4.5.1 p.74 (inhibit list), Table 4.11 p.76 (SR-then-PC frame), §5.4.1 p.97 (vector `VBR+4n`, no-delay entry), §14.3.2 p.389 (SLEEP wake; saved PC after SLEEP). Re-read in `.planning/research/v1.5-scope/SOURCE-RECHECK.md` facts 1-10; not re-downloaded this session.
- Sega SCU User's Manual ST-097-R5: §2.2 Table 2.1 p.27 (VBlank-IN `0x40`/15, VBlank-OUT `0x41`/14, HBlank-IN `0x42`/13, Timer 0 `0x43`/12). Rechecked fact 13.
- Sega SCU Final Specifications: Precautions ST-210: No.30 p.9 (NTSC 263/224 T0C table; 264+ never). Rechecked fact 18.
- `.planning/research/v1.5-scope/SOURCE-RECHECK.md` — the 2026-12-08 re-read; the IST clear-on-acceptance remains `[U]`/model policy.
- `.planning/research/v1.5-scope/VERIFICATION-DESIGN.md` — oracle strategy, mutant list, partition state vector.

### Secondary (MEDIUM confidence)
- `.planning/research/v1.5-scope/SUMMARY.md` — route, phase cut, profile decision, budgets.
- `.planning/research/v1.5-scope/ADVERSARIAL.md` — the amendments that became the requirements (GAME-01 C contract, QUAL-01 identities, QUAL-02 mutants, API-01 named policy).
- Phase 24/25/26 research and summaries (`.planning/phases/24-.../24-RESEARCH.md`, `25-.../25-RESEARCH.md`, `26-.../26-RESEARCH.md` and `*-SUMMARY.md`).
- `docs/api-contract.md:912-1005, 1026-1082` — the current public claims to extend.
- `docs/qualification.md:1608-1955` — the Phase 23-26 deltas, counts, cost rows and Unobserved text.
- `.planning/milestones/v1.4-phases/23-proof-and-qualification/23-SECURITY.md`, `23-VALIDATION.md`, `23-QUAL01-FINAL.json` — the audit/validation/measurement patterns.

### Repo (HIGH for presence; values quoted verbatim)
- `include/virtuasaturn/core.h:9-15` (`VS_DIAGNOSTIC_TICKS_PER_CALL UINT64_C(4096)`, `VS_DIRECT_LOAD_IMAGE_CAPACITY ((size_t)65536)`, `VS_DIRECT_LOAD_TICKS_PER_CALL UINT64_C(4096)`, `VS_DIRECT_LOAD_DEFAULT_ADDRESS UINT32_C(0x06004000)`, `VS_DIRECT_LOAD_STACK_TOP UINT32_C(0x06100000)`); `:102-109` (four stop reasons); `:223-258` (`vs_raster_time_policy`, the five `VS_RASTER_NOT_MODELLED_*` macros, `vs_raster_profile_info`, `vs_interrupt_work_info`); `:406, 420-424, 447-450, 463-465` (public calls).
- `src/scu.h:22-28` (`VS_SCU_TICKS_PER_LINE 1024`, `VS_SCU_FRAME_LINES 263`, `VS_SCU_HBLANK_TICK 768`, `VS_SCU_VBLANK_IN_LINE 224`, `VS_SCU_VBLANK_OUT_LINE 262`, `VS_SCU_TICKS_PER_FRAME 269312`); `:31-34` (source bits); `:39-44` (`vs_scu`); `:58-70` (accept/select/wakeable).
- `src/scu.c:10` (`s->ims = UINT32_C(0x0000bfff);`); `:36-40` (staged IMS commit `s->ist &= s->ims;`); `:42-50` (VBlank-OUT); `:55-65` (HBlank before Timer 0); `:124` (`(value & UINT32_C(0xfffffff0)) != UINT32_C(0x0000bff0)`); `:128` (`s->pending_ims = value & UINT32_C(0x0000bfff);`); `:143-148` (`vs_scu_accept` clears one bit); `:155-168` (`vs_scu_select_source`); `:178-218` (`vs_scu_wakeable_level`).
- `src/core.c:477-481` (profile-6 reset SR `0x000000f0`); `:559-565` (name/machine); `:618` (`interrupts_available`); `:673` (`hardware_timing_qualified`); `:655-676` (`vs_raster_profile_get`); `:678-693` (`vs_instance_interrupt_work_get`); `:1716-1730` (eligibility/inhibit); `:1756-1780` (`deliver_profile6_interrupt`); `:1782-1797` (advance preflight, 4096 cap).
- `src/sh2.c:1302-1303` (inhibit flag set).
- `scripts/build_sh2_kernels.py:85` (`IMAGE_MAX_BYTES = 4096`); `:92` (`GCC_VERSION_LINE = "xgcc (GCC) 16.2.0"`); `:285-290` (`IMAGE_LINKER_MAX_BYTES = 65536`, `PROFILE6_PROOF_TICK_LIMIT = 200000`, result address/words); `:1546-1584` (assemble/link/check); `:1607-1754` (proof mode).
- `src/sh2_run.c:39` (`#define VS_RUN_TICK_LIMIT UINT64_C(200000)`); `:381-382` (chunking by `VS_DIRECT_LOAD_TICKS_PER_CALL`).
- `tests/kernel_runner.c:42-43` (`KR_ADVANCE_BUDGET UINT64_C(4096)`, `KR_TOTAL_TICK_CAP UINT64_C(200000)`).
- `tests/scu_raster_contract.c:4-8` (textual includes); `:66-94` (Timer 0 literal table); `:217-243` (raster query); `:512-546` (ordering); `:755+` (accounting/IST clear); `:1109+` (wakeable); `:1548+` (partition).
- `tests/illegal_slot_mutation_contract.py:16-19` (anchors/flags); `:104-134` (patch/compile/run/exact failure).
- `scripts/capture_cpu_baseline.py:449-450` (five guests); `:968-977` (output root); `:1025-1041` (headless tree); `:1053-1058` (clean sources); `:1060-1071` (request); `:1117-1180` (measurement).
- `scripts/check.py:21-37, 48-60` (REQUIRED/HEADLESS); `:63-64` (deadlines); `:485-489` (proof-report binding).
- `tests/qualification_evidence_contract.py:768` (`len(raw)<=60000`); `:853` (`len(HEADLESS)==44`).
- `tests/installed_consumer.py:73-105` (profile6 expected/validation); `:1067-1093` (package identity and launch); `:1161-1181` (publication).
- `tests/installed/consumer.c:379-447` (`profile6`, `profile6_state`).
- `tests/fixtures/profile6-exception/program.s` and `expected.json` (the fixture/expected-record pattern).
- `tests/fixtures/sh2-tracer/workram-h.ld` (image/result/stack layout).

### Tertiary (LOW confidence)
- None used. No emulator source was used as an oracle; the false "Bulletin #7/IACK auto-clear" claim remains excluded.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — existing C17/CMake/CTest/Python and the pinned test-only toolchain; no packages.
- Architecture: HIGH — the tick loop, public queries, guest pattern, installed route and mutation precedent were read this session.
- Source facts: HIGH — the SH7604/SCU facts come from the dated recheck; IST clear-on-acceptance remains `[U]`/model policy.
- Guest design: MEDIUM-HIGH — the program shape and counters follow the model; the exact final PC, `sleep_ticks` and fragment ticks must be derived and pinned by the executor.
- Compiled-C guest: MEDIUM/LOW — the `interrupt_handler` attribute and image size are unverified; it is additive with a fallback.
- Mutation harness: MEDIUM-HIGH — the anchors are read from source; the order mutant needs a block swap, and uniqueness must be checked.
- Count/docs: HIGH — the literal locations were read; the historical rows must not be rewritten.

**Research date:** 2026-12-09
**Valid until:** 30 days for the stable manual facts; recheck the repo placement if `src/core.c`, `src/scu.c`, `src/sh2.c`, the gate literals or the profile-6 metadata change before execution.
