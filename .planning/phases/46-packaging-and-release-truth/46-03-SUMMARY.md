---
phase: 46-packaging-and-release-truth
plan: 03
subsystem: release-tooling
tags: [libretro, release, tarball, checksums, audit, publish-gate, docker]

# Dependency graph
requires:
  - phase: 46-packaging-and-release-truth
    provides: 46-01 release docs and canonical limits; 46-02 verifier and public-history audit
provides:
  - scripts/release.sh with mutation-free --check, fail-closed --publish and --dry-run
  - gitignored build/release tarball, outer .sha256 and generated release notes
affects: [46-04-owner-scrub-and-deck-gate]

# Actuals (#2632) — chars/4 over the realized diff; commits measured from the plan ledger.
actuals:
  tokens: 2794
  tasks: 2
  commits: 3
  plan_head_before: a2731572a874d98149b771b69af28c6b0949ff87
  plan_head_after: 2a0f0138cd16f2700d4266d95d0415caf8bf31f2

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "two-stage release driver with a mutation-free check"
    - "digest-pinned Docker build and deterministic GNU-tar assembly"
    - "publish gates that fail closed before the build"
    - "portable outer checksum asset without a private absolute path"

key-files:
  created:
    - scripts/release.sh
  modified:
    - scripts/verify_release.py

key-decisions:
  - "The check stage builds in the digest-pinned Debian image, extracts the exact stripped .so, and assembles the tarball in a GNU-tar container with sorted names, fixed mtime and numeric ownership; nothing is rebuilt or re-stripped after extraction."
  - "Publish refuses a dirty tree, an existing v<version> tag, a missing or non-passed milestone audit, a failed headless check and any public audit finding before it builds; it then creates the explicit annotated tag and proves it with --require-tag before pushing."
  - "--publish --dry-run runs the same gates and prints the tag, push and gh release commands without executing them; it does not rebuild the Docker artifact."
  - "The outer .sha256 hashes \"$OUT/$TARBALL\" but writes the portable relative filename, so a published asset never embeds the owner's absolute home path."
  - "The verifier accepts the release notes' markdown-bulleted SHA-256 (tarball) line, and --install-layout can validate a pre-populated prefix without --tarball."

requirements-completed: [REL-02, REL-03]

coverage:
  - id: D1
    description: "scripts/release.sh --check builds, assembles, verifies and audits the release without pushing, tagging or creating a release"
    requirement: REL-03
    verification:
      - kind: integration
        ref: "scripts/release.sh --check (exit 0, release: PASS (check))"
        status: pass
    human_judgment: false
  - id: D2
    description: "The tarball carries exactly the eight required members and the inner SHA256SUMS covers the other seven"
    requirement: REL-02
    verification:
      - kind: integration
        ref: "tar -tzf build/release/virtuasaturn-v0.1.0-linux-x86_64.tar.gz (8 members); sha256sum -c SHA256SUMS (7 OK)"
        status: pass
    human_judgment: false
  - id: D3
    description: "The tarball .so equals the extracted pinned build artifact and passes the libretro ABI verifier"
    requirement: REL-02
    verification:
      - kind: integration
        ref: "sha256sum build/release/virtuasaturn_libretro.so and the extracted tarball member both 402b4592a9ea16b41a5dcd1d2fa85d2d1fa20a9c67496b8122eeea997a3baaec; verify_libretro_artifact.sh PASS"
        status: pass
    human_judgment: false
  - id: D4
    description: "The publish gate refuses a dirty tree, an existing tag, a missing or non-passed milestone audit, a failed headless check and a failing audit; the passed-audit dry-run prints the commands"
    requirement: REL-03
    verification:
      - kind: integration
        ref: "46-03 task-2 verification chain (all refusal paths nonzero; dry-run prints git push and gh release create)"
        status: pass
    human_judgment: false
  - id: D5
    description: "The docs gate and the CMake install layout pass on the real tree and artifact"
    requirement: REL-02
    verification:
      - kind: integration
        ref: "verify_release.py --docs-only PASS; verify_release.py --install-layout /tmp/vs-install-46 PASS"
        status: pass
    human_judgment: false
  - id: D6
    description: "The check path mutates nothing and the machine sources, scripts/check.py and Dockerfile.libretro are unchanged"
    requirement: REL-03
    verification:
      - kind: integration
        ref: "no git push, git tag or gh release in the check log; git diff a273157..HEAD -- src/ scripts/check.py Dockerfile.libretro is empty"
        status: pass
    human_judgment: false

