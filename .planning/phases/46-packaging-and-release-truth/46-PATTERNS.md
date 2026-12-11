# Phase 46: Packaging and release truth - Pattern Map

**Mapped:** 2026-12-11
**Files analyzed:** 14 (6 new, 8 modified) plus 1 procedure
**Analogs found:** 11 / 14 direct-or-partial; 1 procedure has no code analog

All analog paths below were verified git-tracked with
`git ls-files -- <path>`; none are gitignored mirrors.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `scripts/audit_public_history.py` | utility (audit scanner) | batch / streaming | `scripts/verification_fingerprint.py` + `tests/libretro_determinism_scan.py` | role-match |
| `scripts/verify_release.py` | utility (verifier) | file-I/O / transform | `scripts/verification_fingerprint.py` | role-match |
| `scripts/release.sh` | utility (orchestrator) | batch / pipeline | `scripts/check.sh` + `scripts/verify_libretro_artifact.sh` | role-match |
| `release/limits.txt` | config (data) | transform (read-only input) | `virtuasaturn_libretro.info` | partial |
| `release/CHECKLIST.md` | config / doc | n/a | `docs/libretro-core.md` + `.planning/AUTONOMY.md` release gate | partial |
| `docs/release-notes-v0.1.0.md` | doc | n/a | `docs/libretro-core.md` ("Honest Phase 45 limits") | role-match |
| `INSTALL.md` | doc | n/a | `docs/libretro-core.md` ("Install and launch") | exact-role |
| `README.md` (modify) | doc | n/a | existing README sections | exact |
| `docs/libretro-core.md` (modify) | doc | n/a | existing file | exact |
| `virtuasaturn_libretro.info` (modify) | config | n/a | existing file | exact |
| `.planning/phases/43-.../43-REVIEW-FIX*.md` (2, modify) | doc | n/a | existing files | exact |
| `.planning/phases/44-.../44-REVIEW-FIX*.md` (2, modify) | doc | n/a | existing files | exact |
| `.planning/phases/45-.../45-REVIEW-FIX*.md` (2, modify) | doc | n/a | existing files | exact |
| History-scrub procedure (git-filter-repo) | procedure | batch | none (use RESEARCH.md Pattern 3 + Open Question 1) | none |

## Pattern Assignments

### `scripts/audit_public_history.py` (utility, batch/streaming)

**Primary analog:** `scripts/verification_fingerprint.py` (stdlib-only script skeleton,
self-test, structured stdout)
**Secondary analog:** `tests/libretro_determinism_scan.py` (token scan + self-test)
**Tertiary analog:** `tests/core_determinism_lint.py` (bounded subprocess + typed errors)

**Script skeleton** (`scripts/verification_fingerprint.py:1-17`):
```python
#!/usr/bin/env python3
"""Project verification digest that excludes planning prose, plus a separate plan digest.

...one-paragraph contract, including what the self-test proves...
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
```
Copy this header shape: a docstring that states the read-only contract and the
self-test's purpose, `sys.dont_write_bytecode = True`, and a `ROOT` derived from
`__file__` (never the CWD).

**Scan + self-test pattern** (`tests/libretro_determinism_scan.py:25-38, 59-88`):
```python
TOKENS = (
    "sleep(",
    ...
    "<time.h>",
)

def hits(text: str, name: str) -> list[tuple[str, int, str]]:
    found = []
    for number, line in enumerate(text.splitlines(), 1):
        token = line_token(line)
        if token is not None:
            found.append((name, number, token))
    return found

def self_test() -> None:
    """Prove a clean sample passes and a planted token fails, exactly once."""
    clean = hits(SELF_TEST_CLEAN, "clean.c")
    require(clean == [], "self_test_clean:" + repr(clean))
    planted = hits(SELF_TEST_PLANTED, "planted.c")
    require(len(planted) == 1, "self_test_planted:" + repr(planted))
```
Mirror this for the audit's protected-content/private-path/secret regex sets: a
module-level token tuple, a `hits()`-style classifier, and a `self_test()` with
one clean sample and one planted sample per category. `self_test()` must run
before any repository read on every invocation.

