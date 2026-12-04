# Phase 21: Non-control instructions - Research

**Researched:** 2026-12-04
**Domain:** SH-2 integer semantics, portable C17 execution, bounded guest memory effects, headless oracle validation
**Confidence:** MEDIUM

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### CPU state and status register
- **D-01:** Store SR as the canonical status word and derive T from its documented bit. Define the documented writable SR mask from the SH-2 manual and use it consistently for status-register loads and arithmetic flags; avoid a separate mutable T field that can disagree with SR.
- **D-02:** Initialize SR, GBR, VBR, MACH, MACL, and PR to explicit zero values after reset and load. Preserve existing PC and R15 initialization. Document these as deterministic profile-6 model values, without claiming hardware power-on or reset behavior.

#### Compound access and refusal atomicity
- **D-03:** Snapshot source/base operands and stage instruction results. Use `vs_core_read` and `vs_core_write` for all guest memory and mapped-device access. Commit register, SR, MACH/MACL, and auto-update effects only after all required accesses succeed; a refused final write must leave guest memory unchanged. Determine same-register post-increment/decrement cases from the manual and pin each relevant case with vectors. Keep the solution in CPU execution rather than adding a general bus transaction API.

#### Division oracle domain
- **D-04:** State the fixed dividend/divisor vectors used to compare DIV1 sequences with host quotients. Divisors are nonzero, and signed vectors exclude `INT32_MIN / -1`, which C does not define. Include both signs and boundary values; use manual-derived expectations for instruction-step flags and cases outside this host-quotient domain.

#### Oracle coverage and historical first-failure evidence
- **D-05:** Extend the original freestanding C kernels and their host-sanitized expectations where they provide useful compiled coverage. Add manual-derived vectors for forms the compiler does not emit. The full per-form oracle inventory remains an ORC-03 Phase 22 deliverable.
- **D-06:** Preserve Phase 20 first-failure record contents and source/image digest checks. In the same commit as the first newly executable form, change only `outcome_pinned` to `false`; historical outcomes remain observations while current outcomes stop being pinned to the old refusal point.
- **D-07:** Keep added tests in the explicit headless allowlist and update the corresponding test and source-identity sets. Do not enable or run native tests in this phase.

### the agent's Discretion
- Internal helper names and grouping of instruction cases, plan count and ordering, division vector values within D-04, and the organization of manual-derived vector files.
- Use portable C17 bit-vector arithmetic with defined unsigned wrap and explicit masks; avoid signed overflow, out-of-range shifts, and implementation-defined conversions.
- Reuse the existing kernel recipe and size limits. If expanded checks approach a current per-test or phase deadline, split the check or justify a narrowly bounded test timeout from measurements; do not raise the project check deadline or image cap.

### Deferred Ideas (OUT OF SCOPE)
None — discussion stayed within Phase 21 scope.
</user_constraints>

## Summary

Phase 21 expands execution inside the existing SH-2 CPU seam. Keep the decoder pure, handle non-control forms in the profile-gated CPU path, and keep all guest memory and mapped-device access on the existing bounded bus. Compute from snapshots and commit architectural state only after every required access succeeds. Preserve profiles 1–5. Branches/exceptions remain Phase 22; no interrupts, timing, devices, public API changes, retail boot or hardware-accuracy claims enter this phase. [CITED: Phase 21 CONTEXT.md; .planning/ROADMAP.md §Phase 21] [VERIFIED: src/sh2.c:106-155; src/sh2.h:47-53]

Renesas’ combined SH-1/SH-2/SH-DSP manual is the primary ISA source reviewed. Apply only SH-2 descriptions and do not transfer SH-DSP examples into the base core. The manual specifies instruction semantics, not observed Saturn behavior. Compiled C kernels and manual-derived vectors are useful independent checks of their stated inputs and expectations; neither is hardware evidence. [CITED: Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00, §§2, 5, 6](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706) [VERIFIED: .planning/REQUIREMENTS.md:13-17]