# Metrics
duration: 17min
completed: 2026-12-11
status: complete
---

# Phase 46 Plan 03: Packaging and release truth Summary

**Two-stage release driver: a mutation-free `--check` that builds the pinned core and verifies the eight-member tarball, and a fail-closed `--publish` gated on the milestone audit, clean tree, headless check and zero public audit findings.**

## Performance

- **Duration:** 17 min
- **Started:** 2026-12-11T12:31:00Z
- **Completed:** 2026-12-11T12:48:00Z
- **Tasks:** 2
- **Files modified:** 2 (1 created, 1 modified)

## Accomplishments

- `scripts/release.sh --check` builds the pinned `linux/amd64` core in the digest-pinned Debian image, extracts the exact stripped `virtuasaturn_libretro.so`, and assembles `virtuasaturn-v0.1.0-linux-x86_64.tar.gz` with exactly the eight required members in a GNU-tar container using `--sort=name --mtime=@${SOURCE_DATE_EPOCH} --owner=0 --group=0 --numeric-owner` and `gzip -n`.
- The check writes the inner `SHA256SUMS` over the seven other members, the outer `.sha256` and `RELEASE-NOTES-v0.1.0.md` with the tarball digest substituted, models the CMake install layout under `lib/libretro` and `share/libretro/info`, and runs the verifier and the read-only audit. It ends `release: PASS (check)` and executes no push, tag or `gh release`.
- The tarball `.so` digest equals the extracted pinned build (`402b4592…`), `sha256sum -c SHA256SUMS` passes for all seven members, and `scripts/verify_libretro_artifact.sh` passes on the extracted core.
- `--publish` refuses a dirty tree, an existing `v<version>` tag, a missing or non-passed milestone audit, a failed headless check and any public audit finding before building; it then creates the explicit annotated tag, proves it with `--require-tag`, pushes `main` and the tag and creates the GitHub release. `--publish --dry-run` runs the gates and prints those commands without executing them.
- The docs gate (`--docs-only`) and the install-layout gate pass; the deterministic machine sources, `scripts/check.py` and `Dockerfile.libretro` are unchanged.

## Task Commits

Each task was committed atomically:

1. **Task 1: Pinned release artifact and end-to-end release check** - `6676aa3` (feat)
2. **Task 1 fix: accept the bulleted notes digest line** - `e6e4a24` (fix)
3. **Task 2: Publish gate refusals, docs gate and install layout** - `2a0f013` (feat)

**Plan metadata:** committed after this SUMMARY.

## Files Created/Modified

- `scripts/release.sh` - the two-stage release driver with `--check`, `--publish` and `--dry-run`; pinned build, extraction, deterministic assembly, checksums, generated notes, docs/install gates, audit and publish gates.
- `scripts/verify_release.py` - accepts the release notes' bulleted digest line and validates a pre-populated install-layout prefix without `--tarball`.

## Decisions Made

