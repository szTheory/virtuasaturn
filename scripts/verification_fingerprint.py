#!/usr/bin/env python3
"""Project verification digests: behavior/prose split, covered and plan digests.

`covered_digest` hashes the sorted `path\\0sha256\\n` lines of every covered non-planning
file. `plan_digest` hashes the phase's `*-PLAN.md` and `*-SUMMARY.md` files. The additive
`behavior_digest` and `docs_digest` hash the covered entries partitioned by `is_behavior`:
behavior paths are under `src/`, `include/`, `tests/` or `scripts/`, or are named
`CMakeLists.txt`; every other covered path is prose. An empty subset is `None`, never a
constant digest. `behavior_files` and `docs_files` name the entries behind each digest.

A planning path passed explicitly is refused; a `.planning/` directory reached by walking
a covered directory is skipped. Self-test proves each digest moves only with its own
inputs without touching the repository.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]


def is_planning(path):
    """True when any path component is `.planning`, or the path resolves under ROOT/.planning."""
    path = Path(path)
    if any(part == ".planning" for part in path.parts):
        return True
    try:
        path.resolve().relative_to((ROOT / ".planning").resolve())
        return True
    except ValueError:
        return False


def display_path(path):
    """Stable label: repository-relative when possible, otherwise the absolute path."""
    path = Path(path)
    try:
        return str(path.resolve().relative_to(ROOT))
    except ValueError:
        return str(path.resolve())


BEHAVIOR_DIRS = ("src", "include", "tests", "scripts")
BEHAVIOR_FILES = ("CMakeLists.txt",)


def is_behavior(path):
    """True when a path carries behavior rather than prose.

    A repository-relative path is behavior when its first component is a behavior
    directory or its basename is a behavior file. An absolute fixture path outside the
    repository (as the self-test uses) is behavior when any component names a behavior
    directory or its basename is a behavior file. `.planning/` is never behavior, so it
    is classified first and stays inert.
    """
    if is_planning(path):
        return False
    path = Path(path)
    if path.name in BEHAVIOR_FILES:
        return True
    if path.is_absolute():
        try:
            parts = path.resolve().relative_to(ROOT).parts
            return bool(parts) and parts[0] in BEHAVIOR_DIRS
        except ValueError:
            return any(part in BEHAVIOR_DIRS for part in path.parts[1:])
    return bool(path.parts) and path.parts[0] in BEHAVIOR_DIRS


def iter_files(path):
    """Yield (display_path, bytes) for a file, or for the sorted files under a directory.

    A `.planning` directory encountered during the walk is skipped: planning prose never
    enters the covered digest.
    """
    path = Path(path)
    if path.is_dir():
        for child in sorted(path.rglob("*")):
            if any(part == ".planning" for part in child.relative_to(path).parts):
                continue
            if child.is_file():
                yield display_path(child), child.read_bytes()
    elif path.is_file():
        yield display_path(path), path.read_bytes()
    else:
        raise ValueError("covered path does not exist: " + str(path))


def digest(entries):
    """SHA-256 over the sorted `path\\0sha256\\n` lines."""
    lines = sorted(path + "\0" + hashlib.sha256(data).hexdigest() for path, data in entries)
    return hashlib.sha256("".join(line + "\n" for line in lines).encode("utf-8")).hexdigest()


def plan_entries(phase_dir):
    """The phase's plan and summary files, in stable order."""
    phase_dir = Path(phase_dir)
    if not phase_dir.is_dir():
        raise ValueError("phase directory does not exist: " + str(phase_dir))
    files = sorted(list(phase_dir.glob("*-PLAN.md")) + list(phase_dir.glob("*-SUMMARY.md")))
    return [(display_path(path), path.read_bytes()) for path in files]


