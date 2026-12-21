#!/usr/bin/env python3
"""Read-only verifier for the VirtuaSaturn release tarball and its documentation.

The verifier never writes a tracked file and never calls Docker. It checks the
exact twelve-member tarball inventory, rejects unsafe member names, verifies the
inner `SHA256SUMS` over the eleven other members with `hashlib.sha256`, compares
the tarball `.so` digest to the pinned build artifact, maps the version across
the tarball name, the `.info` `display_version` and `src/libretro.c`
`library_version`, and validates the planned tag name (and, only after tag
creation, an existing annotated tag). Later flags gate the four documents
against `release/limits.txt`, the release-notes digest line and a real
`cmake --install` tree. The install-layout gate asserts the exact
`lib/libretro/virtuasaturn_libretro.so` and
`share/libretro/info/virtuasaturn_libretro.info` paths in a tree copied out of
the build container; it never models destinations, so a drifted CMake recipe
fails the gate.

`--self-test` builds a throwaway fixture tree and proves the happy path plus
every negative control: a missing member, a corrupted member, a wrong `.so`
digest, a missing limit line in each document, a stale `.info` version, a stale
source version, a malformed tag name, a missing tag, a lightweight tag where an
annotated tag is required, a notes placeholder, a malformed notes digest, a
notes digest that is not the tarball digest, an absolute, `..`, symlink,
hardlink, directory, device or duplicate member, a missing install-layout file
and an install-layout drift.
"""
import argparse
import gzip
import hashlib
import io
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]

MEMBERS = (
    "virtuasaturn_libretro.so",
    "virtuasaturn_libretro.info",
    "LICENSE",
    "NOTICE",
    "LICENSE-libretro",
    "demo.vsimg",
    "command-demo.vsimg",
    "dual-plane-demo.vsimg",
    "vdp1-breadth-demo.vsimg",
    "INSTALL.md",
    "docs/es-de-route.md",
    "SHA256SUMS",
)


def info_display_version(docs_root):
    """The `display_version` from the shipped `.info` at `docs_root`."""
    path = Path(docs_root) / "virtuasaturn_libretro.info"
    require(path.is_file(), "info_missing")
    for line in path.read_text(encoding="utf-8").splitlines():
        key, _, value = line.partition("=")
        if key.strip() == "display_version":
            return value.strip().strip('"')
    require(False, "info_version_missing")


def documents(version):
    """The documents gated against `release/limits.txt`.

    The hand-named release-notes file is no longer required: release-please
    owns `CHANGELOG.md` and the release body, so the honest-limits phrases are
    gated in the four shipped documents that a user actually reads. `version`
    is kept for callers and future use.
    """
    return (
        "README.md",
        "INSTALL.md",
        "virtuasaturn_libretro.info",
        "docs/libretro-core.md",
    )


HEX = frozenset("0123456789abcdef")
DIGITS = frozenset("0123456789")


def require(condition, code):
    if not condition:
        raise ValueError(code)


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def read_members(path):
    """Validate every member name and type, then read the archive.

    Pass 1 refuses an absolute name, a `..` component and every non-regular
    member (links, devices, directories) before any member content is read.
    Pass 2 reads only after every name and type has passed.
    """
    with tarfile.open(path, "r:gz") as archive:
        members = archive.getmembers()
        # Pass 1: refuse an unsafe name or non-regular member before any read.
        for member in members:
            require(member.isfile(), "unsafe_member:" + member.name)
            require(not member.name.startswith("/"), "unsafe_member:" + member.name)
            require(".." not in Path(member.name).parts, "unsafe_member:" + member.name)
        names = [member.name for member in members]
        require(len(names) == len(set(names)), "inventory_duplicate")
        require(set(names) == set(MEMBERS), "inventory_mismatch")
        # Pass 2: read only after every name and type has passed.
        contents = {}
        for member in members:
            handle = archive.extractfile(member)
            require(handle is not None, "member_unreadable:" + member.name)
            contents[member.name] = handle.read()
    return contents


