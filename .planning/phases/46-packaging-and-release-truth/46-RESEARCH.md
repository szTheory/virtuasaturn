# Phase 46: Packaging and release truth - Research

**Researched:** 2026-12-11
**Domain:** libretro release packaging, RetroArch/Steam Deck install, ES-DE launch, public-history audit, GitHub release publication
**Confidence:** HIGH for repo observations and primary-source documentation; MEDIUM for owner-environment assumptions (Deck software, private-path disposition)

Labels used below: **[OBSERVED]** = read from the repo or run read-only this session; **[CITED]** = official documentation; **[VERIFIED]** = tool-confirmed and authoritative; **[INFERENCE]** = reasoned from evidence; **[RECOMMENDATION]** = proposed; **[UNKNOWN]** = not observed.

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

#### Release artifact and layout
- Build the `.so` inside the pinned Debian x86_64 Docker image at the release commit; assemble `virtuasaturn-v0.1.0-linux-x86_64.tar.gz` containing `virtuasaturn_libretro.so`, `virtuasaturn_libretro.info`, `LICENSE`, `NOTICE`, `SHA256SUMS`, `demo.vsimg` and a short `INSTALL.md`; `SHA256SUMS` covers every other file in the tarball. — **Reversibility:** reversible — release packaging.
- Add a repeatable `scripts/release.sh` (and a concise checklist in docs) that builds the artifact in the pinned image, assembles the tarball, writes `SHA256SUMS`, prints/attaches the notes, tags and publishes. Later milestones reuse it with a new version. — **Reversibility:** reversible — release tooling.
- Version `v0.1.0` is separate from the GSD milestone id; the notes state the mapping to milestone v1.9. — **Reversibility:** reversible — metadata.

#### Honest limits and notes
- The release notes, README and `.info` state every limit from the roadmap: no retail disc/BIOS/firmware, no commercial-game compatibility, profile-5 graphics only, synthetic time, no save states/rewind/run-ahead/netplay, no cheats or memory search, one digital pad, NTSC only, model-derived audio rate, unmeasured real-time performance, experimental. The demo is the authored `.vsimg`, not a retail game. — **Reversibility:** reversible — documentation.
- The 44.1 kHz WAV label and the `526 * fps` declared rate are explained as synthetic-cadence policy, not hardware timing. — **Reversibility:** reversible — documentation.

#### Install and launch
- Document native Linux (`~/.config/retroarch/cores/` and the Core Info `info/` directory) and Flatpak/Steam Deck (`~/.var/app/org.libretro.RetroArch/config/retroarch/cores/` and `.../info/`) paths, the `.info` file's role, and an ES-DE-compatible `-L` launch path for `demo.vsimg`. — **Reversibility:** reversible — documentation.
- A fresh Deck installs the tarball and runs the bundled demo with sound and controls; the owner performs that hardware check as the release gate. — **Reversibility:** reversible — owner validation.

#### Public-history audit and publication
- Run a full-history audit over all 1,246+ commits for protected firmware/BIOS/disc/save content, private paths, credentials/secrets and unexpected large binaries; record the exact commands, scope and result. The audit is read-only. — **Reversibility:** reversible — read-only audit.
- Publish only after the audit passes, the tree is clean and verification is green: push `main` (full local history) and create the `v0.1.0` GitHub release with the tarball and notes on the existing public repository. This is the owner-authorized first publication (AUTONOMY.md, 2026-12-10). A finding that would require rewriting public history is an explicit owner stop, not an autonomous action. — **Reversibility:** one-way — publication is public and may be cached/indexed; authorized explicitly for this release.
- Do not commit or ship firmware, discs, saves, cartridge dumps or SDK material; no secrets or private paths in tracked artifacts or public CI. — **Reversibility:** reversible — content policy.

### Claude's Discretion
The exact tarball filename, notes wording, audit command set and script structure are at Claude's discretion, within the roadmap's required files and honest-limit list.

### Deferred Ideas (OUT OF SCOPE)
Retail disc/BIOS boot, commercial compatibility, profiles 6-9, save states/rewind/netplay, cheats, PAL, multitap/analog, a 44.1 kHz in-core resampler, hosted CI and measured real-time performance.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| REL-01 | RetroArch and Steam Deck install/launch instructions cover native and Flatpak core directories, the `.info` file, and an ES-DE-compatible launch path; a fresh Deck installs the tarball and runs the bundled `demo.vsimg` with sound and controls. | Verified Core Info defaults and the Flatpak read-only info path; verified ES-DE `%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/... %ROM%` convention and custom-system file; install/launch examples; owner hardware gate. |
| REL-02 | The first public release (`v0.1.0`) carries the `.so`, `.info`, LICENSE/NOTICE, `SHA256SUMS` and honest limits, and is published on the existing public repository after a clean public-history audit. | Pinned-artifact provenance chain; tarball inventory and checksum verification; canonical limits gate; read-only all-refs audit method with observed findings; `gh release create` mechanics; owner stop for history rewrite. |
| REL-03 | The end-of-milestone release cadence is recorded and repeatable: a release script/checklist builds the artifact, writes checksums and notes, tags, and publishes; later milestones publish incremental cores. | Two-stage `scripts/release.sh` (`--check` / `--publish`); checklist; version/tag mapping check; dirty-tree/audit/verification gates; negative controls. |
</phase_requirements>

## Summary

The repo already contains most of the release machinery: a pinned Debian `Dockerfile.libretro` that builds twice and compares the stripped `.so`, `scripts/verify_libretro_artifact.sh` that asserts ELF/SONAME/exports/libc-only, the `.info`, the authored `demo.vsimg`, the Apache-2.0 `LICENSE`, the `NOTICE` with the MIT `libretro.h` notice, and the vendored MIT text. Phase 46 is primarily the release unit, the install/launch truth, the read-only public-history audit, and the publication gate.

Three findings change the plan. First, the existing install docs' Core Info path is not the default on either target: the Flatpak ships `libretro_info_path = "@prefix@/share/libretro/info"` (i.e. `/app/share/libretro/info`, read-only), and a native source build's default is typically the `cores` directory (or a packaged `/usr/share/libretro/info`), not `~/.config/retroarch/info`. The docs must teach Settings → Directory → Core Info and the Flatpak override, not assert the wrong path. Second, ES-DE does not read the `.info`; ES-DE compatibility means a custom `es_systems.xml` entry using `%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/virtuasaturn_libretro.so %ROM%` and the Flatpak core directory already present in ES-DE's find rules. Third, the full-history audit already shows the owner's absolute home path in 6 tracked planning files and in 231 local-only commits (all ahead of `origin/main`; nothing public contains the real path). That is a pre-publication owner decision, not something to rewrite autonomously.

