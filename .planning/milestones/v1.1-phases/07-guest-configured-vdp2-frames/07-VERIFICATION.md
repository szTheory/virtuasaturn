---
phase: 07-guest-configured-vdp2-frames
verified: 2026-11-11T00:14:07Z
status: passed
score: 9/9 must-haves verified
covered_files: [".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-01-PLAN.md",".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-01-SUMMARY.md",".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-02-PLAN.md",".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-02-SUMMARY.md",".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-ADVERSARIAL.md",".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-REVIEW-DISPOSITION.md",".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-REVIEW-FIX.md",".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-REVIEW.md",".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-SECURITY.md",".planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-VALIDATION.md","CMakeLists.txt","build/native/appkit-captures/fault-0.png","build/native/appkit-captures/fault-1.png","build/native/appkit-captures/large-0.png","build/native/appkit-captures/large-1.png","build/native/appkit-captures/play-0.png","build/native/appkit-captures/play-1.png","build/native/appkit-captures/win-0.png","build/native/appkit-captures/win-1.png","build/native/appkit-evidence.json","build/native/check-ctest.xml","build/native/check-evidence.json","build/native/installed-artifacts/appkit_host_integration","build/native/installed-artifacts/archive","build/native/installed-artifacts/header","build/native/installed-artifacts/installed-consumer","build/native/installed-artifacts/original_game_contract","build/native/installed-artifacts/package_config","build/native/installed-artifacts/package_targets","build/native/installed-artifacts/package_targets_configuration","build/native/installed-artifacts/virtuasaturn-appkit","build/native/installed-consumer.json","build/native/original-game-evidence.json","build/sanitize/appkit-captures/fault-0.png","build/sanitize/appkit-captures/fault-1.png","build/sanitize/appkit-captures/large-0.png","build/sanitize/appkit-captures/large-1.png","build/sanitize/appkit-captures/play-0.png","build/sanitize/appkit-captures/play-1.png","build/sanitize/appkit-captures/win-0.png","build/sanitize/appkit-captures/win-1.png","build/sanitize/appkit-evidence.json","build/sanitize/check-ctest.xml","build/sanitize/check-evidence.json","build/sanitize/installed-artifacts/appkit_host_integration","build/sanitize/installed-artifacts/archive","build/sanitize/installed-artifacts/header","build/sanitize/installed-artifacts/installed-consumer","build/sanitize/installed-artifacts/original_game_contract","build/sanitize/installed-artifacts/package_config","build/sanitize/installed-artifacts/package_targets","build/sanitize/installed-artifacts/package_targets_configuration","build/sanitize/installed-artifacts/virtuasaturn-appkit","build/sanitize/installed-consumer.json","build/sanitize/original-game-evidence.json","cmake/VirtuaSaturnConfig.cmake.in","docs/api-contract.md","docs/qualification.md","include/virtuasaturn/core.h","scripts/build_sh2_tracer.py","scripts/check.py","scripts/check.sh","src/core.c","tests/direct_load_contract.c","tests/fixtures/vdp2-frame/manifest.json","tests/fixtures/vdp2-frame/program.s","tests/installed/CMakeLists.txt","tests/installed/consumer.c","tests/installed_consumer.py","tests/installed_copy_contract.py","tests/profile_contract.c","tests/tracer_record.py","tests/vdp2_frame_contract.c","tests/vdp2_frame_contract_runner.py"]
covered_digest: "v4:sha256:6707d7a5c7653e58b22e0fab7ee36f598ff05ee87636fb64d47424e7d97decec"
behavior_unverified: 0
overrides_applied: 0
human_verification: []
decision_coverage: {honored: 0, total: 0, not_honored: []}
re_verification:
  previous_status: passed
  previous_score: "9/9"
  gaps_closed: []
  gaps_remaining: []
  regressions: []

---

# Phase 7: Guest-configured VDP2 Frames Verification Report

**Phase Goal:** A caller can view and independently check a copied 320×224 RGB frame derived from the guest's own admitted VDP2 NBG0 configuration and VRAM writes.
**Verified:** 2026-11-10T21:03:18Z · **Status:** passed · **Re-verification:** No — initial verification; no previous report existed.

## Current Regression Verification — 2026-11-11T00:14:07Z

