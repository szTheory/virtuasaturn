# Background source and invocation preflight

Status: **PASS — source/invocation prerequisite only**. Root orchestrator review after compile-only plans 01–02, before any Phase 14 native launch. Runtime timer/capture/safety acceptance remains unobserved.

## Reviewed paths

- Production `main` parses automation intent before AppKit setup. Explicit background or bounded-close intent selects Prohibited before `finishLaunching`; default close is finite. Background dispatch calls only `openBackground`, and its loop requires no window event. Interactive `--image` retains the regular-policy window path; it is excluded from every automated command reviewed here.
- `openBackground` refuses any policy other than Prohibited, creates the shared production `VSGameView` and timer, and creates no window or responder. Interactive open refuses background/Prohibited. No failure or timeout falls back to interactive open. Frame copy selects the explicit profile, keeps legacy periodic identity, accepts actual nonzero graphics transaction IDs and preserves NOT_READY.
- Compact smoke sets Prohibited before launch, uses the real host timer and production view/cacheDisplay, intercepts/refuses own activation/window/key/order/responder requests and records counters/notifications. Safety checks require no own window, responder or active state. Actual bitmap feasibility/pixels remain a runtime prerequisite. No external app identities or frontmost-equality condition is used.
- Retained `appkit_host_integration` has a sole main entry that selects Prohibited and returns a quarantine failure. Historical focus diagnostics are an uncalled static function. Canonical/copied builds use `appkit_background_smoke`; no command invokes historical focus diagnostics.
- Wrapper success, native negative and guest-fault children all pass explicit graphics/background arguments. The separate production close child does too. Synthetic malformed/timeout/crash/cleanup controls are bounded Python processes. Existing group cleanup/reap is retained; no shell, open application or activation helper is used.
- Copied CMake builds the same production host/main and compact smoke against the relocated installed target. Installed harness invokes only the new wrapper/target with graphics and legacy fixture identities. It performs one install/relocation/external setup per mode. Inventory/headless modes return before this path.
- Current CTest verbose dry run contains 32 tests; installed_route setup is the one copied harness, and installed/native validators only read its reports. The old integration executable is absent from the test commands. Canonical command explicitly selects AppKit ON, current exact required set, fresh invocation/reports and sequential CTest. Native and sanitizer each retain 58 seconds; installed 40/setup45, wrapper14/positive11/negative4/production2, per-file65536/total196608 remain unchanged.

## Exact permitted runtime commands

First bounded smoke (must pass before the canonical pair):

```sh
python3 tests/appkit_host_runner.py --runner build/background-preflight/appkit_background_smoke --app build/background-preflight/virtuasaturn-appkit --fixture build/background-preflight/fixtures/original-four-cell-graphics/program.bin --manifest tests/fixtures/original-four-cell-graphics/manifest.json --legacy-fixture build/background-preflight/fixtures/original-game/program.bin --legacy-manifest tests/fixtures/original-game/manifest.json --output build/background-preflight/appkit-evidence.json
```

Then sequential canonical commands, with their generated current CTest selections inspected before launch:

```sh
./scripts/check.sh
./scripts/check.sh --sanitize
```

Installed wrapper expansion is the same smoke command using copied executables/resources/manifests, plus the relocated production app; exact arguments are assembled in `installed_consumer.py`'s appkit_background branch. Validation-only commands may read these resulting records. No old foreground native diagnostic or interactive app command is permitted by this preflight.

## Current-source binding

The JSON block is authoritative for automatic freshness checks. Any listed source change invalidates this preflight until root reviews the affected path and updates this record. Documentation-only changes do not invalidate it. A runtime failure is not acceptance; investigate its cause before a bounded relevant retest, remain Prohibited/windowless, and preserve closed historical budgets. No user approval is requested or inferred by this internal gate.

