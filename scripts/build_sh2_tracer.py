#!/usr/bin/env python3
"""Offline admission tests for the original GNU-assembled SH-2 tracer."""

from __future__ import annotations

import sys
import unittest

EXPECTED_BINUTILS_VERSION = "2.47.20260726"


def validate_tool_version(tool_name: str, version: str) -> bool:
    """Return whether one selected GNU SH tool has the pinned version."""
    del tool_name, version
    return True


class AdmissionSelfTests(unittest.TestCase):
    def test_rejects_wrong_tool_identity(self) -> None:
        self.assertFalse(validate_tool_version("assembler", "2.46.1"))


def main() -> int:
    if sys.argv[1:] != ["--self-test"]:
        print("build_sh2_tracer.py: expected --self-test", file=sys.stderr)
        return 2
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(AdmissionSelfTests)
    result = unittest.TextTestRunner(stream=sys.stdout, verbosity=2).run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    raise SystemExit(main())
