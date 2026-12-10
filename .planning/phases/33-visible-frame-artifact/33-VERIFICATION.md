---
phase: 33-visible-frame-artifact
verified: 2026-12-10T07:11:45Z
status: passed
score: 10/10 must-haves verified
covered_files: [".planning/phases/33-visible-frame-artifact/33-01-PLAN.md", ".planning/phases/33-visible-frame-artifact/33-01-SUMMARY.md", ".planning/phases/33-visible-frame-artifact/33-02-PLAN.md", ".planning/phases/33-visible-frame-artifact/33-02-SUMMARY.md", ".planning/phases/33-visible-frame-artifact/33-PRESENTATION.md", "CMakeLists.txt", "README.md", "docs/qualification.md", "scripts/check.py", "src/headless.c", "tests/frame_artifact_contract.c", "tests/headless_frame_record.py", "tests/qualification_evidence_contract.py"]
covered_digest: "v4:sha256:ba5cdd8cb2ea4d517ea7ce18d2d928c5fc9ce098d6b5d06dc659c836f56cf125"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 33: Visible frame artifact Verification Report

**Phase Goal:** A developer can run a build-tree headless frame path that runs an existing original guest on profile 7 and writes a bounded, inspectable PPM (and optional profile-5 WAV) whose bytes equal the published frame.
**Verified:** 2026-12-10T07:11:45Z
**Status:** passed
**Re-verification:** Yes — regenerated on the settled HEAD (`f14ade3`) after the alias-guard fix changed `src/headless.c`.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | The build-tree `virtuasaturn-headless --frame` mode runs the existing original profile-7 tile guest and writes a PPM P6 with the exact 15-byte header and a 215,040-byte RGB24 payload (215,055 total). | ✓ VERIFIED | Fresh run on `f14ade3`: exit 0, `tick=475136`, `frame_id=1`, file 215,055 B, header bytes `50 36 0a 33 32 30 20 32 32 34 0a 32 35 35 0a` (`P6\n320 224\n255\n`), payload 215,040. Fixture is the rights-cleared original guest `build/headless/fixtures/original-tile-game/program.bin`. |
| 2 | The sidecar carries profile, tick, frame-id, width, height, source stride, P6 row bytes, format, payload/total sizes, the pinned rule and the presentation flags, bounded at 4,096 B. | ✓ VERIFIED | Sidecar is 347 B with exactly 15 keys; `profile=7`, `tick=475136`, `frame_id=1`, `width=320`, `height=224`, `stride=640`, `ppm_row_bytes=960`, `pixel_payload_bytes=215040`, `total_bytes=215055`, `rgb555_to_8bit=bit_replication`, `presentation_only=true`, `release_claim=false`. CLI record matches sidecar on tick/frame_id/stride/rule. |
| 3 | The PPM pixels equal the actual `vs_instance_copy_video_frame` bytes under the pinned bit-replication rule, not a re-render or a hand-authored expectation. | ✓ VERIFIED | `frame_artifact_contract --control none` re-runs the guest, copies the published buffer through the public API and converts it with its own independent implementation; exit 0, `{"status":"pass","frame_id":1,"tick":475136,"payload_bytes":215040,"total_bytes":215055}`. `src/core.c:852-854` is `memcpy(destination, published, VIDEO_FRAME_CAPACITY)`. Decoded payload is 70,144 black, 768 red `(255,0,0)` and 768 blue `(0,0,255)` pixels, matching the guest palette under bit replication. |
| 4 | The wrong-pixel, truncated-frame and missing-frame controls each fail closed with a typed detail and the exact public API status. | ✓ VERIFIED | Direct runs each exit 1: `{"detail":"wrong_pixel","control":"wrong-pixel"}`; `{"detail":"truncated_frame","control":"truncated-frame","api_status":4}`; `{"detail":"missing_frame","control":"missing-frame","api_status":6}`. Truncated requires `VS_LIMIT_EXCEEDED` (4) for a one-byte-short capacity; missing requires `VS_NOT_READY` (6) before any advance. The registered harness asserts the same typed details/statuses and ran green. |
| 5 | A zero tick budget fails closed with `frame_unavailable` and leaves no PPM or sidecar. | ✓ VERIFIED | `--ticks 0 --out zero.ppm` exits 1 with `{"status":"fail","detail":"frame_unavailable"}`; neither `zero.ppm` nor `zero.ppm.json` exists afterward. (The documented exception — a `--wav`-only zero-tick run writes an empty 44-byte bounded header and exits 0 — is qualified in the docs and is not a frame claim.) |
| 6 | The optional profile-5 WAV is real: a 44-byte-header RIFF/WAVE, S16 stereo 44,100 Hz, `data == frames*4`, bounded, with nonzero samples. | ✓ VERIFIED | Run on the literal schedule: exit 0, `frames=10240`, `wav_bytes=40960`, file 41,004 B; header `RIFF`/`WAVE`/`fmt `/`data`, PCM fmt 1, 2 channels, 44,100 Hz, byte rate 176,400, block align 4, 16 bits, `data=40960`, at least one nonzero S16 sample. Zero-tick WAV-only run writes 44 B, `frames=0`, exit 0. |
| 7 | The artifact is build-local, git-ignored, untracked and not installed, and the record plainly states presentation-not-correctness with no release claim. | ✓ VERIFIED | `.gitignore:1` ignores `build/`; `git check-ignore` accepts the artifact and `git ls-files --error-unmatch` rejects it; `install(TARGETS virtuasaturn ...)` is the only target install and `build/headless/install_manifest.txt` has no headless/frame entry. `33-PRESENTATION.md` and the qualification delta state presentation-not-correctness, not installed, no release claim. (See Residual Risks: the not-installed sub-claim is static CMake/manifest evidence, G1.) |
| 8 | The headless test count is 57 in the gate sets, the qualification invariant, the README and the qualification delta. | ✓ VERIFIED | `scripts/check.py` REQUIRED and HEADLESS both include `headless_frame_artifact`; `tests/qualification_evidence_contract.py:870` asserts `len(HEADLESS)==57`; `README.md:23` says "runs the 57 tests"; `docs/qualification.md:2425` says "Headless count: 57". |
| 9 | The registered `headless_frame_artifact` carries `RESOURCE_LOCK vs_build_tree`, that membership is in `LOCK_GROUPS`, and the full headless gate passes 57 tests with 0 failed/skipped. | ✓ VERIFIED | `CMakeLists.txt:925-933` sets `TIMEOUT 30` and `RESOURCE_LOCK vs_build_tree` above the sanitizer block; `LOCK_GROUPS["vs_build_tree"]` includes it; `qualification_evidence_contract` passes. `./scripts/check.sh --headless` → `pass`, 57 tests, 0 failed, 0 skipped, `headless_frame_artifact` ran and passed in 0.44 s; `commit_sha=f14ade3210be932e19a519e6121837f4c31cc74d`, `source_dirty=false`. |
| 10 | The CLI refuses an output path that resolves to the input image (exact, `./`-spelled, symlinked or hardlinked) or that collides with another output, before any read or write, so a run never truncates or deletes the input. | ✓ VERIFIED | `frame_paths_equal` (`src/headless.c:1430-1456`) compares `(st_dev, st_ino)` for existing names and parent-dir identity plus final component otherwise; the guard runs at `:1632-1645` before any read/open. Manual runs: exact alias, `./`-spelled alias, absolute-target symlink and hardlink all exit 1 `output_aliases_image` with the input SHA-256 unchanged; same-path and `./`-spelled output collisions exit 1 `output_collision`; a pre-existing `previous.ppm` survives a failed run byte-for-byte. The registered harness asserts the same and passed. |

