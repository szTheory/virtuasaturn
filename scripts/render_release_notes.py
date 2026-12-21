#!/usr/bin/env python3
"""Render the standard release-notes source for a version.

The release gate requires `docs/release-notes-v<version>.md` and fills its
`{{TARBALL_SHA256}}` placeholder with the digest of the exact tarball. Authoring
that file by hand for every patch release is avoidable toil: this renderer writes
the standard shape when the file is missing and never overwrites an authored one.

The body deliberately carries no changelog text: the generated CHANGELOG already
lists the commits (including internal plan ids) and the public-file gate rejects
internal phase tokens, so the notes point at the GitHub release instead.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import sys

TEMPLATE = """# VirtuaSaturn v{version}

VirtuaSaturn v{version} is a Linux x86_64 libretro core for RetroArch (including
the Flatpak install on Steam Deck). It runs authored direct-load demos, selecting
the machine profile with the `virtuasaturn_profile` core option (default 5); it is
not a Saturn replacement and it does not load retail discs, BIOS, firmware or
commercial games.

Release `v{version}` is a software version, separate from the GSD milestone id.

## Download

- Tarball: `virtuasaturn-v{version}-linux-x86_64.tar.gz`
- SHA-256 (tarball): {{{{TARBALL_SHA256}}}}
- Also attached: `virtuasaturn-v{version}-linux-x86_64.tar.gz.sha256`

The attached `.sha256` asset carries the digest of the exact tarball that was
published; verify the download against it, then `sha256sum -c SHA256SUMS` after
extracting.

## Install and launch

See the `INSTALL.md` in the tarball for native Linux, Flatpak/Steam Deck and
ES-DE steps. The bundled demos are authored direct-load images, not retail games.

## Changes

The full commit list for this release is in the generated `CHANGELOG.md` and on
the [GitHub release](https://github.com/szTheory/virtuasaturn/releases).

## Limits

Headless-only: no native app tests, no hardware, no save states, rewind or
netplay, no cheats, no multitap or analog input. The core does not load retail
Saturn discs, BIOS, firmware or commercial games. Hardware timing is a model
policy, not a hardware-timing claim; hardware is unqualified.

## Privacy

This release contains no firmware, game data, saves, captures, owner paths or
secrets. The private retail probe and its captures are opt-in, live outside this
repository, and never ship in a release artifact.
"""


def render(version: str) -> str:
    return TEMPLATE.format(version=version)


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="Render docs/release-notes-v<version>.md")
    parser.add_argument("--version", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--force", action="store_true",
                        help="overwrite an existing notes file")
    args = parser.parse_args(argv)

    version = args.version.strip()
    parts = version.split(".")
    if len(parts) != 3 or not all(p.isdigit() for p in parts):
        print(f"render_release_notes: invalid version: {version!r}", file=sys.stderr)
        return 2
    out = Path(args.output)
    if out.exists() and not args.force:
        print(f"render_release_notes: exists, not overwritten: {out}")
        return 0
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(render(version), encoding="utf-8")
    print(f"render_release_notes: wrote {out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
