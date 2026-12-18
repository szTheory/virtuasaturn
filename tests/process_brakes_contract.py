#!/usr/bin/env python3
"""Observable process-brake contract.

Checks the short STATE digest and its archive link, the planning-prose digest exclusion
and the bookkeeping measurement (through their own self-tests), the live verification
declaration scan, the diagnosis-bounded retry policy, the gate record's opaque run
identity, and the Phase 32 documentary evidence (v1.6 audit closure, baseline bounds,
profile-7 contract rows, LibFuturo fit). The two self-tests and the declaration scan
launch children; the self-tests write solely under their own temporary directories.
"""
import subprocess
import sys
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
PHASE = ROOT / ".planning" / "phases" / "32-boundary-process-brakes-and-determinism-floor"
if not PHASE.is_dir():
    PHASE = ROOT / ".planning" / "milestones" / "v1.7-phases" / "32-boundary-process-brakes-and-determinism-floor"


def check(condition, label):
    if not condition:
        raise SystemExit("FAIL: " + label)
    print("PASS " + label)


def run_self_test(name, timeout):
    """Run a self-test child; a timeout is a clean FAIL rather than a traceback."""
    try:
        result = subprocess.run(
            [sys.executable, "-B", str(ROOT / "scripts" / name), "--self-test"],
            capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return False, "timed out after %d s" % timeout
    output = (result.stdout + result.stderr).decode("utf-8", "replace").strip()
    return result.returncode == 0 and "self-test: pass" in output, output


def check_phase_evidence():
    """Guard the documentary Phase 32 requirements that have no behavioral surface.

    BOUND-01, BOUND-04 and BOUND-06 are records rather than runtime behavior, and the
    profile-7 contract rows are prose. These assertions keep a silent deletion or a
    bound raise from passing the gate without a corresponding record change.
    """
    closure = (ROOT / ".planning" / "milestones" / "v1.6-AUDIT-CLOSURE.md").read_text()
    for phase in ("## Phase 28", "## Phase 29", "## Phase 30", "## Phase 31"):
        check(phase in closure, "v1.6 audit closure records " + phase)
    check(closure.count("security_audit:") >= 4, "four v1.6 security dispositions")
    check(closure.count("nyquist:") >= 4, "four v1.6 Nyquist dispositions")

    baseline = (PHASE / "32-BASELINE.md").read_text()
    for token in ("| Headless | 51 |", "| Native | 7 |", "| Required | 58 |",
                  "| `actual` | 221,037 B |", "| `aggregate` | 262,144 B |",
                  "| Headless deadline | 300 s |", "| Canonical deadline | 58 s |",
                  "| Tick caps | three × 200,000 |", "| Installed copy cap | 262,144 B |",
                  "| Installed guard | 40,000 B |"):
        check(token in baseline, "baseline records " + token)

    gate = (ROOT / "scripts" / "check.py").read_text()
    check("HEADLESS_DEADLINE=300" in gate, "headless deadline is unchanged at 300 s")
    check("CANONICAL_DEADLINE=58" in gate, "canonical deadline is unchanged at 58 s")
    check("262144" in (ROOT / "tests" / "installed_consumer.py").read_text(),
          "installed copy cap is unchanged at 262,144 B")
    check("200000" in (ROOT / "src" / "sh2_run.c").read_text(),
          "tick cap is unchanged at 200,000")

    contract = (ROOT / "docs" / "api-contract.md").read_text()
    check("VS_PROFILE_DIRECT_LOAD_SH2_INDEXED" in contract, "profile-8 create row names the enum")
    check(contract.count("direct-load profiles 3-12") >= 3,
          "direct-load rows name the extended 3-12 range")
    check("profiles 6-12" in contract, "CPU-state row names the extended 6-12 range")

    fit = (ROOT / "docs" / "libfuturo-fit.md").read_text()
    for token in ("c5d5304", "RGB555", "Saturn tick", "richer input", "multi-span"):
        check(token in fit, "LibFuturo fit report records " + token)
    check("libfuturo" not in (ROOT / "CMakeLists.txt").read_text(),
          "no libfuturo dependency is added")


def main():
    # The planning repository is a nested private checkout that the public repo
    # does not track (see docs/planning-repo.md). A public clone without it has
    # no planning process to brake, so the contract skips rather than failing on
    # a missing file. CI does not run this test; this keeps a fresh public clone
    # testable without the private planning tree.
    if not (ROOT / ".planning").is_dir():
        print("SKIP process brakes contract: no .planning/ planning repository in this checkout")
        return 0
    state = (ROOT / ".planning" / "STATE.md").read_text()
    check(len(state.splitlines()) < 80, "STATE is under 80 lines")
    check("milestones/state-archive-2026-12.md" in state, "STATE links the archived history")

    ok, output = run_self_test("verification_fingerprint.py", timeout=3)
    check(ok, "verification_fingerprint self-test: " + output)
    # The three children stay under the unchanged 10 s CTest budget even at
    # their individual bounds: 3 s + 3 s + 2 s = 8 s. A host-contention kill of
    # one child would otherwise surface as an uncaught TimeoutExpired traceback.
    try:
        scan = subprocess.run(
            [sys.executable, "-B", str(ROOT / "scripts" / "verification_fingerprint.py"),
             "--check-declarations", str(ROOT / ".planning" / "phases")],
            capture_output=True, timeout=3)
    except subprocess.TimeoutExpired:
        check(False, "live verification declarations: timed out after 3 s")
    scan_output = (scan.stdout + scan.stderr).decode("utf-8", "replace").strip()
    check(scan.returncode == 0, "live verification declarations: " + scan_output)
    ok, output = run_self_test("bookkeeping_ratio.py", timeout=2)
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

    check_phase_evidence()

    print("PASS process brakes contract")
    return 0


if __name__ == "__main__":
    sys.exit(main())