**Score:** 10/10 truths verified (0 present, behavior-unverified)

### Deferred Items

None — every roadmap success criterion for Phase 33 is met in this phase. The installed CLI/preview route, PNG/terminal preview and any publishable artifact remain deferred to v1.8 per the phase context, but they are not Phase 33 success criteria.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `src/headless.c` | `--frame` mode, PPM writer, sidecar, optional WAV, resolved-identity output guard | ✓ VERIFIED | 821 added lines across the phase; `frame_main` dispatched from `main`; uses the public copy API and bounded reader; `wrote_*` flags gate cleanup; all writes checked. `verify.artifacts` passed. |
| `tests/frame_artifact_contract.c` | Independent equality comparator plus typed controls | ✓ VERIFIED | Re-runs the guest, copies the published frame, independently converts and compares every payload byte; three typed controls. `verify.artifacts` passed. |
| `tests/headless_frame_record.py` | Registered end-to-end harness | ✓ VERIFIED | Standard library + `bounded_process`; 20 s deadlines; validates PPM, sidecar, comparator, controls, WAV, zero-budget, alias/collision, git-ignored/untracked, previous-artifact preservation. Registered test passed in 0.44 s. |
| `CMakeLists.txt` | Build target and CTest registration | ✓ VERIFIED | `frame_artifact_contract` links `virtuasaturn`; `headless_frame_artifact` registered with `TIMEOUT 30` and `RESOURCE_LOCK vs_build_tree` above the sanitizer block. No dependency/install addition. |
| `scripts/check.py` | Required/headless membership | ✓ VERIFIED | Name present in both literals; sets remain disjoint from NATIVE. |
| `tests/qualification_evidence_contract.py` | Count invariant and lock membership | ✓ VERIFIED | `len(HEADLESS)==57`; `headless_frame_artifact` in `LOCK_GROUPS["vs_build_tree"]`. |
| `docs/qualification.md` | Phase 33 delta | ✓ VERIFIED | Records bounds, rule, controls, presentation-only, alias guard and unobserved boundary. |
| `.planning/phases/33-visible-frame-artifact/33-PRESENTATION.md` | Presentation-not-correctness record | ✓ VERIFIED | Contains "presentation, not correctness", 215,040, not installed and no release claim. |

