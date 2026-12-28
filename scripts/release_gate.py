#!/usr/bin/env python3
"""Release-gate truth for VirtuaSaturn: audit decision and exact-artifact manifest.

The gate never writes a tracked file and never calls Docker. It parses the
milestone-audit frontmatter without a YAML dependency, decides whether a
`passed` or a non-blocking `tech_debt` audit may publish, and writes or verifies
the `key=value` release manifest that bridges the owner-tested `--check`
artifact to `--publish`:

  commit, milestone, sha256, source_epoch, tarball, version

`--audit PATH [--debt-out PATH]` accepts a `passed` audit (which must carry no
debt) or a `tech_debt` audit only when every score row is full (`N/N`, `N > 0`),
the three gap lists are empty, and no debt item leads with a `W`/`WR-` label or
`critical`/`high`/`blocking`/`warning` severity and carries no private path or
URL; the parser fails closed on duplicate keys, unknown top-level keys or
sections, unknown score/gap keys, nested gap lists and any debt shape other than
`- phase:` + `items:`. Accepted debt is written verbatim under
`## Accepted tech debt`. The audit is bound to the release identity: its
`milestone:` scalar must equal the `--milestone` the caller requests, and
`--audit` requires `--milestone` so the binding cannot be skipped.
`--check-public-file PATH` refuses an internal
`Phase NN` token or a private path in an assembled public artifact (the
generated release notes after the debt and owner-record append).
`--owner-record PATH --manifest PATH` requires the untracked owner Deck record
to carry the manifest's SHA-256 as a whole 64-hex token, so a digest that only
appears inside a longer hex run is refused.
`--write-manifest` records the tarball digest, version, milestone, commit and
source epoch; `--verify-manifest` recomputes the digest, requires the exact
computed tarball name and, when supplied, the caller's milestone and version,
and requires the manifest commit to equal `HEAD` with a clean tree.
`--manifest-field PATH KEY` prints exactly one line: the value.

`--self-test` builds throwaway audits, a fixture git repository and a tarball,
and proves the accept/refuse cases, every manifest mismatch and the
`scripts/release.sh` wiring contract. It also checks that
`.github/workflows/release.yml` publishes automatically only after the
tagged-commit `ci` job succeeded, still allows a manual republish, and runs `ci`
for every created release. It requires `release-please-config.json` to keep the
release a draft, `ci` to check out the release tag, and no `publish` step to carry
`if:` or `continue-on-error`. The live files are read once; every control mutates
a fixture held here.
Every refusal is a typed code; the driver
prints `release_gate: <code>` to stderr and exits 1.
"""
import argparse
import contextlib
import hashlib
import io
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]

SCORE_KEYS = ("requirements", "phases", "integration", "flows")
GAP_KEYS = ("requirements", "integration", "flows")
# WR-01: the audit frontmatter is a closed shape. Any other top-level key or
# section is drift that could hide a blocker, so it is refused.
AUDIT_KEYS = frozenset(
    ("audited", "gaps", "milestone", "scores", "status", "tech_debt"))
MANIFEST_KEYS = ("commit", "milestone", "sha256", "source_epoch", "tarball", "version")
VERSION_RE = re.compile(r"^[0-9]+\.[0-9]+\.[0-9]+$")
MILESTONE_RE = re.compile(r"^v[0-9]+\.[0-9]+$")
# REL-11: the owner record must carry the manifest SHA-256 as a whole token. A
# plain substring match would accept the digest embedded in a longer hex run.
OWNER_DIGEST_RE = re.compile(r"(?<![0-9a-fA-F])[0-9a-f]{64}(?![0-9a-fA-F])")
# REL-06: an internal GSD phase token must never reach a public artifact.
PHASE_NUMBER_RE = re.compile(r"\b[Pp]hase[-_ ]?\d+\b")
# A blocking label must LEAD a debt item; negated/resolved prose such as
# "no Critical or Warning open" or "was resolved" is not a label.
BLOCKING_RE = re.compile(
    r"(?i)^(?:W\d+|WR-?\d+|critical|high|blocking|warning)\b")
PRIVATE_MARKERS = (
    ".planning/",
    "/Users/",
    "/home/",
    "~/",
    "C:\\Users\\",
    "file://",
)
# A URL to a local or private host is as private as a home path; a public URL
# stays acceptable so ordinary prose is not refused.
PRIVATE_URL_RE = re.compile(
    r"(?i)https?://(?:localhost|127\.0\.0\.1|0\.0\.0\.0|10\.\d+\.\d+\.\d+"
    r"|192\.168\.\d+\.\d+|172\.(?:1[6-9]|2\d|3[01])\.\d+\.\d+)")


def require(condition, code):
    if not condition:
        raise ValueError(code)


# --- audit parser -----------------------------------------------------------


def extract_frontmatter(text):
    """Return the lines between the first and a later closing `---`."""
    lines = text.splitlines()
    start = None
    for index, line in enumerate(lines):
        if line.strip():
            start = index
            break
    require(start is not None and lines[start].strip() == "---", "audit_parse_error")
    end = None
    for index in range(start + 1, len(lines)):
        if lines[index].strip() == "---":
            end = index
            break
    require(end is not None, "audit_parse_error")
    return lines[start + 1:end]


def split_top_level(lines):
    """Split frontmatter into column-0 scalars and indented section bodies.

    Fail closed on a repeated top-level key. A duplicate `status:`, `gaps:`,
    `scores:` or `tech_debt:` would otherwise let the later value mask the
    earlier one (last-wins), so an audit that declares a gap or a partial score
    could be accepted. A scalar and a same-name section (for example `gaps: {}`
    followed by a non-empty `gaps:` block) are also a duplicate key.
    """
    scalars = {}
    sections = {}
    seen = set()
    current = None
    for raw in lines:
        if not raw.strip():
            continue
        indent = len(raw) - len(raw.lstrip(" "))
        if indent == 0:
            match = re.match(r"^([A-Za-z0-9_]+):(.*)$", raw)
            require(match is not None, "audit_parse_error")
            key = match.group(1)
            require(key not in seen, "audit_parse_error")
            seen.add(key)
            rest = match.group(2).strip()
            if rest:
                scalars[key] = rest
                current = None
            else:
                current = key
                sections[key] = []
        else:
            require(current is not None, "audit_parse_error")
            sections[current].append(raw)
    return scalars, sections


def section_values(lines):
    """The `key: value` pairs at exactly two-space indent in a section.

    Fail closed on every other shape. A duplicate key is an `audit_parse_error`
    (last-wins would mask an incomplete score or a non-empty gap list), and a
    nested line under a key (ordinary YAML block-sequence style such as
    `requirements:` followed by `- REL-01`) is refused rather than recorded as
    an empty value.
    """
    values = {}
    if lines is None:
        return values
    for raw in lines:
        if not raw.strip():
            continue
        match = re.match(r"^  ([A-Za-z0-9_]+):\s*(.*)$", raw)
        require(match is not None, "audit_parse_error")
        key = match.group(1)
        require(key not in values, "audit_parse_error")
        values[key] = match.group(2).strip()
    return values


def parse_scores(lines):
    """Require exactly the four score rows and a full `N/N` (N > 0) for each."""
    values = section_values(lines)
    require(set(values) == set(SCORE_KEYS), "audit_parse_error")
    for key in SCORE_KEYS:
        require(key in values, "audit_parse_error")
        match = re.match(r"^(\d+)/(\d+)", values[key])
        require(match is not None, "audit_parse_error")
        numerator = int(match.group(1))
        denominator = int(match.group(2))
        require(numerator == denominator > 0, "audit_score_incomplete:" + key)


