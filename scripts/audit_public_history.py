#!/usr/bin/env python3
"""Read-only public-history audit for the VirtuaSaturn repository.

The audit never writes a tracked file, never pushes, tags or rewrites history,
and never starts a shell. It enumerates every object reachable from every ref
with `git rev-list --objects --all`, reads metadata with `git cat-file
--batch-check` and blob bytes with `git cat-file --batch`, and classifies four
categories: protected content (disc/save/firmware path extensions and Saturn
boot/IPL magic strings in binary blobs), private home-directory paths,
high-signal secrets and blobs over 1 MiB. The same private-path and secret
detectors also run over every file path, every commit message and every
annotated-tag message, because those channels are published too.

Each finding is classified `public` or `local` with `git merge-base
--is-ancestor <commit> <base>`; a public finding exits 1, while a local finding
is reported and exits 0 because the owner decides whether to scrub before the
first push. The report is a stable `CATEGORY|SCOPE|COMMIT|PATH|DETAIL` list
followed by fixed summary lines.

`--self-test` builds throwaway repositories and proves the clean, allowed-text,
home-path, text-magic, binary-magic, protected-extension and planted-secret
cases, and that the scanner's own source matches none of its patterns. Fixtures
and patterns are built by string concatenation so the source cannot self-flag.
"""
import argparse
from pathlib import Path
import re
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]

PROTECTED_EXTENSIONS = frozenset((
    ".bin", ".rom", ".iso", ".chd", ".cue", ".img",
    ".sav", ".ss", ".mds", ".ccd", ".toc",
))
ALLOWED_BINARY_EXTENSIONS = frozenset((".vsimg", ".wav", ".png"))
MAGIC_STRINGS = (
    "SEGA " + "SEGASATURN",
    "SEGA " + "SATURN IPL",
)
SECRET_PATTERNS = (
    ("github_token", re.compile("gh" + "p_[A-Za-z0-9]{30,}")),
    ("github_token", re.compile("gh" + "o_[A-Za-z0-9]{30,}")),
    ("github_token", re.compile("gh" + "u_[A-Za-z0-9]{30,}")),
    ("github_token", re.compile("gh" + "s_[A-Za-z0-9]{30,}")),
    ("github_token", re.compile("gh" + "r_[A-Za-z0-9]{30,}")),
    ("github_pat", re.compile("github" + "_pat_[A-Za-z0-9_]{20,}")),
    ("aws_access_key", re.compile("AK" + "IA[0-9A-Z]{16}")),
    ("slack_token", re.compile("xox" + "[baprs]-[A-Za-z0-9-]{10,}")),
    ("stripe_live_key", re.compile("sk_" + "live_[A-Za-z0-9]{10,}")),
    ("pem_private_key",
     re.compile("-----BEGIN " + "(?:RSA |OPENSSH |EC |DSA |PGP )?PRIVATE KEY-----")),
)
PRIVATE_PATH_PATTERNS = (
    re.compile(r"(?<![A-Za-z0-9._-])/(?:Users|home)/([A-Za-z0-9._-]+)(?=$|[/\\])"),
    re.compile(r"(?<![A-Za-z0-9._-])C:\\Users\\([A-Za-z0-9._-]+)(?=$|[/\\])"),
)
# `owner-name` is the synthetic negative-control account used by
# PublicArtifactPrivatePaths.test_scan_self_test, not a real home directory.
# The allowlist is exact-account only: the self-test still requires an
# ordinary account name to be reported.
ALLOWED_ACCOUNTS = frozenset(("example", "deck", "owner-name"))
LARGE_LIMIT = 1024 * 1024
CATEGORIES = ("private_path", "secret", "protected", "large")


def require(condition, code):
    if not condition:
        raise ValueError(code)


def git_process(repo, args, timeout=120, stdout=subprocess.PIPE):
    argv = ["git", "-C", str(repo)]
    argv.extend(args)
    try:
        return subprocess.run(
            argv, stdout=stdout, stderr=subprocess.PIPE, timeout=timeout, check=False,
        )
    except OSError as error:
        raise ValueError("git_unavailable") from error


