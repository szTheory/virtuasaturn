---
phase: 18-installed-and-host-playback-qualification
plan: 03
subsystem: installed-audio-consumer
status: complete
tags: [audio, installed, public-api, c17, literals, drift-control, controls, headless, asan, ubsan, aud-12]
requires:
  - phase: 17
    provides: audio-four-cell-game fixture, expected-vectors.json, manifest onset pins, audio-digest.json pcm_sha256
  - phase: 18-02
    provides: vs_build_tree lock on qualification_evidence_contract
provides:
  - tests/installed/audio_consumer.c (C17, core.h plus libc/POSIX, literal stream and game expectations, four controls)
  - unregistered root dev target installed_audio_consumer
  - AUDIO_IMAGE, PHASE17_PCM_SHA256, AUDIO_RUNS, audio_record(), audio_public(), validate_audio() and --audio-public-only in tests/installed_consumer.py
  - check_audio_literals() and test_audio_consumer_literal_drift in tests/qualification_evidence_contract.py
affects: [18-04, 18-06, 18-07]
tech-stack:
  added: []
  patterns: [literal C tables generated once and pinned by an offline regex drift control, controls that report what they observed before their stop and are pinned as exact records]
key-files:
  created:
    - tests/installed/audio_consumer.c
  modified:
    - CMakeLists.txt
    - tests/installed_consumer.py
    - tests/qualification_evidence_contract.py
key-decisions:
  - "18-03: each audio child's whole record is pinned (AUDIO_RUNS), not only the positive's checkpoints and refusals. For example, withheld-input must report nonzero_frames 0 and wrong-sample 544"
  - "18-03: checks after the run go in this order: windows (audio_cue_window, audio_sample), totals, checkpoints, output. This is what makes --withheld-input fail as audio_cue_window. Otherwise the step-01 checkpoint word would fail first"
  - "18-03: PCM is written only after every check passes (O_CREAT|O_EXCL|O_NOFOLLOW 0600, unlinked on a write error). No control leaves a PCM, and an existing path is refused untouched"
  - "18-03: the harness requires an empty stderr from every child. The consumer writes none, and the sanitizer positive measured 0 bytes"
  - "18-03: the build-owned temp parent for strict reads (18-02 flag) is not applied here. Reason: the dev path runs standalone, never under ctest -j, and the installed route's home must stay outside ROOT and build (temporary_root isolation). 18-06 owns the change"
requirements-completed: [AUD-12]
coverage:
  - id: D1
    description: "Public consumer reproduces the Phase 17 game audio byte-exactly through the dev target; positive PCM sha256 equals the Phase 17 literal"
    requirement: "AUD-12"
    verification:
      - kind: integration
        ref: "python3 -B tests/installed_consumer.py --build-dir build/audio-headless --audio-public-only (pcm_sha256 12e55fe4...997b)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Metadata, four refusals, floor(ticks/512) on both partitions, 3584-frame irregular prefix, 17 checkpoints and four controls with exact records"
    requirement: "AUD-12"
    verification:
      - kind: integration
        ref: "--audio-public-only run detail map (positive none, wrong-metadata audio_metadata, wrong-sample audio_sample, withheld-input audio_cue_window, no-drain fifo_full)"
        status: pass
    human_judgment: false
  - id: D3
    description: "C literal tables tied to expected-vectors.json and manifest onsets, with nine rejected in-memory mutations"
    requirement: "AUD-12"
    verification:
      - kind: unit
        ref: "tests/qualification_evidence_contract.py#test_audio_consumer_literal_drift (ctest -R '^qualification_evidence_contract$')"
        status: pass
    human_judgment: false
  - id: D4
    description: "Same harness under ASan/UBSan (AppKit-OFF sanitizer tree), all child stderr empty"
    requirement: "AUD-12"
    verification:
      - kind: integration
        ref: "python3 -B tests/installed_consumer.py --build-dir build/audio-headless-san --audio-public-only"
        status: pass
    human_judgment: false
