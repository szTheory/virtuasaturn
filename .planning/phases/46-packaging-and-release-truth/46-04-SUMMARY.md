---
phase: 46-packaging-and-release-truth
plan: 04
subsystem: release-tooling
tags: [privacy, history-scrub, public-audit, backup-bundle, publish-gate, steam-deck]

# Dependency graph
requires:
  - phase: 46-packaging-and-release-truth
    provides: 46-02 read-only public-history audit; 46-03 pinned tarball and fail-closed publish gate
provides:
  - sanitized tracked planning files with only the documented /Users/example/ placeholder
  - verified pre-scrub backup bundle outside the repository (/tmp/virtuasaturn-pre-scrub.bundle)
  - scrubbed local main with a zero-finding post-scrub audit and an unchanged origin/main ancestor
  - recorded Owner Deck hardware gate (pass, 2026-12-11, RetroArch 1.22.2)
affects: [milestone-close-publish]

# Actuals (#2632) — chars/4 over the realized net diff (pre-scrub base -> final HEAD); commits measured from the plan ledger.
actuals:
  tokens: 4396
  tasks: 5
  commits: 3
  plan_head_before: 95bc446
  plan_head_after: 66d6589

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "backup bundle outside the repo before an irreversible history rewrite"
    - "literal-only replace-text scrub limited to main, preserving origin/main"
    - "post-scrub zero-finding audit as the publication precondition"
    - "owner hardware gate recorded verbatim, never upgraded"

key-files:
  created: []
  modified:
    - .planning/AUTONOMY.md
    - .planning/phases/46-packaging-and-release-truth/46-CONTEXT.md
    - .planning/phases/46-packaging-and-release-truth/46-RESEARCH.md
    - .planning/phases/46-packaging-and-release-truth/46-PATTERNS.md
    - .planning/phases/43-libretro-api-and-build-skeleton/43-REVIEW-FIX.md
    - .planning/phases/43-libretro-api-and-build-skeleton/43-REVIEW-FIX.iter2.md
    - .planning/phases/44-content-and-video/44-REVIEW-FIX.md
    - .planning/phases/44-content-and-video/44-REVIEW-FIX.iter2.md
    - .planning/phases/45-input-and-audio/45-REVIEW-FIX.md
    - .planning/phases/45-input-and-audio/45-REVIEW-FIX.iter2.md
    - release/CHECKLIST.md

key-decisions:
  - "The owner approved the one-way scrub at the blocking-human checkpoint on 2026-12-11 after /tmp/virtuasaturn-pre-scrub.bundle verified; the bundle is the mapping source and must be copied to durable storage because /tmp is volatile."
  - "The scrub used git filter-repo --force --refs main --replace-text with a literal old==>new mapping; --refs main implies --partial, so the origin remote and refs/remotes/origin/* were preserved and origin/main was not rewritten."
  - "The six REVIEW-FIX files were sanitized to /Users/example/; the prose records in AUTONOMY, CONTEXT, RESEARCH and PATTERNS were reworded to 'the owner's absolute home path' so the authorization and the audit finding stay meaningful without the literal path."
  - "The post-scrub audit is the publication precondition; publish refuses without a passed v1.9-MILESTONE-AUDIT.md, and the milestone audit remains the orchestrator's post-phase step."
  - "The Owner Deck result is recorded exactly as reported: an overall demo pass observed through ES-DE -> VirtuaSaturn Preview with RetroArch 1.22.2, with sound, movement, collect and restart explicitly not separately recorded."

requirements-completed: [REL-01, REL-02]