**Primary recommendation:** Implement a two-stage `scripts/release.sh` (`--check` builds/assembles/verifies/audits without network mutation; `--publish` is gated), a read-only `scripts/audit_public_history.py` that reports findings with a public/local split, a `scripts/verify_release.py` that proves tarball inventory, checksums, artifact-digest equality, version/tag mapping and every honest limit, correct the Core Info/ES-DE guidance, sanitize the 6 planning files, and make the private-path disposition and the fresh-Deck hardware check explicit owner gates.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Build the Linux x86_64 `.so` | Build/CI (pinned Debian container) | — | The Dockerfile is the reproducibility boundary; the host only orchestrates. |
| Assemble tarball and `SHA256SUMS` | Release tooling (local shell/Python) | Build/CI | Must use the exact extracted artifact, not a host rebuild. |
| Verify artifact ABI and tarball contents | Release tooling | Build/CI | `verify_libretro_artifact.sh` plus a new release verifier. |
| Read-only public-history audit | Local tooling (read-only git) | — | No network mutation; scans all reachable refs. |
| RetroArch metadata (`.info`) | Frontend (RetroArch) | Release tooling | RetroArch parses the `.info` from its configured Core Info directory. |
| ES-DE launch | Frontend (ES-DE) | Release docs | ES-DE uses its own `es_systems.xml`, not the `.info`. |
| Install/launch instructions | Documentation | Release tooling | README, `docs/libretro-core.md`, tarball `INSTALL.md`. |
| Push `main`, tag `v0.1.0`, create GitHub release | GitHub remote | Release tooling | One-way publication; gated by audit/verification/owner. |
| Fresh Steam Deck install and play check | Owner / hardware | — | Cannot be automated in this environment. |

## Standard Stack

### Core

| Tool | Version / identity | Purpose | Why standard |
|------|-------------------|---------|--------------|
| Git | 2.x (host) | Full-history audit, tag, push | The only authoritative view of reachable history. |
| GitHub CLI (`gh`) | 2.106.1 [OBSERVED] | Create the `v0.1.0` release and upload assets | Official GitHub client; avoids hand-rolling API calls. |
| Docker + buildx | 29.5.2 / buildx 0.34.0 [OBSERVED] | Build the pinned `linux/amd64` artifact | The existing Dockerfile is the reproducibility boundary. |
| GNU coreutils `sha256sum` | host `/sbin/sha256sum`; macOS `shasum -a 256` fallback | Checksums | Standard, verifiable format. |
| GNU tar + gzip | inside Debian container | Deterministic tarball | GNU tar supports sorted names/fixed mtime/owner; macOS bsdtar differs. |
| POSIX `sh` | host | `scripts/release.sh` | Matches existing `scripts/check.sh` style. |
| Python 3 stdlib | 3.15.2 [OBSERVED] | Audit and release verification scripts | No new dependency; stdlib is sufficient for git plumbing and tarball checks. |
| RetroArch | target frontend | Core loading, `.info`, audio/video | The release is a RetroArch core. |
| ES-DE | target frontend | Game-system launch | The required ES-DE-compatible launch path. |

### Supporting

| Tool | Version | Purpose | When to use |
|------|---------|---------|-------------|
| gitleaks | 8.30.1 [OBSERVED] | Optional secret-scan cross-check | Cross-check the built-in audit; 13 observed false positives need an allowlist. |
| trufflehog | installed [OBSERVED] | Optional secret-scan cross-check | Alternative scanner with binary/archive handling; not a gate. |
| `file`, `nm`, `readelf`, `ldd` | Debian binutils/file in container | Artifact ABI checks | `readelf`/`ldd` are Linux-only; run inside the container. |

### Alternatives Considered

| Instead of | Could use | Tradeoff |
|------------|-----------|----------|
| `gh release create` | Raw GitHub REST via `curl` | `gh` handles auth, draft/upload/publish, notes files and labels; less code. |
| Built-in regex audit | Gitleaks/TruffleHog as the gate | Scanners are stronger but add a tool/version dependency and produce false positives; use them as cross-checks. |
| GNU tar in container | macOS `bsdtar` on host | bsdtar lacks the same determinism flags; the container is the reproducible environment. |
| Local `release.sh` | Hosted release workflow | A workflow needs `contents: write` and a new authority/security surface; not justified for one release. |
| Separate `.sha256` asset | Digest only in notes | Both is best: notes are human-readable, the asset is machine-checkable. |

**Installation:** No new language packages. The only external build artifact is the already-pinned Debian base image:

```text
debian:bookworm-slim@sha256:e67eeead736ff7bbe258ef088bff683635c561b1fcfefad0806c1df4ab49ce0e
```
[VERIFIED: Dockerfile.libretro:6]

## Package Legitimacy Audit

This phase adds no npm/PyPI/crates package. The external artifacts are the pinned Docker base image and preinstalled host tools.

| Item | Registry/source | Age/version | Downloads | Source repo | Verdict | Disposition |
|------|-----------------|-------------|-----------|-------------|---------|-------------|
| `debian:bookworm-slim` | Docker Hub | digest-pinned | n/a | debian.org | OK | Approved; digest already pinned |
| `gh` | Homebrew | 2.106.1 | n/a | github.com/cli/cli | OK | Approved; installed and authenticated |
| Docker / buildx | Docker Desktop | 29.5.2 / 0.34.0 | n/a | docker.com | OK | Approved; installed |
| gitleaks | Homebrew | 8.30.1 | n/a | github.com/gitleaks/gitleaks | OK | Optional cross-check only |
| trufflehog | Homebrew | installed | n/a | github.com/trufflesecurity/trufflehog | OK | Optional cross-check only |

**Packages removed due to SLOP verdict:** none.
**Packages flagged as suspicious [SUS]:** none.

## Architecture Patterns

### System Architecture Diagram

