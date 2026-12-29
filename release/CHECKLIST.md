# VirtuaSaturn release checklist

Repeatable release cadence for every milestone close. The first release is
special (LICENSE/NOTICE, full-history audit, first libretro core); later
releases are incremental. The software version is separate from the GSD
milestone id: `v0.1.0` maps to milestones v1.9-v1.11, and later milestones bump
the version while reusing this checklist.

## Automated release (release-please)

Releases are automated, sibling-style (nesturbator/muhtari): a push to `main`
opens or updates a release PR, the `Release` workflow auto-merges it with a
GitHub App token, and that merge creates a tag and a draft release. The
`publish` job then runs the Linux gate on the exact tagged SHA, builds the
libretro core in Docker (`scripts/release.sh --check --ci`), uploads the
12-member tarball with `SHA256SUMS`, and publishes the draft. The owner's only
release actions are Conventional Commit PR titles (`feat`/`fix`/`perf` drive
the version; `docs`/`chore`/`ci` do not release) and merging normal PRs — there
is no publish script or tag to run by hand.

`publish` runs automatically only when the tag `ci` job succeeded: the Linux
build and the libretro tests on the tagged commit. A failed or cancelled `ci` job
skips `publish` and leaves a draft. A manual `workflow_dispatch` republish runs
`publish` and skips `ci`, so read the `ci` failure before republishing.

`version.txt` is the single version source; `release-please-config.json` bumps
it and the version files (`release.sh`, `release_gate.py`, `.info`,
`src/libretro.c`, `tests/libretro_smoke.c`, README, INSTALL, docs) via
`extra-files`, and `CHANGELOG.md` is the release body. The honest-limits phrases
remain gated in the four shipped documents.

Required repository setup (one time): a GitHub App with contents + pull-request
+ issues write, exposed as the variable `VIRTUASATURN_APP_ID` and the secret
`VIRTUASATURN_APP_PRIVATE_KEY`. Without the App, the default token can publish
but cannot auto-merge the release PR (one merge click per release).

The `--check` path below exists for a local pre-merge verification only. It
never publishes; the release is published by the automated flow above.

## Release gate

Before any publish, every item must hold:

- Milestone audit and verification passed (the milestone audit reports `status: passed` or accepted `tech_debt`).
- Clean tree: `git status --porcelain` is empty at the release commit.
- Public-history audit passed: the audit always runs in full mode over every object reachable from the release commit (`--base HEAD`), so any finding in the history about to be pushed is blocking; local-only objects on other refs are reported and non-blocking. There is no diff-only mode.
- Pinned artifact: the `.so` is built in the pinned Debian image at the release commit.
- Tarball inventory: exactly `virtuasaturn_libretro.so`, `virtuasaturn_libretro.info`, `LICENSE`, `NOTICE`, `LICENSE-libretro`, `demo.vsimg`, `command-demo.vsimg`, `dual-plane-demo.vsimg`, `vdp1-breadth-demo.vsimg`, `INSTALL.md`, `docs/es-de-route.md` and `SHA256SUMS`.
- `SHA256SUMS` covers every other tarball member; the outer `.sha256` covers the tarball itself.
- Install/launch instructions are in `INSTALL.md` (native, Flatpak and ES-DE).
- Honest limits are stated in the release notes, README and `.info`.
- An explicit annotated tag exists at the audited commit; publish with `--verify-tag`.

## Build and check

`scripts/release.sh --check` builds the artifact in the pinned image, assembles
the tarball, writes `SHA256SUMS`, runs `scripts/verify_release.py` and
`scripts/audit_public_history.py`, and mutates nothing on the remote:

```sh
scripts/release.sh --check
```

To assert the install layout directly, pass both the tarball and the copied
install tree; `--install-layout` refuses without `--tarball` (`tarball_required`):

```sh
python3 -I scripts/verify_release.py --tarball build/release/<tarball> --install-layout build/release/install
```

## One-command owner-run publish

After the milestone audit is accepted and the owner Deck record is in place, the
default publish flow is the one-command wrapper:

```sh
bash scripts/publish_release.sh
```

It derives the tag from the manifest version (`v<version>`) and, before pushing
or publishing, proves the manifest commit equals `HEAD`, the public tree is
clean, the tarball digest equals the manifest and the owner Deck record carries
that digest; it then pushes the planning repo, requires
`scripts/release.sh --publish --dry-run` to PASS, and requires
`scripts/release.sh --publish` to PASS. It never rebuilds.

`bash scripts/publish_release.sh --verify-only` runs the preflight and the
publish dry-run without pushing or publishing. `scripts/release.sh --check`
remains the build step.

## Owner Deck check

