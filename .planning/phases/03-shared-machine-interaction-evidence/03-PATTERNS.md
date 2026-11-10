# Phase 3 Pattern Reuse

The Phase2 pattern map remains fresh for the same public header/core/headless/CMake/tests/check files; reuse `../02-bounded-sh-2-diagnostic-execution/02-PATTERNS.md` instead of a duplicated whole-repo agent scan.

| Role | Existing analog | Phase3 extension |
|---|---|---|
| Public source API | core.h load/read/advance copied arguments and typed result | separate shared profile, schedule admission, profile-scoped bounds |
| Canonical machine | core.c private RAM/regs, bounds helpers, dispatch decoder | two CPU contexts, memory windows, fixed scheduler phases, actual SCU byte copy |
| Public behavior tests | execution_contract.c literal words+independent result bytes | guest-stored CPU/input/DMA observations, native refusal and partition tests |
| Host runner | headless.c diagnostic mode, bounded read/JSON/flush | shared-machine mode using only public API; preserve legacy mode |
| Fixture/evidence tooling | strict stdlib encoder,manifest,headless_record.py | original interaction fixture and bounded classifier; do not share expected-value decoder logic |
| Build/regression | CMake/CTest, scripts/check.sh and configured workflow.test_command | retain recurring new tests, preserve sanitizer/public boundary |

New scheduler/SCU behavior has no existing implementation analog. Do not treat the current single-CPU loop as a hardware scheduler or fabricated byte copy result as guest execution. The reused patterns are implementation analogs, not new research or source-accuracy evidence.
