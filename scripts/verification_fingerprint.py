#!/usr/bin/env python3
"""Project verification digests: behavior/prose split, covered and plan digests.

`covered_digest` hashes the sorted `path\\0sha256\\n` lines of every covered non-planning
file. `plan_digest` hashes the phase's `*-PLAN.md` and `*-SUMMARY.md` files. The additive
`behavior_digest` and `docs_digest` hash the covered entries partitioned by `is_behavior`:
behavior paths are under `src/`, `include/`, `tests/` or `scripts/`, or are named
`CMakeLists.txt`; every other covered path is prose. An empty subset is `None`, never a
constant digest. `behavior_files` and `docs_files` name the entries behind each digest.

`read_covered_files` parses a VERIFICATION.md's `covered_files` array without YAML, and
`declaration_violations` names the prose paths a report declares. The
`--check-declarations PATH...` flag scans live reports and refuses a scan root outside the
repository, so a prose path cannot enter the freshness fingerprint.

A planning path passed explicitly is refused; a `.planning/` directory reached by walking
a covered directory is skipped. Self-test proves each digest moves only with its own
inputs without touching the repository.
"""
import argparse
import contextlib
import hashlib
import io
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


def read_block_list(lines):
    """The string items of a block-style YAML sequence, without YAML.

    Each item is an indented `- value` line; a blank line is skipped and the first
    non-item line ends the sequence. A double-quoted item is JSON-decoded; a
    single-quoted item is unquoted; a bare item is taken literally. A non-string
    item is `covered_files_parse`.
    """
    values = []
    for line in lines:
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            # A blank or comment line inside the sequence does not end it; a
            # comment between the key and its items must not hide them.
            continue
        if not stripped.startswith("- "):
            break
        item = stripped[2:].strip()
        if len(item) >= 2 and item[0] == '"' and item[-1] == '"':
            try:
                item = json.loads(item)
            except json.JSONDecodeError:
                raise ValueError("covered_files_parse")
        elif len(item) >= 2 and item[0] == "'" and item[-1] == "'":
            item = item[1:-1].replace("''", "'")
        if not isinstance(item, str):
            raise ValueError("covered_files_parse")
        values.append(item)
    return values


def read_covered_files(path):
    """The `covered_files` array of a VERIFICATION.md, parsed without YAML.

    The array is read from the frontmatter between the first two `---` lines. Both an
    inline JSON array on the `covered_files:` key's own line and a block-style YAML
    sequence of indented `- path` lines are accepted; the value must be a list of
    strings. The block form is parsed explicitly, so an unrelated later `[]` such as
    `gaps_remaining: []` can never mask the declared paths. A missing key is
    `covered_files_missing`; a malformed or non-string array is `covered_files_parse`.
    """
    lines = Path(path).read_text(encoding="utf-8").splitlines()
    start = None
    for index, line in enumerate(lines):
        if line.strip() == "---":
            start = index
            break
    if start is None:
        raise ValueError("covered_files_missing")
    end = None
    for index in range(start + 1, len(lines)):
        if lines[index].strip() == "---":
            end = index
            break
    if end is None:
        raise ValueError("covered_files_missing")
    text = "\n".join(lines[start + 1:end])
    # Line-anchored key lookup: a comment or string value that merely mentions
    # `covered_files:` earlier in the frontmatter must not be mistaken for the key.
    key_line = None
    for index, line in enumerate(text.splitlines()):
        if line.strip().startswith("covered_files:"):
            key_line = index
            break
    if key_line is None:
        raise ValueError("covered_files_missing")
    key_lines = text.splitlines()
    after = key_lines[key_line].strip()[len("covered_files:"):].strip()
    if after == "":
        # Block-style YAML sequence: the value lives on the following indented
        # `- path` lines, not at the first later `[`.
        return read_block_list(key_lines[key_line + 1:])
    if not after.startswith("["):
        raise ValueError("covered_files_parse")
    key = sum(len(line) + 1 for line in key_lines[:key_line])
    open_at = text.find("[", key)
    if open_at < 0:
        raise ValueError("covered_files_parse")
    depth = 0
    for index in range(open_at, len(text)):
        depth += {"[": 1, "]": -1}.get(text[index], 0)
        if depth == 0:
            try:
                value = json.loads(text[open_at:index + 1])
            except json.JSONDecodeError:
                raise ValueError("covered_files_parse")
            if not isinstance(value, list) or not all(isinstance(v, str) for v in value):
                raise ValueError("covered_files_parse")
            return value
    raise ValueError("covered_files_parse")


def declaration_violations(paths):
    """The refused declarations: paths that are neither behavior nor planning."""
    return [path for path in paths if not is_behavior(path) and not is_planning(path)]


def resolve_scan_root(path):
    """Resolve a declaration scan root and refuse one outside the repository."""
    resolved = Path(path).resolve()
    try:
        resolved.relative_to(ROOT.resolve())
    except ValueError:
        raise ValueError("declaration_path_escape")
    return resolved


def scan_declarations(root):
    """The refused prose declarations in the VERIFICATION.md reports under one root."""
    root = resolve_scan_root(root)
    if root.is_dir():
        reports = sorted(root.rglob("*-VERIFICATION.md"))
    elif root.is_file() and root.name.endswith("-VERIFICATION.md"):
        reports = [root]
    else:
        reports = []
    violations = []
    for report in reports:
        violations.extend(declaration_violations(read_covered_files(report)))
    return violations