The shipped profile-12 `vdp1-breadth-demo.vsimg` (2,948 bytes; SHA-256
`06a7369924fea848ce1d5f2abe7d8e7312d10f1200f995b509edd98111db44bd`, recorded in
`tests/fixtures/vdp1-breadth-demo/DEMO-VSIMG-PROVENANCE.md`) is byte-identical
to the demo shipped in `v0.3.0` (same git blob), and its expected observations
are unchanged. The `v0.3.0` owner Deck pass was deferred and no full
six-observable pass is recorded in this document, so the current v0.3.8 entry
below is a reduced digest-bound record and no full six-observable pass is
claimed; its four live checks are pending. The v0.3.7 entry is kept as history.
The `v0.2.0` release was published without an owner Deck record; the `v0.1.0`
profile-9 record below is historical and is not re-tested. Follow
[docs/es-de-route.md](../docs/es-de-route.md) on the exact `--check` tarball.

Route: docs/es-de-route.md (profile-9 command demo, v0.1.0)
Artifact: virtuasaturn-v0.1.0-linux-x86_64.tar.gz
Tested by: owner, on a Steam Deck, 2026-12-15
RetroArch: 1.22.2 (Flatpak)

| Observable | Result | Tarball SHA-256 | Date | RetroArch version |
|------------|--------|-----------------|------|-------------------|
| Boots to ES-DE | PASS — ES-DE available in Gaming Mode | ce24c774640b6f4619735f23f109e72b998e43cc16a5a650cd47be2440d53e4a | 2026-12-15 | 1.22.2 |
| launches the package as VirtuaSaturn (direct-load) | PASS — loaded from the existing Sega Saturn entry; the log confirms the exact staged core and command-demo.vsimg loaded with profile 9 preselected | ce24c774640b6f4619735f23f109e72b998e43cc16a5a650cd47be2440d53e4a | 2026-12-15 | 1.22.2 |
| profile-9 demo progress (sprite and bar) | PASS — live screenshot shows the checkerboard background and the full white bar; the bar's progression across frames was verified by the exact-core headless probe, and the live screenshot was taken after the fill (no watched live fill is claimed) | ce24c774640b6f4619735f23f109e72b998e43cc16a5a650cd47be2440d53e4a | 2026-12-15 | 1.22.2 |
| D-pad Right moves the sprite | PASS — the on-screen sprite moved with D-pad Right; Left also responded as the diagnostic | ce24c774640b6f4619735f23f109e72b998e43cc16a5a650cd47be2440d53e4a | 2026-12-15 | 1.22.2 |
| silence is the expected observation | PASS — no audio heard | ce24c774640b6f4619735f23f109e72b998e43cc16a5a650cd47be2440d53e4a | 2026-12-15 | 1.22.2 |
| clean return to ES-DE | PASS — View + Menu returned to ES-DE; the log confirms game and core unload | ce24c774640b6f4619735f23f109e72b998e43cc16a5a650cd47be2440d53e4a | 2026-12-15 | 1.22.2 |

D-pad Left is a diagnostic check outside the six recorded observables and is not
a seventh row.

Row 3 evidence qualifier: the live Deck observation confirms the checkerboard
background and the completed (full white) bar in one screenshot. The bar's
progressive fill across frames was verified on the same exact core by the
headless probe; the live screenshot was taken after the fill completed, so this
row does not claim a watched live fill.

### v0.3.7 reduced digest-bound record

The shipped `vdp1-breadth-demo.vsimg` is byte-identical to the demo shipped in
`v0.3.0` (same git blob; SHA-256
`06a7369924fea848ce1d5f2abe7d8e7312d10f1200f995b509edd98111db44bd`), and its
expected observations are unchanged, so the v1.12 reduced-record policy applies:
this is a reduced digest-bound record, not a full six-observable pass, and no
full six-observable pass is claimed.

| Item | Value |
|------|-------|
| Route | `docs/es-de-route.md` (version-independent; it names no release version or versioned tarball name) |
| Artifact | `virtuasaturn-v0.3.7-linux-x86_64.tar.gz` |
| Pinned epoch | `SOURCE_DATE_EPOCH=1797908951` |
| Rehearsal tarball SHA-256 | `a5aa28248ef253ec2e5697ec7c4383e51db6c8a42616d888a49c738032566ab9` |
| Basis | the shipped `vdp1-breadth-demo.vsimg` is byte-identical to the demo shipped in `v0.3.0` (same git blob; SHA-256 `06a73699…db44bd`) and its expected observations are unchanged, so the v1.12 reduced-record policy applies; no full six-observable pass is claimed |
| Owner confirmation | **deferred 2026-12-22** — the owner had no ES-DE/Deck access at close. The published artifact is bound to `a20943a58f7a52be1ba56e9ef02149040698833a2a9f1749ab1004a5685c76a2`. Change trigger: a reduced digest-bound record is due when the owner next has Deck access; a full six-observable pass is required only if the shipped demo or its expected observations change. |

