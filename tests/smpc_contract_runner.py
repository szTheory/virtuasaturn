"""Bounded real-process positive and changed-oracle/no-input controls."""
import subprocess
import sys

from bounded_process import sanitizer_report_present

for flag, expected in ((None, 0), ("--wrong-report", 1),
                       ("--wrong-pixel", 1), ("--no-input-effect", 1)):
    result = subprocess.run(sys.argv[1:3] + ([flag] if flag else []),
                            capture_output=True, timeout=8)
    if sanitizer_report_present(result.stdout, result.stderr):
        sys.stderr.buffer.write(result.stdout + result.stderr)
        raise SystemExit("sanitizer_report: SMPC process control " + str(flag))
    if result.returncode != expected:
        sys.stderr.buffer.write(result.stdout + result.stderr)
        raise SystemExit("SMPC process control failed: " + str(flag))
print("SMPC literal/source guests and three negative controls passed")
