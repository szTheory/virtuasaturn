---
phase: "27"
slug: "proof-and-closure"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-09"
---

# Phase 27 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| guest image -> contract | A bounded fixture image and its counters cross into the public-API contract. | image bytes, 4096-tick budgets |
| builder -> toolchain | The pinned sh-elf toolchain builds the original and compiled-C guests. | source, ELF, digests |
| installed package -> harness | The installed header/archive identities are re-read at publication. | header/archive/executable hashes |
| mutant harness -> copied source | Patched copies of the source are compiled and run in a confined scratch tree. | source text, child process |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-27-01 | Tampering / DoS | `tests/profile6_interrupt_contract.c` image load and tick loop | medium | mitigate | Regular-file, even-size and <=65,536 B bounded read; the core validates the load range and entry; the 4096-tick per-call cap and the contract's deterministic total bound the loop; every read/query is a bounded public call. | closed |
| T-27-02 | Tampering | `include/virtuasaturn/core.h` + `src/core.c` source-policy field | medium | mitigate | A single enum value, profile-6 gated in `vs_raster_profile_get` (`VS_UNSUPPORTED` otherwise); `scu_raster_query_case` asserts the exact value and the `0x1f` not-modelled mask; the full headless gate re-checks byte-identical profiles 1-5 digests. | closed |
| T-27-03 | Spoofing / Tampering | `tests/installed/consumer.c` + `installed_consumer.py` identity binding | medium | mitigate | The new record binds the harness-computed header/archive/executable signatures and re-reads them at publication; the existing `profile6_state` record and its expected function are untouched, so a stale or mispackaged install cannot pass. | closed |
| T-27-04 | Elevation of privilege / Tampering | `tests/profile6_mutant_contract.py` copy tree and child process | medium | mitigate | Confined build paths with symlink/file guards and read-back checks against `ROOT`; `/usr/bin/cc` enforced; process group, timeout and output caps; each source is copied (never compiled in place) and the anchor occurrence count is checked before patching; a compile failure is never counted as a passing mutation. | closed |
| T-27-05 | Repudiation | `scripts/capture_cpu_baseline.py` qual01 record | medium | mitigate | Clean committed sources enforced; headless-tree/cache validation; retained-baseline identity pinned by SHA-256; five-guest digest/count equality; the record states "measurement only, no speed claim". | closed |
| T-27-06 | Tampering | `scripts/build_sh2_kernels.py` determinism | medium | mitigate | Double-build reproducibility comparison (digests must match); ELF32-SH/SH2/entry/section/symbol checks against `expected.json`; pinned tool identity and digests; the contract path admission admits only a trusted `build/` executable. | closed |
| T-27-07 | Tampering | `scripts/check.py` W4 binding + count literal | medium | mitigate | The oracle-coverage report must exist and its digest is bound in headless evidence; the count literal, `REQUIRED`/`HEADLESS` sets and prose are updated together so the gate cannot pass with a stale count. | closed |
| T-27-SC | Tampering | package/dependency install | high | accept | Vacuous — no package or dependency is added; only the already-pinned local sh-elf toolchain and `/usr/bin/cc` are used. The reserved id is plan-local. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above `workflow.security_block_on` count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| AR-27-01 | T-27-SC | No package install; pinned local toolchain and `/usr/bin/cc` only. | GSD secure-phase | 2026-12-09 |

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-09 | 8 | 8 | 0 | GSD secure-phase (ASVS L1) + Phase 27 code review |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-09