**Primary recommendation:** Implement instruction families using unsigned guest bit-vectors, explicit SR/T rules and CPU-local staged effects; extend existing original kernels where useful and add manual-derived vectors for un-emitted forms; validate only through the explicit headless path.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Integer instruction and special-register state | API / Backend (internal CPU) | — | The internal CPU step already dispatches decoded forms and applies profile gating. [VERIFIED: src/sh2.c:106-155; src/sh2.h:22-30] |
| Guest memory and mapped-device accesses | API / Backend (core bus) | API / Backend (CPU caller) | Core owns bounded mappings and returns access success/failure; CPU owns instruction-level commit timing. [VERIFIED: src/sh2.h:47-53; src/core.c:1266-1339] |
| Compiled/manual semantic checks | API / Backend (headless tests) | — | Existing kernel and contract checks provide a local observation point; expected values need separate provenance. [VERIFIED: CMakeLists.txt:388-391, 698-718] |

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| ISA-01 | Data-transfer forms produce documented results, including sign extension, displacement scaling, register-indirect, GBR-relative, auto-increment and decrement and same-register operand cases. | Manual §§5.1.1, 6.1.33 and vectors for sign/zero extension, scaling, alias update behavior and access refusal. |
| ISA-02 | Arithmetic, logic, shift and rotate forms produce documented results and flag bits without relying on undefined host behavior. | Manual §5/individual instruction descriptions; unsigned bit-vector and guarded-shift guidance below. |
| ISA-03 | System and control register forms handle SR (documented writable bits), GBR, VBR, MACH, MACL and PR, with defined values after load and reset. | Manual SR fields and reset table; phase zero defaults are deterministic profile policy, not hardware reset facts. |
| ISA-04 | Multiply, multiply-accumulate (including saturation) and divide-step forms produce documented results; division sequences equal host quotients over a stated set. | Manual multiply/MAC/DIV1 sections; proposed bounded quotient pairs and host C exclusions below. |
| ISA-05 | Read-modify-write forms work, and any refused access, including in two-access and auto-increment forms, commits no register, memory or flag change. | Existing per-access bus seam; CPU-local staging; expand current store refusal checks to RMW, second-read and auto-update cases. |
</phase_requirements>

## Project Constraints (from AGENTS.md)

- Keep the canonical machine deterministic and separate from host clocks, files, physical input, presentation and durable storage. This CPU phase adds no device or public API.
- Prefer portable C and a small dependency tree. No package is required here. Do not copy emulator handlers or protected project content.
- Keep all checks headless. AGENTS.md states: “The developer and automatic check is `scripts/check.sh --headless`, with `--sanitize` for the sanitizer variant.” It also says: “Do not pass `--native` to the check or to `tests/installed_consumer.py`, do not run an appkit runner outside its `--self-test` form, and do not run `ctest` on an AppKit-ON tree.” Its exact setup instruction is: “configure `VS_ENABLE_APPKIT=OFF`, exclude automatic CTest fixture setup with `--fixture-exclude-any '.*'`, and omit installed validators such as `original_game_contract` from headless-only selections.” Inspect the actual selection before running. [CITED: AGENTS.md, “Headless verification boundary”] [VERIFIED: scripts/check.py:197-230]
- Keep source facts, project observations, historical measurements, inference, recommendation and unknowns distinct. A passing test or matching digest proves only what that check observes.
- Do not raise size or time limits. STATE.md says: “Last measured budgets: sanitizer 43.38 of 58 s, installed consumer 32.26 of 40 s (above 36 s goes to the owner), copy headroom 1,866 B, builder 63,003 of 65,536 B.” The kernel README says: “Images are bounded at 4,096 bytes (IMAGE_MAX_BYTES, including libgcc members linked in) by the script and at 65,536 bytes by the linker script.” The headless script pins “CANONICAL_DEADLINE=58” and “HEADLESS_DEADLINE=300”. Keep all these bounds unchanged. [VERIFIED: .planning/STATE.md:51; tests/kernels/README.md:66-67; scripts/check.py:59-62]
- No image containing libgcc is committed. Kernel README: “Never committed: images, linked objects, ELF files, archives and `libgcc.a`.” [VERIFIED: tests/kernels/README.md:72-77]