def check_sums(contents):
    """Require SHA256SUMS to list exactly the eleven other members once each."""
    expected = set(MEMBERS) - {"SHA256SUMS"}
    seen = set()
    text = contents["SHA256SUMS"].decode("ascii", "replace")
    for line in text.splitlines():
        fields = line.split()
        if not fields:
            continue
        require(len(fields) == 2, "checksum_format")
        digest, name = fields
        if name.startswith("*"):
            name = name[1:]
        require(name in expected, "checksum_extra:" + name)
        require(name not in seen, "checksum_duplicate:" + name)
        seen.add(name)
        require(len(digest) == 64 and all(c in HEX for c in digest),
                "checksum_format:" + name)
        require(sha256(contents[name]) == digest, "checksum_mismatch:" + name)
    missing = expected - seen
    require(not missing, "checksum_missing:" + ",".join(sorted(missing)))


def check_build_so(contents, build_path):
    """Require the tarball `.so` digest to equal the extracted build artifact."""
    build = Path(build_path).read_bytes()
    require(sha256(contents["virtuasaturn_libretro.so"]) == sha256(build),
            "build_so_mismatch")


def version_parts(version):
    parts = version.split(".")
    require(len(parts) == 3 and all(part and all(c in DIGITS for c in part)
                                    for part in parts),
            "version_format:" + version)
    return parts


def check_tarball_name(tarball_path, version):
    require(Path(tarball_path).name == "virtuasaturn-v%s-linux-x86_64.tar.gz" % version,
            "tarball_name_mismatch")


def check_version(contents, version, source_root):
    """Require the version in the tarball name, `.info`, source and shipped docs."""
    version_parts(version)
    info = contents["virtuasaturn_libretro.info"].decode("utf-8", "replace")
    require('display_version = "%s"' % version in info, "info_version_mismatch")
    source_path = Path(source_root) / "src" / "libretro.c"
    require(source_path.is_file(), "source_missing")
    source = source_path.read_text(encoding="utf-8")
    require('info->library_version = "%s";' % version in source,
            "source_version_mismatch")
    install = contents["INSTALL.md"].decode("utf-8", "replace")
    readme_path = Path(source_root) / "README.md"
    require(readme_path.is_file(), "document_missing:README.md")
    readme = readme_path.read_text(encoding="utf-8")
    core_path = Path(source_root) / "docs" / "libretro-core.md"
    require(core_path.is_file(), "document_missing:docs/libretro-core.md")
    core_doc = core_path.read_text(encoding="utf-8")
    tag = "v" + version
    require(tag in install, "install_version_mismatch")
    require(tag in readme, "readme_version_mismatch")
    require(tag in core_doc, "core_doc_version_mismatch")
    tarball = "virtuasaturn-v%s-linux-x86_64.tar.gz" % version
    # The docs may name the exact tarball or point at the version-independent
    # releases page; either proves the shipped artifact is documented.
    releases_url = "github.com/szTheory/virtuasaturn/releases"
    require(tarball in install or releases_url in install,
            "install_tarball_name_mismatch")
    require(tarball in readme or releases_url in readme,
            "readme_tarball_name_mismatch")


def check_tag_format(tag, version):
    """Validate the planned tag name only; the tag need not exist yet."""
    expected = "v" + version
    require(tag == expected, "tag_format_mismatch:" + tag)
    parts = tag[1:].split(".")
    require(tag.startswith("v") and len(parts) == 3
            and all(part and all(c in DIGITS for c in part) for part in parts),
            "tag_format_mismatch:" + tag)


