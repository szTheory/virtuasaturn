# Phase 46: Packaging and release truth - Context

**Gathered:** 2026-12-11
**Status:** Ready for planning

<domain>
## Phase Boundary

Package the Linux x86_64 libretro core with the bundled demo, license/notice, `.info` and checksums; document RetroArch and Steam Deck install/launch paths (native and Flatpak) and an ES-DE-compatible launch; state every honest limit in the release notes, README and `.info`; run a full-history public-release audit; and publish the owner-authorized `v0.1.0` release on the existing `szTheory/virtuasaturn` repository with a repeatable release cadence. This phase covers REL-01, REL-02 and REL-03. No emulator behavior changes.

</domain>

<decisions>
## Implementation Decisions

### Release artifact and layout
- Build the `.so` inside the pinned Debian x86_64 Docker image at the release commit; assemble `virtuasaturn-v0.1.0-linux-x86_64.tar.gz` containing `virtuasaturn_libretro.so`, `virtuasaturn_libretro.info`, `LICENSE`, `NOTICE`, `SHA256SUMS`, `demo.vsimg` and a short `INSTALL.md`; `SHA256SUMS` covers every other file in the tarball. — **Reversibility:** reversible — release packaging.
- Add a repeatable `scripts/release.sh` (and a concise checklist in docs) that builds the artifact in the pinned image, assembles the tarball, writes `SHA256SUMS`, prints/attaches the notes, tags and publishes. Later milestones reuse it with a new version. — **Reversibility:** reversible — release tooling.
- Version `v0.1.0` is separate from the GSD milestone id; the notes state the mapping to milestone v1.9. — **Reversibility:** reversible — metadata.

### Honest limits and notes
- The release notes, README and `.info` state every limit from the roadmap: no retail disc/BIOS/firmware, no commercial-game compatibility, profile-5 graphics only, synthetic time, no save states/rewind/run-ahead/netplay, no cheats or memory search, one digital pad, NTSC only, model-derived audio rate, unmeasured real-time performance, experimental. The demo is the authored `.vsimg`, not a retail game. — **Reversibility:** reversible — documentation.
- The 44.1 kHz WAV label and the `526 * fps` declared rate are explained as synthetic-cadence policy, not hardware timing. — **Reversibility:** reversible — documentation.

### Install and launch
- Document native Linux (`~/.config/retroarch/cores/` and the Core Info `info/` directory) and Flatpak/Steam Deck (`~/.var/app/org.libretro.RetroArch/config/retroarch/cores/` and `.../info/`) paths, the `.info` file's role, and an ES-DE-compatible `-L` launch path for `demo.vsimg`. — **Reversibility:** reversible — documentation.
- A fresh Deck installs the tarball and runs the bundled demo with sound and controls; the owner performs that hardware check as the release gate. — **Reversibility:** reversible — owner validation.

### Public-history audit and publication
- Run a full-history audit over all 1,246+ commits for protected firmware/BIOS/disc/save content, private paths, credentials/secrets and unexpected large binaries; record the exact commands, scope and result. The audit is read-only. — **Reversibility:** reversible — read-only audit.
- Publish only after the audit passes, the tree is clean and verification is green: push `main` (full local history) and create the `v0.1.0` GitHub release with the tarball and notes on the existing public repository. This is the owner-authorized first publication (AUTONOMY.md, 2026-12-10). A finding that would require rewriting public history is an explicit owner stop, not an autonomous action. — **Reversibility:** one-way — publication is public and may be cached/indexed; authorized explicitly for this release.
- Do not commit or ship firmware, discs, saves, cartridge dumps or SDK material; no secrets or private paths in tracked artifacts or public CI. — **Reversibility:** reversible — content policy.

### Owner-approved history scrub
- Before the first push, rewrite the local-only history to replace the owner's absolute home-path prefix with `/Users/example/...` across all commits, keep a backup bundle outside the repository, then push the scrubbed full history and create `v0.1.0`. — **Reversibility:** one-way — public history is rewritten and published; owner-approved 2026-12-11, limited to private-path replacement.
- Sanitize the 6 tracked planning files at HEAD as part of the same change; do not rewrite `origin/main`, delete refs or releases, or publish protected content. Pre-scrub SHAs cited in planning records are historical identifiers; the backup bundle is the mapping source. — **Reversibility:** one-way — same owner-approved action.

### Decided autonomously
- [Artifact] Q: "How is the release built and laid out?" → Selected: "Pinned Docker build, tarball with the six required files plus INSTALL.md, SHA256SUMS" — packaging, local undo.
- [Cadence] Q: "How is repeatability captured?" → Selected: "scripts/release.sh plus a docs checklist" — tooling, local undo.
- [Version] Q: "How are version and milestone related?" → Selected: "v0.1.0 release, notes map to milestone v1.9" — metadata, local undo.
- [Limits] Q: "Where do honest limits live?" → Selected: "release notes, README and .info, enumerated from the roadmap" — documentation, local undo.
- [Install] Q: "Which install paths are documented?" → Selected: "native and Flatpak RetroArch cores/info dirs plus an ES-DE launch path" — documentation, local undo.
- [Audit] Q: "How is the public-history audit run?" → Selected: "read-only full-history scan for protected content, private paths, secrets and large binaries" — read-only, local undo.
- [Publish] Q: "When is the release published?" → Selected: "only after audit, clean tree and verification; push main and create v0.1.0" — owner-authorized one-way action.

### Claude's Discretion
The exact tarball filename, notes wording, audit command set and script structure are at Claude's discretion, within the roadmap's required files and honest-limit list.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `Dockerfile.libretro` — pinned Debian build with reproducible/artifact/install checks; `scripts/verify_libretro_artifact.sh`; `virtuasaturn_libretro.info`; `LICENSE`, `NOTICE`, `third_party/libretro/LICENSE`.
- `tests/fixtures/audio-four-cell-game/demo.vsimg` — the bundled demo (9,024 B, SHA-256 pinned).
- `docs/libretro-core.md` — build/install/limits documentation to extend.
- `.planning/AUTONOMY.md` — release cadence and the explicit publication authorization.

### Established Patterns
- Pinned, reproducible Docker artifact; honest limits; no protected content; small dependency tree; local commits on `main`.

### Integration Points
- `scripts/release.sh` (new), `docs/` (install/launch, release notes, cadence), `README.md`, `virtuasaturn_libretro.info`, `.github/` if a release workflow is justified (not required), git tag `v0.1.0` and the GitHub release.

</code_context>

<specifics>
## Specific Ideas

The first release is a Linux x86_64 preview for RetroArch/Steam Deck. It runs only the authored direct-load demo; retail Saturn discs, BIOS/firmware and commercial-game compatibility are explicitly not supported until a disc path exists. The owner will smoke-test their own Saturn discs only after that path exists.

</specifics>

<deferred>
## Deferred Ideas

Retail disc/BIOS boot, commercial compatibility, profiles 6-9, save states/rewind/netplay, cheats, PAL, multitap/analog, a 44.1 kHz in-core resampler, hosted CI and measured real-time performance.

</deferred>
