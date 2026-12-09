---
phase: "23"
slug: "proof-and-qualification"
status: complete
nyquist_compliant: true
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

## Final results (2026-12-09, frozen source `89aca68`)

All runs below were executed once on the frozen source: HEAD
`89aca685ff47204ab6dde4e03cf9d772611e8df3`, last source change `cc87471`
(the post-freeze `image_sha256` fix, independently re-reviewed clean and
recorded as fixed in `23-REVIEW.md`). `scripts/capture_cpu_baseline.py` is
`9eea2de448d2925abed4771bf776c3bafae166e99bea3e03566c2935d1b3a0e4`; every other
frozen source hash is unchanged from the prior freeze. Every record is
non-canonical headless evidence; no native or AppKit command ran.

### Plain headless gate

| Mode | Result | Selected | Total / CTest | Configure / build | Load before → after | Parallel |
| --- | --- | --- | --- | --- | --- | --- |
| `./scripts/check.sh --headless` | Pass, non-canonical | 43 | 6.039 / 4.852 s | 0.253 / 0.895 s | 3.17 → 3.39 | 4 |

`build/headless/headless-evidence.json` binds `scripts/capture_cpu_baseline.py`
to `9eea2de4…`, `scripts/check.py` to `d43b85d6…`, `src/core.c` to `85d475e0…`,
`src/sh2_run.c` to `56eafb42…`, `include/virtuasaturn/core.h` to `3d610038…`,
`scripts/build_sh2_kernels.py` to `195215e2…` and `CMakeLists.txt` to
`2a84d25b…`. All 43 tests ran and passed; the seven native/installed names are
listed as not run. Critical path was `original_graphics_game_contract`
(3.413 s).

### Focused sanitizer selection

The exact anchored selection from the ladder above was inspected first with
`ctest -N` and `--show-only=json-v1` (8 tests, no `FIXTURES_REQUIRED`), then run
once under the OFF/OFF cache with `ASAN_OPTIONS`, `UBSAN_OPTIONS` and
`LSAN_OPTIONS` unset and halting sanitizers:

`100% tests passed out of 8` in 7.18 s (`qualification_evidence_contract`,
`sanitizer_halt_contract`, `profile6_contract`, `profile6_runner_contract`,
`profile6_guest_proof`, `cpu_classification_sweep`, `sh2_noncontrol_contract`,
`sh2_kernel_oracle`).

### Installed `--no-native` routes

Inventory before each run: 20 inputs, 219,609 of 262,144 aggregate bytes,
65,536 per file. Both modes report `canonical:false` and identical
`profile6_public` state: pending `{pc:100679686, r0:18, target:100679690,
delay_pending:1}`, slot `{r1:53, pc:100679690, delay_pending:0}`, final
`{stop:waiting_for_interrupt, ticks:5, r1:53, r2:0, stack:101711872}`.

| Mode | Result | Elapsed of 40 s | Copy actual |
| --- | --- | --- | --- |
| plain `--no-native` | Pass | 5.967 s | 219,609 / 262,144 |
| `--no-native --sanitize` | Pass | 16.434 s | 219,609 / 262,144 |

Both are below the 36 s owner escalation trigger; no bound changed. Each keeps
one install, one relocation, one primary external configure/build, and the
native wrapper count is zero.

### QUAL-01 final-source measurement

`23-QUAL01-FINAL.json` (SHA-256
`3eca211f8da5040f924e76dc49b160ab9104ae1e7adfaef63c4441d7091374f1`) has
`status:match`, is bound to run source commit `89aca68`, the retained baseline
`036f4816…` and recheck `9f5a61d2…`, and five after samples per selected
median. Load was 4.17–4.48 on 18 CPUs (one batch, below CPU count). This is a
measurement only; it makes no speed claim.