coverage:
  - id: D1
    description: "The ten tracked planning files at HEAD contain no home-directory path with an account segment; only the documented /Users/example/ placeholder remains"
    requirement: REL-02
    verification:
      - kind: integration
        ref: "git grep -nF \"$HOME/\" HEAD -- . (no output); python3 -I scripts/audit_public_history.py --repo . --report /tmp/vs-audit-post-scrub.txt"
        status: pass
    human_judgment: false
  - id: D2
    description: "A verified pre-scrub backup bundle exists outside the repository and the owner copy to durable storage is recorded"
    requirement: REL-02
    verification:
      - kind: integration
        ref: "git bundle verify /tmp/virtuasaturn-pre-scrub.bundle; git bundle list-heads (main = 382a88c, origin/main = 34ae71f)"
        status: pass
    human_judgment: false
  - id: D3
    description: "The scrub rewrote main only; the origin URL is unchanged and origin/main remains an ancestor of the scrubbed main"
    requirement: REL-02
    verification:
      - kind: integration
        ref: "git remote get-url origin = https://github.com/szTheory/virtuasaturn.git; git merge-base --is-ancestor origin/main HEAD"
        status: pass
    human_judgment: false
  - id: D4
    description: "The post-scrub audit reports zero findings in all four categories and the headless gate stays green"
    requirement: REL-02
    verification:
      - kind: integration
        ref: "private_paths: public=0 local=0; secrets: public=0 local=0; protected: public=0 local=0; large: 0; ./scripts/check.sh --headless exit 0"
        status: pass
    human_judgment: false
  - id: D5
    description: "The publish gate refuses without the milestone audit and prints the exact push and gh release commands with a passed-audit fixture, without publishing"
    requirement: REL-02
    verification:
      - kind: integration
        ref: "scripts/release.sh --publish --dry-run (nonzero without MILESTONE_AUDIT); MILESTONE_AUDIT=/tmp/vs-milestone-audit-passed.md scripts/release.sh --publish --dry-run prints git push and gh release create; no tag, push or release exists"
        status: pass
    human_judgment: false
  - id: D6
    description: "The end-of-phase Owner Deck gate records the fresh Steam Deck install and bundled-demo run result with date, tarball SHA-256 and RetroArch version"
    requirement: REL-01
    verification: []
    human_judgment: true
    rationale: "Physical hardware evidence from the owner on a fresh Steam Deck; the owner reported an overall pass through ES-DE -> VirtuaSaturn Preview and did not separately record sound, movement, collect or restart, so the record stays at the granularity the owner supplied."

# Metrics
duration: 39min
completed: 2026-12-11
status: complete
---

# Phase 46 Plan 04: Owner scrub and Deck gate Summary

**Owner-authorized home-path scrub of local `main` with a verified backup bundle, a zero-finding post-scrub audit, a publish gate that still refuses without the milestone audit, and the Owner Deck gate recorded as an overall pass on RetroArch 1.22.2.**

## Performance

- **Duration:** 39 min (includes the owner checkpoint and the separate Deck-check session)
- **Started:** 2026-12-11T12:49:00Z
- **Completed:** 2026-12-11T13:28:00Z
- **Tasks:** 5 (4 auto/checkpoint tasks executed; the owner answered the Deck gate)
- **Files modified:** 11

## Accomplishments

- Sanitized the tracked planning files at HEAD: the six REVIEW-FIX reports now use `/Users/example/`, and AUTONOMY, 46-CONTEXT, 46-RESEARCH and 46-PATTERNS were reworded to "the owner's absolute home path" so the authorization and finding stay meaningful. No literal home path remains at HEAD.
- Created `/tmp/virtuasaturn-pre-scrub.bundle` over all refs and verified it with `git bundle verify`; the bundle head is the pre-scrub `main` at `382a88c`, and the origin tip is `34ae71f`. The owner was told to copy it to durable storage before the scrub.
- Wrote `/tmp/virtuasaturn-replace-text.txt` with the literal `old==>new` mapping to `/Users/example/` and ran `git filter-repo --force --refs main --replace-text`. Only `main` was rewritten; `git remote get-url origin` stayed `https://github.com/szTheory/virtuasaturn.git` and `origin/main` remains an ancestor.
- Post-scrub audit is clean in every category: `private_paths: public=0 local=0`, `secrets: public=0 local=0`, `protected: public=0 local=0`, `large: 0`. `./scripts/check.sh --headless` passes after the checklist commit.
- The publish gate was proven: `--publish --dry-run` refuses without a milestone audit and, with a `status: passed` fixture, prints the exact `git push` and `gh release create` commands without executing them. No tag, push or release exists.
- Recorded the Owner Deck gate: `pass` on 2026-12-11 for tarball `9ce629f7f00c3c8d9f2f83a4daf3e4a015ecad71147d10e72d3ecc20433db2e9` on RetroArch 1.22.2, with an honest note that the overall demo pass was observed through ES-DE -> VirtuaSaturn Preview and that sound, movement, collect and restart were not separately recorded.

## Task Commits

Each task was committed atomically:

