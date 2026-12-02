#!/usr/bin/env python3
"""Pure source-scan guard for new standalone tools. It starts no process.

Usage: launch_guard_scan.py [--self-test] FILE...

Each FILE must be a regular file under the repository root (resolved, no symlink
leaving the root) of at most 1 MiB. Python files are parsed with ast and never
imported or run; C files are scanned as text. A violation prints
`launch_guard_scan: <code> <file>:<line>` and exits 1.

Codes: launch_call, launch_shell, launch_argv, launch_token, launch_c_call.
A hit is resolved by rewording or restructuring the scanned tool, never by
editing the banned lists below in the same change.
"""
import ast
import os
import re
import sys

sys.dont_write_bytecode = True

ROOT = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
MAX_BYTES = 1024 * 1024

BANNED_OS_CALLS = frozenset({"system", "popen", "execl", "execle", "execlp", "execlpe", "execv",
                             "execve", "execvp", "execvpe", "spawnl", "spawnle", "spawnlp",
                             "spawnlpe", "spawnv", "spawnve", "spawnvp", "spawnvpe"})
LAUNCH_FUNCTIONS = frozenset({"run", "Popen", "call", "check_call", "check_output", "collect",
                              "run_bounded"})
BANNED_TOKENS = ("ctest", "check.sh", "--native", "appkit")
BANNED_C_CALLS = ("system", "popen", "fork", "vfork", "execl", "execle", "execlp", "execv",
                  "execve", "execvp", "execvpe", "fexecve", "posix_spawn", "posix_spawnp", "dlopen")
C_CALL_RE = re.compile(r"(?<![A-Za-z0-9_])(" + "|".join(BANNED_C_CALLS) + r")\s*\(")


def docstring_nodes(tree):
    found = set()
    for node in ast.walk(tree):
        if isinstance(node, (ast.Module, ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)):
            body = node.body
            if body and isinstance(body[0], ast.Expr) and isinstance(body[0].value, ast.Constant) \
                    and isinstance(body[0].value.value, str):
                found.add(id(body[0].value))
    return found


def call_name(func):
    if isinstance(func, ast.Attribute):
        base = func.value.id if isinstance(func.value, ast.Name) else None
        return base, func.attr
    if isinstance(func, ast.Name):
        return None, func.id
    return None, None


def string_building(node):
    if isinstance(node, ast.Constant) and isinstance(node.value, str):
        return True
    if isinstance(node, (ast.JoinedStr, ast.BinOp)):
        return True
    if isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute) \
            and node.func.attr in ("format", "join"):
        return True
    return False


def scan_python(text, name):
    tree = ast.parse(text, filename=name)
    docs = docstring_nodes(tree)
    hits = []
    for node in ast.walk(tree):
        if isinstance(node, ast.Call):
            base, attr = call_name(node.func)
            if (base in ("os", "pty") and (attr in BANNED_OS_CALLS or (base == "pty" and attr == "spawn"))) \
                    or (base is None and attr in BANNED_OS_CALLS):
                hits.append(("launch_call", node.lineno))
            for keyword in node.keywords:
                if keyword.arg == "shell" and not (isinstance(keyword.value, ast.Constant)
                                                   and keyword.value.value is False):
                    hits.append(("launch_shell", node.lineno))
            if attr in LAUNCH_FUNCTIONS:
                first = node.args[0] if node.args else None
                if first is None:
                    for keyword in node.keywords:
                        if keyword.arg == "args":
                            first = keyword.value
                if first is not None and string_building(first):
                    hits.append(("launch_argv", node.lineno))
        elif isinstance(node, ast.Constant) and isinstance(node.value, str) and id(node) not in docs:
            value = node.value
            if any(token in value for token in BANNED_TOKENS) or value == "open" \
                    or value.startswith("open "):
                hits.append(("launch_token", node.lineno))
    return hits


def strip_c(text):
    """Blank comments and string or character literal contents, keeping line structure."""
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        pair = text[i:i + 2]
        if pair == "/*":
            end = text.find("*/", i + 2)
            end = n if end < 0 else end + 2
            out.append("".join("\n" if ch == "\n" else " " for ch in text[i:end]))
            i = end
        elif pair == "//":
            end = text.find("\n", i)
            end = n if end < 0 else end
            out.append(" " * (end - i))
            i = end
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            out.append(c + "".join("\n" if ch == "\n" else " " for ch in text[i + 1:j - 1]) + c)
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def scan_c(text):
    hits = []
    for number, line in enumerate(strip_c(text).split("\n"), 1):
        if C_CALL_RE.search(line):
            hits.append(("launch_c_call", number))
    return hits