```json
{
  "src/host/macos/appkit_host.h": "eaeddc9fd795e0f843c91a13809a0a3da6aa385ce9ce9a6fae397a3beec18e96",
  "src/host/macos/appkit_host.m": "c741447beeb5de5a8508bf54682b93adcf4b42914a581b166005b4f61902a903",
  "src/host/macos/main.m": "fcfc35b7438c4888ebe7de69fbeb8cde8a0add42390fda3003bc6067f7056636",
  "tests/appkit_background_smoke.m": "3f475809eb4757115ea622a3247d3de69e5a59f68b874927efa0a59819276ead",
  "tests/appkit_host_integration.m": "78539d509334cafb2df74c756823a9ec6f2f3856fde259f84afd795fd4d8550c",
  "tests/appkit_host_runner.py": "45c4211e637ae047b59a30fe8cbcc0966e30f86668b817a09afb8af2589314ae",
  "tests/installed/CMakeLists.txt": "909e02ee453133ba85ccf1d9ac8f703faf36ce5c729e30f4db34b036d77c752b",
  "tests/installed_consumer.py": "533abed1b1f980948ff831c4201b7135d0b7f7b57a287dd8554d91e14279ff7b",
  "tests/interaction_record.py": "02d8e5948528d4d530e38d512a62f4eb278296cb97f9b17686d7d4977a31e142",
  "scripts/check.py": "701e40c76f2e858759a0daa8b05dc0a669e64c4c9f02c3f813299488fc5bec5c",
  "scripts/check.sh": "7ff4b30c9b702bc22696aa77faf6f49880c0366fd5db3a36c9a3a4e41a62f848",
  "CMakeLists.txt": "f4c6596271ca8ed521de7c03296b03aebf3b513f48e2e71c4a2b063bcfd57399",
  "scripts/build_sh2_tracer.py": "3e970291134624b916d24844f93adc1175a553e5d6a68ba1acd3a171bdc3dc74",
  "scripts/sh2_admission.py": "10a1377fde42f86b31c9cf7907dd8feb16d5e659674442402584ebe39aadfd20",
  "tests/tracer_record.py": "4aebde20b5628eb04e380aa762d850df08dc6ccc1b682a393f0ee076c8928dbb",
  "tests/qualification_evidence_contract.py": "afba03bc360c59be4950f366dc39c80f13cc5f42b30586247e3a71ceacb91e10",
  "include/virtuasaturn/core.h": "de46c9dec010b8ed55d694dab3236bab476916195b16c05efb961f6424d98f94"
}
```

## Policy-state correction review

