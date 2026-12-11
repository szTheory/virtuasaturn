---
phase: 46-packaging-and-release-truth
plan: 02
subsystem: release-tooling
tags: [libretro, release, tarball, checksums, audit, git-history, self-test]

# Dependency graph
requires:
  - phase: 46-packaging-and-release-truth
    provides: 46-01 canonical limits, INSTALL.md, release notes, README/.info limits and checklist
provides:
  - scripts/verify_release.py with tarball, checksum, digest, version, tag, docs, notes and install-layout gates
  - scripts/audit_public_history.py with read-only all-refs scanning and a public/local split
affects: [46-03-release-script, 46-04-owner-scrub-and-deck-gate]

# Actuals (#2632) — chars/4 over the realized diff; commits measured from the plan ledger.
actuals:
  tokens: 8815
  tasks: 3
  commits: 3
  plan_head_before: 233d16123bf469dea5ea5925655b2e71a34eca22
  plan_head_after: e4dcf1ae82e12cd9b61c76895494c741d1f7f8e4

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "stdlib-only read-only release gates"
    - "planted-fixture self-tests with typed failure codes"
    - "public/local history split via git merge-base --is-ancestor"

key-files:
  created:
    - scripts/verify_release.py
    - scripts/audit_public_history.py
  modified: []

key-decisions:
  - "Both tools are stdlib-only, run with python3 -I, and never write a tracked file, call scripts/check.py or require Docker."
  - "verify_release --tag-format takes the planned tag as a value, so a malformed name is a distinct negative control; --require-tag alone proves an existing annotated tag via git cat-file -t returning tag."
  - "The audit's secret patterns are credential-shaped and length-quantified rather than bare prefixes, so planning prose that lists the prefixes is not a false positive."
  - "Private paths match only a home-directory prefix with a real account name; /Users/example/ and /home/deck/ are allowlisted, and bare /private/ and /var/folders/ are not flagged."
  - "The real audit reports 35 local-only private-path blobs with zero public, secret, protected or large findings, and exits 0 because origin/main has no home-directory path."

requirements-completed: [REL-02, REL-03]

coverage:
  - id: D1
    description: "scripts/verify_release.py validates the exact eight-member tarball, SHA256SUMS over the seven other members, .so digest equality, version mapping and an annotated tag"
    requirement: REL-02
    verification:
      - kind: unit
        ref: "python3 -I scripts/verify_release.py --self-test"
        status: pass
    human_judgment: false
  - id: D2
    description: "scripts/verify_release.py gates every canonical limit in five documents, the notes digest and the CMake install layout"
    requirement: REL-02
    verification:
      - kind: unit
        ref: "python3 -I scripts/verify_release.py --self-test"
        status: pass
      - kind: integration
        ref: "python3 -I scripts/verify_release.py --docs-only"
        status: pass
    human_judgment: false
  - id: D3
    description: "scripts/audit_public_history.py scans every reachable blob read-only and classifies protected content, private paths, secrets and large blobs public/local"
    requirement: REL-03
    verification:
      - kind: unit
        ref: "python3 -I scripts/audit_public_history.py --self-test"
        status: pass
      - kind: integration
        ref: "python3 -I scripts/audit_public_history.py --repo . --report /tmp/vs-audit-46.txt"
        status: pass
    human_judgment: false
  - id: D4
    description: "Both tools are read-only and leave the machine sources, scripts/check.py and Dockerfile.libretro untouched"
    requirement: REL-03
    verification:
      - kind: integration
        ref: "git diff --name-only 233d161..HEAD -- src/headless.c scripts/check.py Dockerfile.libretro (empty)"
        status: pass
    human_judgment: false

# Metrics
duration: 5min
completed: 2026-12-11
status: complete
---

# Phase 46 Plan 02: Packaging and release truth Summary

**Two stdlib-only release gates: a tarball/checksum/version/docs verifier and a read-only all-refs public-history auditor with a public/local split.**

## Performance

