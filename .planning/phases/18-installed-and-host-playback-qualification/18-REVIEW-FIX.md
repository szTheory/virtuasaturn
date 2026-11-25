---
phase: 18-installed-and-host-playback-qualification
status: deferred
findings_in_scope: 12
fixed: 0
deferred: 12
---

# Phase 18 review dispositions

**No fix was applied.** The review found 0 critical findings. The retained native
evidence (N-a through N-d) binds the tested sources, and every Phase 18 native
allowance is spent. A change to `check.py`, the tests or the copied host sources
now would make the retained canonical records describe code that was not tested,
with no authority to rerun. The findings are deferred as open items for the next
milestone that has its own native authority (or, for headless-only ones, any
later change that reruns the checks).

| Finding | Summary | Change trigger / verification route |
|---|---|---|
| WR-01 | Sanitizer reports never fail a run (UBSan recover mode); runner records flags without checking them | Fix runner headlessly; confirm AppKit children in the next native sanitizer run. Retained sanitize record shows empty stderr, so this result is unaffected |
| WR-02 | `input_touches` and `config_changes` recorded but not checked | Headless-verifiable assertion; retained records show 0 |
| WR-03 | `appkit_audio_runner.py --self-test` not registered in CTest | Headless registration; update check.py REQUIRED when next rerunning canonical checks |
| WR-04 | Profile-5 reload path (`resetWithRingFrames:`/`resume`) untested; unreachable from `main.m` today | Needs a native run; add before exposing reload |
| WR-05 | Installed copy cap has 1,866 bytes of headroom (260,278 of 262,144) | Read-only inventory before any copied-source edit; raising the cap is an owner decision |
| IN-01..IN-07 | Counter snapshot ordering and consistency in live mode, unbounded `audioExtraPull`, checks that cannot fail, nested ctest rewriting `LastTest.log`, digest not bound to the run, redundant constant checks | Revisit with the next host or harness change |