## Standard Stack

| Component | Version / policy | Purpose | Evidence |
|-----------|------------------|---------|----------|
| C | C17 required; extensions off | Portable CPU execution and test code | CMakeLists.txt: “set(CMAKE_C_STANDARD 17)” and “set(CMAKE_C_EXTENSIONS OFF)”. [VERIFIED: CMakeLists.txt:3-7] |
| Existing decoder / CPU / core bus | In repository | Decode forms, run instructions, access bounded memory maps | Reuse current internal seam; do not add a dependency or public API. [VERIFIED: src/sh2.c:106-155; src/sh2.h:47-53] |
| Freestanding C kernels | Existing recipe and already-approved local compiler route | Compiler-emitted instruction coverage and host-sanitized expected values | Keep compiler provenance, digests, first-failure records and existing limits. [CITED: Phase 21 CONTEXT.md D-05–D-06; tests/kernels/README.md:58-77] |

No packages to install. Do not download or build tools for research/planning; future implementation checks use only the already-approved local route.

## Architecture Patterns

### Instruction flow

```mermaid
flowchart LR
  Opcode[16-bit opcode] --> Decoder[Pure SH-2 decoder]
  Decoder --> CPU[Profile-gated CPU execution]
  CPU -->|read/write| Bus[Bounded core bus]
  Bus -->|value/refusal| CPU
  CPU -->|all accesses succeed| Commit[Commit staged registers and flags]
  CPU -->|any access refused| Fault[Typed fault; retain instruction state]
  Kernel[Original C kernels] --> Runner[Headless profile-6 runner]
  Vectors[Manual-derived vectors] --> Runner
  Runner --> Compare[Compare observations and postconditions]
```

### Recommended component placement

- Production semantics and family helpers: `src/sh2.c`; internal CPU state: `src/sh2.h`.
- Reset/load values: existing initialization in `src/core.c`; preserve PC/R15 setup.
- Original C coverage and expected vectors: `tests/kernels/`, existing builder and runner.
- New headless test registration, classification and identity: keep CMake, the literal allowlists in `scripts/check.py`, and source-identity inputs synchronized. [VERIFIED: scripts/check.py:21-58, 434-450; CMakeLists.txt:685-718]

### Pattern 1: Stage compound instruction state

Snapshot source/base registers and form effective addresses in locals. Read every operand through the core bus. Compute result/flags locally. Perform any final write. Only after success commit destination registers, SR, MACH/MACL and auto-update effects. For a second-read refusal in MAC, discard the first read’s staged increment too. For a refused final store, retain the old register/SR and rely on the existing bus’s validated write behavior to ensure no partial memory change. No global transaction layer is authorized or needed. [CITED: Phase 21 CONTEXT.md D-03] [VERIFIED: src/sh2.c:215-240, 260-270; src/core.c:1266-1339]

The current CPU already delays a single read destination update until the bus read succeeds. The contract test currently covers unaligned and out-of-range MOV.L stores; extend that baseline to all new refusal cases. [VERIFIED: src/sh2.c:215-240; tests/execution_contract.c:379-427]

### Pattern 2: Use unsigned guest bit-vectors

Keep guest register patterns in unsigned fixed-width types. Use a wider unsigned intermediate for carry/high product bits; guard counts before shifts; handle rotate-by-zero separately; calculate signed overflow from sign bits. Avoid out-of-range unsigned-to-signed conversion and signed right-shift assumptions.

    uint64_t wide = (uint64_t)lhs + (uint64_t)rhs;
    uint32_t result = (uint32_t)wide;          /* low word, modulo 2^32 */
    uint32_t carry = (uint32_t)(wide >> 32U);