def scan_text(text, name, is_c):
    return scan_c(text) if is_c else scan_python(text, name)


def check_path(path):
    resolved = os.path.realpath(path)
    if os.path.commonpath([ROOT, resolved]) != ROOT:
        return None, "outside_root"
    if os.path.islink(path) and os.path.commonpath([ROOT, resolved]) != ROOT:
        return None, "symlink"
    if not os.path.isfile(resolved):
        return None, "not_regular_file"
    if os.path.getsize(resolved) > MAX_BYTES:
        return None, "too_large"
    return resolved, None


SELF_TEST_CASES = (
    ("launch_call", "import os\nos.system('x')\n", False),
    ("launch_call", "import os\nos.execv(a, b)\n", False),
    ("launch_call", "import pty\npty.spawn(a)\n", False),
    ("launch_shell", "import subprocess\nsubprocess.Popen(argv, shell=True)\n", False),
    ("launch_argv", "import subprocess\nsubprocess.run('ls -l')\n", False),
    ("launch_argv", "import subprocess\nsubprocess.check_output(f'ls {x}')\n", False),
    ("launch_argv", "import subprocess\nsubprocess.Popen('a' + b)\n", False),
    ("launch_token", "argv = ['ctest', '--list']\n", False),
    ("launch_token", "argv = ['x', '--native']\n", False),
    ("launch_token", "x = 'scripts/check.sh'\n", False),
    ("launch_token", "x = 'appkit_runner'\n", False),
    ("launch_token", "x = 'open'\n", False),
    ("launch_token", "x = 'open file'\n", False),
    ("launch_c_call", "int main(void) { system(\"ls\"); return 0; }\n", True),
    ("launch_c_call", "int main(void) { return fork(); }\n", True),
    ("launch_c_call", "int main(void) { execvp(a, b); return 0; }\n", True),
    ("launch_c_call", "int main(void) { dlopen(p, 0); return 0; }\n", True),
    ("launch_c_call", "int main(void) { posix_spawn(a, b, c, d, e, f); return 0; }\n", True),
)
SELF_TEST_PASS = (
    ('"""docstring mentioning ctest and appkit is allowed."""\n'
     "import subprocess\nsubprocess.Popen(argv, shell=False)\nx = 'APPKIT_OFF'\n", False),
    ("/* system(x) in a comment */\nint main(void) { const char *s = \"fork(\"; return s == 0; }\n"
     "int execution_count(void) { return 0; }\n", True),
)


def self_test():
    for code, source, is_c in SELF_TEST_CASES:
        got = {hit[0] for hit in scan_text(source, "<self-test>", is_c)}
        if code not in got:
            print("launch_guard_scan: self_test_missed %s" % code)
            return 1
    for source, is_c in SELF_TEST_PASS:
        got = scan_text(source, "<self-test>", is_c)
        if got:
            print("launch_guard_scan: self_test_false_positive %s" % (got,))
            return 1
    print("launch_guard_scan: self-test pass cases=%d" % (len(SELF_TEST_CASES) + len(SELF_TEST_PASS)))
    return 0


def main(argv):
    args = argv[1:]
    run_self = False
    if args and args[0] == "--self-test":
        run_self = True
        args = args[1:]
    if run_self and not args:
        return self_test()
    if run_self:
        code = self_test()
        if code:
            return code
    if not args:
        print("launch_guard_scan: usage")
        return 2
    count = 0
    for path in args:
        resolved, problem = check_path(path)
        if problem:
            print("launch_guard_scan: %s %s:0" % (problem, path))
            return 1
        with open(resolved, "r", encoding="utf-8") as handle:
            text = handle.read()
        hits = scan_text(text, path, resolved.endswith(".c"))
        if hits:
            code, line = hits[0]
            print("launch_guard_scan: %s %s:%d" % (code, path, line))
            return 1
        count += 1
    print("launch_guard_scan: pass files=%d" % count)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
