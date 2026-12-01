# Phase 19 Launch Check

## Headless gate

- Reviewed commit: `cc7c018b120e697dd92e58c266730232c95a426b`
- Reviewer role: separate read-only agent that did not write plan 19-01
- Verdict: approved (Task 1 of plan 19-02, resolved by the orchestrator)
- Precondition re-checked by the executor before the first run: `git diff --exit-code cc7c018 -- scripts tests src include CMakeLists.txt` exited 0, HEAD equal to the reviewed commit, branch main.
- Reviewer commands: git read commands and `ctest -N` listings on `build/gate-headless` only; no check script, build or test execution.

### Findings (all eight plan items confirmed)

1. A bare or `--sanitize`-only macOS call is refused before any mkdir or spawn (`scripts/check.sh:8-16`, `scripts/check.py:118-125`, `:248-254`; first mkdir `:263`). Abbreviations and both mode flags are rejected (`:240-245`).
2. `--headless` forces AppKit OFF (`scripts/check.py:211-220`), the cache is verified (`:315-316`), the trees are `build/headless` and `build/headless-sanitize`, registry and selection are verified (`:332-337`) before the run (`:341`), one shared argv builder (`:170-177`).
3. HEADLESS is a 33-name literal, disjoint from NATIVE (7), the union equals REQUIRED (40). Selected commands launch no AppKit or audio-device program. `--fixture-exclude-any '.*'` is in the argv (`:173`).
4. The AppKit-OFF configure compiles no Objective-C (`CMakeLists.txt:72-97` gated). Custom commands run only the SH builder and encoders. An APPLE-only `ranlib -D` post-build step exists (`:35-37`) and launches no app.
5. The refusal tests are hermetic (`tests/qualification_evidence_contract.py:866-901`, `:916-936`).
6. `tests/installed_consumer.py` refuses its macOS run path without `--native` before any write or child (`:639-643`, `:690`). The four read-only or public-only modes launch nothing native.
7. The plan 19-01 pre-review exception is true: no `build/headless` directories existed and no appkit process of ours was running.
8. `VS_ENABLE_NATIVE_TESTS` defaults OFF (`CMakeLists.txt:13`). Both AppKit registrations and the installed route's `--native` sit under `APPLE AND VS_ENABLE_APPKIT AND VS_ENABLE_NATIVE_TESTS` (`:104-107`, `:545-573`).

### Reviewer notes

- (a) `build/native` and `build/sanitize` still carry old generated CTest registrations that would launch the app, so the AGENTS.md ban on ctest in those trees stays necessary.
- (b) Tools are found via PATH.
- (c) Selection stages fail closed over the 64 KiB collector cap.
- (d) The headless check runs `qualification_evidence_contract` in-process under mkdir and Popen patches and writes a temp dir inside its own build tree only.

### Plan 19-01 pre-review exception

Plan 19-01 recorded an exception for calls that ran before review: (a) importing check.py and installed_consumer.py and calling pure functions or listing-only ctest forms; (b) `check.main()` in-process with no flag, only `--sanitize` or parser-rejected arguments, with Darwin patched and `collect`, `Popen` and `Path.mkdir` patched to raise; (c) `installed_consumer.main()` in-process with a new empty `--build-dir` and collect, Popen and TemporaryDirectory patched to raise; (d) the contract's existing `--validate` calls. The reviewer confirmed this exception true (item 7): none of those calls can launch anything even if a refusal were broken, and no other check or installed-route entry point had run.

## First-run observations (executed once each at the reviewed commit)

Commands: `./scripts/check.sh --headless`, then (only after it passed) `./scripts/check.sh --headless --sanitize`. Neither was repeated. Both printed `VirtuaSaturn <mode>: pass` and the line that the record is non-canonical. A following read-only python check confirmed status pass, canonical false, 33 tests and 7 not-run names in both records.

| Item | headless | headless-sanitize |
|---|---|---|
| Tests run | 33 | 33 |
| Not run | appkit_audio_smoke, appkit_background_smoke, installed_audio_contract, installed_consumer, installed_copy_contract, installed_graphics_contract, original_game_contract | same 7 |
| Elapsed seconds | 9.55 | 22.14 |
| Configure seconds | 0.50 | 0.49 |
| Build seconds | 4.67 | 5.58 |
| ctest seconds | 4.31 | 16.01 |
| Load before | 10.69 9.61 10.22 | 11.81 9.94 10.33 |
| Load after | 12.88 10.08 10.38 | 12.66 10.22 10.42 |
| Parallel level | 4 (CPU count 18; load below CPU count, so no serial fallback) | 4 |
| Record SHA-256 | 1ee3e6fe0519131eaa03fa165501131c3bdcfea8660dc38a2f2ef4198dfc3ed7 | d6fdfcbf4b24ea5cefe0719679c66510796c75229960b54a9062238b12b30313 |

Records: `build/headless/headless-evidence.json`, `build/headless-sanitize/headless-evidence.json`. Both runs finished far inside the 300 s bound. Only `build/headless` and `build/headless-sanitize` were written; `build/native` and `build/sanitize` were not touched. No diagnosis or edit was needed. The serial fallback under real load remains unobserved (D-08, D-21).
