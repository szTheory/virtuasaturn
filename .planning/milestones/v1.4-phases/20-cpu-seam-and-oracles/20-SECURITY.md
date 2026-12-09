---
phase: "20"
slug: "cpu-seam-and-oracles"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-04"
audited_source: "edc86acb2a03123009a0089112ef463793073435"
audited_docs: "0e187d15c4b009a537b7908893e9d729256a5608"
---

# Phase 20 — Security

An independent `gsd-security-auditor` agent reviewed the Phase 20 source at
`7ef8ba1bd279a0dba9ea2141b984fc6b9862e05c` and the documentation at
`0e187d15c4b009a537b7908893e9d729256a5608`. The initial audited scope is
`2674279..0e187d15`. The auditor did not write or execute a Phase 20 plan. It
inspected source, Git history, and retained records only; it ran no build, test,
check script, CTest, installed route, launch script, CMake command, or binary.

The audit found no open threat at any severity. Its final T-20-27 follow-up
against `4638129` confirmed the superseded handoff was deleted and the paired
checkpoint retained only a generic session-scoped note. Neither private
identifier remains in the tracked Phase 20 planning files. The auditor also
matched the retained plain and sanitized evidence hashes, mutation-wrapper
identity, and original first-failure record hash. Each retained gate ran 40
headless checks with no failures or skips.

## Post-fix security recheck

The same independent auditor performed a focused read-only recheck at
`edc86acb2a03123009a0089112ef463793073435` after fixes `de73f02`, `8fa9f4b`,
and `edc86ac`. It confirmed **zero open threats**. The classification reader
requires exactly the expected fields, validates both hashes against the pinned
profile 4 baseline, and rejects an altered statement or extra field; it does
not rerun the profile 6 sweep. The decoder sign extension operates only on
masked 8-bit or 12-bit fields and uses defined signed arithmetic. No new launch
site, executable admission rule, CTest selection, or timeout was added. Both
retained headless gates match the changed source hashes and passed all 40 checks
with zero failures or skips. The five sanitized CPU checks total 6.544 seconds,
or 7.577 seconds with the wrapped direct-load contract, projecting 50.957
seconds against the unchanged 58-second limit.

## Trust Boundaries

| Boundary | Description | Data Crossing |
|-----------|-------------|---------------|
| Check registry and caches | The gate and CTest registry determine which processes may launch | argv, cache values, test names |
| Tool admission | Local compiler, assembler, and objdump identity and location affect results | paths, versions, digests, provenance |
| Filesystem and child processes | Output paths and child environments cross into host tools | paths, environment, argv, output |
| Public guest boundary | Guest instructions and machine state cross the public API | image bytes, addresses, registers, faults |
| Evidence records | Local observations and audit records support qualification claims | hashes, timings, outcomes, reviewer findings |
| Audit to security record | Independent auditor reads source and records; orchestrator writes this artifact | threat status, evidence, limits |

## Threat Register

