"""Bounded real-process positive and changed-oracle/no-input controls."""
import subprocess
import sys

for flag, expected in ((None, 0), ("--wrong-report", 1),
                       ("--wrong-pixel", 1), ("--no-input-effect", 1)):
    result = subprocess.run(sys.argv[1:3] + ([flag] if flag else []),
                            capture_output=True, timeout=8)
    if result.returncode != expected:
        sys.stderr.buffer.write(result.stdout + result.stderr)
        raise SystemExit("SMPC process control failed: " + str(flag))
print("SMPC literal/source guests and three negative controls passed")