1. **Task 1: Sanitize HEAD and create the verified pre-scrub backup** - `0f71a61` (fix)
2. **Task 3: Scrub main, re-audit, and prove the publish gate** - `1edb945` (docs)
3. **Task 5: Record the Owner Deck gate result** - `66d6589` (docs)

Task 2 (checkpoint:decision) and Task 4 (checkpoint:human-verify) are owner gates, not commits.

**Plan metadata:** committed after this SUMMARY.

### Scrub identifiers

- Pre-scrub plan base (ledger): `382a88cf7dfd77dc85a111b13c0e43dcb0f28213` — its post-scrub rewrite is `95bc446`.
- Post-scrub plan base used for the commit count: `95bc446`.
- Pre-scrub `origin/main`: `34ae71f4705c85245f409af8cee85b22ff25f5db` (unchanged; still an ancestor).
- Final task HEAD: `66d6589`.

## Files Created/Modified

- `.planning/AUTONOMY.md` - scrub authorization retained, path subject reworded.
- `.planning/phases/46-packaging-and-release-truth/46-CONTEXT.md` - finding reworded to the owner's absolute home path.
- `.planning/phases/46-packaging-and-release-truth/46-RESEARCH.md` - finding reworded; scrub procedure described without the literal.
- `.planning/phases/46-packaging-and-release-truth/46-PATTERNS.md` - sanitization target list and scrub example use `/Users/example/`.
- `.planning/phases/43-libretro-api-and-build-skeleton/43-REVIEW-FIX.md`, `43-REVIEW-FIX.iter2.md` - path prefix replaced with `/Users/example/`.
- `.planning/phases/44-content-and-video/44-REVIEW-FIX.md`, `44-REVIEW-FIX.iter2.md` - path prefix replaced with `/Users/example/`.
- `.planning/phases/45-input-and-audio/45-REVIEW-FIX.md`, `45-REVIEW-FIX.iter2.md` - path prefix replaced with `/Users/example/`.
- `release/CHECKLIST.md` - post-scrub commands and result, plus the Owner Deck pass with date, tarball digest, RetroArch version and the honest observation note.

## Decisions Made

- The scrub is literal-only and limited to `main`; `origin/main` and the remote are untouched, so the public prefix stays an ancestor.
- The prose records were reworded rather than mechanically replaced, so the audit finding and the owner authorization remain readable and truthful.
- Publication stays deferred: the phase neither pushed, tagged nor created a release, and the milestone audit remains the orchestrator's post-phase step.
- The Deck result is recorded at the granularity the owner supplied; no per-control claim was inferred.

## Deviations from Plan

None - the plan executed as written. Tasks 1-3 ran in the prior session behind the owner checkpoint; Task 5 recorded the owner's report verbatim.

## Known Stubs

None.

## Issues Encountered

- The scrub replaced the home-path prefix in the whole local history, so the parent of the sanitize commit already carried `/Users/example/` in the six REVIEW-FIX blobs; the post-scrub sanitize commit therefore shows only the four reworded prose files. The net sanitized state is correct and the audit is clean.
- `/tmp/virtuasaturn-pre-scrub.bundle` is volatile; the owner must copy it to durable storage before it is needed for recovery.

## User Setup Required

- Copy `/tmp/virtuasaturn-pre-scrub.bundle` to durable storage (it is the only mapping source for the rewritten local history).

## Next Phase Readiness

- Phase 46 is complete: release docs, verifier/audit, release driver and the scrub plus Owner Deck gate are all recorded.
- The milestone audit (`/gsd-audit-milestone`) must pass before `scripts/release.sh --publish`; publication remains an explicit owner stop.
- The public tree still tracks `.planning/`; the owner requested a planning-repo separation before any release.

---

*Phase: 46-packaging-and-release-truth*
*Completed: 2026-12-11*

## Self-Check: PASSED

- `release/CHECKLIST.md` records the Owner Deck pass, date, tarball SHA-256, RetroArch version and note; the task verification passed.
- `/tmp/virtuasaturn-pre-scrub.bundle` verifies and its heads are `382a88c` (main) and `34ae71f` (origin/main).
- `git grep -nF "$HOME/" HEAD` returns nothing; the post-scrub audit is zero in all four categories.
- `./scripts/check.sh --headless` exits 0.
- Commits `0f71a61`, `1edb945` and `66d6589` are ancestors of HEAD.