- **Duration:** 5 min
- **Started:** 2026-12-11T12:24:43Z
- **Completed:** 2026-12-11T12:29:51Z
- **Tasks:** 3
- **Files modified:** 2 (2 created)

## Accomplishments

- `scripts/verify_release.py` requires the exact eight-member tarball, rejects absolute names, `..`, links, devices and directories, verifies `SHA256SUMS` over the seven other members with `hashlib.sha256`, compares the tarball `.so` digest to the pinned build artifact, and maps the version across the tarball name, `.info` `display_version` and `src/libretro.c` `library_version`.
- The same verifier validates the planned tag name, requires an existing annotated tag only after creation, gates all 11 canonical limits in the release notes, README, INSTALL, `.info` and docs, checks the release-notes digest line, and models the CMake `lib/libretro` and `share/libretro/info` install layout.
- `scripts/audit_public_history.py` enumerates every object reachable from every ref with `git rev-list --objects --all` and `git cat-file`, flags protected disc/save extensions and Saturn boot/IPL magic strings only in binary blobs, home-directory paths with real accounts, credential-shaped secrets and blobs over 1 MiB, and classifies each finding `public` or `local` with `git merge-base --is-ancestor`.
- Both self-tests build planted fixtures and prove every negative control, including that the audit does not flag its own source. The real audit reports 35 local-only private-path blobs, zero public, secret, protected or large findings, and exits 0.

## Task Commits

Each task was committed atomically:

1. **Task 1: Release verifier: tarball inventory, checksums and version mapping** - `ce3a1c8` (feat)
2. **Task 2: Docs gate, notes digest and install layout** - `2ee7c86` (feat)
3. **Task 3: Read-only public-history audit with public/local split** - `e4dcf1a` (feat)

**Plan metadata:** committed after this SUMMARY.

## Files Created/Modified

- `scripts/verify_release.py` - tarball inventory, checksums, `.so` digest, version/tag mapping, docs limits, notes digest and install-layout gates, with a planted-fixture self-test.
- `scripts/audit_public_history.py` - read-only all-refs audit for protected content, private paths, secrets and large blobs, with public/local classification and a stable report.

## Decisions Made

- The tools are stdlib-only and read-only; `--self-test` runs before any repository read and proves each negative control.
- `--tag-format` takes the planned tag as a value so a malformed name is a distinct failure; `--require-tag` alone proves the annotated tag exists.
- Secret detection is credential-shaped (length-quantified prefixes), which keeps planning prose that lists the prefixes clean while still catching a planted token.
- Private-path detection requires a home-directory prefix and a real account name; the neutral placeholders and the Steam Deck path are allowlisted.
- The audit's exit status is driven only by public findings; the 35 local-only private-path blobs are the Plan 46-04 owner decision.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- `tests/launch_guard_scan.py` rejects a list-concatenation first argument to `subprocess.run` as a string-built argv. Both tools build the argv list and `extend` it before the call; the guard passes on both files.

## Known Stubs

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 46-03's release script can call `python3 -I scripts/verify_release.py --tarball ... --build-so ... --version ... --tag-format ... --notes ... --install-layout ...` and `python3 -I scripts/audit_public_history.py --repo . --report ...` as its gates.
- Plan 46-04 owns the sanitize/scrub decision and the fresh Deck hardware gate; the audit's local-only findings and the verifier's docs gate are the inputs.
- REL-01's fresh Deck install/run clause remains the Plan 46-04 owner gate; this plan does not claim it.

---
*Phase: 46-packaging-and-release-truth*
*Completed: 2026-12-11*

## Self-Check: PASSED

- `scripts/verify_release.py` and `scripts/audit_public_history.py` exist on disk.
- Commits `ce3a1c8`, `2ee7c86` and `e4dcf1a` are ancestors of HEAD.
- `python3 -I scripts/verify_release.py --self-test` and `--docs-only` pass.
- `python3 -I scripts/audit_public_history.py --self-test` passes; the real run exits 0 with `private_paths: public=0 local=35`.
- `src/headless.c`, `scripts/check.py` and `Dockerfile.libretro` are unchanged since the plan base.
