---
phase: 07-guest-configured-vdp2-frames
fixed_at: 2026-11-10T20:57:00Z
review_path: .planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-REVIEW.md
iteration: 1
findings_in_scope: 1
fixed: 1
skipped: 0
status: all_fixed
---

# Phase 7: Code Review Fix Report

**Summary:** One finding in scope, fixed; none skipped.

## Fixed Issues

### CR-01: VDP2 register masks reject valid fields and admit reserved bits

**Source finding:** [CR-01](07-REVIEW.md#cr-01-vdp2-register-masks-reject-valid-fields-and-admit-reserved-bits)
**Files modified:** `src/core.c`, `tests/vdp2_frame_contract.c`
**Commit:** `c05626f`
**Status:** fixed: requires human verification (register-admission logic; independent semantic confirmation pending).
**Applied fix:** TVMD uses `0x81f7`, BGON `0x1f3f`, CHCTLA `0x3f7f`, matching the primary-source fields linked in the finding. The renderer's exact admitted tuple is unchanged.

## Verification

All checks ran in the **main checkout**; `workflow.use_worktrees=false`.

- RED before core edits: focused CTest failed (0.37 s); direct execution showed the reserved BGON write completed with no fault. Adding `TVMD=0x8100` also failed because advance stopped early.
- GREEN after the three-mask correction: `cmake --build build/native --target vdp2_frame_contract && ctest --test-dir build/native -R '^vdp2_frame_contract$' --output-on-failure` passed (0.61 s).
- The valid TVMD write reaches 1024 attempts without a guest fault, then copied output reports `VS_UNSUPPORTED` with caller sentinels preserved. Reserved BGON/CHCTLA writes fault at that boundary while the prior red pixel remains visible: a premature BGON commit would blank it; a CHCTLA commit would make output unsupported.
- Existing TVMD invalid-second-half atomicity and `0x801f` → `0x001f` output observations remain intact.
- `./scripts/check.sh` passed (configure/build/CTest: 0.372/1.308/13.080 s); `./scripts/check.sh --sanitize` passed (0.453/1.509/21.115 s). Evidence: `build/native/check-evidence.json`, `build/sanitize/check-evidence.json`.
- Modified sections were reread; strict C17 builds and `git diff --check` passed.

Automated coverage of this escalation is closed. The original review is preserved, with a resolution note; an independent confirmation has not been claimed. These checks establish the software contract, not hardware behavior.

---

_Fixer: gsd-code-fixer; iteration 1._
