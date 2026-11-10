# Phase 2 Contract Research — Bounded Execution Seam

**Date:** 2026-11-09  
**Scope:** Public load/advance/read contract, fixture evidence, runner output, and future Phase 3/4 seams.  
**Confidence:** HIGH for existing project constraints; MEDIUM for the proposed API/time model (a reversible design recommendation, not an owner decision).

## Evidence and scope

- [VERIFIED: `.planning/REQUIREMENTS.md:14,22-24,37-40`] Phase 2 owns `EVID-01`, `CORE-02`, `CORE-03`, and `RUN-01`. The source text says: “A caller can advance by a finite integer guest-time budget and observe exact consumed time, stop reason and deterministic same-time event ordering, including bounded failure paths”; “unsupported instructions fail explicitly rather than silently succeeding”; and the runner emits “machine-readable semantic results plus separate guest-time and implemented raw-output artifacts.”
- [VERIFIED: `docs/api-contract.md:44-55`] The current future-contract guidance requires refused preflight to consume zero time and preserve state/output; guest-visible failure is distinct and can follow state changes. It also requires deterministic event ordering and validation before mutation.
- [VERIFIED: `include/virtuasaturn/core.h:8-11,15-24,68-72`] The API is currently source-level, opaque-instance C; the quoted status values are “VS_OK”, “VS_INVALID_ARGUMENT”, “VS_UNSUPPORTED”, and “VS_OUT_OF_MEMORY”. No guest execution operation is declared yet.
- [VERIFIED: `.planning/AUTONOMY.md:57-72`] Project policy prefers a small flat dependency tree, independently justified expectations, useful recurring automation, and no low-value tests.
- [VERIFIED: environment probe, 2026-11-09] Native CMake/CTest and Apple Clang are available; `sh-elf-gcc`, `sh2-elf-gcc`, `sh-elf-as`, `sh2-elf-as`, and `llvm-mc` were not found. This records only this host's availability.
- [CITED: Renesas, *SH-1/SH-2/SH-DSP Software Manual*, Rev. 5.00, §§1.1 and 4](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696) gives SH-2 instruction encodings and nominal instruction-cycle information. Those cycle figures do not qualify Saturn machine timing or bus waits; do not present them as such.

## Recommendation: minimal public seam

Add only three operation families to the public C surface: load one bounded diagnostic image, advance one live instance by a finite guest-time budget, and copy a bounded guest-memory range to caller-owned storage. Keep CPU registers and decoder internals private. The guest writes its semantic result record into its own memory; the runner reads and compares that record against a separately maintained expected result. Do not add host callbacks, input, media, persistence, A/V buffers, public register access, or a stable ABI in this phase.

For load, accept bytes, length, load address, and entry address. Copy image bytes into core-owned memory; never retain a caller pointer. Validate the complete image range, address arithmetic, alignment, profile support, and all size bounds before touching the active machine. A refused load leaves the prior image, CPU/memory state, and result outputs unchanged. A successful load installs the image and initializes a fresh diagnostic state as one commit. Define the maximum image and diagnostic memory sizes as named profile bounds; do not imply they are Saturn RAM sizes.

For read, validate address-plus-length with overflow-safe arithmetic and validate destination capacity before copying anything. Refusal writes no partial bytes and changes no guest state. A successful read is observational only; the runner owns its host-side files and buffers.

## Time alternatives (not selected)

The nominal-cycle/in-flight proposal below was an independent research option,
not the selected implementation. The Phase 2 synthesis and plan supersede it:
the direct-diagnostic profile uses one synthetic diagnostic-dispatch tick for
each attempted instruction, including a fault. These ticks bound interpreter
work and make no SH-2-cycle, Saturn-clock, or bus-wait claim. Calls preflight
the full requested budget against the cumulative counter before any mutation;
there is no partial-instruction state.