**Bounded subprocess pattern** (`tests/core_determinism_lint.py:69-84`):
```python
def require(condition: bool, code: str) -> None:
    if not condition:
        raise ValueError(code)


def nm_output(archive: Path) -> str:
    try:
        process = subprocess.run(
            ["nm", "-S", "--defined-only", str(archive)],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30, check=False,
        )
    except OSError as error:
        raise ValueError("nm_unavailable") from error
    require(process.returncode == 0, "nm_failed")
    return process.stdout.decode("utf-8", "replace")
```
Use list-form `subprocess.run(..., shell=False, timeout=...)` for every `git`
call (`rev-list`, `cat-file`, `merge-base`). This keeps the script compatible
with `tests/launch_guard_scan.py`, which bans `os.system`, `shell=True`, and
string-built argv (`tests/launch_guard_scan.py:25-33, 67-94`).

**CLI + self-test dispatch** (`scripts/verification_fingerprint.py:133-154`):
```python
def main(argv=None):
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument("--phase-dir", type=Path)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("covered", nargs="*", type=Path)
    args = parser.parse_args(argv)
    if args.self_test:
        self_test()
        return 0
    ...
    try:
        result = compute(args.covered, args.phase_dir)
    except ValueError as error:
        print(str(error), file=sys.stderr)
        return 1
    print(json.dumps(result, indent=2))
    return 0
```
Follow with `if __name__ == "__main__": sys.exit(main())`. Add the research's
required flags: `--repo`, `--report`, `--self-test`, and a nonzero exit when a
finding is public (findings only in local-only commits must be reported but are
the owner's decision, not an autonomous failure — see RESEARCH Open Question 1).

**Error reporting** (`tests/libretro_determinism_scan.py:106-118`):
```python
        if found:
            name, number, token = found[0]
            raise ValueError("%s:%d:%s" % (name, number, token))
        print("libretro_determinism_scan: PASS no wall-clock or sleep facility "
              "in src/libretro.c")
        return 0
    except (ValueError, OSError, UnicodeError) as error:
        print("libretro_determinism_scan: " + str(error), file=sys.stderr)
        return 1
```
Use the `<tool>: PASS <summary>` / `<tool>: <code>` convention and exit 0/1.

---

### `scripts/verify_release.py` (utility, file-I/O/transform)

**Primary analog:** `scripts/verification_fingerprint.py` (same skeleton and
self-test discipline)
**Secondary analog:** `tests/core_determinism_lint.py` (typed `require()` codes)

Use the same header, `ROOT`, `argparse(allow_abbrev=False)`, `--self-test`, and
`<tool>: PASS` / stderr-code reporting as the audit script. Add these gates, each
a small `require()`-style function returning a typed code:

- tarball inventory (exact member set; no extra, no missing)
- `sha256sum -c` over the extracted `SHA256SUMS` (invoke `sha256sum`/`shasum`
  through list-form subprocess; do not reimplement hashing — use `hashlib.sha256`
  only for the digest-equality comparison)
- tarball `.so` digest equality against the recorded build digest
- version mapping across `.info` `display_version`, `src/libretro.c`
  `library_version`, tag, tarball name, notes
- docs limits: every line of `release/limits.txt` present in release notes,
  `README.md`, `INSTALL.md`, and `virtuasaturn_libretro.info`

The `require()`/typed-code pattern to copy (`tests/core_determinism_lint.py:69-71,
144-169`):
```python
def require(condition: bool, code: str) -> None:
    if not condition:
        raise ValueError(code)
...
    try:
        self_test()
        require(args.archive.is_file(), "archive_missing")
        ...
    except (ValueError, OSError, UnicodeError) as error:
        print("core_determinism_lint: " + str(error), file=sys.stderr)
        return 1
```
`--docs-only` and `--self-test` must both run without Docker. The self-test
builds a temp tarball/fixture and proves each negative control from
`46-VALIDATION.md` (missing member, corrupt member, wrong `.so`, missing limit
line, stale version) fails.

---

### `scripts/release.sh` (utility, batch/pipeline)

**Primary analog:** `scripts/check.sh` (shell entry point)
**Secondary analog:** `scripts/verify_libretro_artifact.sh` (usage/fail/PASS gate)
**Build commands:** `Dockerfile.libretro:22-52`

**Shell entry-point skeleton** (`scripts/check.sh:1-16`):
```sh
#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd "$(dirname "$0")" && pwd)
PROJECT_ROOT=$(CDPATH= cd "$SCRIPT_DIR/.." && pwd)

for argument in "$@"; do
    case "$argument" in
        --headless|--native|--sanitize) ;;
        *)
            printf '%s\n' "usage: $0 [--headless|--native] [--sanitize]" >&2
            exit 2
            ;;
    esac
done
exec python3 "$PROJECT_ROOT/scripts/check.py" "$@"
```
Copy `#!/bin/sh`, `set -eu`, the `SCRIPT_DIR`/`PROJECT_ROOT` resolution, and the
argument `case` with `exit 2` on bad usage. Replace the argument set with
`--check|--publish` (default: no publish).

**Gate/failure helpers** (`scripts/verify_libretro_artifact.sh:10-26, 99`):
```sh
set -eu

if [ "$#" -ne 1 ]; then
    echo "usage: $0 <virtuasaturn_libretro.so>" >&2
    exit 2
fi
...
fail() {
    echo "artifact: $*" >&2
    exit 1
}
...
echo "artifact: PASS ($core)"
```
Use a `fail()` helper and a final `release: PASS (...)` line. Gates before any
mutation: clean tree (`[ -z "$(git status --porcelain)" ]`), tag absent
(`git rev-parse --verify "v${VERSION}"`), then `verify_release.py` and
`audit_public_history.py`.

**Pinned build invocation to copy verbatim** (`Dockerfile.libretro:22-52`):
```sh
docker buildx build --platform linux/amd64 \
  --build-arg SOURCE_DATE_EPOCH=$(git log -1 --format=%ct) \
  -f Dockerfile.libretro -t virtuasaturn-libretro:local .
```
Extract the stripped artifact from the image (`docker create` + `docker cp`
`/src/build-libretro/virtuasaturn_libretro.so`), then assemble the tarball in the
digest-pinned Debian container with GNU tar:
`--sort=name --mtime=@$SOURCE_DATE_EPOCH --owner=0 --group=0 --numeric-owner`
and `gzip -n`. Do not rebuild after extraction (RESEARCH Pattern 2).

Publish stage: explicit annotated tag, `git push origin main`, `git push origin
vX.Y.Z`, then `gh release create ... --verify-tag --latest`. Never create the
tag implicitly (RESEARCH Pitfall 3).

---

### `release/limits.txt` (config/data, transform input)

**Analog:** `virtuasaturn_libretro.info` (canonical declaration data) — partial.

The `.info` file (`virtuasaturn_libretro.info:1-27`) is the existing
single-source-of-truth data file; copy its plain `key = "value"`-style brevity.
`release/limits.txt` should be one canonical limit phrase per line (11 phrases
from CONTEXT/roadmap), read by `verify_release.py`. Keep phrases short enough to
appear verbatim in all four docs; this file is the negative-control lever.

---

### `release/CHECKLIST.md` (config/doc)

**Analog:** `docs/libretro-core.md` section structure + `.planning/AUTONOMY.md`
release gate.

Mirror the doc style of `docs/libretro-core.md`: `##` sections, short imperative
steps, fenced `sh` blocks, and a final "Honest limits" section. The release-gate
list to restate is `.planning/AUTONOMY.md:417-452` (milestone audit and
verification passed; clean tree; public-release audit; artifact; `SHA256SUMS`;
install/launch instructions; honest limits in the notes; explicit tag).

Include the history-scrub procedure here (see below) and the owner Deck gate as
an explicit unchecked box, never as a claim.

---

### `docs/release-notes-v0.1.0.md` (doc)

**Analog:** `docs/libretro-core.md` "Honest Phase 45 limits" section
(`docs/libretro-core.md:183-208`).

Copy the limits-section shape: a bullet per limit, each stating the mechanism
(why it follows), not just the absence. Example of the style to match:
```markdown
## Honest Phase 45 limits

- No save states, rewind, run-ahead or netplay. These follow from the absent
  save-state support: `retro_serialize_size` returns 0 and
  `retro_serialize`/`retro_unserialize` return false, so a frontend has no
  state to save, rewind or roll back. The `.info` declares
  `savestate = "false"` and `libretro_saves = "false"`.
...
- Synthetic model time, not Saturn hardware timing. The audio rate is the
  model-derived `526 * fps` (about 31,470.58 Hz at 59.83 fps), not 44.1 kHz,
  and no in-core resampler ships in v1.9.
- Experimental: not a replacement for Beetle Saturn, Kronos or Ymir.
```
Add the `v0.1.0` ↔ milestone v1.9 mapping, the tarball SHA-256, the
cross-time-reproducibility caveat (Dockerfile pin is within one build), and the
owner Deck check marked as performed only after it happens.

---

### `INSTALL.md` (doc)

**Analog:** `docs/libretro-core.md` "Install and launch" (`docs/libretro-core.md:61-92`).

Copy the install/launch structure, but correct it per RESEARCH:
```markdown
CORE_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores"
INFO_DIR="$HOME/.var/app/org.libretro.RetroArch/config/retroarch/info"
install -m 755 virtuasaturn_libretro.so   "$CORE_DIR/"
install -m 644 virtuasaturn_libretro.info "$INFO_DIR/"
```
The existing doc asserts `~/.config/retroarch/info/`; do **not** repeat that
claim. Teach Settings → Directory → Cores and Core Info, the Flatpak read-only
default `/app/share/libretro/info`, and the ES-DE custom `es_systems.xml` entry
(`%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/virtuasaturn_libretro.so %ROM%`) from
RESEARCH Code Examples. Keep the `flatpak run ... -L ...` launch form
(`docs/libretro-core.md:88-92`) and the exact `demo.vsimg` path.

---

### `README.md` (modify)

**Analog:** existing README sections (`README.md:20-67`, `183-188`).

Add a release/install section before "## License" using the existing terse
prose-plus-fenced-command style. Keep the license statement
(`README.md:183-188`) unchanged: Apache-2.0, `NOTICE`, no firmware/ROM/disc/SDK
material. Include the honest limits and a link to `docs/release-notes-v0.1.0.md`
and `INSTALL.md`.

---

### `docs/libretro-core.md` (modify)

**Analog:** itself (`docs/libretro-core.md:61-92`, `175-208`).

Correct the Core Info guidance at lines 81-83: the Flatpak default is
`/app/share/libretro/info` (read-only) and the native default is the `cores`
directory or a packaged `/usr/share/libretro/info`, not
`~/.config/retroarch/info`. Add the ES-DE launch path and the v0.1.0 release
pointer. Leave the build/Docker/input/audio sections intact.

---

### `virtuasaturn_libretro.info` (modify)

**Analog:** itself (`virtuasaturn_libretro.info:1-27`).

Add one `notes = "..."` line after `description` (or extend `description`) with
the enumerated honest limits, keeping the existing `key = "value"` style and the
existing `is_experimental = "true"`, `savestate = "false"`, `cheats = "false"`.
Do not change `display_version = "0.1.0"` without updating the version-mapping
check.

---

### Planning-file sanitization (6 existing + 2 phase-46 files)

**Analog:** the current files themselves.

Replace `/Users/example/projects/virtuasaturn/...` with
`/Users/example/projects/virtuasaturn/...` (or repo-relative paths) at HEAD in:
- `.planning/phases/43-libretro-api-and-build-skeleton/43-REVIEW-FIX.md`
- `.planning/phases/43-libretro-api-and-build-skeleton/43-REVIEW-FIX.iter2.md`
- `.planning/phases/44-content-and-video/44-REVIEW-FIX.md`
- `.planning/phases/44-content-and-video/44-REVIEW-FIX.iter2.md`
- `.planning/phases/45-input-and-audio/45-REVIEW-FIX.md`
- `.planning/phases/45-input-and-audio/45-REVIEW-FIX.iter2.md`
- `.planning/phases/46-packaging-and-release-truth/46-CONTEXT.md`
- `.planning/phases/46-packaging-and-release-truth/46-RESEARCH.md`

Observed shapes are frontmatter `review_path:` and inline `**Source review:**`
paths (e.g. `43-REVIEW-FIX.md:4,15`). `.planning/AUTONOMY.md` also contains the
literal path in its scrub authorization; sanitize it in the same change or the
post-scrub audit will still flag it.

---

### History-scrub procedure (git-filter-repo)

**No code analog.** Use RESEARCH.md "Pattern 3" commands and Open Question 1.

Documented sequence (put in `release/CHECKLIST.md`; do not script the destructive
step):
1. `git bundle create ../virtuasaturn-pre-scrub.bundle --all` outside the repo;
   verify with `git bundle verify`.
2. Write a replace-text file mapping `/Users/example/` → `/Users/example/` and run
   `git filter-repo --replace-text <file> --refs main` (local-only history).
   `git-filter-repo` 2.x is installed at `/opt/homebrew/bin/git-filter-repo`
   (observed).
3. Do **not** rewrite `origin/main`; do not delete refs or releases.
4. Sanitize the 8 HEAD files above, commit.
5. Re-run `python3 -I scripts/audit_public_history.py --repo .` and require the
   private-path category empty before pushing.
6. Record pre-scrub SHAs as historical identifiers; the bundle is the mapping
   source.

---

## Shared Patterns

### Python tool skeleton (apply to `audit_public_history.py`, `verify_release.py`)
**Source:** `scripts/verification_fingerprint.py:1-17, 133-154`
```python
#!/usr/bin/env python3
"""<one-paragraph contract, including what the self-test proves>"""
import argparse
from pathlib import Path
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
```
Run with `python3 -I` (as the validation map specifies) and `argparse(allow_abbrev=False)`.

### Self-test before any I/O
**Source:** `tests/libretro_determinism_scan.py:96-102`
```python
    try:
        # The self-test runs on every invocation, before the source is read, so
        # the registered CTest exercises both the self-test and the scan.
        self_test()
        if args.self_test:
            print("libretro_determinism_scan: PASS self-test")
            return 0
```
Every new script's `--self-test` must run clean and must include planted
negative controls (RESEARCH Validation Architecture, Negative Controls).

### Bounded, list-form subprocess only
**Source:** `tests/core_determinism_lint.py:74-83`
Use `subprocess.run([...], shell=False, timeout=...)`, decode with
`"utf-8", "replace"`, and raise a typed code on failure. This satisfies
`tests/launch_guard_scan.py`'s bans (`tests/launch_guard_scan.py:25-33`).

### Shell gate convention
**Source:** `scripts/verify_libretro_artifact.sh:10-26, 99`
`#!/bin/sh`, `set -eu`, usage guard `exit 2`, `fail()` helper, final
`<tool>: PASS (...)`.

### Read-only / no-mutation boundary
**Source:** RESEARCH "Anti-Patterns" + `.planning/AUTONOMY.md:440-452`
The audit and verify scripts never write tracked files; `release.sh --check`
never mutates the remote; `--publish` is the only mutation and is gated. Do not
modify `scripts/check.py` or the deterministic machine sources (explicit
constraint in the phase prompt and VALIDATION "No changes to scripts/check.py").

### Version source of truth
**Source:** `virtuasaturn_libretro.info:8` (`display_version = "0.1.0"`),
`src/libretro.c` `library_version`, tarball name, tag, notes.
`verify_release.py` must fail on any mismatch (RESEARCH Pitfall 9).

## No Analog Found

| File / item | Role | Data Flow | Reason |
|-------------|------|-----------|--------|
| History-scrub procedure | procedure | batch | No prior destructive-history tooling; use RESEARCH.md commands and the AUTONOMY authorization |
| `release/limits.txt` | config/data | transform | No prior canonical limits file; model on `.info`'s plain data style (partial only) |
| `release/CHECKLIST.md` | config/doc | n/a | No prior release checklist; model on `docs/libretro-core.md` doc style (partial only) |

## Metadata

**Analog search scope:** `scripts/`, `tests/`, `docs/`, repo root
(`Dockerfile.libretro`, `README.md`, `virtuasaturn_libretro.info`),
`.planning/AUTONOMY.md`
**Files scanned:** 14 analog files read; all git-tracked
**Pattern extraction date:** 2026-12-11