The rehearsal digest above is **machinery evidence** only. Two digests are
recorded, and they bind different gates:

- The **`--publish` owner record** must carry the **manifest (rehearsal) digest**
  above. `scripts/release.sh --publish` runs `require_owner_record`, which
  requires the owner Deck record to contain the manifest digest as a whole
  token; a record that carries only the published digest is refused.
- The **published `.sha256` digest** (read from the release after publication)
  is what the published notes body binds and what the orchestrator records
  separately after the automated publish.

The publish job builds at the tagged commit without the pinned epoch, so the
published digest is not claimed to equal the rehearsal digest.

### Publication and CI confirmation (v0.3.7)

- The automated release-please flow publishes from the exact tagged commit.
- The `Release` workflow runs `scripts/release.sh --check --ci` (build once,
  verify, upload) and refuses to rebuild.
- The `Release` workflow publishes the draft with
  `gh release edit "$TAG" --draft=false`, i.e. with release-please's
  `CHANGELOG.md` body; no automation uploads or applies the notes source.
- After publication, the orchestrator regenerates the body from
  `docs/release-notes-v0.3.7.md`: substitute the released `.sha256` digest (read
  from the published `.sha256` asset) for `{{TARBALL_SHA256}}` into a distinct
  path such as `build/release/RELEASE-NOTES-v0.3.7.published.md`, append the
  audit's `build/release/accepted-debt.txt` after a blank line, then run
  `gh release edit v0.3.7 --notes-file build/release/RELEASE-NOTES-v0.3.7.published.md`.
- The `build/release/RELEASE-NOTES-v0.3.7.md` file that
  `scripts/release.sh --check` writes holds the **rehearsal** digest. It is
  machinery evidence only and must never be passed to `gh release edit`; the
  published body must come from the regenerated `.published.md` file.
- The published tarball digest is confirmed against the attached `.sha256`.
- `main` CI must be green at the release commit, and the weekly/platform macOS
  job is included; the last observed `origin/main` `core` run at `3cb992f`
  failed on an external apt-source 403, not a test, so a green re-run or a
  post-push run is required before publication.
- No attested claim is made.

### v0.3.8 reduced digest-bound record

The shipped `vdp1-breadth-demo.vsimg` has the same git blob as at tag `v0.3.7`
(SHA-256 `06a7369924fea848ce1d5f2abe7d8e7312d10f1200f995b509edd98111db44bd`), and
its expected observations are unchanged, so the v1.12 reduced-record policy
applies: this is a reduced digest-bound record, not a full six-observable pass,
and no full six-observable pass is claimed.

| Item | Value |
|------|-------|
| Route | `docs/es-de-route.md` (unchanged; it names no release version or versioned tarball name) |
| Artifact | `virtuasaturn-v0.3.8-linux-x86_64.tar.gz` |
| Pinned epoch | `SOURCE_DATE_EPOCH=1798550924` |
| Rehearsal tarball SHA-256 | `e4c319a664dfea7daad1ce9569b6e851e33e648cf90ca2cded18b27245cbbdcc` |
| Published tarball SHA-256 | `9d434076a258ec706d37a294a50bceb246edbe7bac9878fc59e231a2bfb758c9` |
| Published | 2026-12-29T13:56:55Z by the automatic path, tag `v0.3.8` at `84336a8` |
| Basis | same demo blob as `v0.3.7` and unchanged expected observations |
| Live checks | **pending**: ES-DE launch, colour cycling, D-pad response and quit |

The rehearsal digest is **machinery evidence** only. The published `.sha256`
digest, read from the released asset, is the binding one. The publish job builds
at the tagged commit without the pinned epoch, so the published digest is not
claimed to equal the rehearsal digest.

### Publication and CI confirmation (v0.3.8)

- The automated release-please flow publishes from the exact tagged commit.
- `publish` starts automatically only after the tag `ci` job succeeds.
- The `Release` workflow runs `scripts/release.sh --check --ci` (build once,
  verify, upload) and refuses to rebuild.
- The `Release` workflow publishes the draft with
  `gh release edit "$TAG" --draft=false`, i.e. with release-please's
  `CHANGELOG.md` body; no automation uploads or applies the notes source.
- As soon as the draft becomes public, the orchestrator regenerates the body from
  `docs/release-notes-v0.3.8.md`: substitute the released `.sha256` digest (read
  from the published `.sha256` asset) for `{{TARBALL_SHA256}}` into a distinct
  path such as `build/release/RELEASE-NOTES-v0.3.8.published.md`, append the
  audit's `build/release/accepted-debt.txt` after a blank line, then run
  `gh release edit v0.3.8 --notes-file build/release/RELEASE-NOTES-v0.3.8.published.md`.
