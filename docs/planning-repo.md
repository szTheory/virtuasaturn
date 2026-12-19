# Planning repository

Planning artifacts (OpenGSD state, research, phase history, evidence notes and
owner-specific records) live in a **separate private git repository** mounted at
`.planning/`. The public repository carries code, tests, build recipes and
deliberately published evidence only.

## Why not a submodule

A git submodule was evaluated and rejected for this repository:

- A submodule records a **gitlink and commit SHAs in the public repository**, and
  every planning commit would dirty the public tree unless ignored.
- A public clone without access to the private repository cannot initialize the
  submodule, so `git clone` stops being normal for public users.
- OpenGSD's commit helper runs `git add` on planning paths; git refuses paths
  inside a submodule, so planning commits would fail.

An ignored nested clone has none of those problems. The public repository holds
no pointer, no private SHAs and no planning content.

## Layout

```
virtuasaturn/                  public repo (code, tests, docs, evidence)
  .gitignore                   ignores .planning/
  gsd-core/bin/gsd-tools.cjs   project-local shim (see below)
  scripts/planning.sh          private-repo helper
  scripts/install-git-hooks.sh installs .githooks/
  .githooks/post-commit        auto-commits planning after a public commit
  .githooks/pre-push           refuses a public push with unsynced planning
  docs/planning-repo.md        this file
  .planning/                   private repo (ignored by the public repo)
```

## How OpenGSD keeps working

The workflows resolve `gsd-tools` at `./gsd-core/bin/gsd-tools.cjs` before the
global install. That shim:

- delegates every command except `query commit` to the real gsd-tools
  (`GSD_REAL_TOOLS`, default `~/.claude/gsd-core/bin/gsd-tools.cjs`);
- routes `query commit` with paths under `.planning/` (or no paths) to the
  private repository;
- routes code commits to the public repository;
- splits a mixed code+planning commit into two commits and reports the public
  hash.

`commit_docs: false` in `.planning/config.json` still suppresses planning
commits. A missing `.planning/` (a public clone) makes planning commits return
`skipped` and leaves code commits working.

## Setup

```sh
# One-time, with access to the private repo:
scripts/planning.sh setup <private-repo-url>
scripts/install-git-hooks.sh
```

`scripts/planning.sh doctor` reports presence, remote, uncommitted files and
unpushed commits.

## Daily use

- Public commits auto-commit pending planning changes via `post-commit`.
- Planning-only work (discuss/plan) has no public commit; run
  `scripts/planning.sh push` at a phase boundary, or let the next public commit
  sync it.
- `pre-push` refuses a public push while planning is uncommitted or unpushed.

## Trade-offs and known limits

- The shim covers the flags the workflows use (`--files`, `--files-removed`,
  `--amend`, `--no-verify`, `--raw`). A non-`none` branching strategy is not
  implemented; this project uses `none`.
- Mixed code+planning commits become two commits; callers see the code hash.
- Planning-only phases need a phase-boundary `planning.sh push` for the remote
  to see them promptly; the local private commit is automatic.
- Public clones have no `.planning/`; GSD commands that require it fail as they
  would in any non-GSD checkout. CI does not need it: `core.yml` builds the core
  only, and the full headless gate is local.
- The public repository's **existing history** still contains `.planning/` from
  before this split. Removing it from history is a separate, owner-decided
  rewrite; this change only stops new planning content from entering the public
  repository.
- `scripts/release.sh --check` reads the milestone audit from
  `.planning/milestones/`, so it only works where the private repository is
  mounted. Publishing itself is the automated release-PR merge, which runs in
  CI; a local `--check` is verification only and never publishes.

## Verification

```sh
git status --porcelain                 # public tree clean; .planning ignored
git -C .planning status --porcelain    # private tree status
scripts/planning.sh doctor
node gsd-core/bin/gsd-tools.cjs query init.milestone-op   # delegates
```