def list_objects(repo):
    """Every reachable object id paired with the path rev-list reports."""
    process = git_process(repo, ["rev-list", "--objects", "--all"], timeout=180)
    require(process.returncode == 0, "git_rev_list_failed")
    entries = []
    for line in process.stdout.decode("utf-8", "replace").splitlines():
        if not line.strip():
            continue
        oid, _, path = line.partition(" ")
        entries.append((oid, path))
    return entries


def object_metadata(repo, entries):
    """Return unique ids, {id: (type, size)} and {id: [paths]}."""
    lines = []
    for oid, path in entries:
        lines.append(oid if not path else oid + " " + path)
    payload = "\n".join(lines) + "\n"
    try:
        process = subprocess.run(
            ["git", "-C", str(repo),
             "cat-file", "--batch-check=%(objecttype) %(objectname) %(objectsize) %(rest)"],
            input=payload.encode(), stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            timeout=180, check=False,
        )
    except OSError as error:
        raise ValueError("git_unavailable") from error
    require(process.returncode == 0, "git_cat_file_failed")
    unique = []
    seen = set()
    meta = {}
    paths = {}
    for line in process.stdout.decode("utf-8", "replace").splitlines():
        fields = line.split(" ", 3)
        require(len(fields) >= 3, "git_cat_file_parse")
        kind, oid, size = fields[0], fields[1], int(fields[2])
        path = fields[3] if len(fields) > 3 else ""
        if oid not in seen:
            seen.add(oid)
            unique.append(oid)
            meta[oid] = (kind, size)
        if path:
            paths.setdefault(oid, [])
            if path not in paths[oid]:
                paths[oid].append(path)
    return unique, meta, paths


def blob_contents(repo, blob_oids):
    """Binary-safe {blob id: bytes} from one `git cat-file --batch` stream."""
    payload = "\n".join(blob_oids) + "\n"
    process = subprocess.run(
        ["git", "-C", str(repo), "cat-file", "--batch"],
        input=payload.encode(), stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        timeout=300, check=False,
    )
    require(process.returncode == 0, "git_cat_file_batch_failed")
    data = process.stdout
    contents = {}
    index = 0
    for oid in blob_oids:
        newline = data.find(b"\n", index)
        require(newline >= 0, "git_cat_file_parse")
        header = data[index:newline].decode("utf-8", "replace").split(" ")
        require(len(header) == 3, "git_cat_file_parse")
        size = int(header[2])
        start = newline + 1
        end = start + size
        require(end <= len(data), "git_cat_file_truncated")
        contents[oid] = data[start:end]
        index = end + 1
    return contents


def blob_commits(repo):
    """Map each reachable blob to the commits that introduce or change it."""
    process = git_process(
        repo,
        ["log", "--all", "--raw", "--no-renames", "--no-abbrev", "--format=COMMIT %H"],
        timeout=300,
    )
    require(process.returncode == 0, "git_log_failed")
    mapping = {}
    paths = {}
    commit = None
    for line in process.stdout.decode("utf-8", "replace").splitlines():
        if line.startswith("COMMIT "):
            commit = line.split(" ", 1)[1]
        elif line.startswith(":") and commit is not None:
            header, _, path = line[1:].partition("\t")
            fields = header.split()
            if len(fields) < 4:
                continue
            new_blob = fields[3]
            if set(new_blob) == {"0"}:
                continue
            mapping.setdefault(new_blob, [])
            if commit not in mapping[new_blob]:
                mapping[new_blob].append(commit)
            if path:
                paths.setdefault(new_blob, [])
                if path not in paths[new_blob]:
                    paths[new_blob].append(path)
    return mapping, paths


def resolve_base(repo, base):
    process = git_process(repo, ["rev-parse", "--verify", base + "^{commit}"], timeout=30)
    require(process.returncode == 0, "base_missing:" + base)
    return process.stdout.decode("utf-8", "replace").strip()


def is_ancestor(repo, commit, base):
    process = git_process(
        repo, ["merge-base", "--is-ancestor", commit, base], timeout=60,
        stdout=subprocess.DEVNULL,
    )
    if process.returncode == 0:
        return True
    if process.returncode == 1:
        return False
    raise ValueError("merge_base_failed")


def is_binary(path, data):
    """A blob is binary by protected extension, NUL byte or invalid UTF-8."""
    suffix = Path(path).suffix.lower()
    if suffix in PROTECTED_EXTENSIONS:
        return True
    if b"\x00" in data:
        return True
    try:
        data.decode("utf-8")
    except UnicodeDecodeError:
        return True
    return False