The first smoke failed before launch because `setActivationPolicy` returned NO; actual policy was unrecorded. Apple documents a policy-switch return, while `activationPolicy` exposes the actual postcondition ([primary API](https://developer.apple.com/documentation/appkit/nsapplication/setactivationpolicy(_:).md)). Root corrected the smoke to record before/request-return/after and require actual Prohibited before any launch; its existing inactive/windowless checks still apply. Production main also requires actual requested policy. This does not infer why NO occurred or relax policy. Both targets rebuilt successfully. The affected source binding above is renewed; one bounded diagnostic smoke may observe the actual postcondition, with no native/installed continuation unless all acceptance passes.

## Capture failure diagnostic review

The normal-service-access smoke reached actual Prohibited policy (before/after2, requestNO),32 real timer callbacks and zero own unsafe events, then rejected its first production bitmap sample. Sandboxed policy remained -1 and no launch occurred there. This isolates service access as a prerequisite for usable AppKit policy on this host, without claiming a reason for the NO return. Root added only bounded failed sample coordinates/actual/expected RGB and an ignored local diagnostic PNG, retaining all rejection predicates and shared renderer. Target recompilation passed. Source binding renewed for one cause-diagnostic bounded smoke with normal desktop-service access; installed/canonical still stopped.

## Detached destination color-space review

The diagnostic sample was captured blue RGB(4,51,255), expected(0,0,255), with correct independent raw bytes and actual rendered geometry. Root inspected the actual diagnostic PNG. A detached view has no window color-space source; the smoke now explicitly tags its destination sRGB before production cacheDisplay, while retaining the same production drawRect, conversion, independent sample oracle and tolerance. No fixture-generated substitute renderer or changed expected color was introduced. The compact target rebuild passed; affected binding renewed for a bounded correction check.

## Bounded smoke result

The corrected exact wrapper passed in2.757407 seconds with12 positive observations,111 real callbacks, all own unsafe counters zero, actual Prohibited/inactive/windowless safety samples,5 production-view PNGs and all intended native/guest/process negative controls. Source bindings match. Runtime commands require normal desktop-service access (the tool execution sandbox made policy unavailable); this changes neither Prohibited/windowless behavior nor any deadline. The sequential native/sanitizer canonical commands may now proceed under these current bindings. First failed reports remain ignored local evidence; qualification documentation must retain the distinction.

## Provenance dependency correction review

Root reviewed the bounded-helper module split and changed CMake/canonical source-identity rows. Only builder support/dependency/provenance ownership changed; native source and runtime invocations are unchanged from the passing smoke. Both builder files fit the original65536-byte source limit, fixture products are unchanged, and complete compile/headless checks are recorded in14-PROVENANCE-FIX.md. Current bindings now include the complete builder/tracer source closure. Reuse the fresh passing host smoke; a bounded native canonical retest may proceed after archiving only diagnosed stale generated waiting PNGs, followed by sanitizer if native passes. No deadline or historical diagnostic allowance changed.

## Deterministic archive correction review

The next canonical attempt ran installed runtime/control coverage successfully, but four validators rejected exact package identity: Apple install-time ranlib changed only the archive index timestamp. Root added Apple-only `ranlib -D` after core archive build and after the standard install-time indexing, retaining exact byte comparison. The local installed tool documents-D as reproducible zero archive mtime. Actual AppKit-OFF core build/install under an isolated temporary prefix now has identical build/installed SHA256; repeated-D indexing preserves the digest. CMake runtime launch paths are unchanged; native source/invocations and all limits remain those of the passed background smoke. This source binding is renewed; native canonical retest then sanitizer remain permitted under unchanged limits.

## Measured duplicate-positive consolidation review

The first sanitizer run reached the unchanged58-second ceiling after29 tests, with a separately diagnosed stale waiting-PNG closure failure now archived in its own output mode. Measured direct graphics positive5.50 seconds duplicated the wrapper positive (wrapper total7.38 seconds). Root inspected the wrapper: it invokes the same C assertion binary with the same fixture plus capture output and validates all49 states, full-frame partitions, lifecycle, input and failure controls. Removed only the duplicate direct CTest registration and required name; binary/fixture/Debug wrapper and installed Release/sanitizer observations remain. No timeout, test oracle, child workload or distinct mode was weakened. Current native dry run has31 tests; wrapper and offline required-set rejection tests passed in the inspected fixture-free selection. Host source and runtime invocation remain unchanged from passed smoke; bindings renewed for the final canonical pair.

## UI status correction and shell assertions preflight

Independent audit found a genuine stale ready status and an apparent raster-only preview. Root decoded original and corrected PNG bytes independently: both original initial/win files have identical top198 rows and controls rows800–1019, with20999 opaque white shell pixels. The raster-only preview finding is contradicted by actual file bytes; it does not establish missing content. The existing production cacheDisplay capture method is retained. Background frame installation now sets a factual ready status unless faulted; interactive status is unchanged. All seven shell labels must additionally contribute visible bitmap ink and ready status is asserted. Native schema3 requires shell_pass; validators/offline inputs align and oldschema2 cannot pass. Source review preserves Prohibited/empty own windows/zero-event metrics and all deadlines/copy caps. Both targets compile and inventory/offline controls pass. Bindings renewed for a bounded smoke before any canonical retest.

The current schema3 bounded smoke passed in2.619959 seconds with12 raw/state/bitmap/shell observations, all existing controls and zero own unsafe events. Canonical requalification follows source review; prior schema2 canonical results are historical after this source delta.

## Persisted PNG validation correction review

Root reviewed the new parent-side bounded PNG chunk/CRC/IHDR/dimension/IEND and exact streaming-zlib checks plus valid synthetic baseline/corruption controls. All previous owner/invocation/package checks, file/image/deadline bounds and actual native source/invocations remain unchanged. The source binding is renewed for both parent validator files; reuse the actual schema3 passing smoke. Offline test inputs now use a quiet build-owned temporary parent after measured shared-TMPDIR ancestor metadata churn, while protected-reader comparisons stay intact. Final native/sanitizer commands may now run sequentially under their existing58-second limits.

## Integration comment clarification preflight

Independent integration audit traced all3 phase boundaries and5 flows with no broken runtime connections, but noted comments naming only profile3 in the shared SMPC path. Root changed only those comments to name profiles3/4 explicitly. Removing C block comments leaves both changed files byte-identical to their prior versions; all native activation/window/invocation paths and limits are unchanged. Source bindings are renewed, now including the public header. Existing schema3 smoke remains behavioral evidence; a final canonical pair rebinds the changed public installed header bytes and current source identities before archive.
