# v1.3 portable qualification observations

These two records are the normalized native and ASan/UBSan canonical observations of Phase 18 (milestone v1.3). They are byte-identical copies of the phase records `evidence/N-c/check-summary.json` and `evidence/N-d/check-summary.json`, which plan 18-07 extracted from `build/native/check-evidence.json` and `build/sanitize/check-evidence.json` right after each run. They are extracted observations, not executable validator inputs or another independent test run.

- [Native observations](native.json) (N-c, `./scripts/check.sh`), sha256 `cb1dcaf83a84604d01fc8395e18e2d1ddeb8ff95a41020d34fed2bd34b4ec865`
- [ASan/UBSan observations](sanitize.json) (N-d, `./scripts/check.sh --sanitize`), sha256 `1dfd9e6f9a704f8f270a81e459e3bdd70920dff73a3a7102504543f9eece7e5d`
- [Authoritative qualification](../../../docs/qualification.md#phase-18-installed-and-host-playback-delta)

**Preserved.** Each record keeps:

- status, failure, elapsed seconds against the 58 s deadline, the counted unit, and the sha256 of the original canonical report;
- host and tool versions (Darwin 25.6.0 arm64, AppleClang 21.0.0.21000101, CMake/CTest 4.4.3, Python 3.14.4);
- costs: total wall, top-level stages, validation, the ctest wall kept apart from the per-test sum, `ctest_parallel` N, CPU count, load average before and after the ctest stage, the critical-path test, counts and the nesting note;
- per-test status and seconds for all 40 REQUIRED tests;
- the installed record: artifact digest, elapsed and internal stage seconds, the 40 s internal and 45 s CTest bounds, copy bounds and the build contract;
- `audio_public`: identities, the five exact child records, PCM bytes and sha256;
- `appkit_audio`: artifact digest, elapsed, identities, the probe summary, mode, policy, stream and engine counters, pulled sha256 and `engine_frames_equal_pulled`;
- `appkit_background` status, and the original background and game report digests with their identities;
- fixture, artifact and source identities.

**Omitted.** Run ids, owner pids, raw CTest, stdout and stderr streams, and absolute paths. No binary, archive, PCM, WAV or capture is copied here.

**Observed totals.** Each mode ran once, in sequence (N-d only after N-c passed). Each ran all 40 required tests with no failure or skip under the unchanged limits. Full precision is in the records; the v1.2 figures come from [the v1.2 records](../v1.2-evidence/README.md).

| Seconds | v1.3 native | v1.3 ASan/UBSan | v1.2 native | v1.2 ASan/UBSan |
|---|---:|---:|---:|---:|
| Canonical wall (deadline 58) | 21.31 | 43.38 | 37.73 | 50.37 |
| Configure / build | 0.36 / 1.10 | 0.32 / 7.22 | 0.48 / 5.35 | 0.28 / 0.69 |
| CTest wall | 19.80 (`-j 4`) | 35.79 (`-j 4`) | 31.85 (serial) | 49.33 (serial) |
| Per-test sum | 37.41 | 94.91 | serial | serial |
| Critical path | installed_consumer 17.88 | installed_consumer 32.34 | | |
| Installed harness, internal (of 40) | 17.83 | 32.26 | 15.53 | 20.78 |
| appkit_audio_smoke | 1.74 | 3.43 | | |
| Required tests | 40 | 40 | 31 | 31 |

N is 4 on 18 CPUs. The ctest wall is the `vs_appkit_process` lock chain: installed_consumer, then appkit_audio_smoke (19.62 of 19.80 s native, 35.77 of 35.79 s sanitizer). Load average before / after was 11.80 / 11.05 (native) and 9.42 / 10.97 (sanitizer). Copy bounds were 260,278 of 262,144 aggregate bytes, 65,536 per file. Both modes give PCM sha256 `12e55fe492e8a78ce177ffbfb066e1b236d984f7e1703a77a8760199348c997b` (40,960 bytes) and policy 2 before, after and at the end, with 0 realtime starts and 0 live engines.

**Other Phase 18 native records** stay in the [phase evidence directory](../../phases/18-installed-and-host-playback-qualification/evidence/), which moves with the phase archive. These are phase records with their run ids, and they are not copied here.

- N-a, the AppKit offline-render host test: `N-a/run-1-failed/appkit-audio-evidence.json` (first run, failed on two defects in the test itself) and `N-a/appkit-audio-evidence.json` (the one owner-approved renewed run, pass).
- N-b, the serial installed route: `N-b/installed-summary.json` (pass).

**Claim boundary.** The records establish software predicates observed in background-only processes, with Prohibited, windowless policy verified by its postcondition. The AppKit audio path is AVAudioEngine manual offline rendering. Its claim is "documented manual-rendering contract + ordering proof + zero realtime starts". The records do not establish speaker output or audibility, hardware accuracy (including 44.1 kHz output timing and the DAC), sound-CPU behavior, or contact with audio services or devices below the framework. They also do not establish the live `--audio-live` path, other platforms, normal firmware or CD boot, protected-content rights or publication readiness. No foreground diagnostic was run, and nothing was rerun.
