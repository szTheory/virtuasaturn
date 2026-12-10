---
phase: 36-original-guest-and-independent-oracle
status: secured
asvs_level: 1
block_on: high
threats_total: 9
threats_closed: 9
threats_open: 0
audited: 2026-12-10
---

# Phase 36 Security Audit

**Verdict:** SECURED. All 9 declared threats verified present (ASVS L1). Evidence: `scripts/build_sh2_kernels.py:2748-3088`, `tests/original_indexed_game_contract.c:171-209,291-343,431-466`, `tests/original_indexed_game_runner.py:64-164,265-280`, `tests/fixtures/original-indexed-game/oracle.py:22-26,90-174,314-365,457-468`, `tests/indexed_oracle_self_check.py:46-68,135-165`, `src/core.c:1417-1521,1547-1554,1664-1786`, `CMakeLists.txt:866-911`, `tests/qualification_evidence_contract.py:202,787,872`, `scripts/check.py:40,68-69`.

## Threat table

| Threat | Severity | Disposition | Status | Evidence |
|---|---|---|---|---|
| T-36-01 | high | mitigate | closed | Pinned source/linker SHA-256, toolchain identity, recipe, layout, measurements; twice-build identical ELF/raw digests; seven typed rejection controls; computed digests match manifest |
| T-36-02 | high | mitigate | closed | Public-API-only contract; profile-8 command/register admission faults atomically; guest cannot write surfaces/frames |
| T-36-03 | medium | mitigate | closed | <=4096-tick chunks, fixed tick limit, no-progress stop; 10 s bounded child with 64 KiB stream cap; `TIMEOUT 30` is a test bound |
| T-36-04 | high | mitigate | closed | Hand-authored and independent literal pixels; builder rejects changed layout/measurement; separate oracle |
| T-36-05 | high | mitigate | closed | Oracle shape/bound checks, bounded reads, duplicate-key/non-finite rejection, byte-for-byte vectors equality |
| T-36-06 | high | mitigate | closed | PNT/sprite mutations and stale-vector control fail closed; adversarial mutations fail the TAP |
| T-36-07 | high | mitigate | closed | AST lint before execution; bounded `python3 -I` child; fresh-module load |
| T-36-08 | low | mitigate | closed | Stdlib-only imports; reads only the named path; never loads emulator/contract/runner |
| T-36-SC | high | mitigate | closed | No package install/new dependency; links only `virtuasaturn`; stdlib-only oracle |

## Independent re-verification

- `ctest --test-dir build/headless -R '^(original_indexed_game_contract|indexed_oracle_self_check)$'` — 2/2 pass.
- `python3 -I tests/fixtures/original-indexed-game/oracle.py --self-check` — TAP 1..7 PASS; `--check-vectors` exits 0.
- Adversarial tie `>=`→`>` and PRISA-guard deletion each yield `FAIL 1`.
- `src/` and `include/` diff against `cd034a9` empty; `len(HEADLESS)==60`; harness cap 72 KiB under the unchanged 128 KiB stream cap.
- No private paths, credentials or protected assets; no committed binary.

## Unregistered flags

None. SUMMARY `## Threat Flags` both report none. The 72 KiB harness cap and the IN-03 CMDCTRL-zero-init deferral are review items, not new attack surface.

## Residual risk (non-blocking)

1. Provenance record is not legal clearance; public license/redistribution undecided. Original project-authored content, no third-party asset, no committed binary.
2. Registry-listing harness cap raised 64→72 KiB; still bounded by the unchanged 128 KiB collector stream cap; not a product/collector gate.
3. IN-03 deferred: command 0 relies on calloc-zeroed VDP1 VRAM for CMDCTRL/CMDLINK; deterministic, and admission requires CMDLINK==0.
4. Oracle and guest share authored scene literals; independence is at address-arithmetic/helper level.
5. Ticks are software-model observations; native/AppKit, hardware, firmware/retail boot remain unqualified.

**SECURITY VERIFIED** — status `secured`, `threats_open: 0`.