| Threat ID | Severity | Disposition | Status | Mitigation and evidence |
|-----------|----------|-------------|--------|------------------------|
| T-20-01 | High | mitigate | closed | WR-01 checks every argv basename and rejects literal `--native`; mutation controls exercise both registry orders. `scripts/check.py:64,221–230`; `tests/qualification_evidence_contract.py:909–948`. |
| T-20-02 | Medium | mitigate | closed | AppKit OFF and native tests OFF are literal checks before build or CTest; retained caches confirm both settings. `scripts/check.py:341–368`; `tests/qualification_evidence_contract.py:951–969`; `build/headless/CMakeCache.txt:290–293`; `build/headless-sanitize/CMakeCache.txt:290–293`. |
| T-20-03 | High | mitigate | closed | The original launch approval preceded gate execution; the independent review covers `7ef8ba1`, and the audited documentation commit does not change implementation. `20-01-SUMMARY.md:34,43–51`; `20-LAUNCH-CHECK.md:37–64,97–106`. |
| T-20-04 | Medium | mitigate | closed | Sweeps cap at 65,536 words with fixed-format output. Baseline deadlines are positive, finite, and capped at 1,800 seconds; probe timing and extrapolation are retained. `tests/cpu_classify_public.c:94–123`; `scripts/capture_cpu_baseline.py:163–179,275–282,600–604`; `20-BASELINE.md:7–15`. |
| T-20-05 | High | mitigate | closed | Baseline creation refuses `src/sh2*.c` changes and any reported source/header changes, including untracked files. Equality records bind HEAD and both core source hashes. `scripts/capture_cpu_baseline.py:130–137,368–415,491–498,557–565`; `tests/fixtures/cpu-baseline/classification.json:81–86`; `tests/fixtures/cpu-baseline/qual01-baseline.json:234–239`. |
| T-20-06 | Medium | mitigate | closed | Output-path checks now walk from the repository root through `tests`, `tests/fixtures`, and descendants. Only admitted build and fixture roots are used; C writers refuse leaf symlinks and launches use argv lists. `scripts/capture_cpu_baseline.py:80–110,155–174,444–455`; `tests/cpu_classify_public.c:22–33,94–104`; `tests/cpu_throughput_public.c:27–38,65–75`. |
| T-20-07 | Medium | mitigate | closed | The parser checks the exact header, 65,536 sequential rows, and full-mode counts. Reads are bounded, file size is limited, opens refuse symlinks, and child deadlines remain enforced. Tool output is parsed as data. `tests/sh2_decode_oracle.py:38–55,169–223,259–298,359–365,406–429`. |
| T-20-08 | High | mitigate | closed | `objdump` admission walks every path component, including `binutils`, before checking size, digest, and version. Minimal child environments are used; identity and location failures return 77. A scratch control exercises the intermediate symlink case. `tests/sh2_decode_oracle.py:122–152,203–249,393,461–464`; `scripts/sh2_admission.py:93–104`. |
| T-20-09 | Medium | mitigate | closed | Decoder behavior uses masked switches, with execution switching on decoded forms; there is no opcode-indexed table. Sign extension accepts only masked 8-bit or 12-bit fields and avoids out-of-range signed conversion. The retained sanitized oracle swept all 65,536 words. `src/sh2_decode.c:12–19,22–26,59–62,62–455`; `src/sh2.c:150–155`; `build/headless-sanitize/headless-ctest.xml:371–377`. |
| T-20-10 | Medium | mitigate | closed | CMake requires exactly one decoder mutation anchor. The oracle requires `decode_mismatch` and fails if the mutant passes; a scratch zero-anchor control and retained oracle results corroborate the control. `CMakeLists.txt:660–677`; `tests/sh2_decode_oracle.py:432–444`; `20-03-SUMMARY.md:59–61`; `build/headless/headless-ctest.xml:371–377`. |
| T-20-11 | High | mitigate | closed | Compiler and assembler path components, size, digest, and version are checked. Production verify and record modes require committed provenance and vector paths; self-tests cover digest drift and overrides. Source archive, local-measurement wording, and unknown GMP/MPFR/MPC provenance are retained. `scripts/build_sh2_kernels.py:170–195,334–412,1113–1128,1311–1320,1480–1507`; `tests/kernels/provenance.json:5–22,309–344`; `tests/kernels/README.md:13–15`. |
| T-20-12 | Medium | mitigate | closed | No `.bin`, `.elf`, `.a`, or `.o` kernel artifact is tracked. Install and copy rules exclude Phase 20 kernel products; the kernel README records the libgcc restriction and requires review before committing a linked image. `CMakeLists.txt:50–61`; `tests/installed_consumer.py:28–53`; `tests/kernels/README.md:60–77`. |
| T-20-13 | Medium | mitigate | closed | Host-run tool children use fixed paths and reduced environments. Decoder, classification, and slot-mutation children receive only `LC_ALL=C`; inherited sanitizer options are excluded. `scripts/build_sh2_kernels.py:94–95,253–260,588–597`; `scripts/capture_cpu_baseline.py:43–73,121–173`; `scripts/sh2_admission.py:93–104`; `tests/sh2_decode_oracle.py:203–212`; `tests/cpu_classification_contract.py:117–126`; `tests/illegal_slot_mutation_contract.py:26–27,60–64`. |
| T-20-14 | Medium | mitigate | closed | The runner clamps its final advance to the remaining 200,000-tick budget. Child deadlines, 4,096-byte image and 65,536-byte linker ceilings, and measured CTest timeouts remain in place. `tests/kernel_runner.c:29–35,148–164`; `scripts/build_sh2_kernels.py:74–76,89–92,452–457,498–499`; `tests/fixtures/sh2-tracer/workram-h.ld:29–32`; `CMakeLists.txt:681–718`. |
| T-20-15 | Medium | mitigate | closed | Build directories and output leaves are checked beneath the real build root. Regeneration admits only the two canonical destinations and uses no-follow writes. `scripts/build_sh2_kernels.py:170–224,469–487,982–1004,1459–1477`. |
| T-20-16 | High | mitigate | closed | Public and white-box sweeps and all five QUAL-01 guests match pre-change records. A form-gating mutation changes the expected digest; the current sanitized gate also passed the five-profile sweep. `20-09-SUMMARY.md:59–77`; `scripts/capture_cpu_baseline.py:328–341,527–551`; `tests/cpu_classification_contract.py:194–214`; `build/headless-sanitize/headless-ctest.xml:366–370`. |
| T-20-17 | Medium | accept | accepted-with-trigger | Eight added globals use internal prefixes and are absent from the installed public header; the public instance stays opaque. Revisit if a consumer links these internal symbols. `20-05-PLAN.md:167`; `20-09-SUMMARY.md:81–83`; `src/sh2.h:7–14`; `include/virtuasaturn/core.h:72`; `CMakeLists.txt:50–61`. |
| T-20-18 | High | mitigate | closed | SCSP refusal sets a sticky fault before returning; the CPU reports the same fault without writing the destination register. Retained sanitized fault contracts and profile 5 classification passed. `src/core.c:1442–1465,1481–1485`; `src/sh2.c:228–241,263–270`; `build/headless-sanitize/headless-ctest.xml:181,207,366–370`. |
| T-20-19 | High | mitigate | closed | Profile 6 admits the derived `4444/FFFF/FFFF/FFFF` bitmap tuple. Profiles 3–5 retain `44EF/FFFF`. Public tests check admission and typed refusal. `docs/qualification.md:1490–1506`; `src/core.c:330–377,1093–1096,1113–1115`; `tests/profile6_contract.c:247–274`. |
| T-20-20 | Medium | mitigate | closed | Profile 6 is provisional and hardware-unqualified; its public contract states audio, interrupts, and hardware timing are unavailable. `src/core.c:103–118,551–557,601–630`; `tests/profile6_contract.c:35–47`. |
| T-20-21 | Medium | mitigate | closed | The common graphics predicate includes profile 6. Contracts cover graphics work, video, and audio refusal. The final 65,536-word classification matches profile 4 after normalizing the label. `src/core.c:108–124,590–598`; `tests/profile6_contract.c:49–70,124–145`; `scripts/capture_cpu_baseline.py:254–272,334–337`; `20-LAUNCH-CHECK.md:138`. |
| T-20-22 | Medium | mitigate | closed | The first-failure destination is fixed and exclusively created; clean outcomes, symlink components, and overwrite attempts are refused. The reader requires exactly the expected classification fields and validates both digests against the pinned profile 4 baseline plus the supported equality statement. Negative controls reject changed digests, wrong types, altered statements, and extra fields. The original record and baseline remain unchanged; verification does not rerun the profile 6 sweep. `scripts/build_sh2_kernels.py:636–722,757–801,939–975,1338–1357,1490–1493`; `20-FIRST-FAILING-RUNS.json:2–25,143`; `20-LAUNCH-CHECK.md:66–74,138,160`; `build/headless-sanitize/headless-ctest.xml:383–387`. |
| T-20-23 | High | mitigate | closed | Exit 77 is a CTest skip, and the gate rejects skipped JUnit rows. Scratch controls cover both named oracles; retained final JUnit records show execution. `CMakeLists.txt:698–718`; `scripts/check.py:134–139,396`; `tests/qualification_evidence_contract.py:864–874`; `20-LAUNCH-CHECK.md:116,160`. |
| T-20-24 | High | mitigate | closed | Reviewed CMake commands select fixed headless targets. Wrappers check executable names, real build paths, and OFF cache settings; kernel runners are limited to two headless paths. WR-01, fixture exclusion, compiler admission, and the static guard remain in place. `CMakeLists.txt:413–425,685–718`; `scripts/check.py:44–64,197–230,345–368`; `scripts/build_sh2_kernels.py:588–597,786–843`; `tests/sh2_decode_oracle.py:101–119,154–166,390–401`; `tests/cpu_classification_contract.py:146–178`; `tests/illegal_slot_mutation_contract.py:89–101`; `tests/launch_guard_scan.py:15–18,67–94`; `20-LAUNCH-CHECK.md:60–64`. |
| T-20-25 | High | mitigate | closed | The five sanitized CPU checks total 6.544 seconds, or 7.577 seconds including the wrapped direct-load contract. Projection is 50.957 seconds against the unchanged 58-second limit. Historical installed-route proxies are labeled as such; deadlines, copy caps, and builder size are unchanged. `docs/qualification.md:1532–1568`; `20-LAUNCH-CHECK.md:140–160`; `scripts/check.py:59–62`; `tests/installed_consumer.py:25–26`. |
| T-20-26 | High | mitigate | closed | The review is independent of implementation, pins source and documentation commits, and states read-only limits. The orchestrator writes this record. `20-08-PLAN.md:83,159–184`. |
| T-20-27 | Medium | mitigate | closed | Prior home-path findings are cleared; the user-approved cleanup deletes the superseded runtime handoff (`221332a`) and replaces the paired checkpoint's runtime agent ID with a generic session-scoped note (`4638129`). A final independent T-20-27 recheck against committed HEAD found neither identifier in tracked Phase 20 planning files. No tracked kernel binary, retail media, or manual text scan was found. `20-LAUNCH-CHECK.md:31–35`; `docs/qualification.md:1439–1506`; `.planning/phases/20-cpu-seam-and-oracles/.continue-here.md:65`. |
| T-20-28 | Medium | mitigate | closed | At most four workers run, with distinct output directories per optimization and kernel. Child time and captured output are bounded. `scripts/build_sh2_kernels.py:89–92,135,253–299,508–532,552–558`. |
| T-20-29 | High | mitigate | closed | The host probe uses halting sanitizer flags and requires a nonzero result, report, and no post-overflow marker. Regeneration compares O0 and O2 before writing vectors. `scripts/build_sh2_kernels.py:133–142,535–550,999–1013,1073–1076`; `tests/kernels/probe/ub_probe.c:14–26`. |
| T-20-30 | High | mitigate | closed | The full sweep leaves a NOP delay slot. The focused mutation removes `BT` from the slot rule and requires the unmodified contract to pass, then the mutant to fail with the exact `branch_in_slot` assertion. Both retained JUnit files show success. `20-09-SUMMARY.md:72–79,105–107`; `tests/direct_load_contract.c:467–468,492–495`; `tests/illegal_slot_mutation_contract.py:16,100–134`; both `build/headless*/headless-ctest.xml:244–247`. |
| T-20-31 | Medium | mitigate | closed | Both evidence inventories include the four CPU files. The gate now hashes the mutation wrapper, and retained hash entries match committed source. `scripts/check.py:433–455`; `tests/installed_consumer.py:291–306`; `tests/audio_profile_contract_runner.py:73`; `20-09-SUMMARY.md:85–99`; `build/headless/headless-evidence.json:486`; `build/headless-sanitize/headless-evidence.json:486`. |
| T-20-SC | High | accept | accepted-with-trigger | The diff adds no package manifest, lockfile, or package-install command. The pre-existing toolchain is a measured input, with provenance limits recorded. Reopen if package installation, a dependency change, or tool distribution enters scope. `20-08-PLAN.md:219`; `tests/kernels/README.md:13–15,20–28`; `.planning/research/v1.4-scope/COMPILER-TRIAL.md:3–14`; `.gitignore:1`. |

