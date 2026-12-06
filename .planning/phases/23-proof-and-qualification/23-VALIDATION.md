---
phase: "23"
slug: "proof-and-qualification"
status: planned
nyquist_compliant: false
wave_0_complete: true
---

# Phase 23 validation

## Execution dependencies

| Wave | Plan | Required inputs | Result consumed later |
|------|------|-----------------|-----------------------|
| 1 | 23-01 | Phase 20 public seam and Phase 22 branch/exception model | Copied CPU query and one developer CLI used by both proof lanes |
| 1 | 23-04 | Phase 20's retained five-guest workload and baseline | Reviewed final-source comparison command |
| 2 | 23-02 | 23-01 CLI, pinned Phase 20–22 tools and current C oracle | Independent assembly/C proof and negative controls |
| 2 | 23-03 | 23-01 query, the established installed project and integrated 23-02 qualification test edits | Verified relocated public consumer and size/timing evidence |
| 3 | 23-05 | All preceding deliverables | Independent review and security audit, frozen checks, qualification and goal verification |

Wave 0 uses the existing CMake, CTest, Python standard library, and approved local compiler setup. A missing pinned tool is incomplete proof. In Wave 2, integrate 23-02 before dispatching 23-03 because both plans edit `tests/qualification_evidence_contract.py`. Shared build-tree selections, installations and throughput measurements run serially after integration.

## Sample and launch rules

- Run tests in the background with a task-owned workspace and without UI focus or speaker output. Reap task-owned processes and remove disposable outputs after retaining normalized evidence.
- Obtain independent review of the exact changed process and selection paths before their first execution. Record reviewer, examined source identity, cache and executable/path findings, and verdict in the owning plan summary. Re-review further launch-sensitive edits before execution. The final phase-wide security audit is a separate deliverable.
- Use only the AppKit-OFF and native-tests-OFF build caches for CTest. For each targeted selection first run the identical anchored regex with `-N --fixture-exclude-any '.*'` and inspect exact names. Inspect the JSON registry for changed commands or fixtures and require the literal command closure. Reject installed-validator fixtures and native executable argv. Repeat with the same selection, `--no-tests=error --output-on-failure`, and require pass, not skip, in each named result.
- After adding `profile6_guest_proof`, the qualification invariant pins all 43 headless entries by count and requires the new member. The test registry and lock-group invariant place `profile6_guest_proof` and `qualification_evidence_contract` in the same `vs_build_tree` lock group.
- After an integrated wave use `./scripts/check.sh --headless`. Let the final frozen-source invocation also satisfy its matching wave gate. The existing check uses the explicit fixture-free allowlist and emits non-canonical evidence. Use no bare check, native mode, AppKit-ON CTest, or native app processes.
- Phase 22 retained an unrelated `original_graphics_game_contract` child timeout at the existing 10 s deadline, with a stop on retrying the full sanitizer aggregate. Preserve the stop. The final focused sanitizer selection and separate installed run are fresh, non-canonical evidence. Keep the aggregate timeout as its own recorded limitation.

## Final command ladder

Configure and build the exact named sanitizer tree if needed. Inspect the headless tree from the successful plain check as well. Use the project’s existing CMake generator and sanitizer options. Before each CTest and headless install, verify exactly one `VS_ENABLE_APPKIT:BOOL=OFF` and one `VS_ENABLE_NATIVE_TESTS:BOOL=OFF` in the relevant cache.

```sh
./scripts/check.sh --headless
cmake -G 'Unix Makefiles' -S . -B build/headless-sanitize -DCMAKE_BUILD_TYPE=Debug -DVS_ENABLE_APPKIT=OFF -DVS_ENABLE_NATIVE_TESTS=OFF -DVS_ENABLE_SANITIZERS=ON
cmake --build build/headless-sanitize
ctest --test-dir build/headless-sanitize -N --fixture-exclude-any '.*' -R '^(profile6_contract|profile6_runner_contract|profile6_guest_proof|cpu_classification_sweep|sh2_noncontrol_contract|sh2_kernel_oracle|qualification_evidence_contract|sanitizer_halt_contract)$'
ctest --test-dir build/headless-sanitize --show-only=json-v1 --fixture-exclude-any '.*' -R '^(profile6_contract|profile6_runner_contract|profile6_guest_proof|cpu_classification_sweep|sh2_noncontrol_contract|sh2_kernel_oracle|qualification_evidence_contract|sanitizer_halt_contract)$'
env -u ASAN_OPTIONS -u UBSAN_OPTIONS -u LSAN_OPTIONS ctest --test-dir build/headless-sanitize -j 1 --fixture-exclude-any '.*' -R '^(profile6_contract|profile6_runner_contract|profile6_guest_proof|cpu_classification_sweep|sh2_noncontrol_contract|sh2_kernel_oracle|qualification_evidence_contract|sanitizer_halt_contract)$' --no-tests=error --output-on-failure
python3 -B tests/test_cpu_baseline_measurement.py
```

Read inventory before each separate installed check. Retain exact installed receipts with profile-6 observation, copied bytes, installed header/archive identity, native exclusions and elapsed time.