def protected_hits(paths, data):
    found = []
    for path in paths:
        suffix = Path(path).suffix.lower()
        if suffix in PROTECTED_EXTENSIONS:
            found.append("extension:" + suffix)
            break
    binary = any(is_binary(path, data) for path in paths) if paths else is_binary("", data)
    if binary:
        for magic in MAGIC_STRINGS:
            if magic.encode("ascii") in data:
                found.append("magic:" + magic)
    return found


def secret_hits(data):
    text = data.decode("utf-8", "replace")
    found = []
    for label, pattern in SECRET_PATTERNS:
        if pattern.search(text):
            found.append(label)
    return found


def private_hits(data):
    text = data.decode("utf-8", "replace")
    found = []
    for pattern in PRIVATE_PATH_PATTERNS:
        for match in pattern.finditer(text):
            if match.group(1) in ALLOWED_ACCOUNTS:
                continue
            found.append(match.group(0))
            break
    return found


def classify(repo, oid, mapping, base, cache):
    commits = mapping.get(oid, [])
    if base is None:
        return "local", (commits[0] if commits else "unknown")
    for commit in commits:
        if commit not in cache:
            cache[commit] = is_ancestor(repo, commit, base)
        if cache[commit]:
            return "public", commit
    return "local", (commits[0] if commits else "unknown")


def message_findings(repo, resolved, cache):
    """Scan commit messages and annotated-tag messages for leaks.

    Blob contents alone do not cover every published channel: a secret or
    private path can appear only in a file name, a commit message or a tag
    message. Each hit is scoped by the commit that carries it.
    """
    findings = []
    seen = set()

    def scope_of(commit):
        if resolved is None or not commit:
            return "local"
        if commit not in cache:
            cache[commit] = is_ancestor(repo, commit, resolved)
        return "public" if cache[commit] else "local"

    def add(category, detail, commit, path, oid):
        key = (category, oid, detail)
        if key in seen:
            return
        seen.add(key)
        findings.append((category, scope_of(commit), commit, path, detail, oid))

    process = git_process(repo, ["log", "--all", "--format=%H%x1f%B%x1e"], timeout=300)
    require(process.returncode == 0, "git_log_failed")
    for record in process.stdout.decode("utf-8", "replace").split("\x1e"):
        record = record.strip("\n")
        if not record:
            continue
        commit, _, body = record.partition("\x1f")
        commit = commit.strip()
        if not commit:
            continue
        data = body.encode("utf-8", "replace")
        for label in secret_hits(data):
            add("secret", label, commit, "", commit)
        for detail in private_hits(data):
            add("private_path", detail, commit, "", commit)

    process = git_process(
        repo,
        ["for-each-ref", "--format=%(objectname) %(objecttype) %(refname)",
         "refs/tags"],
        timeout=60,
    )
    require(process.returncode == 0, "git_for_each_ref_failed")
    for line in process.stdout.decode("utf-8", "replace").splitlines():
        fields = line.split(" ", 2)
        if len(fields) < 3 or fields[1] != "tag":
            continue
        tag_oid, _, ref = fields
        tag_process = git_process(repo, ["cat-file", "tag", tag_oid], timeout=60)
        require(tag_process.returncode == 0, "git_cat_file_tag_failed")
        target_process = git_process(repo, ["rev-list", "-n", "1", tag_oid],
                                     timeout=60)
        commit = (target_process.stdout.decode("utf-8", "replace").strip()
                  if target_process.returncode == 0 else tag_oid)
        data = tag_process.stdout
        for label in secret_hits(data):
            add("secret", label, commit, ref, tag_oid)
        for detail in private_hits(data):
            add("private_path", detail, commit, ref, tag_oid)
    return findings