def tag_kind(repo, tag):
    try:
        process = subprocess.run(
            ["git", "-C", str(repo), "cat-file", "-t", tag],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30, check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        raise ValueError("git_unavailable") from error
    if process.returncode != 0:
        return None
    return process.stdout.decode("utf-8", "replace").strip()


def check_require_tag(repo, version):
    """Require an existing annotated tag `v<version>`; a lightweight tag fails."""
    tag = "v" + version
    kind = tag_kind(repo, tag)
    require(kind is not None, "tag_missing:" + tag)
    require(kind == "tag", "tag_not_annotated:" + tag)


def check_docs(docs_root, version):
    """Require every canonical limit phrase in each of the four documents."""
    root = Path(docs_root)
    limits_path = root / "release" / "limits.txt"
    require(limits_path.is_file(), "limits_missing")
    phrases = [line.strip() for line in
               limits_path.read_text(encoding="utf-8").splitlines() if line.strip()]
    require(phrases, "limits_empty")
    names = documents(version)
    for name in names:
        path = root / name
        require(path.is_file(), "document_missing:" + name)
        text = path.read_text(encoding="utf-8")
        for phrase in phrases:
            require(phrase in text, "limit_missing:%s:%s" % (name, phrase))
    return len(phrases), len(names)


def check_notes(path, tarball=None):
    """Require a 64-lowercase-hex tarball digest and no remaining placeholder.

    When `tarball` is supplied the digest must equal the SHA-256 of its bytes;
    a standalone `--notes` check (no tarball) stays format-only.
    """
    path = Path(path)
    require(path.is_file(), "notes_missing")
    text = path.read_text(encoding="utf-8")
    require("{{TARBALL_SHA256}}" not in text, "notes_placeholder")
    prefix = "SHA-256 (tarball): "
    digest = None
    for line in text.splitlines():
        candidate = line.strip()
        if candidate.startswith(("- ", "* ")):
            candidate = candidate[2:].lstrip()
        if candidate.startswith(prefix):
            digest = candidate[len(prefix):].strip()
            break
    require(digest is not None, "notes_digest_missing")
    require(len(digest) == 64 and all(c in HEX for c in digest),
            "notes_digest_malformed")
    if tarball is not None:
        require(digest == sha256(Path(tarball).read_bytes()),
                "notes_digest_mismatch")


def stage_install_tree(contents, prefix):
    """Write the two expected files at the exact install paths under `prefix`.

    The self-test uses this to stage a prefix shaped like a real
    `cmake --install` tree; the production path never writes the tree, it
    asserts one copied out of the build container.
    """
    prefix = Path(prefix)
    core = prefix / "lib" / "libretro" / "virtuasaturn_libretro.so"
    info = prefix / "share" / "libretro" / "info" / "virtuasaturn_libretro.info"
    core.parent.mkdir(parents=True, exist_ok=True)
    info.parent.mkdir(parents=True, exist_ok=True)
    core.write_bytes(contents["virtuasaturn_libretro.so"])
    info.write_bytes(contents["virtuasaturn_libretro.info"])


def check_install_layout(prefix, contents=None):
    """Require the exact two installed paths, matching bytes when given."""
    prefix = Path(prefix)
    core = prefix / "lib" / "libretro" / "virtuasaturn_libretro.so"
    info = prefix / "share" / "libretro" / "info" / "virtuasaturn_libretro.info"
    require(core.is_file(), "install_layout_missing:" + core.as_posix())
    require(info.is_file(), "install_layout_missing:" + info.as_posix())
    if contents is not None:
        require(core.read_bytes() == contents["virtuasaturn_libretro.so"],
                "install_layout_drift:" + core.as_posix())
        require(info.read_bytes() == contents["virtuasaturn_libretro.info"],
                "install_layout_drift:" + info.as_posix())


def check_install_layout_requires(prefix, contents):
    """`--install-layout` asserts installed bytes, so it requires a tarball."""
    require(contents is not None, "tarball_required")
    check_install_layout(prefix, contents)


def fixture_members():
    members = {
        "virtuasaturn_libretro.so": b"\x7fELF fake libretro core\n",
        "virtuasaturn_libretro.info":
            b'display_name = "VirtuaSaturn (direct-load)"\ndisplay_version = "0.1.0"\n',
        "LICENSE": b"Apache License 2.0\n",
        "NOTICE": b"Notice\n",
        "LICENSE-libretro": b"MIT License\n",
        "demo.vsimg": b"\x00\x01\x02 authored demo\n",
        "command-demo.vsimg": b"\x00\x02 authored command demo\n",
        "dual-plane-demo.vsimg": b"\x00\x03 authored dual-plane demo\n",
        "vdp1-breadth-demo.vsimg": b"\x00\x04 authored vdp1-breadth demo\n",
        "INSTALL.md": (b"Install v0.1.0\n"
                       b"virtuasaturn-v0.1.0-linux-x86_64.tar.gz\n"),
        "docs/es-de-route.md": b"# ES-DE route v0.1.0\n",
    }
    members["SHA256SUMS"] = fixture_sums(members).encode("ascii")
    return members


def fixture_sums(members):
    lines = []
    for name in MEMBERS:
        if name == "SHA256SUMS":
            continue
        lines.append("%s  %s" % (sha256(members[name]), name))
    return "\n".join(lines) + "\n"


def write_tarball(path, members):
    """Write a deterministic gzip tar containing the given member bytes."""
    with tempfile.TemporaryDirectory() as staging_name:
        staging = Path(staging_name)
        for name, data in members.items():
            target = staging / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        with open(path, "wb") as raw:
            with gzip.GzipFile(fileobj=raw, mode="wb", mtime=0) as compressed:
                with tarfile.open(fileobj=compressed, mode="w") as archive:
                    for name in MEMBERS:
                        if name not in members:
                            continue
                        info = archive.gettarinfo(str(staging / name), arcname=name)
                        info.mtime = 0
                        info.uid = 0
                        info.gid = 0
                        info.uname = ""
                        info.gname = ""
                        with open(staging / name, "rb") as handle:
                            archive.addfile(info, handle)


def crafted_entries(members):
    """Explicit regular TarInfo entries for every tarball member present."""
    return [{"name": name, "kind": tarfile.REGTYPE, "data": data}
            for name, data in members.items() if name in MEMBERS]


def write_crafted_tarball(path, entries):
    """Write a deterministic tar of explicit TarInfo entries.

    Unlike `write_tarball`, this writes each member's type and name verbatim so
    the self-test can plant symlinks, hardlinks, directories, devices, absolute
    names, `..` components and duplicate names.
    """
    with open(path, "wb") as raw:
        with gzip.GzipFile(fileobj=raw, mode="wb", mtime=0) as compressed:
            with tarfile.open(fileobj=compressed, mode="w") as archive:
                for entry in entries:
                    info = tarfile.TarInfo(entry["name"])
                    info.type = entry.get("kind", tarfile.REGTYPE)
                    info.mtime = 0
                    info.uid = 0
                    info.gid = 0
                    info.uname = ""
                    info.gname = ""
                    if "linkname" in entry:
                        info.linkname = entry["linkname"]
                    if info.type == tarfile.REGTYPE:
                        data = entry.get("data", b"")
                        info.size = len(data)
                        archive.addfile(info, io.BytesIO(data))
                    else:
                        info.size = 0
                        archive.addfile(info)


def expect_failure(code_prefix, function, *args):
    try:
        function(*args)
    except ValueError as error:
        require(str(error).startswith(code_prefix),
                "self_test_wrong_code:%s!=%s" % (code_prefix, error))
    else:
        raise ValueError("self_test_expected_failure:" + code_prefix)


def expect_failure_detail(code_prefix, needle, function, *args):
    """Like expect_failure, but the message must also name `needle`.

    The install-layout drift code is shared by the `.so` and `.info` branches,
    so the path in the message is what proves the intended branch ran.
    """
    try:
        function(*args)
    except ValueError as error:
        require(str(error).startswith(code_prefix),
                "self_test_wrong_code:%s!=%s" % (code_prefix, error))
        require(needle in str(error),
                "self_test_wrong_detail:%s!=%s" % (needle, error))
    else:
        raise ValueError("self_test_expected_failure:" + code_prefix)


def fixture_git_repo(repo):
    repo.mkdir(parents=True)
    (repo / "README").write_text("fixture\n", encoding="utf-8")
    identity = ["-c", "user.name=Self Test", "-c", "user.email=self@example.invalid"]
    commands = [
        ["init", "-q"],
        ["add", "README"],
        identity + ["commit", "-q", "-m", "fixture"],
        identity + ["tag", "-a", "v0.1.0", "-m", "annotated"],
        ["tag", "v0.1.1"],
    ]
    for args in commands:
        argv = ["git", "-C", str(repo)]
        argv.extend(args)
        process = subprocess.run(argv, stdout=subprocess.PIPE,
                                 stderr=subprocess.PIPE, timeout=30, check=False)
        require(process.returncode == 0, "self_test_git_failed:" + " ".join(args))


def self_test():
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        source = root / "src" / "libretro.c"
        source.parent.mkdir(parents=True)
        source.write_text('info->library_version = "0.1.0";\n', encoding="utf-8")

        limits = "Limit one\nLimit two\nLimit three\n"
        version_text = ("v0.1.0\n"
                        "virtuasaturn-v0.1.0-linux-x86_64.tar.gz\n")
        (root / "release").mkdir()
        (root / "release" / "limits.txt").write_text(limits, encoding="utf-8")
        for name in documents("0.1.0"):
            path = root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(version_text + limits, encoding="utf-8")

        notes = root / "notes.md"
        notes.write_text("SHA-256 (tarball): %s\n" % ("a" * 64), encoding="utf-8")
        check_notes(notes)
        notes.write_text("- SHA-256 (tarball): %s\n" % ("b" * 64),
                         encoding="utf-8")
        check_notes(notes)
        notes.write_text("SHA-256 (tarball): %s\n" % ("a" * 64), encoding="utf-8")

        members = fixture_members()
        tarball = root / "virtuasaturn-v0.1.0-linux-x86_64.tar.gz"
        write_tarball(tarball, members)
        contents = read_members(tarball)
        check_sums(contents)
        check_tarball_name(tarball, "0.1.0")
        check_version(contents, "0.1.0", root)
        check_tag_format("v0.1.0", "0.1.0")
        check_docs(root, "0.1.0")
        check_notes(notes)

        # 46 IN-04: a well-formed digest that is not the tarball digest fails
        # when the tarball is supplied; a notes-only check stays format-only.
        notes.write_text("SHA-256 (tarball): %s\n" % ("c" * 64), encoding="utf-8")
        expect_failure("notes_digest_mismatch", check_notes, notes, tarball)
        notes.write_text("SHA-256 (tarball): %s\n"
                         % sha256(tarball.read_bytes()), encoding="utf-8")
        check_notes(notes, tarball)
        check_notes(notes)

        build = root / "build" / "virtuasaturn_libretro.so"
        build.parent.mkdir()
        build.write_bytes(members["virtuasaturn_libretro.so"])
        check_build_so(contents, build)

        prefix = root / "prefix"
        stage_install_tree(contents, prefix)
        check_install_layout(prefix, contents)

        drift = root / "drift-prefix"
        stage_install_tree(contents, drift)
        (drift / "lib" / "libretro" / "virtuasaturn_libretro.so").write_bytes(
            b"\x7fELF drifted core\n")
        expect_failure("install_layout_drift:", check_install_layout, drift,
                       contents)

        info_drift = root / "info-drift-prefix"
        stage_install_tree(contents, info_drift)
        (info_drift / "share" / "libretro" / "info"
         / "virtuasaturn_libretro.info").write_bytes(b"drifted info\n")
        expect_failure_detail("install_layout_drift:",
                              "virtuasaturn_libretro.info",
                              check_install_layout, info_drift, contents)

        expect_failure("tarball_required", check_install_layout_requires,
                       prefix, None)

        repo = root / "repo"
        fixture_git_repo(repo)
        check_require_tag(repo, "0.1.0")

        missing = dict(members)
        del missing["demo.vsimg"]
        missing_tar = root / "missing.tar.gz"
        write_tarball(missing_tar, missing)
        expect_failure("inventory_mismatch", read_members, missing_tar)

        missing_command = dict(members)
        del missing_command["command-demo.vsimg"]
        missing_command_tar = root / "missing-command.tar.gz"
        write_tarball(missing_command_tar, missing_command)
        expect_failure("inventory_mismatch", read_members, missing_command_tar)

        missing_dual_plane = dict(members)
        del missing_dual_plane["dual-plane-demo.vsimg"]
        missing_dual_plane_tar = root / "missing-dual-plane.tar.gz"
        write_tarball(missing_dual_plane_tar, missing_dual_plane)
        expect_failure("inventory_mismatch", read_members, missing_dual_plane_tar)

        missing_vdp1_breadth = dict(members)
        del missing_vdp1_breadth["vdp1-breadth-demo.vsimg"]
        missing_vdp1_breadth_tar = root / "missing-vdp1-breadth.tar.gz"
        write_tarball(missing_vdp1_breadth_tar, missing_vdp1_breadth)
        expect_failure("inventory_mismatch", read_members,
                       missing_vdp1_breadth_tar)

        corrupt = dict(members)
        corrupt["LICENSE"] = b"tampered license\n"
        corrupt_tar = root / "corrupt.tar.gz"
        write_tarball(corrupt_tar, corrupt)
        expect_failure("checksum_mismatch:LICENSE", check_sums,
                       read_members(corrupt_tar))

        replaced = dict(members)
        replaced["virtuasaturn_libretro.so"] = b"\x7fELF different core\n"
        replaced["SHA256SUMS"] = fixture_sums(replaced).encode("ascii")
        replaced_tar = root / "replaced.tar.gz"
        write_tarball(replaced_tar, replaced)
        replaced_contents = read_members(replaced_tar)
        check_sums(replaced_contents)
        expect_failure("build_so_mismatch", check_build_so, replaced_contents, build)

        for name in documents("0.1.0"):
            path = root / name
            original = path.read_text(encoding="utf-8")
            path.write_text(original.replace("Limit two\n", ""), encoding="utf-8")
            expect_failure("limit_missing:" + name, check_docs, root, "0.1.0")
            path.write_text(original, encoding="utf-8")

        readme = root / "README.md"
        original_readme = readme.read_text(encoding="utf-8")
        readme.write_text(original_readme.replace("v0.1.0", "v9.9.9"),
                          encoding="utf-8")
        expect_failure("readme_version_mismatch", check_version, contents,
                       "0.1.0", root)
        readme.write_text(original_readme, encoding="utf-8")
        readme.unlink()
        expect_failure("document_missing:README.md", check_docs, root, "0.2.0")
        readme.write_text(original_readme, encoding="utf-8")

        stale = dict(members)
        stale["virtuasaturn_libretro.info"] = b'display_version = "0.0.9"\n'
        stale["SHA256SUMS"] = fixture_sums(stale).encode("ascii")
        stale_tar = root / "stale.tar.gz"
        write_tarball(stale_tar, stale)
        expect_failure("info_version_mismatch", check_version,
                       read_members(stale_tar), "0.1.0", root)

        bad_source = root / "bad-source" / "src" / "libretro.c"
        bad_source.parent.mkdir(parents=True)
        bad_source.write_text('info->library_version = "0.0.9";\n', encoding="utf-8")
        expect_failure("source_version_mismatch", check_version, contents, "0.1.0",
                       root / "bad-source")

        expect_failure("tag_format_mismatch:", check_tag_format, "release-0.1.0",
                       "0.1.0")
        expect_failure("tag_missing:", check_require_tag, repo, "0.1.2")
        expect_failure("tag_not_annotated:", check_require_tag, repo, "0.1.1")

        # IN-06: a subprocess timeout is a typed `git_unavailable` refusal.
        original_run = subprocess.run

        def timed_out(*args, **kwargs):
            raise subprocess.TimeoutExpired("git", 30)

        subprocess.run = timed_out
        try:
            expect_failure("git_unavailable", tag_kind, repo, "v0.1.0")
        finally:
            subprocess.run = original_run

        notes.write_text("SHA-256 (tarball): {{TARBALL_SHA256}}\n", encoding="utf-8")
        expect_failure("notes_placeholder", check_notes, notes)
        notes.write_text("SHA-256 (tarball): abc\n", encoding="utf-8")
        expect_failure("notes_digest_malformed", check_notes, notes)

        partial = root / "partial-prefix"
        (partial / "lib" / "libretro").mkdir(parents=True)
        (partial / "lib" / "libretro" / "virtuasaturn_libretro.so").write_bytes(
            members["virtuasaturn_libretro.so"])
        expect_failure("install_layout_missing:", check_install_layout, partial)

        crafted = root / "crafted"
        crafted.mkdir()

        absolute = crafted_entries(members)
        absolute.append({"name": "/etc/passwd", "kind": tarfile.REGTYPE,
                         "data": b"root\n"})
        absolute_tar = crafted / "absolute.tar.gz"
        write_crafted_tarball(absolute_tar, absolute)
        expect_failure("unsafe_member:/etc/passwd", read_members, absolute_tar)

        dotdot = crafted_entries(members)
        dotdot.append({"name": "../escape", "kind": tarfile.REGTYPE,
                       "data": b"escape\n"})
        dotdot_tar = crafted / "dotdot.tar.gz"
        write_crafted_tarball(dotdot_tar, dotdot)
        expect_failure("unsafe_member:../escape", read_members, dotdot_tar)

        def license_as(kind, linkname=None):
            entries = crafted_entries(members)
            for entry in entries:
                if entry["name"] == "LICENSE":
                    entry["kind"] = kind
                    entry.pop("data", None)
                    if linkname is not None:
                        entry["linkname"] = linkname
            return entries

        symlink_tar = crafted / "license-symlink.tar.gz"
        write_crafted_tarball(symlink_tar, license_as(tarfile.SYMTYPE, "NOTICE"))
        expect_failure("unsafe_member:LICENSE", read_members, symlink_tar)

        hardlink_tar = crafted / "license-hardlink.tar.gz"
        write_crafted_tarball(hardlink_tar, license_as(tarfile.LNKTYPE, "NOTICE"))
        expect_failure("unsafe_member:LICENSE", read_members, hardlink_tar)

        directory_tar = crafted / "license-directory.tar.gz"
        write_crafted_tarball(directory_tar, license_as(tarfile.DIRTYPE))
        expect_failure("unsafe_member:LICENSE", read_members, directory_tar)

        device_tar = crafted / "license-device.tar.gz"
        write_crafted_tarball(device_tar, license_as(tarfile.CHRTYPE))
        expect_failure("unsafe_member:LICENSE", read_members, device_tar)

        duplicate = crafted_entries(members)
        duplicate.append({"name": "LICENSE", "kind": tarfile.REGTYPE,
                          "data": b"Apache License 2.0\n"})
        duplicate_tar = crafted / "duplicate.tar.gz"
        write_crafted_tarball(duplicate_tar, duplicate)
        expect_failure("inventory_duplicate", read_members, duplicate_tar)

        # Ordering control: every member must be validated before ANY is read.
        # A per-member validate-then-read implementation reads the first safe
        # member before it reaches the unsafe one, so the patched reader raises
        # and the self-test fails loudly instead of accepting that shape.
        ordering = crafted_entries(members)
        ordering.append({"name": "/etc/passwd", "kind": tarfile.REGTYPE,
                         "data": b"root\n"})
        ordering_tar = crafted / "ordering.tar.gz"
        write_crafted_tarball(ordering_tar, ordering)
        original_extractfile = tarfile.TarFile.extractfile

        def refuse_extractfile(self, member, *args, **kwargs):
            raise AssertionError("read_members read a member before validating all")

        tarfile.TarFile.extractfile = refuse_extractfile
        try:
            expect_failure("unsafe_member:/etc/passwd", read_members, ordering_tar)
        finally:
            tarfile.TarFile.extractfile = original_extractfile

        # WR-11: standalone --docs-only on a missing/unreadable docs root is a
        # typed `info_missing` refusal (exit 1), never an uncaught traceback.
        missing_root = root / "no-such-docs-root"
        try:
            missing_rc = main(["--docs-only", "--docs-root", str(missing_root)])
        except Exception as error:  # noqa: BLE001 - the test asserts no raise
            raise ValueError("self_test_info_missing_raised:" + type(error).__name__)
        require(missing_rc == 1, "self_test_info_missing_exit")
    print("verify_release: self-test PASS")


def main(argv=None):
    parser = argparse.ArgumentParser(allow_abbrev=False, description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--tarball", type=Path)
    parser.add_argument("--build-so", type=Path)
    parser.add_argument("--version")
    parser.add_argument("--tag-format")
    parser.add_argument("--require-tag", action="store_true")
    parser.add_argument("--repo", type=Path, default=ROOT)
    parser.add_argument("--docs-only", action="store_true")
    parser.add_argument("--docs-root", type=Path, default=ROOT)
    parser.add_argument("--notes", type=Path)
    parser.add_argument("--install-layout", type=Path,
                        help="assert a real `cmake --install` tree under this "
                             "prefix at the exact two libretro paths; does not "
                             "model destinations")
    args = parser.parse_args(argv)
    if args.self_test:
        self_test()
        return 0
    # Standalone `--docs-only` (the quick docs gate) has no tarball to read the
    # version from, so take the shipped `.info` display_version as the expected
    # value for the notes filename. A stale `.info` is still caught by the
    # tarball/version check when a tarball is supplied. The read stays inside the
    # try so a missing/unreadable `.info` is a typed `info_missing` refusal,
    # never an uncaught traceback.
    docs_version = args.version
    try:
        if args.docs_only and args.version is None:
            try:
                docs_version = info_display_version(args.docs_root)
            except (ValueError, OSError, UnicodeError) as error:
                require(False, "info_missing:%s" % error)
        checks = []
        contents = None
        if args.tarball is not None:
            contents = read_members(args.tarball)
            check_sums(contents)
            checks.append("tarball")
        if args.build_so is not None:
            require(contents is not None, "tarball_required")
            check_build_so(contents, args.build_so)
            checks.append("build-so")
        if args.version is not None:
            if contents is not None:
                check_tarball_name(args.tarball, args.version)
                check_version(contents, args.version, args.docs_root)
                checks.append("version")
            elif not args.docs_only:
                require(False, "tarball_required")
        if args.tag_format is not None:
            require(args.version is not None, "version_required")
            check_tag_format(args.tag_format, args.version)
            checks.append("tag-format")
        if args.require_tag:
            require(args.version is not None, "version_required")
            check_require_tag(args.repo, args.version)
            checks.append("require-tag")
        if args.docs_only:
            require(docs_version is not None, "version_required")
            check_docs(args.docs_root, docs_version)
            checks.append("docs")
        if args.notes is not None:
            check_notes(args.notes, args.tarball)
            checks.append("notes")
        if args.install_layout is not None:
            check_install_layout_requires(args.install_layout, contents)
            checks.append("install-layout")
        require(checks, "no_checks")
        print("verify_release: PASS (%s)" % ", ".join(checks))
        return 0
    except (ValueError, OSError, UnicodeError, subprocess.SubprocessError,
            tarfile.TarError) as error:
        print("verify_release: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