### Key Link Verification

`verify.key-links` reports `all_verified: true` for both plans (6/6 links).

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `src/headless.c` | `src/core.c` | `vs_instance_copy_video_frame` | WIRED | `frame_main` copies the published frame at the first `VS_OK`; the copy API `memcpy`s the published buffer (`src/core.c:852-854`). |
| `tests/frame_artifact_contract.c` | `src/core.c` | `vs_instance_copy_video_frame` | WIRED | Comparator re-runs the guest and converts the actual copied bytes; `wrong-pixel`/`truncated-frame`/`missing-frame` exercise the API refusals. |
| `tests/headless_frame_record.py` | `src/headless.c` | `--frame` | WIRED | Harness invokes the CLI PPM and WAV paths; the registered test passes. |
| `scripts/check.py` | `CMakeLists.txt` | `headless_frame_artifact` | WIRED | Same literal name in both required/headless sets and the registration; gate selection matches. |
| sidecar rule string | harness `RULE` constant | exact string equality | WIRED | Harness requires the exact `r8=(r5<<3)|(r5>>2); g8=...; b8=...` string and `bit_replication`. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| PPM payload | `rgb555` → `ppm_payload` | `vs_instance_copy_video_frame` of the guest-published frame | Yes — real red/blue tile pattern (768 red + 768 blue pixels on 70,144 black) | ✓ FLOWING |
| Sidecar | `frame_info`, `observed_tick` | copy API and advance result | Yes — `frame_id=1`, `tick=475136` from the run | ✓ FLOWING |
| WAV | `wav_pcm` | `vs_instance_audio_read` drain loop | Yes — 10,240 S16 stereo frames, nonzero samples | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Profile-7 PPM path | `virtuasaturn-headless --frame <tile> --profile 7 --ticks 1048576 --out frame.ppm` | exit 0; 215,055 B; exact header; tick 475136, frame_id 1 | ✓ PASS |
| Equality comparator | `frame_artifact_contract --control none` | exit 0; tick/frame_id match | ✓ PASS |
| Wrong-pixel control | `frame_artifact_contract --control wrong-pixel` | exit 1; `wrong_pixel` | ✓ PASS |
| Truncated-frame control | `frame_artifact_contract --control truncated-frame` | exit 1; `truncated_frame`, api_status 4 | ✓ PASS |
| Missing-frame control | `frame_artifact_contract --control missing-frame` | exit 1; `missing_frame`, api_status 6 | ✓ PASS |
| Zero tick budget | `--ticks 0 --out zero.ppm` | exit 1; `frame_unavailable`; no files | ✓ PASS |
| Profile-5 WAV | `--frame <audio> --profile 5 --ticks 5242880 --wav audio.wav --input-*` | exit 0; RIFF/WAVE S16 stereo 44.1 kHz, 40,960 data B, nonzero | ✓ PASS |
| Zero-tick WAV-only | `--profile 5 --ticks 0 --wav x.wav` | exit 0; 44 B header; frames=0 | ✓ PASS |
| Alias guard (exact/`./`/symlink/hardlink) | `--frame image --out <alias>` | exit 1; `output_aliases_image`; input SHA unchanged | ✓ PASS |
| Output collision (same/`./`) | `--out X --wav X` | exit 1; `output_collision` | ✓ PASS |
| Previous artifact preserved | failed run over pre-existing `--out` | pre-existing bytes unchanged | ✓ PASS |
| Registered test | `ctest -R '^headless_frame_artifact$'` | Passed 0.44 s | ✓ PASS |
| Full headless gate | `./scripts/check.sh --headless` | `pass`, 57 tests, 0 failed, 0 skipped | ✓ PASS |

