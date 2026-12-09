---
phase: 23-proof-and-qualification
reviewed: 2026-12-06T01:11:08Z
scope: pre-execution launch and CTest selection review for Plan 23-02
files_reviewed: 7
files_reviewed_list:
  - CMakeLists.txt
  - scripts/build_sh2_kernels.py
  - scripts/check.py
  - tests/qualification_evidence_contract.py
  - tests/kernels/README.md
  - tests/fixtures/profile6-exception/program.s
  - tests/fixtures/profile6-exception/expected.json
findings:
  critical: 0
  warning: 0
  info: 0
  total: 0
status: clean
verdict: PASS / GO
---

# Phase 23 Plan 23-02: Pre-execution launch review

## Summary

The final source identity matches the executor checkpoint. CTest's read-only
`-N` and `--show-only=json-v1` listings confirm that the proposed command
selects exactly `qualification_evidence_contract`, `profile6_guest_proof`, and
`sh2_kernel_oracle`. All three registrations are fixture free and have a
10-second timeout. The proof and validator share `RESOURCE_LOCK=vs_build_tree`;
`sh2_kernel_oracle` has no lock, but `-j 1` serializes these three tests within
this invocation. The selected proof is bound to the headless public runner and
the dedicated `build/headless/profile6-proof` output directory. No
launch-surface blocker was found.

**Verdict: PASS / GO** for one run of the exact targeted selection, with all
three tests required to report passed (a skipped oracle is incomplete evidence):

```sh
ctest --test-dir build/headless -j 1 --fixture-exclude-any '.*' -R '^(profile6_guest_proof|qualification_evidence_contract|sh2_kernel_oracle)$' --no-tests=error --output-on-failure
```

This is a pre-execution launch review only. The read-only CTest listing modes
were invoked to inspect membership and properties; no selected test, build,
compiler, Python test, runner, or guest was invoked. The report does not claim
runtime success and can be superseded by the later integrated review.

## Selection and isolation

- `CMakeLists.txt:702-707` registers `profile6_guest_proof` with the exact
  Python script, `--verify-profile6-proof`, built
  `virtuasaturn-sh2-run` target, `/usr/bin/cc`, and output directory
  `build/headless/profile6-proof`. The current generated
  `build/headless/CTestTestfile.cmake` contains that command and no
  `FIXTURES_*` property for it.
- `CMakeLists.txt:134-137` registers the validator with only its script and
  `--build-dir`; its current generated registration has no fixture property.
- `CMakeLists.txt:738-744` registers `sh2_kernel_oracle` with the existing
  `--verify` mode, the headless `kernel_runner`, adjacent
  `sh2_noncontrol_contract`, profile 6, `/usr/bin/cc`, and the distinct
  `build/headless/sh2-kernel-oracle` output directory. The current JSON registry
  lists no fixture property and has `SKIP_RETURN_CODE=77`.
- The current headless cache has `VS_ENABLE_APPKIT:BOOL=OFF` and
  `VS_ENABLE_NATIVE_TESTS:BOOL=OFF`. The proof runner admission additionally
  accepts only the exact `build/headless/virtuasaturn-sh2-run` or
  `build/headless-sanitize/virtuasaturn-sh2-run` regular executable, rejects
  symlinked path components, and requires both cache flags OFF.
- `profile6_guest_proof` and `qualification_evidence_contract` both use
  `vs_build_tree`, and the validator's lock-group contract pins those members.
  `sh2_kernel_oracle` has no `RESOURCE_LOCK`; the requested `-j 1` makes the
  three selected tests sequential within this CTest invocation. The two
  build scripts write to distinct output directories. The direct CTest command
  treats oracle return code 77 as skipped, so its summary must show all three
  as passed before this selection is considered complete evidence.
- The fixture exclusion and anchored `-R` expression in the proposed command
  exclude fixture setup and select only the three named tests. The live `-N`
  output lists test numbers 3, 43, and 48 and reports `Total Tests: 3`. The
  filtered JSON registry contains exactly those same names; none has a
  `FIXTURES_*` property. The validator pins 43 headless tests and explicitly
  includes `profile6_guest_proof`; its registry checks require fixture-free
  headless commands.

## Launch and evidence boundary

The proof script uses argv-based child launches with `shell=False`, a reduced
environment, process-group cleanup, a combined stdout/stderr cap, and bounded
child deadlines. It admits compiler and binutils inputs at the fixed toolchain
location by regular-file type, size, digest, wrapper-link, and version checks.
Its host compiler argument is pinned to `/usr/bin/cc`. Generated files and the
proof report stay under the project `build/` tree; ancestor symlinks are
refused, and the report is created exclusively without following symlinks.

Static inspection confirms the two intended public CLI calls use separate
images, each requests 200,000 ticks and the 68-byte span at `0x06020000`.
Their results are checked against the independently committed assembly words
and the existing compiled-C source/image provenance and host oracle. The
three negative controls target a handler marker, a saved PC, and one C result
word. The success report is published only after the positive comparisons and
controls pass.

The assembly digest is pinned in `expected.json`; its manual references and
the README distinguish manual-derived CPU rules from the project's model
mapping and explicitly state that this is not Saturn hardware evidence.

`qualification_evidence_contract` performs synthetic validator checks and
read-only CTest listings (`-N` and `--show-only=json-v1`). They inspect registry
metadata and do not launch registered tests or guests.

For `sh2_kernel_oracle`, the CTest argv invokes the existing kernel verification
mode against its separately admitted headless runner and forms runner. The
script's existing admission requires the exact headless runner paths, refuses
symlink escapes, and uses bounded argv-based child collection. This addition
does not change the profile-6 proof's two public-runner calls or their
200,000-tick/68-byte bounds.

## Verified source identity

| File | SHA-256 |
| --- | --- |
| `CMakeLists.txt` | `2a84d25b0013c3b840c4045dcf4be53d15ed2d8804d4c49d4e90e9eca97d3e73` |
| `scripts/build_sh2_kernels.py` | `115a4ea7991e308c217b87097958b1f4b3d0080d10dbfc02ab4e5fd1c0e3a0be` |
| `scripts/check.py` | `46108806e23235dcb27e03ab65e8fc128f872c57f5db44f54c61bdc0bff2bf1f` |
| `tests/qualification_evidence_contract.py` | `9b8635273bdb1bc528533a616b1496baa955931ffa3454f80e07809c67e1620f` |
| `tests/kernels/README.md` | `4732bdfac5447cf44ec1aaa966588d6ae4daf4c06d072dc4d7fcfc3f495b6de9` |
| `tests/fixtures/profile6-exception/program.s` | `476895fbdc32525631548519a21eb9c5c0a23a5ac9cdb553f4461536b6b4b1a8` |
| `tests/fixtures/profile6-exception/expected.json` | `d969252c39c78939139dca2077bf4d50a47014cbffcbbdf09119a4ceec1aeee4` |

## Findings

None.
