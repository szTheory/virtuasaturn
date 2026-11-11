---
phase: "07"
slug: "guest-configured-vdp2-frames"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-11-10"
---

# Phase 7 — Validation Strategy

## Test Infrastructure

The project uses strict C17 CTest contracts, standard-library Python checks,
and the canonical `./scripts/check.sh` and `./scripts/check.sh --sanitize`
commands. `scripts/check.py` requires `vdp2_frame_contract` and
`installed_consumer` exactly once. The VDP2 contract has a 10-second CTest
timeout and runs its assembled-fixture literal oracle plus wrong-pixel control.

## Per-Task Verification Map

| Task | Requirements | Automated observation | Result |
|---|---|---|---|
| 07-01 task 1 | VIDEO-02/03/04 | `./scripts/check.sh`; after the two focused oracle additions: `cmake --build build/native --target vdp2_frame_contract && ctest --test-dir build/native -R '^vdp2_frame_contract$' --output-on-failure` | Core guest/frame contract passed. Focused target passed after final test edit (0.35 s); the literal guest writes `0x801f` and checks output `00 1f`, geometry, metadata, refusal sentinels and canary. Phase remains partial pending the register-mask findings below. |
| 07-01 task 2 | VIDEO-02/04 | `python3 scripts/build_sh2_tracer.py --output-dir build/native/fixtures/sh2-tracer --verify --self-test && ./scripts/check.sh` | Passed: prior tracer admission/self-tests remain; the source-built 308-byte VDP2 guest's full crop and independent color literals pass, and the wrong-pixel control fails as required. |
| 07-01 task 3 | VIDEO-02/03/04 | `./scripts/check.sh && ./scripts/check.sh --sanitize`; focused VDP2 command above after test-only additions | Native and ASan/UBSan suites passed after the final implementation change (native configure/build/CTest 0.353/0.877/8.121 s; sanitizer 0.307/1.964/14.936 s). Focused target passed after test edits. It exercises invalid-long preflight with a visible TVMD oracle, byte/misaligned faults, aliases/readback, RAM-only fetch, lifecycle and chunking. Reserved-bit/write-mask behavior remains escalated below. |
| 07-02 task 1 | VIDEO-02/03/04 | `./scripts/check.sh && ./scripts/check.sh --sanitize` | Passed after installed-consumer implementation (native configure/build/CTest 0.347/0.447/6.370 s; sanitizer 0.364/0.443/13.569 s). The relocated installed consumer observes every visible output word, frame 644 at 659456 attempts on even and uneven chunks, refusal sentinels, blank/unsupported state and negative controls. |
| 07-02 task 2 | VIDEO-02/03/04 | `git diff --check HEAD -- docs/api-contract.md docs/qualification.md` plus semantic source/document review | Whitespace check passed. Manual review compared the public header and implementation contract with the API record, qualification delta, primary-source disposition and fixture manifest. This task documents evidence; it is not counted as an automated behavioral test. |

The native and sanitizer measurements above predate the two test-only coverage
edits. The focused target was rebuilt and rerun afterward; no implementation
source changed, so the full suites were not repeated. Generated full-suite
evidence is local under `build/native/` and `build/sanitize/`.

## Requirement Coverage

| Requirement | Real observation | Evidence boundary |
|---|---|---|
| VIDEO-02 | Public literal and original assembled guests configure MMIO and VRAM, then produce the expected visible crop. The installed consumer repeats this through the relocated public package. | Confirms this deterministic software path and guest-owned setup; not hardware accuracy. |
| VIDEO-03 | Public and installed consumers check metadata/payload, capacity/null/overlap refusals, trailing canaries, reset and successful-load invalidation, and rejected-load preservation. | Confirms caller-output postconditions and lifecycle behavior. |
| VIDEO-04 | Independent bytes cover RGB555 big-endian colors and crop edges; the added `0x801f` input confirms bit 15 is omitted. Guests produce blank, unsupported and recovered states; equal cumulative progress yields equal frames across chunks. Wrong-pixel controls fail. | Confirms the stated software profile only; the 1024-attempt publication interval is synthetic, not Saturn VBlank or timing. |

The invalid 32-bit TVMD write starts at a readable/render-visible register
and crosses into an invalid second halfword. The public frame remains red after
the guest faults, so a partial first-half commit (which would disable display)
fails the assertion. Alias stores and signed-word readback, fetch faults for
VRAM/register addresses, and full-crop installed checks remain in the existing
contracts; no new target or implementation helper was added.

## Register-Mask Escalation and Resolution

The independent code review found the then-current `src/core.c` register write
masks reject valid TVMD bit 8 (`0x80f7`) while allowing reserved BGON bit 13
(`0x3f3f`) and CHCTLA bit 14 (`0x7f7f`). These conflict with the planned
register-value contract; the focused VDP2 command did not exercise these bits.
This was an implementation issue, not a test-oracle adjustment. The correction
and public regressions are now committed: TVMD bit 8 is accepted and reaches
an unsupported frame boundary; reserved BGON/CHCTLA writes fault while the
prior red frame remains intact. Focused RED/GREEN, full native and ASan/UBSan
checks ran in the main checkout and passed after the correction; see
[07-REVIEW-FIX.md](07-REVIEW-FIX.md) for commands and evidence. The per-task
measurements and pending-fix wording above are historical. Automated coverage
is closed; independent confirmation of the fix remains pending.

## Manual-Only Verification and Limits

Manual-derived register admission, RGB field interpretation, address ranges,
and fixture provenance were checked against the cited sections in
[07-ADVERSARIAL.md](07-ADVERSARIAL.md) and
[the fixture manifest](../../../../tests/fixtures/vdp2-frame/manifest.json).
The public API and qualification descriptions were checked against
[the header](../../../../include/virtuasaturn/core.h), source, and executed test
observations. These are semantic reviews, not automated source-proof or
hardware UAT. No human UAT is needed for the raw public API behavior.

No hardware scanout/timing, firmware or retail boot, broader VDP2/VDP1, audio,
controller/game/AppKit behavior, final playable-route qualification, or public
redistribution rights are established by these checks.

## Validation Sign-Off

All five plan tasks are mapped to observed checks or, for the documentation
task, an executed whitespace check plus explicit manual semantic review. The
long-write atomicity and RGB bit-15 observation gaps are filled. The register
masks and new regressions pass focused, native and sanitizer checks, closing
the remaining automated coverage gap; `nyquist_compliant` is true. Independent
fix confirmation and phase verification remain separate workflow steps.