def parse_gaps(scalar, lines):
    """Require exactly the three gap lists to be empty; `gaps: {}` means all empty."""
    if scalar is not None and scalar.strip() == "{}":
        # `gaps: {}` is only valid as the whole section; a same-name section is
        # already refused as a duplicate top-level key, but keep the guard.
        require(not lines, "audit_parse_error")
        return
    values = section_values(lines)
    require(set(values) == set(GAP_KEYS), "audit_parse_error")
    for key in GAP_KEYS:
        require(key in values, "audit_parse_error")
        if values[key] in ("", "[]", "{}"):
            continue
        raise ValueError("audit_gap_nonempty:" + key)


def unquote(value):
    if len(value) >= 2 and value[0] == value[-1] and value[0] in ('"', "'"):
        return value[1:-1]
    return value


def parse_debt(lines):
    """Capture the `items:` strings under `tech_debt`, failing closed on drift.

    The only accepted shape is:

        tech_debt:
          - phase: <label>
            items:
              - "<debt>"

    Every line is matched against it. An unrecognized line (for example a
    `summary:` beside the phase instead of an `items:` list) is an
    `audit_parse_error`, never silently dropped, so format drift or a hand edit
    cannot hide blocking debt. An empty `tech_debt:` section is an empty list.
    """
    items = []
    if lines is None:
        return items
    state = "entry"
    for raw in lines:
        stripped = raw.strip()
        if not stripped:
            continue
        indent = len(raw) - len(raw.lstrip(" "))
        if state == "entry":
            require(indent == 2 and stripped.startswith("- phase:"),
                    "audit_parse_error")
            state = "items-key"
        elif state == "items-key":
            require(indent == 4 and stripped == "items:", "audit_parse_error")
            state = "item"
        else:
            if indent == 2 and stripped.startswith("- phase:"):
                state = "items-key"
                continue
            require(indent >= 6 and stripped.startswith("- "), "audit_parse_error")
            items.append(unquote(stripped[2:].strip()))
    require(state != "items-key", "audit_parse_error")
    return items


def parse_audit(text):
    """Return `(status, debt_items)` or raise a typed `audit_*` refusal."""
    scalars, sections = split_top_level(extract_frontmatter(text))
    # WR-01: refuse any top-level key or section outside the closed audit
    # shape, so a `blockers:` section cannot sit beside `tech_debt:` unread.
    require(set(scalars) <= AUDIT_KEYS and set(sections) <= AUDIT_KEYS,
            "audit_parse_error")
    require("status" in scalars, "audit_parse_error")
    parse_scores(sections.get("scores"))
    parse_gaps(scalars.get("gaps"), sections.get("gaps"))
    debt = parse_debt(sections.get("tech_debt"))
    return scalars["status"], debt


def audit_milestone(text):
    """Return the audit's `milestone:` scalar or raise a typed refusal.

    `parse_audit` never reads the scalar, so a `v1.11` audit could be accepted
    for a `v1.12` release. The field is required, unquoted, stripped and must
    match `MILESTONE_RE`; `require_audit_milestone` compares it to the caller's
    requested milestone.
    """
    scalars, _ = split_top_level(extract_frontmatter(text))
    require("milestone" in scalars, "audit_milestone_missing")
    value = unquote(scalars["milestone"]).strip()
    require(MILESTONE_RE.match(value) is not None, "audit_milestone_invalid")
    return value


def require_audit_milestone(text, milestone):
    """Refuse an audit whose milestone differs from the requested one."""
    require(audit_milestone(text) == milestone, "audit_milestone_mismatch")


def decide(text):
    """Return the accepted debt items, or raise a typed refusal."""
    status, debt = parse_audit(text)
    if status == "passed":
        # CR-01: a `passed` audit must carry no debt. Returning `[]` without
        # inspecting `tech_debt` would silently drop a blocking item and
        # publish it hidden, so a nonempty section is a typed refusal.
        require(not debt, "audit_debt_on_passed")
        return []
    if status != "tech_debt":
        raise ValueError("audit_status_refused:" + status)
    for index, item in enumerate(debt):
        if BLOCKING_RE.search(item):
            raise ValueError("audit_debt_blocking:%d" % index)
    for index, item in enumerate(debt):
        if (any(marker in item for marker in PRIVATE_MARKERS)
                or PRIVATE_URL_RE.search(item) is not None):
            raise ValueError("audit_debt_private:%d" % index)
    return debt


