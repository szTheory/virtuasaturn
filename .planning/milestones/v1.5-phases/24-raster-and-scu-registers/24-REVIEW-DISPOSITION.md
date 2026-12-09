---
phase: 24-raster-and-scu-registers
review: 24-REVIEW.md
titles: json
findings:
  - id: WR-01
    severity: warning
    disposition: fixed
    title: "IMS validation covers only bits 4-15, so upper unimplemented bits are accepted and stored"
  - id: WR-02
    severity: warning
    disposition: fixed
    title: "The TVSTAT contract test never asserts that a guest word write is refused"
  - id: IN-01
    severity: info
    disposition: fixed
    title: "VS_SCU_FRAME_LINES is defined but never used"
  - id: IN-02
    severity: info
    disposition: fixed
    title: "Raster constants are duplicated between the tick engine and the public query"
  - id: IN-03
    severity: info
    disposition: fixed
    title: "A fresh profile-6 instance does not hold the documented SCU/CPU reset defaults"
  - id: IN-04
    severity: info
    disposition: fixed
    title: "The white-box raster contract relies on a transitive <string.h>"
  - id: IN-05
    severity: info
    disposition: fixed
    title: "vs_scu_read/vs_scu_write do not enforce the window they are named for"
  - id: IN-06
    severity: info
    disposition: fixed
    title: "SCU admission coverage omits the cached alias and wrong-width writes"
open: 0
total: 8
recorded: 2026-12-09T07:10:00Z
---

# Phase 24: Code Review Disposition

| Finding | Severity | Disposition | Source |
|---------|----------|-------------|--------|
| WR-01 | warning | fixed | src/scu.c upper-bit IMS validation; tests/scu_raster_contract.c 0x0001bfff row |
| WR-02 | warning | fixed | tests/scu_raster_contract.c TVSTAT guest word write refusal |
| IN-01 | info | fixed | src/core.c uses VS_SCU_FRAME_LINES |
| IN-02 | info | fixed | src/scu.h shared geometry constants; src/core.c query uses them |
| IN-03 | info | fixed | docs/api-contract.md fresh-instance note |
| IN-04 | info | fixed | tests/scu_raster_contract.c includes <string.h> |
| IN-05 | info | fixed | src/scu.c vs_scu_read/vs_scu_write window guard |
| IN-06 | info | fixed | tests/scu_raster_contract.c alias and wrong-width write rows |

Dispositions: `open` (recorded, not yet triaged), `fixed`, `skipped`, `deferred`.
