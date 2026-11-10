# Phase4 Pattern Reuse

Reuse fresh Phase2/3 public/core/test patterns; same tiny CMake tree, no duplicate whole-repo mapper.

| Role | Existing analog | Phase4 extension |
|---|---|---|
| Public admission | core.h shared load/input/SCU copied requests | bounded descriptor, media/request/result structs, distinct unsupported persistence calls |
| Atomic state | core.c schedule/load full validation then commit | copied tracks/response buffer, mount generation and nonrewinding tickets |
| Lifecycle clear | reset/load execution helper | retain mounted descriptor/tickets, invalidate pending/ready work |
| Native contracts | shared_machine_contract.c independent literal/sentinel/peer continuation | authored media bytes, all malformed/stale/lifecycle/persistence cases |
| Counter limits | execution_overflow.c private include-core seam | exact media-ticket/generation exhaustion without public test setter |
| Build | CMake/CTest + scripts/check.sh | register native media tests; preserve all prior modes and ASan/UBSan |

No media implementation currently exists. Prior patterns are engineering analogs, not a claim that native bytes are guest CD behavior.