def audit(repo, base="origin/main", no_base=False):
    """Return findings as (category, scope, commit, path, detail, oid)."""
    repo = Path(repo)
    require(repo.is_dir(), "repo_missing")
    entries = list_objects(repo)
    unique, meta, paths = object_metadata(repo, entries)
    blob_oids = [oid for oid in unique if meta[oid][0] == "blob"]
    contents = blob_contents(repo, blob_oids)
    mapping, log_paths = blob_commits(repo)
    for oid, extra in log_paths.items():
        paths.setdefault(oid, [])
        for path in extra:
            if path not in paths[oid]:
                paths[oid].append(path)
    resolved = None if no_base else resolve_base(repo, base)
    cache = {}
    findings = []
    seen = set()

    def add(category, detail, path, oid):
        key = (category, oid, detail)
        if key in seen:
            return
        seen.add(key)
        scope, commit = classify(repo, oid, mapping, resolved, cache)
        findings.append((category, scope, commit, path, detail, oid))

    for oid in blob_oids:
        data = contents[oid]
        path_list = paths.get(oid, [])
        primary = path_list[0] if path_list else ""
        for detail in protected_hits(path_list, data):
            add("protected", detail, primary, oid)
        for label in secret_hits(data):
            add("secret", label, primary, oid)
        for detail in private_hits(data):
            add("private_path", detail, primary, oid)
        for path in path_list:
            encoded = path.encode("utf-8", "replace")
            for label in secret_hits(encoded):
                add("secret", label, path, oid)
            for detail in private_hits(encoded):
                add("private_path", detail, path, oid)
        if len(data) > LARGE_LIMIT:
            add("large", str(len(data)), primary, oid)
    findings.extend(message_findings(repo, resolved, cache))
    findings.sort(key=lambda finding: (finding[0], finding[5], finding[4]))
    return findings


def report_text(findings):
    lines = []
    counts = {category: {"public": 0, "local": 0} for category in CATEGORIES}
    for category, scope, commit, path, detail, _ in findings:
        lines.append("%s|%s|%s|%s|%s" % (category, scope, commit, path, detail))
        counts[category][scope] += 1
    lines.sort()
    lines.append("private_paths: public=%d local=%d"
                 % (counts["private_path"]["public"], counts["private_path"]["local"]))
    lines.append("secrets: public=%d local=%d"
                 % (counts["secret"]["public"], counts["secret"]["local"]))
    lines.append("protected: public=%d local=%d"
                 % (counts["protected"]["public"], counts["protected"]["local"]))
    lines.append("large: %d" % (counts["large"]["public"] + counts["large"]["local"]))
    return "\n".join(lines) + "\n"


def write_report(path, text):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    temporary.write_text(text, encoding="utf-8")
    temporary.replace(path)


def fixture_repo(path, files, message="fixture", tag_message=None):
    path.mkdir(parents=True)
    for name, data in files.items():
        target = path / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
    identity = ["-c", "user.name=Self Test", "-c", "user.email=self@example.invalid"]
    commands = [
        ["init", "-q"],
        ["add", "-A"],
        identity + ["commit", "-q", "-m", message],
    ]
    if tag_message is not None:
        commands.append(identity + ["tag", "-a", "v-self-test", "-m", tag_message])
    for args in commands:
        argv = ["git", "-C", str(path)]
        argv.extend(args)
        process = subprocess.run(argv, stdout=subprocess.PIPE,
                                 stderr=subprocess.PIPE, timeout=30, check=False)
        require(process.returncode == 0, "self_test_git_failed:" + " ".join(args))
    return path