def write_debt(path, items):
    """Write the accepted-debt section (empty file when there is no debt)."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    if items:
        text = "## Accepted tech debt\n" + "".join("- %s\n" % item for item in items)
    else:
        text = ""
    path.write_text(text, encoding="utf-8")


def check_public_file(path):
    """Refuse an internal phase token or a private path in a public artifact.

    REL-06 runs over the tracked template and the named public files, but the
    generated release notes are assembled afterwards from the template plus the
    accepted debt and the owner record. Scanning the final file closes that
    gap: a `Phase NN` token or a private home path is a typed refusal.
    """
    text = Path(path).read_text(encoding="utf-8")
    require(PHASE_NUMBER_RE.search(text) is None, "public_phase_number")
    require(not any(marker in text for marker in PRIVATE_MARKERS),
            "public_private_path")


# --- manifest ---------------------------------------------------------------


def tarball_name(version):
    return "virtuasaturn-v%s-linux-x86_64.tar.gz" % version


def require_positive_int(value, code):
    try:
        number = int(value)
    except (TypeError, ValueError):
        raise ValueError(code)
    require(number > 0, code)


def git_output(repo, args):
    try:
        process = subprocess.run(
            ["git", "-C", str(repo)] + args,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=60, check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        raise ValueError("git_unavailable") from error
    require(process.returncode == 0, "git_unavailable")
    return process.stdout.decode("utf-8", "replace")


def write_manifest(path, tarball, version, milestone, commit, source_epoch):
    """Write exactly six sorted `key=value` lines for the exact artifact."""
    require(VERSION_RE.match(version) is not None, "manifest_version_invalid")
    require(MILESTONE_RE.match(milestone) is not None, "manifest_milestone_invalid")
    require_positive_int(source_epoch, "manifest_source_epoch_invalid")
    tarball_path = Path(tarball)
    digest = hashlib.sha256(tarball_path.read_bytes()).hexdigest()
    fields = {
        "commit": commit,
        "milestone": milestone,
        "sha256": digest,
        "source_epoch": str(int(source_epoch)),
        "tarball": tarball_path.name,
        "version": version,
    }
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("".join("%s=%s\n" % (key, fields[key])
                            for key in MANIFEST_KEYS), encoding="utf-8")


def read_manifest(path):
    """Parse the manifest and require exactly the six keys once each."""
    path = Path(path)
    require(path.is_file(), "manifest_missing")
    fields = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        key, separator, value = line.partition("=")
        require(separator == "=", "manifest_parse_error")
        require(key in MANIFEST_KEYS, "manifest_parse_error")
        require(key not in fields, "manifest_parse_error")
        fields[key] = value
    for key in MANIFEST_KEYS:
        require(key in fields, "manifest_key_missing:" + key)
    return fields


def verify_manifest(path, tarball, repo, milestone=None, version=None):
    """Recompute the digest and require the name, commit and clean tree to match.

    When the caller supplies the expected `version`/`milestone`, the manifest
    must record exactly those values. A mismatch is a typed refusal, so a
    `--publish` at a different identity cannot ship an artifact tested under
    another version or milestone.
    """
    fields = read_manifest(path)
    recorded_version = fields["version"]
    require(VERSION_RE.match(recorded_version) is not None,
            "manifest_version_invalid")
    if version is not None:
        require(recorded_version == version, "manifest_version_mismatch")
    require(MILESTONE_RE.match(fields["milestone"]) is not None,
            "manifest_milestone_invalid")
    if milestone is not None:
        require(fields["milestone"] == milestone, "manifest_milestone_mismatch")
    require(fields["tarball"] == tarball_name(recorded_version),
            "manifest_tarball_mismatch")
    tarball_path = Path(tarball)
    require(tarball_path.is_file(), "manifest_missing")
    require(tarball_path.name == tarball_name(recorded_version),
            "manifest_tarball_mismatch")
    digest = hashlib.sha256(tarball_path.read_bytes()).hexdigest()
    require(fields["sha256"] == digest, "manifest_digest_mismatch")
    commit = git_output(repo, ["rev-parse", "HEAD"]).strip()
    require(fields["commit"] == commit, "manifest_commit_mismatch")
    require(git_output(repo, ["status", "--porcelain"]).strip() == "",
            "manifest_tree_dirty")
    require_positive_int(fields["source_epoch"], "manifest_source_epoch_invalid")


def manifest_field(path, key):
    fields = read_manifest(path)
    require(key in fields, "manifest_key_missing:" + key)
    return fields[key]


def verify_owner_record(record, manifest):
    """The owner record must carry the exact manifest SHA-256 as a whole token.

    The record is the untracked owner Deck pass; it asserts the tested digest
    but is not itself signed. Requiring the digest as its own 64-hex token
    refuses an absent or empty record and a digest that appears only inside a
    longer hex run, which a substring `grep` would accept.
    """
    record = Path(record)
    require(record.is_file(), "owner_record_missing")
    text = record.read_text(encoding="utf-8")
    require(text.strip() != "", "owner_record_empty")
    fields = read_manifest(manifest)
    tokens = {match.group(0).lower() for match in OWNER_DIGEST_RE.finditer(text)}
    require(fields["sha256"].lower() in tokens, "owner_record_digest_mismatch")


# --- shell wiring contract --------------------------------------------------


def shell_function(text, name):
    """Return the body of a POSIX shell function `name() { ... }`."""
    lines = text.splitlines()
    start = None
    for index, line in enumerate(lines):
        if re.match(r"^\s*" + re.escape(name) + r"\(\)\s*\{", line):
            start = index
            break
    require(start is not None, "release_shell_function_missing:" + name)
    depth = 0
    body = []
    for line in lines[start:]:
        body.append(line)
        depth += line.count("{") - line.count("}")
        if depth <= 0 and len(body) > 1:
            break
    return "\n".join(body)


def check_release_shell(text):
    """Assert the two-stage release driver wires the gate and never rebuilds."""
    publish = shell_function(text, "run_publish")
    check = shell_function(text, "run_check")
    gates = shell_function(text, "run_publish_gates")
    audit = shell_function(text, "require_milestone_audit")
    require(not re.search(r"^\s*run_check(\s|$)", publish, re.MULTILINE),
            "release_shell_publish_rebuilds")
    require(re.search(r"^\s*run_publish_gates(\s|$)", publish, re.MULTILINE),
            "release_shell_publish_no_gates")
    require("--write-manifest" in check, "release_shell_check_no_manifest")
    require("sha256_of" in check, "release_shell_check_no_digest_helper")
    require("--self-test" in check, "release_shell_check_no_self_test")
    require("SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-" in check,
            "release_shell_check_no_epoch_override")
    require("PublicArtifactPrivatePaths" in check,
            "release_shell_check_no_private_scan")
    require("--verify-manifest" in gates, "release_shell_gates_no_verify")
    require(publish.count("--verify-manifest") >= 1,
            "release_shell_publish_no_reverify")
    require("--milestone" in gates, "release_shell_gates_no_milestone")
    require("--version" in gates, "release_shell_gates_no_version")
    require("--audit" in audit, "release_shell_audit_no_gate")
    require("--milestone" in audit, "release_shell_audit_no_milestone")
    # REL-14: the public-history audit always runs in full mode over the release
    # commit (`--base HEAD`) and has no diff-only mode. Test the argument, not a
    # bare `--base`: the function's own comment mentions `--base HEAD`, so a
    # bare check stays true after the argument is dropped.
    history_audit = shell_function(text, "run_audit_gate")
    require('--base "$(git' in history_audit, "release_shell_audit_no_base")
    require("--diff" not in history_audit and "--since" not in history_audit,
            "release_shell_audit_diff_mode")
    owner = shell_function(text, "require_owner_record")
    require("--owner-record" in owner, "release_shell_owner_record_no_digest")
    require("--manifest" in owner, "release_shell_owner_record_no_manifest")
    require(re.search(r"^\s*generate_notes(\s|$)", publish, re.MULTILINE),
            "release_shell_publish_no_notes")
    require("require_owner_record" in publish,
            "release_shell_publish_no_owner_record")
    notes = shell_function(text, "generate_notes")
    require("--manifest-field" in notes, "release_shell_notes_no_manifest_field")
    require("owner-deck-record.txt" in notes,
            "release_shell_notes_no_owner_record")
    require("--check-public-file" in notes,
            "release_shell_notes_no_public_check")
    require(not re.search(r"--audit", check), "release_shell_check_requires_audit")
    require(re.search(r"VERSION=\$\{VERSION:-[0-9]+\.[0-9]+\.[0-9]+\}", text),
            "missing_default:VERSION")
    require("MILESTONE=${MILESTONE:-v1.15}" in text, "missing_default:MILESTONE")
    require("milestones/${MILESTONE}-MILESTONE-AUDIT.md" in text,
            "missing_audit_parameter")
    require(text.count("(milestone ${MILESTONE})") >= 2, "missing_tag_parameter")
    require("invalid VERSION: $VERSION" in text, "missing_validation:VERSION")
    require("invalid MILESTONE: $MILESTONE" in text, "missing_validation:MILESTONE")
    require("'^[0-9]+\\.[0-9]+\\.[0-9]+$'" in text,
            "missing_validation_regex:VERSION")
    require("'^v[0-9]+\\.[0-9]+$'" in text, "missing_validation_regex:MILESTONE")
    for line in text.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if stripped == "MILESTONE=${MILESTONE:-v1.15}":
            continue
        require(re.search(r"\bv[0-9]+\.[0-9]+\b", stripped) is None,
                "hardcoded_milestone_literal:" + stripped)


# --- workflow publish condition ---------------------------------------------

UNPARSED = "release_workflow_if_unparsed"
# With no status-check call GitHub skips `ci` when `release-please` fails, even
# after it created the release.
CI_IF = "!cancelled() && needs.release-please.outputs.release_created == 'true'"
CI_REF = "ref: ${{ needs.release-please.outputs.tag_name }}"
EXPRESSION_TOKEN_RE = re.compile(
    r"\s*(&&|\|\||==|!=|!|\(|\)|'[^']*'|[A-Za-z_][A-Za-z0-9_.-]*)")
# (case, event, release_created, ci result, run cancelled, publish expected)
PUBLISH_CASES = (
    ("ci_failed", "push", "true", "failure", False, False),
    ("ci_cancelled", "push", "true", "cancelled", False, False),
    ("run_cancelled", "push", "true", "cancelled", True, False),
    ("cancelled_after_ci_success", "push", "true", "success", True, False),
    ("ci_success", "push", "true", "success", False, True),
    ("no_release", "push", "", "skipped", False, False),
    ("manual_republish", "workflow_dispatch", "", "skipped", False, True),
    ("ci_skipped", "push", "true", "skipped", False, False),
    ("manual_cancelled", "workflow_dispatch", "", "skipped", True, False),
)


def workflow_job(text, name):
    """Return the non-blank, non-comment lines of one job under `jobs:`."""
    block = None
    in_jobs = False
    for line in text.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        indent = len(line) - len(line.lstrip(" "))
        if indent <= 2:
            if block is not None:
                break
            if indent == 0:
                in_jobs = stripped == "jobs:"
            elif in_jobs and indent == 2 and stripped == name + ":":
                block = []
        elif block is not None:
            block.append(line)
    require(block is not None, "release_workflow_job_missing:" + name)
    return block


def job_condition(block):
    """Return a job's single-line `if:` expression without its `${{ }}`."""
    found = [index for index, line in enumerate(block)
             if line.startswith("    if:")]
    require(len(found) == 1, UNPARSED)
    value = block[found[0]][len("    if:"):].strip()
    # A leading `!` is a YAML tag, so it needs the `${{ }}` wrapper.
    require(value != "" and value[0] not in "|>!", UNPARSED)
    # A deeper line below would continue the value onto a second line.
    following = block[found[0] + 1:found[0] + 2]
    require(not following or not following[0].startswith("     "), UNPARSED)
    if value.startswith("${{") and value.endswith("}}"):
        value = value[3:-2].strip()
    return value