```text
release commit (clean tree)
        |
        v
[docker buildx --platform linux/amd64 -f Dockerfile.libretro]
        |
        +--> two clean trees, strip, cmp (reproducible within build)
        +--> libretro_smoke + libretro_determinism_scan
        +--> verify_libretro_artifact.sh
        |
        v
extract stripped virtuasaturn_libretro.so
        |
        +--> SHA-256 of the .so  ------------------------------+
        |                                                      |
        v                                                      |
[assemble tarball in Debian container]                          |
  virtuasaturn_libretro.so                                     |
  virtuasaturn_libretro.info                                   |
  LICENSE                                                      |
  NOTICE                                                       |
  LICENSE-libretro (vendored MIT)                              |
  demo.vsimg                                                   |
  INSTALL.md                                                   |
  SHA256SUMS  (covers every other file)                        |
        |                                                      |
        v                                                      |
[verify_release.py] <------------------------------------------+
  inventory exact, sha256sum -c, .so digest equality,
  version/tag mapping, docs limits gates
        |
        v
[audit_public_history.py]  (read-only; all refs)
  protected content / private paths / secrets / large binaries
  report public vs local-only findings
        |
        v
   GATE: audit pass? clean tree? verification pass?
        |                         |
       no                        yes
        |                         |
   stop / owner                 owner Deck hardware check
                                  |
                                  v
                         [scripts/release.sh --publish]
                           git push origin main
                           git tag -a v0.1.0; git push origin v0.1.0
                           gh release create v0.1.0 ... --verify-tag --latest
```

### Recommended Project Structure

```text
scripts/
├── release.sh                  # two-stage build/assemble/verify/publish
├── audit_public_history.py     # read-only all-refs audit
└── verify_release.py           # tarball/checksum/digest/docs gates
docs/
├── release-notes-v0.1.0.md     # release notes (also used by gh -F)
└── libretro-core.md            # corrected install/launch/limits
INSTALL.md                      # short tarball install/launch/limits
README.md                       # new libretro release section
virtuasaturn_libretro.info      # add notes= with the limits
release/
├── limits.txt                  # canonical limit phrases checked by verify_release.py
└── CHECKLIST.md                # cadence checklist
```

### Pattern 1: Two-stage release script

**What:** `scripts/release.sh --check` builds, assembles, verifies and audits without mutating the remote. `scripts/release.sh --publish` performs the push/tag/release only after the same gates and an explicit confirmation.

**When to use:** Every milestone release; later milestones reuse it with a new version.

**Sketch:**

```sh
#!/bin/sh
set -eu
VERSION=${VERSION:-0.1.0}
TARBALL="virtuasaturn-v${VERSION}-linux-x86_64.tar.gz"
OUT="build/release"

case "${1:-}" in
  --check|--publish) MODE=$1 ;;
  *) echo "usage: $0 --check|--publish" >&2; exit 2 ;;
esac

[ -z "$(git status --porcelain)" ] || { echo "dirty tree" >&2; exit 1; }
git rev-parse --verify "v${VERSION}" >/dev/null 2>&1 && { echo "tag exists" >&2; exit 1; }

mkdir -p "$OUT"
docker buildx build --platform linux/amd64 \
  --build-arg SOURCE_DATE_EPOCH="$(git log -1 --format=%ct)" \
  -f Dockerfile.libretro -t virtuasaturn-libretro:"$VERSION" .

id=$(docker create virtuasaturn-libretro:"$VERSION")
trap 'docker rm -f "$id" >/dev/null 2>&1 || true' EXIT INT TERM
docker cp "$id:/src/build-libretro/virtuasaturn_libretro.so" "$OUT/virtuasaturn_libretro.so"

# assemble in a container for GNU tar determinism
docker run --rm -v "$PWD/$OUT:/out:ro" -v "$PWD:/src:ro" \
  debian:bookworm-slim@sha256:e67eeead736ff7bbe258ef088bff683635c561b1fcfefad0806c1df4ab49ce0e \
  sh -c '... tar --sort=name --mtime=@$SOURCE_DATE_EPOCH --owner=0 --group=0 --numeric-owner ...'

python3 -I scripts/verify_release.py --tarball "$OUT/$TARBALL" --version "$VERSION"
python3 -I scripts/audit_public_history.py --report "$OUT/audit.txt"

if [ "$MODE" = --publish ]; then
  git push origin main
  git tag -a "v${VERSION}" -m "VirtuaSaturn v${VERSION} (milestone v1.9)"
  git push origin "v${VERSION}"
  gh release create "v${VERSION}" "$OUT/$TARBALL" "$OUT/$TARBALL.sha256" \
    --title "VirtuaSaturn v${VERSION}" \
    --notes-file "docs/release-notes-v${VERSION}.md" \
    --verify-tag --latest
fi
```

[RECOMMENDATION] The exact script structure is Claude's discretion; the important properties are: no publish by default, dirty-tree/tag/audit/verification gates, and the exact extracted `.so`.

### Pattern 2: Pinned-artifact provenance chain

**What:** Prove the `.so` in the tarball is the artifact built by the pinned recipe.

1. Build in the pinned image; the Dockerfile builds two clean trees, strips both and `cmp`s them. [VERIFIED: Dockerfile.libretro:35-48]
2. Extract `/src/build-libretro/virtuasaturn_libretro.so` from the image.
3. Compute its SHA-256 and record it.
4. Assemble the tarball from that exact file (no rebuild, no re-strip).
5. `sha256sum -c SHA256SUMS` inside the extracted tarball.
6. Compare the extracted tarball `.so` digest to the recorded digest (`cmp` or SHA-256 equality).
7. Run `scripts/verify_libretro_artifact.sh` on the extracted `.so`.

**Limit:** the base image is digest-pinned, but apt packages resolve from live bookworm repositories; the two-build `cmp` proves reproducibility within one build, not across time. State this in the release notes/INSTALL. [VERIFIED: Dockerfile.libretro:11-13]

### Pattern 3: Read-only all-refs audit with a public/local split

**What:** Scan every reachable blob from every ref; classify findings; report whether a finding is already on `origin/main` (public) or only in local commits.

```sh
# Every reachable object from all refs + HEAD; excludes unreachable/dangling objects.
git rev-list --objects --all --no-object-names > /tmp/oids
# Metadata for size/type; content for magic/regex scans.
git cat-file --batch-check='%(objecttype) %(objectname) %(objectsize) %(rest)' < /tmp/oids
# Paths/extensions:
git rev-list --objects --all | awk '{print $1, $2}'
# Blob content (binary-safe, NUL-delimited for parsing):
git cat-file --batch -Z < /tmp/oids
```

