# Phase 19 — Code review disposition

Review: [19-REVIEW.md](19-REVIEW.md), standard depth, status issues_found (0 critical, 0 warning, 4 info). Advisory; refreshed 2026-12-05. No current critical or warning findings. Prior warning dispositions are reassessed below; the stale README count finding is fixed in this run.

| Finding | Severity | Disposition | Reason and change trigger |
|---------|----------|-------------|---------------------------|
| WR-01 check_headless_selection inspects only argv[0] and one basename | warning | resolved | Later code checks every command argument basename for native names, rejects `--native`, and asserts both AppKit and native-test cache values are OFF before selection. The current Phase 19 review confirmed these protections. |
| WR-02 installed_consumer registered unconditionally; plain macOS cmake and ctest refuses and dependents show Not Run | warning | accepted as designed | A bare macOS ctest must refuse rather than launch (VER-02, D-17, D-20); noisy failure is the intended fail-closed behavior and README and AGENTS.md say so. Revisit if a developer-friendly skip is wanted; that would be a product decision |
| WR-03 --no-native route never invoked by the gate; about 80 lines covered by pure-helper tests | warning | accepted/deferred | Decision D-14: not registered because the sanitize run (15.539 s) is 0.94 s over the 14.6 s fit bound; it ran once per mode, reviewed, at addc747. Revisit if `installed_consumer.py`, the installed route, or public header changes, or a faster host makes the fit rule pass. |
| IN-01 appkit_audio_runner_self_test uses PASS_REGULAR_EXPRESSION | info | open | Exit code ignored by CTest; FAIL pattern still applies. Low value to change |
| IN-02 contract TIMEOUT 10 with nested 10 s listings; small registry-size headroom | info | open | Measured 1.1 to 2.3 s; revisit if the registry grows |
| IN-03 order checks compare inspect.getsource positions | info | open | Brittle to refactors by design; revisit when check.py is next edited |
| IN-04 README reports a stale headless test count | info | fixed | Updated the README from 40 to 41, matching the current literal `HEADLESS` set and its contract assertion. Revisit if the selected set changes. |