duration: "about 12 min (19:09Z to 19:21Z)"
completed: 2026-11-25
actuals:
  tokens: 10113
  tasks: 2
  commits: 2
commits: 2
plan_head_before: d5c39805ec2b00de11b8d5a4238e18406088a847
plan_head_after: b03e21bebe85b37a2c0eb1091ec52f4f9a15d111
---

# Phase 18 Plan 03: Installed audio consumer and literal drift control Summary

**`tests/installed/audio_consumer.c` reproduces the Phase 17 fork audio byte for byte through the public API alone. PCM sha256 is 12e55fe4...997b, with 10,240 frames, 544 nonzero and peak 16,256. Its checks use embedded literal tables: profile-5 metadata, profiles 1-4 unavailable, four state-preserving refusals, frames == floor(ticks/512) on regular and irregular partitions, a 3,584-frame irregular prefix that is byte-equal, five onset-relative cue windows and 17 checkpoints. Four controls each fail with their own code. `--audio-public-only` runs it headless, under the sanitizer too, and `test_audio_consumer_literal_drift` ties every table to expected-vectors.json and the manifest's onsets.**

Nothing is installed, copied or registered. CTest still lists 37 tests (HX 32), the copy inventory is unchanged (actual 194,471, 17 inputs) and `validate_evidence` is untouched. No installed_* test, AppKit process, AppKit-ON tree, check.sh or check.py run took place.

## Task commits

| Task | Name | Commit | Files |
|------|------|--------|-------|
| 1 | Tracer: positive path (metadata, game run, literal cues, PCM out) through the dev target and --audio-public-only | bb73c0b | tests/installed/audio_consumer.c, CMakeLists.txt, tests/installed_consumer.py |
| 2 | Refusals, partition prefix, checkpoints, four controls, validate_audio, literal drift control; sanitizer pass | b03e21b | tests/installed/audio_consumer.c, tests/installed_consumer.py, tests/qualification_evidence_contract.py |

## Child records (exact, pinned in AUDIO_RUNS)

| Child | Exit | Detail | frames | nonzero | peak | pcm_bytes | checkpoints | refusals | prefix_frames |
|---|---|---|---|---|---|---|---|---|---|
| positive | 0 | none | 10240 | 544 | 16256 | 40960 | 17 | 4 | 3584 |
| wrong-metadata | 1 | audio_metadata | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| wrong-sample | 1 | audio_sample | 10240 | 544 | 16256 | 0 | 0 | 4 | 3584 |
| withheld-input | 1 | audio_cue_window | 10240 | 0 | 0 | 0 | 0 | 4 | 3584 |
| no-drain | 1 | fifo_full | 0 | 0 | 0 | 0 | 0 | 4 | 0 |

No control left a PCM file, and an existing `--out` path gives `audio_output` with the file untouched. Other fixed codes: audio_refusal, audio_partition, audio_checkpoint, audio_totals, audio_advance, audio_drain, audio_read, audio_setup, plus audio_usage and audio_image, which exit 2.

## Measurements (AppKit-OFF trees, load average about 8-9)

- **Native `--audio-public-only`:** real 0.66 s. Positive 0.218 s, wrong-sample 0.214, withheld-input 0.152, no-drain 0.012, wrong-metadata 0.003.
- **Sanitizer `--audio-public-only`:** real 3.17 s (user 2.85). The positive took 1.186 s, inside the 18-DISCUSS-installed D3 estimate of 1.0-1.4 s. Wrong-sample took 1.153, withheld-input 0.623, no-drain 0.097 and wrong-metadata 0.056. A direct sanitized positive ran in 1.15 s. Every child's stderr was 0 bytes, and the result contained no `ERROR: AddressSanitizer` or `runtime error:` text.
- **qualification_evidence_contract:** 11 tests, 0.88 s via ctest.
- **Wave gate:** the HX `-N` listed 32 tests with no installed_*, original_game_contract or appkit_* names. The run passed 32/32 in 9.64 s.
- **audio_consumer.c is 26,084 bytes,** against the research estimate of about 14 KB. The tables take about 17 KB of that.

