---
phase: 33-visible-frame-artifact
validated: 2026-12-10
status: partial
score: 5/6 roadmap criteria covered, 1 partial
requirements:
  OBS-01: covered
  OBS-02: covered
gaps:
  - id: G1
    severity: WARNING
    item: "Roadmap SC4 sub-claim 'not installed'"
    reason: "Static CMake/install-manifest evidence only; no executing assertion in the headless gate."
  - id: G2
    severity: WARNING
    item: "Literal OBS-01/SC1 bound and metadata placement"
    reason: "Written PPM is 215,055 bytes and metadata lives in a sidecar; adopted payload-bound/sidecar interpretation is documented in 33-CONTEXT and 33-VERIFICATION."
tests_added: 0
ad_hoc_mutation_checks: 11
gate: "./scripts/check.sh --headless -> pass, 57 tests, commit_sha f14ade3, source_dirty false"
---

# Phase 33: Visible Frame Artifact Validation

**Validated:** 2026-12-10
**Scope:** OBS-01, OBS-02, and the four Phase 33 ROADMAP success criteria. Headless-only; no native, no product bound raised, no implementation changes.
**Result:** `partial` — every behavioral requirement has an executing test that passes and that rejects a violated property; one roadmap sub-claim (not installed) has static evidence only.

## Requirement-to-Evidence

| Item | Requirement | Status | Observing test / evidence | Adversarial check |
|------|-------------|--------|---------------------------|-------------------|
| OBS-01 | Build-tree headless frame path runs an existing original guest on profile 7, writes bounded PPM (<=215,040) with profile/tick/frame-id/geometry/stride metadata; optional profile-5 WAV | COVERED | `tests/headless_frame_record.py` runs the CLI on `fixtures/original-tile-game/program.bin`, validates exact 215,055-byte P6 (`15 + 215,040`), the 15-key sidecar, and the profile-5 WAV. Registered CTest `headless_frame_artifact` passed (0.64 s). | Literal bound caveat G2; payload is exactly 215,040 and the file is fixed-size, never larger. |
| OBS-02 | PPM equals `vs_instance_copy_video_frame` bytes under the pinned RGB555-to-8-bit rule; wrong-pixel and truncated controls fail closed | COVERED | `tests/frame_artifact_contract.c` re-runs profile 7, copies the published buffer through the public API (`src/core.c:852-854` is a `memcpy` of the published frame), independently applies bit replication (`:155-183`), and compares all 215,040 bytes. `--control none` passes with `tick=475136, frame_id=1`. | 5 external PPM mutations rejected; all-black payload rejected; sidecar tamper ignored; see matrix below. |
| SC1 | Build-tree headless frame command runs original profile-7 guest and writes PPM with metadata; optional WAV | COVERED | Same harness: `status=pass, profile=7, tick=475136, frame_id=1, width=320, height=224, stride=640, ppm_row_bytes=960, format=P6`; WAV run `profile=5, frames=10240, wav_bytes=40960`. | See G2 for the payload-bound/sidecar interpretation. |
| SC2 | PPM pixels equal the copy-API bytes under the pinned rule | COVERED | Comparator `none` plus harness `contract_match` (tick/frame_id/sizes). | Wrong-byte, truncated, oversized, bad-header and all-black mutants all rejected. |
| SC3 | Wrong-pixel and truncated-frame controls fail closed with typed errors | COVERED | Direct runs: `wrong_pixel` exit 1; `truncated_frame` exit 1 with `api_status=4` (`VS_LIMIT_EXCEEDED`); plus `missing_frame` exit 1 with `api_status=6` (`VS_NOT_READY`). Harness asserts exact detail/status. | Controls are non-vacuous: if the comparator accepted, it emits `*_accepted` and the harness's exact-detail check fails. |
| SC4 | Artifact stays in `build/`, not installed or committed, no correctness/release claim | PARTIAL | Harness `check_artifact`: under `--work-dir`, `git check-ignore` accepts, `git ls-files --error-unmatch` rejects. Sidecar `presentation_only=true, release_claim=false` validated. Not-installed: `CMakeLists.txt:50` installs only `virtuasaturn`; `build/headless/install_manifest.txt` contains no headless/frame target. | G1: the not-installed sub-claim is static, not an executing gate assertion. |
| Gate | 57-test headless selection, registration, lock group | COVERED | `./scripts/check.sh --headless` -> `pass`, 57 tests, 0 failed/skipped, `commit_sha f14ade3210be932e19a519e6121837f4c31cc74d`, `source_dirty false`. `CMakeLists.txt:925-933` registers with `TIMEOUT 30` and `RESOURCE_LOCK vs_build_tree`; `qualification_evidence_contract.py:51,870` declares membership and `len(HEADLESS)==57`. | Rebuilt `virtuasaturn-headless` and `frame_artifact_contract` at HEAD before running. |

## Adversarial Mutation Matrix (executed)

Baseline: CLI wrote `tick=475136, frame_id=1`, PPM 215,055 bytes with header `P6\n320 224\n255\n`; comparator `none` exit 0. The real frame is 70,144 black, 768 red `(255,0,0)` and 768 blue `(0,0,255)` pixels.