For a signed comparison, interpret a word without casting an arbitrary uint32_t to int32_t:

    static int64_t signed_bits32(uint32_t bits)
    {
        return bits <= (uint32_t)INT32_MAX
            ? (int64_t)bits
            : (int64_t)bits - INT64_C(4294967296);
    }

The arithmetic recommendations are supported by WG14 N1570 clauses on unsigned modulo, signed overflow, conversions, division and shifts. N1570 is the C11 committee draft, not the C17 draft. WG14 N2176 was not retrievable in this research session; these citations are not represented as a line-by-line C17 draft audit. [CITED: WG14 N1570 §§6.2.5p9, 6.3.1.3, 6.5p5, 6.5.5p5–6, 6.5.7p3–5](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)

## SH-2 Semantics and Oracle Recommendations

The Renesas manual is the primary ISA source, not hardware evidence. It is a combined manual; use the named SH-2 instruction text, and exclude DSP-only examples.

### SR, flags and initial state

- SR fields are M=bit 9, Q=bit 8, I=bits 7:4, reserved bits 3:2, S=bit 1 and T=bit 0. The manual says reserved bits read zero and should be written zero. The base SH-2 writable mask therefore derives to `0x000003F3` (inference from documented fields; the manual does not name that mask). Do not use `0x0FFF0FFF` LDC example because the accompanying note identifies it as SH-DSP. [CITED: Renesas manual §§2.2, 6.1.23, including the SH-DSP LDC note](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706)
- The hardware reset table sets SR interrupt-mask bits to F and reserved bits to zero, but leaves other SR bits undefined. GBR, MACH, MACL and PR are undefined; VBR is zero. Thus zero SR/GBR/VBR/MACH/MACL/PR after reset/load is D-02 deterministic profile policy and must not be described as hardware power-on behavior. [CITED: Renesas manual §2.6, reset table, p.15](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706)
- D-01 makes SR the sole status source: derive each T input from SR.T, and route flag writes through SR. The current internal state separately declares “`uint32_t t;`”. Plan migration of all reads, writes, and tests that currently use that member. [VERIFIED: src/sh2.h:22-30]

### Data transfers and same-register cases

- MOV.B/W loads sign-extend; MOVU.B/W and EXTU zero-extend. Byte, word and long displacement scaling is 1, 2 and 4, including GBR-relative forms. [CITED: Renesas manual §§5.1.1, 6.1.33, pp.97–98 and 196–201]
- For `MOV.B/W/L @Rm+,Rn`, if n equals m, post-increment is suppressed and the loaded value is retained. For `MOV.B/W/L Rm,@-Rn`, snapshot the old source, store it at the decremented base address, then expose the decremented base; in the alias case the stored value is from the old register. Pin all width/alias cases needed by the decoded forms. [CITED: Renesas manual §6.1.33, pp.196–201]
- MAC.W/L reads and updates the Rn operand before the Rm operand in the manual operation sequence. If m equals n, reads use adjacent locations and the one register advances twice: four bytes for MAC.W, eight for MAC.L. Test the alias, non-alias and second-read refusal cases. [CITED: Renesas manual §§6.1.31–6.1.32, pp.189–195]

### Arithmetic, shifts and rotates

ADDV/ADDC, SUBV/SUBC, NEGC, compare, TST and TAS have distinct T/overflow/carry/borrow rules. SHAL/SHLL, SHAR/SHLR, ROTL/ROTR and ROTCL/ROTCR also differ in shifted-in bits and T updates; rotate-through-carry consumes old SR.T and updates T with the bit shifted out. Fixed SHLL/SHLR by 2, 8 and 16 do not update T. Use per-family manual vectors, especially for bit-31/sign edges, shifted-out bits, old-T combinations and overflow boundaries. [CITED: Renesas manual §5, pp.99–103, and §6.1 instruction descriptions](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706)

