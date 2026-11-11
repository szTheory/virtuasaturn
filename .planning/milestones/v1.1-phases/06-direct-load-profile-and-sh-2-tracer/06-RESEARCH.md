# Phase 6: Direct-load Profile and SH-2 Tracer — Research

**Date:** 2026-11-10
**Status:** Ready for planning; final tracer listing/map admission remains an
execution gate before the profile contract is considered verified.

## Synthesis and source trail

Independent branches produced [CPU/bus research](06-SH2-RESEARCH.md),
[local tool observations](06-TOOLS-RESEARCH.md) and a
[code-pattern map](06-PATTERNS.md). Read these for exact source references,
build-tree tool paths and implementation seams. Distinguish their primary facts,
local observations and proposed policy. No guest ran in the tooling probe.

The observed GNU Binutils 2.47 `sh-elf` tools assembled big-endian SH-2 code,
linked an original 32-byte probe at `0x06004000`, resolved short branch/literal
relocations and emitted a bounded raw image. Source archive digest and detached
signature verification are retained in the tool report; signer trust is locally
unknown. Tools and GPL source remain in the ignored build area. No global install,
SDK, BIOS, firmware, IP.BIN, game, asset or runtime library was adopted.

## Selected reversible profile policy

| Decision | Selected boundary and rationale |
|----------|---------------------------------|
| Profile | A new original direct-RAM-loaded master SH-2 subset; preserve old direct/shared diagnostic behavior, enum values and observed ticks |
| RAM backing | One 1 MiB WorkRAM-H backing; admit canonical `0x06000000..0x060FFFFF` and corresponding cache-through `0x26000000..0x260FFFFF` spans |
| Wider memory windows | Source diagrams show wider decoded windows, but do not independently establish every mirroring detail here. Refuse accesses outside the admitted 1 MiB spans; do not implement guessed low-20-bit wrapping across the full 32 MiB windows |
| Default assembled base | `0x06004000`, supported by the actual local linker probe; program image/link map must match its declared base |
| Initial image bound | Prefer 64 KiB as a conservative software cap, subject to final tracer map. Validate full load span and entry before mutation; final game can revisit a justified bound rather than assume almost 1 MiB is required |
| Stack | Reserve top 64 KiB `[0x060F0000,0x06100000)`; initial R15 `0x06100000`; distinguish this direct-loader policy from hardware reset. Check final image/map and accesses against reservations |
| Initial CPU | R0–R14, PR, T, time, fault/wait and pending-slot state zero; entry PC explicit; successful load clears RAM/execution and copies bytes; reset drops image and clears state |
| Time | One synthetic tick per attempted dispatch, including fault/slot/SLEEP, with finite per-call cap (4096 initially sufficient), overflow preflight and exact consumed totals; no hardware cycle, cache, interrupt-resume or arbitration claim |
| Unsupported outputs/devices | Phase 6 video/audio remain unavailable; no firmware/CD/SMPC/VDP path is fabricated in this phase |

The stack, image cap, register initialization and synthetic timing are project
policy, not Sega reset facts. The final fixture listing/map can justify a narrow
revision during execution; record the exact resulting public contract and tests.

## Generic CPU and memory contract

Use the same decoder with explicit profile admission. Preserve existing accepted
forms and existing unknown-opcode behavior for old profiles. Add only forms used
by the assembled tracer or justified by the small next guest path, from the
primary-manual findings in the CPU report: byte/word/long indirect accesses,
sign-extended byte/word loads, PC-relative literals, generic arithmetic/comparison
and T, BT/BF, and selected delayed BRA/BSR/JSR/RTS forms. NOP and terminal waiting
SLEEP retain explicit limits. No game-specific opcode, bus hook or host-written
semantic result is admissible.

Before decoder changes, inspect the emitted listing to select the exact admitted
forms and literal golden opcodes. Source the relevant manual semantics, including
PC-relative operands around delay slots. If a valid but unmodeled slot form is
excluded, stop explicitly and document the subset rather than fabricate results.
Do not accidentally label every unsupported valid instruction as architectural
illegality. Actual illegal branch-in-slot behavior needs a distinct typed stop.