def report_violations(violations):
    """Print each refused declaration to stderr and return the process status."""
    for path in violations:
        print("prose path declared: " + str(path), file=sys.stderr)
    return 1 if violations else 0


def check_declarations(roots):
    """Scan roots; print every prose declaration and return 1 when any exists."""
    violations = []
    for root in roots:
        violations.extend(scan_declarations(root))
    return report_violations(violations)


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

        pass_report = root / "57-01-VERIFICATION.md"
        pass_report.write_text(
            "---\n"
            "phase: 57-x\n"
            'covered_files: ["src/x.c", ".planning/phases/57-x/57-01-PLAN.md"]\n'
            "---\n"
            "report\n")
        declared = read_covered_files(pass_report)
        assert declared == ["src/x.c", ".planning/phases/57-x/57-01-PLAN.md"], \
            "wrong covered_files: " + repr(declared)
        assert declaration_violations(declared) == [], "behavior/planning declaration was refused"

        prose_report = root / "57-02-VERIFICATION.md"
        prose_report.write_text(
            "---\n"
            'covered_files: ["src/x.c", "README.md"]\n'
            "---\n")
        prose = declaration_violations(read_covered_files(prose_report))
        assert prose == ["README.md"], "prose declaration was accepted: " + repr(prose)
        buffer = io.StringIO()
        with contextlib.redirect_stderr(buffer):
            status = report_violations(prose)
        assert status == 1, "a prose declaration did not fail"
        assert "prose path declared: README.md" in buffer.getvalue(), \
            "wrong refusal message: " + buffer.getvalue()

        missing = root / "57-03-VERIFICATION.md"
        missing.write_text("---\nphase: 57-x\n---\n")
        try:
            read_covered_files(missing)
        except ValueError as error:
            assert str(error) == "covered_files_missing", "wrong code: " + str(error)
        else:
            raise AssertionError("a missing covered_files key was accepted")

        malformed = root / "57-04-VERIFICATION.md"
        malformed.write_text("---\ncovered_files: [src/x.c]\n---\n")
        try:
            read_covered_files(malformed)
        except ValueError as error:
            assert str(error) == "covered_files_parse", "wrong code: " + str(error)
        else:
            raise AssertionError("a malformed covered_files array was accepted")

        # CR-01: a block-style sequence (which the project's own verifier emits)
        # must be parsed, not skipped at the first later `[]`. A prose path in the
        # block is refused; a behavior path in the block is accepted.
        block_prose = root / "57-05-VERIFICATION.md"
        block_prose.write_text(
            "---\n"
            "covered_files:\n"
            '  - "src/x.c"\n'
            '  - "README.md"\n'
            "gaps_remaining: []\n"
            "---\n")
        block_declared = read_covered_files(block_prose)
        assert block_declared == ["src/x.c", "README.md"], \
            "wrong block covered_files: " + repr(block_declared)
        assert declaration_violations(block_declared) == ["README.md"], \
            "block-style prose declaration was accepted"

        block_behavior = root / "57-06-VERIFICATION.md"
        block_behavior.write_text(
            "---\n"
            "covered_files:\n"
            "  - src/x.c\n"
            "  - CMakeLists.txt\n"
            "---\n")
        assert declaration_violations(read_covered_files(block_behavior)) == [], \
            "block-style behavior declaration was refused"

        # WR-R1: a comment between the key and its items must not end the block.
        commented_block = root / "57-08-VERIFICATION.md"
        commented_block.write_text(
            "---\n"
            "covered_files:\n"
            "  # files touched\n"
            '  - "README.md"\n'
            "---\n")
        commented_declared = read_covered_files(commented_block)
        assert commented_declared == ["README.md"], \
            "a comment hid the block items: " + repr(commented_declared)
        assert declaration_violations(commented_declared) == ["README.md"], \
            "a comment let a block-style prose declaration through"

        # IN-R1: a comment that merely mentions the key must not be read as it.
        commented_key = root / "57-09-VERIFICATION.md"
        commented_key.write_text(
            "---\n"
            "# covered_files: []\n"
            "covered_files:\n"
            '  - "README.md"\n'
            "---\n")
        assert declaration_violations(read_covered_files(commented_key)) == ["README.md"], \
            "a comment mentioning the key was read as the declaration"

        non_string = root / "57-07-VERIFICATION.md"
        non_string.write_text("---\ncovered_files: [123, \"src/x.c\"]\n---\n")
        try:
            read_covered_files(non_string)
        except ValueError as error:
            assert str(error) == "covered_files_parse", "wrong code: " + str(error)
        else:
            raise AssertionError("a non-string covered_files entry was accepted")

        try:
            resolve_scan_root(root)
        except ValueError as error:
            assert str(error) == "declaration_path_escape", "wrong code: " + str(error)
        else:
            raise AssertionError("a scan root outside the repository was accepted")
    print("self-test: pass")


def main(argv=None):
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument("--phase-dir", type=Path)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--check-declarations", nargs="+", type=Path, metavar="PATH")
    parser.add_argument("covered", nargs="*", type=Path)
    args = parser.parse_args(argv)
    if args.self_test:
        self_test()
        return 0
    if args.check_declarations is not None:
        try:
            return check_declarations(args.check_declarations)
        except ValueError as error:
            print(str(error), file=sys.stderr)
            return 1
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