### Multiply, MAC and DIV1

- MUL.L writes the low 32 product bits to MACL; MULS.W/MULU.W produce 32 bits in MACL; DMULS.L/DMULU.L produce 64 bits in MACH:MACL. Include signed/unsigned high/low boundaries. [CITED: Renesas manual §§5, 6.1 multiply descriptions, pp.99–100]
- MAC.L with S=0 accumulates a signed product in MACH:MACL as a 64-bit result. With S=1 it saturates the signed 48-bit accumulator to the documented limits. MAC.W with S=0 accumulates in the 64-bit accumulator. With S=1 it saturates signed MACL to 32-bit limits. The general MAC.W description preceding the operation listing (printed pp.193–194) attributes overflow to MACH bit 0. The operation annotation on printed p.195 limits the MACH bit update to SH-1 and says it is unnecessary for SH-2 and SH-DSP. Plan 21-05 follows the processor-specific annotation, preserves MACH on base SH-2 with S=1, and checks both MACL saturation directions with MACH initially seeded. The interpretation addresses a manual inconsistency and has no hardware observation. Also test in-range endpoints, high/low boundaries and source-register aliasing. [CITED: Renesas manual §§6.1.31–6.1.32, pp.189–195](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706)
- DIV0U clears M/Q/T; DIV0S derives Q and M from operand signs and sets T from their XOR. DIV1 performs the documented shift and add/subtract recurrence based on prior Q/M/T, then sets T according to the final Q/M relationship. The manual does not detect divide-by-zero or quotient overflow; callers must check before the sequence. Test single-step flags/intermediate dividend separately from complete 32-step quotient equality. [CITED: Renesas manual §§6.1.17–6.1.19, pp.159–163](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706)

### Fixed quotient-domain recommendation for D-04

The following is a proposed immutable test set, not an already executed result. It gives host quotient comparisons a small, repeatable domain and includes both signs and boundaries.

| Kind | Dividend | Divisor | Purpose |
|------|----------|---------|---------|
| Unsigned | 0 | 1 | Zero boundary |
| Unsigned | 1 | UINT32_MAX | Minimal value, largest divisor |
| Unsigned | UINT32_MAX | 1 | Maximal quotient |
| Unsigned | UINT32_MAX | 2 | High bit and remainder |
| Unsigned | 0x80000000 | 0x80000001 | Adjacent high-bit boundary |
| Unsigned | UINT32_MAX | 0x80000000 | Large divisor and remainder |
| Signed | 13 | 3 | Positive, non-exact |
| Signed | 13 | -3 | Positive / negative |
| Signed | -13 | 3 | Negative / positive |
| Signed | -13 | -3 | Negative / negative |
| Signed | INT32_MAX | 1 | Positive limit |
| Signed | INT32_MIN | 1 | Negative limit |
| Signed | INT32_MAX | -1 | Valid negative quotient |
| Signed | INT32_MIN | INT32_MIN | Equal signed limits |
| Signed | -1 | INT32_MIN | Minimum signed divisor |
| Signed | 0 | -7 | Zero dividend, negative divisor |

Every divisor is nonzero. Exclude signed `INT32_MIN / -1` from host division because the quotient is not representable in the signed result type; use manual-derived per-step expectations if that instruction sequence is covered. Division by zero is outside this quotient domain. [CITED: WG14 N1570 §6.5.5p6] Final expected values and exact DIV0 preambles should be derived and pinned during implementation.

## Don’t Hand-Roll

