#!/usr/bin/env python3
"""Bookkeeping commit ratio measured against the v1.7 milestone start.

A commit is bookkeeping only when every changed path is under `.planning/`. The ratio is
bookkeeping commits divided by all non-merge commits in `--since..HEAD`. The 45% limit is
the milestone-close rule; this script reports the measured ratio and exits nonzero above it.
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
MILESTONE_START = "3d67d1c"
DEFAULT_LIMIT = 45


def is_bookkeeping(paths):
    """True when the path list is nonempty and every path is under `.planning/`."""
    paths = list(paths)
    return bool(paths) and all(path == ".planning" or path.startswith(".planning/") for path in paths)


def parse_log(text):
    """[(commit, [paths])] from `git log --format=@@@%H --name-only` output."""
    commits = []
    current = None
    for line in text.splitlines():
        if line.startswith("@@@"):
            current = [line[3:], []]
            commits.append(current)
        elif line.strip() and current is not None:
            current[1].append(line.strip())
    return [(commit, paths) for commit, paths in commits]


def measure(since):
    """Count and classify the non-merge commits in `since..HEAD`."""
    result = subprocess.run(
        ["git", "log", "--no-merges", "--format=@@@%H", "--name-only", since + "..HEAD"],
        cwd=ROOT, capture_output=True, text=True)
    if result.returncode != 0:
        raise SystemExit("git log failed: " + result.stderr.strip())
    commits = parse_log(result.stdout)
    total = len(commits)
    bookkeeping = sum(1 for _, paths in commits if is_bookkeeping(paths))
    ratio = (bookkeeping / total * 100.0) if total else 0.0
    return dict(since=since, total=total, bookkeeping=bookkeeping, ratio=round(ratio, 2))


def self_test():
    """Exercise the classifier on fixed path lists without git."""
    cases = [
        ([".planning/STATE.md"], True),
        ([".planning/ROADMAP.md", ".planning/phases/32/32-01-PLAN.md"], True),
        ([".planning"], True),
        ([".planning/STATE.md", "src/core.c"], False),
        (["src/core.c"], False),
        ([], False),
        (["docs/qualification.md"], False),
    ]
    for paths, expected in cases:
        actual = is_bookkeeping(paths)
        assert actual == expected, "classifier %r -> %r, expected %r" % (paths, actual, expected)
    print("self-test: pass")


def main(argv=None):
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument("--since", default=MILESTONE_START)
    parser.add_argument("--limit", type=float, default=DEFAULT_LIMIT)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args(argv)
    if args.self_test:
        self_test()
        return 0
    measured = measure(args.since)
    measured["limit"] = args.limit
    measured["status"] = "pass" if measured["ratio"] <= args.limit else "exceeded"
    print(json.dumps(measured, indent=2))
    return 0 if measured["status"] == "pass" else 1


if __name__ == "__main__":
    sys.exit(main())