## Literal generation (run once)

`python3 -I -B gen_audio_literals.py /path/to/repo` replaced the marker line `/* @GENERATED_LITERALS@ */` in audio_consumer.c. The script lived in the session scratchpad. Its logic:

```python
v = json.load(open(fixture + "expected-vectors.json")); m = json.load(open(fixture + "manifest.json"))
onsets = m["observations"]["onset_frames"]
def table(decl, rows, per_line):  # "static const <decl> = {\n    {a, b}, ...};\n", per_line rows a line
    ...
out  = "static const uint32_t schedule_buttons[16] = {%s};\n" % ", ".join(map(str, v["schedule"]["buttons"]))
out += table("uint32_t cue_windows[5][3]", [(w["step"], v["cues"][w["cue"]]["cue_id"], onsets[str(w["step"])])
                                            for w in v["windows"] if w["cue"]], 5)
out += table("uint32_t checkpoint_words[17][7]", [c["words"] for c in v["checkpoints"]], 1)
out += table("uint32_t checkpoint_cue_words[17][3]", [c["cue_words"] for c in v["checkpoints"]], 6)
for name in ("collect", "win", "replay"):
    out += table("int16_t %s_frames[%d][2]" % (name, len(v["cues"][name]["frames"])), v["cues"][name]["frames"], 6)
```

The schedule macros, `ONSET_BOUND`, `NONZERO_FRAMES`, `PEAK`, `PREFIX_STEP` and the `cues[4]` id table were written by hand. The drift control checks every one of them.

## Drift control (`check_audio_literals`, repository files only)

The control parses the declarations with anchored regular expressions. A body that is not a pure literal table fails as `audio_literal_parse:<name>`. It then requires equality with the vectors and the manifest:
- the schedule: start, step, end, steps and buttons;
- the windows derived from the macros (start frame (start + k x step)/512, 512 frames);
- the `cues[4]` table, mapping ids to arrays and frame counts;
- each cue's frames, its count and the runner's `%d %d\n` sha256, with every cue frame nonzero;
- the cue window steps, which must be exactly {2, 7, 10, 13, 15}, with each row's cue_id equal to `cues[windows[step].cue].cue_id`;
- the onsets, which must equal the manifest pins and stay at or below `onset_bound_frames`;
- the checkpoint ticks, words and cue words;
- the totals: 544 nonzero frames, peak 16,256, and a prefix step that closes the first cue window.

Nine in-memory mutations were all rejected, under seven distinct messages:
- `audio_literal_frames:collect` and `audio_literal_frames:replay`;
- `audio_literal_onsets`, from a C onset and from a manifest pin;
- `audio_literal_cue_ids`, from swapping the cue ids of steps 10 and 13;
- `audio_literal_checkpoints`, from one word and from one cue word;
- `audio_literal_schedule`;
- `audio_literal_totals`.

## Deviations from Plan