def evaluate_condition(expression, values, cancelled):
    """Evaluate a publish `if:` for one run, as GitHub would.

    The grammar is closed on purpose: `&&`, `||`, `!`, `==`, `!=`, parentheses,
    single-quoted strings, the names in `values` and the calls `always()`,
    `cancelled()` and `success()`. Anything else is refused.
    """
    tokens = []
    position = 0
    expression = expression.rstrip()
    while position < len(expression):
        match = EXPRESSION_TOKEN_RE.match(expression, position)
        require(match is not None, UNPARSED)
        tokens.append(match.group(1))
        position = match.end()
    tokens.reverse()

    succeeded = (values["github.event_name"] == "push" and not cancelled
                 and values["needs.ci.result"] == "success")
    calls = {"always": True, "cancelled": cancelled, "success": succeeded}
    used = set()

    def next_is(*expected):
        return bool(tokens) and tokens[-1] in expected

    def take(expected=None):
        require(tokens and expected in (None, tokens[-1]), UNPARSED)
        return tokens.pop()

    def either():
        value = both()
        while next_is("||"):
            take()
            right = both()
            value = bool(value) or bool(right)
        return value

    def both():
        value = comparison()
        while next_is("&&"):
            take()
            right = comparison()
            value = bool(value) and bool(right)
        return value

    def comparison():
        value = unary()
        if not next_is("==", "!="):
            return value
        operator = take()
        right = unary()
        require(isinstance(value, str) and isinstance(right, str), UNPARSED)
        # GitHub ignores case when it compares strings.
        return (value.lower() == right.lower()) == (operator == "==")

    def unary():
        if next_is("!"):
            take()
            return not unary()
        token = take()
        if token == "(":
            value = either()
            take(")")
            return value
        if token.startswith("'"):
            return token[1:-1]
        if token in calls:
            take("(")
            take(")")
            used.add(token)
            return calls[token]
        require(token in values, UNPARSED)
        return values[token]

    result = bool(either())
    require(not tokens, UNPARSED)
    # With no status-check call GitHub prepends `success() &&`.
    return result if used else succeeded and result


def check_release_config(text):
    """Require release-please to create each release as a draft."""
    package = json.loads(text).get("packages", {}).get(".", {})
    require(package.get("draft") is True, "release_config_not_draft")


def check_release_workflow(text):
    """Require `publish` to run only after a good tag build, or by hand."""
    ci = workflow_job(text, "ci")
    publish = workflow_job(text, "publish")
    expression = job_condition(publish)
    needs = [line[len("    needs:"):].strip() for line in publish
             if line.startswith("    needs:")]
    require(len(needs) == 1 and needs[0].startswith("[")
            and needs[0].endswith("]")
            and {"release-please", "ci"}
            <= {item.strip() for item in needs[0][1:-1].split(",")},
            "release_workflow_needs")
    require(job_condition(ci) == CI_IF, "release_workflow_ci_if")
    require([line.strip() for line in ci if line.strip().startswith("ref:")]
            == [CI_REF], "release_workflow_ci_ref")
    # `continue-on-error` can report a failed build to dependents as success.
    require(not any("continue-on-error" in line for line in ci),
            "release_workflow_ci_continue_on_error")
    # Either key on a step can make the release public after a failed one.
    require(not any("continue-on-error" in line for line in publish),
            "release_workflow_publish_continue_on_error")
    require(not any(re.match(r"\s{6,}(-\s+)?if:", line) for line in publish),
            "release_workflow_publish_step_if")
    for case, event, created, result, cancelled, expected in PUBLISH_CASES:
        values = {
            "github.event_name": event,
            "needs.release-please.outputs.release_created": created,
            "needs.ci.result": result,
        }
        ran = evaluate_condition(expression, values, cancelled)
        require(ran == expected, "release_workflow_publish_%s:%s"
                % ("ran" if ran else "skipped", case))


# --- self-test --------------------------------------------------------------


def expect_failure(code_prefix, function, *args):
    try:
        function(*args)
    except ValueError as error:
        require(str(error).startswith(code_prefix),
                "self_test_wrong_code:%s!=%s" % (code_prefix, error))
    else:
        raise ValueError("self_test_expected_failure:" + code_prefix)


# The controls mutate this fixture, never the live file: an unrelated workflow
# edit must not turn a control into a no-op and fail the release.
WORKFLOW_FIXTURE = """\
jobs:
  ci:
    needs: release-please
    if: ${{ !cancelled() && needs.release-please.outputs.release_created == 'true' }}
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v7
        with:
          ref: ${{ needs.release-please.outputs.tag_name }}
      - name: Build
        run: make

  publish:
    needs: [release-please, ci]
    if: ${{ !cancelled() && (github.event_name == 'workflow_dispatch' || (needs.release-please.outputs.release_created == 'true' && needs.ci.result == 'success')) }}
    runs-on: ubuntu-latest
    steps:
      - name: Publish the draft
        run: gh release edit "$TAG" --draft=false
"""


