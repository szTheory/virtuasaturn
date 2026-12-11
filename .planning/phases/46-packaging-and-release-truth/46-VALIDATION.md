---
phase: "46"
slug: "packaging-and-release-truth"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-11"
---

# Phase 46 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Existing `scripts/check.sh --headless` plus new standalone Python/shell release checks; `scripts/check.py` stays unchanged |
| **Config file** | `.planning/config.json`, `scripts/check.py`, `CMakeLists.txt` libretro block |
| **Quick run command** | `python3 -I scripts/verify_release.py --self-test` (new) |
| **Full suite command** | `./scripts/check.sh --headless` + pinned Docker build + `scripts/release.sh --check` |
| **Estimated runtime** | seconds for the release checks; Docker a few minutes |

---

## Sampling Rate

- **After every task commit:** `python3 -I scripts/verify_release.py --self-test` (fast, no Docker).
- **After every plan wave:** `./scripts/check.sh --headless` + `scripts/release.sh --check`.
- **Before `/gsd-verify-work`:** full suite green + Docker build + audit; the owner Deck check is the release gate.
- **Max feedback latency:** seconds for release checks; Docker bounded to one build per relevant change.

---

## Per-Task Verification Map

> Task IDs are resolved when the planner creates PLAN.md; `validate-phase` reconciles this map at `verify:post`.

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 46-01-T1 | 01 | 1 | REL-03 | T-46-01 | `scripts/audit_public_history.py` read-only all-refs audit with public/local split and a self-test | unit | `python3 -I scripts/audit_public_history.py --self-test` | ❌ W0 | ⬜ pending |
| 46-01-T2 | 01 | 1 | REL-02 | T-46-02 | `scripts/verify_release.py` tarball inventory, checksums, digest equality, version mapping, docs limits | unit | `python3 -I scripts/verify_release.py --self-test` | ❌ W0 | ⬜ pending |
| 46-02-T1 | 02 | 2 | REL-02 | T-46-03 | `scripts/release.sh` two-stage build/assemble/verify/publish with gates | integration | `scripts/release.sh --check` | ❌ W0 | ⬜ pending |
| 46-02-T2 | 02 | 2 | REL-01, REL-02 | T-46-03 | `INSTALL.md`, release notes, README and `.info` carry paths and every limit | docs gate | `python3 -I scripts/verify_release.py --docs-only` | ❌ W0 | ⬜ pending |
| 46-03-T1 | 03 | 3 | REL-02 | T-46-04 | Full-history private-path scrub with backup; audit passes afterwards | integration | `python3 -I scripts/audit_public_history.py --repo .` exits 0 | ❌ W0 | ⬜ pending |
| 46-03-T2 | 03 | 3 | REL-03 | T-46-04 | Release dry-run builds the pinned artifact and tarball; publish is gated | integration | `scripts/release.sh --check` | ❌ W0 | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Negative Controls (required)

| Control | Expected observation |
|---------|----------------------|
| Remove a required file from the tarball | inventory check fails |
| Corrupt a tarball member | `sha256sum -c` fails |
| Replace the tarball `.so` with a different build | digest-equality check fails |
| Remove one honest-limit line | docs gate fails |
| Stale `display_version`/`library_version`/tag | version-mapping check fails |
| Dirty working tree | `release.sh --check`/`--publish` refuses |
| Existing `v0.1.0` tag | publish refuses |
| Planted secret/path fixture in a throwaway repo | audit exits nonzero and reports the finding |
| Gitleaks generic-api-key false positives | allowlist keeps the gate green |
| `scripts/check.py` unchanged | diff check |

---

## Wave 0 Requirements

- [ ] `scripts/audit_public_history.py` — read-only all-refs audit with public/local split.
- [ ] `scripts/verify_release.py` — tarball inventory, checksums, digest equality, version mapping, docs limits.
- [ ] `scripts/release.sh` — two-stage build/assemble/verify/publish.
- [ ] `release/limits.txt` — canonical limit phrases.
- [ ] `docs/release-notes-v0.1.0.md`, `INSTALL.md`, README section, `.info` notes.
- [ ] Negative-control fixtures (temp repo/tarball) and a self-test.
- [ ] No changes to `scripts/check.py` or the machine sources.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Fresh Steam Deck installs the tarball and runs the demo with sound and controls | REL-01 | Owner hardware; no automation can observe a Deck's RetroArch audio/input | Follow `INSTALL.md` on a Deck, launch `demo.vsimg`, confirm movement, collection, restart and audio |

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency acceptable
- [ ] `nyquist_compliant: true` set after validate-phase

**Approval:** pending
