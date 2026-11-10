# Phase 2 research synthesis

Read `02-SH2-RESEARCH.md` and `02-CONTRACT-RESEARCH.md` for independently sourced detail. Product/core, CPU, security, integration, portability and developer-operation lenses converge on an original tiny fixture plus libc-only C execution seam. Rendering/audio stay unavailable.

## Applied recommendation
Use actual MOV immediate/register, ADD immediate, MOV.L load/store, NOP and SLEEP semantics from Renesas. Store all semantic observations into guest memory so the public runner does not need decoder/register internals. Implement load/advance/read with checked finite bounds, copied content and atomic preflight refusals. Use big-endian diagnostic memory, explicit synthetic one-attempt-per-tick work accounting including faults, and waiting rather than invented halt. A capped budget and checked cumulative tick counter prevent unbounded host work. Invalid API requests preserve output and machine state; guest faults preserve earlier completed instructions and expose failing PC/opcode.

## Alternatives and rationale
Nominal instruction cycles with in-flight state were proposed by contract research but rejected here: they add complexity without console timing evidence. Native diagnostic dispatch ticks make the exact current limits honest. A cross assembler adds a tool dependency for a tiny admitted subset; an original reviewed encoder suffices. A narrow actual instruction interpreter is useful growing foundation; scripted expected-result injection is unacceptable. A new external dependency or protected test ROM is unnecessary.

## Validation Architecture
Retain public-boundary CTest checks for image copy and refused load preservation, address/read/alignment and budget bounds, zero/exact/chunked advancement, instance isolation, independently derived memory results, SLEEP stop, unknown opcode and invalid access fault, reset and no-program behavior. Host encoder checks reproducibility and output digest; machine-readable runner records semantic/time/A-V sections and fixture/profile/build provenance. Existing canonical `./scripts/check.sh` and sanitizer mode remain the entry points. Phase3 will expand repeatability and all harness negative-control classes. Manual source review remains review evidence, not a fabricated automated proof of hardware correctness. No user UAT is needed for these observable paths.

## Stop rule
No unresolved material implementation question remains. Exact bounds, names and artifact layout are reversible planner choices. No Saturn-cycle, boot, accuracy, A/V, retail, rights or LibFuturo adoption claim follows from this work.
