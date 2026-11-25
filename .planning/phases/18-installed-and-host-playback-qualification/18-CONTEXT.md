# Phase 18: Installed and host playback qualification - Context

**Gathered:** 2026-11-25
**Status:** Ready for planning

<domain>
## Phase Boundary

Close v1.3: (AUD-12) one installed/relocated public consumer reproduces profile-5 stream and game-audio expectations against the packaged core; (AUD-13) the AppKit host drains the FIFO into an offline-rendered playback path with counters, honest per-profile status text and an owner-optional live path; (AUD-14) native and sanitizer canonical checks accept the milestone within the unchanged 58 s deadline, with stage costs and dispositions retained and the unobserved list (speaker audibility, hardware accuracy, sound-CPU behavior) stated. Native execution is limited to the owner's 2026-11-25 approval in AUTONOMY.md: background-only (Prohibited/windowless policy verified by postcondition, no speaker output, no focus change, bounded time, one bounded diagnosis per failure; a failure never authorizes foreground or further retries). The UI is only a host status text line, so no UI-SPEC is generated (`--skip-ui`).

Design inputs: 18-DISCUSS-host.md (H1-H11, adversarial pass, decomposition fragment) and 18-DISCUSS-installed.md (installed consumer, copy/identity lists, budget analysis, levers). Settled policy: docs/audio-profile.md, docs/original-audio-game.md, Phase 15-17 records.

</domain>

<decisions>
## Implementation Decisions

### Host playback path (AUD-13)
- The sink logic is a header-only pure-C src/host/macos/audio_sink.h (unit-testable headless, installed-copy pinned compile set unchanged) plus a small VSAudioOutput Objective-C class inside appkit_host.m; the host drains after every advance (at most 8 frames each, sized from vs_audio_profile_get), retries once on VS_NOT_READY after draining, then fails — **Reversibility:** costly — host contract and counters.
- Offline path: AVAudioEngine manual offline rendering driven synchronously from the main thread after each drain, never started in realtime mode in automation; if the Wave 0 probe shows it unusable or it touches audio hardware, fall back to a pure-C render with the same counters and record the disposition — **Reversibility:** costly — AUD-13 observation path.
- Counters: produced, enqueued, overrun, core NOT_READY, pulled, underrun, engine frames; identities produced == enqueued + overrun and engine_frames == produced, zero overrun/underrun in the offline smoke, asserted non-tautologically against a test-owned reference profile-5 instance on a different partition (identical byte digest), with forced-underrun and tiny-ring controls proving the counters move — **Reversibility:** costly.
- Rate: present a nominal 44100 Hz playback label with no resampling in project code (the Phase 17 WAV convention), claiming no pitch or real-time relation; at the default pace the host produces about 7680 frames/s so live playback underruns by design and the status text says unpaced best-effort — **Reversibility:** costly — user-visible text.
- Status text: profiles 3/4 strings stay byte-identical (layoutOK pins them); profile 5 gets its own strings with no "silent"; exact strings come from the research file — **Reversibility:** costly — user-visible, pinned.
- Live playback: a minimal live adapter behind the `--audio-live` flag only (no env var), refused together with `--automation-background`, off by default, never exercised by automation, recorded as unobserved — **Reversibility:** reversible — optional path (the requirement says owner-optional live playback; a code path is kept so the claim is true but it carries no qualification claim).
- Observation: a separate new test emits an `appkit-audio` schema-1 JSON record through tests/appkit_audio_runner.py; the existing schema-3 profile==4 record and validators are untouched; reuses the Prohibited-policy swizzles and counters from appkit_background_smoke.m and adds live_engine_constructed==0 and realtime_starts==0; target under 3 s — **Reversibility:** reversible — test.

### Installed consumer and canonical check (AUD-12, AUD-14)
- One new compact C17 program tests/installed/audio_consumer.c (core.h only, embedded literals) checks literal profile-5 metadata, the four refusals, floor(ticks/512) on regular vs irregular partitions, and the fork image once on the Phase 17 schedule with literal collect/win/replay frames (onset-relative rule, 544 nonzero frames, peak 16,256); installed partition invariance is a prefix only (full-schedule invariance stays with original_audio_game_contract; owner-visible tradeoff) — **Reversibility:** costly — installed contract.
- Reuse the existing install/relocate/configure/build, run() and copy-admission controls with no duplicate setup; the consumer's PCM hash is compared to Phase 17's audio-digest.json pcm_sha256 (ctest DEPENDS, pinned-literal fallback) plus an offline drift control comparing the C literals to expected-vectors.json and manifest onsets — **Reversibility:** reversible — wiring.
- The copy aggregate cap (194,471 of 196,608 bytes used) must rise to fit about 21-25 KB of new test data/sources; this is the one unavoidable bound change and is recorded with its measured reason in the evidence/qualification text — **Reversibility:** reversible — a constant.
- Budget order: measure headless serial vs `ctest -j` first without running a pre-consolidation canonical check to failure (an overall_deadline kill during the AppKit wrapper is the Phase 10-14 failure shape); consolidate (ctest -j 3/4 with RESOURCE_LOCKs on tests that strictly walk build/, cost-record fix; micro-levers: shorter irregular prefix, no graphics Debug twin if measured safe); then add the audio installed consumer; then exactly one native and one sanitizer canonical run; if the sanitizer wall still exceeds 58 s do NOT raise the bound: record AUD-14 as unmet and ask the owner — **Reversibility:** costly — canonical check semantics.