### Probe Execution

Not applicable: Phase 33 is a headless observability/CLI phase, and neither PLAN declares a `scripts/*/tests/probe-*.sh` probe. The registered `headless_frame_artifact` CTest is the runnable check and was executed above.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| OBS-01 | 33-01, 33-02 | Build-tree headless frame path runs an existing original guest on profile 7 and writes a bounded PPM (<=215,040 payload) with profile/tick/frame-id/geometry/stride metadata; optional profile-5 WAV. | ✓ SATISFIED | Truths 1, 2, 6, 9. |
| OBS-02 | 33-01, 33-02 | The PPM equals the `vs_instance_copy_video_frame` bytes under a pinned RGB555-to-8-bit rule; a wrong-pixel and a truncated-frame control fail closed. | ✓ SATISFIED | Truths 3, 4, 5. |

No orphaned requirements: REQUIREMENTS.md maps only OBS-01 and OBS-02 to Phase 33, and both are claimed by the plans.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | No `TBD`/`FIXME`/`XXX` debt markers in any phase-changed file | — | — |
| — | — | No stub returns, empty handlers or hardcoded-empty rendering in the frame path; the frame payload is real guest data | — | — |

No blockers. One bookkeeping observation: `.planning/STATE.md:49-50` and `.planning/PROJECT.md` still carry the Phase 32 "56-test" historical statement. The live gate literals (check.py, qualification invariant, README, qualification delta) are all 57 and consistent; the STATE/PROJECT refresh belongs to phase-completion bookkeeping, not the gate.

### Human Verification Required

None. The phase goal is byte-level artifact equality and fail-closed controls, all machine-checked. No visual, real-time, external-service or UX judgment is needed to establish the stated goal. The unobserved boundary (native/AppKit presentation, Saturn hardware timing, retail/firmware/disc boot, other hosts/loads) is documented in `33-PRESENTATION.md` and the qualification delta and is explicitly out of scope.

### Gaps Summary