| Guest | Before ns | After ns | Before instr/s | After instr/s |
| --- | ---: | ---: | ---: | ---: |
| `audio-four-cell-game` | 2,189,559,000 | 2,352,709,000 | 116,918,521 | 108,810,737 |
| `original-four-cell-graphics` | 1,818,467,000 | 2,206,405,000 | 140,777,919 | 116,025,843 |
| `original-game` | 610,594,000 | 701,653,000 | 104,815,966 | 91,213,178 |
| `sh2-tracer` (94 ticks) | 2,000 | 4,000 | 47,000,000 | 23,500,000 |
| `vdp2-frame` | 653,829,000 | 653,806,000 | 97,884,921 | 97,888,364 |

All five output digests, counters, stop reasons and fault kinds match the
retained baseline. The 94-tick tracer remains clock-resolution dominated and is
labelled `clock_resolution_dominated`. After samples: audio
`[2337095000, 2408668000, 2352709000, 2383179000, 2346333000]`; graphics
`[2214773000, 2177240000, 2175261000, 2206405000, 2265422000]`; original-game
`[701689000, 701653000, 703050000, 681649000, 676733000]`; tracer
`[12000, 5000, 4000, 4000, 4000]`; vdp2-frame
`[653806000, 660988000, 649281000, 659114000, 629899000]`.

### Sizes, review and caveats

- Tracer builder `scripts/build_sh2_tracer.py` is 51,459 of 65,536 bytes.
- Review: 0 critical, 2 warnings, 5 info. Fixed WR-02, IN-01, IN-03, IN-05;
  accepted residuals WR-01 (native-gate inconsistency), IN-02 (measurement
  controls outside the gate) and IN-04 (registry-size headroom). The post-freeze
  `image_sha256` fix (`cc87471`) is independently re-reviewed clean and recorded
  as fixed (`89aca68`).
- Security: independent ASVS L1 audit, 16/16 threats closed or accepted,
  `threats_open: 0`.
- Sanitizer aggregate caveat: Phase 22 retained an unrelated
  `original_graphics_game_contract` child timeout at the existing 10 s deadline.
  The focused selection above is fresh non-canonical evidence and does not
  retry that aggregate; neither implies a passing full sanitizer aggregate.
- All bounds are unchanged: 58 s canonical, 300 s headless, 40 s installed
  (36 s trigger), 65,536/262,144 copy caps, 65,536-byte tracer builder,
  4,096-byte proof image, 200,000-tick cap, 10 s CTest timeout, 7 s proof child.

## Requirement sampling

| Requirements | Plan/task | Automated observation | Result |
|--------------|-----------|-----------------------|--------|
| RUN-01 | 23-01 T1–T3 | CLI exact stops, fault details, CPU/memory and malformed/refused input on public build | PASS |
| RUN-02 | 23-01 T1, 23-03 T1 | Public snapshots, null/profile precedence, output and machine preservation, branch state and independent installed observation | PASS |
| PRF-01 | 23-02 T1–T2 | Assembly frame/continuation, independent compiled C output, wrong vector, wrong PC and altered result all checked through public execution | PASS |
| PRF-02 | 23-03 T1–T2 | Relocated public CMake target and exact no-native observation in both build modes, plus evidence-schema refusal controls | PASS |
| QUAL-01 | 23-04 T1–T2, 23-05 T2 | Exact baseline and final five-guest repeated measurement with output parity, rates and load context | PASS |
| QUAL-02 | 23-05 T1–T3 | Frozen plain/focused sanitizer and relocated evidence, timings and bytes, independent security and review, explicit unobserved boundary | PASS |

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

## Validation sign-off

**Signed:** 2026-12-09 on frozen source `89aca685ff47204ab6dde4e03cf9d772611e8df3`.

All six requirement rows are PASS against the actual CLI, public API,
independent control results, relocated package and frozen records. The final
plain and focused sanitizer gates, both installed `--no-native` routes and the
five-guest QUAL-01 measurement ran once on this source. The independent code
review (`23-REVIEW.md`) and security audit (`23-SECURITY.md`) are recorded with
their dispositions. The sanitizer aggregate caveat is explicit. Every bound is
unchanged, no native or AppKit command ran, and the qualification is
headless-only. Automated evidence replaces routine human UAT.