def compute(covered, phase_dir):
    """The covered and plan digests plus the file lists that produced them."""
    covered = list(covered)
    if not covered:
        raise ValueError("at least one covered path is required")
    for path in covered:
        if is_planning(path):
            raise ValueError("planning path is not allowed in the covered digest: " + str(path))
    covered_entries = [entry for path in covered for entry in iter_files(path)]
    behavior_entries = [entry for entry in covered_entries if is_behavior(entry[0])]
    docs_entries = [entry for entry in covered_entries if not is_behavior(entry[0])]
    plans = plan_entries(phase_dir)
    return dict(
        covered_digest=digest(covered_entries),
        plan_digest=digest(plans),
        behavior_digest=digest(behavior_entries) if behavior_entries else None,
        docs_digest=digest(docs_entries) if docs_entries else None,
        covered_files=[path for path, _ in covered_entries],
        plan_files=[path for path, _ in plans],
        behavior_files=[path for path, _ in behavior_entries],
        docs_files=[path for path, _ in docs_entries],
    )


def self_test():
    """Prove the planning refusal and that each digest moves only with its own inputs."""
    assert is_behavior("src/x.c"), "src is not behavior"
    assert is_behavior("include/x.h"), "include is not behavior"
    assert is_behavior("tests/x.py"), "tests is not behavior"
    assert is_behavior("scripts/x.py"), "scripts is not behavior"
    assert is_behavior("CMakeLists.txt"), "CMakeLists.txt is not behavior"
    assert not is_behavior("README.md"), "README.md is behavior"
    assert not is_behavior("docs/guide.md"), "docs/guide.md is behavior"
    assert not is_behavior("release/limits.txt"), "release/limits.txt is behavior"
    assert not is_behavior("virtuasaturn_libretro.info"), "the .info file is behavior"
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        phase = root / "phase"
        phase.mkdir()
        plan = phase / "32-01-PLAN.md"
        plan.write_text("plan one\n")
        summary = phase / "32-01-SUMMARY.md"
        summary.write_text("summary one\n")
        source = root / "src"
        source.mkdir()
        first = source / "first.c"
        second = source / "second.c"
        first.write_text("int first;\n")
        second.write_text("int second;\n")
        docs = root / "docs"
        docs.mkdir()
        guide = docs / "guide.md"
        guide.write_text("guide one\n")
        baseline = compute([source, docs], phase)
        assert baseline["behavior_digest"] is not None, "behavior subset is empty"
        assert baseline["docs_digest"] is not None, "docs subset is empty"

        first.write_text("int first = 1;\n")
        behavior_moved = compute([source, docs], phase)
        assert behavior_moved["covered_digest"] != baseline["covered_digest"], "covered change missed"
        assert behavior_moved["behavior_digest"] != baseline["behavior_digest"], "behavior change missed"
        assert behavior_moved["docs_digest"] == baseline["docs_digest"], "docs digest moved with behavior input"
        assert behavior_moved["plan_digest"] == baseline["plan_digest"], "plan digest moved with covered input"

        guide.write_text("guide two\n")
        docs_moved = compute([source, docs], phase)
        assert docs_moved["covered_digest"] != behavior_moved["covered_digest"], "covered change missed for prose"
        assert docs_moved["behavior_digest"] == behavior_moved["behavior_digest"], "behavior digest moved with prose input"
        assert docs_moved["docs_digest"] != behavior_moved["docs_digest"], "docs change missed"

        docs_only = compute([docs], phase)
        assert docs_only["behavior_digest"] is None, "empty behavior subset is not None"
        assert docs_only["docs_digest"] is not None, "docs-only subset is empty"

        plan.write_text("plan two\n")
        plan_moved = compute([source, docs], phase)
        assert plan_moved["covered_digest"] == docs_moved["covered_digest"], "covered digest moved with plan"
        assert plan_moved["plan_digest"] != docs_moved["plan_digest"], "plan change missed"

        planning = root / ".planning" / "STATE.md"
        planning.parent.mkdir()
        planning.write_text("planning prose\n")
        try:
            compute([planning], phase)
        except ValueError as error:
            assert "planning" in str(error), "wrong refusal: " + str(error)
        else:
            raise AssertionError("planning path was accepted")
    print("self-test: pass")


def main(argv=None):
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument("--phase-dir", type=Path)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("covered", nargs="*", type=Path)
    args = parser.parse_args(argv)
    if args.self_test:
        self_test()
        return 0
    if args.phase_dir is None or not args.covered:
        parser.error("--phase-dir and at least one covered path are required")
    try:
        result = compute(args.covered, args.phase_dir)
    except ValueError as error:
        print(str(error), file=sys.stderr)
        return 1
    print(json.dumps(result, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
