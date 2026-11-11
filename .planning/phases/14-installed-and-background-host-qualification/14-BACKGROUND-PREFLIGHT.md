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
  "src/host/macos/appkit_host.m": "94046005b232bb8f67a669c85d0c32394c411cad68af2c6b84c8274c4f762f04",
  "src/host/macos/main.m": "fcfc35b7438c4888ebe7de69fbeb8cde8a0add42390fda3003bc6067f7056636",
  "tests/appkit_background_smoke.m": "216735e903f393792f29fc6f82481ad02437174fa18b8e14a81e51f5ae7aae0a",
  "tests/appkit_host_integration.m": "78539d509334cafb2df74c756823a9ec6f2f3856fde259f84afd795fd4d8550c",
  "tests/appkit_host_runner.py": "fc4a9474687112cb5e7db1e3fd0cc95bd715f48d27af8129abe16b47178056ca",
  "tests/installed/CMakeLists.txt": "909e02ee453133ba85ccf1d9ac8f703faf36ce5c729e30f4db34b036d77c752b",
  "tests/installed_consumer.py": "11858c629f41b3f98e3813835110792970545f520479b3870ad384be3173e5c0",
  "tests/interaction_record.py": "02d8e5948528d4d530e38d512a62f4eb278296cb97f9b17686d7d4977a31e142",
  "scripts/check.py": "445566a9a0bd308fb33553aa92f30422f1b9f8deea9244c69284bd3aa3866e23",
  "scripts/check.sh": "7ff4b30c9b702bc22696aa77faf6f49880c0366fd5db3a36c9a3a4e41a62f848",
  "CMakeLists.txt": "5e4e9ff2886d3282f489013fd4c2539a7a1d4bf8af1d8bc2b5172aa8726d6ad7"
}
```

## Policy-state correction review

The first smoke failed before launch because `setActivationPolicy` returned NO; actual policy was unrecorded. Apple documents a policy-switch return, while `activationPolicy` exposes the actual postcondition ([primary API](https://developer.apple.com/documentation/appkit/nsapplication/setactivationpolicy(_:).md)). Root corrected the smoke to record before/request-return/after and require actual Prohibited before any launch; its existing inactive/windowless checks still apply. Production main also requires actual requested policy. This does not infer why NO occurred or relax policy. Both targets rebuilt successfully. The affected source binding above is renewed; one bounded diagnostic smoke may observe the actual postcondition, with no native/installed continuation unless all acceptance passes.
