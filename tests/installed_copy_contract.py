#!/usr/bin/env python3
"""Focused installed-boundary contracts using only owned files."""
import json
from pathlib import Path
import sys
import unittest

sys.dont_write_bytecode = True
EVIDENCE = None
if "--evidence" in sys.argv:
    index = sys.argv.index("--evidence")
    EVIDENCE = Path(sys.argv[index+1])
    del sys.argv[index:index+2]


class InstalledObservations(unittest.TestCase):
    @unittest.skipUnless(EVIDENCE, "explicit installed observation probe")
    def test_copied_observations(self):
        report = json.loads(EVIDENCE.read_text())
        self.assertEqual(report["status"], "pass")
        self.assertIn("original_game", report, "copied public game observation required")
        self.assertIn("appkit", report, "copied production AppKit observation required")


if __name__ == "__main__":
    unittest.main()
