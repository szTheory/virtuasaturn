---
phase: 32-boundary-process-brakes-and-determinism-floor
status: secured
asvs_level: 1
block_on: high
threats_total: 15
threats_open: 0
audited: 2026-12-10
---

# Phase 32 — Security audit

ASVS L1 verification of every declared threat in 32-01/02/03-PLAN.md. No implementation file was modified by the audit.

## Threat table

| Threat | Category | Severity | Disposition | Status | Evidence |
|---|---|---|---|---|---|
| T-32-01 | Tampering | medium | mitigate | closed | `src/core.c:402-434`; `tests/tile_plane_contract.c:450-475` |
| T-32-02 | Tampering | medium | mitigate | closed | `src/vdp2.h:24-28`; `src/vdp2.c:158-174`; `src/core.c:416` |
| T-32-03 | Tampering | low | mitigate | closed | `scripts/build_sh2_kernels.py:2320-2326,2583-2593` |
| T-32-04 | Repudiation | low | mitigate | closed | `.planning/milestones/v1.6-AUDIT-CLOSURE.md:40-97` |
| T-32-05 | Tampering | medium | mitigate | closed | `src/core.c:583-616,1024-1038,514-519`; `tests/fault_history_contract.c` |
| T-32-06 | Information disclosure | low | mitigate | closed | `include/virtuasaturn/core.h:188-203`; `src/headless.c:504-532` |
| T-32-07 | Denial of service | medium | mitigate | closed | `tests/determinism_replay.py:37-45`; `tests/bounded_process.py:33-98` |
| T-32-08 | Tampering | high | mitigate | closed | `tests/core_determinism_lint.py:29-66,139-169` |
| T-32-09 | Repudiation | low | mitigate | closed | `tests/determinism_replay.py:114-134` |
| T-32-10 | Repudiation | medium | mitigate | closed | `scripts/verification_fingerprint.py:20-57,75-90,93-130` |
| T-32-11 | Repudiation | medium | mitigate | closed | `scripts/check.py:373-401,412-414` |
| T-32-12 | Denial of service | low | mitigate | closed | `32-PROCESS-BRAKES.md:43-91` |
| T-32-13 | Tampering | low | mitigate | closed | `.planning/AUTONOMY.md:333-348`; `tests/process_brakes_contract.py:48-54` |
| T-32-14 | Information disclosure | low | mitigate | closed | `docs/libfuturo-fit.md:1-75` |
| T-32-SC | Tampering | high | mitigate | closed | no package manifest/install; CMake adds tests only; no `libfuturo` reference |

## Unregistered flags

None. No `## Threat Flags` section exists in any Phase 32 SUMMARY. New surface observed during audit is mapped: the public fault-history API → T-32-05/06; `VS_CHECK_RUN_ID` child export → T-32-11; the two new scripts → T-32-07/09/10.

## Focus-area results

- **Fault-history API:** fixed 8-entry ring, opaque instance, whole-struct copy (no caller capacity parameter), no allocation, zero-initialized copy zeroes the unused tail, refusal preserves caller storage. Info exposure is numeric-only. No uninitialized-data path found.
- **`scripts/check.py`:** no shell, argv lists only; run ID is `uuid4().hex` in one argv element; git resolved with `-C ROOT`; dirty-tree misattribution addressed with `source_dirty` + `source_status_sha256`; every child runs through bounded `collect` with deadlines.
- **Lint / fingerprint:** host-symbol scan covers the five local headers and the public header; generated-symbol filter is narrow with a self-test; `.planning` exclusion works for explicit paths and walked directories.
- **Docs:** no secret, private path, protected asset, or unsupported claim in the changed docs; no native/AppKit change; no new dependency; no named product bound raised (300 s headless, 58 s canonical, 200,000-tick caps, 262,144 B installed, 40,000 B guard unchanged).

## Residual risk (non-blocking)

- A symlinked file under a covered directory targeting `.planning` could enter `covered_digest`; explicit planning paths are refused. Hardening: check the resolved target in `iter_files`.
- `bookkeeping_ratio.py --since` lacks a `--` separator and a subprocess timeout (manual tool, not in the gate).
- The fault getter trusts the internal `fault_event_count <= 8` invariant; no defensive clamp.
- Self-tests use bare `assert`; the gate runs without `-O`.
- Test-internal registry content bound moved 60,000 → 65,536; no product bound changed.
- `source_status_sha256` covers the status listing, not built content.
- `32-PROCESS-BRAKES.md` records STATE at 74 lines; it is now 78 (both under the 80-line contract).

## Verification run during audit

- `scripts/verification_fingerprint.py --self-test` → pass
- `scripts/bookkeeping_ratio.py --self-test` → pass
- `tests/core_determinism_lint.py --archive build/headless/libvirtuasaturn.a --source-dir .` → PASS
- `build/headless/fault_history_contract` → PASS
- `tests/process_brakes_contract.py` → PASS