- The check stage extracts once and never rebuilds or re-strips; the tarball carries the exact artifact the Docker build verified.
- Publish gates fail closed before the build, and the tag is created explicitly and proven with `--require-tag` so `gh` never creates it implicitly.
- `--dry-run` rehearses the publish gates and prints the commands without a Docker rebuild; the real publish rebuilds and re-verifies.
- The outer `.sha256` uses the relative tarball name so the published asset does not embed a private absolute path.
- The milestone audit remains the orchestrator's post-phase step; this plan never publishes.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Verifier rejected the release notes' bulleted digest line**
- **Found during:** Task 1 (`scripts/release.sh --check` failed at `verify_release: notes_digest_missing`)
- **Issue:** `docs/release-notes-v0.1.0.md` carries `- SHA-256 (tarball): {{TARBALL_SHA256}}`, but `check_notes` only accepted a line starting at column zero, so the check could not pass.
- **Fix:** `check_notes` now strips a leading `- ` or `* ` bullet before matching; the self-test covers the bulleted form.
- **Files modified:** `scripts/verify_release.py`
- **Verification:** `python3 -I scripts/verify_release.py --self-test`; `scripts/release.sh --check` exits 0.
- **Commit:** `e6e4a24`

**2. [Rule 1 - Bug] `--install-layout` required `--tarball`, blocking the plan's standalone acceptance command**
- **Found during:** Task 2 acceptance planning (`verify_release.py --install-layout /tmp/vs-install-46` has no `--tarball`)
- **Issue:** The verifier raised `tarball_required` before checking a pre-populated prefix, so the documented install-layout acceptance could not pass.
- **Fix:** With no tarball, the verifier now performs the presence check only; with a tarball it still writes and byte-compares the layout.
- **Files modified:** `scripts/verify_release.py`
- **Verification:** `python3 -I scripts/verify_release.py --install-layout /tmp/vs-install-46` passes; the self-test passes.
- **Commit:** `2a0f013`

**3. [Rule 2 - Security] Outer checksum asset would have embedded the owner's absolute path**
- **Found during:** Task 1 implementation
- **Issue:** `sha256sum "$OUT/$TARBALL" > "$OUT/$TARBALL.sha256"` writes the absolute build path into a published asset, leaking the private home path the phase is scrubbing.
- **Fix:** Hash `"$OUT/$TARBALL"` but write the portable relative filename; the script also asserts the written digest matches.
- **Files modified:** `scripts/release.sh`
- **Verification:** The `.sha256` contains `<digest>  virtuasaturn-v0.1.0-linux-x86_64.tar.gz`; the digest matches the tarball.
- **Commit:** `6676aa3`

**Total deviations:** 3 auto-fixed (2 bugs, 1 security). **Impact:** No plan scope change; the gates are stricter and the published checksum asset is path-safe.

## Known Stubs

None in the tracked files. The generated release notes retain the Plan 46-04 Owner Deck `pending` section by design; that owner gate records `pass` or `fail` in the next plan.

## Issues Encountered

- Docker prints a platform-mismatch warning for the `linux/amd64` image on the arm64 host; the pinned build and every gate pass.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Plan 46-04 can run the authorized pre-publication scrub and the Owner Deck hardware gate.
- `scripts/release.sh --publish` is ready but must not run until `.planning/milestones/v1.9-MILESTONE-AUDIT.md` reports `status: passed`; publication remains the orchestrator's post-phase step.
- The release artifact lives under the gitignored `build/release/` and is neither committed nor published.

---

*Phase: 46-packaging-and-release-truth*
*Completed: 2026-12-11*

## Self-Check: PASSED

- `scripts/release.sh` and `scripts/verify_release.py` exist on disk.
- Commits `6676aa3`, `e6e4a24` and `2a0f013` are ancestors of HEAD.
- `scripts/release.sh --check` exits 0 with `release: PASS (check)`.
- The tarball has exactly eight members; `sha256sum -c SHA256SUMS` passes for seven; the `.so` digest equals the pinned build.
- The dirty-tree, existing-tag, missing-audit, non-passed-audit, failed-headless and failing-audit refusals all exit nonzero.
- `python3 -I scripts/verify_release.py --docs-only` and `--install-layout /tmp/vs-install-46` pass.
- `git diff a273157..HEAD -- src/ scripts/check.py Dockerfile.libretro` is empty.