def self_test_release_workflow(workflow, config):
    """Check the live release files once, then run every control on fixtures."""
    check_release_workflow(workflow)
    check_release_config(config)
    for package in ("{}", '{"draft": false}'):
        expect_failure("release_config_not_draft", check_release_config,
                       '{"packages": {".": %s}}' % package)
    check_release_workflow(WORKFLOW_FIXTURE)
    publish_if = next(line for line in workflow_job(WORKFLOW_FIXTURE, "publish")
                      if line.startswith("    if:")) + "\n"

    def with_condition(line):
        return WORKFLOW_FIXTURE.replace(publish_if, line, 1)

    # A condition that never reads the `ci` result publishes a failed build.
    ignores_ci = with_condition(
        "    if: always() && (needs.release-please.outputs.release_created"
        " == 'true' || github.event_name == 'workflow_dispatch')\n")
    expect_failure("release_workflow_publish_ran:ci_failed",
                   check_release_workflow, ignores_ci)
    # Plausible wrong fixes: each passes every earlier case, fails its own.
    created = "needs.release-please.outputs.release_created == 'true'"
    dispatch = "github.event_name == 'workflow_dispatch'"
    built = "needs.ci.result == 'success'"
    for expression, outcome in (
        ("!cancelled() && (%s || (%s && needs.ci.result != 'failure'))"
         % (dispatch, created), "ran:ci_cancelled"),
        ("always() && (%s || (%s && %s) || (%s && cancelled()))"
         % (dispatch, created, built, created), "ran:run_cancelled"),
        # `always()` in place of `!cancelled()`.
        ("always() && (%s || (%s && %s))" % (dispatch, created, built),
         "ran:cancelled_after_ci_success"),
        ("!cancelled() && %s" % dispatch, "skipped:ci_success"),
        ("!cancelled() && (%s || (needs.ci.result != 'failure'"
         " && needs.ci.result != 'cancelled'))" % dispatch,
         "ran:no_release"),
        ("!cancelled() && %s && %s" % (created, built),
         "skipped:manual_republish"),
        ("!cancelled() && %s && (%s || %s)" % (built, dispatch, created),
         "skipped:manual_republish"),
        ("(%s || (%s && %s))" % (dispatch, created, built),
         "skipped:manual_republish"),
        ("!cancelled() && (%s || (%s && needs.ci.result != 'failure'"
         " && needs.ci.result != 'cancelled'))" % (dispatch, created),
         "ran:ci_skipped"),
        ("always() && (%s || (!cancelled() && %s && %s))"
         % (dispatch, created, built), "ran:manual_cancelled"),
    ):
        expect_failure("release_workflow_publish_" + outcome,
                       check_release_workflow,
                       with_condition("    if: ${{ %s }}\n" % expression))
    ci_if = "    if: ${{ %s }}\n" % CI_IF
    for line in (
        "    if: needs.release-please.outputs.release_created == 'true'\n",
        "    if: false\n",
    ):
        expect_failure("release_workflow_ci_if", check_release_workflow,
                       WORKFLOW_FIXTURE.replace(ci_if, line, 1))
    needs = "needs: [release-please, ci]"
    job = "    needs: release-please\n"
    step = "      - name: Build\n"
    release = "      - name: Publish the draft\n"
    for code, before, after in (
        ("release_workflow_ci_ref", CI_REF, "ref: main"),
        ("release_workflow_ci_ref", "          %s\n" % CI_REF, ""),
        ("release_workflow_publish_step_if", release,
         release + "        if: always()\n"),
        ("release_workflow_publish_step_if", release,
         "      - if: always()\n        name: Publish the draft\n"),
        ("release_workflow_publish_continue_on_error", release,
         release + "        continue-on-error: true\n"),
        ("release_workflow_needs", needs, "needs: [release-please]"),
        ("release_workflow_needs", needs, "needs: [ci]"),
        ("release_workflow_ci_continue_on_error", job,
         job + "    continue-on-error: true\n"),
        ("release_workflow_ci_continue_on_error", step,
         step + "        continue-on-error: true\n"),
        ("release_workflow_job_missing:ci", "\n  ci:\n", "\n  ci_x:\n"),
        ("release_workflow_job_missing:publish", "\n  publish:\n",
         "\n  publish_x:\n"),
    ):
        expect_failure(code, check_release_workflow,
                       WORKFLOW_FIXTURE.replace(before, after, 1))
    for lines in (
        "",
        publish_if + publish_if,
        "    if:\n",
        "    if: |\n      always()\n",
        "    if: >-\n      always()\n",
        publish_if + "      || always()\n",
        "    if: failure()\n",
        "    if: always() && github.ref == 'main'\n",
        "    if: always() always()\n",
        publish_if.replace("${{ ", "").replace(" }}", ""),
    ):
        expect_failure(UNPARSED, check_release_workflow,
                       with_condition(lines))


def fixture_git_repo(repo):
    repo.mkdir(parents=True)
    (repo / "README").write_text("fixture\n", encoding="utf-8")
    identity = ["-c", "user.name=Self Test", "-c", "user.email=self@example.invalid"]
    commands = [
        ["init", "-q"],
        ["add", "README"],
        identity + ["commit", "-q", "-m", "fixture"],
    ]
    for args in commands:
        argv = ["git", "-C", str(repo)] + args
        process = subprocess.run(argv, stdout=subprocess.PIPE,
                                 stderr=subprocess.PIPE, timeout=30, check=False)
        require(process.returncode == 0, "self_test_git_failed:" + " ".join(args))


def audit_document(status, scores=None, gaps_block=None, debt_items=None):
    scores = scores or {}
    lines = ["---", "milestone: v1.11", "status: " + status, "scores:"]
    for key in SCORE_KEYS:
        lines.append("  %s: %s" % (key, scores.get(key, "6/6")))
    if gaps_block is None:
        lines.append("gaps: {}")
    else:
        lines.append("gaps:")
        for key in GAP_KEYS:
            lines.append("  %s: %s" % (key, gaps_block.get(key, "[]")))
    if debt_items is not None:
        lines.append("tech_debt:")
        lines.append("  - phase: 50-release-gate-hardening")
        lines.append("    items:")
        for item in debt_items:
            lines.append('      - "%s"' % item)
    lines.append("---")
    return "\n".join(lines) + "\n"