[CITED: https://git-scm.com/docs/git-rev-list] `--all` supplies every ref under `refs/` plus `HEAD`; it does **not** include unreachable/dangling objects. [CITED: https://git-scm.com/docs/git-cat-file] `--batch` emits raw bytes after a metadata line; use the reported size or `-Z`.

**Checks:**
- **Protected content:** path/extension scan (`.bin`, `.rom`, `.iso`, `.chd`, `.cue`, `.img`, `.sav`, `.ss`, `.mds`, `.ccd`, `.toc`), magic-byte scan (`SEGA SEGASATURN`, `SEGA SATURN IPL`, known BIOS/firmware markers), and size outliers. Current observation: no such tracked files; the only tracked binaries are 26 PNG evidence images, the authored `demo.vsimg` (9,024 B) and the authored `reference-16-frame.wav` (33,708 B), all with provenance records. [OBSERVED]
- **Private paths:** scan all blobs for `/Users/<name>`, `/home/<name>`, `C:\Users\`, `/private/`, `/var/folders/`. Current observation: 6 tracked files at HEAD and 231 local-only commits contain `/Users/example/projects/virtuasaturn/...`; one already-public file contains a benign `/Users/example/...` placeholder; `tests/interaction_record.py` contains `/private/build/compiler` as a test fixture; the research memo contains the generic `/home/deck/...` Steam Deck path. [OBSERVED]
- **Secrets:** high-signal regexes (`ghp_`, `github_pat_`, `gho_`, `AKIA[0-9A-Z]{16}`, `xox[baprs]-`, `sk_live_`, `-----BEGIN ... PRIVATE KEY-----`) over all blobs. Current observation: 0 high-signal matches. Gitleaks 8.30.1 full-history cross-check: 13 `generic-api-key` findings, all false positives (public key fingerprint, `public-API contract test`, `audio_access_contract.c`, `keyon_tick_512`, `source-access.md`, `access has bounded spans`). [OBSERVED]
- **Unexpected large binaries:** current largest blob is 384,327 B (`third_party/libretro/libretro.h`); no blob exceeds 1 MiB. [OBSERVED]

**Public/local split:** for each finding, record the commit and test `git merge-base --is-ancestor <commit> origin/main`. A finding only in local commits is a pre-publication decision; a finding on `origin/main` is already exposed. [RECOMMENDATION]

### Pattern 4: Documentation-as-data limits gate

**What:** Keep one canonical list of the 11 limit phrases (e.g. `release/limits.txt`) and have `verify_release.py` require each phrase in the release notes, README, `.info` and `INSTALL.md`.

**Why:** The success criterion is "every honest limit in the release notes, README and `.info`"; a machine check prevents drift and gives a negative control (remove one line, expect failure).

### Anti-Patterns to Avoid

- **Asserting `~/.config/retroarch/info/` or `~/.var/app/.../config/retroarch/info/` is the default.** The Flatpak default is `/app/share/libretro/info` (read-only); the native default is usually `cores/` or a packaged `/usr/share/libretro/info`. Teach the setting, not a guessed path.
- **Putting the `.info` only in `cores/` on a stock Flatpak.** RetroArch looks in the configured Core Info directory; without an override the `.info` is not found.
- **Claiming ES-DE reads the `.info`.** ES-DE uses `es_systems.xml`; add a custom system entry.
- **Letting `gh release create` create the tag implicitly.** Use an explicit annotated tag, push it, and `--verify-tag`.
- **Rebuilding the `.so` after assembling the tarball.** Hash and package the exact extracted artifact.
- **Putting the tarball's own digest inside its `SHA256SUMS`.** Self-reference is impossible; publish the tarball digest separately.
- **Running a history rewrite inside the audit.** The audit is read-only; a rewrite is a separate owner decision.
- **Using `gitleaks`/`trufflehog` output as a gate without an allowlist.** The 13 observed generic-api-key findings are false positives.
- **Modifying `scripts/check.py`.** Add release checks outside the canonical headless selection.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| GitHub release API | Custom REST client | `gh release create` | Auth, draft/upload/publish, notes, labels, `--verify-tag`. |
| Checksum format | Custom hash manifest | `sha256sum` / `shasum -a 256` | Standard `sha256sum -c` verification. |
| Deterministic tarball | Host-specific tar flags | GNU tar in the pinned container | `--sort=name --mtime --owner=0 --group=0 --numeric-owner`, `gzip -n`. |
| Secret scanning | A bespoke entropy scanner | Built-in high-signal regex + gitleaks/trufflehog cross-check | The built-in scan is a bounded gate; scanners add coverage and false positives. |
| RetroArch `.info` parsing | A custom metadata parser | Documented `.info` fields (`display_name`, `corename`, `supported_extensions`, `savestate`, `cheats`, `notes`, `is_experimental`, ...) | RetroArch's parser is authoritative. |
| ES-DE integration | A custom frontend or core loader | Custom `es_systems.xml` + `es_find_rules.xml` | ES-DE already searches the Flatpak cores directory. |
| Libretro ABI verification | A new ELF parser | `scripts/verify_libretro_artifact.sh` | Already checks ELF/SONAME/25 exports/no `vs_*`/libc-only. |

## Runtime State Inventory

> This is a release/publication phase, not a rename; the categories below capture the state the release touches.

| Category | Items Found | Action Required |
|----------|-------------|------------------|
| Stored data | Git object store: 18.80 MiB loose, 8.82 MiB packed; 1,247 commits on `main`; `origin/main` at 926 commits. No database. `.planning/` is tracked and will be published. | Audit; decide private-path disposition. |
| Live service config | Public GitHub repo `szTheory/virtuasaturn`, default branch `main`, no tags, no releases. `gh` authenticated as `szTheory` with `repo` scope. | Create `v0.1.0` tag/release only after gates. |
| OS-registered state | None. Docker images/containers are transient. | None. |
| Secrets/env vars | `gh` token in the OS keyring (not in the repo); `SOURCE_DATE_EPOCH` build arg; no repo secrets. | Never echo the token; no secret in notes/logs. |
| Build artifacts | `build/` is ignored; `build-libretro/`, `build-repro/`, the Docker image, the extracted `.so`, the tarball and `SHA256SUMS` are local/ignored. | Keep release outputs under `build/release/`; never commit them. |

## Common Pitfalls

### Pitfall 1: Wrong Core Info directory
**What goes wrong:** The `.info` is copied to `cores/` or a guessed `info/` path and RetroArch does not show the core's name/extensions.
**Why it happens:** RetroArch reads `<core_file_id>.info` from the single configured `libretro_info_path`; the Flatpak default is `/app/share/libretro/info` (read-only), and the native default varies.
**How to avoid:** Document Settings → Directory → Cores and Core Info; for Flatpak, set Core Info to a writable directory (e.g. `~/.var/app/org.libretro.RetroArch/config/retroarch/info`) and copy the `.info` there; verify on a fresh Flatpak.
**Warning signs:** The core loads but the UI shows no name or `.vsimg` extension; the `.info` is in `cores/` while `libretro_info_path` points elsewhere.

### Pitfall 2: ES-DE "compatibility" assumed from the `.info`
**What goes wrong:** ES-DE does not list or launch the core.
**Why it happens:** ES-DE uses `es_systems.xml`/`es_find_rules.xml`, not RetroArch's `.info`.
**How to avoid:** Add a custom `~/ES-DE/custom_systems/es_systems.xml` entry with `%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/virtuasaturn_libretro.so %ROM%`, `.vsimg` extension, and the Flatpak core path already in ES-DE's find rules.
**Warning signs:** ES-DE shows the system but launches another core or no core.

### Pitfall 3: Tag/commit mismatch
**What goes wrong:** `gh release create v0.1.0` creates the tag from the default branch's latest state, which may not be the audited commit.
**Why it happens:** The tag is created implicitly when missing.
**How to avoid:** Create and push an annotated tag at the exact audited commit; use `--verify-tag`.
**Warning signs:** The release tag SHA differs from the recorded release commit.

### Pitfall 4: Publishing local history before auditing it
**What goes wrong:** `git push origin main` publishes all 1,247 commits, including 321 local-only commits that were never public.
**Why it happens:** `origin/main` is 321 commits behind; the push is a fast-forward that exposes everything.
**How to avoid:** Audit the exact `HEAD`, run the public/local split, and obtain the owner decision on any local-only finding before pushing.
**Warning signs:** The audit reports findings only in local commits.

### Pitfall 5: Private paths in local-only history
**What goes wrong:** The full-history audit reports the owner's absolute home path.
**Why it happens:** 6 planning review files contain `review_path: /Users/example/projects/virtuasaturn/...`; those files persist in 231 local-only commits.
**How to avoid:** Sanitize the 6 current files to repo-relative paths; present the 231-commit historical finding to the owner (accept with a documented exception or authorize a pre-publication rewrite). Do not rewrite autonomously.
**Warning signs:** The audit's private-path category is non-empty.

### Pitfall 6: Audit false positives
**What goes wrong:** Gitleaks reports 13 `generic-api-key` findings; a naive gate blocks the release.
**Why it happens:** The generic rule matches long identifiers such as `signing_key_fingerprint`, `public-API contract test`, `audio_access_contract.c`, `keyon_tick_512`.
**How to avoid:** Keep the high-signal regex gate; run gitleaks as a cross-check with a committed allowlist/fingerprints; record the classification.
**Warning signs:** Findings with no credential-shaped value or with documentation/test context.

### Pitfall 7: Checksum self-reference
**What goes wrong:** `SHA256SUMS` inside the tarball cannot contain the tarball's own digest.
**Why it happens:** The file is created before the tarball exists.
**How to avoid:** Inner `SHA256SUMS` covers the tarball members; publish the tarball digest in the release notes and as a separate `.sha256` asset.
**Warning signs:** A missing or circular tarball checksum.

### Pitfall 8: Artifact drift
**What goes wrong:** The `.so` in the tarball differs from the verified build.
**Why it happens:** Rebuilding, re-stripping or copying from a different build tree.
**How to avoid:** Extract once, hash once, assemble from that exact file, verify digest equality.
**Warning signs:** `cmp`/SHA-256 mismatch; `verify_libretro_artifact.sh` fails on the tarball `.so`.

### Pitfall 9: Version drift
**What goes wrong:** The tag, tarball name, `.info` `display_version`, `src/libretro.c` `library_version` and notes disagree.
**Why it happens:** Multiple hand-edited version strings.
**How to avoid:** One canonical version input; `verify_release.py` greps all locations and fails on mismatch.
**Warning signs:** A stale `0.1.0` or `v0.1.0` in one file.

### Pitfall 10: Docker QEMU cost
**What goes wrong:** The `--platform linux/amd64` two-build Docker recipe is slow on Apple Silicon.
**Why it happens:** QEMU emulation of an x86_64 build.
**How to avoid:** Budget the time; keep the build cache; consider a native x86_64 runner only if hosted CI is authorized (deferred).
**Warning signs:** Long build times; timeouts.

### Pitfall 11: Cross-time reproducibility overclaim
**What goes wrong:** The notes claim byte-identical rebuilds at different times.
**Why it happens:** The base image is pinned but apt packages are not.
**How to avoid:** State that the two-build `cmp` proves reproducibility within one build; apt packages resolve from live bookworm.
**Warning signs:** A claim stronger than the Dockerfile supports.

### Pitfall 12: License incompleteness
**What goes wrong:** The tarball's `NOTICE` references the MIT `libretro.h` notice but the MIT text is absent.
**Why it happens:** Only the root `LICENSE`/`NOTICE` are copied.
**How to avoid:** Include `third_party/libretro/LICENSE` (MIT) in the tarball and list it in `SHA256SUMS`/`INSTALL.md`.
**Warning signs:** The tarball lacks the MIT text.

### Pitfall 13: Install script writes outside the target
**What goes wrong:** A convenience installer extracts or copies to unintended paths.
**Why it happens:** Unquoted paths or blind `tar -C /`.
**How to avoid:** Use fixed target directories, quote paths, `install -m`, and a `--dry-run`; back up `retroarch.cfg` if editing it.
**Warning signs:** Writes outside `cores/`/`info/`.

### Pitfall 14: Claiming the hardware check
**What goes wrong:** The notes say a fresh Deck played the demo without the owner doing it.
**Why it happens:** The automation cannot observe Deck hardware.
**How to avoid:** Make the Deck check an explicit owner gate; record the result separately; do not claim it in research.
**Warning signs:** An unverified hardware claim in the notes.

## Code Examples

### Release audit commands

```sh
# Reachable objects from all refs + HEAD (excludes dangling).
git rev-list --objects --all --no-object-names > /tmp/oids

# Metadata (type, size, path).
git cat-file --batch-check='%(objecttype) %(objectname) %(objectsize) %(rest)' < /tmp/oids

# Largest blobs.
git cat-file --batch-check='%(objecttype) %(objectname) %(objectsize) %(rest)' < /tmp/oids \
  | awk '$1=="blob" && $3>1048576'

# Private-path scan over every commit tree (bounded; one commit at a time).
git rev-list --all | while read -r c; do
  git grep -nE '/Users/[A-Za-z0-9._-]+|/home/[A-Za-z0-9._-]+|C:\\\\Users\\\\' "$c" -- . 2>/dev/null || true
done

# High-signal secret scan over all blobs.
git cat-file --batch -Z < /tmp/oids | grep -aE 'ghp_|github_pat_|gho_|AKIA[0-9A-Z]{16}|xox[baprs]-|-----BEGIN (RSA|OPENSSH|EC|DSA|PGP) PRIVATE KEY-----'
```

[RECOMMENDATION] Implement the scanner in Python stdlib for binary-safe streaming and a stable report; keep the shell commands as the documented method.

### Tarball assembly and verification

```sh
# Assemble in the pinned container (GNU tar; deterministic metadata).
tar --sort=name --mtime="@${SOURCE_DATE_EPOCH}" --owner=0 --group=0 --numeric-owner \
    -cf - virtuasaturn_libretro.so virtuasaturn_libretro.info LICENSE NOTICE \
          LICENSE-libretro demo.vsimg INSTALL.md \
  | gzip -n > "virtuasaturn-v0.1.0-linux-x86_64.tar.gz"

# Inner checksums (covers every other file; not the tarball itself).
sha256sum virtuasaturn_libretro.so virtuasaturn_libretro.info LICENSE NOTICE \
          LICENSE-libretro demo.vsimg INSTALL.md > SHA256SUMS
sha256sum -c SHA256SUMS

# Outer checksum for the release asset / notes.
sha256sum virtuasaturn-v0.1.0-linux-x86_64.tar.gz > virtuasaturn-v0.1.0-linux-x86_64.tar.gz.sha256
```

### ES-DE custom system entry

```xml
<!-- ~/ES-DE/custom_systems/es_systems.xml -->
<systemList>
  <system>
    <name>virtuasaturn</name>
    <fullname>VirtuaSaturn (direct-load)</fullname>
    <path>%ROMPATH%/virtuasaturn</path>
    <extension>.vsimg .VSIMG</extension>
    <command>%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/virtuasaturn_libretro.so %ROM%</command>
    <platform>saturn</platform>
    <theme>saturn</theme>
  </system>
</systemList>
```

[CITED: https://docs.es-de.org/install/] The documented Unix form is `%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/snes9x_libretro.so %ROM%`; custom systems live in `~/ES-DE/custom_systems/es_systems.xml`. [CITED: ES-DE `resources/systems/linux/es_find_rules.xml`] The Flatpak core directory `~/.var/app/org.libretro.RetroArch/config/retroarch/cores` is in the find rules.

### Install commands with the Core Info override

```sh
# Native Linux (verify the actual paths in Settings -> Directory).
CORE_DIR="$HOME/.config/retroarch/cores"
INFO_DIR="$HOME/.config/retroarch/cores"   # or the packaged /usr/share/libretro/info
install -m 755 virtuasaturn_libretro.so   "$CORE_DIR/"
install -m 644 virtuasaturn_libretro.info "$INFO_DIR/"

# Flatpak / Steam Deck: cores are writable, the default info dir is read-only.
CORE_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores"
INFO_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/info"
install -m 755 virtuasaturn_libretro.so   "$CORE_DIR/"
install -m 644 virtuasaturn_libretro.info "$INFO_DIR/"
# Then set Settings -> Directory -> Core Info to $INFO_DIR (retroarch.cfg:
# libretro_info_path = "/home/deck/.var/app/org.libretro.RetroArch/config/retroarch/info").
```

[CITED: Flathub `retroarch.cfg`] `libretro_info_path = "@prefix@/share/libretro/info"`; the manifest substitutes `@prefix@` with `${FLATPAK_DEST}` (`/app`). [CITED: RetroArch `frontend/drivers/platform_unix.c:3703-3748`] The native default is `base_path/cores` unless a packaged info directory or `libretro_directory` is set.

### GitHub release

```sh
git push origin main
git tag -a v0.1.0 -m "VirtuaSaturn v0.1.0 (milestone v1.9)"
git push origin v0.1.0
gh release create v0.1.0 \
  build/release/virtuasaturn-v0.1.0-linux-x86_64.tar.gz \
  build/release/virtuasaturn-v0.1.0-linux-x86_64.tar.gz.sha256 \
  --title "VirtuaSaturn v0.1.0" \
  --notes-file docs/release-notes-v0.1.0.md \
  --verify-tag --latest
```

[CITED: https://cli.github.com/manual/gh_release_create] `--verify-tag` aborts if the tag does not exist; `-F/--notes-file` reads the notes; `--latest` marks the release latest; assets are uploaded after a draft is created (not atomic).

## State of the Art

| Old approach | Current approach | When changed | Impact |
|--------------|------------------|--------------|--------|
| Guess `~/.config/retroarch/info` | Read `libretro_info_path`; Flatpak default `/app/share/libretro/info` | Current RetroArch/Flatpak | The `.info` must be in the configured directory; Flatpak needs an override. |
| Hard-coded ES-DE core paths | `es_find_rules.xml` with Flatpak/Snap/distro core paths | ES-DE 2.x | The Flatpak cores directory is discovered automatically. |
| Implicit release tags | Explicit annotated tag + `--verify-tag` | `gh` current | The tag SHA is the audited commit. |
| `git log -p | grep` for secrets | `git rev-list --objects --all` + `cat-file` + scanners | Current tooling | Deduplicated blob scan; binaries need explicit handling. |
| `git rev-list --all` includes everything | `--all` is reachable refs only | Git docs | Dangling objects are excluded; use `git fsck --unreachable` if needed. |

**Deprecated/outdated:**
- `~/.config/retroarch/info` as an assumed default: not the native source-build default and not the Flatpak default.
- Treating `.info` as an ES-DE configuration source: ES-DE uses `es_systems.xml`.
- `gitleaks` output without an allowlist: 13 observed false positives.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The owner's Steam Deck has RetroArch installed via Flatpak (`org.libretro.RetroArch`). | Install/launch | The documented Flatpak paths would not match the owner's setup; native paths would be needed. |
| A2 | The owner will perform the fresh-Deck install/launch/sound/controls check and record it. | Validation | REL-01's hardware clause remains unobserved; publication should wait. |
| A3 | The owner will decide the private-path disposition (accept or rewrite) before publication. | Audit | Publication would expose 231 local-only commits with the owner's absolute home path. |
| A4 | The `.info` `notes` field is displayed by the target RetroArch version. | `.info` limits | The limits may need to live in `description` instead. |
| A5 | The pinned `linux/amd64` Docker build completes under QEMU within the phase budget. | Release script | The release check could time out; a native x86_64 runner would be needed. |
| A6 | No hosted release workflow is needed for `v0.1.0`. | Release cadence | A workflow would add `contents: write` and a new authority surface. |
| A7 | The tarball should include the vendored MIT text as `LICENSE-libretro`. | Artifact layout | A license-completeness gap if omitted. |
| A8 | The built-in high-signal regex scan is an adequate release gate; gitleaks is a cross-check. | Audit | A scanner could catch a secret the regex misses; the cross-check mitigates. |
| A9 | `git rev-list --objects --all` is the right audit scope; dangling objects are not published. | Audit | A dangling object could contain content but would not be pushed. |
| A10 | The release notes' exact limit wording is acceptable to the owner. | Notes | The docs gate and the success criterion could disagree. |

**If this table is empty:** Not applicable; the assumptions above need confirmation.

## Open Questions

1. **Private-path disposition.**
   - What we know: 6 tracked files at HEAD and 231 local-only commits contain `/Users/example/projects/virtuasaturn/...`; `origin/main` contains only a benign `/Users/example/...` placeholder.
   - What's unclear: whether the owner accepts the benign local-only path or wants a pre-publication rewrite.
   - Recommendation: sanitize the 6 current files now; present the historical finding as an explicit owner gate; do not rewrite autonomously. If the owner requires zero historical occurrences, use a narrowly scoped `git filter-repo --replace-text` on the local-only history and re-run the audit, accepting that SHAs change.

2. **Deck hardware check.**
   - What we know: the owner performs it; the automation cannot observe Deck hardware.
   - What's unclear: the exact Deck software state and timing.
   - Recommendation: provide a short `INSTALL.md` checklist and a `checkpoint:human-verify`; record the result in the release notes only after it happens.

3. **Install script vs manual steps.**
   - What we know: the Flatpak info directory needs an override.
   - What's unclear: whether the owner wants a script that edits `retroarch.cfg`.
   - Recommendation: ship a `--dry-run`-capable `install.sh` or precise manual steps; back up `retroarch.cfg` if edited.

4. **Hosted release workflow.**
   - What we know: `.github/workflows/core.yml` is `contents: read` and does not build libretro.
   - What's unclear: whether future releases justify a workflow.
   - Recommendation: no workflow for `v0.1.0`; revisit when releases are frequent and the authority is granted.

5. **Tarball digest publication.**
   - What we know: the inner `SHA256SUMS` cannot include the tarball.
   - What's unclear: notes-only vs a separate asset.
   - Recommendation: both — the notes state the tarball digest and a `.sha256` asset is attached.

6. **Audit tool as a gate.**
   - What we know: gitleaks 8.30.1 reports 13 false positives.
   - What's unclear: whether the owner wants a scanner gate.
   - Recommendation: built-in high-signal regex gate + optional gitleaks/trufflehog cross-check with a committed allowlist.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| Docker | Pinned build | ✓ | 29.5.2 (linux/aarch64 server) | Start Docker Desktop; a native x86_64 runner is not authorized |
| Docker buildx | Pinned build | ✓ | 0.34.0 | `docker build` (less featureful) |
| `gh` | Release | ✓ | 2.106.1, authenticated `szTheory`, `repo` scope | GitHub web UI (manual) |
| `sha256sum` | Checksums | ✓ | coreutils (`/sbin/sha256sum`) | `shasum -a 256` |
| GNU tar/gzip | Tarball | ✓ (container) | Debian bookworm | macOS bsdtar (not preferred) |
| Python 3 | Audit/verify | ✓ | 3.15.2 | POSIX shell |
| gitleaks | Optional cross-check | ✓ | 8.30.1 | Skip; built-in regex gate |
| trufflehog | Optional cross-check | ✓ | installed | Skip |
| `readelf`, `ldd` | ABI checks | ✓ (container) | Debian binutils | Run `verify_libretro_artifact.sh` in the container |
| Network to `github.com` | Push/release | ✓ | `git ls-remote` works | — |
| Steam Deck + Flatpak RetroArch | Hardware gate | Unknown (owner) | — | Owner must provide/confirm |

**Missing dependencies with no fallback:**
- The fresh Steam Deck hardware check is the owner's release gate; it cannot be automated here.

**Missing dependencies with fallback:**
- None blocking.

## Validation Architecture

> Included because `workflow.nyquist_validation` is `true` in `.planning/config.json`.

### Test Framework

| Property | Value |
|----------|-------|
| Framework | Existing `scripts/check.sh --headless` (Python-driven CTest) + new standalone Python/shell release checks; `scripts/check.py` stays unchanged. |
| Config file | `.planning/config.json` (`workflow.test_command = "./scripts/check.sh --headless"`); `scripts/check.py`; `CMakeLists.txt` libretro test block. |
| Quick run command | `python3 -I scripts/verify_release.py --self-test` (new) or `scripts/release.sh --check` for the full release check. |
| Full suite command | `./scripts/check.sh --headless && docker buildx build --platform linux/amd64 -f Dockerfile.libretro -t virtuasaturn-libretro:check . && scripts/release.sh --check` |

### Phase Requirements → Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| REL-01 | Native/Flatpak core paths, `.info`, ES-DE launch documented | docs gate | `python3 -I scripts/verify_release.py --docs-only` greps README, `docs/libretro-core.md`, `INSTALL.md` for the required paths/variables | ❌ Wave 0 |
| REL-01 | `.so` + `.info` install layout | integration | install into a temp prefix; assert both files and the launch command string | ❌ Wave 0 |
| REL-01 | Fresh Deck plays the demo with sound/controls | manual-only | owner checklist; cannot be automated here | owner |
| REL-02 | Tarball carries the exact file set | unit | `python3 -I scripts/verify_release.py --tarball ...` asserts the inventory | ❌ Wave 0 |
| REL-02 | Checksums verify | unit | `sha256sum -c SHA256SUMS` after extraction | ❌ Wave 0 |
| REL-02 | Tarball `.so` equals the pinned build | integration | SHA-256/cmp against the extracted Docker artifact | ❌ Wave 0 |
| REL-02 | ABI shape | integration | `scripts/verify_libretro_artifact.sh` on the tarball `.so` | ✅ existing |
| REL-02 | Every honest limit in notes/README/.info | docs gate | `release/limits.txt` checked by `verify_release.py` | ❌ Wave 0 |
| REL-02 | Audit exit status | unit | `python3 -I scripts/audit_public_history.py --repo .` exits 0 on the clean tree | ❌ Wave 0 |
| REL-02 | Tag/version mapping | unit | `verify_release.py` checks `.info` `display_version`, `src/libretro.c` `library_version`, tag, tarball name | ❌ Wave 0 |
| REL-03 | Repeatable release check | integration | `scripts/release.sh --check` builds/assembles/verifies/audits without publishing | ❌ Wave 0 |
| REL-03 | Publish is gated | unit | dirty tree/tag exists/audit failure → nonzero; `--publish` requires the gates | ❌ Wave 0 |

### Negative Controls

| Control | Expected |
|---------|----------|
| Remove a required file from the tarball | inventory check fails |
| Corrupt a tarball member | `sha256sum -c` fails |
| Replace the tarball `.so` with a different build | digest-equality check fails |
| Remove one honest-limit line | docs gate fails |
| Stale `display_version`/`library_version`/tag | version-mapping check fails |
| Dirty working tree | `release.sh --check`/`--publish` refuses |
| Existing `v0.1.0` tag | publish refuses |
| Planted secret/path fixture in a throwaway repo | audit exits nonzero and reports the finding |
| Gitleaks generic-api-key false positives | allowlist keeps the gate green |
| `scripts/check.py` unchanged | diff check / no modification |

### Sampling Rate

- **Per task commit:** `python3 -I scripts/verify_release.py --self-test` (fast, no Docker).
- **Per wave merge:** `./scripts/check.sh --headless` + `scripts/release.sh --check`.
- **Phase gate:** full suite green + Docker build + audit + owner Deck check before `/gsd-verify-work`.

### Wave 0 Gaps

- [ ] `scripts/audit_public_history.py` — read-only all-refs audit with public/local split.
- [ ] `scripts/verify_release.py` — tarball inventory, checksums, digest equality, version mapping, docs limits.
- [ ] `scripts/release.sh` — two-stage build/assemble/verify/publish.
- [ ] `release/limits.txt` — canonical limit phrases.
- [ ] `docs/release-notes-v0.1.0.md`, `INSTALL.md`, README section, `.info` `notes`.
- [ ] Negative-control fixtures (temp repo/tarball) and a self-test.
- [ ] No changes to `scripts/check.py` or the machine sources.

## Security Domain

> Required because `security_enforcement` is enabled (ASVS level 1, block on high).

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | No | No application auth; GitHub auth is via `gh` keyring. |
| V3 Session Management | No | No sessions. |
| V4 Access Control | Yes | GitHub repo permissions; `gh` token scope `repo`; no hosted release workflow for v0.1.0. |
| V5 Input Validation | Yes | Treat repo content/tarball paths as untrusted; quote paths; fixed install targets; no blind extraction. |
| V6 Cryptography | Yes | SHA-256 checksums via `sha256sum`; never hand-roll hashing. |

### Known Threat Patterns for this stack

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Secret leaked in public history | Information disclosure | High-signal regex audit + gitleaks/trufflehog cross-check; allowlist false positives. |
| Protected firmware/disc/save content published | Information disclosure / legal | Extension/magic/size audit; provenance records for authored fixtures; owner stop. |
| Private path published | Information disclosure | Path audit; sanitize current files; owner decision on history. |
| Supply-chain compromise via unpinned build packages | Tampering | Digest-pinned base image; two-build `cmp`; state cross-time limit; verify the artifact. |
| Tampered release asset | Tampering | `SHA256SUMS` + outer tarball digest; verify assets after upload. |
| Token leakage in logs/notes | Information disclosure | Never echo `gh auth token`; keep the token in the keyring. |
| Path traversal in install script | Tampering | Fixed target dirs; quote paths; `--dry-run`; back up config. |
| Tag/release spoofing | Spoofing | Explicit annotated tag; `--verify-tag`; check the commit SHA. |

## Sources

### Primary (HIGH confidence)
- Repo observations (read-only this session): `git rev-list`, `git cat-file`, `git grep`, `git ls-files`, `git log`, `git status`, `git merge-base`, `gh repo view`, `gh release list`, `git ls-remote`, `gitleaks git --log-opts=--all`, `shasum`.
- `Dockerfile.libretro` (pinned base digest, two-build cmp, smoke/determinism tests, artifact verify, install layout).
- `scripts/verify_libretro_artifact.sh` (ELF/SONAME/25 exports/no `vs_*`/libc-only).
- `virtuasaturn_libretro.info`, `src/libretro.c:377`, `CMakeLists.txt:1069,1089`, `NOTICE`, `third_party/libretro/LICENSE`.
- RetroArch source via `gh api`: `frontend/drivers/platform_unix.c:3703-3748` (native core/core-info defaults), `core_info.c:268-271,1783,2305-2310` (`notes` parsing, missing-info behavior).
- Flathub `org.libretro.RetroArch` via `gh api`: `retroarch.cfg` (`libretro_info_path = "@prefix@/share/libretro/info"`), `org.libretro.RetroArch.json` (`sed s:@prefix@:${FLATPAK_DEST}:g`).

### Secondary (MEDIUM confidence)
- [libretro docs, Download Cores](https://docs.libretro.com/guides/download-cores/) — manual `.so`/`.info` install, Settings → Directory.
- [ES-DE install/build docs](https://docs.es-de.org/install/) — `%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/... %ROM%`, custom systems in `~/ES-DE/custom_systems/es_systems.xml`.
- [ES-DE `es_find_rules.xml`](https://gitlab.com/es-de/emulationstation-de/-/raw/master/resources/systems/linux/es_find_rules.xml) — Flatpak core path.
- [ES-DE `es_systems.xml`](https://gitlab.com/es-de/emulationstation-de/-/raw/master/resources/systems/linux/es_systems.xml) — Saturn command form.
- [gh release create manual](https://cli.github.com/manual/gh_release_create) — tag creation, `--verify-tag`, `-F`, `--latest`, draft/upload/publish.
- [git-rev-list docs](https://git-scm.com/docs/git-rev-list) — `--objects --all`, reachability, dangling exclusion.
- [git-cat-file docs](https://git-scm.com/docs/git-cat-file) — `--batch`, `--batch-check`, binary handling, `-Z`.
- [Gitleaks](https://github.com/gitleaks/gitleaks) — `git` mode, `--log-opts`, `--redact`, `.gitleaksignore`.
- [TruffleHog Git source](https://github.com/trufflesecurity/trufflehog/blob/main/pkg/sources/git/README.md) — every commit, binary handling, `--force-skip-binaries`.

### Tertiary (LOW confidence)
- Flathub issue #102 and RetroArch issue #12669 (search summaries) — the read-only `/app/share/libretro/info` workaround. Treat as corroboration, not a primary contract; the manifest/config files above are primary.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — tools observed and versions verified; no new packages.
- Architecture: HIGH — the existing Docker/verify pipeline and primary-source frontend behavior are clear.
- Pitfalls: HIGH — the Core Info path, ES-DE convention, tag/audit mechanics and private-path finding are verified.
- Owner environment: MEDIUM — Deck software state and private-path disposition are unknown.

**Research date:** 2026-12-11
**Valid until:** 2027-01-10 (30 days; recheck RetroArch/Flatpak/ES-DE paths and `gh` behavior if either changes).