| # | Injected violation | Command | Expected | Actual |
|---|--------------------|---------|----------|--------|
| 1 | Flip one payload byte | `frame_artifact_contract --control none` | reject | `{"detail":"wrong_pixel"}` exit 1 |
| 2 | Truncate one payload byte | same | reject | `{"detail":"ppm_size"}` exit 1 |
| 3 | All-zero payload, valid header | same | reject (proves expected is real guest data, not a re-render) | `{"detail":"wrong_pixel"}` exit 1 |
| 4 | Corrupt first header byte | same | reject | `{"detail":"ppm_header"}` exit 1 |
| 5 | Append one byte (oversized) | same | reject | `{"detail":"ppm_size"}` exit 1 |
| 6 | Tamper sidecar `tick`/`frame_id` | same | comparator unaffected (equality is against the copied frame, not the sidecar) | still `status=pass` with the real `tick=475136, frame_id=1` |
| 7 | `--ticks 0` with `--out` | CLI | exit 1, no PPM/sidecar | `{"detail":"frame_unavailable"}` exit 1; no files |
| 8 | `--out` exactly equals input | CLI | typed refusal, input preserved | `{"detail":"output_aliases_image"}` exit 1; SHA-256 unchanged |
| 9 | `--out` = `./`-spelled input; symlink to input | CLI | typed refusal | `output_aliases_image` exit 1 (both) |
| 10 | `--out` equals `--wav`; `./`-spelled collision | CLI | typed refusal | `output_collision` exit 1 (both) |
| 11 | Profile-5 WAV / zero-tick WAV | CLI | bounded RIFF/WAVE; empty header only | 41,004 B, `RIFF/WAVE/fmt /data`, stereo 44,100 Hz S16, `data=40960`, nonzero; zero-tick `frames=0`, 44 B, exit 0 |

The controls in the registered harness cover items 1, 2, 7, 8-10 persistently. Items 3-6 are ad-hoc checks that confirm the equality comparator is genuinely bound to the copied frame.

## Gaps

### G1 — WARNING — "not installed" is static evidence only
- **Item:** ROADMAP SC4 sub-claim that the frame path/binary is not installed.
- **Why partial:** The headless gate has no executing assertion for the install surface. Evidence is `install(TARGETS virtuasaturn ...)` (`CMakeLists.txt:50`) and the generated install manifest, both inspected; the `installed_*` tests are native-gated and did not run in this build.
- **Impact:** Low. No install rule references `virtuasaturn-headless` or `frame_artifact_contract`, and the manifest is empty of them. A future CMake edit could add one without the headless gate noticing.
- **Recommendation:** If a non-native install-manifest check exists or is cheap, add one; otherwise keep the static evidence in the qualification record.

### G2 — WARNING — literal bound and metadata placement
- **Item:** OBS-01/SC1 says "PPM (<=215,040 bytes) with ... metadata"; the written file is 215,055 bytes and metadata is in `<out>.json`.
- **Status:** Adopted interpretation, not a defect. `33-CONTEXT.md:22-24` explicitly applies the 215,040 bound to the pixel payload and places metadata in a sidecar; `33-VERIFICATION.md` records it as a residual risk; the harness pins the exact 215,055 total and the 15-key sidecar.
- **Impact:** None for the adopted contract; a reader of the roadmap wording alone would be surprised.

### Non-gaps confirmed
- **Zero-tick WAV exception:** `--profile 5 --wav X --ticks 0` writes a 44-byte header and exits 0; this is documented (IN-02) and tested, while `--ticks 0 --out` fails closed. Not a gap.
- **Stride semantics:** sidecar now carries both `stride=640` (source RGB555 row) and `ppm_row_bytes=960` (P6 row), validated by the harness. Not a gap.
- **Missing-frame control:** requires `VS_NOT_READY` (6) before any advance; distinct from the truncated control's `VS_LIMIT_EXCEEDED` (4). Not a gap.

## Tests Added

None. The properties requested by the audit (wrong-pixel, truncated, missing, zero ticks, alias, collision) are already exercised persistently by the registered harness and the comparator controls; the remaining checks (all-black, oversized, header, sidecar tamper) were run ad hoc against the built binaries and did not warrant new files.

## Files

- Harness: `/Users/example/projects/virtuasaturn/tests/headless_frame_record.py`
- Comparator: `/Users/example/projects/virtuasaturn/tests/frame_artifact_contract.c`
- CLI: `/Users/example/projects/virtuasaturn/src/headless.c`
- Registration: `/Users/example/projects/virtuasaturn/CMakeLists.txt:925-933`
- Gate literals: `/Users/example/projects/virtuasaturn/scripts/check.py:41,69`, `/Users/example/projects/virtuasaturn/tests/qualification_evidence_contract.py:51,870`

## Verdict

**partial** — no BLOCKER and no MISSING behavioral coverage. OBS-01, OBS-02, SC1, SC2, SC3 and the 57-test gate are covered by executing tests that were shown to fail on violated properties. SC4 is covered except that "not installed" rests on static CMake/manifest evidence (G1), and the literal PPM-bound/metadata wording is satisfied only under the documented payload/sidecar interpretation (G2).