def self_test():
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)

        real = (ROOT / "scripts" / "release.sh").read_text(encoding="utf-8")
        check_release_shell(real)
        rebuild = real.replace("    run_publish_gates\n",
                               "    run_publish_gates\n    run_check\n", 1)
        expect_failure("release_shell_publish_rebuilds", check_release_shell, rebuild)
        no_gates = real.replace("    run_publish_gates\n", "", 1)
        expect_failure("release_shell_publish_no_gates", check_release_shell, no_gates)
        no_manifest = real.replace("--write-manifest", "--write-manifesX", 1)
        expect_failure("release_shell_check_no_manifest", check_release_shell,
                       no_manifest)
        piped_digest = real.replace(
            'TARBALL_DIGEST=$(sha256_of "$OUT/$TARBALL")',
            "TARBALL_DIGEST=$(sha256sum \"$OUT/$TARBALL\" | awk '{print $1}')", 1)
        expect_failure("release_shell_check_no_digest_helper", check_release_shell,
                       piped_digest)
        no_self_test = real.replace("--self-test", "--self-tesX")
        expect_failure("release_shell_check_no_self_test", check_release_shell,
                       no_self_test)
        # WR-06: a revert from the overridable pinned-epoch form to a bare
        # `SOURCE_DATE_EPOCH=$(git ...)` must fail the gate self-test.
        no_epoch_override = real.replace(
            'SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$PROJECT_ROOT" '
            'log -1 --format=%ct)}',
            'SOURCE_DATE_EPOCH=$(git -C "$PROJECT_ROOT" log -1 --format=%ct)', 1)
        expect_failure("release_shell_check_no_epoch_override",
                       check_release_shell, no_epoch_override)
        no_private_scan = real.replace("PublicArtifactPrivatePaths",
                                       "PublicArtifactPrivatePathX", 1)
        expect_failure("release_shell_check_no_private_scan", check_release_shell,
                       no_private_scan)
        no_verify = real.replace("--verify-manifest", "--verify-manifesX", 1)
        expect_failure("release_shell_gates_no_verify", check_release_shell, no_verify)
        no_audit = real.replace("--audit", "--audiX", 1)
        expect_failure("release_shell_audit_no_gate", check_release_shell, no_audit)
        # REL-14: mutate the exact audit function body, never a bare string
        # replace, so the function's own `--base HEAD` comment cannot satisfy
        # the control. One mutation drops the argument; one injects a diff mode.
        audit_gate_fn = shell_function(real, "run_audit_gate")
        no_base = real.replace(
            audit_gate_fn,
            audit_gate_fn.replace(
                '--base "$(git -C "$PROJECT_ROOT" rev-parse HEAD)"', "", 1), 1)
        expect_failure("release_shell_audit_no_base", check_release_shell, no_base)
        diff_mode = real.replace(
            audit_gate_fn,
            audit_gate_fn.replace(
                '--repo "$PROJECT_ROOT"',
                '--repo "$PROJECT_ROOT" --diff "$OUT/diff.txt"', 1), 1)
        expect_failure("release_shell_audit_diff_mode", check_release_shell,
                       diff_mode)
        # REL-11: mutate the exact function bodies, never a bare string replace,
        # so a `--milestone` elsewhere in the driver cannot satisfy the control.
        audit_fn = shell_function(real, "require_milestone_audit")
        no_milestone = real.replace(
            audit_fn, audit_fn.replace('--milestone "$MILESTONE"', "", 1), 1)
        expect_failure("release_shell_audit_no_milestone", check_release_shell,
                       no_milestone)
        owner_fn = shell_function(real, "require_owner_record")
        no_owner_digest = real.replace(
            owner_fn, owner_fn.replace("--owner-record", "", 1), 1)
        expect_failure("release_shell_owner_record_no_digest", check_release_shell,
                       no_owner_digest)
        no_owner_manifest = real.replace(
            owner_fn, owner_fn.replace("--manifest", "", 1), 1)
        expect_failure("release_shell_owner_record_no_manifest", check_release_shell,
                       no_owner_manifest)
        no_notes = real.replace("    generate_notes\n", "", 1)
        expect_failure("release_shell_publish_no_notes", check_release_shell, no_notes)
        no_field = real.replace(
            shell_function(real, "generate_notes"),
            shell_function(real, "generate_notes").replace(
                "--manifest-field", "--manifest-fielX", 1), 1)
        expect_failure("release_shell_notes_no_manifest_field", check_release_shell,
                       no_field)
        publish_fn = shell_function(real, "run_publish")
        no_owner_record = real.replace(
            publish_fn, publish_fn.replace("    require_owner_record\n", "", 1), 1)
        expect_failure("release_shell_publish_no_owner_record",
                       check_release_shell, no_owner_record)
        no_owner_in_notes = real.replace(
            shell_function(real, "generate_notes"),
            shell_function(real, "generate_notes").replace(
                "owner-deck-record.txt", "owner-deck-recordX.txt"), 1)
        expect_failure("release_shell_notes_no_owner_record", check_release_shell,
                       no_owner_in_notes)
        no_public_check = real.replace(
            shell_function(real, "generate_notes"),
            shell_function(real, "generate_notes").replace(
                "--check-public-file", "--check-public-filX", 1), 1)
        expect_failure("release_shell_notes_no_public_check", check_release_shell,
                       no_public_check)
        check_audit = real.replace("run_check() {\n", "run_check() {\n    --audit\n", 1)
        expect_failure("release_shell_check_requires_audit", check_release_shell,
                       check_audit)
        no_version_default = re.sub(r"VERSION=\$\{VERSION:-[0-9]+\.[0-9]+\.[0-9]+\}",
                                    "VERSION=${VERSION:-}", real, count=1)
        expect_failure("missing_default:VERSION", check_release_shell,
                       no_version_default)
        no_milestone_default = real.replace("MILESTONE=${MILESTONE:-v1.15}",
                                            "MILESTONE=${MILESTONE:-v1.10}", 1)
        expect_failure("missing_default:MILESTONE", check_release_shell,
                       no_milestone_default)
        hardcoded = real.replace(
            "MILESTONE=${MILESTONE:-v1.15}\n",
            "MILESTONE=${MILESTONE:-v1.15}\n"
            "MILESTONE_AUDIT=\"$PROJECT_ROOT/.planning/milestones/v1.9-MILESTONE-AUDIT.md\"\n",
            1)
        expect_failure("hardcoded_milestone_literal:", check_release_shell, hardcoded)
        no_version_validation = real.replace("invalid VERSION: $VERSION",
                                             "invalid VERSIONX: $VERSION", 1)
        expect_failure("missing_validation:VERSION", check_release_shell,
                       no_version_validation)

        self_test_release_workflow(
            (ROOT / ".github" / "workflows" / "release.yml").read_text(
                encoding="utf-8"),
            (ROOT / "release-please-config.json").read_text(encoding="utf-8"))

        require(decide(audit_document("passed")) == [], "self_test_passed_refused")
        # CR-01: a `passed` audit that still carries debt is refused, never
        # silently stripped (the debt would otherwise publish hidden).
        expect_failure("audit_debt_on_passed", decide,
                       audit_document("passed", debt_items=["W2: critical blocker"]))
        accepted = audit_document("tech_debt", debt_items=["Info: a harmless note."])
        require(decide(accepted) == ["Info: a harmless note."],
                "self_test_tech_debt_refused")
        expect_failure("audit_status_refused:gaps_found", decide,
                       audit_document("gaps_found"))
        for key in GAP_KEYS:
            expect_failure("audit_gap_nonempty:" + key, decide,
                           audit_document("tech_debt", gaps_block={key: "[REL-01]"}))
        # CR-01: fail closed on every shape the parser does not fully understand.
        scores_block = (
            "scores:\n"
            "  requirements: 6/6\n  phases: 6/6\n  integration: 6/6\n  flows: 6/6\n")
        block_gaps = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n" + scores_block +
            "gaps:\n  requirements:\n    - REL-01\n"
            "  integration: []\n  flows: []\n---\n")
        expect_failure("audit_parse_error", decide, block_gaps)
        duplicate_gap = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n" + scores_block +
            "gaps:\n  requirements: [REL-01]\n  requirements: []\n"
            "  integration: []\n  flows: []\n---\n")
        expect_failure("audit_parse_error", decide, duplicate_gap)
        duplicate_score = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n"
            "scores:\n  requirements: 1/9\n  requirements: 6/6\n"
            "  phases: 6/6\n  integration: 6/6\n  flows: 6/6\n"
            "gaps: {}\n---\n")
        expect_failure("audit_parse_error", decide, duplicate_score)
        scalar_and_section = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n" + scores_block +
            "gaps: {}\ngaps:\n  requirements: [REL-01]\n"
            "  integration: []\n  flows: []\n---\n")
        expect_failure("audit_parse_error", decide, scalar_and_section)
        duplicate_status = (
            "---\nmilestone: v1.11\nstatus: passed\nstatus: tech_debt\n" +
            scores_block + "gaps: {}\n---\n")
        expect_failure("audit_parse_error", decide, duplicate_status)
        # WR-01: the score/gap key sets and the top-level shape are closed.
        extra_score = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n"
            "scores:\n  requirements: 6/6\n  phases: 6/6\n  integration: 6/6\n"
            "  flows: 6/6\n  blockers: 6/6\n"
            "gaps: {}\n---\n")
        expect_failure("audit_parse_error", decide, extra_score)
        extra_gap = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n" + scores_block +
            "gaps:\n  requirements: []\n  integration: []\n  flows: []\n"
            "  blockers: []\n---\n")
        expect_failure("audit_parse_error", decide, extra_gap)
        unknown_section = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n" + scores_block +
            "gaps: {}\nblockers:\n  - \"W2: critical\"\n---\n")
        expect_failure("audit_parse_error", decide, unknown_section)
        unknown_scalar = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n" + scores_block +
            "gaps: {}\nblockers: critical\n---\n")
        expect_failure("audit_parse_error", decide, unknown_scalar)
        expect_failure("audit_score_incomplete:integration", decide,
                       audit_document("tech_debt", scores={"integration": "10/12"}))
        for item in ("W2: something", "WR-03: something", "critical: something",
                     "high: something", "blocking: something",
                     "Warning: unresolved risk", "WARNING: unresolved risk"):
            expect_failure("audit_debt_blocking:0", decide,
                           audit_document("tech_debt", debt_items=[item]))
        # WR-02: negated/resolved prose is accepted (the archived audits' wording).
        for item in (
            "9 open Info code-review findings (no Critical or Warning open).",
            "Info: no high-severity findings remain.",
            "The blocking issue was resolved in phase 54.",
            "Info: 3 open findings, none critical.",
        ):
            require(decide(audit_document("tech_debt", debt_items=[item])) == [item],
                    "self_test_negated_debt_refused")
        expect_failure("audit_debt_private:0", decide,
                       audit_document("tech_debt",
                                      debt_items=["See .planning/notes.md"]))
        # WR-10: a home path, a Windows home path, a file URL or a private-host
        # URL is private; a public URL stays acceptable.
        for item in ("See ~/notes.md", "See C:\\Users\\owner\\notes.md",
                     "See file:///tmp/notes.md",
                     "See http://localhost:8080/notes"):
            expect_failure("audit_debt_private:0", decide,
                           audit_document("tech_debt", debt_items=[item]))
        require(decide(audit_document(
                    "tech_debt", debt_items=["Info: see https://example.org/docs"]))
                == ["Info: see https://example.org/docs"],
                "self_test_public_url_refused")
        # WR-01: a debt entry outside the `items:` shape is refused, not dropped.
        drifted_debt = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n" + scores_block +
            "gaps: {}\ntech_debt:\n  - phase: 50\n"
            "    summary: \"W2 critical blocker\"\n---\n")
        expect_failure("audit_parse_error", decide, drifted_debt)
        bare_list_debt = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n" + scores_block +
            "gaps: {}\ntech_debt:\n  - \"W2: critical blocker\"\n---\n")
        expect_failure("audit_parse_error", decide, bare_list_debt)
        empty_debt = (
            "---\nmilestone: v1.11\nstatus: tech_debt\n" + scores_block +
            "gaps: {}\ntech_debt:\n---\n")
        require(decide(empty_debt) == [], "self_test_empty_debt_refused")
        expect_failure("audit_parse_error", decide,
                       "---\nmilestone: v1.11\n---\n")

        repo = root / "repo"
        fixture_git_repo(repo)
        tarball = root / tarball_name("7.7.7")
        tarball.write_bytes(b"artifact bytes\n")
        manifest = root / "release-manifest.txt"
        commit = git_output(repo, ["rev-parse", "HEAD"]).strip()
        write_manifest(manifest, tarball, "7.7.7", "v1.11", commit, "1700000000")
        verify_manifest(manifest, tarball, repo)
        require(manifest_field(manifest, "sha256")
                == hashlib.sha256(b"artifact bytes\n").hexdigest(),
                "self_test_manifest_field")
        # The CLI contract is exactly one line: the value plus one newline.
        with contextlib.redirect_stdout(io.StringIO()) as captured:
            require(main(["--manifest-field", str(manifest), "sha256"]) == 0,
                    "self_test_manifest_field_exit")
        require(captured.getvalue()
                == hashlib.sha256(b"artifact bytes\n").hexdigest() + "\n",
                "self_test_manifest_field_single_line")

        # REL-11: the owner record must carry the exact manifest digest as a
        # whole token. The fixture manifest was written just above.
        digest = manifest_field(manifest, "sha256")
        owner_record = root / "owner-deck-record.txt"
        owner_record.write_text(
            "owner Deck pass\nsha256: " + digest + "\n", encoding="utf-8")
        verify_owner_record(owner_record, manifest)
        expect_failure("owner_record_missing", verify_owner_record,
                       root / "absent-record.txt", manifest)
        empty_record = root / "empty-record.txt"
        empty_record.write_text("  \n", encoding="utf-8")
        expect_failure("owner_record_empty", verify_owner_record,
                       empty_record, manifest)
        wrong_digest = root / "wrong-digest-record.txt"
        wrong_digest.write_text("f" * 64 + "\n", encoding="utf-8")
        expect_failure("owner_record_digest_mismatch", verify_owner_record,
                       wrong_digest, manifest)
        embedded_digest = root / "embedded-digest-record.txt"
        embedded_digest.write_text("a" * 32 + digest + "b" * 32 + "\n",
                                   encoding="utf-8")
        expect_failure("owner_record_digest_mismatch", verify_owner_record,
                       embedded_digest, manifest)
        with contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()) as captured_error:
            status = main(["--owner-record", str(owner_record)])
        require(status == 1, "self_test_owner_record_no_manifest_exit")
        require("release_gate: manifest_required" in captured_error.getvalue(),
                "self_test_owner_record_no_manifest_stderr")

        tampered = root / "tampered" / tarball_name("7.7.7")
        tampered.parent.mkdir()
        tampered.write_bytes(b"tampered\n")
        expect_failure("manifest_digest_mismatch", verify_manifest, manifest,
                       tampered, repo)

        wrong_commit = root / "wrong-commit.txt"
        write_manifest(wrong_commit, tarball, "7.7.7", "v1.11", "deadbeef",
                       "1700000000")
        expect_failure("manifest_commit_mismatch", verify_manifest, wrong_commit,
                       tarball, repo)

        dirty = repo / "dirty.txt"
        dirty.write_text("dirty\n", encoding="utf-8")
        expect_failure("manifest_tree_dirty", verify_manifest, manifest, tarball,
                       repo)
        dirty.unlink()

        missing_key = root / "missing-key.txt"
        missing_key.write_text(
            "".join(line + "\n" for line in manifest.read_text(encoding="utf-8").splitlines()
                    if not line.startswith("commit=")), encoding="utf-8")
        expect_failure("manifest_key_missing:commit", verify_manifest, missing_key,
                       tarball, repo)

        expect_failure("manifest_missing", verify_manifest, root / "absent.txt",
                       tarball, repo)

        # IN-06: a subprocess timeout is a typed `git_unavailable` refusal.
        original_run = subprocess.run

        def timed_out(*args, **kwargs):
            raise subprocess.TimeoutExpired("git", 60)

        subprocess.run = timed_out
        try:
            expect_failure("git_unavailable", git_output, repo,
                           ["rev-parse", "HEAD"])
        finally:
            subprocess.run = original_run

        # WR-03: the recorded identity must equal the caller's identity.
        expect_failure("manifest_version_mismatch", verify_manifest, manifest,
                       tarball, repo, "v1.11", "8.8.8")
        expect_failure("manifest_milestone_mismatch", verify_manifest, manifest,
                       tarball, repo, "v1.12", "7.7.7")
        verify_manifest(manifest, tarball, repo, "v1.11", "7.7.7")

        wrong_version = root / "wrong-version.txt"
        write_manifest(wrong_version, tarball, "9.9.9", "v1.11", commit,
                       "1700000000")
        expect_failure("manifest_tarball_mismatch", verify_manifest, wrong_version,
                       tarball, repo)

        expect_failure("manifest_source_epoch_invalid", write_manifest,
                       root / "bad-epoch.txt", tarball, "7.7.7", "v1.11", commit,
                       "0")
        bad_epoch_manifest = root / "bad-epoch-verify.txt"
        bad_epoch_manifest.write_text(
            manifest.read_text(encoding="utf-8").replace(
                "source_epoch=1700000000", "source_epoch=0"), encoding="utf-8")
        expect_failure("manifest_source_epoch_invalid", verify_manifest,
                       bad_epoch_manifest, tarball, repo)

        debt_out = root / "accepted-debt.txt"
        write_debt(debt_out, decide(accepted))
        require(debt_out.read_text(encoding="utf-8")
                == "## Accepted tech debt\n- Info: a harmless note.\n",
                "self_test_debt_output")
        write_debt(debt_out, decide(audit_document("passed")))
        require(debt_out.read_text(encoding="utf-8") == "",
                "self_test_debt_empty")

        cli_audit = root / "cli-audit.md"
        cli_audit.write_text(accepted, encoding="utf-8")
        cli_debt = root / "cli-debt.txt"
        with contextlib.redirect_stdout(io.StringIO()):
            require(main(["--audit", str(cli_audit), "--milestone", "v1.11",
                          "--debt-out", str(cli_debt)]) == 0,
                    "self_test_cli_audit")
        require(cli_debt.read_text(encoding="utf-8")
                == "## Accepted tech debt\n- Info: a harmless note.\n",
                "self_test_cli_debt_output")

        passed_audit = root / "passed-audit.md"
        passed_audit.write_text(audit_document("passed"), encoding="utf-8")
        passed_debt = root / "passed-debt.txt"
        with contextlib.redirect_stdout(io.StringIO()):
            require(main(["--audit", str(passed_audit), "--milestone", "v1.11",
                          "--debt-out", str(passed_debt)]) == 0,
                    "self_test_cli_passed")
        require(passed_debt.read_text(encoding="utf-8") == "",
                "self_test_cli_debt_empty")

        private_audit = root / "private-audit.md"
        private_audit.write_text(
            audit_document("tech_debt", debt_items=["See .planning/notes.md"]),
            encoding="utf-8")
        private_debt = root / "private-debt.txt"
        with contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            status = main(["--audit", str(private_audit), "--milestone", "v1.11",
                           "--debt-out", str(private_debt)])
        require(status == 1, "self_test_private_cli_exit")
        require(not private_debt.exists(), "self_test_debt_written_on_refusal")

        # REL-11: the audit's milestone binds the release identity. A correct
        # pair passes; a wrong, missing or invalid milestone is a typed refusal
        # and the CLI cannot skip the binding by omitting --milestone.
        require_audit_milestone(audit_document("passed"), "v1.11")
        expect_failure("audit_milestone_mismatch", require_audit_milestone,
                       audit_document("passed"), "v1.12")
        expect_failure("audit_milestone_missing", require_audit_milestone,
                       audit_document("passed").replace(
                           "milestone: v1.11\n", "", 1), "v1.11")
        expect_failure("audit_milestone_invalid", require_audit_milestone,
                       audit_document("passed").replace(
                           "milestone: v1.11", "milestone: 1.12", 1), "v1.12")
        unbound_audit = root / "unbound-audit.md"
        unbound_audit.write_text(audit_document("passed"), encoding="utf-8")
        with contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()) as captured_error:
            status = main(["--audit", str(unbound_audit)])
        require(status == 1, "self_test_audit_no_milestone_exit")
        require("release_gate: milestone_required" in captured_error.getvalue(),
                "self_test_audit_no_milestone_stderr")

        # WR-03: the assembled notes are scanned after the debt/owner append.
        public_notes = root / "public-notes.md"
        public_notes.write_text("# Notes\n\nSafe text.\n", encoding="utf-8")
        check_public_file(public_notes)
        phase_notes = root / "phase-notes.md"
        phase_notes.write_text(
            "# Notes\n\nAccepted in the Phase 51 verification.\n",
            encoding="utf-8")
        expect_failure("public_phase_number", check_public_file, phase_notes)
        private_notes = root / "private-notes.md"
        private_notes.write_text("See /home/" + "owner/project.\n", encoding="utf-8")
        expect_failure("public_private_path", check_public_file, private_notes)
    print("release_gate: self-test PASS")


