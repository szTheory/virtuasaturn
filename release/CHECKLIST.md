# VirtuaSaturn release checklist

Repeatable release cadence for every milestone close. The first release is
special (LICENSE/NOTICE, full-history audit, first libretro core); later
releases are incremental. The software version is separate from the GSD
milestone id: `v0.1.0` maps to milestones v1.9-v1.11, and later milestones bump
the version while reusing this checklist.

## Release gate

Before any publish, every item must hold:

- Milestone audit and verification passed (the milestone audit reports `status: passed` or accepted `tech_debt`).
- Clean tree: `git status --porcelain` is empty at the release commit.
- Full-history audit passed for the first release; the full audit is rerun for later releases (the audit has no diff-scoped mode).
- Pinned artifact: the `.so` is built in the pinned Debian image at the release commit.
- Tarball inventory: exactly `virtuasaturn_libretro.so`, `virtuasaturn_libretro.info`, `LICENSE`, `NOTICE`, `LICENSE-libretro`, `demo.vsimg`, `command-demo.vsimg`, `INSTALL.md`, `docs/es-de-route.md` and `SHA256SUMS`.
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

## Owner Deck check

The single Deck pass covers the profile-9 command demo only; profile-5 audio
was tested for the earlier preview and is not re-tested. Follow
[docs/es-de-route.md](../docs/es-de-route.md) on the exact `--check` tarball and
record each observable:

| Observable | Result | Tarball SHA-256 | Date | RetroArch version |
|------------|--------|-----------------|------|-------------------|
| Boots to ES-DE | pending | pending | pending | pending |
| launches the package as VirtuaSaturn (direct-load) | pending | pending | pending | pending |
| profile-9 demo progress (sprite and bar) | pending | pending | pending | pending |
| D-pad Right moves the sprite | pending | pending | pending | pending |
| silence is the expected observation | pending | pending | pending | pending |
| clean return to ES-DE | pending | pending | pending | pending |

The published per-item record is the release notes' Owner Deck check section;
this checklist row is updated after publication.

## Version bump for later milestones

Change all of these together, then re-run the gate:

- `VERSION` and `MILESTONE` in `scripts/release.sh` (for example `0.1.0` and `v1.11`)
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

### Post-scrub result (2026-12-11)

- `git filter-repo --force --refs main --replace-text /tmp/virtuasaturn-replace-text.txt` rewrote `main` only; `git remote get-url origin` stayed `https://github.com/szTheory/virtuasaturn.git`.
- `git merge-base --is-ancestor origin/main HEAD` passes: the public prefix is unchanged and remains an ancestor.
- Post-scrub audit: `private_paths: public=0 local=0`, `secrets: public=0 local=0`, `protected: public=0 local=0`, `large: 0`.
- `./scripts/check.sh --headless` passes.
- No `v0.1.0` tag, push or GitHub release exists.

The orchestrator, not phase execution, runs the milestone audit before
`--publish` (see Post-milestone publish).

## Post-milestone publish

The orchestrator, not phase execution, runs `scripts/release.sh --publish`
after the milestone audit reports `status: passed` or accepted `tech_debt`.
The phase itself never pushes, tags or creates a release.

```sh
scripts/release.sh --publish
```

`--publish` pushes `main`, pushes the annotated `vX.Y.Z` tag, and creates the
GitHub release with the tarball, the `.sha256` asset and the release notes.
