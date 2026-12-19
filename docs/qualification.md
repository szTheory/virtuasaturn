# Diagnostic qualification

## Installed package consumer

The original [standalone C17 consumer](../tests/installed/consumer.c) embeds
all instruction words, literals, schedules and authored sector bytes. Its
[CMake project](../tests/installed/CMakeLists.txt) needs only the installed
public header and static archive. The [host harness](../tests/installed_consumer.py)
copies those two consumer files, installs the already-built core, moves the
prefix, then configures, builds and runs outside the source and core build
roots. The old prefix is absent; config lookup has `NO_DEFAULT_PATH` and
package registries are disabled. Actual imported paths and compile/link inputs
are checked. Compiler/system headers remain ordinary toolchain inputs.

The consumer is project-authored source, not a copied game or firmware binary.
Its direct words transcribe the original [listing](../tests/fixtures/sh2-diagnostic/program.s)
and its shared words transcribe the original [shared listing](../tests/fixtures/shared-interaction/program.s).
Independent expected words and instruction rationale are recorded in the
[direct manifest](../tests/fixtures/sh2-diagnostic/manifest.json) and
[shared manifest](../tests/fixtures/shared-interaction/manifest.json).
Those records cite the [Renesas SH software manual](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual?r=1054696),
[Sega SCU manual](https://antime.kapsi.fi/sega/files/ST-097-R5-072694.pdf)
and [Sega developer FAQ](https://docs.exodusemulator.com/Archives/SSDDV25/segahtml/faq/prog/p07_10.htm).
The byte recipe is big-endian 16-bit instruction words and 32-bit literals;
the shared image places master at 0, slave at 64, literals at 128. No encoder,
fixture, private header or checkout file is needed by the copied executable.
Sector bytes use `(i*3+0x5a)&255`, with independent first/last-byte expectations.
The recipe uses the existing C17 compiler/CMake toolchain, without downloads.
Local authored-test execution is authorized. Original project-authored source
and generated images are licensed under Apache-2.0 (see LICENSE and NOTICE); an
output hash grants no rights.

Direct completion requires five words `128, 0xffffffff, 0, 127, 128` at
64..80, 19 instruction attempts/ticks and a waiting stop. Shared completion
requires `7, 0x7fff, 0xffff8001, 5, 7` at 512..528, both CPUs waiting,
20 timestamps, 27 attempts and one transfer. Input events are `{0,1},{12,5}`;
the timestamp-3 transfer copies four actual guest-produced bytes from WorkRAM-H
`0x06000000` to VDP1 VRAM `0x05c00000`. Chunked and whole advances agree.
These are literal semantic expectations, not observations fed back as an oracle.

Installed checks cover copied image/input/media ownership, peer continuation,
reset/load/destruction isolation, bounded advance/sentinel refusal, authored
request/supply/read, rejected candidates, range/layout/overflow/data refusals,
reset/load mount retention, stale pending/ready work after reset/load/eject/
replacement, and all four unsupported backup/snapshot operations with pointer
precedence and unchanged storage. Private counter exhaustion remains in
[the internal overflow test](../tests/execution_overflow.c), not public consumer
coverage. The exhaustive local [media](../tests/media_contract.c) and
[persistence](../tests/persistence_contract.c) cases remain canonical checks.

The harness separately hides actual config, archive and header files and
requires fresh external configure/build failure, then restores and reruns the
correct executable. `--wrong-expectation` executes the unchanged real direct
guest and changes one expected byte; it must report a recognized mismatch and
exit nonzero even with `NDEBUG`. Missing/failed child and actual private-output
controls exercise bounded collection and omission. A sanitizer archive exports
its runtime link requirement through `VirtuaSaturn::virtuasaturn`; the consumer
has no compensating link flags. The native interface stays sanitizer-free.

Reports are build-local `build/{native,sanitize}/installed-consumer.json`.
Schema 1 records artifact/source SHA-256, mode, isolation, semantic/control
verdicts and stage durations. Raw streams are omitted, with retained-byte
counts/hashes and truncation flags. Each command has at most ten seconds, the
harness has forty seconds, and CTest permits forty-five seconds. Owned temporary
directories are cleaned up and collected process groups are terminated/reaped.

## Observed host and result identities

Observed on 2026-11-10. These are local measurements, not a support matrix
inferred from C portability.

| Host / architecture | Compiler | Generator | Configuration | Observed result |
|---|---|---|---|---|
| Darwin 25.6.0 / arm64 | AppleClang 21.0.0.21000101 | Unix Makefiles | C17 Debug core, Release/NDEBUG external consumer | Native canonical and installed proof passed |
| Darwin 25.6.0 / arm64 | AppleClang 21.0.0.21000101 | Unix Makefiles | Same core with ASan/UBSan, exported runtime link options | Full canonical and installed proof passed |
| Other macOS versions/architectures; Linux, Windows, other hosts | Other Clang/GCC/MSVC versions | Any | Any | Untested |
| Darwin / arm64 or any host | Any | Ninja, Xcode, other generators | Any | Untested |

CMake and CTest 4.4.3, Python 3.14.4 were observed through actual version
commands; compiler identity comes from generated CMake compiler metadata.
Both core and every fresh external configure explicitly select `Unix Makefiles`;
each report records the actual generator from its CMake cache. Required compile
commands and Makefile link-command probes fail closed if absent. A conflicting
existing core cache returns a typed `generator_conflict` without deleting it.
Ninja, Xcode and other generators are untested; qualifying a different generator
requires equivalent actual compile/link-input evidence rather than skipping probes.
The core uses libc only. Python is host orchestration, not a core runtime
dependency. The consumer target adds no project sanitizer compile flags;
ambient compiler/toolchain flags were not retained or qualified. In sanitizer
mode, the core is instrumented and its imported target supplies the final-link
runtime.

Reproduce with `./scripts/check.sh` and `./scripts/check.sh --sanitize`.
Each invocation runs one configure, one core build and one CTest, with a
60-second overall bound including finite process-group cleanup. The installed
test reuses that built core; it performs no extra core configure/build. The
check requires each original named test plus the installed test once, and
rejects failed, skipped, absent or unexpected tests. Collection/launch/timeout
failures return nonzero and retain partial normalized evidence.

Invocation note (v1.4): on macOS a command without a mode flag is now refused.
`--headless` is the non-canonical developer check and `--native` is the
canonical check; it needs current native authority.

The build-local `check-evidence.json` binds each individual CTest outcome and
stage duration to source/fixture hashes, actual core/headless hashes, the CTest
result hash and `installed-consumer.json` hash. The latter binds the actual
relocated archive/header and copied consumer source/CMake/executable. Reports
overwrite only that mode's previous local observation. They contain no raw
streams, private paths or exception text. SHA-256 covers retained stream bytes,
which are a capped prefix on truncation; a digest is identity, not correctness
or rights. Raw CTest XML/logs remain local and are not shareable evidence.

Current source SHA-256:

| File | SHA-256 |
|---|---|
| [core implementation](../src/core.c) | `2bedbf7eb2f5844584616f664b73579125c569a070d6e3205c4d4d86a7bc0ac5` |
| [public header](../include/virtuasaturn/core.h) | `c9cc284ee6ac7496cdb03214157a391d380876b4cf671f5434a0cad255cd1eb4` |
| [headless runner](../src/headless.c) | `3100a7906e2e35d6d91e7a5ecbbe52fccf4477433e785ec5ffc8d241275fb870` |
| [consumer source](../tests/installed/consumer.c) | `2c391da7ddac5bfb2efce241f5cf66652d245b32b566815c25a7bf34e345bbfe` |
| [consumer CMake](../tests/installed/CMakeLists.txt) | `eb956a9b43931599676413b864dc86295b2837e341acf17be864f115faa3a2b7` |

Observed artifact identities (fresh consumer binaries include build-specific
metadata; these hashes identify this run, not a promise of reproducible binaries):

| Artifact | Native SHA-256 | Sanitizer SHA-256 |
|---|---|---|
| Built core archive | `089030c34346ff64267d4fb6a054ba10107004e449e35ae372413cb8b9a3be92` | `1c90b8d9cd031b7e8c8ca59789e21e923c08a54a205405416c3b833bbd3f36bd` |
| Installed archive | `f2de5db130a8490e0277eb1fca366e9e09c622b86bef0b5842b1be52db112438` | `f43bb4dbd2e41f7577746b696ba7e6e4a753fbea482d2da6e234fd8388dcb905` |
| External executable | `b99061dc4ab291e1c1ae26bf495e611f817bf3c39d1496f205db890f1e5fbce6` | `d8528eaf5c4a00f19caa5240157de161f96fa8fe3faea7e81fdb7c6c2bf55308` |
| Installed JSON | `5057c1d5b33bc34bb98849477218bc957322b209b7c748b1e508a2ef23984a09` | `ecfb3b6cc6ea60192e5938963c64838f581c860795600ac8e0fc6b6577ba88d6` |

The generated macOS install script runs `ranlib` on the installed copy, so
built and installed archive bytes need not match. Both actual identities are
reported rather than silently equated. The public header matches the source
header identity in both modes.

## Measured local critical path

| Stage | Native seconds | Sanitizer seconds |
|---|---:|---:|
| Configure | 0.482 | 0.434 |
| Existing core/runner/tests build | 0.337 | 0.341 |
| CTest (includes installed consumer) | 5.110 | 9.061 |
| Whole canonical invocation | 5.957 | 9.859 |
| Installed test subtotal, already inside CTest | 1.990 | 2.479 |
| Install within subtotal | 0.027 | 0.026 |
| External configure within subtotal | 0.356 | 0.301 |
| External build within subtotal | 0.204 | 0.179 |
| First external execution within subtotal | 0.282 | 0.365 |

These warm-build measurements describe developer check cost, never emulator
performance or guest timing. The remaining installed time includes three fresh
failure-control builds/configures, restoration executions and process-policy
controls; these cover distinct failure paths. The wrapper records all such
substage times without adding nested time twice. CTest dominates the measured
path; core compilation is not duplicated. There is no evidence here supporting
a cache, extra dependency, concurrency, hosted job or reduced coverage.

## Requirement-by-requirement evidence

Every row below uses fresh native/sanitizer regression evidence. Historical
semantic and source review remains distinct from execution. These links survive
planning-directory archival. “Change trigger” means evidence must be revisited,
not that a missing capability is accepted as implemented.

| Requirement | Concrete evidence and observed scope | Unobserved limit / change trigger |
|---|---|---|
| PROF-01 | [profile_contract.c](../tests/profile_contract.c) checks each declared machine/revision/area/timing/boot/media/peripheral field; [API contract](api-contract.md) | Hardware fields remain unqualified; revisit with any profile change |
| PROF-02 | Same profile checks, [headless runner](../src/headless.c) and installed direct capability checks | Only diagnostic injection; revisit any firmware/IPL/disc route |
| EVID-01 | [direct manifest](../tests/fixtures/sh2-diagnostic/manifest.json), [shared manifest](../tests/fixtures/shared-interaction/manifest.json), checked fixture identities and original listing rationale | Local authored execution only; new inputs need provenance/rights/independent oracles |
| API-01 | [public header](../include/virtuasaturn/core.h), [API contract](api-contract.md), lifecycle/execution/shared/media/persistence tests | Source API, no stable ABI; new operations/storage preconditions require review |
| FIT-01 | [field-by-field fit report](libfuturo-fit.md) with refreshed native evidence | All current LibFuturo fields unknown; source/revision plus real mapping required |
| BUILD-01 | [canonical command](../scripts/check.sh), [bounded implementation](../scripts/check.py), observed host table and mode-specific result files | Only observed host/tool tuple; rerun and qualify a new tuple |
| CORE-01 | [lifecycle](../tests/lifecycle_smoke.c), [execution](../tests/execution_contract.c), [shared](../tests/shared_machine_contract.c), [installed](../tests/installed/consumer.c) peers; [core source](../src/core.c) host-I/O review | Live serialized pointers required; no isolation from hostile in-process callers |
| CORE-02 | [execution contract](../tests/execution_contract.c), [overflow](../tests/execution_overflow.c), [shared scheduler tests](../tests/shared_machine_contract.c), installed bounds | Synthetic units only; clock/scheduler/counter-policy changes require new evidence |
| CORE-03 | [direct source/oracle](../tests/fixtures/sh2-diagnostic/README.md), [execution tests](../tests/execution_contract.c), runner and installed guest stores | Narrow ISA/memory subset; new instruction/fault behavior requires independent oracle |
| CORE-04 | [shared source/oracle](../tests/fixtures/shared-interaction/README.md), [causal and ISA tests](../tests/shared_machine_contract.c), installed 20/27/1 predicate | One modeled transfer, no SCU MMIO/arbitration or hardware validation |
| INPUT-01 | [shared causal tests](../tests/shared_machine_contract.c), [interaction harness](../tests/interaction_record.py), copied installed schedule | Logical latch only; SMPC/physical input changes require protocol evidence |
| MEDIA-01 | [media copy tests](../tests/media_contract.c), installed metadata/byte ownership and request/supply/read | Native authored blocks only; guest CD/track parser needs a separate boundary/profile |
| MEDIA-02 | Same local malformed/range/overflow/refusal peers; installed sentinel/candidate/data cases | Public pointer validity remains required; new format or bounds need adversarial evidence |
| MEDIA-03 | Same reset/load/eject/replace and stale-ticket checks; installed lifecycle loop | No physical drive or guest CD behavior; new lifecycle semantics invalidate this evidence |
| SAVE-01 | [persistence tests](../tests/persistence_contract.c), installed four typed refusals and continuation, [API contract](api-contract.md) | No durable bytes or snapshot format; positive persistence needs identity/transaction tests |
| OUT-01 | [output capability tests](../tests/profile_contract.c), direct installed query, runner unavailable descriptors | No raw video/audio; any output needs geometry/cadence/content evidence |
| RUN-01 | [headless runner](../src/headless.c), [direct harness](../tests/headless_record.py), [shared harness](../tests/interaction_record.py) execute real guest paths | No implemented raw A/V artifacts to emit; revisit new profile/output |
| RUN-02 | Shared harness three fresh runs and deterministic comparisons; installed chunk/whole equality | Repeatability is not hardware accuracy; recheck changed schedules/results/raw outputs |
| RUN-03 | Both runner harnesses' real wrong/missing/malformed/deadline/guest/crash/harness controls; required-skip/absent fail; installed missing-artifact controls | No unavailable physical boot path was tested; extend classification with new boundary |
| RUN-04 | Runner schema/build/profile/time/provenance fields, fixture manifests, capped privacy-safe host records | New fields/sources require source/rights/privacy review; raw local logs are not publishable |
| PKG-01 | [export/config](../cmake/VirtuaSaturnConfig.cmake.in), [standalone CMake](../tests/installed/CMakeLists.txt), [relocation harness](../tests/installed_consumer.py) checks actual inputs and old-prefix absence | Local static source API only; new platform/layout/generator/package type must be run |
| PKG-02 | [installed consumer](../tests/installed/consumer.c) literal direct/shared predicates, peers, bounded advance, media/persistence/refusals | No private overflow setter or hardware evidence; extend for new public behavior |
| QUAL-01 | Canonical native/ASan/UBSan full-suite records, per-test outcomes, actual tool/host table above | All unrun host/compiler tuples remain untested; rerun after relevant source/tool changes |
| QUAL-02 | This report's scope/map/identities/timings and conditional route/authority review | No playability, release or legal clearance; revisit at a real next-milestone decision |

## Historical review reconciliation

The preceding phase reports are historical observations, not automatically
current fingerprints. Comparing their covered source/test sets against the
final checkout shows the core, public header, API contract and original tests
unchanged since the media-phase closeout. The shared runner/listing/encoder/
manifest and its harness are unchanged since shared-phase closeout. Earlier
lifecycle/execution covered digests necessarily differ after later core/API
extensions; shared-phase core/header/API/overflow coverage likewise changed
with media. Those old aggregate digests are not asserted to match today.

Fresh final JSON records fingerprint the actual current implementation, public
header, runner, original tests/fixtures and new package/consumer/wrapper. All
original named tests ran again in both modes. New package/build/prose changes
receive scoped review; unchanged earlier semantic review is retained with its
limits, rather than rerunning completed plans or calling their old reports
fresh. The final current-state verifier must reconcile the full requirement
set against these final identities and report any unresolved gap plainly.

The Phase 6 tracer source/listing/map and provenance review is recorded below.
An independent implementation/security review and phase-level goal verification
remain pending the orchestrator; neither is represented as completed here.

## Profile and accuracy limits

| Dimension | Direct diagnostic | Shared-machine diagnostic |
|---|---|---|
| Machine | Bounded single SH-2 context / 4096-byte diagnostic memory | Two SH-2 contexts, same decoder, bounded diagnostic/WorkRAM-H/VDP1 VRAM/pad windows |
| Revision | Unqualified | Unqualified |
| Area/firmware behavior | Unqualified | Unqualified |
| Video timing (independent of area) | Unqualified | Unqualified |
| Boot route | Copied diagnostic injection; no retail IPL, firmware or disc boot | Same |
| Media | Unsupported | Native copied authored sectors; no guest CD device |
| Peripheral | Unqualified | Diagnostic logical pad latch; physical peripherals unqualified |
| Guest accounting | One synthetic tick per attempted instruction | Input, SCU, master, slave per synthetic timestamp; separate attempt/transfer counts |
| Raw A/V | Unavailable, zero unknown metadata | Unavailable, zero unknown metadata; VRAM bytes are not frames |

`SLEEP` is waiting-only and advances PC under the current diagnostic policy.
Interrupt-resume work must revisit its PC semantics and evidence before a new
claim. There is no full SCU MMIO, arbitration, interrupt controller, SMPC,
firmware/retail/disc boot, VDP rendering, sound CPU/SCSP/audio, durable backup or
snapshot implementation. Other hosts, hardware timing/accuracy and playable
software remain unqualified. Matching words/hashes or another emulator's result
do not establish independent hardware truth. No human UAT is invented for
missing rights, platform or hardware evidence.

## Phase 6 direct-load tracer evidence

Plan 06-03 adds the `--tracer` process mode and no exported C symbol. The
declaration-to-definition-to-test map is in the [API contract](api-contract.md);
the [fixture README](../tests/fixtures/sh2-tracer/README.md) and
[manifest](../tests/fixtures/sh2-tracer/manifest.json) hold the source, map,
toolchain, oracle and rights details.

Source review traced the final listing's 94-attempt path and its signed
comparison/branch outcomes against the Renesas manual. The build map places the
296-byte image at `0x06004000..0x06004128`, separates the result range from the
reserved 64 KiB stack, and passes the linker assertions. These are source and
build observations, distinct from runtime results and not hardware evidence.

Fresh native and ASan/UBSan canonical checks each ran 16 required tests with no
failure or skip. The local ignored reports are `build/native/check-evidence.json`
(SHA-256 `5baf819e4cbd23bb5daaf2b6fef504f05fc6698903fb09848dfef35a4dcf1d79`)
and `build/sanitize/check-evidence.json` (SHA-256
`ec940d4682bddf80352e6fadabd86e65831ccbc78881b4503456b24c0c29df4e`); each
records the raw image, ELF, map, listing, build evidence and source identities.
The tracer passed with chunks 1, 8 and 94, producing the 14 literal words and
94 synthetic dispatches before waiting. Wrong expectations, an actual unknown
opcode, short budget, invalid images/arguments and bounded process failures
were classified as nonpassing, with valid recovery runs afterward.

Local development and verification are owner-authorized, and original
project-authored source and generated images are licensed under Apache-2.0. No
protected content,
hardware execution, clock/timing, normal boot, playability or release claim is
covered here. The orchestrator's independent implementation/security review
and phase-level goal verification are pending.

## Conditional next playable-route research

These are research alternatives, not adopted content, dependencies, profiles
or licenses. No candidate was downloaded, built or copied for this phase.
Facts below reuse inspected primary research; they are not claims of a local
candidate audit.

| Candidate | Primary source observation | Remaining rights/boot and implementation needs |
|---|---|---|
| Existing Jo Engine FPS sample | [Official engine site](https://www.jo-engine.org/) describes a C engine, sample CD-image/emulator workflow and procedural FPS demo. [Reviewed release v2026.2](https://github.com/johannes-fetz/joengine/releases/tag/v2026.2), commit `5e99944`, dated 2026-11-07; sample source itself was not pinned to that tag. | Engine MIT label does not clear each sample/asset, bundled SGL/SDK/toolchain, IP.BIN, BIOS or generated image. Pin exact sample/components and establish authorized or firmware-free boot. Determine CPU subset, linker RAM/stack, CD devices, SMPC/input, VDP1/VDP2 and A/V requirements from actual code/map. |
| Original game with Jo Engine or Yaul | Jo sources above; [Yaul repository](https://github.com/yaul-org/libyaul) describes a C development kit with MIT metadata and examples/toolchain. Inspected [README under master](https://github.com/yaul-org/libyaul/blob/master/README.md); repository page showed develop, no commit pinned. | Original game/assets reduce content uncertainty, not complete engine/submodule/SDK/toolchain/IP.BIN/generated-content or project-license obligations. Review each component and boot prerequisite, then measure exact CPU/memory/device/SMPC/input/rendering/A-V needs. A silent 2D game is a conditional scope option, not a selected product. |
| Wholly original program/tool route | Current authored diagnostics establish only the local injected subset; no inspected primary source establishes a complete playable boot recipe here. | Author all program/assets while auditing compiler/runtime/linker/boot material and generated-content rights. Firmware-free or permitted boot remains unknown. Must implement required CPU/memory/device/input/rendering and any audio path; greater control also means more tooling/boot engineering. |

Recommendation for the next milestone's research: audit the exact Jo sample
source/boot route first because a documented sample/CD-image workflow exists;
retain original Jo/Yaul or wholly original routes if component rights or boot
cannot be established. This is a conditional research priority. A pinned
component/assets/toolchain rights inventory, lawful boot route and measured
machine requirements must precede implementation/adoption. Public repository
visibility and an engine license are not complete binary redistribution grants.

Publication, visibility, software version, package version
file, tag/release, hosted/public CI, protected content/SDK downloads and physical
hardware remain owner-held stops. Starting a new milestone is outside this
local qualification. Current LibFuturo public source/revision is unknown and
adoption blocked; native package success changes none of that.

## Phase 7 guest-configured raw-frame evidence

This additive observation covers the profile-3 NBG0 software path. The
[API contract](api-contract.md#guest-configured-raw-frames) defines its copied
format, admission and synthetic publication; the [fixture manifest](../tests/fixtures/vdp2-frame/manifest.json)
holds the original 308-byte guest's local-use provenance, offline recipe,
identities and independent literals. The [source disposition](../.planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-ADVERSARIAL.md)
records exact register facts and corrections from primary manual sections.
Manual review of the cycle-pattern section does not support the chosen tuple
for this format; the [Phase 19 recheck](#vdp2-cycle-pattern-recheck) records
why, and the tuple does not qualify the implementation against console hardware.

Fresh `./scripts/check.sh` and `./scripts/check.sh --sanitize` passed after the
installed consumer changes. Native configure/build/CTest took
0.347/0.447/6.370 seconds; ASan/UBSan took 0.364/0.443/13.569 seconds.
The installed subtest took 2.290 and 3.661 seconds respectively. These are local
correctness-run durations on the existing macOS arm64 environment, not frame
rate or comparative performance measurements. Generated evidence remains in
`build/{native,sanitize}/check-evidence.json` and `installed-consumer.json`.
Both canonical registration gates required all named tests; no required check
was skipped. Passed observations are reused through prose-only changes.

| Requirement | Actual observation | Evidence boundary |
|---|---|---|
| VIDEO-02 | `vdp2_frame_contract` and the relocated `installed_consumer` execute the original guest through public load/advance/copy operations and check literal guest-written colors. | Guest-configured software output, without favorable host device writes; no hardware accuracy claim. |
| VIDEO-03 | Public and installed contracts check copied dimensions/stride/identity, reset/reload, rejected-load preservation, short/null/overlapping output sentinels and repeated reads. | Caller-owned transactional output; no borrowed core memory or host presentation qualification. |
| VIDEO-04 | The installed consumer checks every visible word, including next row and last visible pixel; fixed source literals reject crop leakage. Fresh instances match at 659456 attempts/frame 644 across 4096 and uneven chunks; original guest variants observe blank and unsupported output. Public tests additionally observe exact boundary transitions, aliases, device-width/value refusals and RAM-only fetch. | Independent literal expectations and deterministic cumulative policy; no Saturn cadence or hardware truth. |

The package is installed once, relocated, and linked by a copied public-only
Release C consumer outside source/build roots, retaining actual compile/link
input inspection. Wrong video literals and the separate legacy diagnostic
expectation each fail. Missing, truncated, oversized and malformed fixture
controls produce input failures; fixture input reads stop at 65537 bytes and
the admitted image identity is checked before copying. Calls are at most 4096
attempts and bounded below the two-million-attempt ceiling. Existing missing
header/archive/config, child failure/launch and privacy controls retain their
meanings, along with direct/shared/media/persistence observations. A digest
establishes fixture identity only; independent pixel checks establish the
specific software result.

No frontend is introduced (`hasFrontendEvidence=false`, `block=false`); AppKit
is Phase 9. This evidence does not qualify firmware/retail/disc boot, broader
VDP2/VDP1, audio, controller/game/AppKit behavior, final playable-route
portability, physical delivery or hardware timing. Original project-authored
content is Apache-2.0 licensed and grants no rights in third-party content.
Protected assets, owner hardware/files, third-party licensing, visibility, first
publication, hosted CI and release remain owner-held stops. Independent phase
review and goal verification follow this plan; no owner action is needed for the
local raw API route.

## Phase 8 delta: guest-visible logical digital pad

The [API delta](api-contract.md#phase-8-additive-contract-profile-3-smpc-digital-pad)
defines the exact admitted transaction and synthetic timing. The
[original SMPC fixture manifest](../tests/fixtures/smpc-pad/manifest.json)
records authorship/local-use limits, public primary references, tool/source
identities, build recipe and independent expectations. Its 440-byte image is
assembled twice using the existing pinned offline GNU tools, with matching
ELF/raw identities, inspected layout/opcodes and real altered-oracle rejection
controls. No new dependency or protected content is introduced.

`smpc_contract` first observes an independent literal guest, then the original
source-built guest: all 13 single buttons, simultaneous/released reports,
semantic stores and entire raw frames. A press gives green at tick 1024,
persistent hold yellow at 4096, and release blue at 8192; no input gives black.
Fresh machines match memory and full frame payloads at the same checkpoints
under whole and uneven advances. Literal issue/completion boundaries observe
the issue snapshot surviving a completion-time input change. Bounded queue,
busy/MMIO, lifecycle, overflow and typed guest-fault probes check transactional
refusals; private seams are used only for inaccessible inter-instruction
device mutations. Primary causal observations use public operations and guest
loads/stores. Changed report/pixel expectations and absent input really exit
nonzero in the required test process wrapper.

The existing relocated installed public-only Release consumer additionally
executes a self-contained literal guest that repeatedly issues INTBACK,
reads SF/SR/OREG, stores report bytes and paints press/release pixels. Its
copied event schedule survives caller mutation and refused-batch sentinels.
Wrong report, wrong pixel and absent-input variants fail; the positive record
requires both `smpc` and `smpc_press_release`. Package isolation and prior
diagnostic/video/media/persistence controls retain their meanings. This early
installed observation adds no source-tree fixture dependency to its SMPC path.

Source semantic review is separate from measured software behavior. There is
no physical controller, Saturn timing/IRQ, firmware/disc boot, game or AppKit
qualification here. Those limits and the standing rights/publication stops
remain in force. Local automated evidence requires no owner UAT.

Final phase observations: `./scripts/check.sh` passed in 13.949 seconds and
`./scripts/check.sh --sanitize` passed in 34.068 seconds, requiring every
registered check to run successfully. Configure/build/CTest took
0.692/0.982/12.232 seconds native and 0.611/5.224/28.159 seconds sanitized.
The installed check took 4.997/6.597 seconds; the sanitized SMPC contract took
1.233 seconds. CTest dominates these local correctness runs. Reusing the
existing package installation and offline tools avoids duplicate setup; the
new failure variants stop immediately at their SMPC mismatch. No cache,
concurrency or dependency was added. Generated observations remain in
`build/{native,sanitize}/check-evidence.json` and `installed-consumer.json`;
prose-only follow-up reuses these passed observations.

## Original local game — Phase 9 public route

The [final original-game manifest](../tests/fixtures/original-game/manifest.json)
identifies the project-authored SH-2 source, shared linker, pinned offline GNU
tools, repeat-built image, component provenance, local-use authority and
independent expectation sources. Source/component inspection observes original
instructions and rectangle data, with no SDK, firmware, disc, font or other
asset input. This review is distinct from automated identity checks and does
not grant a public license or redistribution permission.

[The public consumer](../tests/original_game_contract.c) observes guest-owned
movement, token collection, progress, win and Start replay through logical
input, copied RAM and copied RGB555 frames. Its independently authored literal
schedule checks held/released/opposing/simultaneous buttons, wrong/duplicate
collection, both bounds, terminal behavior and replay. Fresh whole/uneven
advances agree on all eight semantic words and full raw frame payload/identity
at the initial state and every checkpoint; restart restores the initial raster
while core time continues. Only exact profile-3 `TST #imm8,R0` was added, with
literal opcode/T/R0 checks and unchanged earlier-profile refusal checks.

The [bounded process wrapper](../tests/original_game_record.py) retains actual
wrong-RAM/pixel, withheld-input, missing/truncated/malformed-frame, unsupported
profile, guest-fault, launch, timeout, signal-crash and cleanup-refusal results.
The timeout child includes a reaped descendant. Cleanup refusal injects failure
at the existing helper's signal syscall seam while collecting a real child;
it does not fabricate a process result. Records contain relative content/build
identities and finite guest/event checkpoints in
`build/{native,sanitize}/original-game-evidence.json`.

Final canonical native and ASan/UBSan runs passed in 15.212/37.076 seconds;
configure/build/CTest took 0.618/1.598/12.956 and 0.875/1.563/34.578 seconds.
The game aggregate took 2.869/8.595 seconds. An earlier sanitized game child
exceeded its eight-second bound; guest work was reduced by clearing/drawing
adjacent pixels with long stores and retaining unchanged lane tiles. The final
fixed schedule starts at 393216 synthetic ticks and uses 49 intervals of 32768,
with each advance capped at 4096. The same assertions and process controls run
under the unchanged 15-second aggregate and 58-second canonical limits. No
duplicate build, cache or new dependency was added.

These observations establish this local software route. AppKit responder/view
qualification and relocated original-game installation follow separately.
Physical controls/scanout, Saturn timing, normal firmware/CD boot and
publication remain unobserved or unresolved. No owner UAT is
needed for the software behavior observed here.

### Phase 9 native AppKit delta

The [native public consumer](../src/host/macos/appkit_host.m) presents the
original image identified by the [final game manifest](../tests/fixtures/original-game/manifest.json).
Its production window/responder maps Left/Right/Space/Return to logical
Left/Right/A/Start, admits changed held state at the next cumulative guest
boundary, and presents only a validated, caller-owned RGB555 frame copy.
The default finite timer budget is 65536 synthetic ticks in requests of at
most 4096; its 1/60-second interval is host policy, not Saturn timing.

[Actual native automation](../tests/appkit_host_integration.m) posts NSEvents
through NSApplication and the production NSWindow/responder, exercises real
NSTimers, and captures the same production NSView. Independently authored
semantic/raw/capture pixels observe initial state, wrong/duplicate collection,
movement bounds, held/repeated/released/opposing input, both wins and Start
replay. All eight semantic words and full raw frame bytes/identity agree at
50 equal-time checkpoints under 1/60 versus 1/120 timers, every-callback versus
every-third-callback rendering, regular versus uneven bounded requests, and
different window sizes. Capture colors allow four 8-bit channel levels for
AppKit color conversion; raw guest pixels compare exactly. Actual 2× backing
captures cover 480×400, 800×560 and 1280×960 content sizes. Native label bounds,
raster separation/aspect, focus loss, held-input reload, fault dispatch disable,
fault reload recovery and idempotent timer/instance close are observed separately.

The [bounded wrapper](../tests/appkit_host_runner.py) retains six actual native
failure observations in one child: wrong semantics, wrong captured pixels,
withheld responder input, not-ready public frame, malformed frame metadata and
missing capture. Separate real children cover guest fault, absent executable,
malformed output, timeout with descendant reap, signal crash and cleanup syscall
refusal. Grouping compatible native controls removes repeated AppKit startup
without changing failure coverage. The production executable also launches with
an explicit image argument and exits after its normal window-close route.

Current-run records are `build/{native,sanitize}/appkit-evidence.json`, with
content/build identities, guest/event checkpoints, timer policies, capture
dimensions/backing scale and process results. Eight hashed production-view PNGs
per mode are under `appkit-captures/`. Canonical native and ASan/UBSan checks
passed in 16.675/31.505 seconds; native aggregates took 6.228/9.893 seconds under
the unchanged 15-second CTest and 58-second shared deadlines. No required
graphical evidence is skipped.

These are local software observations. The existing source/provenance record
and headless game record above remain authoritative for their respective topics.
Installed/relocated playable qualification belongs to Phase 10; independent
implementation/security/coverage/goal reviews and UI audit are separate evidence.
Physical keyboard delivery, monitor scanout, Saturn hardware timing and normal
firmware/CD boot remain unobserved. Third-party redistribution, publication
and release remain unresolved owner stops. No owner UAT is needed for the
software behavior automated here.

## Installed playable route — Phase 10 qualification delta

The final local observations below use the same original content identified by
the [game manifest](../tests/fixtures/original-game/manifest.json) and the same
[public API policy](api-contract.md). Neither record is redefined here. Scope is
macOS Darwin 25.6.0 arm64, AppleClang 21.0.0.21000101, CMake/CTest 4.4.3 and
Python 3.14.4: profile 3's direct-loaded master SH-2 subset, guest-configured
VDP2 NBG0 bitmap, logical digital pad through SMPC INTBACK, and silent output.
The prior diagnostic/media/refusal profiles retain their separate claims.

[The installed harness](../tests/installed_consumer.py) installs once, renames
the prefix, and builds one copied public-only project outside checkout/build
roots. Its exact 13-input closure totals 164046 bytes, below 65536 per input
and 196608 aggregate. Component/leaf no-follow descriptor admission rejects
symlinks, special files, changed metadata, short/growing inputs and oversized
payloads before publication; descriptor-based publication prevents destination
symlink escape. [Focused controls](../tests/installed_copy_contract.py) exercise
real owned files, FIFOs, symlinks and descriptor changes, plus actual report
absence/corruption, stale identity, wrong mode/instrumentation and required skips.

The [external CMake project](../tests/installed/CMakeLists.txt) builds the legacy
consumer, original public game, production app and native integration in
Release/NDEBUG against the relocated header/archive and system AppKit only.
The core remains the canonical Debug build. Actual compiler commands for every
copied C/Objective-C source, local include paths, each executable link command,
ARC/framework inputs and imported package paths are inspected. Sanitizer mode
requires ASan/UBSan and frame pointers on copied compilation, sanitizer linking,
instrumented core compile flags and sanitizer references in the installed
archive. Native mode requires their absence. Separate installed/built archive
identities retain the existing ranlib boundary; no second core is built.

One CTest fixture owns each complete copied public/native observation. The two
existing named game/native tests validate fresh setup-owned evidence rather
than repeat guest schedules. Canonical aggregation also requires a new invocation
identity, unchanged source/artifact/report/capture digests and all required
tests running without skips. Real missing/restored config, archive and header
probes remain; missing headers force fresh compilation of every copied
executable target. Missing copied production header/implementation and original
image/manifest fail, then the restored public project builds and diagnostic
semantics recover. Existing public/native wrong-result, input, frame, profile,
fault, launch, malformed-output, timeout/descendant-reap, crash and cleanup
controls retain their predicates.

The integration's [bounded dispatch-receipt repair](../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-NODE-REPAIR.md)
observes stable event fields through actual NSApplication `sendEvent:` followed
by superclass dispatch and the production responder. Fixed guest ceilings stay
in place until receipt; actual key acquisition and notification-driven focus
release are observed. All 100 native semantic/raw/capture observations, both
policies and the unchanged sampled-input assertion passed. Earlier failed
attempts and exhausted/explicitly renewed budgets remain recorded; the original
sampled-button failure's runtime cause is not independently proven.

### Frozen final observations

After the last source fix, `./scripts/check.sh` and
`./scripts/check.sh --sanitize` each ran once with authorized native GUI access.
Both passed all 21 required tests. Subsequent prose changes reuse this pair.
Each installed report retains exact copied-input, executable, installed
archive/header, command and wrapper identities; each native report retains the
eight production-view PNG lengths/digests under its mode's `appkit-captures/`.
Retained executable/header/archive bytes are under `installed-artifacts/`.
Current source digests and both modes' referenced reports/artifacts/captures
were reconciled successfully after these runs.

| Observation | Native seconds | ASan/UBSan seconds |
| --- | ---: | ---: |
| Canonical total | 28.630309 | 38.707046 |
| Configure / build / CTest | 0.380526 / 3.818141 / 24.404323 | 0.406984 / 1.330238 / 36.936531 |
| Installed setup | 16.589877 | 25.159117 |
| Copied public wrapper | 1.438715 | 4.623634 |
| Copied native wrapper | 5.525273 | 8.744088 |

CTest remains the critical path. One installation and one full public/native
observation per invocation avoid duplicate model runs; no cache, concurrency,
framework or dependency was added. These correctness-check durations are not
emulator performance benchmarks. The 58-second shared canonical, 40/45-second
installed, 11-second native success, 14-second wrapper, 15-second named tests
and 12-second child alarm limits are unchanged.

The following SHA-256 values retain the pre-review-fix observations under
`build/{native,sanitize}/`; generated files are local evidence, not distributed
content or a release artifact.

| File | Native SHA-256 | ASan/UBSan SHA-256 |
| --- | --- | --- |
| `check-evidence.json` | `85694a62431a586a3774f94dbec57419d21de3b166b7d501ee8d9066c9816c04` | `e4a8d9d9a6971042ca76d01ac155b9208cc63d89e972a96352882adb2b3a38a5` |
| `installed-consumer.json` | `8a0640e1a1ec1ea325abfe65cdf023f062dd64872215ea3531ae8162a3d0f63a` | `eb37316031e70d5dd72e0d6507d88af170cd71e75efd0c37032c845ad6c94ac4` |
| `original-game-evidence.json` | `fd57299e8a710da02d4b4fbb4229556587a5ec2c2484d67713a2a4c49a20afe0` | `33a640fee31705ea2de644194e45f1438d8e0bdaafdab1a01584950eb96cdaf8` |
| `appkit-evidence.json` | `089308514ca20f7831281092f632e33d5a065b6cb71f8f0e34f3fab31fa3984a` | `20d3936a048ab112e9156895da87f4f2f49c6b47d5b95fd3d9cbbd4327675176` |

### Active requirement map

“Final pair” means the post-review-fix pair recorded below, with source and ancillary identities in its canonical records. Independent review dispositions are linked below; current goal acceptance is recorded by the linked verification reports, not inferred from implementation checks.

| Requirement | Authoritative source / current observation | Independent disposition |
| --- | --- | --- |
| EVID-02 | [Game manifest](../tests/fixtures/original-game/manifest.json); final pair's original-game fixture identities | [P9] source/provenance review |
| PROF-03 | [API policy](api-contract.md); `profile_contract`, `output_capabilities` | [P6] |
| LOAD-01 | [API policy](api-contract.md); `direct_load_contract`, `direct_load_assembled` | [P6] |
| CORE-05 | [Core](../src/core.c); direct-load and original-game semantic records | [P6], [P9] |
| CORE-06 | [API policy](api-contract.md); execution/overflow and exact finite game work | [P6] |
| CORE-07 | [Canonical check](../scripts/check.py); final pair's unchanged diagnostic/shared/media/refusal tests | [P6]; [P10 code] |
| VIDEO-02 | [Core](../src/core.c); `vdp2_frame_contract`, copied guest/raw observations | [P7] |
| VIDEO-03 | [API policy](api-contract.md); public frame capacity/refusal and exact full-frame comparisons | [P7] |
| VIDEO-04 | [Video expectations](../tests/vdp2_frame_contract.c); required video/raw controls | [P7] |
| INPUT-02 | [SMPC contract](../tests/smpc_contract.c); guest-issued INTBACK press/release observations | [P8] |
| INPUT-03 | [API policy](api-contract.md); fresh whole/uneven instance and policy invariance | [P8], [P9] |
| INPUT-04 | [SMPC contract](../tests/smpc_contract.c); guest-driven state/pixels and withheld-input controls | [P8] |
| PLAY-02 | [Original game](../tests/fixtures/original-game/program.s); independent public/native semantic and raster observations | [P9] |
| PLAY-03 | [Public consumer](../tests/original_game_contract.c); both wins and Start replay | [P9] |
| HOST-02 | [Production host](../src/host/macos/appkit_host.m); actual app launch/close and captured production view | [P9 UI]; [P10 UI] |
| HOST-03 | [Native integration](../tests/appkit_host_integration.m); real input receipts, focus release, reset/fault/close | [P9 UI]; [P10 code] |
| HOST-04 | [Native wrapper](../tests/appkit_host_runner.py); 100 actual responder/view observations and eight PNGs per mode | [P9 UI]; [P10 UI] |
| HOST-05 | [Native integration](../tests/appkit_host_integration.m); two pacing/render/chunk policies agree | [P9]; [P10 code] |
| PKG-03 | [Installed harness](../tests/installed_consumer.py); relocated Release compiler/link/include closure | [P10 code], [P10 security] |
| PKG-04 | [Installed consumer](../tests/installed/consumer.c); semantic/refusal and real package disappearance/recovery | [P10 code], [P10 API] |
| RUN-05 | [Public wrapper](../tests/original_game_record.py); copied content/profile/build/event/work and independent raw/semantic records | [P9]; [P10 code] |
| RUN-06 | [Wrappers](../tests/appkit_host_runner.py), [copy controls](../tests/installed_copy_contract.py); actual required failures and skip/stale rejection | [P10 code], [P10 security] |
| QUAL-03 | [Canonical check](../scripts/check.py); final native/instrumented pair, single fixture ownership and measured stages | [P10 code], [P10 API] |
| QUAL-04 | This additive map and exact final pair; independent source review remains separate from automation | [P10 code], [P10 security], [P10 API], [P10 UI]; current [P10 goal] |

[P6]: ../.planning/milestones/v1.1-phases/06-direct-load-profile-and-sh-2-tracer/06-VERIFICATION.md
[P7]: ../.planning/milestones/v1.1-phases/07-guest-configured-vdp2-frames/07-VERIFICATION.md
[P8]: ../.planning/milestones/v1.1-phases/08-guest-visible-smpc-pad/08-VERIFICATION.md
[P9]: ../.planning/milestones/v1.1-phases/09-original-game-and-appkit-play/09-VERIFICATION.md
[P9 UI]: ../.planning/milestones/v1.1-phases/09-original-game-and-appkit-play/09-UI-REVIEW.md

Existing code/security dispositions are retained in each linked phase directory's
`REVIEW-DISPOSITION.md` and `SECURITY.md`; the Phase 6 coverage audit and inherited
Phase 9 UI contract/review remain scoped historical evidence. Parent must supply
the genuine Phase 10 implementation/security/API-coverage/UI/goal dispositions
and refresh stale earlier goal fingerprints against this unchanged final pair
before QUAL-04 acceptance and local milestone audit/closeout. No earlier report
is relabeled as a current independent review.

Manual source/component/rights reasoning remains the manifest's review record;
hashes and software tests establish only the observed identities and behavior.
Physical keyboard delivery, monitor scanout, Saturn hardware timing, normal
firmware/IPL/CD boot, broad host/device compatibility and LibFuturo fit remain
unqualified. Protected assets, owner files/hardware, third-party licensing, visibility,
publication, hosted CI, paid services and release retain their explicit owner
stops. No owner UAT or other user action is needed for the authorized local
software review and closeout.

### Final review disposition and stable evidence

The narrow package-metadata finding is fixed: the source identity map now includes the package configuration template, and actual installed Config/Targets snapshots are retained and validated with real mutation, removal and corruption controls. [Code review/fix](../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-REVIEW-FIX.md), [security](../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-SECURITY.md), [coverage](../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-VALIDATION.md), [API policy review](../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-API-COVERAGE.md) and [installed UI parity](../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-UI-REVIEW.md) preserve their distinct evidence.

The final post-fix native/sanitizer canonical pair passed in **21.639879/33.792124 seconds**, with all 21 required checks running and the same resource limits. Installed setup took 16.222475/22.317101 seconds; copied public wrappers took 1.500067/4.515163 seconds and copied native wrappers 5.472369/8.367485 seconds. This pair supersedes the pre-review-fix timings and digests above; those remain historical observations. The exact final ancillary report digests and metadata snapshot identities are in the linked fix report and canonical records, avoiding another duplicate identity table here.

| Final canonical record | SHA-256 |
|---|---|
| Native `build/native/check-evidence.json` | `b5eabbdc4c0199e1333fae2e10ecf44ad3b628f62969ea8d883e06178217ac5b` |
| ASan/UBSan `build/sanitize/check-evidence.json` | `9f9b27d13b5deb38111a744e4985a797f13a0d9a28fa5e553569318e2c0eb167` |

Current goal reports are refreshed through the real verification fingerprint/status owner against these stable source/report bytes. Earlier source/hardware analyses and measurements retain their historical scope. QUAL-04 acceptance depends on the actual current goal reports and milestone audit; this paragraph does not substitute for either. No further check run is needed for prose-only dispositions.

[P10 code]: ../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-REVIEW-DISPOSITION.md
[P10 security]: ../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-SECURITY.md
[P10 API]: ../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-API-COVERAGE.md
[P10 UI]: ../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-UI-REVIEW.md
[P10 goal]: ../.planning/milestones/v1.1-phases/10-installed-playable-route-qualification/10-VERIFICATION.md

## Phase 14 installed and background graphics qualification

The prior local native and ASan/UBSan canonical pair passed on Darwin
25.6.0 arm64 with AppleClang 21.0.0.21000101, CMake/CTest 4.4.3 and Python
3.14.4, executing the then-current 31-test set without failure or skip.
The records below bind source through `789ec1d` and are historical: the later
`2db32b2` ready-status correction and required schema-3 shell observations change
the qualified source. Final canonical requalification is recorded in the final schema-3 acceptance section below. The schema-3 bounded smoke is a
separate prerequisite observation in the [background preflight](../.planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-BACKGROUND-PREFLIGHT.md);
it does not replace the final native/sanitizer pair. Earlier milestone tables
retain their historical scope.

| Historical digest recorded before the current rerun (through `789ec1d`) | SHA-256 |
|---|---|
| `build/native/check-evidence.json` | `4cb198411cf74e69ff359a6c92a7ca314770133c127c829646ad12eeddeda369` |
| `build/sanitize/check-evidence.json` | `e3d59545f9f49dd66a3130d2a9f7fd2b267267541c5b0e073f17964b044b7bab` |

Each historical record binds its actual `installed-consumer.json`, `appkit-evidence.json`,
capture PNGs, exact installed header/archive/package snapshots and original
fixture admissions. Diagnostic image `35d47a13597fc27c51dc5ee34907152e12968df1e0c67092ffbbdb8ff4265095`
(3488 bytes) and graphics-play image `e4a06e5a968a52aacb1048dd8f94d712db0e6c6ceb3d215b4ccda42f204c3add`
(7104 bytes) are source-built local original fixtures. Their manifests and
build evidence establish provenance/admission, while independent C literals,
semantic expectations and complete 143360-byte partition comparisons provide
the software correctness oracle. Digests do not establish content rights.

In that historical pair, the copied route used one relocated installed core, public-only headers/archive
and Release/NDEBUG consumers outside source/build roots. Actual diagnostic and
game positives, wrong marker/pixel/semantic and withheld-input controls passed,
along with existing malformed/limit/fault, package disappearance/recovery,
copy, process, cleanup and privacy controls. Instrumentation and exported
sanitizer link requirements are checked independently for the instrumented mode.

That pair observed actual production timer/view capture under Prohibited policy with
no own windows, responder, activation/key/order requests or notifications.
Each mode recorded twelve independent raw/state/bitmap observations, 111 timer
callbacks and five production PNGs: initial, win, replay, fault-retained and
profile-3 initial parity. Waiting/NOT_READY, reset, retained fault rendering,
real timer-driven guest fault and timer/input/instance/process cleanup passed.
The separate production app also exited through its explicit bounded background
close. Capture uses the production layout/drawRect/cacheDisplay path with an
explicit sRGB detached destination; raw RGB555 alone does not qualify rendering.

| Historical measured stage, seconds | Native | ASan/UBSan |
|---|---:|---:|
| Canonical wall time | 22.550813 | 46.908439 |
| Root configure / build | 0.323103 / 0.771955 | 0.346977 / 0.765634 |
| CTest | 21.424865 | 45.739279 |
| Final evidence validation | 0.007475 | 0.008220 |
| Installed harness, nested in CTest | 13.029269 | 20.597989 |
| Install / relocation | 0.038142 / 0.000204 | 0.036634 / 0.000122 |
| Primary external configure / build | 0.450924 / 1.899452 | 0.478063 / 1.958611 |
| Copied graphics positive | 0.542693 | 1.571500 |
| Nested diagnostic / game work | 0.011011 / 0.267801 | 0.053002 / 1.038405 |
| Copied legacy wrapper / background wrapper | 1.402013 / 2.782398 | 4.321907 / 3.996390 |

CTest is the critical path; nested times must not be added to canonical wall
time. Each successful mode has one install, relocation, primary external
configure/build, legacy wrapper and native wrapper; six graphics children mean
one positive plus five sensitive negatives. Eight total configure probes and
three build probes include intentional missing-input/recovery checks. They are
distinct failure coverage. The measured duplicate direct source positive
(1.96 seconds native, 5.50 instrumented) was removed only after confirming the
stronger wrapper runs the same binary/fixture and retains all 49-state/full-frame
partition assertions and controls. No setup duplication, cache, concurrency or
dependency was added. These check durations are not emulator performance claims.

That pair's payload was 193054 bytes, largest file 49491, within unchanged aggregate
196608/per-file 65536 limits. Canonical commands retain separate 58-second
deadlines; installed harness/setup retain 40/45 seconds; background wrapper,
positive, negative and production close retain 14/11/4/2 seconds. All other
existing child/output limits remain in [validation](../.planning/milestones/v1.2-phases/14-installed-and-background-host-qualification/14-VALIDATION.md).
That record retains the failed policy/capture observations, bounded provenance
split, deterministic archive correction, stale generated-output cleanup,
timeout and exact relevant retests; no failed/skipped attempt counts as passing.

All five edge rows and nine UI predicates have explicit observed or inherited
dispositions in validation. Ordinary interactive window/input behavior remains
source-preserved; unchanged label wrapping, mapping/repeat suppression,
focus-loss and sampling paths retain [Phase 9 UI][P9 UI] and [Phase 10 UI][P10 UI]
evidence. No foreground/responder diagnostic was replayed. Revisit input evidence
on mapping/responder/dispatch/sampling changes; layout/color evidence on view,
font, conversion or status changes; package evidence on schema/resource/source
closure changes; and all host observations on platform/toolchain changes.

Raw guest frames, rendered software bitmaps and physical scanout/input remain
separate observations. Physical keyboard/monitor/console timing, other hosts,
normal firmware/CD/retail boot, audio, broad compatibility and LibFuturo fit
remain unqualified. Protected assets, owner files/hardware, third-party licensing, visibility,
hosted CI, publication, release and the next milestone retain their existing
authority stops. Hardware/rights evidence requires newly authorized access.
No owner UAT is needed for these automatically observed software predicates;
independent Phase 14 reviews and goal verification remain separate work.

### Final schema-3 acceptance

The final current-source native and ASan/UBSan commands both pass with exactly 31 running tests, no failures/skips, and all original limits unchanged. These results supersede the historical pair above and include the background ready-status correction, all-seven-label shell assertions and bounded persisted PNG validation. The source identities in each canonical record exactly match the current software files, including both builder modules and all changed validators. The source point is `7a843a8` (later changes are documentation only).

| Current canonical record | SHA-256 |
|---|---|
| `build/native/check-evidence.json` | `108808da6f4d39fb5645b310c254fe406975d91b2688890f4ac3151fa29f8936` |
| `build/sanitize/check-evidence.json` | `d327394e27d7647bea1b53efb307b7b15c9365754ca882fbe269712c14c7f482` |

| Measured seconds | Native | ASan/UBSan |
|---|---:|---:|
| Canonical wall | 37.726056 | 50.373188 |
| Configure | 0.475974 | 0.279031 |
| Build | 5.354023 | 0.694031 |
| CTest | 31.851275 | 49.329055 |
| Final validation | 0.012703 | 0.019685 |
| Installed harness (nested) | 15.532012 | 20.782804 |
| Install (nested) | 0.038269 | 0.043271 |
| Relocation (nested) | 0.000183 | 0.000163 |
| External configure (nested) | 0.647665 | 0.459786 |
| External build (nested) | 2.275761 | 1.963952 |
| Graphics positive (nested) | 0.581899 | 1.432551 |
| Legacy wrapper (nested) | 1.536458 | 4.360423 |
| Background wrapper (nested) | 2.903493 | 4.006349 |

Each mode retains one install, relocation and primary external Release configure/build, with distinct Debug/source, Release/copied and sanitizer observations. Intentional missing-input/recovery probes remain separate coverage; no setup, cache, concurrency, dependency or limit was added. Nested timings are included in their parents and must not be added to wall time. Payload is 194471 bytes (largest 49491), below 196608/65536 limits. Native schema 3 records twelve raw/state/bitmap/shell observations and 111 timer callbacks, zero own unsafe events, five bounded structurally valid PNGs and all existing controls. PNG validation checks chunks, CRCs, exact bounded decompression and checkpoint dimensions; actual wrong-format controls reject with recomputed matching digests. Current persisted-record revalidation uses the actual stored CTest owner/invocation and source/artifact/capture identities; no stale or synthetic report is acceptance.

The ready status now matches a populated background frame. Independent PNG-byte decoding also resolved the initial preview concern: original initial/win title and controls regions were identical and contained 20999 opaque white shell pixels; the apparent raster-only preview did not establish missing capture content. Existing cacheDisplay rendering is retained. See the focused review/fix records for disposition. Physical input/scanout, ordinary foreground responder behavior, other platforms and rights/publication stops retain the limits above.

Integration review clarified comments naming the shared profile-3/4 SMPC path; C tokens and behavior were unchanged, while final package qualification rebinds the changed header bytes. The first sanitizer attempt after that rebuild reached 58.003729 seconds: build 4.305204 and CTest 53.376163, installed checks passed, 28 tests completed and no test failure was recorded before timeout. The process group was reaped and no live test/app or stale tracer-control input remained. One same-source sanitizer-only bounded retest passed 50.373188 seconds; native 37.726056 was reused. No bound, setup unit, oracle or source semantics changed.

[Portable normalized observations and exact project-only captures](../.planning/milestones/v1.2-evidence/README.md) preserve this final evidence outside ignored build directories. Previous schema 3 acceptance 25.302024/55.041404 seconds preceded only the comment clarification; these final table hashes supersede it.

## Phase 15 audio stream seam delta

Observed, as headless software predicates: the `audio_profile_contract` CTest's
public-API C assertions cover profile-5 identity, capability 512/1, profile info
and mask `0x3fff`, the drain refusal order, floor(ticks/512) idle frames across
partitions and fault/SLEEP/no-image stops (with `--wrong-cadence` and
`--wrong-total` negative controls), the advance `VS_NOT_READY` preflight,
reset/load clearing and profile-4 graphics inheritance. Later in Phase 15 its
runner adds the oracle cadence cross-check, fixture provenance and checks of the
[audio profile record](audio-profile.md). The preserved `profile_contract`,
`output_capabilities` and `graphics_profile_contract` owners keep profiles 1-4
unchanged, and `graphics_work_overflow` also covers the profile-5 overflow preflight.

Unobserved: slot playback, audible output, speaker or host playback, hardware
accuracy and timing, sound-CPU behavior, and installed and native AppKit
consumers of profile 5 (Phases 16-18). Phase 15 frames are idle zeros. No timing
is measured or claimed in this delta.

## Phase 16 SCSP slot engine delta

Observed, as headless software predicates, by four CTests that are all in the
canonical `scripts/check.py` REQUIRED set from Phase 16. The owner of each
observation is listed in the [audio profile record](audio-profile.md)'s
executable preservation map, and the API contract is in
[Profile 5 SCSP slot engine](api-contract.md#profile-5-scsp-slot-engine-phase-16).

- `audio_access_contract` (16 TAP cases, public API): AUD-04 fault table rows
  1-7 and 9 with kind, PC, opcode, address, stickiness and frame count;
  write-only read-back; profile-5 host reads of both windows; SNDON/SNDOFF;
  reset and load clearing; the KYONEX memory-safety refusal; and the AUD-05 to
  AUD-07 engine arithmetic (truncating gains, pan and DISDL, pitch steps, 8-bit
  loop-off, the single clamp, key-on and key-off frames, busy while PLAYING).
- `audio_fault_contract` (13 TAP cases, textual include): AUD-08. It covers the
  KYONEX validator matrix and attribution; FM, LFO, noise, SBCTL, reverse and
  alternating loops, DSP input and effect send through guest programs; DMA,
  timer, interrupt and DSP words by store and load, plus all 1393 common words;
  SNDON on profiles 3-5; no partial frame at a mid-frame tick (1600) and a
  frame-boundary tick (2048); skip-mask mutation controls for all 21 validator
  checks; and seven paired programs one field apart.
- `audio_profile_contract`: the Phase 15 assertions with mask `0x3ffe`, plus the
  assembled diagnostic (262 frames) equal to its oracle vector under three
  advance schedules, with a sensitivity control and player-output controls.
- `audio_slot_contract`: 36 cases authored by a second core-independent oracle
  and run as scripts through the public-API player, compared frame for frame,
  with periods and gain ratios re-measured from the stream and 15 rejection
  controls.

Counted zero versus unavailable: profile-5 frames with no PLAYING slot are
counted zero frames with `available=1`, while profiles 1-4 report audio
unavailable and produce no frames. Both are asserted through the public API;
neither is a measurement of speaker silence.

Requirement reading: AUD-07 "bit weights" is met as TL bits 4-7 exact shifts
plus typed faults for bits 0-3, and AUD-06 is verified as step ratios and the
admitted Table 4.13 examples, not absolute frequency in Hz. REQUIREMENTS.md is
unchanged; this reading is surfaced for owner acceptance at phase verification.

Claim limit: only relative gain, period, loop position and silence are claimed.
Audibility, absolute level, hardware timing (including 44.1 kHz output timing),
DAC output and sound-CPU behavior are not. Both oracles are project-authored
and share no code with the core, so a match establishes agreement with the
recorded policy, not with hardware.

Not run: the canonical native `./scripts/check.sh` and `scripts/check.py`,
installed_* and AppKit checks (AGENTS.md headless boundary). Phase 18 owns
them, with the 58 s canonical deadline as its stop condition and the Phase 16
stage costs in 16-07-SUMMARY.md as its baseline.

## Phase 17 original audible guest delta

Observed, as headless software predicates, by two CTests that are in the
canonical `scripts/check.py` REQUIRED set from Phase 17, and by one gap-closure
case in a Phase 16 CTest. The contract and its
limits are in [Original audible four-cell game](original-audio-game.md), and the
owner rows are in the [audio profile record](audio-profile.md)'s executable
preservation map.

- `original_audio_game_contract`: the audible fork of the v1.2 guest plays
  guest-owned collect, win and replay cues on slots 8-10 through the public API
  on profile 5. Across 16 windows and 17 checkpoints, the cue windows equal the
  oracle's literal frames onset-relative, with the onsets pinned. The regular
  and irregular partitions give equal evidence. The v1.2 image is preserved on
  profiles 4 and 5. A test-only consumer writes audio.wav, video.bin and
  run.json, and the runner recomputes audio-digest.json from the bytes on disk.
  The four controls fail with their exact codes (`audio_vector_mismatch`,
  `wav_truncated`, `fifo_full`, `silent_guest`). The reset and reload cases
  run with frames pending. Afterwards sound RAM and the guest-view register
  bytes read zero and the pending frames are gone, and the reruns equal a fresh
  run. The
  diagnostic cues are absent. The patched-table run, the host-scripted register
  replay and the scripted preempt each equal their oracle.
- `audio_oracle_self_check`: both oracle self-checks and the record-row
  classes. The game render of each cue equals the slot oracle's simulation of
  the same register writes, which closes Phase 16 IN-04.
- `audio_fault_contract` (the Phase 16 CTest) gains a 14th TAP case,
  `slot_state_cleared`, in the Phase 17 gap closure. From an ENDED and from a
  PLAYING slot, it requires `vs_instance_reset` and `vs_instance_load_direct` to
  clear every slot-internal field, the init gate, MVOL, the FIFO count, the
  carry and the produced counter, and 32 skip-clear controls must be rejected.

Requirement readings, surfaced for owner acceptance at phase verification
(REQUIREMENTS.md is unchanged):

1. The literal vectors are onset-relative. The onset is bounded at 16 frames
   and pinned as an observation (4, 4, 0, 5 and 2 frames); no oracle timing
   model predicts it.
2. The WAV header rate 44100 is a playback convention, not hardware or tick
   timing. The cadence is the synthetic 512 ticks per frame.
3. `fifo_full` means a consumer that stops draining is refused by the advance
   preflight at call 33 (131,072 ticks consumed, 256 frames pending) and
   reports it. It is a consumer-detection control, not a core overflow.
4. No in-guest preempt pair exists (research C1). The in-guest case is
   retrigger after ENDED on slot 8 (steps 2 and 7), and preemption is shown by
   a scripted control on the same register sets.
5. The lifecycle cases cannot see a surviving ENDED slot, because the guest's
   key-off clears it. They also cannot see a surviving init gate or MVOL: +400
   reads 0 in the guest view, and with the gate still set the boot's 0x0200
   store sets MVOL to 0 anyway. Phase 16 `stale_state` covers the init gate
   (its AUDIO_UNINITIALIZED probe), sound RAM, the guest-view registers and the
   FIFO. It does not cover slot-internal state: its slot is PLAYING, and its
   probe faults at tick 2, before any frame renders. `audio_fault_contract`
   `slot_state_cleared` covers slot-internal state. It starts from slot 6 ENDED
   with KYONB 1 and from slot 17 PLAYING, each with the init gate set, MVOL 15,
   8 pending frames, produced 8 and carry 37. After `vs_instance_reset` and
   after `vs_instance_load_direct`, every `vs_scsp_slot` must be zero and IDLE,
   and the init gate, MVOL, FIFO count, carry and produced counter cleared; 32
   skip-clear controls must be rejected. It restores, at the engine level, the
   reload-after-ENDED cell that the D-11 consolidation dropped from the runner.
   Surviving sound RAM, slot register words and pending frames are caught by
   `sound_ram_zero`, `registers_zero` and the drain, which runs with 6 frames
   pending. Reload shares reset's `clear_execution_state` helper, so it is not
   an independent check.
6. Comparison with v1.2 uses semantic words 0-6. Word 7, the sample counter,
   differs by the 2,389 boot ticks, which are recorded only.
7. The src scan is a lint, not proof. No-recognition rests on the patched-table
   run and on the host-scripted register replay. In the replay,
   `audio_slot_player --script` compiles a host-authored script of each cue's
   register writes into a generated SH-2 store program, and
   `vs_instance_load_direct` loads it: a different guest program making the same
   register writes. It is not a second hand-written game.
8. The headless runner and consumer are a test-only public-API consumer plus a
   Python runner. `src/headless.c` is not extended (Phase 18 scope).
9. The silent-guest control is the unmodified v1.2 image on profile 5 (counted
   zeros), which also shows preservation.
10. The schedule has 16 steps and 17 checkpoints.

Claim limit: only software predicates are claimed, as agreement with the
recorded policy and the two project-authored oracles. Audibility, absolute
level, hardware timing (including 44.1 kHz output timing), DAC output and
sound-CPU behavior are not claimed.

Not run: the canonical native `./scripts/check.sh` and `scripts/check.py`,
installed_* and AppKit checks (AGENTS.md headless boundary). Phase 18 owns
them, with the 58 s canonical deadline as its stop condition and the Phase 17
stage costs in 17-05-SUMMARY.md as its baseline.

## Phase 18 installed and host playback delta

Phase 18 closes v1.3 (AUD-12, AUD-13 and AUD-14). Every observation below is a
software predicate. Native execution stayed inside the owner's 2026-11-25
approval in [AUTONOMY.md](../.planning/AUTONOMY.md). That approval is
background-only: Prohibited, windowless policy verified by its actual
postcondition before any observation, no speaker output, no focus change,
bounded time and one bounded diagnosis per failure. The native commands, their
preflight and the N-a diagnosis are in the
[background preflight](../.planning/milestones/v1.3-phases/18-installed-and-host-playback-qualification/18-BACKGROUND-PREFLIGHT.md).
The two canonical records are retained in
[`.planning/milestones/v1.3-evidence/`](../.planning/milestones/v1.3-evidence/README.md).

### New owners

The three new tests are in the canonical `scripts/check.py` REQUIRED set from
Phase 18. The set now has 40 names on Darwin and 38 elsewhere, and no name was
removed. Their owner rows are in the [audio profile record](audio-profile.md)'s
preservation map.

- `host_audio_sink_contract` (headless C17, TIMEOUT 10). It runs 12 TAP cases
  on real profile-5 instances against the header-only sink
  `src/host/macos/audio_sink.h`. The cases cover:
  - the 512-frame SPSC ring, ten counters and their identities
    (produced = enqueued + overrun);
  - a drain after every advance, with one VS_NOT_READY retry (both the
    recovered and the refused branch);
  - zero-filling int16 and planar float32 pulls, and an exact
    int16-float32-int16 round trip for all 65,536 values;
  - overrun and underrun controls that move, and reset with frames pending;
  - byte equality with a reference instance advanced in regular 4,096-tick
    steps;
  - the per-profile status text, pinned in bytes. Profiles 3 and 4 are
    unchanged, and profile 5 has its own strings with no "silent".

  The `reference_helper` case covers the shared reference path
  `tests/audio_reference.h`. The `host_input_order` case is a headless replica
  of the host pace loop against the core's 16-slot input queue. It refuses the
  pre-fix input order and passes the corrected one.
- `appkit_audio_smoke` (native AppKit, TIMEOUT 20, `RESOURCE_LOCK
  vs_appkit_process`, no fixture). `tests/appkit_audio_runner.py` launches the
  `tests/appkit_audio_smoke.m` children and writes a schema-1 `appkit-audio`
  record.
  - **Probe child.** It drives AVAudioEngine manual offline rendering with its
    own source node and no host. It records the call order: source node, init,
    enable offline, attach, main mixer, connect, start. There are 343 renders
    over request sizes 1 to 512, each Success with exact frameLength. The sum
    of frameLength, the sample time and the source-block frames are each
    32,768. The int16 round trip has a leading offset of 0 and a max error of
    0 LSB, and every block runs on the main thread. A 513-frame render and a
    render before start are refused.
  - **Main child.** `VSAppKitHost` on profile 5 runs the Phase 17 fork image
    and schedule for 80 callbacks, to 5,242,880 ticks. produced, enqueued,
    pulled, source frames, engine frames, engine sample time and the core's
    frame id all equal 10,240. Overrun, underrun, NOT_READY and pending are 0.
    The pulled bytes equal a test-owned reference instance on a different
    partition and the pinned Phase 17 sha256. The engine output equals the
    pulled stream after a leading offset of 0, with a max error of 0 LSB.
    The underrun and overrun controls move. Profiles 3 and 4 show the
    byte-identical text with no engine, and profile 5 shows the offline text.
    A wrong digest fails `audio_digest_mismatch`, and a wrong peak fails
    `audio_counter_identity`.
  - **Other children.** The production launch (`--profile audio
    --automation-background --close-after .2`) exits 0. Three `--audio-live`
    refusals, each with a valid image and a background flag, exit 1 with the
    `audio_live_refused` stderr marker. The synthetic children classify as
    malformed, timeout and crash.
  - **Safety, in every native run of the smoke.** Policy is 2 (Prohibited)
    before, after and at the end, with request_returned false. The nine unsafe
    counters are 0. There are 3 engine inits and 3 manual-mode enables, with
    0 realtime starts, 0 live engines, 0 getter touches before enable and
    0 input-node touches.
- `installed_audio_contract` (validator only, TIMEOUT 15, `FIXTURES_REQUIRED
  installed_route`, `DEPENDS original_audio_game_contract`, `RESOURCE_LOCK
  vs_build_tree`). It validates the installed report's audio component. It ties
  the PCM sha256 to the `audio-digest.json` that `original_audio_game_contract`
  writes in the same invocation, with the pinned literal and the image identity
  as cross-checks. An absent, oversized, malformed or duplicate-key digest file
  fails closed as `audio_digest_tie`.

  The installed route it reads (`installed_consumer`) copies
  `tests/installed/audio_consumer.c` and the 9,024-byte audio image. It builds
  `installed_audio_consumer` against the relocated package and shares the one
  install, relocation, primary configure and build with the graphics route.
  Its five children give exact records. The positive gives `none`, with 10,240
  frames, 544 nonzero, peak 16,256, 17 checkpoints, 4 refusals, a 3,584-frame
  irregular prefix and 40,960 PCM bytes with sha256 `12e55fe4…8c997b`. The
  controls give `audio_metadata`, `audio_sample`, `audio_cue_window` and
  `fifo_full`.

### Native stages

The counted unit is one invocation of a command written in the preflight before
it ran, whatever its outcome. Before each stage these checks ran:

- a fresh source binding (`preflight_fresh.py --check`, 16 files);
- the exact `ctest -N` listing;
- the exact-name process check, before and after;
- read-only access checks: `sandbox_check` 0, graphic session access, not
  remote, and `launchctl managername` `Background`.

Desktop-service access was available for every stage, so none was recorded
unobserved.

| Stage | Command | Result |
|---|---|---|
| N-a, first run | `ctest --test-dir build/native -R '^appkit_audio_smoke$' --output-on-failure --no-tests=error` | fail: ctest exit 8 after 0.53 s, `audio_main_child:fail:guest_time_or_fault`; safety held and the probe passed |
| N-a, the one owner-approved renewed run | the same command | pass in 3.02 s (runner 2.88 s), at a load average of about 48 |
| N-b | `ctest --test-dir build/native -j1` over the seven installed-route tests | pass 7/7 in 16.38 s; installed_consumer 14.73 s (internal 14.66 of 40), against 15.53 for v1.2 native |
| N-c | `./scripts/check.sh` | pass 40/40 in 21.31 s |
| N-d | `./scripts/check.sh --sanitize`, only after N-c passed | pass 40/40 in 43.38 s |

N-b's seven tests are original_audio_game_contract, installed_consumer,
installed_audio_contract, installed_copy_contract, installed_graphics_contract,
original_game_contract and the appkit_background_smoke validator.

**N-a first run and its one diagnosis.** The host and engine path were not at
fault. The smoke had two defects:

1. It pre-scheduled all 16 Phase 17 events, which fills
   `VS_SHARED_INPUT_CAPACITY` (16). The host's own `{tick 0, buttons 0}` then
   became a 17th event, and admission failed at tick 0.
2. `engine_frames_equal_pulled` was boxed from a C comparison and serialized as
   integer `1`, which the runner's `is True` gate refuses.

The plan stopped. The owner chose "Fix test, one more run" (AUTONOMY.md,
2026-11-25). The test-only fix (835a535) has three parts:

- the host now runs to the schedule start before the 16 events are admitted at
  their exact timestamps;
- every boolean record field goes through `flag()`, and a runner self-test lint
  checks this;
- the input order is reproduced headlessly in `host_input_order`, including
  under ASan/UBSan.

The preflight was then re-bound, and the renewed run passed every gate. Both
records are kept in the phase directory, under `evidence/N-a/run-1-failed/` and
`evidence/N-a/`. The failed run does not count as passing.

### Canonical stage costs

The records are `native.json` and `sanitize.json` in
`.planning/milestones/v1.3-evidence/`. The v1.2 columns are the final schema-3
acceptance above. Nested times are included in their parents and must not be
added to the wall time. These check durations are not emulator performance
claims.

| Native seconds | v1.3 (N-c) | v1.2 final |
|---|---:|---:|
| Canonical wall (deadline 58) | 21.313860 | 37.726056 |
| Configure | 0.355566 | 0.475974 |
| Build | 1.103703 | 5.354023 |
| CTest wall | 19.803666 | 31.851275 |
| Per-test sum | 37.414188 | serial |
| Final validation | 0.015904 | 0.012703 |
| CTest N / CPU count | 4 / 18 | serial |
| Load average (1 min) before / after CTest | 11.80 / 11.05 | not recorded |
| Critical-path test | installed_consumer 17.8831 | not recorded |
| Installed harness, internal of 40 (nested) | 17.825920 | 15.532012 |
| Install / relocation (nested) | 0.037276 / 0.000224 | 0.038269 / 0.000183 |
| External configure / build (nested) | 0.777725 / 3.587012 | 0.647665 / 2.275761 |
| Graphics / audio positive (nested) | 0.491998 / 0.823927 | 0.581899 / none |
| Legacy / background wrapper (nested) | 1.450387 / 2.289153 | 1.536458 / 2.903493 |
| appkit_audio_smoke | 1.74 | none |
| Required tests | 40 | 31 |

| ASan/UBSan seconds | v1.3 (N-d) | v1.2 final |
|---|---:|---:|
| Canonical wall (deadline 58) | 43.383475 | 50.373188 |
| Configure | 0.324986 | 0.279031 |
| Build | 7.217065 | 0.694031 |
| CTest wall | 35.793134 | 49.329055 |
| Per-test sum | 94.912219 | serial |
| Final validation | 0.014200 | 0.019685 |
| CTest N / CPU count | 4 / 18 | serial |
| Load average (1 min) before / after CTest | 9.42 / 10.97 | not recorded |
| Critical-path test | installed_consumer 32.3413 | not recorded |
| Installed harness, internal of 40 (nested) | 32.264688 | 20.782804 |
| Install / relocation (nested) | 0.052271 / 0.000217 | 0.043271 / 0.000163 |
| External configure / build (nested) | 0.830501 / 4.544987 | 0.459786 / 1.963952 |
| Graphics / audio positive (nested) | 1.818948 / 1.687882 | 1.432551 / none |
| Legacy / background wrapper (nested) | 5.066595 / 3.786328 | 4.360423 / 4.006349 |
| appkit_audio_smoke | 3.43 | none |
| Required tests | 40 | 31 |

**Setup per mode.** Each mode keeps one install, one relocation, one primary
external configure and one primary external build. There are 8 configure and
3 build probes, six graphics and five audio children, one legacy wrapper and
one native wrapper. The copy actual is 260,278 of 262,144 aggregate bytes, with
65,536 per file.

**Critical path.** The ctest wall is the `vs_appkit_process` chain:
installed_consumer, then appkit_audio_smoke.

- Native: 17.88 + 1.74 = 19.62 s, against a 19.80 s wall.
- Sanitizer: 32.34 + 3.43 = 35.77 s, against 35.79 s.

**Headroom (observation).** Under `-j 4` the sanitizer installed_consumer used
32.26 s of its 40 s internal deadline (81 %), leaving 7.74 s. That is above the
18-06 inference of 25.33 s and the 18-02 contended inference of 31.72 s. No
bound changed. The change trigger: an internal time above 36 s in a later
canonical run goes to the owner.

**Projection against observation.** The 18-02 projection was inference from
AppKit-OFF headless walls plus read-only v1.2 costs. It gave 31.18 s for the
sanitizer and 28.37 s for native, against the observed 43.38 s and 21.31 s.
Most of the 12.2 s sanitizer gap is two inputs:

- the build stage: 7.22 s observed, against the 0.69 s input;
- the contended installed_consumer: 32.34 s observed, against the 20.84 s plus
  3.8 s input.

**Temporary-directory churn (inference).** A spurious `copy_changed` from
`$TMPDIR` churn under `-j` has an estimated residual risk of about 0.2 % per
canonical run. That figure comes from a throwaway headless probe: 5 of 31,876
calls on the native tree and 7 of 130,804 on the sanitizer tree. The risk was
accepted, and it did not occur.

### Lever and coverage dispositions

These come from `evidence/headless-parallel.json` (18-02, AppKit-OFF trees
only) and from 18-07.

- **`ctest -j N`: applied.** N = min(4, CPU count) = 4. The rule passed: the
  sanitizer -j4/-j3 ratio was 8.84/11.25 = 0.786, within 0.85, and the
  contended installed inference was 31.72 s, within 34 s. Serial remains the
  documented fallback.
- **Graphics Debug twin: rejected.** Dropping it would reduce coverage, and it
  was never taken on a projection (corrections_2). `installed_graphics_public`
  stays registered and REQUIRED.
- **Sanitizer `-O1`: held.** It would change the canonical Debug meaning and
  the core flags identity.
- **Installed partition: prefix only,** by design (D-08).
- **Shared v1.2 runs: rejected,** because the graphics and audio schedules
  differ. **Python launch merges: rejected,** because they save under 0.2 s.
- **CMake build parallelism: deferred.** The trigger is a canonical build stage
  above 8 s; N-d's was 7.22 s.

**Lock groups.** There are three:

- `vs_build_tree`: installed_consumer, qualification_evidence_contract,
  installed_copy_contract, installed_graphics_contract, original_game_contract,
  appkit_background_smoke and installed_audio_contract;
- `vs_sh2_tracer`: sh2_tracer_fixture_contract, headless_tracer_record and
  direct_load_assembled;
- `vs_appkit_process`: installed_consumer and appkit_audio_smoke.

`test_resource_lock_groups` pins them against the json-v1 registry, with four
mutation controls. A headless CTest 4.4.3 lock probe showed a shared lock
serializes: 2.02 s locked against 1.02 s unlocked at `-j2`. CTest takes locks
before it starts a process, so lock waits consume neither child deadlines nor
TIMEOUTs. N-b ran serially (`-j1`).

### Bounds

**Copy cap.** The aggregate cap rose from 196,608 to 262,144 (4 × the per-file
65,536) in 18-04. That was based on a measured payload of 229,097 bytes, over
the old cap. The copied host now includes `audio_sink.h` (17,265 B), and
`appkit_host.m`, `appkit_host.h`, `main.m` and the copied CMake grew
(+15,097, +1,555, +624 and +85 B). In 18-06 the audio consumer and image
would have taken the payload to 264,436 bytes. The cap was not raised again.
Instead, `audio_consumer.c` was compacted: comments and whitespace only, with
an identical comment-stripped token stream. The measured actual is 260,278
bytes, leaving 1,866 B of headroom. The per-file cap of 65,536 is unchanged.

**Unchanged bounds.**

- the separate 58 s canonical deadline per mode (both deadline expressions in
  `check.py` are byte-unchanged);
- the installed harness's 40 s internal deadline and 45 s CTest TIMEOUT;
- the background wrapper's 14 s overall deadline, inside the 15 s child
  deadline the installed harness gives it;
- every other Phase 14 child and output limit.

**The new tests' own bounds.**

- `host_audio_sink_contract`: TIMEOUT 10.
- `appkit_audio_smoke`: TIMEOUT 20. Its child deadlines sum to 16.5 s (probe 3,
  main 6, production 3, three refusals at 1 each, three synthetic children at
  0.5 each), under the runner's 18 s overall deadline. The smoke's own alarms
  are probe 2 s and main 5 s.
- `installed_audio_contract`: TIMEOUT 15.
- The five installed audio children: a 10 s deadline each, inside the unchanged
  40 s internal deadline.

### Requirement dispositions

- **AUD-14 is met (observed).** Both canonical checks passed once each under
  the unchanged 58 s deadline: native 21.31 s and ASan/UBSan 43.38 s. Stage
  costs and dispositions are retained above and in
  `.planning/milestones/v1.3-evidence/`, and the unobserved list is stated
  below. Under D-11, AUD-14 would be unmet if the sanitizer wall exceeded
  58 s. That did not happen, so no owner decision was needed.
- **AUD-12** is observed natively through the installed/relocated route in N-b
  and again inside N-c. It is observed under ASan/UBSan inside N-d.
- **AUD-13** is observed natively in the renewed N-a and again inside N-c. It
  is first observed under ASan/UBSan inside N-d.

REQUIREMENTS.md is unchanged by this delta. The readings below are surfaced
for owner acceptance at phase verification.

### Requirement readings

1. The offline claim is "documented manual-rendering contract + ordering proof
   + zero realtime starts". Contact with system audio services or hardware
   below the framework is not observable in process, and it stays unobserved.
2. "Rendered frames equal produced frames" is shown with three independent
   counters: the sum of frameLength, manualRenderingSampleTime and
   source-block frames. Each equals produced and the core's frame id. They are
   checked against a test-owned reference instance on a different partition,
   with underrun and overrun controls that move. Lock-step rendering makes the
   equality expected, which is why the reference and the controls exist.
3. 44100 Hz is a nominal playback label, with no resampling. At the default
   pace the core produces about 7,680 frames/s, so live playback would underrun
   by design. The live path is owner-optional, refused in automation and
   unobserved.
4. Installed partition invariance is a prefix only, through 1,835,008 ticks
   (3,584 frames). Full-schedule invariance stays with
   `original_audio_game_contract`. This is an owner-visible tradeoff.
5. `installed_audio_contract` DEPENDS on `original_audio_game_contract` for
   the digest tie. The pinned literal and the image identity are cross-checks.
6. The aggregate copy cap was raised to 262,144 on a measured payload of
   229,097 bytes. The Phase 18 actual is 260,278. The per-file cap is
   unchanged.
7. The profile 3/4 text is pinned headless (`host_audio_sink_contract`) and at
   runtime (`appkit_audio_smoke`), because the pin in
   `appkit_host_integration.m` never runs.
8. The `--audio-live` refusal is launched only with a valid image and a
   background flag, and it is identified by its own stderr marker. The
   profile-only branch is a source-order check and is never launched.
9. The sanitized AppKit audio smoke was first observed in N-d (pass, 3.43 s).
   Its non-AppKit parts, `audio_sink.h` and `tests/audio_reference.h`, ran
   headless under ASan/UBSan first. N-a observed the native build: its first
   run failed on two test defects, and the one owner-approved renewed run
   passed. The smoke ran again inside N-c (pass, 1.74 s).
10. Concurrency is capacity, not consolidation. N = 4 on 18 CPUs is recorded,
    serial remains the documented fallback, and no coverage was removed to fit
    the deadline.
11. No native stage was recorded unobserved for desktop-service access. The one
    failed stage was N-a's first run. Its one diagnosis: the smoke pre-filled
    the 16-slot input queue, so the host's own tick-0 event overflowed it, and
    a boxed comparison serialized as an integer. Both were test defects, and
    the renewed run passed.
12. N-b ran serially (`-j1`). Under `ctest -j N`, `RESOURCE_LOCK
    vs_appkit_process` keeps the installed route's AppKit wrapper and
    `appkit_audio_smoke` apart. This is proven by a headless CTest lock probe
    and read-only registry checks. In N-c and N-d the two ran back to back as
    the critical path.
13. The coverage-reducing graphics-twin lever was rejected, and
    `installed_graphics_public` remains. The projection was inference, from
    measured AppKit-OFF headless walls plus read-only v1.2 costs. No
    pre-consolidation canonical run happened, and no AppKit-ON tree was
    measured or tested outside N-a to N-d.
14. The probe's leading offset and int16 round-trip error are recorded
    observations: offset 0 and 0 LSB in every native run. The engine-vs-pulled
    comparison is bounded equality after the offset, with a bound of 1 LSB.
    Every frame-count identity stays an exact gate.

### Unobserved

These remain unobserved, and no claim is made for them:

- speaker audibility;
- hardware accuracy, including 44.1 kHz output timing and the DAC;
- sound-CPU behavior;
- device or audio-service contact below AVFAudio;
- the live `--audio-live` playback path;
- the profile-only `--audio-live` refusal branch, which is checked by source
  order and never launched;
- foreground and interactive host behavior.

No native stage was recorded unobserved. Other platforms, normal firmware, CD
or retail boot, protected-content rights and publication remain unqualified,
and they keep their existing authority stops.

**Not run.** No foreground diagnostic ran. Beyond the one owner-approved N-a
renewal, nothing was rerun. Every Phase 18 native allowance is now consumed,
so further native work needs a new owner decision.

## Phase 19 safe verification floor delta

This additive delta closes Phase 19. It records the phase-end headless runs,
the four retroactive audits of Phases 15-18 and a recheck of one source claim
about the admitted VDP2 tuple. It claims nothing native, nothing canonical and
nothing about hardware.

### VDP2 cycle-pattern recheck

Provenance and limits. The reading was made during Phase 19 research on
2026-12-01; this section attributes it to that reading and does not claim a
new one. Read: the Sega VDP2 User's Manual ST-58-R2-060194 scan on a
third-party mirror (https://antime.kapsi.fi/sega/files/ST-058-R2-060194.pdf),
section 3.3, selected printed pages 31-38, page 39 and Table 3.5 on page 40,
viewed as page images, with the converted HTML pages p03_31 and p03_35 as a
cross-check. Not read: other chapters, other editions, errata or bulletins.
No hardware or emulator observation was made. No manual text is reproduced
here beyond references and register values.

Result. Table 3.3 gives four character or bitmap data reads per cycle for a
32,768-colour normal screen at 1x, and page 33 requires the selected count to
equal it. The admitted CYCA0L value 44EF with CYCA0U value FFFF (the NBG0
tuple in `src/core.c`) selects two. The Phase 7 statement that two reads are
required is therefore wrong. The sentence in the Phase 7 raw-frame section
(section "Phase 7 guest-configured raw-frame evidence") that read "Manual
semantic source review supports the chosen tuple; it does not qualify the
implementation against console hardware." was wrong as a current claim. It was
replaced in place on 2026-12-01 with a corrected statement: manual review of
the cycle-pattern section does not support the chosen tuple for this format,
this recheck records why, and the tuple does not qualify the implementation
against console hardware. That is the only sentence replaced; archived
milestone records, fixtures and every other row are unchanged.

Two further points. Page 32 asks for "no access" in unneeded timings, and the
core admits no write to the bank B cycle registers, which reset to zero.
Whether either matters for an unused bank, and what hardware would do for the
admitted tuple or for either point, is unknown.

Unchanged. Profile 3-5 behavior, fixtures, source and archived records are
unchanged by this recheck, which is documentation only. A compliant tuple is
decided only for profile 6, in Phase 20.

### Headless verification floor

Final code. The phase-end runs below used the working tree at commit df8daaa.
No source, test, script or CMake file changed after the reviewed launch
commit addc747 (an empty `git diff addc747` over `scripts`, `tests`,
`CMakeLists.txt`, `src` and `include` was checked before the runs), so the
no-native installed observations of plan 19-06 are cited, not repeated.

| Mode | Result | Selected tests | Total elapsed | CTest stage | Host load (before, after) | CTest parallel level |
| ---- | ------ | -------------- | ------------- | ----------- | ------------------------- | -------------------- |
| `./scripts/check.sh --headless` | pass, non-canonical | 35 | 21.54 s | 19.35 s | 24.33, 23.70 | 1 |
| `./scripts/check.sh --headless --sanitize` | pass, non-canonical | 35 | 53.18 s | 51.10 s | 25.65, 25.18 | 1 |

Each mode ran once, in the foreground, on 18 CPUs. Not run, by name, in both
records: appkit_audio_smoke, appkit_background_smoke, installed_audio_contract,
installed_consumer, installed_copy_contract, installed_graphics_contract and
original_game_contract. Both elapsed times sit far inside the new 300 s
headless-only bound. The 58 s canonical deadline per mode, the installed
harness's 40 s internal deadline with its 45 s CTest timeout and the per-test
bounds are unchanged. The slowest test was original_graphics_game_contract at
3.96 s plain and 7.73 s sanitized.

Headroom after the plan 19-03 and 19-04 changes: the copied installed payload
is 215,271 bytes against its 262,144-byte aggregate cap (46,873 free), and the
fixture builder is 51,459 bytes against its 65,536-byte cap (14,077 free).
Neither cap was changed.

Sanitizer halting. Sanitized builds now compile with `-fno-sanitize-recover=all`,
and the plan 19-05 control built in recover mode failed with
`halt_not_observed`, the required failure, while an output-matched CTest
carrying the project's three failure patterns failed on a report. The control
is a scratch project under the ignored build directory, never a registered red
test.

No-native installed route (plan 19-06). On an AppKit-OFF tree, plain mode took
5.463 s and sanitize mode 15.539 s, both with non-canonical evidence. The route
is not registered in CTest: the sanitize time is 0.94 s above the 14.6 s fit
bound, so the headless set still holds 35 tests.

Audits. Four independent gsd-security-auditor runs, none by an author or
executor, read commit c25f87d (identical to the final code), and the records
sit beside the archived plans. Every row has file:line evidence, native and
focus rows carry retained-record labels, and every result is secured with
`threats_open: 0` and no open high threat:

| Phase | Register rows | Closed | Record |
| ----- | ------------- | ------ | ------ |
| 15 | 19 | 19 | [15-SECURITY.md](../.planning/milestones/v1.3-phases/15-audio-profile-stream-seam-and-oracle-provenance/15-SECURITY.md) |
| 16 | 28 | 28 | [16-SECURITY.md](../.planning/milestones/v1.3-phases/16-scsp-pcm-slot-engine/16-SECURITY.md) |
| 17 | 28 | 28 | [17-SECURITY.md](../.planning/milestones/v1.3-phases/17-original-audible-guest-and-headless-proof/17-SECURITY.md) |
| 18 | 36 | 36 | [18-SECURITY.md](../.planning/milestones/v1.3-phases/18-installed-and-host-playback-qualification/18-SECURITY.md) |

Phase 19's own security audit follows at the verify-time step and is not
claimed here.

Observed host load. Both runs started with the host load above the CPU count,
and the recorded CTest parallel level was 1, so the serial argv was selected
by incidental load. No real host load was generated for this plan. Whether the
serial fallback holds its timing margins under heavier or varying load was not
measured.

Unobserved. These remain unobserved, and no claim is made for them:

- every native and AppKit path, including the `VS_ENABLE_NATIVE_TESTS`
  registration with AppKit ON and the tightened host-record checks;
- behavior and timing margins under real host load (the serial fallback is
  otherwise proven only with a simulated load value in the pure tests);
- the installed validators, including installed_copy_contract, whose controls
  run only in the native set;
- Linux and LeakSanitizer;
- canonical evidence, which remains bound to the v1.3 sources.

Headless results are non-canonical: they replace no canonical record and close
no native claim.

## Phase 20 CPU seam and oracles delta

### Profile 6 cycle tuple decision

Access decision: one HTTPS request to the single host antime.kapsi.fi (the one
mirror already recorded in the Phase 19 recheck) for the VDP2 User's Manual scan
ST-58-R2-060194, to re-read Table 3.3 and the neighbouring pages and derive the
profile 6 cycle tuple per D-03; bounds are at most 67,108,864 bytes, at most
300 s and no redirect followed; the file is not redistributed, and nothing
fetched is committed (page numbers and register values only).

Fetch record. The scan was fetched once on 2026-12-01 (5,183,615 bytes,
SHA-256 3de07da7cad665a07ab3671b31e6751a9dd5f407b05d75211b560ef886835d79,
440 PDF pages, kept outside the repository and read as untrusted data). The
facts retained from the Phase 19 recheck held no cycle-pattern code table, no
legal timing positions for the bitmap case and no per-nibble register layout,
so the primary tables were read again.

Read scope: printed pages 31-40 of ST-58-R2-060194, section 3.3 and the VRAM
cycle pattern register page 39 and Table 3.5 on page 40, viewed as page images
from the fetched scan. In this scan Table 3.3 and Table 3.4 sit on printed page
34 (the Phase 19 text cited page 31 for Table 3.3; page 33 holds the rule text
and Table 3.2). The converted HTML page set was not consulted again.

Not read: other chapters, other editions, errata or bulletins, and the RGB and
rotation-screen sections.

No hardware or emulator observation was made. No manual text is reproduced here
beyond references and register values.

Readings.

- Access command (page 40, Table 3.5): the 4-bit code 0100 selects the NBG0
  character or bit map pattern data read, and 1111 is the no-access code. The
  CYCnxx registers hold eight 4-bit commands for timings T0 to T7, in nibble
  order T0 at the top (page 39); all eight timings are effective in normal TV
  mode (page 32).
- Required reads (page 34, Table 3.3; page 33 rule): a 32,768-colour screen at
  reduction 1x needs four reads per cycle, and the selected count must equal
  it. The admitted 44EF/FFFF selects two (T0 and T1; T2 is the CPU command and
  T3 onward no access), so it is not compliant, as the Phase 19 recheck found.
- Timing positions (page 33, Table 3.4): the limits in Table 3.4 are keyed to
  the timing of the pattern name read. A bitmap screen has no pattern name read,
  so the manual states no further limit for it; this is an inference, not a
  stated rule. T0 to T3 lie inside the selectable range of every pattern name
  column from T0 to T4 and inside the high-resolution row, so the choice below
  does not depend on that inference being wide.
- Remaining timings (page 32): the remaining access time must be set to no
  access, and an address not in the selected bank is not accessed. With RAM not
  divided (RAMCTL 0000), the A0 register serves VRAM-A and the B0 register
  serves VRAM-B. The B0 registers reset to zero, a code that selects a pattern
  name read at every timing, which is not the no-access state, so the
  compliant configuration writes bank B no-access. The A1 and B1 registers are
  not used while RAM is undivided (page 32) and are left alone.

Tuple. CYCA0L 4444 (T0 to T3: four NBG0 bitmap reads), CYCA0U FFFF (T4 to T7: no
access), CYCB0L FFFF and CYCB0U FFFF (bank B: no access). The other words of
the admitted configuration are unchanged (TVMD 8000, RAMCTL 0000, BGON 0101,
CHCTLA 0032, MPOFN 0000, scroll and zoom words, PRINA 0001). This needs a
write-list extension for profile 6 only: CYCB0L at offset 018 and CYCB0U at
offset 01A become writable (full-word mask) for profile 6. Profiles 3-5 keep
CYCA0L 44EF, CYCA0U FFFF, an unchanged write list and their corrected claim.

Result: A

Class and limits. Profile 6 admitting only this tuple is a provisional model
policy in the vocabulary docs/audio-profile.md uses, not an owner decision and
not hardware evidence. Unknown: what hardware does for 4444/FFFF, for the
timing-limit inference above, and for the admitted 44EF/FFFF tuple; whether the
bank B no-access write matters on hardware; and whether the A1 and B1 registers
matter for an undivided RAM. Nothing here qualifies the implementation against
console hardware.

### Phase 20 budget and qualification

The Phase 20 recheck completed on 2026-12-04 at reviewed source commit
`7ef8ba1bd279a0dba9ea2141b984fc6b9862e05c`. Before execution, the reviewed
source diff was empty, both build trees had AppKit OFF and native tests OFF,
and the exact CTest selection contained the 40 literal headless tests with
fixture setup excluded. These rechecks also close the tool-path, provenance,
environment, output-path and mutation-evidence findings from the independent
security audit. Earlier failures and their bounded fixes are recorded in the
[Phase 20 launch record](../.planning/phases/20-cpu-seam-and-oracles/20-LAUNCH-CHECK.md).

| Mode | Result | Selected tests | Total elapsed | CTest stage | Configure / build | Host load before → after (1 minute) | CTest parallel |
| ---- | ------ | -------------- | ------------- | ----------- | ----------------- | ------------------------------------ | -------------- |
| `./scripts/check.sh --headless` | Pass, non-canonical | 40 | 5.401 s | 4.233 s | 0.245 / 0.884 s | 3.75 → 3.93 | 4 |
| `./scripts/check.sh --headless --sanitize` | Pass, non-canonical | 40 | 13.584 s | 12.301 s | 0.254 / 0.983 s | 4.58 → 5.55 | 4 |

Both records list these seven names as not run: `appkit_audio_smoke`,
`appkit_background_smoke`, `installed_audio_contract`, `installed_consumer`,
`installed_copy_contract`, `installed_graphics_contract` and
`original_game_contract`. These seven names are native or installed-route
validators. No native test ran. The installed-route measurements below are
earlier non-canonical observations and were not repeated in this headless-only
recheck.

The five new tests fit the unchanged 14.6-second sum limit:

| Test | Plain (s) | Sanitized (s) |
| ---- | --------- | ------------- |
| `profile6_contract` | 0.006 | 0.108 |
| `cpu_classification_sweep` | 0.298 | 1.031 |
| `sh2_decode_oracle` | 0.397 | 0.530 |
| `sh2_kernel_incomplete_control` | 1.116 | 1.078 |
| `sh2_kernel_oracle` | 1.356 | 1.653 |
| **Five-test sum** | **3.173** | **4.400** |
| `direct_load_contract` with the BT mutation control | 0.340 | 0.667 |

The five new tests plus the BT mutation control add 5.067 s in the sanitized
run, below the unchanged 14.6 s fit limit. The retained canonical sanitizer
time of 43.38 s plus this work projects to 48.447 s against the unchanged 58 s
canonical deadline. The canonical sanitizer time cannot be remeasured under
the current headless-only authority.

The reviewed no-native installed routes passed once each at the original
reviewed source state with non-canonical records: plain 6.142 s and sanitized
18.691 s, both below the unchanged 36 s owner trigger and 40 s internal
deadline. The current copied payload is
215,665 of 262,144 bytes, leaving 46,479 bytes (the prior baseline was 215,271
bytes). `scripts/build_sh2_tracer.py` is 51,459 of 65,536 bytes and is
unchanged. The installed-copy manifest contains no `src/sh2*` source and no
`tests/kernels` path, so the new CPU source files do not enter the installed
copy payload. The installed routes use `--no-native`; no AppKit or AVFAudio
target was built or launched.

No existing bound changed: the 58 s canonical deadline, 40 s installed-route
deadline, 36 s owner trigger, installed-copy caps and existing CTest timeouts
are unchanged. The five new CTest registrations each have a 10 s timeout; the
separate 300 s headless check deadline is a new non-canonical bound. The
fixture builder is unchanged, and `tests/installed_consumer.py` changed only to
record source identities; its copy caps and `COPY_MANIFEST` are unchanged.

Verdict: GO

This verdict applies only to the plan's stated measurements and unchanged
bounds. CPU-02 is demonstrated at decoder level: all 65,536 instruction words
were checked against the pinned `objdump` output. Profile 6 execution remains
gated to the 23 existing forms, shown by classification equality; this does
not claim all instructions execute. The seven kernels' first failures are
headless observations of the current core, not an oracle of SH-2 behavior.
See [the Phase 20 launch and first-run record](../.planning/phases/20-cpu-seam-and-oracles/20-LAUNCH-CHECK.md)
and [the kernel outcome record](../.planning/phases/20-cpu-seam-and-oracles/20-FIRST-FAILING-RUNS.json).

These measurements do not establish a speed improvement. The checks are
non-canonical proxies; no native or hardware evidence was collected. Normal
firmware, retail CD boot, hardware timing, and behavior under varying host load
remain unqualified.

### Final post-review source recheck (2026-12-04)

After the source review, the first-failure reader began validating its recorded
classification claim against the pinned profile 4 baseline, and SH-2 sign
extension was made portable for the masked 8-bit and 12-bit fields used by the
decoder. The follow-up source review is clean at `edc86ac`. Both final headless
checks pass all 40 selected tests with zero failures or skips:

| Mode | Result | Selected tests | Total / CTest | Configure / build | Host load before → after (1 minute) | Parallel |
| ---- | ------ | -------------- | ------------- | ----------------- | ----------------------------------- | -------- |
| `./scripts/check.sh --headless` | Pass, non-canonical | 40 | 8.465 / 5.049 s | 0.294 / 3.070 s | 12.39 → 13.80 | 4 |
| `./scripts/check.sh --headless --sanitize` | Pass, non-canonical | 40 | 20.611 / 16.662 s | 0.295 / 3.604 s | 12.97 → 17.19 | 4 |

Both records omit the same seven native and installed-route checks listed in
the earlier recheck. The final QUAL-01 run matched all five guests against the
retained baseline at `edc86ac`; its output digests, counts and source hashes are
in [the recheck record](../.planning/phases/20-cpu-seam-and-oracles/20-QUAL01-RECHECK.json).
The five sanitized CPU checks total 6.544 s; including the wrapped direct-load
contract gives 7.577 s and a projected 50.957 s against the unchanged 58 s
canonical sanitizer limit. No timeout, launch route, or test selection changed.

These are local headless observations. Native and canonical sanitizer behavior,
hardware accuracy, and performance under other host loads remain unobserved.

## Phase 23 proof and qualification delta

This additive delta closes Phase 23. Every observation below is a headless
software predicate on the frozen source at HEAD
`89aca685ff47204ab6dde4e03cf9d772611e8df3` (last source change `cc87471`). No
native or AppKit command ran, and no canonical record is claimed. Canonical
evidence remains bound to its historical v1.3 source. The records are
`build/headless/headless-evidence.json`,
`build/headless/installed-headless.json`,
`build/headless-sanitize/installed-headless.json`,
`build/headless/profile6-proof/profile6-proof.json` and the retained
[`23-QUAL01-FINAL.json`](../.planning/phases/23-proof-and-qualification/23-QUAL01-FINAL.json).

### New owners

The headless allowlist now has 44 entries and the native set has 7. The Phase 23
additions are `profile6_runner_contract` and `profile6_guest_proof`, pinned by
the `vs_build_tree` lock group. `profile6_contract` is a Phase 20 registration
(`CMakeLists.txt`, 10 s timeout) without the `vs_build_tree` lock, and the
44-entry qualification invariant covers the current set. `profile6_runner_contract`
and `profile6_guest_proof` remain headless-only by their own cache rules; the
accepted review residual WR-01 records that the canonical `--native` set cannot
pass while those rules stand, which is not a headless blocker.

### Observed software behavior

- **Public copied query (RUN-02).** `vs_cpu_state` and
  `vs_instance_get_cpu_state` stage a local copy and publish only on success.
  Contract cases cover null and profile precedence and unchanged caller storage
  and machine state on refusal.
- **Developer runner (RUN-01).** `virtuasaturn-sh2-run` accepts only bounded raw
  profile-6 images, validates regular files and nonempty/even size, enforces the
  image and address caps, and emits stop reason, typed fault, CPU state and
  requested memory. Oversized, malformed and missing input are refused; the
  frozen plain gate passed 43/43.
- **Independent guest proofs (PRF-01).** An original assembly guest enters the
  TRAPA, general-illegal and slot-illegal vectors and records each stacked
  PC/SR and continuation. A separately authored compiled-C guest matches all 17
  freshly built sanitized host words. The proof report rejects wrong-vector,
  wrong-saved-PC and altered-result controls and fails closed on an unrelated
  reason.
- **Relocated consumer (PRF-02).** The copied `tests/installed/consumer.c`
  builds against the moved public header and archive outside the source and
  build roots, runs an original `MOV/BRA/slot/SLEEP` guest, and observes
  `profile6_public` through the public query. Both headless modes pass and bind
  the moved package identities.

### Throughput measurement

`23-QUAL01-FINAL.json` has `status: match`, run source commit `89aca68`, and
five after samples per selected median. Load was 4.17–4.48 on 18 CPUs (one
batch, below CPU count). All five output digests, counters, stop reasons and
fault kinds match the retained Phase 20 baseline. These are measurements only;
they make no speed claim and are not hardware evidence.

| Guest | Before ns | After ns | Before instr/s | After instr/s |
| --- | ---: | ---: | ---: | ---: |
| `audio-four-cell-game` | 2,189,559,000 | 2,352,709,000 | 116,918,521 | 108,810,737 |
| `original-four-cell-graphics` | 1,818,467,000 | 2,206,405,000 | 140,777,919 | 116,025,843 |
| `original-game` | 610,594,000 | 701,653,000 | 104,815,966 | 91,213,178 |
| `sh2-tracer` (94 ticks) | 2,000 | 4,000 | 47,000,000 | 23,500,000 |
| `vdp2-frame` | 653,829,000 | 653,806,000 | 97,884,921 | 97,888,364 |

The 94-tick tracer is clock-resolution dominated and is labelled
`clock_resolution_dominated`; no comparative performance claim is made from it.

### Check time, sizes and installed cost

The frozen plain headless gate passed 43/43 in 6.039 s wall (CTest 4.852 s,
configure 0.253 s, build 0.895 s) at load 3.17 → 3.39, CTest parallel 4. That
43/43 observation is historical (Phase 23); the current count is 44. The
focused sanitizer selection passed 8/8 in 7.18 s under the OFF/OFF cache with
halting sanitizers. The installed `--no-native` routes passed in 5.967 s (plain)
and 16.434 s (sanitize) of the 40 s limit, both below the 36 s owner trigger.

Measured size against unchanged caps: copied installed payload 219,609 of
262,144 aggregate bytes (65,536 per file, 20 inputs); tracer builder 51,459 of
65,536 bytes. The 4,096-byte proof image, 200,000-tick cap, 10 s CTest timeout,
7 s proof child, 58 s canonical and 300 s headless bounds are unchanged.

### Review, security and caveats

The integrated review has 0 critical findings: WR-02, IN-01, IN-03 and IN-05
were fixed; WR-01 (native-gate inconsistency), IN-02 (measurement controls
outside the gate) and IN-04 (registry-size headroom) are accepted residuals.
The post-freeze `image_sha256` fix (`cc87471`) was independently re-reviewed
clean and recorded as fixed. The independent ASVS L1 security audit closes or
accepts all 16 threats with `threats_open: 0`.

The full sanitizer aggregate is not claimed. Phase 22 retained an unrelated
`original_graphics_game_contract` child timeout at the existing 10 s deadline,
and this phase does not retry that aggregate; the focused selection is fresh,
non-canonical evidence and neither result implies a passing aggregate.

### Unobserved

These remain unobserved, and no claim is made for them:

- Saturn hardware behavior, accuracy and timing;
- hardware SLEEP wake latency and hardware SLEEP behavior, and installed
  qualification (Phase 27);
- native and AppKit behavior;
- canonical evidence, which stays bound to its historical v1.3 source;
- behavior under other host loads and on other hosts.

No owner UAT is needed for the software predicates observed here. Native
authority is not granted; a delegated or unclear answer would keep the
qualification headless-only. The phase boundary stays at v1.4.

## Phase 24 synthetic raster and SCU register delta

This additive delta records Phase 24 (raster and SCU registers). Every
observation below is a headless software predicate on the current working tree;
no native, canonical or hardware evidence is claimed. Profile 6 keeps the
one-way name `direct-load-sh2-provisional` and now reports
`interrupts_available` 1 with `hardware_timing_qualified` 0. Its machine string
reads "interrupts available; hardware timing unavailable", and a reset or
successful direct load sets SR to `0x000000F0` (I=15) so the mask is fully set
until guest code lowers it. Profiles 1-5 are unchanged.

### New owners and counts

The headless allowlist has 44 entries and the native set has 7.
`scu_raster_contract` is the Phase 24 addition: a white-box contract registered
with a 10 s timeout and no `vs_build_tree` lock, like `profile6_contract`. The
44-entry qualification invariant covers the current set.

### Observed software behavior

- **Synthetic raster and Timer 0 (TIM-02/TIM-03).** A 269,312-tick frame of 263
  lines at 1,024 ticks per line, H-Blank at line tick 768, V-Blank-IN at line
  224 and V-Blank-OUT at the phase-0 boundary after anchor line 262. Timer 0
  clears at V-Blank-OUT, increments at each H-Blank before the compare, and
  fires IST bit 3 only at the literal T0C 0/1/2/224/225/263 ticks; 264-1023 and
  `TENB=0` never fire.
- **SCU register window (SCU-01).** Only `0x25FE0090` (T0C), `0x25FE0098`
  (T1MD), `0x25FE00A0` (IMS) and `0x25FE00A4` (IST) are admitted, longword-only
  and 4-byte aligned. IST is read-only; IMS is write-only and stages its value.
  Wrong width, misalignment, an unadmitted offset and the unimplemented IMS bit
  pattern return typed faults and commit nothing.
- **Public queries (TIM-01).** `vs_raster_profile_info` reports the literal
  raster constants, the synthetic time policy, the `0x1F` not-modelled mask and
  `hardware_timing_qualified` 0. `vs_interrupt_work_info` reports the raised and
  accepted source counters and the last line/tick. Both refuse non-profile-6 and
  null arguments without changing caller storage.
- **TVSTAT read.** The VDP2 offset `0x004` shadow is guest word-readable for
  profile 6; a longword read is still refused. The one-tick DISP=0 word is
  `0x000A`.
- **Mask-change clear (SCU-02).** An IMS write also writes IST as `ist &= ims` at
  the next tick: a newly enabled source's pending bit clears and a masked
  source's bit is maintained. A refused IMS write commits nothing.
- **Acceptance-clear-one (SCU-02).** `vs_scu_accept` clears exactly the taken
  IST bit and increments that source's accepted count; a simultaneously pending
  source remains pending. From Phase 25 the production tick loop calls it on a
  successful acceptance; see the
  [Phase 25 delta](#phase-25-acceptance-and-frame-delta).
- **Same-tick order and IMS boundary (SCU-03).** With T0C=1 and TENB=1, tick 768
  sets both the H-Blank and Timer 0 bits with `timer0_counter == 1`, while tick
  767 sets neither. An IMS guest write leaves `ims` at its prior value and
  `ims_pending` set until the next `vs_scu_tick` applies it.

### Folded debt

- **W5 (corrected).** The Phase 23 "New owners" sentence wrongly listed
  `profile6_contract` as a Phase 23 `vs_build_tree` addition. Only
  `profile6_runner_contract` and `profile6_guest_proof` are Phase 23 additions in
  `vs_build_tree`; `profile6_contract` is a Phase 20 registration without the
  lock. The corrected sentence is above.
- **W6 (stale aggregate removed).** `build/headless-sanitize/headless-evidence.json`
  was a stale Phase 22 failing aggregate record (12,214 bytes, 2026-12-05), not
  current evidence. It was renamed to `headless-evidence.phase22-stale.json`;
  the fresh focused sanitizer observation remains the `LastTest.log` 8/8 result.
- **W7 (dated correction).** The archived
  [23-02 summary](../.planning/milestones/v1.4-phases/23-proof-and-qualification/23-02-SUMMARY.md)
  records the historical plain-runner digest `45d39b70…3d066a`; the retained
  proof report records the current runner `536140a9…`. A dated correction note
  was appended to that summary without rewriting the historical line.
- **W4** is closed in Phase 27: the headless gate requires and digests
  `build/<mode>/sh2-kernel-oracle/oracle-coverage.json`; **WR-01** keeps its
  existing native-authority trigger. Only W5/W6/W7 fold in Phase 24.

### Phase 24 cost row

| Mode | Result | Selected tests | Total wall | CTest wall | Configure / build | Host load before → after | Parallel |
| ---- | ------ | -------------- | ---------- | ---------- | ----------------- | ------------------------ | -------- |
| `./scripts/check.sh --headless` | pass, non-canonical | 44 | 25.307 s | 22.990 s | 0.445 / 1.793 s | 33.27 → 27.46 | 1 |

Each mode ran once, in the foreground, on 18 CPUs. The record is
`build/headless/headless-evidence.json`; the host load was above the CPU count,
so the serial argv was selected by incidental load. The slowest test was
`original_graphics_game_contract` at 4.84 s. Not run, by name:
`appkit_audio_smoke`, `appkit_background_smoke`, `installed_audio_contract`,
`installed_consumer`, `installed_copy_contract`, `installed_graphics_contract`
and `original_game_contract`. The 300 s headless deadline, 58 s canonical
deadline, installed-route bounds, copy caps and tick caps are unchanged. No
bound was raised.

### Unobserved

These remain unobserved, and no claim is made for them:

- Saturn hardware timing, the TVSTAT latch timing and mid-frame IMS/T0C changes;
- hardware SLEEP wake latency and hardware SLEEP behavior, and installed
  qualification (Phase 27);
- native and AppKit behavior, including the installed consumer route that Phase
  24 only updates at source level;
- canonical evidence, which stays bound to its historical v1.3 source;
- behavior under other host loads and on other hosts.

The public `interrupts_available` 1 is a capability statement for the modeled
synthetic sources; it is not evidence of hardware interrupt behavior. The
test-injected seam remains available, but production delivery now runs through
the tick loop as described in the Phase 25 delta.

## Phase 25 acceptance and frame delta

This additive delta records Phase 25 (acceptance and frame). Every observation
below is a headless software predicate on the current working tree; no native,
canonical or hardware evidence is claimed. Profiles 1-5 are unchanged, and
profile 6 keeps the one-way name `direct-load-sh2-provisional`,
`interrupts_available` 1 and `hardware_timing_qualified` 0.

### Observed software behavior

- **Acceptance, frame and vector (INT-01).** A pending unmasked profile-6 source
  whose level exceeds SR I3-I0 is selected once per tick after the synthetic
  raster step and before the CPU step; the accepted tick skips the CPU step.
  The stacked frame stores PC at SP and SR at SP+4, decrements SP by 8, sets I
  to the accepted level and enters `VBR + 4n` with no delay slot. The source
  table is VBlank-IN `0x40`/15, VBlank-OUT `0x41`/14, HBlank-IN `0x42`/13 and
  Timer 0 `0x43`/12, and the highest level wins.
- **RTE resume (INT-01).** `RTE` reads PC then SR, restores SP and SR and
  resumes the exact saved PC after its delay slot.
- **Inhibit and slot suppression (INT-02).** No acceptance occurs in a
  delayed-branch delay slot or on the instruction after
  `LDC`/`LDC.L`/`STC`/`STC.L`/`LDS`/`LDS.L`/`STS`/`STS.L`. A not-taken `BT/S`
  or `BF/S` latches no architectural delay slot but still inhibits its
  successor. The next eligible tick accepts the still-pending source.
- **Accounting and IST clear-one (INT-04).** An accepted tick costs exactly one
  tick and zero instructions; instruction counters advance only on non-accepted
  ticks. Acceptance clears exactly the taken IST bit and increments that
  source's accepted count, so a simultaneously pending source survives and the
  work query reports the production accepted count. With the accepted source
  left unmasked, the cleared bit prevents a second acceptance after `RTE`
  restores SR to 0.

### Model policy

IST clear-on-acceptance and the not-taken `BT/S`/`BF/S` inhibit rule remain this
profile's model policy; no primary source states them and no hardware
observation is claimed. The public `interrupts_available` 1 remains a capability
statement for the modeled synthetic sources.

### Sensitivity controls

The five Phase-27 mutant targets are covered now by in-contract sensitivity
assertions rather than a compiled mutant harness: wrong vector, inverted
mask/level gate, accept-in-slot/missing inhibit, clear-all-IST-bits and
no-IST-clear. Compiled source mutation is delivered in Phase 27 QUAL-02 (the
twelve-mutant copy-tree harness).

### Phase 25 cost row

| Mode | Result | Selected tests | Total wall | CTest wall | Configure / build | Host load before → after | Parallel |
| ---- | ------ | -------------- | ---------- | ---------- | ----------------- | ------------------------ | -------- |
| `./scripts/check.sh --headless` | pass, non-canonical | 44 | 5.575 s | 4.430 s | 0.212 / 0.891 s | 2.32 → 2.53 | 4 |

Each mode ran once, in the foreground, on 18 CPUs. The record is
`build/headless/headless-evidence.json`; the slowest test was
`original_graphics_game_contract` at 3.518 s. Not run, by name:
`appkit_audio_smoke`, `appkit_background_smoke`, `installed_audio_contract`,
`installed_consumer`, `installed_copy_contract`, `installed_graphics_contract`
and `original_game_contract`. The 44-test count holds, and the 300 s headless and
58 s canonical deadlines are unchanged; no bound was raised.

## Phase 26 wake and terminal policy delta

This additive delta records Phase 26 (wake and terminal policy). Every
observation below is a headless software predicate on the current working tree;
no native, canonical or hardware evidence is claimed. Profiles 1-5 are
unchanged, and profile 6 keeps the one-way name `direct-load-sh2-provisional`,
`interrupts_available` 1 and `hardware_timing_qualified` 0.

### Observed software behavior

- **Frame-scoped wake predicate (INT-03).** `vs_scu_wakeable_level` returns the
  highest level (12-15) of a source that is pending now or can still occur later
  this frame, unmasked and above SR I3-I0; 0 means terminal. VBlank-IN is
  reachable only before line 224, VBlank-OUT always at the closing frame
  boundary, HBlank-IN while an HBlank tick remains, and Timer 0 while `TENB` is
  set and `T0C` is zero or still reachable from the counter within the remaining
  HBlanks. SR mask 15 returns 0 at every phase; a masked source, an at-or-below
  SR level and an unreachable or disabled Timer 0 do not wake.
- **Wake entry and saved PC (INT-03).** A waiting profile-6 CPU accepts the next
  pending unmasked source through the wake-capable entry. The accepted tick
  costs one synthetic tick and zero instructions, clears
  `waiting_for_interrupt` only on a successful entry, saves the instruction
  after `SLEEP` at SP and SR at SP+4, and enters `VBR + 4n` with no delay slot.
  A faulted or refused entry preserves the sleep state and the pending IST bit
  (source-verified in the shared entry helper; the contract exercises the seam
  refusal rather than a forced wake fault).
- **Sleep accounting (INT-03).** `sleep_ticks` counts only ticks spent waiting:
  the `SLEEP`-executing tick and the accepted wake-entry tick are excluded, so
  consumed ticks equal instruction ticks plus accepted entry ticks plus sleep
  ticks. The work query reports the same counter.
- **Stop reason and terminality (INT-03).** The stop reason is unchanged. A
  wakeable sleep advances the synthetic raster and reports budget-exhausted when
  the budget ends before the next source; only a wait with no reachable source
  above the mask stops as `WAITING_FOR_INTERRUPT`. A later call consumes zero
  and stays waiting.
- **Partition invariance (PART-01).** `scu_partition_case` drives the same
  sleep/wake guest under schedules of 1/17/211/997/4096 ticks with a forced call
  boundary at every `SLEEP`, wake-entry, handler, `RTE`, post-`LDC`,
  branch/slot and later-HBlank tick. All five schedules produce an identical
  cumulative CPU, WorkRAM hash, SCU field set, total and stop state, and the
  full-frame 997/4096 sub-case stops `WAITING_FOR_INTERRUPT` at the same tick
  after the last HBlank.

### Model policy

"Later this frame" is a model choice relative to the last processed tick phase,
and VBlank-OUT is treated as always reachable at the closing frame boundary.
These are software-model predicates for the four synthetic sources; no hardware
wake timing, wake latency or hardware `SLEEP` behavior is observed or claimed.
A guest that masks VBlank-OUT and sleeps after line 224 with only VBlank-IN
enabled is terminal by this frame-scoped policy; the Phase 27 guest must enable
VBlank-OUT or sleep early.

### Sensitivity controls

The predicate table pins mask 15 terminality, the mask-0 highest source, the
masked-source, VBlank-IN-after-line-224, last-HBlank and unreachable-Timer-0
cases. The wake, terminal, timer and budget cases pin the saved PC, the
one-tick/zero-instruction entry, the clear-on-success rule and the disjoint
sleep accounting. The partition case pins schedule invariance, including the
full-frame stop tick. Compiled source mutation is delivered in Phase 27 QUAL-02
(the twelve-mutant copy-tree harness).

### Phase 26 cost row

| Mode | Result | Selected tests | Total wall | CTest wall | Configure / build | Host load before → after | Parallel |
| ---- | ------ | -------------- | ---------- | ---------- | ----------------- | ------------------------ | -------- |
| `./scripts/check.sh --headless` | pass, non-canonical | 44 | 5.838 s | 4.812 s | 0.194 / 0.795 s | 2.04 → 2.52 | 4 |

Each mode ran once, in the foreground, on 18 CPUs. The record is
`build/headless/headless-evidence.json`; the slowest test was
`original_graphics_game_contract` at 3.468 s. Not run, by name:
`appkit_audio_smoke`, `appkit_background_smoke`, `installed_audio_contract`,
`installed_consumer`, `installed_copy_contract`, `installed_graphics_contract`
and `original_game_contract`. The 44-test count holds, and the 300 s headless and
58 s canonical deadlines are unchanged; no bound was raised.

## Phase 27 proof and closure delta

This additive delta records Phase 27 (proof and closure). Every observation
below is a headless software predicate on the current committed source; no
native, canonical or hardware evidence is claimed. Profiles 1-5 are unchanged,
and profile 6 keeps the one-way name `direct-load-sh2-provisional`,
`interrupts_available` 1 and `hardware_timing_qualified` 0. The provisional
feature condition that name recorded — interrupts unavailable — is resolved;
the "synthetic, hardware-unqualified" caveat is permanent.

### New owners and counts

The headless allowlist now has 46 entries and the native set still has 7. The
Phase 27 additions are `profile6_interrupt_guest` (the assembly guest, the
additive compiled-C guest and the public-runner fragment) and
`profile6_mutant_contract` (the twelve-mutant copy-tree harness); both register
with the `vs_build_tree` lock group and a 10 s and 30 s timeout respectively.
`profile6_interrupt_contract` is a contract executable, not a registered test.
The gate literals were updated together: `scripts/check.py` names both tests in
`REQUIRED` and `HEADLESS` (never `NATIVE`), the qualification invariant asserts
`len(HEADLESS) == 46`, and the README prose counts 46 tests. These two tests are
headless-only, so the canonical native/sanitize set still requires the
headless-only tests, extending the accepted WR-01 residual. The registry-size
bound and the CTest timeout bounds are unchanged.

The copied installed payload is 221,024 of 262,144 aggregate bytes (41,120
free) after the Phase 27 installed consumer grew and its comments/indentation
were compacted with an identical comment-stripped token stream. The per-file
65,536-byte cap and the aggregate cap are unchanged.

### Observed software behavior

- **Original assembly guest (GAME-01).** An original, rights-cleared
  GNU-assembled guest sets VBR, IMS `0x0000BFF1`, `T0C = 101` and `T1MD = 1`,
  sleeps, wakes on HBlank and completes after two synthetic frames with literal
  counters: 526 HBlanks, 2 V-Blank-OUT and 2 Timer 0 events. The public-API C
  contract advances in exactly 4096-tick chunks and refuses any
  `VS_LIMIT_EXCEEDED`; the sub-200,000-tick runner fragment observes the Timer 0
  mark at N = 103,186 with memory words `[101, 0, 1, 0]`. The image is 936 bytes
  and the builder reproduces it byte-identically with zero divergence.
- **Additive compiled-C guest (QUAL-01).** A compiled-C guest built with the
  pinned sh-elf GCC reproduces the same 526/2/2 HBlank/VBlank-OUT/Timer counters
  with a distinct completion marker (`0x432b4d4b` versus the assembly
  `0x434f4d50`). The builder records `additive.status = pass`; the C guest
  remains additive, so a compiler-path failure would record `skipped-additive`
  without failing the required assembly proof.
- **Installed interrupt observation (QUAL-01).** The installed `--no-native`
  consumer's new `--profile6-interrupt-state` mode loads a hand-encoded guest,
  observes one HBlank wake through the installed public header and stops after
  the handler's `RTE`: `accepted_hblank = 1`, `handler_count = 1`,
  `last_line = 0`, `last_tick_in_line = 773`, `sleep_ticks = 754` (768 − (13 + 1))
  and `ticks = 774`. The existing `profile6_state` record is byte-identical.
- **Twelve-mutant sensitivity (QUAL-02).** The copy-tree harness recompiles the
  white-box contract twelve times and every named mutant fails its owning
  assertion while the unpatched baseline passes and demonstrates HBlank accepted
  while Timer 0 remains pending.
- **Throughput (QUAL-03).** The five-guest comparison on the final committed
  source matches the retained baseline for every guest; see the measurement
  subsection below. No speed claim is made.

### Throughput measurement

The measurement ran last, on the final committed source, against the unchanged
`build/headless` tree and the retained `tests/fixtures/cpu-baseline/qual01-baseline.json`.
The five fixed guests are `sh2-tracer` (profile 3), `vdp2-frame` (3),
`original-game` (3), `original-four-cell-graphics` (4) and `audio-four-cell-game`
(5). For every guest the image, video, PCM and WorkRAM digests, the stop reason,
the fault kind and the instruction/frame counters match the retained Phase 20
baseline; the record is
[`27-QUAL03-FINAL.json`](../.planning/phases/27-proof-and-closure/27-QUAL03-FINAL.json)
with `status: match` and the statement "measurement only, no speed claim". The
retained [`23-QUAL01-FINAL.json`](../.planning/milestones/v1.4-phases/23-proof-and-qualification/23-QUAL01-FINAL.json)
stays side by side as the historical comparison. No canonical or hardware
evidence is claimed.

| Guest | Before ns | After ns | After instr/s | Status |
| --- | ---: | ---: | ---: | --- |
| `audio-four-cell-game` | 2,189,559,000 | 2,323,769,000 | 110,165,856 | match |
| `original-four-cell-graphics` | 1,818,467,000 | 2,198,948,000 | 116,419,306 | match |
| `original-game` | 610,594,000 | 697,460,000 | 91,761,535 | match |
| `sh2-tracer` (94 ticks) | 2,000 | 4,000 | 23,500,000 | match |
| `vdp2-frame` | 653,829,000 | 662,466,000 | 96,608,732 | match |

The 94-tick tracer is clock-resolution dominated and is labelled
`clock_resolution_dominated`; no comparative performance claim is made from it.
The wall-time differences are host-load observations, not a speed claim; the
comparison that matters is the byte-identical image/video/PCM/WorkRAM output.

### Model policy

The guest's tick arithmetic is derived from the model, not guessed: the tick-0
V-Blank-OUT is dropped by the staged IMS write, so `raised[VBlank-OUT] = 3` and
`accepted[VBlank-OUT] = 2`; the HBlank handler runs at SR level 13 and masks
Timer 0 (level 12) until its `RTE`, so Timer 0 is accepted at tick 103,178 and
its marker store is the seventh handler instruction at 103,185. The compiled-C
guest's additive status is a model-policy fallback, not a hardware claim. IST
clear-on-acceptance and the not-taken `BT/S`/`BF/S` inhibit rule remain this
profile's model policy; no primary source states them.

### Sensitivity controls

The twelve mutants are wrong vector, inverted mask, accept-in-slot, missing
inhibit, T0C off-by-one, no wake, no IST clear, wrong HBlank count,
clear-all-IST-bits, masked event dropped, same-tick order reversed and
clear-only-on-mask-change. Each patches one source anchor in a copied tree,
recompiles under `-Werror` and requires its owning assertion to fail; a compile
failure never counts as a passing mutant. The harness ran in 4.35 s plain and
9.40 s sanitized; its registered `TIMEOUT` is 30 s.

### W4 closure

The headless gate now requires `build/<mode>/sh2-kernel-oracle/oracle-coverage.json`
and binds its SHA-256 in the evidence report's `artifacts.oracle_coverage_report`,
following the `profile6_proof_report` analogue. W4 is closed; WR-01 keeps its
existing native-authority trigger.

### Preservation and installed identities

The full headless gate re-confirms profiles 1-5 digests and the profile-6
exception words byte-identical, and the one-way name `direct-load-sh2-provisional`
is unchanged. The installed headless record re-binds the changed package
identities: the installed header `include/virtuasaturn/core.h` is
`bafd2a3882b08626b438b87929120f711b51b191b20bbe9097ae498566c40696` and the plain
headless archive `libvirtuasaturn.a` is
`123103a58296fa446fc86393fd718976a172edcb0b4ae9648cf8b5574272f99b`; the sanitizer
route re-records its own archive hash. These are harness-computed,
non-canonical identities, not a stable ABI claim.

### Phase 27 cost row

| Mode | Result | Selected tests | Total wall | CTest wall | Configure / build | Host load before → after | Parallel |
| ---- | ------ | -------------- | ---------- | ---------- | ----------------- | ------------------------ | -------- |
| `./scripts/check.sh --headless` | pass, non-canonical | 46 | 7.471 s | 6.333 s | 0.225 / 0.849 s | 1.38 → 2.31 | 4 |

Each mode ran once, in the foreground, on 18 CPUs. The record is
`build/headless/headless-evidence.json`; the slowest test was
`profile6_mutant_contract` at 4.610 s. Not run, by name: `appkit_audio_smoke`,
`appkit_background_smoke`, `installed_audio_contract`, `installed_consumer`,
`installed_copy_contract`, `installed_graphics_contract` and
`original_game_contract`. The 300 s headless and 58 s canonical deadlines are
unchanged; no bound was raised.

### Unobserved

These remain unobserved, and no claim is made for them:

- Saturn hardware interrupt timing, priority, wake latency and delivery;
- native and AppKit behavior, and canonical evidence;
- audio behavior on this interrupt path;
- retail/firmware/disc boot;
- behavior under other host loads and on other hosts.

The Phase 27 evidence is headless and non-canonical. The assembly guest, the
compiled-C oracle, the installed observation, the mutant ladder and the
throughput comparison establish only what their checks observe.

## Phase 28 boundary, research gate and CRAM seam delta

This additive delta records Phase 28 (boundary, research gate and CRAM seam).
Every observation below is a headless software predicate on the current
committed source; no native, canonical or hardware evidence is claimed.
Profiles 1-6 are unchanged except the deliberate `profile6_contract` unknown-id
update (7 is now supported, 8 is unknown). No existing struct, enum or function
signature changed.

### Research gate: cited-or-labelled contract

The contested VDP2 values were re-read from the archived primary scan
ST-058-R2-060194 and recorded in [`tile-profile.md`](tile-profile.md) before any
oracle or requirement froze. Labels are `[S]` explicit in the scan (printed
page/section cited), `[I]` inference or project model policy, `[U]` unknown.

- **Cycle tuple (16-colour cell, 1x1):** CYCA0L `04EF` / CYCA0U `FFFF` /
  CYCB0L/U `FFFF` — `[S]` counts and command codes (Tables 3.2/3.3/3.5,
  printed pp.33-34, 39-40), `[I]` T0/T1 placement. `44EF` is explicitly wrong
  for tile mode: it selects two CG reads and no PN read `[S]/[I]`. Profile 7
  inherits the profile-6 bitmap tuple in this phase; the tile tuple is the
  recorded Phase 29 contract, not yet admitted. Hardware behavior of the tuple
  and the bank-B effect are `[U]`.
- **PNT form:** one word, PNCN0 `0x8000` (bit 15 = `1` selects one word, bit 14
  = `0` auxiliary mode 0) `[S]` pp.76-78; this corrects the earlier "PNCN0 0000
  (2-word)" note for the intended form.
- **CRAM:** 2048 x 16-bit at relative `100000H`-`100FFFH`, SH-2
  `0x05F00000`/`0x25F00000` `[S]`; entry decodes CC/B/G/R `[S]` Figure 3.9
  p.44; mode 0 mirrors a first-half write into the second half at write time
  `[S]` §3.4 p.45; word/long only `[S]` p.3; palette index is 11 bits (7-bit
  palette + 4-bit dot) with dot 0 transparent at `N0TPON=0` `[S]` Figure 10.3
  p.216 / §4.1 p.48.
- The PLSZ `10` conflict (register table invalid vs. printed p.271 2x2) is
  recorded for Phase 29; the minimal `00` is unambiguous and does not block
  this phase.

### Profile-7 identity and CRAM seam

Profile 7 is `VS_PROFILE_DIRECT_LOAD_SH2_TILE`, named
`direct-load-sh2-tile-provisional`, built on profile 6 and adding the
colour-RAM window and the tile capability seam. `vs_vdp2_tile_profile_get`
reports capability, geometry and an `unavailable_features` mask and refuses
profiles 1-6 and unknown ids with the output unchanged.

`src/vdp2.c`/`.h` owns 2048 x 16-bit CRAM and the pure decode helpers. Word and
longword accesses are admitted; a byte access faults
`VS_GUEST_FAULT_CRAM_ACCESS_WIDTH`. A span that crosses the window end is not
routed to the seam and faults `VS_GUEST_FAULT_DATA_RANGE`; the direct seam
helper refuses the same span with `VS_GUEST_FAULT_CRAM_ACCESS_WIDTH`. A
word/long access while RAMCTL[13:12] !=
`00` faults `VS_GUEST_FAULT_CRAM_UNSUPPORTED`, and a misaligned MOV.W/MOV.L
reports the existing `VS_GUEST_FAULT_DATA_ALIGNMENT` from the CPU pre-check.
Every refusal changes no state. The mode-0 mirror is applied per half-word on
write, so it is visible on read-back; CRAM reads zero after reset and direct
load. The `tile_profile_cram_contract` public-API test proves CRAM-01/02/03 and
PROF-01/02.

### Debt disposition

- **WARNING-2 is closed** by the `Profile6InterruptState` negative-control class
  in `tests/qualification_evidence_contract.py`. It drives
  `validate_profile6_interrupt_state` with an independently authored literal
  11-key interrupt record; mutating any one of the nine numeric keys (+1) or
  the two string keys (`component`, `status`) to a wrong same-type value raises
  `evidence_profile6_interrupt_state_<key>`, missing/extra keys raise
  `_shape`, a wrong bool/float type raises the key error, and bad identities
  raise `_identity`. The DEBT-01 "seven fields" wording is satisfied by this
  superset 11-key record. No child, install, configure or native path is
  invoked.
- **WARNING-1 is mitigated and left open, not closed.** The new Phase 28 test is
  registered without a `UNIX` or `TARGET virtuasaturn-sh2-run` guard, so it runs
  on any host the build supports. It is reopened if a non-UNIX host is used or
  the registration guard changes; this residual is recorded, not claimed
  resolved.

### Counts and identities

The headless allowlist now has 51 entries and the native set still has 7. The
Phase 28 addition is `tile_profile_cram_contract`: the `REQUIRED`/`HEADLESS`
name, the `len(HEADLESS)` invariant and the prose count 46 -> 47 landed
with the test in Plan 28-01, along with the eight white-box
`#include "../src/vdp2.c"` additions. The Phase 29 addition is
`tile_plane_contract`: the `REQUIRED`/`HEADLESS` name, the `len(HEADLESS) == 48`
invariant and the prose count 47 -> 48 landed with the test in Plan 29-01. The
Phase 30 additions are `original_tile_game_contract` and
`tile_oracle_self_check`: both `REQUIRED`/`HEADLESS` names, the
`len(HEADLESS) == 50` invariant and the prose count 48 -> 50 landed with the
tests in Plans 30-01 and 30-02. The identity accounting now names
`src/vdp2.c`, `src/vdp2.h` and `docs/tile-profile.md` in the
`scripts/check.py` `files` list, the two Phase 30 Python test files, and
`src/vdp2.c`/`src/vdp2.h` in the installed `source_identities`; the copied
installed payload (`COPY_MANIFEST`) is unchanged. No time, size, tick-cap,
timeout or native-set bound was raised.

The Phase 31 addition is `tile_mutant_contract`: the `REQUIRED`/`HEADLESS`
name, the `len(HEADLESS) == 51` invariant, the `LOCK_GROUPS["vs_build_tree"]`
member that `check_lock_groups` requires of the registered `RESOURCE_LOCK`, and
the prose count 50 -> 51 landed with the test in Plan 31-01. The historical
Phase 28/29/30 phase-by-phase counts remain 46 -> 47 -> 48 -> 50. The new test
carries its own CTest TIMEOUT; no existing time, size, tick-cap or native-set
bound changed.

The Phase 30 evidence is headless and non-canonical. GUEST-01 and GUEST-02:
`original_tile_game_contract` observes an original SH-2 tile guest reaching the
literal SCX=0 frame and, after one accepted VBlank-IN, the SCX=1 frame, with
frame1(x) == frame0(x+1) for x in 0..318 (one dot LEFT). QUAL-01:
`tile_oracle_self_check` observes an independent Python cell-plane oracle,
sharing no code with the emulator, recomputing the same 320x224 frames from the
pinned register/CRAM/cell/PNT record; its self-check mutates one PNT word and
one cell row and requires disagreement, and it proves the 512-dot plane wrap at
SCX=511 on the full plane row. These establish only what those checks observe:
synthetic ticks, software-model frames, no Saturn hardware timing and no native
or installed qualification. The Phase 30 registration raised no time, size,
tick-cap or native-set bound.

The Phase 29 evidence is headless and non-canonical. The `tile_plane_contract`
observations — the PNT H/V flip literals, integer SCX/SCY 512x512 modulo wrap,
the tile-under-sprite composition at PRINA=1/PRISA=2, TVMD=0 black, BGON bit 0
transparent, atomic last-good retention on an unsupported tuple and the
seam-verified out-of-range refusal — establish only what those checks observe.
The profile-7 tile `unavailable_features` mask dropped its `RENDER` bit (it now
reports `HARDWARE_TIMING` only), the `vs_profile_get` machine string records the
available plane render, and `hardware_timing_qualified` stays 0.

The Phase 28 evidence is headless and non-canonical. The pinned contract, the
CRAM seam and the two debt controls establish only what their checks observe.

## Phase 31 proof and closure delta

This additive delta records Phase 31 (proof and closure), which closes v1.6.
Every observation below is a headless software predicate on the current
committed source; no native, canonical or hardware evidence is claimed.
Profiles 1-6 are byte-identical and no production struct, enum or function
signature changed. No time, size or tick-cap bound was raised.

### Installed tile branch de-scope

The installed tile branch was measured before deciding, and the measurement
forces a de-scope rather than an addition.

- **Measured payload, `build/headless`:** `actual` 221,037 B of the 262,144 B
  aggregate (`TOTAL_CAP`), leaving 41,107 B free; inventory `status` pass.
- **Measured payload, `build/headless-sanitize`:** `actual` 221,037 B of
  262,144 B, leaving 41,107 B free; inventory `status` pass.
- **Projected addition:** the owned generated original tile image
  `build/headless/fixtures/original-tile-game/program.bin` is 8,472 B, so
  copying it projects 229,509 B of 262,144 B, leaving 32,635 B free.
- **The unchanged guard rejects the addition.**
  `tests/qualification_evidence_contract.py` `test_copy_payload_cap_boundaries`
  enforces `total <= TOTAL_CAP - 40000` (222,144 B); 229,509 B exceeds it and
  32,635 B free is below the 40,000 B headroom. The 40,000 B guard, `FILE_CAP`,
  `TOTAL_CAP` and `COPY_MANIFEST` are unchanged.
- **Unchanged installed timings.** `--graphics-public-only` on
  `build/headless` measured 1.17 s wall (positive stage 0.548 s) and on
  `build/headless-sanitize` 4.14 s wall (positive stage 1.929 s); both status
  pass, and both remain under the unchanged 30 s `installed_graphics_public`
  CTest bound. No tile run was added, so these are the unchanged baseline
  timings.
- **QUAL-03 disposition: de-scoped.** The installed tile observation is not
  added in Phase 31. The headless `tile_plane_contract`,
  `tile_mutant_contract` and original tile guest checks remain the tile
  evidence. No consumer source, `graphics_public` signature, evidence fixture,
  cap or deadline changed; nothing in `tests/installed/graphics_consumer.c`,
  `tests/installed_consumer.py`, `tests/qualification_evidence_contract.py`,
  `CMakeLists.txt` or `tests/installed/CMakeLists.txt` was modified for it.

### Final gates and preservation digests

The final gates ran on the committed frozen source, not on a working tree. The
frozen-source digests were captured at the HEAD before the docs-only delta
commit, so `docs/qualification.md` and `.planning/ROADMAP.md` are excluded from
the digest list.

- Frozen HEAD: 0e6efd6b40f6c1e24e6850feafa3064f45266ef0
- CMakeLists.txt: blob b9d42f6aae407eb60a4496e18939aaf1b20bd5d1
- README.md: blob aa1e40953cc74e867ebbce5e7c6762794159112d
- scripts/check.py: blob 9e5f5681dac82d22b2987082864985aa648a048b
- tests/qualification_evidence_contract.py: blob db61634c1252a776756bcb2b0e89eac0bc46909e
- tests/tile_mutant_contract.py: blob 3a8bcc6359490f8ac4c1824d3e42ccca41124d7d
- tests/tile_plane_contract.c: blob da36285b095b4a2d86cd1be1c50926397c1915c7

- Mutant ladder: PASS — the baseline, twelve single-literal mutants and the
  compile-failure control ran on both builds. Inside the final gates
  `tile_mutant_contract` measured 8.22 s plain and 14.01 s sanitized
  (standalone 8.86 s / 17.08 s), each under the new test's own 90 s CTest
  TIMEOUT; a mutant that fails to compile is rejected, never counted as a
  pass.
- Installed tile branch: DE-SCOPED — the measured 229,509 B projection leaves
  32,635 B free against the unchanged 40,000 B headroom guard; see the
  `### Installed tile branch de-scope` subsection above for the payloads, the
  8,472 B image and the QUAL-03 disposition.
- Headless gate: PASS — `./scripts/check.sh --headless` on the frozen HEAD
  ran 51 registered tests (7 not run by name) with CTest 16.36 s inside the
  unchanged 300 s deadline; record
  `build/headless/headless-evidence.json`.
- Sanitizer gate: PASS — `./scripts/check.sh --headless --sanitize` on the
  frozen HEAD ran the same 51 registered tests (7 not run by name) with CTest
  32.14 s inside the unchanged 300 s deadline; record
  `build/headless-sanitize/headless-evidence.json`.
- Preservation: `git status --porcelain` was empty at the frozen HEAD and
  after the docs-only record commit; no tracked file changed between the gate
  run and the recorded digests.
- Docs-only delta commit: `b95cc5f88b32e11d22ceddd3d6a89301c05003c4` — it
  changes only `docs/qualification.md` and `.planning/ROADMAP.md` and its
  parent is the frozen HEAD above.

No time, size or tick-cap bound was raised. The 300 s headless deadline, the
58 s canonical deadline, the 40 s installed internal deadline, the 45 s
canonical installed CTest bound, the 30 s `installed_graphics_public` bound
and the three 200,000-tick caps are unchanged.

### Unobserved boundaries

The Phase 31 evidence is headless and non-canonical. These remain unobserved,
and no claim is made for them:

- native/AppKit behavior and canonical evidence;
- Saturn hardware timing;
- retail/firmware/disc boot;
- behavior under other host loads and on other hosts.

The evidence establishes only what the checks observe.

### Counts and identities

The headless allowlist has 51 entries and the native set still has 7. The
count ladder is 46 -> 47 -> 48 -> 50 -> 51: Phase 28 adds
`tile_profile_cram_contract` (46 -> 47), Phase 29 adds `tile_plane_contract`
(47 -> 48), Phase 30 adds `original_tile_game_contract` and
`tile_oracle_self_check` (48 -> 50), and Phase 31 adds `tile_mutant_contract`
(50 -> 51). The `REQUIRED`/`HEADLESS` name, the `len(HEADLESS) == 51`
invariant and the `LOCK_GROUPS["vs_build_tree"]` member landed with the test in
Plan 31-01; the copied installed payload (`COPY_MANIFEST`) is unchanged. The
`tests/tile_mutant_contract.py` identity-list entry and the `docs/qualification.md`
count paragraph are updated together. No time, size, tick-cap, timeout or
native-set bound was raised.

### Residuals

- `tile_mutant_contract` is in `REQUIRED`, so a canonical `--native` selection
  would run it against an AppKit-ON tree, where its harness refuses
  (`cache_not_headless`). This is the same accepted canonical-route residual as
  `profile6_mutant_contract`; native authority remains declined, so only the
  headless routes are claimed.
- The ladder's PNT decode mutants cover the palette low nibble, H-flip and
  character bits; the V-flip decode (`>> 11`) is owned by the render-flip
  mutants rather than a separate PNT-decode mutant. No surviving mutant was
  observed, but this is a narrower owning-case attribution than the other
  fields.
- The `--graphics-public-only` timing probe is not persisted to a record; the
  de-scope decision rests on the copied-payload measurement and the unchanged
  headroom guard.

## v1.6 audit closure

The two owed v1.6 audits are recorded in
[v1.6-AUDIT-CLOSURE.md](../.planning/milestones/v1.6-AUDIT-CLOSURE.md). It closes or
re-dispositions the security and Nyquist audits for Phases 28-31 with a per-phase
reason, maps each v1.6 requirement to its automated owner, and names the seam-only and
load-sensitive residuals with their triggers. The archived v1.6 milestone audit is not
rewritten.

## Phase 32 boundary and determinism delta

The v1.7 determinism floor adds a two-process replay with a one-byte mutation twin, a
no-mutable-globals lint, an irregular-partition check on the tile path, a versioned time
model, and a bounded fault stage/event ring. All evidence is headless and non-canonical.

- Headless count: 56. `determinism_replay` runs the tile, audio and interrupt public
  contracts twice in fresh processes and requires byte-identical stdout plus identical
  frame, PCM, CPU and interrupt digests; a one-byte mutation twin is rejected by the same
  comparison. `core_determinism_lint` fails on any writable file-scope data symbol in the
  core archive and on host clock/entropy/thread/float/atomic symbols in the six core
  sources; the host-only `src/headless.c` and `src/sh2_run.c` are excluded.
- Tile partition invariance: the tile contract runs under the regular 4096-tick path and
  an irregular 1/17/211/997/4096 cycle with identical frames, scroll and V-Blank counts.
- Fault history: `fault_history_contract` and the white-box ring case prove the fixed
  eight-event stage/event ring keeps the last eight in order and overwrites the oldest;
  the getter copies numeric state only and preserves caller storage on refusal. The
  `fault_history` array is printed in the diagnostic and tracer JSON and the tracer
  exact-key validator is updated; the `--interaction` schema-2 record is unchanged.
- Harness self-tests: `launch_guard_self_test` gates the launch-guard scan and its file
  checks, and the profile-6 ladder now carries the compile-failure control.
- Time model: `VS_TIME_MODEL_VERSION` is 1 and every graphics, raster and audio profile
  query reports it. The per-profile tick-to-frame table is published in
  [api-contract.md](api-contract.md).
- Process brakes: `verification_fingerprint.py` excludes planning prose from
  `covered_digest` and keeps a separate `plan_digest`; `bookkeeping_ratio.py` measures
  the milestone-wide ratio from `3d67d1c` against the 45% milestone-close rule; the
  gate record carries `invocation_id`, `commit_sha` and `VS_CHECK_RUN_ID`; retries are
  diagnosis-bounded. The measurements are recorded in
  [32-PROCESS-BRAKES.md](../.planning/phases/32-boundary-process-brakes-and-determinism-floor/32-PROCESS-BRAKES.md).
- Bounds: no time, size or tick bound is raised; each new test carries its own CTest
  timeout.
- Unobserved: native/AppKit behavior, Saturn hardware timing, retail/firmware/disc boot,
  other hosts and other host loads.

## Phase 33 visible frame artifact delta

The v1.7 visible frame artifact is a build-tree headless observation. A developer
runs `virtuasaturn-headless --frame IMAGE --profile 5|6|7|9|10|11|12 --ticks N --out PPM` to
write a 215,055-byte PPM P6 (the 15-byte `P6\n320 224\n255\n` header plus a
215,040-byte RGB24 payload) with a sidecar of at most 4,096 bytes. The sidecar
records `stride` as the source RGB555 row stride (640) and `ppm_row_bytes` as the
tightly packed P6 row (960 = width*3). An optional
`--wav WAV --profile 5` path writes S16 stereo at the existing 44,100 Hz host
label with the PCM data bounded at 65,536 bytes. The `--frame` CLI parser at
`src/headless.c:1530` now accepts 5, 6, 7, 9, 10, 11 or 12, and the usage strings at
`src/headless.c:1175` and `src/headless.c:1970` name `5|6|7|9|10|11|12`; profile 8 remains unadmitted.
All evidence is headless and non-canonical.

- Headless count: 57. `headless_frame_artifact` runs the CLI PPM path, the
  independent `frame_artifact_contract` comparator, the three typed controls and
  the optional WAV path; it carries `RESOURCE_LOCK vs_build_tree` and `TIMEOUT 30`.
- Bounds: the PPM pixel payload is at most 215,040 bytes and the total at most
  215,055 bytes; the sidecar is at most 4,096 bytes; the WAV `data` chunk is at
  most 65,536 bytes. The PPM tick budget stays at 2,097,152 and the WAV tick
  budget is 8,388,608. No time, size or tick bound is raised, and the CTest
  `TIMEOUT 30` stays.
- Pinned rule: RGB555 bit 15 is clear and the fields are B[14:10], G[9:5],
  R[4:0]; each channel converts as `c8 = (c5 << 3) | (c5 >> 2)`. The sidecar
  records `rgb555_to_8bit=bit_replication` and the rule string.
- Controls: `wrong-pixel` flips one payload byte, `truncated-frame` requires
  `VS_LIMIT_EXCEEDED` (4) for a one-byte-short capacity and rejects a
  215,039-byte payload, and `missing-frame` requires `VS_NOT_READY` (6) before
  any advance. Each control exits 1 with its typed detail. A zero tick budget
  with `--out` exits 1 with `frame_unavailable` and leaves no PPM or sidecar; a
  `--wav`-only zero-tick run writes an empty 44-byte bounded header and exits 0.
- Claim: the artifact is presentation, not correctness. It is build-local, is
  not installed or committed, and makes no release claim. The sidecar records
  `presentation_only=true` and `release_claim=false`, and the harness requires
  every artifact to be under the build tree, git-ignored and untracked. The CLI
  refuses output paths that resolve to the input image (including a
  differently-spelled, symlinked or hardlinked name) or to each other;
  confinement itself remains harness-enforced.
- Unobserved: native/AppKit behavior, Saturn hardware timing, retail, firmware
  and disc boot, other hosts and other host loads.

## Phase 34 research gate and profile-8 query delta

The seven indexed-sprite gate items are frozen in
[`34-GATE.md`](../.planning/phases/34-research-gate-profile-8-and-4bpp-indexed-draw/34-GATE.md)
with an opaque run ID, the frozen commit SHA and a citation or model-policy label
per item. The profile-8 query contract is public: `VS_PROFILE_DIRECT_LOAD_SH2_INDEXED`
and `vs_vdp1_sprite_profile_get` report the pinned indexed contract (raw-word
surface encoding, bank subset, tuple, ECD/SPD, CRAM write point and sample point).
- Headless count: 58. `sprite_profile_contract` is the 58th test, registered
  with `TIMEOUT 10` and the `sprite_profile_contract: PASS` expression; no time,
  size or tick bound is raised.
- Profile-8 draw (Plan 34-03): `CMDPMOD` admits only mode 0 (`0x0000`) or
  ECD=1 mode 0 (`0x0080`); `CMDCOLR` admits palette bits 10-4 with PR/CC and the
  low 4 bits zero; the 4bpp source decodes two pixels per byte high-nibble-left
  with one charged read per pixel and a `width*height/2` span; code 0 is
  transparent; end code 0xF is undrawn and ends a row on its second occurrence
  unless ECD=1; SPD=1 is refused; EWDR is pinned 0. The drawing surface holds
  the raw colour-bank word and composition resolves code!=0 live through
  `CRAM[bank*16+code]` to RGB555.
- `sprite_profile_contract` now also runs the indexed draw oracles: the literal
  pixel per bank, nibble order and palette-16 case; the transparency, end-code,
  ECD/SPD and admission-fault controls; `tile_marker_leak`;
  `profile7_preserved_frame`; `indexed_cram_live`; and `raster_sample_split`,
  which pins D-07 by check. The headless count stays 58; no test is added.
- The tile opacity marker is internal: the marked render returns 0x8000 for an
  opaque-black cell and 0x0000 for a transparent one, and no published word has
  bit 15 set. The tile plane is trigger-latched while the bitmap path is live
  per composition unit.
- The evidence is headless and non-canonical; hardware timing, retail, firmware
  and disc boot remain unqualified.

## Phase 35 priority and clipping delta

The profile-8 composition rule is now per pixel and clipping is available. The
headless count stays 58: `sprite_profile_contract` gains the priority and
clipping cases without a new registered test, and no product time, size or tick
bound is raised.
- `PRINA` admits 0-7 while `PRISA` stays fixed at 2; a reserved PRINA nibble
  faults at the composition trigger. `PRINA=0` is transparent.
- The larger 3-bit priority wins, an equal priority gives the sprite the tie,
  and a transparent layer falls through. Opaque black is the internal tile
  bit-15 marker and is masked before publication, so it is opaque, not
  transparent.
- The literal `PRINA=0/1/2/3` frames share one scene and coordinates and include
  the opaque-black case, so each priority rule has an owning pixel.
- Profile 8 clips signed `CMDXA`/`CMDYA` coordinates to the 512x256 drawing
  surface (0..511 x 0..255), stores only in-surface pixels and makes no
  out-of-surface write; one source read is charged per source pixel and one
  drawing write only per stored pixel. Profiles 1-7 keep the `GRAPHICS_RANGE`
  fault and their published frames.
- The profiles 1-7 preservation digest is unchanged at 0x13d34bad.
- The unobserved boundary remains native/AppKit, Saturn hardware timing and
  retail/firmware/disc boot. The evidence is headless and non-canonical.

Final gates: `./scripts/check.sh --headless` passed the 58-test selection (build
3.20 s, CTest 14.05 s) and `./scripts/check.sh --headless --sanitize` passed all
58 tests (build 6.32 s, CTest 31.49 s), including `tile_plane_contract`,
`graphics_profile_contract` and `sprite_profile_contract`. The measured
`sprite_profile_contract` runtime was 0.20 s headless and 0.83 s under the
sanitizer, so the CTest `TIMEOUT 10` is unchanged and no timeout was raised. The
uncommitted working-tree whitespace check is clean.

## Phase 36 original guest and independent oracle delta

The original profile-8 indexed/priority assembly guest reaches two literal
frames through the public C contract.
- The guest is an original, rights-cleared GNU-assembled SH-2 program built by
  the existing fixture builder path. It writes the pinned profile-8 tile and
  sprite tuple, four CRAM entries, one 4bpp character cell, one PNT cell and one
  8x1 indexed sprite, then drives FBCR 1 -> 2 -> 3 twice. It writes constants
  only and computes no expected pixel; every expected value lives in the C
  contract and the fixture manifest with the rule that implies it.
- Frame 0 is composed at `PRINA=1` (sprite above NBG0): row 0 x=0..3 are
  0x7c00, 0x001f, 0x7c00, 0x7c00. Frame 1 is composed at `PRINA=3` (NBG0 above
  the sprite) at identical coordinates: row 0 x=0..3 are 0x0000, 0x001f, 0x7c00,
  0x03e0. The `PRINA=3` row owns the opaque-black case at x=0 (CRAM[1]=0x0000
  beats the sprite) and the transparent fall-through at x=2 (the tile dot is 0,
  so the sprite shows). The two frames differ only at row 0 x=0 and x=3, so the
  indexed `palette*16+code` lookup, opaque black, transparency and the per-pixel
  comparator are falsifiable from one scene.
- The public C contract loads with `vs_instance_load_direct` and advances in
  chunks of at most 4096 ticks (the irregular partition cycles 1, 17, 211, 997
  and 4096). It captures both frames through `vs_instance_copy_video_frame`,
  checks the hand-authored literal rows, the 320x224/stride-640 geometry and the
  bit-15-clear publication, and emits one JSON line with both frame digests, the
  planned `priority` [1,3] and both observed ticks.
- The fixture carries a provenance manifest (source and linker SHA-256, the
  pinned GNU toolchain identity, recipe, memory contract, tuple and measured
  ticks). The builder assembles and links twice in separate output directories
  and requires identical ELF and raw-image digests; a changed source, linker,
  product identity, expected layout, observed measurement or recipe is a typed
  failure. The regular partition pins `first_frame_tick=401408` and
  `second_frame_tick=471816`; the irregular partition must produce the same
  frames but may observe a different tick by chunk quantization.
- Headless count: 59. `original_indexed_game_contract` is the 59th test,
  registered with `TIMEOUT 30`; the count moves deliberately 58 -> 59 for the one
  new registered test. No product time, size or tick bound is raised. The only
  non-product change is the registry-listing harness cap (64 KiB -> 72 KiB),
  which keeps the CTest json-v1 listing under the 128 KiB collector stream cap.
- Profiles 1-7 behavior and digests are preserved; the guest is profile-8-gated
  and additive. The fixture is original, rights-clean and never committed as a
  binary.

Final gate: `./scripts/check.sh --headless` passed the 59-test selection
(build 1.12 s, CTest 14.20 s), including `original_indexed_game_contract`
(0.40 s). The evidence is headless and non-canonical; native/AppKit, Saturn
hardware timing and retail/firmware/disc boot remain unqualified.

### Independent indexed/priority oracle (Plan 36-02)

`tests/fixtures/original-indexed-game/oracle.py` is a standard-library-only
independent reference for the same scene. It imports only `argparse`,
`hashlib`, `json`, `pathlib` and `sys`, shares no helper with the core, the C
contract or the runner, and reads only the files named on its command line. It
recomputes the PNT cell, 4bpp cell byte offset, `palette*16+dot` CRAM lookup,
the 8x1 indexed source nibbles, the in-surface test and the per-pixel priority
comparator with its own address arithmetic; no renderer output supplies an
expectation. The oracle validates every list shape and integer bound, rejects
duplicate JSON keys and refuses a malformed input before computing a frame.
- Frame 0 (`PRINA=1`) and frame 1 (`PRINA=3`) are byte-identical to the two
  143360-byte captures the guest contract writes through the public C contract.
  The oracle and the captures agree that the frames differ only at row 0 x=0
  and x=3; the transparent tile at x=2 falls through to the sprite in both.
- The `--self-check` TAP mutates one PNT row word (cell 16 `0x0100` ->
  `0x0101`) and one sprite source row word (`0x1011` -> `0x1111`) and requires
  each recomputed frame to disagree with the baseline. The registered
  `indexed_oracle_self_check` repeats both controls and adds a stale-vector
  control that flips one committed literal row value and requires
  `check_vectors_file` to report a difference, so a copied or stale expectation
  fails closed.
- `tests/fixtures/original-indexed-game/expected-vectors.json` is byte-for-byte
  reproducible from the oracle's deterministic `vectors_text`; the committed
  file carries the pinned input, both frame digests and literal rows, the frame
  relation and both mutation controls.
- Headless count: 60. `indexed_oracle_self_check` is the 60th test, registered
  with `TIMEOUT 30`; the count moves deliberately 59 -> 60 for the one new
  registered test. No product time, size or tick bound is raised. Profiles 1-7
  behavior and digests are preserved; the oracle is additive and profile-8
  scoped.
- Final gates: `./scripts/check.sh --headless` passed the 60-test selection
  (build 1.09 s, CTest 14.04 s), including `original_indexed_game_contract`
  (0.41 s) and `indexed_oracle_self_check` (0.67 s). The first
  `./scripts/check.sh --headless --sanitize` run failed only in the known
  pre-existing load-sensitive `original_graphics_game_contract` 10 s child
  (10.09 s); the authorized retry passed all 60 tests (build 1.08 s, CTest
  33.22 s), including `original_indexed_game_contract` (0.75 s) and
  `indexed_oracle_self_check` (0.88 s). The evidence is headless and
  non-canonical; native/AppKit, Saturn hardware timing and retail/firmware/disc
  boot remain unqualified.

## Phase 37 proof and closure delta

Phase 37 closes v1.7 on the frozen source at HEAD `eba2cf7` (no `src/` or
`include/` change in this plan). It records the mutant ladder, the final
headless and sanitizer gates, the preservation digests, the installed
fit-or-de-scope, the final indexed-frame PPM, the live bookkeeping ratio and the
unobserved boundary. The evidence is headless and non-canonical; it does not
substitute for canonical or native evidence.

### Mutant ladder

`tests/indexed_mutant_contract.py` is a permanent copy-tree ladder: sixteen
named-rule mutants over the eleven named profile-8 indexed/priority/clipping
rules, plus a compile-failure control. Every row names its owning TAP case and
requires that case to fail (`not ok N - <owning case>`) while the baseline copy
prints `sprite_profile_contract: PASS` first. A compile failure or child timeout
is a hard ladder failure and never counts as a passing mutant. The measured
plain ladder time is **11.35 s** and the sanitized ladder time is **21.28 s**;
the CTest `TIMEOUT` is **65 s** = `ceil(3 * 21.28 / 5) * 5`, at least 3x the
slowest measured run.

### Final gates

Headless count: 61. The deliberate 60 -> 61 update registers
`indexed_mutant_contract`; no other test is added. `./scripts/check.sh
--headless` passed the 61-test selection (build **1.29 s**, CTest **31.31 s**)
and `./scripts/check.sh --headless --sanitize` passed all 61 tests (build
**1.04 s**, CTest **52.96 s**). The first sanitizer run failed only in the known
pre-existing load-sensitive `original_graphics_game_contract` 10 s child
(10.12 s); the authorized retry passed all 61 tests. `indexed_mutant_contract`,
`sprite_profile_contract`, `original_indexed_game_contract` and
`indexed_oracle_self_check` passed in both runs. No time, size or tick bound is
raised; the 300 s headless deadline, the 58 s canonical deadline and every
per-test CTest timeout are unchanged.

### Preservation digests

The profiles 1-7 preservation digest is unchanged at **0x13d34bad**, asserted by
the passing `sprite_profile_contract#preservation_digest` case with a second
computation equal to the first. The digest covers profiles 1-7 only. Profile-8
behavior is unchanged and no separate profile-8 digest is claimed.

### Installed fit-or-de-scope

The installed inventory is measured read-only (`--inventory-only`, no child, no
install) on `build/headless` and `build/headless-sanitize`; both report
**actual 221,037 B** of the **262,144 B** cap. That leaves **free 41,107 B** and
a **guard slack of 1,107 B** against the **40,000 B** guard. The indexed fixture
`program.bin` is **1,612 B**, so adding it would project **projected total
222,649 B**, **projected free 39,495 B** and a **505 B shortfall** against the
40,000 B guard. The disposition is an exact measured de-scope: no installed
branch is added, and the 262,144 B cap and 40,000 B guard are unchanged. No
bound is raised.

### Final indexed-frame PPM

`scripts/indexed_frame_ppm.py` converts the original guest fixture's captured
`frame1.rgb555` (143,360 B, bit 15 clear) through the pinned bit-replication
rule to the final PPM at `build/headless/evidence/indexed-frame.ppm`. It is
**215,055 bytes** (15-byte `P6\n320 224\n255\n` header plus a 215,040-byte
RGB24 payload) with SHA-256
`66bc543f54776eb4df610850ab66f9828b621338b090e25b7f0e9057dfb272b8`. The
converter requires its output to resolve under the build tree and refuses a
symlinked output path or an output outside `build/`; it reads its capture from
any regular non-symlink file and does not confine the capture path. It validates
the capture size and bit-15-clear words, writes via a temporary file and
`os.replace`, removes a partial file on failure, and re-reads the written
artifact so the reported byte count and SHA-256 describe the file on disk. The
artifact is presentation-only, build-local, git-ignored and untracked; it is
never installed or committed and makes no correctness or release claim.

### Live milestone-wide bookkeeping ratio

The live milestone-wide bookkeeping ratio is measured from `3d67d1c` at the gate
HEAD `eba2cf7`: **total 128** non-merge commits, **bookkeeping 53**, **ratio
41.41%**, limit **45%**, status **pass**. The endpoint is stated because the
counts grow with later commits (at the final HEAD `720cf3c` the same command
reports 130/54/41.54%); the recorded numbers describe the gate HEAD. The 45%
limit is the milestone-close rule; it is recorded as measured and is not
changed.

### Residuals

- **Canonical cache guard (WR-01).** `indexed_mutant_contract` is in `REQUIRED`
  and `HEADLESS`, but its harness (like `tile_mutant_contract` and the earlier
  `profile6_mutant_contract`) requires `VS_ENABLE_APPKIT:BOOL=OFF` and
  `VS_ENABLE_NATIVE_TESTS:BOOL=OFF` in the build cache and exits
  `cache_not_headless` otherwise. On macOS the canonical `native`/`sanitize`
  configure sets both `ON`, so a future authorized canonical run would fail at
  this test before observing any native behavior. This is accepted debt, not a headless
  failure: only the headless routes are claimed and the canonical route is not
  run. Trigger: native authority, or a headless-only classification that
  excludes the harness from the canonical selection; closing it changes what
  the canonical selection runs, so it waits for that authority.
- **Canonical sanitizer deadline (WR-02).** The Phase 37 sanitizer CTest stage
  measured **52.96 s** for 61 tests, up from the 60-test Phase 36 retry baseline
  of **33.22 s**; the new ladder alone is **21.28 s** sanitized. The canonical
  sanitizer selection is a superset of the headless selection at the same
  parallel level, so its CTest stage is at least 52.96 s. `CANONICAL_DEADLINE`
  is **58 s** and covers the build and CTest stages together, so a future
  authorized canonical sanitizer run has only about 5 s left for its build and
  native tests and may fail `overall_deadline`. The deadline is unchanged, not
  raised.
  Trigger: native authority; measure the canonical run then and re-baseline the
  deadline through the owner's decision process if it is exceeded.
- **PPM converter coverage (IN-02).** `scripts/indexed_frame_ppm.py` has no
  automated headless coverage; it is a one-shot presentation tool, and the
  pinned RGB555-to-RGB24 rule is independently asserted by
  `frame_artifact_contract`. Adding a converter contract would deliberately move
  the headless count 61 -> 62 and was not taken in this fix pass.

### Unobserved boundary

The unobserved boundary is native/AppKit behavior, Saturn hardware timing,
retail/firmware/disc boot and other hosts and host loads. No claim is made for
any of them, and the headless evidence above is non-canonical.

## Phase 38 research gate, truth-up and profile-9 delta

### Phase 38 sanitizer load record

The pre-existing `original_graphics_game_contract` sanitizer test was measured
both in isolation and under the full sanitizer gate on an idle host on
2026-12-10. The isolated focused run (`ctest --test-dir build/headless-sanitize
-R '^original_graphics_game_contract$'`) recorded a per-test time of **11.39 s**.
The full `./scripts/check.sh --headless --sanitize` gate recorded **11.69 s**
for the same test and a CTest stage of **51.66 s** of the 58 s canonical
deadline (invocation `589c19d2496f4121aa7d9c82dc4357f2`, 61 tests). The child's
internal 10 s deadline, the CTest `TIMEOUT 30`, the 58 s canonical deadline and
the 300 s headless deadline are unchanged. No time, size or tick bound is
raised.

The known trigger is parallel CTest load: at `CTEST_PARALLEL=4` the sanitizer
ladder (`indexed_mutant_contract`, `tile_mutant_contract`,
`profile6_mutant_contract`) can overlap the child and drive it toward its 10 s
internal deadline. On this run the contention did not reproduce: the test
passed both isolated and loaded and the aggregate stayed under 58 s, so the
minimum scheduling isolation was not applied. `CMakeLists.txt` keeps the test
property as `set_tests_properties(original_graphics_game_contract PROPERTIES
TIMEOUT 30)` with no `RUN_SERIAL`. If the contention reproduces later, the
minimum isolation is `RUN_SERIAL TRUE` on this one test, and the aggregate must
still stay under 58 s.

### Phase 38 same-cycle ordering contract (model policy)

The fixed per-tick loop order in `vs_instance_advance` (`src/core.c:2337-2393`)
is: input delivery, SCU transfer (shared), SMPC completion (direct-load),
synthetic raster/SCU tick, interrupt delivery, CPU step, graphics device step,
diagnostic tick increment, audio frame clock (profile 5), frame publication
quantum (profile 3). This order is model policy, not hardware timing.

Open same-cycle cross-device questions are labelled [U]: ordering between a VDP2
register write, a raster event and an SCU DMA start at the same cycle; bus
arbitration between the two SH-2s, the SCU and the VDPs; and VDP1 draw completion
versus a CPU write at the same cycle. None is observed by the current gate. This
section changes no behavior.

### Phase 38 headless count

Headless count: 62. The deliberate 61 -> 62 update registers
`command_profile_contract`, the profile-9 command-record and per-sprite priority
query contract, with `TIMEOUT 10` and the `command_profile_contract: PASS`
expression; no other test is added. The new test asserts the profile-9 enum value
and exact name, every gate-pinned query field, the required-pointer-first refusal
with caller storage preserved, the profile-8-only sprite-query refusal, the
profile-8 inheritance, and the profiles 1-7 preservation digest `0x13d34bad`.
No time, size or tick bound is raised: the 300 s headless deadline, the 58 s
canonical deadline and every per-test CTest timeout are unchanged.

The unobserved boundary remains native/AppKit behavior, Saturn hardware timing,
retail/firmware/disc boot, and other hosts and host loads.

## Phase 49 proof and closure delta

Phase 49 admits profile 9 to the build-tree `--frame` CLI and closes the v1.8
profile-9 work. The phase-local
[49-PROOF.md](../.planning/phases/49-proof-and-closure/49-PROOF.md) indexes the
Phase 48 guest, the independent oracle and its self-check, the 17-row mutant
ladder with its two recorded equivalents, and the Phase 49 frame against the
frozen `38-GATE.md` rows 1-17. No machine capability is added, profiles 1-8 are
untouched, and no bound is raised. All evidence is headless and non-canonical.

- **Frame identity.** `virtuasaturn-headless --frame
  <fixture>/program.bin --profile 9 --out <PPM>` publishes the guest's `control`
  scene at tick **401408**, frame_id **1**, as a **215,055-byte** PPM (15-byte
  `P6\n320 224\n255\n` header plus a 215,040-byte RGB24 payload) with SHA-256
  `8164fb9791615f8961dc7efaa3edac7b1e1179626a41fcb2ad560306f7d72db5`. The
  143,360-byte RGB555 capture has SHA-256
  `3a899c3f5e41749eeaf7e3a75df9684374f9da31f2b45350533188df30831cfa`, the same
  digest as the oracle's `control` vector; the registered `headless_frame_artifact`
  test independently inverts the PPM back to RGB555 and compares that digest.
- **Frame scope.** `--frame --profile 9` pins only the `control` scene; scenes
  2-6 are covered by `original_command_game_contract` and
  `command_oracle_self_check`, not by `--frame`.
- **Headless count: 65.** The admission extends the existing
  `headless_frame_artifact` registration; no new test is registered and the
  normalized CTest registry is unchanged. The 300 s headless deadline, the 58 s
  canonical deadline and every per-test CTest timeout are unchanged.
- **Refusals preserved.** Profile 8, `--wav` with profile 9 and the input flags
  with profile 9 each exit 2 with usage; profiles 1-8 behavior is unchanged.
- **Installed budget.** The installed inventory is measured read-only
  (`--inventory-only`, no child, no install) on `build/headless` and
  `build/headless-sanitize`; both report **actual 221,370 B** of the
  **262,144 B** cap, leaving **free 40,774 B** and **774 B guard slack** against
  the **40,000 B** guard. The headless CLI is not in `COPY_MANIFEST` and is not
  an `install(TARGETS ...)` member, and the command fixture is not installed, so
  the profile-9 admission consumes **zero** installed slack. Adding the 5,320 B
  `program.bin` to the manifest would project **226,690 B actual**, **35,454 B
  free** and a **4,546 B shortfall**; that addition is not taken and is the
  recorded measured de-scope. The 262,144 B cap and the 40,000 B guard are
  unchanged. The Phase 37 figure of 221,037 B / 1,107 B slack is superseded.
- **Unobserved boundary.** Native/AppKit behavior, Saturn hardware timing,
  retail/firmware/disc boot, and other hosts and host loads are not observed.
  No claim is made for any of them, and the evidence above is non-canonical.

## Phase 51 core reach delta

Phase 51 admits profiles 6-9 to the shipped Linux x86_64 libretro core behind the
`virtuasaturn_profile` core option (values `5`-`9`, default profile 5), ships the
profile-9 `command-demo.vsimg` in the tarball, and updates the five-document
limits contract. No machine capability changes and profiles 1-10 keep their
behavior; the libretro core is Linux-only and is exercised by the pinned Docker
smoke, not the canonical headless selection.

- **Headless gate.** `./scripts/check.sh --headless` passed (configure **0.36 s**,
  build **1.34 s**, CTest **65.58 s**, 65 tests). This phase registers no new
  canonical test. The 300 s headless deadline, the 58 s canonical deadline and
  every per-test CTest timeout are unchanged.
- **Installed budget.** The installed inventory is measured read-only
  (`--inventory-only`, no child, no install) on `build/headless`; it reports
  **actual 221,370 B** of the **262,144 B** cap, leaving **free 40,774 B** and
  **774 B guard slack** against the **40,000 B** guard. The second demo
  `command-demo.vsimg` (2,144 B) and the profile 6-8 fixtures are not in
  `COPY_MANIFEST` and are not installed, so the demo consumes **zero** installed
  slack. The 262,144 B cap and the 40,000 B guard are unchanged, and the Phase 49
  figures (221,370 B actual / 40,774 B free / 774 B slack) still hold.
- **Sanitizer measurement.** The canonical sanitizer route is not run (no native
  authority), and this phase adds no canonical test, so the canonical selection
  composition is unchanged. The present `build/headless-sanitize` tree was
  measured with `./scripts/check.sh --headless --sanitize`: its CTest stage was
  **77.61 s** then **94.38 s** across two invocations, each failing one
  pre-existing load-sensitive test under parallel CTest
  (`qualification_evidence_contract` `copy_changed` on `CMakeCache.txt`, then
  `original_graphics_game_contract` `child_timeout`); both pass in isolation.
  These are non-canonical measurements, and the 58 s canonical deadline is not
  re-baselined here.
- **Unobserved boundary.** Native/AppKit behavior, Saturn hardware timing,
  retail/firmware/disc boot, and other hosts and host loads are not observed.
  No claim is made for any of them, and the evidence above is non-canonical.

## Phase 52 address-error contract delta

Phase 52 pins the SH-2 address-error contract in
[address-error-contract.md](address-error-contract.md) and appends profile 10 as an
identity-only profile built on profile 9. No fault routing is implemented; Phase 53
routes vector 9. Profiles 1-7 keep their recorded preservation digest, profiles 8-9
keep their exact-field assertions, and all of profiles 1-9 keep their terminal-fault
behavior; the canonical sanitizer selection composition is unchanged because this
phase adds no canonical test (the headless count stays 65).

- **Contract gate.** `tests/qualification_evidence_contract.py`'s
  `test_address_error_contract` pins the record's `[S]`/`[P]`/`[U]` labels and its
  facts, including the vector 9 → `VBR+0x24` and vector 10 → `VBR+0x28`
  associations, the SR-at-`SP-4`/PC-at-`SP-8` frame association with SR-then-PC
  write order, the delay-slot rule, the address-error-only SR policy (with
  interrupt entry setting the SR I field) and the unobserved rows.
  `docs/api-contract.md` cross-references the record without losing its pinned
  phrases.
- **Profile-10 identity.** Profile 10 resolves as
  `direct-load-sh2-address-error-provisional` through the public header, core and C
  test, inherits profile 9 through the tile/indexed/command predicates, and is still
  refused by the exact-8 sprite and exact-9 command queries with caller storage
  preserved. Every unknown-id test literal moved from 10 to 11 (in
  `tests/profile6_contract.c` `p6_unknown_ids` and
  `tests/command_profile_contract.c` `check_query_contract`); literal 99 stays.
- **Preservation anchors.** The profiles 1-7 preservation digest stays `0x13d34bad`
  and the terminal-fault tests stay green.
- **Headless gate.** `./scripts/check.sh --headless` passed 65 of 65 tests (configure
  **0.79 s**, build **3.58 s**, CTest **107.43 s** of the 300 s headless deadline).
  This phase registers no new canonical test. The 300 s headless deadline, the 58 s
  canonical deadline and every per-test CTest timeout are unchanged.
- **Installed budget.** The installed inventory is measured read-only
  (`--inventory-only`, no child, no install) on `build/headless`. It reports the
  measured copy-set actual against the **262,144 B** cap, with the unchanged
  **40,000 B** guard. The copy-set actual is unchanged from the **221,370 B**
  baseline (delta **0 B**) because no `COPY_MANIFEST` file changed; `src/core.c`,
  `include/virtuasaturn/core.h` and the C tests are outside the copy set. The
  262,144 B cap and the 40,000 B guard are unchanged and are not raised.

Actual: 221,370 B
Free: 40,774 B
Guard slack: 774 B

- **Unobserved boundary.** Native/AppKit behavior, Saturn hardware timing, DMA
  address-error delivery at vector 10, SH7095 versus SH7604 differences, the
  slot rule after a not-taken BF/S or BT/S, retail/firmware/disc boot, and other
  hosts and host loads are not observed. No claim is made for any of them, and the
  evidence above is non-canonical.

## Phase 53 address-error delivery delta

Phase 53 implements the recoverable address-error routing the Phase 52 contract
pinned. Profile 10 delivers the SH-2 address-error vector 9 at `VBR+0x24` for
the four data and fetch alignment and range kinds; profiles 1-9 keep their typed
terminal fault, and vector 10 (DMA address error) stays recorded and unrouted.
Profile 10 is admitted to `--frame`; the libretro selector stays profiles 5-9 and
no shipped limit changes.

- **Routing.** At the Phase 53 delta, `vs_core_address_error_routing` opened only
  for `VS_PROFILE_DIRECT_LOAD_SH2_ADDRESS_ERROR` (profile 10); Phase 58 extends it
  to profile 11 (see the Phase 58 delta). The four `src/sh2.c`
  fault sites divert to `sh2_try_address_error`, which enters `VBR+0x24`, applies
  the address-error `S=1`/`T=0` transform only after a successful entry, and
  returns without recording a second fault when delivery is refused.
  Device-specific data refusals (the VDP2 reserved-value mask and SMPC protocol
  errors) are typed `DATA_RANGE`, so they stay terminal instead of entering the
  vector-9 handler.
- **Contract rules.** The faulting access never commits; a data fault saves the
  faulting instruction address, a fetch fault saves the faulting fetch address,
  and a fault in a delay slot saves the latched branch target; the frame stores
  SR at `SP-4` and PC at `SP-8` with SR-then-PC write order; `RTE` restores the
  saved PC so a fixing handler retries the instruction.
- **Proof.** An original profile-10 guest at
  `tests/fixtures/original-address-error/` recovers from data alignment, data
  range and fetch faults and renders a post-recovery tile frame; an independent
  manual-derived Python oracle pins the vector, saved PC, stack order and
  delay-slot target; and a seven-mutant ladder kills each named rule on its owning
  TAP case. `address_error_guest_proof`, `address_error_oracle_self_check` and
  `address_error_mutant_contract` are registered CTests.
- **Preservation anchors.** The profiles 1-7 preservation digest stays
  `0x13d34bad`; profiles 1-9 keep their terminal-fault behavior; and the
  automated `vector_address` mutant (VBR+`0x24` -> VBR+`0x20`) enforces the
  vector-9 delivery address by failing its owning TAP case. Vector 10 stays
  unrouted: the `0x28` offset literal is absent from `src/sh2.c`, but that is a
  manual pre-merge check, not a CTest gate. Its baseline is `[HEAD=0 EXPECT==0]`:
  `grep -v '^#' src/sh2.c | grep -c '0x28'` is 0 at HEAD, and changing the
  helper's `UINT32_C(0x24)` to `UINT32_C(0x28)` makes the count 1 and turns the
  manual check red.
- **Headless gate.** `./scripts/check.sh --headless` passed all 68 tests (configure
  **0.77 s**, build **3.42 s**, CTest **133.72 s** of the 300 s headless
  deadline; a prior run on the same tree measured **164.20 s**). The 58 s
  canonical deadline and every per-test CTest timeout are unchanged.
- **Installed budget.** The installed inventory is measured read-only
  (`--inventory-only`, no child, no install) on `build/headless` and
  `build/headless-sanitize`; both report **actual 221,370 B** of the unchanged
  **262,144 B** cap, leaving **free 40,774 B** and **774 B guard slack** against
  the **40,000 B** guard. The delta is **0 B** from the **221,370 B** baseline
  because `COPY_MANIFEST` is a fixed allow-list and the new sources, tests and
  fixtures are outside it.

Actual: 221,370 B
Free: 40,774 B
Guard slack: 774 B

- **Canonical sanitizer composition.** The canonical sanitizer composition
  (non-headless `--sanitize`) is unobserved: on this Darwin host the canonical
  route needs current native authority, which is not claimed, so no canonical
  measurement is made and no bound is raised. The authorized headless sanitizer
  `./scripts/check.sh --headless --sanitize` is a non-canonical measurement: it
  configured in **0.81 s**, built in **19.55 s**, and ran CTest in **269.88 s**
  of the unchanged 300 s headless deadline with 67 of 68 tests passing.
  `original_graphics_game_contract` hit `child_timeout` under sanitize on this
  loaded host; it passes in the non-sanitize headless selection. No cap, guard
  or deadline is raised.
- **Unobserved boundary.** Native/AppKit behavior, Saturn hardware timing, DMA
  address-error delivery at vector 10, SH7095 versus SH7604 differences, the
  slot rule after a not-taken BF/S or BT/S, retail/firmware/disc boot, and other
  hosts and host loads are not observed. No claim is made for any of them, and
  the evidence above is non-canonical.

## Phase 58 NBG1 contract delta

Phase 58 pins the NBG1 16-colour cell-plane contract in
[nbg1-profile.md](nbg1-profile.md) before any oracle exists and appends profile
11 as an identity-only profile built on profile 10. No NBG1 rendering is
implemented; the render lands in a later phase. Profiles 1-10 keep their
recorded digests, exact-field assertions and terminal-fault behavior, the
headless count stays 68, and no bound is raised.

- **Contract.** The NBG1 contract is pinned in
  [nbg1-profile.md](nbg1-profile.md), where every row carries a `[S]` source
  fact, `[I]` project model policy or `[U]` unknown label: CHCTLA fields, the
  CHCTLB exclusion, the display conflicts, PNCN1, MPABN1/MPCDN1/MPOFN, the
  `0x2000` map unit, the shared NBG0 character base, the 11.8 scroll, zoom
  pinned at 1.0, the PRINA field split, the tie order, `BGON` `N1ON`/`N1TPON`,
  the cycle codes and candidate tuple, the `src/core.c:1657` `PRINA > 7`
  exception site (named, not implemented), and the typed refusals. The candidate
  tuple's hardware behaviour is `[U]`. `test_nbg1_contract` inside the existing
  `qualification_evidence_contract` CTest pins the required tokens and
  associations, so the contract cannot drift without failing the gate.
- **Profile-11 identity.** Profile 11 resolves as
  `direct-load-sh2-nbg1-provisional` through the public header, core and C test,
  is built on profile 10, and joins the SH-2, tile, indexed and command
  predicates. Profile 11 inherits the profile-10 vector-9 address-error delivery
  at `VBR+0x24`: the original address-error guest recovers on profile 11 with
  the profile-10 sentinels, while profiles 1-9 keep the typed terminal fault.
  The exact-8 sprite and exact-9 command queries refuse profile 11 with caller
  storage preserved. The unknown-id test literals moved from 11 to 12 (literal
  99 stays). Profile 11 is admitted to `--frame`, with profile 12 as the
  out-of-set refusal and a PPM byte-identical to profile 10; the libretro
  selector stays profiles 5-9.
- **Preservation anchors.** The profiles 1-7 preservation digest stays
  `0x13d34bad`; profiles 8, 9 and 10 keep their exact-field assertions, the
  recorded profile-10 frame digest and the profile-10 address-error recovery
  tracer.
- **Headless gate.** `./scripts/check.sh --headless` passed all 68 tests
  (configure **0.41 s**, build **1.63 s**, CTest **56.19 s** of the unchanged
  300 s headless deadline). The authorized headless sanitize measurement
  configured in **0.44 s**, built in **12.00 s**, and ran CTest in **127.57 s**
  with 67 of 68 passing: one `child_timeout` on
  `original_graphics_game_contract` under sanitize, which passes in the
  non-sanitize selection. The 300 s bound is unchanged, the 58 s canonical
  deadline is unchanged, and every per-test CTest timeout is unchanged.
- **Installed budget.** The installed inventory is measured read-only
  (`--inventory-only`, no child, no install) on `build/headless`. It reports the
  measured copy-set actual of **221,370 B** against the **262,144 B** cap with
  the unchanged **40,000 B** guard, leaving **free 40,774 B** and **774 B guard
  slack**. The delta is **0 B** from the **221,370 B** baseline because no
  `COPY_MANIFEST` file changed; `src/core.c` and `include/virtuasaturn/core.h`
  are digest-only identities in the installed source set, so NBG1 core growth
  costs 0 B of the guard. The 262,144 B cap and the 40,000 B guard are unchanged
  and are not raised.

Actual: 221,370 B
Free: 40,774 B
Guard slack: 774 B

- **Canonical sanitizer composition.** The canonical sanitizer composition is
  unobserved: the non-headless `--sanitize` route needs current native
  authority, which is not claimed, so no canonical measurement is made and no
  bound is raised. The last canonical measurement was 52.96 s at 61 tests; it is
  history only, and no headroom is claimed or inferred from the headless
  sanitize number. No cap, guard or deadline is raised.
- **Unobserved boundary.** Native/AppKit behavior, Saturn hardware timing, DMA
  address-error delivery at vector 10, SH7095 versus SH7604 differences, retail,
  firmware and disc boot, and other hosts and host loads are not observed. No
  claim is made for any of them, and the evidence above is non-canonical.

## Phase 59 NBG1 render delta

Phase 59 implements the NBG1 16-colour cell plane the Phase 58 contract pinned,
adds independent scroll and the three-layer comparator, and proves the scoped
`PRINA` exception. Profiles 1-10 keep their recorded digests, exact-field
assertions and terminal-fault behavior; the headless count stays 68 tests and no
bound is raised.

- **Render.** NBG1 renders a 16-colour cell plane from its own PNT base
  (`((MPABN1 & 0x3F) + ((MPOFN >> 4) & 7)) * 0x2000`, so map 1 reads `0x2000`)
  with independent 11.8 scroll from `SCXIN1`/`SCYIN1` and the 511-dot wrap. The
  plane is pre-rendered into a fixed third marked buffer at the `FBCR=3` trigger
  and reads the NBG1 scroll words, not `SCXIN0`/`SCYIN0`.
- **Comparator.** The three-layer comparator is `Sprite > NBG0 > NBG1`: the
  larger 3-bit priority wins, an equal priority keeps the earlier plane, and
  priority 0 is transparent. `PRINA` bits 10-8 carry the NBG1 priority and bits
  2-0 the NBG0 priority; the two fields are compared individually and the whole
  word is never compared. The pick reduces to the two-layer result when `N1ON`
  is off or the NBG1 priority is 0.
- **Admission and refusal.** The dual-plane tuple requires CYCA0L `0x0415` and
  CYCA0U `0xEFFF` with `BGON` `0x0002`/`0x0003` when `N1ON=1`. The admitted
  dual-plane `PRINA` word satisfies `(word & ~0x0707) == 0` on profile 11 only;
  profiles 8/9 keep the two-layer helper and the whole-word `PRINA > 7` refusal.
  The two appended fault kinds are values 25/26 at stage `GRAPHICS`, named
  `graphics_nbg1_mode` and `graphics_nbg1_conflict`, reported at the composition
  trigger with the last good frame retained.
- **Preservation.** The profiles 1-7 preservation digest stays `0x13d34bad`;
  profile 8 is preserved by its literal frames and the whole-word `PRINA`
  refusal, profile 10 keeps its recorded PPM, and the profile-11 PPM remains
  byte-identical to profile 10. The copied profile-11 dual-plane frame is
  recorded as the deterministic FNV-1a literal `0x0dd5e4ea`, asserted twice and
  beside the literal pixel anchors in `sprite_profile_contract`.
- **Headless gate.** `./scripts/check.sh --headless` passed all 68 tests
  (configure **0.27 s**, build **1.33 s**, CTest **70.37 s** of the unchanged
  300 s headless deadline). The authorized headless sanitize measurement
  configured in **0.30 s**, built in **5.19 s**, and ran CTest in **110.90 s**
  with 67 of 68 passing: one `child_timeout` on
  `original_graphics_game_contract` under sanitize, which passes in the
  non-sanitize selection. The 300 s bound is unchanged, the 58 s canonical
  deadline is unchanged, and every per-test CTest timeout is unchanged.
- **Canonical sanitizer composition.** The canonical sanitizer composition is
  unobserved: the non-headless `--sanitize` route needs current native
  authority, which is not claimed, so no canonical measurement is made and no
  bound is raised. No headroom is claimed or inferred from the headless
  sanitize number, and no cap, guard or deadline is raised.
- **Unobserved boundary.** Native/AppKit behavior, Saturn hardware timing and
  the behaviour of the `0x0415`/`0xEFFF` cycle tuple, SH7095 versus SH7604
  differences, retail, firmware and disc boot, and other hosts and host loads
  are not observed. No claim is made for any of them, and the evidence above is
  non-canonical.

## Phase 60 NBG1 proof delta

Phase 60 proves the NBG1 render independently of the renderer: an original
dual-plane guest drives both planes through the public C contract, an
independent oracle recomputes every frame from its own arithmetic, and a
twelve-mutant ladder kills each named rule. Marked per-plane frames and a
`--frame --profile 11` PPM inversion are recorded with digests. Profiles 1-10
keep their recorded digests, and the headless count moves to 71 tests by
addition only.

- **Guest.** The original dual-plane guest composes seven frames through the
  public C contract — map base 1 and 3, independent NBG1 scroll 0 and 8, the
  equal-priority tie, `N1ON` off and the `PRINA` field split — and reaches the
  pinned terminal frame `priority_nbg1`. The fixture assembles reproducibly,
  records its provenance and carries seven negative admission controls.
- **Independent oracle.** The independent oracle recomputes every frame byte
  from its own PNT/CRAM arithmetic, shares no code with the emulator and
  cross-checks all seven guest captures byte for byte. Its mutating self-check
  rejects seven named rule flips plus a stale committed literal, so both the
  oracle arithmetic and its committed vectors can fail.
- **Mutant ladder.** The copy-tree ladder applies 12 named mutants — map unit,
  PNT base, scroll source, scroll y word, both `PRINA` field shifts, the `N1ON`
  enable, both tie comparisons, the `PRINA` exception scope and the two typed
  refusals — behind a shared compile-failure control and a passing unpatched
  baseline. Each mutant compiles and fails its owning TAP case; a survivor or a
  compile failure is a hard failure.
- **Marked per-plane frames.** The oracle records the final scene's marked
  NBG0 and NBG1 digests, `d34e04588e119e645f1dc53784322f7a7365fdad80244f1a11c45bcff39bfb77`
  and `03bff53323c891c96c38cb39daaba92531ed2d98fbe5d4373b289f1aa884d4b7`. The
  marked bit-15 frame distinguishes an opaque dot from a transparent one. The
  fixture has no opaque-black (`0x0000`) CRAM entry, so an opaque-black dot is a
  representational property of the marked frame, not an exercised case.
- **PPM inversion.** `--frame --profile 11` presents the first published
  `map_base_1` frame, and inverting the bit-replication PPM recovers an RGB555
  frame whose SHA-256 equals the oracle's composed `map_base_1` digest
  `3046a3342ddf07ccc40d37a85e3b9196c30fad880fafe503c8726319f0743b8a`. The
  profile-11 PPM SHA-256 is
  `00336c47d0df68e258ba5993335b22137ac688cf8874fb8a291c80f85a374476`.
- **Final frame.** The seven composed frame digests end at `priority_nbg1`
  `2d38cac0e94516076de252e3abfa98bb6bfd0123c63f7cd029ebcf1a69cd15ac`.
- **Preservation.** Profiles 1-10 keep their recorded digests and
  terminal-fault behavior: the profiles 1-7 preservation digest stays
  `0x13d34bad`, profile 8 keeps its literal frames and whole-word `PRINA`
  refusal, profile 10 keeps its recorded PPM, and profiles 1-9 keep their
  terminal-fault behavior. The 300 s bound is unchanged, the 58 s canonical
  deadline is unchanged, and every pre-existing per-test CTest timeout is
  unchanged.
- **Headless gate.** `./scripts/check.sh --headless` recorded
  `headless: 71 of 71 passed` (configure **0.70 s**, build **2.72 s**, CTest
  **149.62 s** of the unchanged 300 s headless deadline). The three new tests
  are the guest contract, the oracle self-check and the mutant ladder, all
  added by addition.
- **Sanitize measurement.** The headless sanitize selection was measured twice
  under sustained external host load, and both runs breached the unchanged
  300 s bound. The first completed 70 of 71 tests in **300.94 s** (load average
  about 28) and the check gate stopped it at **293.91 s** of its 300 s overall
  deadline (`ctest_collection`); a second run after the review fixes was killed
  at **295.44 s** (load average about 42). The non-sanitize headless selection
  still completed 71 of 71 in both cases. The one recorded failure is the
  `original_graphics_game_contract` `child_timeout` de-scope, which passes in
  the non-sanitize selection; no new failure occurred. The Phase 58 unloaded
  baseline (127.57 s at 68 tests) plus the measured new-test cost (about 46 s
  sanitized) infers an unloaded selection near 173 s, well under the bound, but
  that figure is an inference and is not claimed as a measurement. The 300 s
  bound is unchanged; the over-bound sanitize selection is a host-load residual
  and a measured de-scope, not a bound raise, and the plain headless gate
  (71 of 71) is the phase's passing gate.
- **Ladder bound.** The new `nbg1_mutant_contract` timeout is 80 s, three times
  the unloaded sanitized ladder (25.35 s; plain 17.48 s) rounded up, as a new
  per-test bound. The loaded-host sanitized ladder measured 46.52 s, which still
  fits under the 80 s bound; the 80 s value is not three times that loaded
  measurement. No existing per-test timeout is raised.
- **Installed budget.** The installed-copy budget is unchanged: the new
  fixture, harness and tests are outside `COPY_MANIFEST`, so the 40,000 B guard
  and the 262,144 B cap are unmoved. No new installed-copy measurement is
  claimed, and neither the cap nor the guard is raised.
- **Headless-only ladder residual.** `nbg1_mutant_contract` requires
  `VS_ENABLE_APPKIT=OFF` and `VS_ENABLE_NATIVE_TESTS=OFF`, so it cannot run in
  the canonical AppKit selection. It is in `REQUIRED`, so the canonical
  selection requires a harness it cannot run; this extends the accepted
  headless-only harness residual recorded at Phase 37, where a harness that is
  in `REQUIRED` is not runnable in the canonical composition.
- **Canonical sanitizer composition.** The canonical sanitizer composition is
  unobserved: the non-headless `--sanitize` route needs current native
  authority, which is not claimed, so no canonical measurement is made and no
  bound is raised. No headroom is claimed or inferred from the headless
  sanitize number, and no cap, guard or deadline is raised.
- **Unobserved boundary.** Native/AppKit behavior, Saturn hardware timing and
  the behaviour of the `0x0415`/`0xEFFF` cycle tuple, SH7095 versus SH7604
  differences, retail, firmware and disc boot, and other hosts and host loads
  are not observed. No claim is made for any of them, and the evidence above is
  non-canonical.

## Phase 61 selectable demo delta

Phase 61 makes profile 11 reachable from the shipped Linux x86_64 libretro core
and ships one authored dual-plane demo. The selector gains the exact string
`11`; the demo proves parallax and input response against a paired no-input run;
the tarball inventory grows to eleven members at version identity `0.2.0`
(milestone `v1.12`). The headless count stays at 71 tests because no CTest is
added, and no bound moves.

- **Selector.** The `virtuasaturn_profile` option now advertises six values —
  `5`, `6`, `7`, `8`, `9` and `11` — with the default still `5`. The exact
  string `11` maps to profile 11; an unset, unknown or malformed value still
  takes profile 5. The mapping is exact-string only (never a decimal parse), so
  `11x` and `011` keep the profile-5 route. The list is non-contiguous because
  profile 10 stays `--frame`-only and out of the selector.
- **Dual-plane demo.** The authored `dual-plane-demo.vsimg` renders NBG0 and
  NBG1 together and proves two properties. Parallax: the two planes scroll at
  independent rates from one frame to the next. Input response: D-pad Left/Right
  changes only the NBG1 scroll. A paired no-input run records a different frame
  digest from the input run, so the input response is measured rather than
  inferred. The fixture records its source, build recipe and image digest, and
  the demo proof runs in the Docker libretro smoke.
- **Inventory and identity.** `dual-plane-demo.vsimg` is the eleventh tarball
  member; `SHA256SUMS` covers the other ten. The version identity is `0.2.0`
  with milestone `v1.12` across the release machinery, the `.info` and the
  core's `library_version`. The `v0.2.0` release notes are drafted with the
  digest placeholder left for the publish step; the publication itself is not
  part of this phase.
- **Revised limits.** `release/limits.txt` now reads `Profiles 5-9 and 11
  selectable, default 5` and `Model-derived 526 * fps audio rate, silent for
  profiles 6-11`, and both lines appear verbatim in the five gated documents.
- **Preservation.** Profiles 1-10 keep their recorded digests. The 300 s bound
  is unchanged, the 58 s canonical deadline is unchanged, and every per-test
  CTest timeout is unchanged. The headless gate recorded `headless: 71 of 71
  passed` (configure **0.27 s**, build **5.47 s**, CTest **70.69 s** of the
  unchanged 300 s headless deadline).
- **No new CTest.** No CTest is added, so the headless count stays at 71 tests;
  the selector and demo proofs run inside the existing Docker libretro smoke
  rather than a new headless test.
- **Canonical sanitizer composition.** The canonical sanitizer composition is
  unobserved: the non-headless `--sanitize` route needs current native
  authority, which is not claimed, so no canonical measurement is made and no
  bound is raised.

## Phase 63 VDP1 breadth contract and identity delta

Phase 63 pins the VDP1 breadth contract in
[vdp1-breadth-profile.md](vdp1-breadth-profile.md) before any oracle exists,
appends profile 12 as an identity-only profile built on profile 11, moves the
version identity to `0.3.0` (milestone `v1.13`) and makes the public-history
audit full-mode only. No indexed-colour decode, call/return implementation,
selector admission or release lands here. Profiles 1-11 keep their recorded
digests and terminal-fault behaviour, the headless count stays 71 tests, and
no bound is raised.

- **Contract.** The VDP1 breadth contract is pinned in
  `docs/vdp1-breadth-profile.md`, where every row carries a `[S]` source fact,
  `[I]` project model policy or `[U]` unknown label: the CMDCOLR bank
  composition (the 256-colour Table 6.4 row `1230H` + `CDH` -> `12CDH`, with
  the 64-colour row `120DH` recorded so an oracle cannot pick the wrong
  vector), the admitted SPCTL types with their per-type PR/CC splits, the JP
  call/return semantics with the one-level return slot and the call-site +
  `0x20H` target, the two named fault kinds
  `VS_GUEST_FAULT_GRAPHICS_CALL_NESTED` (27) and
  `VS_GUEST_FAULT_GRAPHICS_RETURN_EMPTY` (28), the CRAM index formula
  `(word & 0x7FF) + (offset << 8)` and the ECD/SPD second-end-code rule. The
  contract is frozen here: the profile values are the contract, and later
  phases implement and prove them without changing them.
- **Profile-12 identity.** Profile 12 resolves as
  `direct-load-sh2-vdp1-breadth-provisional` through the public header, core
  and C tests. It is an append-only identity built on profile 11 and inherits
  the profile-10 vector-9 address-error routing at `VBR+0x24`; no behavioural
  observation is claimed for the inherited route. Both capability queries
  answer for profile 12 with the contract values: the sprite query answers
  profiles 8 and 12, and the command query answers profiles 9 and 12.
  Profiles 8, 9, 10 and 11 keep their exact answers and refusals, including
  the caller-storage-preserved refusal for every other id. The unknown-id and
  wrong-profile literals now name 13, so those cases keep their meaning.
  Profiles 1-11 keep their recorded digests; profiles 1-9 keep their
  terminal-fault behaviour, and profiles 10, 11 and 12 route the four
  alignment and range kinds to the vector-9 handler.
- **Version identity.** The version identity is `0.3.0` with milestone
  `v1.13` across the release machinery, the `.info` and the core's
  `library_version`, forced by an explicit `Release-As: 0.3.0` footer on the
  version commit. The release-please manifest stays at `0.2.0` as the
  last-released record; the release PR moves it to `0.3.0`, so the target and
  the manifest are not hand-set equal.
- **Public-history audit.** The release audit always runs in full mode over
  every object reachable from the release commit (`--base HEAD`).
  There is no diff-only mode, and the checklist and the gate self-test state
  the same truth.
- **Frame decision.** Profile 8 remains unadmitted to `--frame`: it has no
  authored `.vsimg` fixture or guest for `--frame`, and its indexed surface
  is already proven by the profile-8 contract literals and the profile-9 and
  profile-11 command guests, so admitting it would add no distinct evidence
  while changing the pinned usage string. The selector gap stays documented:
  profile 10 stays --frame-only and out of the selector, and profile 12 joins
  `--frame` and the selector when its decode and demo land.
- **Measurement.** The headless sanitize selection was measured once on a host
  at load average about 14-16, below the roughly 28 level where the earlier
  load breach occurred. It configured in **0.48 s**, built in **13.69 s**,
  and ran CTest in **147.88 s** of the unchanged 300 s headless deadline with
  70 of 71 tests passing. The one failure is the known
  `original_graphics_game_contract` `child_timeout` de-scope under sanitize,
  which passes in the non-sanitize selection; it is not a 300 s breach. The
  plain headless gate passed 71 of 71 tests (configure **0.27 s**, build
  **1.25 s**, CTest **85.37 s** of the same deadline). No CTest is added
  (71 tests), the 300 s bound is unchanged, the 58 s canonical deadline is unchanged,
  and every per-test CTest timeout is unchanged.
- **Canonical sanitizer composition.**
  The canonical sanitizer composition is unobserved: the non-headless
  `--sanitize` route needs current native authority, which is not claimed, so
  no canonical measurement is made and no bound is raised. No headroom is
  claimed or inferred from the headless sanitize number.
- **Phase 38 citation.** The Phase 38 same-cycle citation is out of scope: it
  points at a range inside a CRAM write block rather than
  `vs_instance_advance` and was already inaccurate before this phase; this
  phase neither verified nor corrected it, and leaves it byte-identical.
- **Unobserved boundary.** Native/AppKit behavior, Saturn hardware timing and
  other hosts and host loads are not observed. No claim is made for any of
  them, and the evidence above is non-canonical.

## Phase 66 VDP1 breadth proof delta

Phase 66 proves profile 12's indexed-colour decode and one-level call/return
inside the existing command-list lineage: an original breadth guest is inverted
to an independent oracle's `call_return` digest through the existing
`headless_frame_artifact` test, the sprite and command mutant ladders grow to 21
and 24, and a mode-0 CRAM alias discriminator makes an MSB-ignoring index
decoder falsifiable. Profiles 1-11 keep their recorded digests, the headless
selection stays at 71 tests, and no `scripts/check.py` bound is raised (the
sprite ladder's per-test timeout moves from 65 s to 100 s). The claim is fidelity
inside the software model, not Saturn hardware evidence and not new colour
breadth.

- **Guest and fixture.** `tests/fixtures/original-vdp1-breadth/` is an authored
  SH-2 guest (`program.s`, `manifest.json`, `expected.json`,
  `expected-vectors.json`, `oracle.py`) that clears VDP1/VDP2 VRAM, writes the
  profile-12 tuple and source, and composes five isolated scenes through the
  FBCR sequence: `call_return`, `alias`, `offset`, `end_code` and `priority`.
  Only the first published frame (`call_return`) is observed through `--frame`,
  which stops at the first frame; the other four frames are independent-oracle
  expectations recomputed from the pinned scene inputs, not emulator
  observations. The builder's `--verify-original-vdp1-breadth` mode assembles the guest twice
  with identical ELF and raw-image digests, validates the layout and manifest,
  runs its negative admission controls and publishes admitted build evidence.
  The first published scene is `call_return`, so `--frame` copies it.
- **Independent oracle.** `oracle.py` imports only the standard library,
  recomputes every frame from the scene inputs alone (the command walk, the JP
  table, `CMDLINK*8`, the resume, the mode-4 admission, the one-word-per-dot
  decode, the CRAM index and the SPCTL PR split) and shares no code with
  `src/core.c`. It exposes `--emit-vectors`, `--check-vectors` and
  `--self-check`: the self-check flips twelve named rules one at a time and
  requires a differing frame or walk outcome, and a stale-vector control flips
  one literal row and requires the vector check to disagree. The committed
  vectors are oracle-emitted and never hand-edited.
- **PPM inversion.** The `headless_frame_artifact` CTest renders
  `--frame --profile 12` on the guest and inverts the bit-replication PPM to an
  RGB555 frame whose SHA-256 equals the oracle's composed `call_return` digest
  `00694b16f1aee6d618115202593f27137a2a22f2cc33b462ef9592de28496203`. Profile
  12 is admitted to `--frame` (the usage set is `5|6|7|9|10|11|12`) and profile
  8 remains unadmitted. The oracle self-check and vector check run as bounded
  children of the same existing CTest.
- **Mutant ladders.** The sprite contract gains five mutants — the 4-bit dot
  mask, the offset shift, the 11-bit index mask, the bank bits and the source
  span — for 21 total. The command contract gains seven — mode admission,
  `CMDCOLR` low byte, call resume, return target, return-link short-circuit,
  nested slot and empty-return slot — for 24 total. Each new row mutates an
  exact single-occurrence anchor and kills its owning case; a survivor or a
  compile failure is a hard failure.
- **Mode-0 alias discriminator.** The alias case stores `CRAM[0x2CD] = A`
  first, then `CRAM[0x6CD] = B`, then draws a sprite whose correct 11-bit index
  is `0x6CD`. The second store is at or above the 1024-entry mode-0 mirror
  boundary, so it does not overwrite the discriminator; a decoder that masked
  with `0x3FF` would read `A`. The assertion is two-sided: the frame word equals
  `B` (`0x7C1F`) and is not `A` (`0x001F`). The store order is load-bearing.
- **Public query and preservation.** Both capability queries answer for profile
  12 with the contract values, clearing `VS_VDP1_SPRITE_UNAVAILABLE_8BPP` and
  `VS_VDP1_COMMAND_UNAVAILABLE_CALL_RETURN`; this is verified evidence, not
  reimplemented here. Profiles 1-11 keep their recorded digests, the profiles
  1-9 address-error preservation case passes, and profiles 10-12 keep the
  vector-9 alignment and range routing.
- **Measured route.** The plain headless gate passed 71 of 71 tests (configure
  **0.83 s**, build **3.76 s**, CTest **219.72 s**, wall **224.63 s**), taking
  the load-serial route under a 1-minute load average of 55.4. The headless
  sanitize selection recorded 70 of 71 tests (configure **0.34 s**, build
  **1.54 s**, CTest **228.28 s**, wall **230.23 s**) under a 1-minute load
  average of 8.9, leaving **69.77 s** of headroom under the unchanged 300 s
  deadline. The one sanitize failure is the pre-existing
  `original_graphics_game_contract` `child_timeout` de-scope, which passes in
  the plain selection; it is not a Phase 66 regression and not a 300 s breach.
  The command ladder passes under sanitize at **49.32 s** against its unchanged
  55 s per-test bound, and the sprite ladder at **52.71 s** against its raised
  100 s bound (the per-test timeout moved from 65 s to 100 s this phase). No
  CTest is added and no `scripts/check.py` bound is raised.
- **Owner-accepted `tech_debt`.** The sanitize selection's one failure is the
  pre-existing `original_graphics_game_contract` `child_timeout`, which passes
  in the plain selection. The owner accepts that de-scope as `tech_debt`: the
  70/71 sanitize result is a measured de-scope, not a clean sanitize gate, and
  it does not breach the 300 s bound.
- **Canonical sanitizer composition.** The canonical sanitizer composition is
  unobserved: the non-headless `--sanitize` route needs current native
  authority, which is not claimed, so no canonical measurement is made and no
  bound is raised.
- **Unobserved boundary.** The contract's `[U]` rows stay unobserved: hardware
  timing of any VDP1 breadth path, the hardware return address and stack depth,
  hardware nested-call and empty-stack behaviour, the 8-bit framebuffer path,
  and SH7095 versus SH7604 differences. Native/AppKit behavior, other hosts and
  other host loads are also unobserved. No claim is made for any of them, and
  the evidence above is non-canonical.