No gaps. All ten must-have truths are verified against executed behavior on the settled HEAD `f14ade3`: the build-tree `--frame` path runs the original profile-7 guest and writes an exact 215,055-byte PPM plus a bounded 15-key sidecar; an independent comparator proves every PPM payload byte equals the actual published `vs_instance_copy_video_frame` bytes under the pinned bit-replication rule; the wrong-pixel, truncated-frame and missing-frame controls plus the zero-tick budget all fail closed with typed details; the optional profile-5 WAV is a real bounded RIFF/WAVE S16 stereo 44.1 kHz artifact with nonzero samples; the resolved-identity alias guard and the output-collision guard refuse before any read/write and preserve the input; the artifact is build-local, git-ignored, untracked and not installed; and the 57-test headless gate, count literals, `LOCK_GROUPS` membership and registration are consistent and pass.

## Deviations

1. **Relative target paths in the CTest registration.** The harness is registered with `./$<TARGET_FILE_NAME:...>` and build-dir-relative fixture paths so the filtered `ctest --show-only=json-v1` selection stays under the unchanged 65,536-byte collector bound. CTest runs the test with the build directory as its working directory, so the paths resolve to the exact built binaries and fixtures; the registered test passed. No bound, deadline or cap was changed. Documented in the CMake comment and the 33-02 SUMMARY.
2. **Post-review hardening.** The review fixes (`2fffd3e..f14ade3`) added the `capacity + 1` image buffer (CR-01), wrote-artifact-only cleanup (CR-02), `ppm_row_bytes` beside the source stride (WR-01), the geometry cross-check (IN-01), the free on success (IN-03), the output-collision guard (IN-04) and the resolved-identity alias guard (WR-03). These are additive hardening of the same `--frame` path; the phase diff remains confined to `src/headless.c`, `tests/headless_frame_record.py`, `docs/qualification.md` and `33-PRESENTATION.md`, with no core, native, CMake or dependency change.

## Residual Risks

- **G1 — "not installed" is static evidence.** The headless gate has no executing assertion for the install surface. Evidence is `install(TARGETS virtuasaturn ...)` (`CMakeLists.txt:50`) and the generated `build/headless/install_manifest.txt`, which contains no headless/frame target. No install rule references `virtuasaturn-headless` or `frame_artifact_contract`; a future CMake edit could add one without the headless gate noticing. Low impact; documented per the validation record.
- **G2 — literal bound and metadata placement.** The roadmap says "PPM of at most 215,040 bytes"; the implementation writes a 215,055-byte file whose *pixel payload* is exactly 215,040 bytes plus the separately bounded 15-byte header. The phase context and plan explicitly adopted this interpretation ("the 215,040-byte bound applies to the 320*224*3 pixel payload; the ASCII header is separately bounded"), and the qualification delta records it. The metadata lives in the sidecar, not inside the PPM, as the context decided. The payload is fixed-size and never larger.
- **Sparse frame.** The tile guest publishes a mostly black frame with red/blue strips in rows 0–7. The comparator compares all 215,040 payload bytes (and the wrong-pixel control flips one byte and fails), so the sparseness does not weaken the equality claim, but a reader should not mistake the visual for a rich scene.
- **Software-model observation.** The artifact is headless, non-canonical software-model evidence; it is not Saturn hardware truth, a compatibility claim or release evidence.
- **Security residuals (from 33-SECURITY.md, all below the high block threshold).** (a) CLI build-tree confinement is enforced only by the Python harness; the CLI accepts arbitrary `--out`/`--wav` paths. (b) A TOCTOU remains between the alias guard and `fopen(...,"wb")` for a concurrent local actor (developer-local paths, not a remote boundary). (c) `frame_main` uses ~437 KB of stack (image + RGB555 + PPM payload buffers); acceptable on a desktop host and not a modeled threat.
- **Historical count prose.** STATE.md/PROJECT.md still describe the Phase 32 56-test gate; live literals are 57. No gate inconsistency.

## Unobserved Boundary

- Native/AppKit presentation and host audio output.
- Saturn hardware timing; the guest cadence is synthetic policy.
- Retail, firmware and disc boot.
- Other hosts and other host loads.

---

_Verified: 2026-12-10T07:11:45Z_
_Verifier: Claude (gsd-verifier)_