| Problem | Avoid | Use |
|---------|-------|-----|
| Guest memory/device access | Direct map access from instruction cases | Existing bus functions; they preserve bounded mapping and refusal behavior. [VERIFIED: src/sh2.h:47-53; src/core.c:1266-1339] |
| Generic multi-device rollback | New transaction/undo API | CPU-local staging; determine safe successful/refused map classes for RMW, since device reads may themselves have effects. [CITED: CONTEXT D-03] [VERIFIED: src/core.c:930-1002, 1050-1115, 1266-1339] |
| Full semantic oracle from compiled code | Compiler-only coverage or copied emulator code | Original kernels where useful plus manual-derived vectors for forms the compiler does not emit. |
| Signed C shortcuts for guest bit-vectors | Signed overflow, invalid shifts or unchecked division | Unsigned words, bounded shifts, explicit sign interpretation and checked host-quotient domain. [CITED: WG14 N1570 §§6.2.5, 6.3.1.3, 6.5, 6.5.5, 6.5.7] |

## Common Pitfalls

1. **Using an SH-DSP mask on base SH-2.** The combined manual’s `0x0FFF0FFF` example is explicitly SH-DSP. Derive the mask from the SH-2 SR diagram and verify reserved-bit clearing. [CITED: Renesas manual §§2.2, 6.1.23]
2. **Keeping mutable T separate from SR.** This makes status loads, comparisons, carry and rotates disagree. Audit every current T read/write and make SR canonical. Current source quote: “`uint32_t t;`”. [VERIFIED: src/sh2.h:22-30]
3. **Publishing the first half of a compound operation.** A second MAC read can refuse after the first succeeds. Stage both increments, accumulator result and flags until both reads complete. For auto-update stores and TAS, test refused read and write paths independently. [CITED: CONTEXT D-03]
4. **Assuming all mapped RMW operations are atomic.** VDP2 accepts only selected widths; SMPC and VDP1 mapped paths have operation-specific effects. Establish which addresses admit TAS success and which must refuse. The memory bus does not promise global rollback for arbitrary device-side reads. [VERIFIED: src/core.c:930-1002, 1050-1115, 1266-1339]
5. **Letting C define guest arithmetic accidentally.** Signed overflow, out-of-range signed conversion, shifting by width, signed negative left shift/right shift, division by zero and INT32_MIN/-1 can be undefined or implementation-defined. N1570 is C11 draft evidence, not the final C17 text; do not overstate the citation. [CITED: WG14 N1570 §§6.2.5, 6.3.1.3, 6.5, 6.5.5, 6.5.7]
6. **Calling model defaults “hardware reset.”** Manual reset leaves several special values undefined; retain D-02 language as deterministic profile policy. [CITED: Renesas manual §2.6]
7. **Treating kernels or other emulators as hardware truth.** Extend useful C kernels, add manual vectors for un-emitted forms, preserve Phase 20 first-failure content and digests, and clear only `outcome_pinned=false` in the first newly executable-form commit. ORC-03 inventory remains Phase 22. [CITED: CONTEXT D-05–D-06; ROADMAP §Phase 22]

## Validation Architecture

### Test Framework

| Property | Value |
|----------|-------|
| Framework | Existing CMake/CTest suite; C17; ASan/UBSan sanitizer variant |
| Config | CMakeLists.txt and scripts/check.py |
| Headless check | `./scripts/check.sh --headless` |
| Sanitizer headless check | `./scripts/check.sh --headless --sanitize` |
| Phase gate | Both headless paths; no native or AppKit run |

These are implementation recommendations; no tests/builds were run in this research task. Nyquist validation is enabled: config says “`"nyquist_validation": true`”. Keep AppKit OFF, exclude fixture setup from headless selection, and inspect the selection before running as AGENTS.md requires. The exact AGENTS.md quote is: “The developer and automatic check is `scripts/check.sh --headless`, with `--sanitize` for the sanitizer variant.” [VERIFIED: .planning/config.json:22-27] [CITED: AGENTS.md, “Headless verification boundary”] [VERIFIED: scripts/check.py:197-230]

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Command | Existing coverage |
|--------|----------|-----------|---------|-------------------|
| ISA-01 | Extension, scaling, addressing, update and aliases | CPU contract + manual vectors + useful kernel | `./scripts/check.sh --headless` | Partial; existing refusal contract is not full ISA coverage |
| ISA-02 | Results and flags including edge/overflow cases | CPU contract + host-sanitized kernel + vectors | `./scripts/check.sh --headless --sanitize` | Partial arithmetic kernel |
| ISA-03 | SR writable mask/T consistency, special-register moves and zero policy | CPU contract + vectors | `./scripts/check.sh --headless` | No full form coverage |
| ISA-04 | Multiply/MAC/saturation and DIV1 step flags/quotients | CPU contract + kernel comparisons + vectors | `./scripts/check.sh --headless --sanitize` | Partial multiply/divide kernel |
| ISA-05 | RMW and all refusal postconditions | CPU contract with state/memory snapshots | `./scripts/check.sh --headless --sanitize` | Partial: MOV.L refused-store cases exist |

