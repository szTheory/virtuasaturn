# Deferred Items — Phase 22 Plan 04

## Sanitizer headless suite timeout

The full `./scripts/check.sh --headless --sanitize` gate failed twice only in
the existing `original_graphics_game_contract`, whose runner reported
`child_timeout` at 10.1288 seconds and 10.1218 seconds. The first attempt ran
serially because the recorded one-minute load average was 19.09 on 18 CPUs; the
second used `-j4` with a load average of 8.82. The fixture-free isolated CTest
rerun passed in 13.27 seconds after the load fell. All other selected tests,
including `sh2_noncontrol_contract`, passed in both full runs. The check gate
remains unresolved; no unrelated timeout or parallelism policy was changed.

This is the existing open sanitizer graphics-timeout item 14 in
`.planning/WINDOWS.md`. Revisit its runner deadline only with the evidence and
authority required by the project check policy.
