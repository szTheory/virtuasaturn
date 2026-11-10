---
phase: 05-installed-consumer-and-milestone-qualification
reviewed: 2026-11-10T07:29:00Z
depth: deep
files_reviewed: 10
files_reviewed_list:
  - CMakeLists.txt
  - cmake/VirtuaSaturnConfig.cmake.in
  - tests/installed/CMakeLists.txt
  - tests/installed/consumer.c
  - tests/installed_consumer.py
  - scripts/check.sh
  - scripts/check.py
  - README.md
  - docs/qualification.md
  - docs/libfuturo-fit.md
findings:
  critical: 0
  warning: 0
  info: 0
  total: 0
  necessity: 0
status: clean
---

# Phase 05: Code and Evidence Review

## Summary

The seven-file package/consumer/wrapper review is recorded in [05-PACKAGE-REVIEW.md](05-PACKAGE-REVIEW.md). I semantically reviewed the three public documents against the native and sanitizer JSON results and the phase summary. No unresolved defects remain in this scope. I corrected one evidence overstatement in `docs/qualification.md`: the consumer target adds no project sanitizer compile flags, while ambient compiler/toolchain flags were not retained or qualified. This was a prose-only correction; no test was rerun.

## Narrative Findings (AI reviewer)

No unresolved findings.

## Evidence and limits

- Both normalized reports show `pass`; all 12 expected CTest cases ran without failure or skip. Native whole-check time was 5.956671 s and sanitizer time was 9.858806 s.
- The observed tuple is Darwin 25.6.0 arm64, AppleClang 21.0.0.21000101, CMake/CTest 4.4.3, Python 3.14.4, Unix Makefiles. Other hosts, compilers, and generators remain untested.
- The installed consumer observed direct 19-tick/19-attempt results and shared 20-tick/27-attempt/one-transfer results. Config, archive, header, and wrong-expectation controls failed as required; media and persistence refusal checks passed.
- Built versus installed archive identities are intentionally distinct because macOS install runs `ranlib`: native `089030c3…` / `f2de5db1…`; sanitizer `1c90b8d9…` / `f43bb4db…`. The full identities and consumer/header hashes are in [qualification.md](../../../../docs/qualification.md).
- These results establish only the tested native diagnostic and installed package paths. Guest CD, raw A/V, hardware timing/accuracy, firmware or retail boot, broad host support, and interrupt resume remain unqualified; `SLEEP` remains waiting-only and advances PC under the current policy.
- LibFuturo source/revision and every mapped capability remain unknown; adoption is blocked pending a current source and real consumer mapping. Jo Engine, Yaul, and original-program routes remain conditional research with component, SDK, IP.BIN, BIOS/firmware, generated-content, and lawful-boot gates unresolved. No project license, software version, visibility, publication, or release channel was selected.

## Review dispositions and identities

The two earlier package findings were corrected in the reviewed source snapshot and are not deferred: compile-command export is enabled before target creation, and the wrapper plus external consumer explicitly record and use Unix Makefiles for the generator-specific compile/link probes. See [the scoped code review](05-PACKAGE-REVIEW.md) for the seven exact source blob IDs.

Reviewed document SHA-256 identities after the wording correction:

| Document | SHA-256 |
|---|---|
| `README.md` | `275eda37caeb124fde7139963f111628a370a4ce2d56874a41acf766897aae44` |
| `docs/qualification.md` | `b090157a1c459c6d272b5d2d8b1f00265c20877ac3db8a5b26b8e7a6b56432dc` |
| `docs/libfuturo-fit.md` | `8534254e83064086444593ee0c2c8ab399d0eab86951cae4413c13b934c6dbeb` |

The qualification table maps all 24 first-milestone requirements to stable source, test, or document paths. Source and artifact identities, measured local costs, historical-evidence limits, and owner-held stops are recorded there. No code, build, test, or research work was performed in this final document pass.