1. **[Discretion, stricter] Controls pinned as exact records.** The plan required checkpoints 17 and refusals 4 on the positive only. Each child's full record is now pinned. A control reports what it observed before its stop, so withheld-input shows nonzero 0 (silence), and wrong-sample shows 544 (the stream was otherwise intact). A scratch probe showed `validate_audio` rejecting all eight mutations tried: pcm sha, pcm bytes, a missing run, a detail, a count, refusals, an identity and a status.
2. **[Rule 1, ordering] Validation after the run.** With checkpoints compared during the run, `--withheld-input` would fail at step-01 (`words[6]` 0 vs 32) as `audio_checkpoint`, not the planned `audio_cue_window`. Windows are therefore checked first, then totals, then checkpoints.
3. **[Rule 3] Checkpoint comparisons moved into the Task 1 tracer.** All literal tables were generated in one pass, and an unused `static const` table fails `-Werror`. The tracer therefore compared the 17 checkpoints already. Refusals and the prefix stayed 0 until Task 2, as the plan allowed.
4. **[Rule 2] Empty child stderr required.** A UBSan report does not abort, so a `runtime error:` would otherwise pass with exit 0. The measured sanitized stderr is 0 bytes.
5. **[Clarification] Headers.** The plan says core.h plus the C standard library. The consumer also includes `<fcntl.h>`, `<sys/stat.h>` and `<unistd.h>`, which the O_NOFOLLOW and O_EXCL mitigations (T-18-09, T-18-10) need, and it defines `_DARWIN_C_SOURCE` on Apple as the Phase 17 consumer does. There is still exactly one `<virtuasaturn/` include and no `#include "`.
6. **[Interpretation] Profile-4 refusal.** The profile-4 instance has no FIFO, so the "subsequent valid drain returns the same pending count" check runs on the profile-5 instance that held 8 pending frames across that refusal.
7. **[Rule 3, tooling] Sanitizer tree reconfigure.** `cmake --build build/audio-headless-san --target installed_audio_consumer` failed with "No rule to make target", because that tree was configured before the new target existed. One `cmake -S . -B build/audio-headless-san` fixed it. The cache kept AppKit OFF, sanitizers ON and Debug.
8. **[Discretion] Drift control placement.** The control sits in its own `AudioConsumerLiterals` TestCase, with `check_audio_literals` at module level, so it skips the heavy evidence setUp and stays importable.

**Total deviations:** 8. No assertion was weakened and no expectation was edited to fit core output. The PCM matched the Phase 17 digest on the first run.

## Notes for later plans

- **18-04 / 18-06 copy cap.** audio_consumer.c is 26,084 bytes. Using the 18-01 projection (194,471 + this file + 9,024 + 17,265 + about 9 KB of host growth), the total is about 255.8 KB, leaving roughly 6 KB under 262,144 [I]. Re-measure with `--inventory-only` before fixing the cap.
- **18-06 wiring.** Call `audio_public(target/"installed_audio_consumer", source/"resources/audio-four-cell-game.bin", run, scratch=home)`. The stage labels are `audio_positive`, `audio_wrong_metadata`, `audio_wrong_sample`, `audio_withheld_input` and `audio_no_drain`. The outputs are `audio.pcm` and `audio_<label>.pcm` in the scratch directory, which must not already exist. Sanitized cost is about 3.2 s against the 40 s deadline. Validate with `validate_audio(observation, dict(runner_sha256=..., image_sha256=...))`. `AUDIO_RUNS` and `audio_record()` give the exact synthetic records for the evidence-contract block.
- **System-temp churn (18-02 flag).** The positive PCM read uses `read_regular`, which walks `$TMPDIR`. In the installed route under `ctest -j`, this joins the existing strict reads in the home as a possible `copy_changed`. A build-owned parent would break the `temporary_root` and `runtime_cwd_outside_roots` isolation. One option for 18-06 is a reader anchored at a held home descriptor; that is inference, not measured.

## Known Stubs

None.

## Self-Check: PASSED

- The created file exists. Commits bb73c0b and b03e21b are ancestors of HEAD, and `git rev-list --count d5c3980..HEAD` printed 2 before this docs commit.
- Task 1: the verify printed `pass 12e55fe4...997b` and exited 0, and the tracer re-run after the commit passed too. Acceptance printed 4, 0, 1, 1, 0 and 19,844 bytes, all within limits.
- Task 2: the verify chain exited 0. The five-detail map matched, positive refusals were 4 and checkpoints 17, the evidence contract passed 1/1, and the sanitizer harness passed. Acceptance printed 1, 1, 1, 1 and a protected-diff exit of 0. The file is now 26,084 bytes, still within the 65,536 cap.
- Plan verification: the HX wave gate passed 32/32. `git diff --quiet 60c80f8 -- tests/fixtures src/core.c src/scsp.c src/scsp.h include scripts/check.py .planning/REQUIREMENTS.md` exited 0. There is no `__pycache__` under tests/ or scripts/, and no private path in the changed files.