- The `build/release/RELEASE-NOTES-v0.3.8.md` file that
  `scripts/release.sh --check` writes holds the **rehearsal** digest. It is
  machinery evidence only and must never be passed to `gh release edit`; the
  published body must come from the regenerated `.published.md` file.
- The published tarball digest is confirmed against the attached `.sha256`.
- `main` CI (`core`, `Release` and `platform`, including the macOS job) must be
  green at each pushed or merged commit.
- No attested claim is made.

## Published release

| Item | Value |
|------|-------|
| Release | `v0.1.0` (public, not draft; published 2026-12-16T02:54:19Z) |
| Tag commit | `93ebc93` |
| Tarball SHA-256 | `ce24c774640b6f4619735f23f109e72b998e43cc16a5a650cd47be2440d53e4a` |
| Assets | `virtuasaturn-v0.1.0-linux-x86_64.tar.gz` and its `.sha256` |

The published per-item record is the release notes' Owner Deck check section;
the notes carry the same digest, the six-row record and the accepted debt.

## Version bump for later milestones

Change all of these together, then re-run the gate:

- `VERSION` and `MILESTONE` in `scripts/release.sh` (for example `0.1.0` and `v1.11`)
- the `VERSION`/`MILESTONE` defaults in `scripts/release_gate.py` (its
  `check_release_shell` self-test asserts the same values)
- `display_version` in `virtuasaturn_libretro.info`
- `library_version` in `src/libretro.c`
- `library_version` in `tests/libretro_smoke.c` (the smoke test's hardcoded assertion)
- `INSTALL.md`, `README.md` and `docs/libretro-core.md` (the version string and tarball name)
- the annotated tag (`git tag -a vX.Y.Z`)
- the release notes (`docs/release-notes-vX.Y.Z.md`; the verifier derives this name from `--version`)

`scripts/verify_release.py --version` fails when the version drifts in the
tarball name, the `.info`, `src/libretro.c`, `INSTALL.md`, `README.md` or
`docs/libretro-core.md`.

## Authorized history scrub (first release only)

The owner authorized one destructive local rewrite limited to private-path
replacement (AUTONOMY.md, 2026-12-11); the owner selected **proceed** at the
blocking-human checkpoint on 2026-12-11 after the backup bundle verified. Keep a
backup bundle outside the repository, and do not rewrite `origin/main`.

1. Create and verify a backup bundle outside the repository:

```sh
git bundle create /tmp/virtuasaturn-pre-scrub.bundle --all
git bundle verify /tmp/virtuasaturn-pre-scrub.bundle
```

2. Write a replace-text file that maps the owner's absolute home-path prefix to
   `/Users/example/` (git-filter-repo literal format `old==>new`):

```text
<owner home-path prefix>==>/Users/example/
```

3. Rewrite only local `main`:

```sh
git filter-repo --force --refs main --replace-text /tmp/virtuasaturn-replace-text.txt
```

4. Do not rewrite `origin/main`; do not delete refs or releases.
5. Sanitize the tracked planning files at HEAD to `/Users/example/` paths.
6. Re-run the audit and require the private-path category empty:

```sh
python3 -I scripts/audit_public_history.py --repo . --report /tmp/vs-audit-post-scrub.txt
```

7. Push the scrubbed history, then publish.

- **Published `.sha256` (binding digest):** `a20943a58f7a52be1ba56e9ef02149040698833a2a9f1749ab1004a5685c76a2` — read from the released asset after publication and bound into the published release body.

### Post-scrub result (2026-12-11)

- `git filter-repo --force --refs main --replace-text /tmp/virtuasaturn-replace-text.txt` rewrote `main` only; `git remote get-url origin` stayed `https://github.com/szTheory/virtuasaturn.git`.
- `git merge-base --is-ancestor origin/main HEAD` passes: the public prefix is unchanged and remains an ancestor.
- Post-scrub audit: `private_paths: public=0 local=0`, `secrets: public=0 local=0`, `protected: public=0 local=0`, `large: 0`.
- `./scripts/check.sh --headless` passes.
- No `v0.1.0` tag, push or GitHub release exists.

The orchestrator, not phase execution, runs the milestone audit before the
release PR is merged (see Post-milestone publish).

## Post-milestone publish

The orchestrator, not phase execution, runs the milestone audit after the
milestone audit reports `status: passed` or accepted `tech_debt`. Publishing is
automatic: squash-merge the release PR and the `Release` workflow tags, builds
and publishes. There is no publish script and no tag to push by hand.
