#!/usr/bin/env python3
"""Observable process-brake contract.

Checks the short STATE digest and its archive link, the planning-prose digest exclusion
and the bookkeeping measurement (through their own self-tests), the diagnosis-bounded
retry policy, and the gate record's opaque run identity. Only the two self-tests launch
children, and they write solely under their own temporary directories.
"""
import subprocess
import sys
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
PHASE = ROOT / ".planning" / "phases" / "32-boundary-process-brakes-and-determinism-floor"


def check(condition, label):
    if not condition:
        raise SystemExit("FAIL: " + label)
    print("PASS " + label)


def run_self_test(name):
    result = subprocess.run([sys.executable, "-B", str(ROOT / "scripts" / name), "--self-test"],
                            capture_output=True, timeout=4)
    output = (result.stdout + result.stderr).decode("utf-8", "replace").strip()
    return result.returncode == 0 and "self-test: pass" in output, output


def main():
    state = (ROOT / ".planning" / "STATE.md").read_text()
    check(len(state.splitlines()) < 80, "STATE is under 80 lines")
    check("milestones/state-archive-2026-12.md" in state, "STATE links the archived history")

    ok, output = run_self_test("verification_fingerprint.py")
    check(ok, "verification_fingerprint self-test: " + output)
    ok, output = run_self_test("bookkeeping_ratio.py")
    check(ok, "bookkeeping_ratio self-test: " + output)

    gate = (ROOT / "scripts" / "check.py").read_text()
    check("invocation_id" in gate, "gate records an opaque invocation_id")
    check("commit_sha" in gate, "gate records commit_sha")
    check("source_dirty" in gate, "gate marks a dirty tracked source tree")
    check('"git","-C",str(ROOT)' in gate, "gate resolves git identity from ROOT")
    check("VS_CHECK_RUN_ID" in gate, "gate passes VS_CHECK_RUN_ID to the headless children")

    autonomy = (ROOT / ".planning" / "AUTONOMY.md").read_text()
    check("diagnosis names the failure cause" in autonomy, "retries are diagnosis-bounded")

    brakes = (PHASE / "32-PROCESS-BRAKES.md").read_text()
    check("every changed path is under `.planning/`" in brakes, "the bookkeeping counting rule is documented")
    check("45%" in brakes, "the 45% milestone-close rule is documented")
    check("3d67d1c" in brakes, "the milestone-start measurement window is recorded")

    print("PASS process brakes contract")
    return 0


if __name__ == "__main__":
    sys.exit(main())