The considered alternative was a named **modeled SH-2 core-cycle** unit scoped to the direct-diagnostic profile: charge each implemented instruction its documented nominal cost, with no Saturn bus-wait or console-clock claim. It would maintain an in-flight cycle count so a call whose budget ends mid-instruction consumes exactly that budget without committing the instruction early; the next call resumes it. This alternative is rejected for Phase 2 in favor of the synthetic diagnostic-dispatch ticks above.

Separate API misuse/refusal from guest stop. Return a typed operation status for invalid/unsupported requests and an advance result containing exact consumed time, stop reason, and fault details when relevant. A legal budget ending is not guest success. An unsupported opcode stops explicitly at its fetch address with the raw word and does not execute or advance the faulting instruction; earlier completed instructions remain observable. Never treat unknown encodings as NOPs. Phase 2 has one active execution source; define stable ordering in the scheduler now, then add Phase 3 sources through an explicit priority table. The order is a deterministic model rule, not hardware accuracy evidence.

## Fixture and runner evidence

Use a small original diagnostic and keep source, generated bytes, and rights/provenance together. Record source revision, exact build recipe/toolchain versions, fixture byte digest, rights/notice record, supported instruction/memory subset, independent source rationale for each expected result, profile prerequisites, and known unsupported behavior. Do not admit third-party test ROMs or protected content by default. Since no SH-2 assembler is installed on this host, do not assume one is available; either keep a reviewed source-controlled fixture encoding with a documented listing/build recipe or separately qualify a suitable assembler before making it a build prerequisite.

The headless runner should start a fresh instance, load the fixture, advance in finite chunks, read the guest result record, and stop on semantic completion or a hard total budget. Emit one versioned machine-readable run record with profile/fixture/build identity, empty Phase 2 input schedule, time unit, requested and consumed budgets, stop/fault, expected-result origin, semantic values, and explicit unsupported/A/V availability. Keep guest time, semantic result, and any raw video/audio artifacts as separate fields/files; A/V stays unavailable when unimplemented. Do not record private paths or fixture contents in reports.

## Future seams and verification disposition

- **Phase 3:** Extend the same instance scheduler with a second SH-2 context, explicitly modeled SCU event(s), and staged logical digital input sampled at named guest-time boundaries. Preserve the load/advance/read contract; add source-backed tie priorities and input failure atomicity before those events are enabled. Do not let host callback arrival order determine guest execution.
- **Phase 4:** Add a separate host-supplied media identity/sector request/result boundary. Validate layouts, ranges, and arithmetic completely before replacement or writes; preserve the existing medium and outputs on refusal. Keep parsing and filesystem access in the host.
- **Automate in Phase 2:** unit checks for load bounds/overflow and state preservation, zero and exact-budget advancement, result-buffer preservation, known guest semantic outputs, unsupported opcode failure, bounded infinite-loop timeout, and public-header-only runner output. Retain them in `scripts/check.sh`/CTest; use the existing sanitizer path. No test/build command was run for this research artifact.
- **Negative controls:** zero budget must not mutate; `address + length` and guest-time addition overflow must refuse before mutation; unsupported opcode must fail visibly; malformed image load must leave a previously loaded diagnostic runnable; incorrect expected result and missing/malformed run output must fail the harness. Distinguish guest fault, timeout, crash, and harness error in results.
- **Boundary:** This proves only the authored direct-diagnostic subset and its modeled time/accounting. It does not establish Saturn clock/bus accuracy, firmware or disc boot, dual-CPU/SCU correctness, A/V generation, playability, or hardware truth. Repeatability and matching fixture digests establish identity/reproducibility, not rights or accuracy.

## Dependency disposition

No runtime package is needed for this seam. Keep the core on C17/libc and existing CMake/CTest. The current toolchain probe does not establish an installed SH-2 assembler; if planning chooses an external assembler, verify its official source, package legitimacy, version, license, and reproducibility before adoption. No package legitimacy audit applies to the current recommendation because it installs no external package.
