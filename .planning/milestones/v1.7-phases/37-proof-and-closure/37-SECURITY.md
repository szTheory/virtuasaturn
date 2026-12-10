---
phase: 37-proof-and-closure
status: secured
asvs_level: 1
block_on: high
threats_total: 9
threats_closed: 9
threats_open: 0
audited: 2026-12-10
---

# Phase 37 Security Audit

**Verdict:** SECURED. All 9 declared threats verified present (ASVS L1). Evidence: `tests/indexed_mutant_contract.py:196-373`, `scripts/indexed_frame_ppm.py:40-115`, `CMakeLists.txt:938-944,983`, `scripts/check.py:40,70,77-78,493-496`, `tests/qualification_evidence_contract.py:46-52,873-876`, `docs/qualification.md:2602-2718`.

## Threat table

| Threat | Severity | Disposition | Status | Evidence |
|---|---|---|---|---|
| T-37-01 | high | mitigate | closed | Exact occurrence count + changed text, baseline-first, mutant exit + owning `not ok`, compile-failure control, timeout is a failure; independently PASS (16 mutants) |
| T-37-02 | high | mitigate | closed | Scratch tree under `build/`, per-component symlink refusal, byte equality for contract/sources/headers; never compiles real `src/` in place; `/tmp` work dir refused |
| T-37-03 | medium | mitigate | closed | New session, compile/run timeouts, `killpg`, bounded 1 MiB output read, CTest `TIMEOUT 65` (>=3x 21.28 s) under `vs_build_tree`; residual temp-file location recorded |
| T-37-04 | medium | mitigate | closed | Only `/usr/bin/cc`, work dir under `build/`, cache must be APPKIT OFF / NATIVE OFF; refusals verified |
| T-37-05 | medium | mitigate | closed | Output confined under `build/`, symlink/outside refusal, 143,360 B bounded capture, bit-15 check, temp+`os.replace`, partial cleanup, read-back size/digest; refusal matrix verified |
| T-37-06 | high | mitigate | closed | Measured values with HEAD SHA, reader-only inventory, non-canonical headless boundary; numbers match evidence and on-disk digest |
| T-37-07 | medium | mitigate | closed | 58 s canonical / 300 s headless deadlines unchanged; only the new 65 s test added; single authorized sanitizer retry recorded |
| T-37-08 | low | accept | closed (accepted risk) | Original rights-cleaned fixture, no SDK/firmware/retail content or personal data; PPM build-local, git-ignored, untracked, presentation-only; rights not legal clearance |
| T-37-SC | high | mitigate | closed | Stdlib-only; no `find_package`/dependency change; no package install |

## Independent re-verification

- Ladder PASS: control + baseline + 16 mutants (11.5 s); `/tmp`, non-headless cache and `/bin/clang` refused.
- Converter refusal matrix passes; valid run = 215,055 B / `66bc543f…b272b8`; no outside or leftover files.
- `qualification_evidence_contract` 65 tests OK (`HEADLESS` 61, lock group and subset); launch-guard self-test pass.
- `src/`/`include/` diff since `f6e8f4f` empty; profiles 1-7 digest `0x13d34bad`; no dependency added.

## Unregistered flags

- U-37-01 (IN-10): child stdout/stderr temp files use the system temp dir, not the confined build tree; low risk, below `block_on: high`.
- U-37-02 (IN-09): `docs/qualification.md` labels `720cf3c` "the final HEAD"; the 130/54/41.54% figure is truthful for that SHA and current HEAD still passes 45%.

## Residual risk (non-blocking)

1. WR-01 canonical cache guard accepted debt (native-authority trigger).
2. WR-02 canonical sanitizer deadline: 52.96 s vs unchanged 58 s (~5 s headroom).
3. U-37-01 child output temp files outside `build/`.
4. `make_copy_tree` follows source symlinks and does not byte-compare `include/`; inputs are repo-owned.
5. IN-02 converter has no automated coverage (one-shot presentation tool).
6. Unobserved boundary: native/AppKit, Saturn hardware timing, retail/firmware/disc boot, other hosts.
7. T-37-08 accepted risk: fixture rights are not legal clearance; artifact never committed or installed.

**SECURITY VERIFIED** — status `secured`, `threats_open: 0`.