This is an additive current-source regression refresh after Phase 10 changed CMake fixture ownership, common evidence logs and installed integration. The original tables, source analysis, independent reviews and measurements below retain their historical scope. No old whole-scope review is represented as newly performed. Current evidence is the frozen post-metadata-fix native/sanitizer pair, **21.639879/33.792124 seconds**, identified in [qualification](../../../../docs/qualification.md#final-review-disposition-and-stable-evidence) and [fix evidence](../10-installed-playable-route-qualification/10-REVIEW-FIX.md). This verifier independently reconciled every canonical source identity, referenced public/native report, installed artifact/metadata snapshot, generated fixture and current capture digest; zero mismatches. All 21 required entries ran with no failure or skip in each mode. Existing passed behavioral observations are reused under AUTONOMY's prose-only evidence policy; no tests or common logs were regenerated.

`vdp2_frame_contract` and the relocated installed consumer ran and passed in both final records. The current renderer/public-copy implementation, guest fixture and literal geometry/color/blank/refusal oracles remain identity-matched; copied public consumers still exercise real guest-backed pixels. VIDEO-02/03/04 retain their original mappings and 9/9 score.

The real fingerprint owner generated the covered fields above from current bytes; it includes current installed evidence and packaging sources because those are the changed regression boundary. No phase requirement was removed or deferred. No new blocker, warning, behavior-unverified item, human UAT or coincidental-reliance dependency was found. Physical keyboard delivery, monitor scanout, console accuracy and unresolved content/publication authority remain outside the qualified software scope; existing stops remain in force. **Current status: passed.**

### Advisory (New Scope, Unevidenced)

None.

## Goal Achievement

### Observable Truths

Roadmap criteria lead the table; distinct PLAN truths follow. Duplicate wording is merged without reducing scope.

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Starting from declared reset, an original guest configures admitted NBG0 registers/backing and produces the selected image without host setup or substitute drawing. | VERIFIED | `program.s` fills 131072 backing words and programs the complete tuple; generic decoder → `write_guest_data` → instance VRAM/registers → `publish_vdp2_frame`; passing `vdp2_frame_contract` and `installed_consumer` observe actual copied pixels. |
| 2 | Public copy provides owned bytes, format, dimensions, stride and identity; unavailable/invalid/short requests preserve specified state and outputs. | VERIFIED | Header capability/metadata declarations; `vs_instance_copy_video_frame` preflights before memcpy/metadata commit. Public and installed tests check null/short/overlap/not-ready/unsupported sentinels, canaries, repeated copy and unchanged progress. |
| 3 | Independent expectations establish geometry, order, colors, blank/reset and unsupported response through guest-authored state. | VERIFIED | Public literal `0x801f` → `00 1f`; assembled guest's red/green/blue/yellow/white and crop edges; installed consumer checks every exported word, black/unsupported guest variants and reset. Wrong-pixel controls must fail. |
| 4 | RGB555 big-endian output has 640-byte rows and cumulative synthetic identity independent of advance chunks. | VERIFIED | Renderer reads 1024-byte backing rows, masks bit 15, writes packed 320×224 output; public boundary/chunk tests and installed 659456-attempt/frame-644 comparison pass. |
| 5 | Reset/successful reload clear video; rejected reload preserves it; profiles 1/2 retain prior behavior. | VERIFIED | `clear_execution_state`, load validation before clearing; public/installed lifecycle assertions plus passing `profile_contract`, `output_capabilities` and legacy execution contracts. |
| 6 | Device data access does not expand executable fetch beyond WorkRAM-H. | VERIFIED | `step_cpu` fetches with `direct_load_ram_pointer`, separately from device data access; passing public JSR-to-VRAM/register fetch-fault probes and direct-load contracts. Existing unsupported JMP remains explicit. |
| 7 | Installed and relocated public C consumer independently obtains guest pixels. | VERIFIED | CMake supplies assembled fixture to installed harness; isolated consumer uses installed headers/archive, loads guest, advances and checks full visible crop through public calls. |
| 8 | Wrong installed pixels and missing/malformed fixture input cannot report success. | VERIFIED | Installed harness exercises wrong video and diagnostic expectations plus missing/truncated/oversized/malformed input, requiring nonpassing classifications; fresh `installed_consumer` passed. |
| 9 | API/qualification delta states synthetic timing, source/profile limits and unavailable evidence. | VERIFIED | Manual comparison of header/status paths with `docs/api-contract.md` raw-frame section and `docs/qualification.md` Phase 7 delta; no hardware/rights qualification inferred. |

**Score:** 9/9 truths verified; 0 present-but-behavior-unverified. No overrides, prohibitions or deferred goal gaps.

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| `include/virtuasaturn/core.h`, `src/core.c` | Public copied API and device/render lifecycle | VERIFIED | Substantive declarations/implementation, invoked by public and installed consumers; exact mask correction present. |
| `tests/vdp2_frame_contract.c`, `tests/vdp2_frame_contract_runner.py` | Guest-driven contract and wrong-pixel control | VERIFIED | Active C assertions and wrapper require successful real fixture and rejected altered expectation. |
| `tests/fixtures/vdp2-frame/program.s`, `manifest.json`, `scripts/build_sh2_tracer.py` | Original bounded offline fixture | VERIFIED | Guest owns setup; closed fixture selection, source/tool/product admission, independent literals and bounded execution. |
| `tests/installed/consumer.c`, `tests/installed_consumer.py` | Relocated public package observations | VERIFIED | Built/run through installed CMake package with bounded fixture/process admission and negative controls. |
| `CMakeLists.txt`, `scripts/check.py`, `tests/profile_contract.c`, `tests/direct_load_contract.c`, `tests/tracer_record.py` | Canonical/regression integration | VERIFIED | Required test names, fixture dependencies, legacy checks and process classifications remain connected. |
| `docs/api-contract.md`, `docs/qualification.md` | Contract and evidence limits | VERIFIED | Exact byte/storage/status/cadence policy and additive evidence/provenance links. |

Artifact-owner queries pass all eight declared artifacts. Key-link heuristic queries cannot resolve descriptive PLAN endpoints (`from` includes component prose; targets include conceptual API labels). Actual source and CMake/harness wiring below was inspected directly; this parser limitation is not a missing runtime link.

### Key Links and Data-Flow Trace

| From | To / real data source | Via | Status |
|---|---|---|---|
| Generic SH-2 data decoder | Guest-addressed VRAM/register arrays | `write_guest_data` validates whole spans and both register halves before mutation | WIRED |
| Advance loop | Completed immutable frame | After attempted dispatch, cumulative modulo-1024 calls `publish_vdp2_frame` | WIRED |
| Renderer → public copy | Guest-written register tuple and VRAM words | Actual 1024-byte source rows → packed frame bytes → caller memcpy | FLOWING |
| CMake → public wrapper | Source-built original fixture | Fixture target dependency and explicit runner/fixture arguments | WIRED |
| Installed harness → installed C consumer | Relocated package plus bounded original image | Separate configure/build/link and public load/advance/copy | FLOWING |
| API document → header/core | Public declarations/status paths | Manual semantic comparison, including capability-supplied format | WIRED |

### Behavioral Checks and Test Quality

| Command / observation | Result | Status |
|---|---|---|
| Fresh verifier process: `./scripts/check.sh` | Configure/build/CTest 0.319/0.394/5.543 s; required tests ran, none failed/skipped. [Local evidence](../../../../build/native/check-evidence.json) | PASS |
| `vdp2_frame_contract` within that single canonical run | Pixel/lifecycle/bus/cadence/transactional mask probes and wrong-pixel rejection pass | PASS |
| `installed_consumer` within that run | Relocation, every visible pixel, chunk equivalence, lifecycle/refusals and failure controls pass | PASS |
| Retained current `./scripts/check.sh --sanitize` evidence | ASan/UBSan CTest 21.115 s; recorded source identities compared to current files and all match. Reused, not rerun by verifier. [Local evidence](../../../../build/sanitize/check-evidence.json), [fix record](07-REVIEW-FIX.md) | PASS |

No shell probes are declared or applicable; runnable evidence is the canonical CTest path. The verifier ran the full native command once and did not duplicate it per truth. Public/installed tests use value and multistep assertions with handwritten/source-derived expectations, not renderer-generated snapshots. No requirement-linked disabled tests or circular oracle found. Digests establish fixture identity only; literal comparisons establish the asserted software output. The fixture's initialized input and model-zero defaults are explicit production preconditions, not incidental test-only setup.

### Requirements, Decisions and Anti-Patterns

| Requirement | Plans | Status | Evidence |
|---|---|---|---|
| VIDEO-02 | 07-01, 07-02 | SATISFIED | Guest-owned register/VRAM setup → real public and installed frame; truth 1. |
| VIDEO-03 | 07-01, 07-02 | SATISFIED | Copied metadata/payload and refusal/lifecycle invariants; truths 2, 4, 5. |
| VIDEO-04 | 07-01, 07-02 | SATISFIED | Independent visible literals, full crop, bit-15 mask, blank/reset/unsupported and wrong-value controls; truths 3, 8. |

No orphaned Phase 7 requirements. Decision-owner query: “No trackable decisions in CONTEXT.md.” Its unnumbered guest-owned output, copied API/time and independent-evidence decisions were manually traced above. No unresolved debt markers, placeholders or output stubs found in scoped files. [Clean independent review/disposition](07-REVIEW-DISPOSITION.md) and [closed security audit](07-SECURITY.md) supplement, rather than replace, source/runtime evidence. The mask correction is present as TVMD `0x81f7`, BGON `0x1f3f`, CHCTLA `0x3f7f`; fresh tests exercise valid TVMD and rejected reserved BGON/CHCTLA writes with visible preservation oracles.

### Human Verification and Limits

None required for this raw C API goal: state transitions and output bytes are exercised automatically. The PLAN's deferred documentation semantic check was performed here; it is not owner UAT. Source facts and provenance remain manual reasoning supported by the retained [source disposition](07-ADVERSARIAL.md) and [fixture manifest](../../../../tests/fixtures/vdp2-frame/manifest.json), distinct from automated observations. No console timing/scanout, protected-asset rights, firmware/retail boot, broader VDP2/VDP1, audio, controller/game/AppKit or final playable-route qualification is established. Later-phase research/plans are not implementation evidence.

**Gaps summary:** No blocking or uncertain must-have remains. Phase 7's scoped software goal is achieved; milestone transition remains the orchestrator's responsibility. No implementation, tracking state or commits were changed by this verification.

_Verifier: gsd-verifier_

## Archival Path Rebase

The phase archive changed planning paths and relative links only. The real fingerprint command regenerated the covered fields against the existing covered set at its archived paths, after preceding phase reports were settled. Findings, scores, historical measurements and the frozen 21.639879/33.792124-second observations are unchanged; no new runtime observation or test was performed.