def self_test():
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)

        clean = fixture_repo(root / "clean", {"clean.txt": b"ordinary text\n"})
        require(audit(clean, "HEAD") == [], "self_test_clean")

        allowed_text = (
            "/private/tmp/build\n"
            "-Users-" + "<account>" + "-project-\n"
            "/Users/" + "<account>" + "/project\n"
        )
        allowed = fixture_repo(root / "allowed", {"notes.txt": allowed_text.encode()})
        require(audit(allowed, "HEAD") == [], "self_test_allowed")

        # The allowlist admits only the exact synthetic fixture account; the
        # path is concatenated so this source matches none of its own patterns.
        synthetic_text = "/Users/" + "owner-name" + "/project\n"
        synthetic = fixture_repo(
            root / "synthetic", {"path.txt": synthetic_text.encode()})
        require(audit(synthetic, "HEAD") == [], "self_test_synthetic_account")

        home = "/Users/" + "realuser" + "/project/file\n"
        home_repo = fixture_repo(root / "home", {"path.txt": home.encode()})
        findings = audit(home_repo, "HEAD")
        require(any(f[0] == "private_path" for f in findings), "self_test_home")
        require(any(f[1] == "public" for f in findings), "self_test_home_scope")

        home_no_slash = "/Users/" + "realuser" + "\n"
        no_slash_repo = fixture_repo(
            root / "home-no-slash", {"path.txt": home_no_slash.encode()})
        require(any(f[0] == "private_path" for f in audit(no_slash_repo, "HEAD")),
                "self_test_home_no_slash")

        app_token = "gh" + "s_" + "C" * 36
        app_repo = fixture_repo(
            root / "app-token", {"token.txt": (app_token + "\n").encode()})
        require(any(f[0] == "secret" for f in audit(app_repo, "HEAD")),
                "self_test_app_token")

        path_secret = "gh" + "p_" + "D" * 36 + ".txt"
        path_repo = fixture_repo(
            root / "path-secret", {path_secret: b"ordinary text\n"})
        require(any(f[0] == "secret" for f in audit(path_repo, "HEAD")),
                "self_test_path_secret")

        message_leak = "/Users/" + "realuser" + "/secret\n"
        message_repo = fixture_repo(
            root / "message-leak", {"notes.txt": b"ordinary text\n"},
            message=message_leak)
        require(any(f[0] == "private_path" for f in audit(message_repo, "HEAD")),
                "self_test_message_private")

        tag_repo = fixture_repo(
            root / "tag-leak", {"notes.txt": b"ordinary text\n"},
            tag_message=message_leak)
        require(any(f[0] == "private_path" for f in audit(tag_repo, "HEAD")),
                "self_test_tag_message")

        magic = "SEGA " + "SEGASATURN"
        text_magic = fixture_repo(
            root / "text-magic", {"notes.md": ("the " + magic + " header\n").encode()})
        require(audit(text_magic, "HEAD") == [], "self_test_text_magic")

        binary_magic = fixture_repo(
            root / "binary-magic",
            {"payload.dat": b"\x00\x01" + magic.encode() + b"\x00"})
        findings = audit(binary_magic, "HEAD")
        require(any(f[0] == "protected" and f[4].startswith("magic:")
                    for f in findings), "self_test_binary_magic")

        extension = fixture_repo(root / "extension", {"disc.bin": b"plain bytes\n"})
        findings = audit(extension, "HEAD")
        require(any(f[0] == "protected" and f[4].startswith("extension:")
                    for f in findings), "self_test_extension")

        secret = "gh" + "p_" + "A" * 36
        secret_repo = fixture_repo(
            root / "secret", {"token.txt": (secret + "\n").encode()})
        report = root / "report.txt"
        code = main(["--repo", str(secret_repo), "--base", "HEAD",
                     "--report", str(report)])
        require(code == 1, "self_test_secret_exit")
        require("secrets: public=1 local=0" in report.read_text(encoding="utf-8"),
                "self_test_secret_report")

        source = Path(__file__).read_bytes()
        require(protected_hits(["audit_public_history.py"], source) == [],
                "self_test_source_protected")
        require(secret_hits(source) == [], "self_test_source_secret")
        require(private_hits(source) == [], "self_test_source_paths")
    print("audit_public_history: self-test PASS")


def main(argv=None):
    parser = argparse.ArgumentParser(allow_abbrev=False, description=__doc__)
    parser.add_argument("--repo", type=Path, default=ROOT)
    parser.add_argument("--base", default="origin/main")
    parser.add_argument("--report", type=Path)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--no-base", action="store_true")
    args = parser.parse_args(argv)
    if args.self_test:
        self_test()
        return 0
    try:
        findings = audit(args.repo, args.base, args.no_base)
    except (ValueError, OSError, UnicodeError) as error:
        print("audit_public_history: " + str(error), file=sys.stderr)
        return 1
    text = report_text(findings)
    if args.report is not None:
        write_report(args.report, text)
    print(text, end="")
    public = sum(1 for finding in findings if finding[1] == "public")
    if public:
        print("audit_public_history: FAIL public findings=%d" % public, file=sys.stderr)
        return 1
    print("audit_public_history: PASS public=0 findings=%d" % len(findings))
    return 0


if __name__ == "__main__":
    sys.exit(main())