```sh
python3 -B tests/installed_consumer.py --build-dir build/headless --inventory-only
python3 -B tests/installed_consumer.py --build-dir build/headless-sanitize --inventory-only
env -u ASAN_OPTIONS -u UBSAN_OPTIONS -u LSAN_OPTIONS python3 -B tests/installed_consumer.py --build-dir build/headless --consumer-source tests/installed --fixture build/headless/fixtures/vdp2-frame/program.bin --original-image build/headless/fixtures/original-game/program.bin --original-manifest tests/fixtures/original-game/manifest.json --no-native
env -u ASAN_OPTIONS -u UBSAN_OPTIONS -u LSAN_OPTIONS python3 -B tests/installed_consumer.py --build-dir build/headless-sanitize --consumer-source tests/installed --fixture build/headless-sanitize/fixtures/vdp2-frame/program.bin --original-image build/headless-sanitize/fixtures/original-game/program.bin --original-manifest tests/fixtures/original-game/manifest.json --no-native --sanitize
```

Run the five-guest measurement independently of other running tests, using a fresh report name below the permitted output root. Retain its normalized comparison as `23-QUAL01-FINAL.json`. The reported original-game guest runs use the retained idle, fixed-tick recipes, separate from scripted play tests.

```sh
python3 -B scripts/capture_cpu_baseline.py qual01 --tree build/headless --compare tests/fixtures/cpu-baseline/qual01-baseline.json --runs 5 --measurement-output build/phase23-qualification/qual01.json
wc -c scripts/build_sh2_tracer.py
```

Keep the established 58 s canonical deadline, 300 s headless deadline, 40 s installed overall limit (36 s owner escalation trigger, 45 s canonical CTest limit), 65,536 bytes per copied file and 262,144 bytes total, and the tracer builder's 65,536-byte limit. Preserve the kernel proof’s 4096-byte generated image cap, 200,000-tick cap, 10 s CTest timeout and 7 s proof child envelope. Preserve the public direct-load 65,536-byte image cap and 4096-tick API call maximum. Measure and report actual payload and stage sizes/times. Apply the existing headless load policy. Record any measured limit conflict and keep its bound.

## Requirement sampling

| Requirements | Plan/task | Automated observation |
|--------------|-----------|-----------------------|
| RUN-01 | 23-01 T1–T3 | CLI exact stops, fault details, CPU/memory and malformed/refused input on public build |
| RUN-02 | 23-01 T1, 23-03 T1 | Public snapshots, null/profile precedence, output and machine preservation, branch state and independent installed observation |
| PRF-01 | 23-02 T1–T2 | Assembly frame/continuation, independent compiled C output, wrong vector, wrong PC and altered result all checked through public execution |
| PRF-02 | 23-03 T1–T2 | Relocated public CMake target and exact no-native observation in both build modes, plus evidence-schema refusal controls |
| QUAL-01 | 23-04 T1–T2, 23-05 T2 | Exact baseline and final five-guest repeated measurement with output parity, rates and load context |
| QUAL-02 | 23-05 T1–T3 | Frozen plain/focused sanitizer and relocated evidence, timings and bytes, independent security and review, explicit unobserved boundary |

## Multi-source coverage audit

| Source | Item | Plans | Status |
|--------|------|-------|--------|
| GOAL | Bounded developer run and additive copied state | 23-01 | Covered |
| GOAL | Original guest and relocated public proof | 23-02, 23-03 | Covered |
| GOAL | Frozen-source comparison, cost and observation boundary, independent security audit | 23-04, 23-05 | Covered |
| REQ | RUN-01 | 23-01 T1–T3 | Covered |
| REQ | RUN-02 | 23-01 T1, 23-03 T1 | Covered |
| REQ | PRF-01 | 23-02 T1–T2 | Covered |
| REQ | PRF-02 | 23-03 T1–T2 | Covered |
| REQ | QUAL-01 | 23-04 T1–T2, 23-05 T2 | Covered |
| REQ | QUAL-02 | 23-05 T1–T3 | Covered |
| RESEARCH | Public staged query, pointer-first refusals and snapshot checks | 23-01 T1 | Covered |
| RESEARCH | Separate host intake, image and address limits, precise bounded JSON | 23-01 T1–T2 | Covered |
| RESEARCH | Assembly vector and saved-PC evidence independent of C computation and exact sensitivity controls | 23-02 T1–T2 | Covered |
| RESEARCH | Public relocation with package/copy closure and unchanged caps | 23-03 T1–T2, 23-05 T2 | Covered |
| RESEARCH | Exact prior five-guest workload, digest comparison, tracer timer noise and no speed claim | 23-04 T1–T2, 23-05 T2–T3 | Covered |
| RESEARCH | Scope the sanitizer evidence and preserve aggregate timeout and no-retry | 23-05 T2–T3 | Covered |
| RESEARCH | Source freeze before authority handoff and headless qualification without a native grant | 23-05 T1–T3 | Covered |
| CONTEXT | All canonical public CPU fields and branch-delay state, private interrupt bookkeeping | 23-01 T1, 23-03 T1 | Covered |
| CONTEXT | Copied output and immutable refusal; provisional profile-6-only query | 23-01 T1 | Covered |
| CONTEXT | Host-only image loading, explicit limits, deterministic result and clear refusals | 23-01 T1–T2 | Covered |
| CONTEXT | Original separate guest proofs, three negative controls and relocated public consumer | 23-02 T1–T2, 23-03 T1–T2 | Covered |
| CONTEXT | Unchanged limits, headless evidence, all unobserved claims and frozen-source native decision | 23-04 T1–T2, 23-05 T1–T3 | Covered |

Production interrupt sources, hardware access, protected assets and publication are outside Phase 23. The native authority decision remains conditional on the final freeze and existing prerequisites. Before that boundary the only execution is headless. Populate actual results and mark validation complete only after running the applicable gates and recording the independent audits.