Local evidence for test identities: CMake says “add_test(NAME execution_contract COMMAND execution_contract)”; scripts/check.py classifies current required and headless names in literal sets, including “execution_contract” and “sh2_kernel_oracle”. CMake says “set_tests_properties(sh2_kernel_oracle PROPERTIES TIMEOUT 10 SKIP_RETURN_CODE 77)”; unavailable compiler evidence is incomplete, not success. Keep future additions synchronized across CMake, required/headless classification and source identity as D-07 requires. [VERIFIED: CMakeLists.txt:388-391, 698-718; scripts/check.py:21-58, 434-450; tests/kernels/README.md:58-62]

### Sampling and gaps

- Per task and plan wave, use the prescribed headless command after the new test is classified and the selection is verified. Use the sanitizer variant for arithmetic, shifts, multiply, divide and refusal changes.
- Phase gate: run both headless checks once on the integrated phase; no installed consumer validator is required by this scope.
- Wave 0 gaps: manual-derived vectors for compiler-unemitted forms; full SR and flag checks; successful and refused TAS; second-read MAC refusal; load/store same-register cases; explicit quotient set; CMake registration plus required/headless allowlist and source-identity updates.
- Kernel recipe uses a local ignored compiler. If unavailable or identity-changed, the result is incomplete rather than a pass; CMake registers sh2_kernel_oracle with skip return code 77. [VERIFIED: tests/kernels/README.md:58-62; CMakeLists.txt:713-718]

## Security Domain

Project security enforcement is enabled. Apply this as a threat lens, not a compliance claim.

| ASVS category | Applies | Phase control |
|---------------|---------|---------------|
| V2 Authentication | No | No identity or authentication boundary changes. |
| V3 Session Management | No | No host session behavior changes. |
| V4 Access Control | No | No API permissions are added. |
| V5 Validation, Sanitization and Encoding | Yes, narrowly | Validate decoded forms, width/address operands and arithmetic domains; preserve CPU state on refusal. |
| V6 Stored Cryptography | No | No cryptography or key storage. |

The practical threat is guest-controlled opcode/operands causing an out-of-range access, undefined host operation or partial architectural update. Reuse decoder validity and bounded bus checks, guard arithmetic explicitly, and test refusal postconditions. [VERIFIED: src/sh2_decode.h:4-20; src/core.c:264-270, 855-859] Project config says “security_enforcement”: true, “security_asvs_level”: 1. [VERIFIED: .planning/config.json:1-40]

## Assumptions Log

| # | Claim | Risk if wrong |
|---|-------|---------------|
| A1 | Each cited Renesas manual section applies to base SH-2, not an adjacent SH-DSP mode. | A semantic mismatch changes the contract; confirm applicability when authoring vectors. |
| A2 | Proposed quotient pairs are suitable for a complete 32-step DIV1 sequence with the required DIV0 preamble. | Incorrect initialization can create false failures; derive expected results independently. |
| A3 | CPU-local staging plus existing bus semantics can meet ISA-05 for the selected map set without a bus transaction API. | Device reads may themselves have effects; restrict admitted RMW targets or pin refusals rather than promise rollback. |

## Research Dispositions

