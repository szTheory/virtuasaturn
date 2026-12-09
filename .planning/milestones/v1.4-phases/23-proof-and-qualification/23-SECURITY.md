---
phase: "23"
slug: "proof-and-qualification"
status: verified
# threats_open = count of OPEN threats at or above workflow.security_block_on severity (the blocking gate)
threats_open: 0
asvs_level: 1
created: "2026-12-09"
---

# Phase 23 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Host image and numeric arguments → machine | Raw guest images, tick budgets and memory spans enter the public CLI | Untrusted file bytes and integers |
| Machine → public snapshot and CLI output | Copied CPU state, faults and requested bytes leave the core | Public software-model state |
| Test harness → child executables and tools | Admitted runner, compiler and binutils are launched with bounded argv | Fixed local tool identities |
| Build tree → installed package | Header, archive and copied consumer move to a relocated prefix | Public package artifacts |
| Measurement driver → retained guests | Fixed original guest images run under recorded budgets | Public baseline and current outputs |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-23-01 | Tampering / DoS | CLI image file | high | mitigate | `src/sh2_run.c:197` opens `O_RDONLY\|O_CLOEXEC\|O_NOFOLLOW\|O_NONBLOCK`; `:206` requires a regular file; `:210-223` rejects empty/oversize/odd; `:242-267` EOF probe plus before/after `fstat` device/inode/size/mtime/ctime; `:363-366` refuses non-ELF; `:53-57` emits fixed identifiers without paths | closed |
| T-23-02 | Tampering / DoS | Tick and memory input | high | mitigate | `src/sh2_run.c:59-73` digits-only overflow-guarded decimal; `:75-97` hex-span parser; `:99-115` `0x`/single-colon/address/length checks; `:171-179` subtraction-based range; `:136-137` ticks 1..200000; `:379-398` per-call chunk bound with zero-progress refusal | closed |
| T-23-03 | Information disclosure | Public snapshot and CLI failures | medium | mitigate | `src/core.c:793-815` explicit field copy, profile-6-only; `include/virtuasaturn/core.h:74-88` explicit `vs_cpu_state`; `src/sh2_run.c:296-341` `null` for invalid fault fields; `:53-57` no private or absolute paths | closed |
| T-23-04 | Elevation of privilege | Test launch boundary | high | mitigate | `tests/profile6_runner_contract.py:21-23,84-87` both cache switches OFF; `:90-94` symlink/regular/executable/resolve-within checks; `CMakeLists.txt:697-701` fixture-free with `RESOURCE_LOCK vs_build_tree`; `scripts/check.py:47-59,198-231` explicit allowlist and native-command rejection; independent review at `23-01-LAUNCH-REVIEW.md` | closed |
| T-23-05 | Tampering | Guest or oracle provenance | high | mitigate | `scripts/build_sh2_kernels.py:71-72` fixed source; `:1476-1514` `guest_source_sha256` equality; `:507-585` pinned tool paths/digests/versions; `:1546-1594` double builds; `:716-740` fresh sanitized host words; `:1330-1364` independent literal and host-word equality | closed |
| T-23-06 | Elevation of privilege / DoS | Child executable and proof parser | high | mitigate | `scripts/build_sh2_kernels.py:1096-1130` exact headless runner path, regular executable, both cache flags OFF; `:507-585` tool admission; `:422-484` argv no-shell, process group, bounded reads and deadline; `:1277-1319` strict result schema; `CMakeLists.txt:702-707` fixture-free proof with lock | closed |
| T-23-07 | Repudiation | False or stale pass | medium | mitigate | `scripts/build_sh2_kernels.py:1597-1604` exact negative reason; `:1664-1693` three one-field controls plus fail-closed guard; `:1251-1259` stale-report unlink; `:1262-1274` exclusive `O_EXCL\|O_NOFOLLOW` publish; `:1754` publish only after all checks | closed |
| T-23-08 | Spoofing / Tampering | Installed consumer provenance | high | mitigate | `tests/installed_consumer.py:854-855` moved-prefix rename and old-prefix absence; `:936-964` compile/include/archive/link closure; `:1121-1133` missing-header build-failure control; `:86-105` exact typed record; `tests/installed/consumer.c:388-447` fixed guest with explicit checks; `:458` exact `argc==2 --profile6-state` | closed |
| T-23-09 | Elevation of privilege | Installed consumer launch | high | mitigate | `tests/installed_consumer.py:799-801,970-972` exclusive `--no-native` branch, AppKit-off and no-native-product checks; `:740-750` consumer AppKit OFF; `:1067-1093` fixed installed binary and executable SHA recheck; `23-03-LAUNCH-REVIEW.md` independent PASS/GO; no CTest registration (`scripts/check.py:42-45` keeps `installed_consumer` native) | closed |
| T-23-10 | Repudiation / DoS | Installed timing and observation | medium | mitigate | `tests/installed_consumer.py:817-826` 40 s overall and child deadlines; `:25-26` 65,536 per-file and 262,144 aggregate caps; `:118-132` inventory bounds; `:806` fresh run id; `:811-812` stale-record unlink; `:86-105` strict record; `tests/qualification_evidence_contract.py:1340-1392` rejection controls; 36 s owner trigger retained in `23-VALIDATION.md:62` | closed |
| T-23-11 | Tampering / Repudiation | Before/after measurement | high | mitigate | `scripts/capture_cpu_baseline.py:447-448` fixed five-guest set; `:514-557` retained workload/budget equality; `:606-625` per-run digest and counter agreement; `:628-749` record assembly/validation; `:46-49,575-583` source hashes; `:1071-1111` atomic publish | closed |
| T-23-12 | Elevation of privilege / DoS | Driver, files and subprocesses | high | mitigate | `scripts/capture_cpu_baseline.py:154-167` bounded existing recipe and approved compiler; `:1022-1038` exact headless tree and OFF/OFF cache; `:965-1011` confined owned output; `:1057-1068` fixed 120 s deadline and `--runs 5`; `:1141-1156` owned workspace and no-shell argv | closed |
| T-23-13 | Repudiation / Tampering | Reviewed vs measured sources | high | mitigate | `scripts/capture_cpu_baseline.py:575-583` measurement source hashes; `:1117-1163` clean-source, before/after equality and source-commit binding; `scripts/check.py:435-471` record identities; this audit plus `23-REVIEW.md` close the review-before-freeze clause | closed |
| T-23-14 | Elevation of privilege | Final qualification mode | high | mitigate | `23-VALIDATION.md:37-53` headless-only ladder with fixture exclusion and OFF/OFF cache; `:101` owner grant separately scoped; `scripts/check.py:146-151,341-348` headless mode and cache assertions; `:198-231` fixture/native rejection; `:42-45,47-59` installed/native excluded from headless | closed |
| T-23-15 | Information disclosure | Evidence artifacts | medium | mitigate | `scripts/capture_cpu_baseline.py:718-748` normalized hashes/counts only, no speed claim; `:1071-1111` atomic schema-validated publish; `scripts/check.py:435-471,304` source-hash identities and host system/release/architecture only; `scripts/build_sh2_kernels.py:1695-1754` ROOT-relative paths and SHA-256, no raw tool diagnostics | closed |
| T-23-SC | Tampering | Package supply | low | accept | No dependency install or newly admitted tool; `CMakeLists.txt` adds only standard CMake modules; `build_sh2_kernels.py` and `capture_cpu_baseline.py` admit only the already-pinned local toolchain; no `FetchContent`/`ExternalProject` | closed — accepted |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| R-23-01 | T-23-SC | Low-severity package-supply risk accepted in all five Phase 23 threat models: the phase installs no new dependency and admits only the existing pinned local toolchain. | Owner policy (AUTONOMY.md dependency boundary) | 2026-12-09 |

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-09 | 16 | 16 | 0 | gsd-security-auditor (independent, ASVS L1, opus) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-09