### Decided autonomously
- [Verification] Q: "New test names" → Selected: "validator-only REQUIRED name installed_audio_contract plus the appkit audio host test name appkit_audio_smoke plus the headless unit test host_audio_sink_contract (amended 2026-11-25 after plan check; 40 names on Darwin); check.py REQUIRED/files edits in the last plan only" — list edits
- [Scope] Q: "UI-SPEC" → Selected: "skip (status text only; strings pinned in tests)" — no design artifact needed
- [Safety] Q: "Native run discipline" → Selected: "preflight Prohibited-policy postconditions and evidence capture before each native run, run each native stage at most once plus one bounded diagnosis, background only, never take focus" — AUTONOMY approval boundary
- [Research] Q: "Apple API facts" → Selected: "phase research verifies AVAudioEngine manual rendering facts against Apple documentation and runs the bounded Wave 0 probe plan (U1 hardware touch, U2 int16 round-trip exactness)" — research task

### Claude's Discretion
- File names, JSON field names, exact ring size within the FIFO bounds, probe design.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- appkit_host.m (rejects profile 5 today), main.m (legacy|graphics), appkit_background_smoke.m Prohibited-policy swizzles, tests/appkit_host_runner.py/interaction_record.py, tests/installed/* consumers and installed_consumer.py harness, qualification_evidence_contract.py, check.py stages/REQUIRED/files/overall_deadline, Phase 17 consumer/runner/digests.

### Integration Points
- Host: appkit_host.m/main.m/CMake AppKit targets; installed: tests/installed/CMakeLists.txt, installed_consumer.py COPY_MANIFEST/GENERATED/source_identities/fixture_admissions, installed_copy_contract.py; check: scripts/check.py + docs/qualification.md.

</code_context>

<specifics>
## Specific Ideas

Adversarial pass in the two DISCUSS files: offline equality true by construction (mitigated by the reference-instance digest), engine construction may touch audio services (Wave 0 probe), live path half-honest (kept optional/unobserved), 58 s deadline (sanitizer projected 66-73 s: ctest -j is capacity not consolidation, measured before relying on it), pinned-set churn in installed manifests.

</specifics>

<deferred>
## Deferred Ideas

- Non-macOS audio hosts, pacing to a real device clock, resampling, TL bits 0-3 weights, 68000/driver audio, release/publication.

</deferred>

<corrections>
- Research 2026-11-25 (18-RESEARCH.md supersedes the DISCUSS files where they differ): (1) NO standalone native probe process — the owner's approval lists the installed consumer, one automated AppKit offline-render host test and the native canonical check; the probe measurements (manual-rendering call ordering, realtime start counters, per-call status/frameLength, thread split, int16 exactness, cost) become the first run of the host test itself (`--control probe`), preceded by a headless-only exactness/ordering unit run. (2) AVAudioEngine offline stays the qualified path; the pure-C render in audio_sink.h is a design-time fallback only, never a runtime fallback; the claim is "documented contract + ordering proof + zero realtime starts", never "no device contact". (3) The profile 3/4 status-string pin in appkit_host_integration.m never runs (quarantine return), so the new smoke asserts the profile 3/4 strings at runtime and audio_sink.h pins bytes headless. (4) Copy cap: audio_sink.h joins COPY_MANIFEST and appkit_host.m/main.m grow; estimate 235-241 KB, so TOTAL_CAP becomes 262,144 (4 x FILE_CAP), re-measured with the reader-only inventory; installed_copy_contract.py and qualification_evidence_contract.py hard-coded 196608 move together; measured reason recorded. (5) ctest -j needs RESOURCE_LOCK groups for build-tree walkers AND for sh2_tracer_fixture_contract/direct_load_assembled/headless_tracer_record (fixtures/sh2-tracer rewritten at test time); check.py's ctest_seconds must record wall time, N and CPU count under -j. (6) DEPENDS on the Phase 17 digest sits on installed_audio_contract, not installed_consumer. (7) Drain after every advance; render once per pace callback (<=128 frames) with a 512-frame ring. (8) The AppKit audio smoke is a root-build direct CTest (appkit_audio_smoke); only audio_sink.h joins the installed copy; the installed AppKit stage links AVFAudio. (9) Native runs need normal desktop-service access (Phase 14: setActivationPolicy fails inside the tool sandbox); if that access is unavailable the native observation is recorded as unobserved, never worked around by foreground activation; preflight process checks use exact process names. (10) The live adapter is kept only if it fits the host-wiring plan, otherwise cut and recorded.
</corrections>

<corrections_2>
- Plan-check resolutions 2026-11-25: the sanitizer canonical run (check.sh --sanitize) is covered by the owner approval because the question the owner answered named 'the native canonical scripts/check.sh including its 58 s sanitizer path' (AUTONOMY.md entry clarified); the D-11 coverage-reducing lever (dropping installed_graphics_public from REQUIRED/CMake) is NOT taken on a projection: if the sanitizer wall exceeds 58 s after consolidation, AUD-14 is recorded unmet and the owner decides; no native-tree (build/native, AppKit ON) measurement outside N-a..N-d — consolidation timing uses the AppKit-OFF headless trees only; N-b runs serially (-j1) and appkit_audio_smoke gets a shared AppKit-process RESOURCE_LOCK with the installed route's AppKit wrapper.
</corrections_2>