def main(argv=None):
    parser = argparse.ArgumentParser(allow_abbrev=False, description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--audit", type=Path)
    parser.add_argument("--debt-out", type=Path)
    parser.add_argument("--write-manifest", type=Path, metavar="PATH")
    parser.add_argument("--tarball", type=Path)
    parser.add_argument("--version")
    parser.add_argument("--milestone")
    parser.add_argument("--commit")
    parser.add_argument("--source-epoch")
    parser.add_argument("--verify-manifest", type=Path, metavar="PATH")
    parser.add_argument("--repo", type=Path, default=ROOT)
    parser.add_argument("--manifest-field", nargs=2, metavar=("PATH", "KEY"))
    parser.add_argument("--owner-record", type=Path, metavar="PATH")
    parser.add_argument("--manifest", type=Path, metavar="PATH")
    parser.add_argument("--check-public-file", type=Path, metavar="PATH")
    args = parser.parse_args(argv)
    try:
        if args.self_test:
            self_test()
            return 0
        # A field capture is a strict single-line contract: print the value and
        # nothing else, so a shell `$(...)` never captures a PASS banner.
        if args.manifest_field is not None:
            path, key = args.manifest_field
            print(manifest_field(path, key))
            return 0
        checks = []
        if args.audit is not None:
            text = Path(args.audit).read_text(encoding="utf-8")
            # REL-11: an audit is only accepted when it is bound to the
            # requested milestone; the flag cannot be omitted to skip it.
            require(args.milestone is not None, "milestone_required")
            require_audit_milestone(text, args.milestone)
            items = decide(text)
            if args.debt_out is not None:
                write_debt(args.debt_out, items)
            checks.append("audit")
        if args.write_manifest is not None:
            require(args.tarball is not None, "tarball_required")
            require(args.version is not None, "version_required")
            require(args.milestone is not None, "milestone_required")
            require(args.commit is not None, "commit_required")
            require(args.source_epoch is not None, "source_epoch_required")
            write_manifest(args.write_manifest, args.tarball, args.version,
                           args.milestone, args.commit, args.source_epoch)
            checks.append("write-manifest")
        if args.verify_manifest is not None:
            require(args.tarball is not None, "tarball_required")
            verify_manifest(args.verify_manifest, args.tarball, args.repo,
                            args.milestone, args.version)
            checks.append("verify-manifest")
        if args.owner_record is not None:
            # REL-11: the owner record binds the exact manifest digest; the
            # manifest is mandatory so the binding cannot be silently skipped.
            require(args.manifest is not None, "manifest_required")
            verify_owner_record(args.owner_record, args.manifest)
            checks.append("owner-record")
        if args.check_public_file is not None:
            check_public_file(args.check_public_file)
            checks.append("check-public-file")
        require(checks, "no_checks")
        print("release_gate: PASS (%s)" % ", ".join(checks))
        return 0
    except (ValueError, OSError, UnicodeError, subprocess.SubprocessError) as error:
        print("release_gate: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