Delayed branch dispatch latches target and any PR link, then executes one slot on
the next dispatch. Preserve pending state across advance boundaries. A faulting
instruction commits no instruction effects; a fault in the slot does not undo
the previously completed branch. Report the faulting instruction's PC/opcode and
address where applicable. Do not pretend this terminal interpreter fault path
implements hardware exception entry or interrupt recovery.

Byte accesses permit any address; words/longs require 2/4-byte alignment. Use
big-endian order and validate complete spans before touching backing memory.
Canonical and admitted alias accesses observe the same bytes. Host memory reads
remain copied and mutation-free on refusal. Profile checks, pointers, bounds,
counter preflight and output-storage postconditions follow existing conventions.

## Tooling and fixture route

Use pinned GNU assembler/linker/objcopy as build-only tooling. Preserve original
assembly and linker script in tracked fixture sources, with reproducible offline
fixture generation using previously provisioned tools. Keep download/bootstrap an
explicit local step outside recurring checks, pin archive digest and tools, and
fail actionably if tools are absent; no implicit network or alternate assembler
fallback. Reuse the actual observed tools for initial execution where sensible,
and choose one documented stable workspace-local tool location.

Generate the ELF, map, disassembly and raw image in ignored build storage. Assert
SH-2/big-endian identity, entry, image extent and reserved-stack fit before loading.
Keep ordinary short branches and literal pools local/aligned; the probe's explicit
`.reloc` tests establish linker behavior but should not replace ordinary assembly
syntax in the fixture. A build tool's license is not rights clearance for input
assets. Record original local source/data provenance, no public license grant.

## Adversarial decisions and risks

- A source map labels 1 MiB backing inside larger decoded windows; an emulator
  should not turn that into unsourced full-window mirroring. Narrow admission
  closes this ambiguity for the tracer.
- A correct tool probe does not verify the final fixture, CPU execution or
  independent results. Inspect the final listing/map and test semantic stores.
- New opcodes must not silently change old diagnostic profile behavior. Keep
  profile admission and regress old exact work counts.
- Branch/slot chunking and preflight refusals are public deterministic semantics,
  not implementation details. Include fault, zero/limit, overflow and split-call
  negative cases before reporting the new profile verified.
- Existing overflow tests include `src/core.c`; avoid a broad core split merely
  to add this profile. Independent code/security review follows implementation.

## Validation Architecture

Use existing strict C17/CMake/CTest and Python standard-library infrastructure.
The canonical full check is `./scripts/check.sh`; supported sanitizers use the
existing documented sanitizer mode. Baseline native check passed before source
changes in this milestone. New tests must fail before implementation where that
demonstrates the observable contract, then enter useful recurring CTest coverage.

| Seam | Independent evidence and negative direction |
|------|---------------------------------------------|
| Tool/fixture | Exact assembler/opcode/map/image assertions; wrong identity, entry, size or stack overlap cannot pass |
| Loader/profile | Fresh instances, copied-byte ownership, correct metadata, reset/drop-image behavior; invalid full spans and entries preserve state/output sentinels |
| CPU | Literal manual-derived opcode vectors and guest-written expected bytes for arithmetic, widths/sign extension, T/control flow and aliases; unknown/alignment/range faults explicit |
| Delay slots | Whole vs split budgets, latched branch target/link, slot effect, slot fault and illegal slot control; missing/duplicated slot cannot pass |
| Time | Exact requested/consumed/total counts, zero/limit/overflow refusals and terminal waiting/fault; different chunking yields same state |
| Public runner | Bounded source-built tracer and expected semantic predicates; wrong expected result/fault/timeout/malformed or absent observation produce a nonpassing classified result |
| Regression/security | Existing canonical native and supported sanitizer checks, public package seam and independent code review; no protected assets or host I/O enter the core |

Source/manual semantics and fixture provenance also require independent semantic
review of the actual code/listing. This is legitimate agent review evidence,
not fake automated prose matching or a request for owner UAT. No human-only action
is needed for the software contract at this phase. Hardware/other-host evidence
remains unobserved and unclaimed.