1. **Byte RMW and TAS admission.** [Plan 21-06](21-06-PLAN.md) uses the existing profile 6 byte bus. WorkRAM-H, its cache-through alias, and VDP1 VRAM admit byte reads and writes. The VDP1 drawing surface admits reads only. Readable SMPC SF, SR and OREG follow the existing per-address and per-value write admission: SF can admit a valid idle-state write, but a TAS write of `0x80` or `0x81` is refused, and writes to the readable SR and OREG are refused. VDP2 refuses byte accesses and SCSP is unavailable on profile 6. Those admitted profile 6 byte reads have no modeled side effect. The CPU uses `vs_core_read` and `vs_core_write` and stages its architectural state until all required accesses succeed. The plan checks the read and write refusal paths separately and makes no claim about device-side rollback.
2. **Canonical SR and form effects.** [Plan 21-01](21-01-PLAN.md) and [Plan 21-02](21-02-PLAN.md) enumerate the SR fields, existing T writers/readers, and register transfer cases with vectors. `LDC Rm,SR` and `LDC.L @Rm+,SR` load the whole writable subset; `STC SR,Rn` and `STC.L SR,@-Rn` read SR, and MOVT and BT/BF read T. SETT, CLRT, compares and tests change T only. The subsequent ALU and RMW plans map their flag writers to this same bit, and Plan 21-05 explicitly maps DIV0 and DIV1 to M/Q/T while preserving other fields. The `0x000003F3` mask is derived from the fields in the manual, which does not state that literal mask for base SH-2. The plan checks all-ones and reserved-only inputs, T readback and unaffected fields. RTE is outside Phase 21.
3. **C17 source limitation.** WG14 N2176 could not be retrieved. The retrieved WG14 N1570 C11 clauses substantiate the overlapping hazards for unsigned arithmetic, conversions, signed overflow, shifts and division. The implementation plan uses constructs defined by C17 and does not depend on an unsettled version-specific point. The source record and confidence statement retain the missing C17 draft.

## Sources

### Primary public sources
- Renesas, *SH-1/SH-2/SH-DSP Software Manual*, Rev. 5.00 (June 2004), official manual: https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054706 — §2.2 SR fields; §2.6 reset table, p.15; §§5.1.1 and 6.1.33 data transfers; §§5–6 ALU/shift flags; §§6.1.31–6.1.32 MAC; §§6.1.17–6.1.19 division. Manual semantics are not hardware evidence.
- WG14, *N1570 Committee Draft* (C11 text), https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf — §§6.2.5, 6.3.1.3, 6.5, 6.5.5 and 6.5.7. C17 draft N2176 not retrieved in this session.

### Project sources read
- Phase 21 CONTEXT.md, REQUIREMENTS.md, STATE.md, ROADMAP.md, AUTONOMY.md and AGENTS.md: scope, locked decisions, constraints and fixed bounds.
- src/sh2.c, src/sh2.h, src/sh2_decode.h and src/core.c: CPU state/dispatch, decoder seam, bounded bus and memory-map behavior.
- tests/execution_contract.c, tests/kernels/README.md, tests/kernels/arith_logic.c, tests/kernels/multiply_divide.c, CMakeLists.txt and scripts/check.py: refusal baseline, oracle recipe, headless registration and identity sets.

## Metadata

**Confidence breakdown:**
- Manual semantics: MEDIUM — manufacturer reference, but a combined manual with SH-DSP examples; no hardware trace.
- Architecture and validation: MEDIUM — based on opened project sources and test behavior; coverage remains limited to existing assertions.
- C arithmetic hazards: MEDIUM — WG14 N1570 clause text was retrieved, but it is C11 draft text, not a checked final C17 draft.
- Quotient vectors: MEDIUM — bounded domain with defined host quotients; expected DIV1 results still need independent derivation and implementation validation.

**Research date:** 2026-12-04
**Valid until:** Recheck if the ISA manual, toolchain policy or headless validation contract changes.
