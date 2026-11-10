#!/usr/bin/env python3
"""Focused installed-boundary contracts using only owned files."""
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True
EVIDENCE = None
if "--evidence" in sys.argv:
    index = sys.argv.index("--evidence")
    EVIDENCE = Path(sys.argv[index+1])
    del sys.argv[index:index+2]


import installed_consumer as installed


if EVIDENCE:
    class InstalledObservations(unittest.TestCase):
        def test_copied_observations(self):
            report = json.loads(EVIDENCE.read_text())
            self.assertEqual(report["status"], "pass")
            self.assertTrue("original_game" in report, "copied public game observation required")
            self.assertTrue("appkit" in report, "copied production AppKit observation required")


class Admission(unittest.TestCase):
    def test_destination_symlink(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            source = root/"input"
            source.write_bytes(b"bounded")
            destination = root/"destination"
            destination.mkdir()
            outside = root/"outside"
            outside.mkdir()
            (destination/"tests").symlink_to(outside, target_is_directory=True)
            with self.assertRaises(ValueError, msg="symlinked destination must not escape"):
                installed.admit_copy([("tests/original_game_contract.c",source)],destination)
            self.assertEqual(list(outside.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