## Accepted Risks Log

| Risk | Threat | Rationale | Trigger |
|------|--------|-----------|---------|
| AR-20-01 | T-20-17 | Internal SH-2 symbols are not part of the installed public interface. | Revisit if a consumer links an internal symbol. |
| AR-20-02 | T-20-SC | No dependency installation or tool distribution was added; the toolchain is local and measured. | Reopen on package installation, dependency change, or tool distribution. |

## Audit Limits

The audit covers the CTest registry and caches, local tool and executable
admission, child output and filesystem handling, guest input through the public
API, and committed evidence. Launch admission assumes project-controlled build
trees. Tool measurements do not authenticate every upstream or host dependency.
Installed-route measurements are historical. Native behavior, canonical
sanitizer timing, console behavior, hardware behavior, and performance under
other host loads remain unobserved. A comparison with another emulator is not
independent hardware truth.

| Audit Date | Threat Rows | Closed | Accepted-with-Trigger | Open | Run By |
|------------|-------------|--------|----------------------|------|--------|
| 2026-12-04 | 32 | 30 | 2 | 0 | Independent `gsd-security-auditor`, read-only verify-time checkpoint |
| 2026-12-04 | 32 | 30 | 2 | 0 | Independent `gsd-security-auditor`, focused post-fix recheck at `edc86ac` |

**Approval:** verified 2026-12-04 (`threats_open: 0`). The original T-20-27 follow-up was read-only against committed HEAD `4638129`; the focused post-fix recheck confirmed that the later source changes leave all 32 threat rows closed or accepted-with-trigger.
