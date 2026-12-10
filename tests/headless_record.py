#!/usr/bin/env python3
"""Admit and validate the public diagnostic runner's complete JSON evidence."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))  # runpy.run_path (the -O validator child) has no script dir
from bounded_process import sanitizer_report_present  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
FIXTURE_DIR = ROOT / "tests" / "fixtures" / "sh2-diagnostic"
ENCODER = FIXTURE_DIR / "encode.py"
SOURCE = FIXTURE_DIR / "program.s"
MANIFEST = FIXTURE_DIR / "manifest.json"

# These literals are maintained separately from manifest.json and are never
# derived from emulator output.
EXPECTED_SOURCE_SHA256 = "758e7648c50a42bdbe3d682834e026017cd5a0ac11ce05e2a27b050e83f76163"
EXPECTED_MANIFEST_SHA256 = "cf164d370b9c619142ffd4b86415d9853c43531ec4004b4e17829fc6da76be16"
EXPECTED_BINARY_SHA256 = "03aa26ec57bf7fa5c048eda35a588ae7d478c56f036c44d944183ff9719edbae"
SOURCE_BYTE_LIMIT = 64 * 1024
MANIFEST_BYTE_LIMIT = 64 * 1024
FIXTURE_BYTE_LIMIT = 38
GENERATED_IMAGE_BYTE_LIMIT = 4096
EXPECTED_RESULTS = [
    {"address": 64, "name": "incremented_127", "value": 128},
    {"address": 68, "name": "sign_extended_minus_one", "value": 0xFFFFFFFF},
    {"address": 72, "name": "wrapping_add", "value": 0},
    {"address": 76, "name": "register_copy", "value": 127},
    {"address": 80, "name": "memory_reload", "value": 128},
]
EXPECTED_WORDS = [
    0xE17F, 0x6513, 0x7101, 0xE340, 0x2312, 0xE2FF, 0xE344,
    0x2322, 0x7201, 0xE648, 0x2622, 0xE64C, 0x2652, 0xE740,
    0x6472, 0xE750, 0x2742, 0x0009, 0x001B,
]
FINAL_RECORD: dict[str, Any] | None = None


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def read_bounded_bytes(path: Path, byte_limit: int, label: str) -> bytes:
    with path.open("rb") as source_file:
        data = source_file.read(byte_limit + 1)
    if len(data) > byte_limit:
        raise ValueError(f"{label} exceeds {byte_limit} byte limit")
    return data


def reject_report(completed: subprocess.CompletedProcess[Any]) -> None:
    """A sanitizer report fails the run before any exit-code assertion, even where non-zero is expected."""
    if sanitizer_report_present(completed.stdout or b"", completed.stderr or b""):
        raise AssertionError("sanitizer_report")


def run(command: list[str], timeout: float = 10.0) -> subprocess.CompletedProcess[str]:
    completed = subprocess.run(command, capture_output=True, text=True, timeout=timeout, check=False)
    reject_report(completed)
    return completed


def parse_one_json(text: str, context: str) -> dict[str, Any]:
    try:
        value = json.loads(text)
    except json.JSONDecodeError as error:
        raise AssertionError(f"{context} stdout is not one JSON object: {error}") from error
    if not isinstance(value, dict):
        raise AssertionError(f"{context} stdout must be one JSON object")
    return value


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def validate_raw_record(record: dict[str, Any], expected_values: list[dict[str, Any]]) -> None:
    require(record.get("schema_version") == 1, "unexpected record schema")
    require(record.get("producer", {}).get("component") == "virtuasaturn-headless", "record producer missing")
    require(record.get("profile", {}).get("id") == "direct-diagnostic", "wrong profile identity")
    build = record.get("build")
    require(isinstance(build, dict), "build identity missing")
    for field in ("compiler_id", "compiler_version", "configuration", "c_standard"):
        require(field in build, f"build field {field} missing")
        require("/" not in str(build[field]), f"private build path leaked in {field}")
        if field != "c_standard":
            require(bool(build[field]) and build[field] != "unknown",
                    f"build field {field} is not identified")
    require(build["c_standard"] == 201710, "runner was not compiled as C17")
    require(record.get("input_schedule") == [], "Phase 2 input schedule must be empty")
    require(
        record.get("expectation_origin", {}).get("source") ==
        "Renesas SH-1/SH-2/SH-DSP Software Manual, Rev. 5.00",
        "expectation origin missing",
    )

    semantic = record.get("semantic")
    require(isinstance(semantic, dict), "semantic result missing")
    require(semantic.get("expected") == expected_values, "expected semantic values differ")
    require(semantic.get("observed") == expected_values, "observed guest results differ")
    require(semantic.get("pass") is True, "semantic check did not pass")

    time_record = record.get("time")
    require(isinstance(time_record, dict), "time accounting missing")
    require(time_record.get("unit") == "synthetic_diagnostic_dispatch_tick", "time unit must be explicit")
    require(time_record.get("requested") == 128, "default request bound differs")
    require(time_record.get("consumed") == 19, "expected one tick per instruction")
    require(time_record.get("total") == 19, "total tick count differs")
    require(time_record.get("bound") == 128, "total work bound differs")
    require(time_record.get("stop_reason") == "waiting_for_interrupt", "SLEEP must be observed")
    require(record.get("fault", {}).get("kind") == "none", "successful run reported a guest fault")
    history = record.get("fault_history")
    require(isinstance(history, list), "fault_history missing")
    require(history == [], "successful diagnostic run reported a fault event")

    for output_name in ("video", "audio"):
        output = record.get("outputs", {}).get(output_name)
        require(isinstance(output, dict), f"{output_name} availability missing")
        require(output.get("available") is False, f"{output_name} must remain unavailable")
        require(output.get("raw_artifacts_emitted") is False,
                f"{output_name} artifact was fabricated")
    limits = record.get("qualification_limits")
    require(isinstance(limits, list) and bool(limits), "qualification limits missing")


class HeadlessRecordTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.arguments = parse_arguments()
        cls.runner = cls.arguments.runner.resolve()
        fixture_arg = cls.arguments.fixture or (
            cls.runner.parent / "fixtures" / "sh2-diagnostic" / "program.bin"
        )
        cls.fixture = fixture_arg.resolve()
        if not cls.runner.is_file():
            raise AssertionError(f"runner executable is missing: {cls.runner}")
        if not cls.fixture.is_file():
            raise AssertionError(f"generated fixture is missing: {cls.fixture}")
        cls.source_bytes = read_bounded_bytes(SOURCE, SOURCE_BYTE_LIMIT, "fixture source")
        cls.manifest_bytes = read_bounded_bytes(MANIFEST, MANIFEST_BYTE_LIMIT, "fixture manifest")
        cls.fixture_bytes = read_bounded_bytes(cls.fixture, FIXTURE_BYTE_LIMIT, "fixture")

    def test_fixture_source_encoder_and_manifest_are_admitted(self) -> None:
        source_bytes = self.source_bytes
        manifest_bytes = self.manifest_bytes
        fixture_bytes = self.fixture_bytes
        self.assertEqual(sha256(source_bytes), EXPECTED_SOURCE_SHA256, "source revision changed")
        self.assertEqual(sha256(manifest_bytes), EXPECTED_MANIFEST_SHA256, "manifest changed")
        self.assertEqual(sha256(fixture_bytes), EXPECTED_BINARY_SHA256, "generated bytes changed")

        manifest = json.loads(manifest_bytes)
        self.assertEqual(manifest["image"]["source_sha256"], EXPECTED_SOURCE_SHA256)
        self.assertEqual(manifest["image"]["generated_sha256"], EXPECTED_BINARY_SHA256)
        self.assertEqual(manifest["image"]["generated_length_bytes"], 38)
        self.assertEqual(manifest["image"]["result_layout"], [
            {"address": item["address"], "name": item["name"], "expected_u32": item["value"]}
            for item in EXPECTED_RESULTS
        ])
        self.assertEqual(
            [int(item["word"], 16) for item in manifest["expectation_basis"]["reviewed_words"]],
            EXPECTED_WORDS,
        )
        rights = manifest["provenance_and_rights"]
        self.assertEqual(rights["project_license"], "Undecided.")
        self.assertIn("Not granted", rights["public_redistribution"])
        self.assertEqual(len(fixture_bytes), 38)
        self.assertEqual(
            [int.from_bytes(fixture_bytes[offset:offset + 2], "big")
             for offset in range(0, len(fixture_bytes), 2)],
            EXPECTED_WORDS,
        )
        with tempfile.TemporaryDirectory(prefix="vs-fixture-check-") as temporary:
            temp = Path(temporary)
            first = temp / "first.bin"
            second = temp / "second.bin"
            for target in (first, second):
                result = run([sys.executable, str(ENCODER), "--output", str(target)])
                self.assertEqual(result.returncode, 0, result.stderr)
            first_bytes = read_bounded_bytes(first, GENERATED_IMAGE_BYTE_LIMIT, "generated image")
            second_bytes = read_bounded_bytes(second, GENERATED_IMAGE_BYTE_LIMIT, "generated image")
            self.assertEqual(first_bytes, second_bytes)
            self.assertEqual(first_bytes, fixture_bytes)
            checked = run([sys.executable, str(ENCODER), "--check", str(self.fixture)])
            self.assertEqual(checked.returncode, 0, checked.stderr)
            missing = run([sys.executable, str(ENCODER), "--check", str(temp / "missing.bin")])
            self.assertNotEqual(missing.returncode, 0, "missing output was accepted")

            malformed_sources = (
                "BOGUS #1,R1\n",
                "MOV #1,R16\n",
                "MOV #128,R1\n",
                "MOV R1,R2,R3\n",
                "NOP extra\n",
                "NOP\nNOP\n",
            )
            for index, content in enumerate(malformed_sources):
                invalid_source = temp / f"invalid-{index}.s"
                invalid_output = temp / f"invalid-{index}.bin"
                invalid_source.write_text(content, encoding="utf-8")
                result = run([
                    sys.executable, str(ENCODER), "--source", str(invalid_source),
                    "--output", str(invalid_output),
                ])
                self.assertNotEqual(result.returncode, 0, f"malformed source accepted: {content!r}")
                self.assertFalse(invalid_output.exists(), "invalid source left an output file")

            oversized_source = temp / "oversized.s"
            oversized_output = temp / "oversized.bin"
            distinct_instructions = [
                f"MOV #{immediate},R{register}"
                for register in range(16)
                for immediate in range(-128, 0)
            ]
            distinct_instructions.append("MOV #0,R0")
            oversized_source.write_text("\n".join(distinct_instructions) + "\n", encoding="utf-8")
            oversized = run([
                sys.executable, str(ENCODER), "--source", str(oversized_source),
                "--output", str(oversized_output),
            ])
            self.assertNotEqual(oversized.returncode, 0, "out-of-range image was accepted")
            self.assertFalse(oversized_output.exists(), "oversized source left an output file")

            source_over_limit = temp / "source-over-limit.s"
            source_over_limit.write_bytes(b";" * (SOURCE_BYTE_LIMIT + 1))
            source_over_limit_output = temp / "source-over-limit.bin"
            rejected_source = run([
                sys.executable, str(ENCODER), "--source", str(source_over_limit),
                "--output", str(source_over_limit_output),
            ])
            self.assertNotEqual(rejected_source.returncode, 0, "over-limit source was accepted")
            self.assertIn("source exceeds", rejected_source.stderr)
            self.assertFalse(source_over_limit_output.exists(), "over-limit source left an output file")

            candidate_over_limit = temp / "candidate-over-limit.bin"
            candidate_over_limit.write_bytes(b"\0" * (GENERATED_IMAGE_BYTE_LIMIT + 1))
            rejected_candidate = run([
                sys.executable, str(ENCODER), "--check", str(candidate_over_limit),
            ])
            self.assertNotEqual(rejected_candidate.returncode, 0, "over-limit candidate was accepted")
            self.assertIn("candidate output exceeds", rejected_candidate.stderr)

            fixture_over_limit = temp / "fixture-over-limit.bin"
            fixture_over_limit.write_bytes(b"\0" * (FIXTURE_BYTE_LIMIT + 1))
            rejected_fixture = run([
                sys.executable, str(Path(__file__).resolve()),
                "--runner", str(self.runner), "--fixture", str(fixture_over_limit),
            ])
            self.assertNotEqual(rejected_fixture.returncode, 0, "over-limit fixture was accepted")
            self.assertIn("fixture exceeds", rejected_fixture.stderr)

    def test_public_runner_emits_complete_record_and_rejects_false_success(self) -> None:
        global FINAL_RECORD
        expected = EXPECTED_RESULTS
        completed = run([
            str(self.runner), "--diagnostic", str(self.fixture), "--budget", "128",
        ])
        self.assertEqual(completed.returncode, 0, completed.stderr)
        record = parse_one_json(completed.stdout, "successful diagnostic")
        validate_raw_record(record, expected)

        # A missing or non-list fault_history must fail the validator, so the
        # diagnostic printer cannot be removed without breaking the gate.
        for name, mutate in (
            ("removed", lambda candidate: candidate.pop("fault_history", None)),
            ("malformed", lambda candidate: candidate.__setitem__("fault_history", 42)),
        ):
            candidate = json.loads(json.dumps(record))
            mutate(candidate)
            with self.assertRaises(AssertionError, msg="fault_history " + name + " was accepted"):
                validate_raw_record(candidate, expected)

        mismatch = run([
            str(self.runner), "--diagnostic", str(self.fixture), "--budget", "128",
            "--expect-override", "64", "129",
        ])
        self.assertNotEqual(mismatch.returncode, 0, "wrong expected value was reported as success")
        mismatch_record = parse_one_json(mismatch.stdout, "incorrect-expectation control")
        self.assertFalse(mismatch_record["semantic"]["pass"])
        self.assertEqual(mismatch_record["semantic"]["expected"][0]["value"], 129)
        self.assertEqual(mismatch_record["semantic"]["observed"][0]["value"], 128)

        short = run([
            str(self.runner), "--diagnostic", str(self.fixture), "--budget", "18",
        ])
        self.assertNotEqual(short.returncode, 0, "budget exhaustion was reported as success")
        short_record = parse_one_json(short.stdout, "short-budget control")
        self.assertFalse(short_record["semantic"]["pass"])
        self.assertEqual(short_record["time"]["stop_reason"], "budget_exhausted")
        self.assertEqual(short_record["time"]["consumed"], 18)

        fixture_bytes = self.fixture_bytes
        source_bytes = self.source_bytes
        manifest_bytes = self.manifest_bytes
        raw_record = record
        record["fixture"]["sha256"] = sha256(fixture_bytes)
        record["fixture"]["sha256_origin"] = "Python standard-library host harness"
        record["fixture"]["source_sha256"] = sha256(source_bytes)
        record["fixture"]["manifest_sha256"] = sha256(manifest_bytes)
        record["host_evidence"] = {
            "origin": "tests/headless_record.py",
            "manifest_sha256": sha256(manifest_bytes),
            "source_sha256": sha256(source_bytes),
            "fixture_binary_sha256": sha256(fixture_bytes),
            "fixture_binary_length_bytes": len(fixture_bytes),
            "python_version": platform.python_version(),
            "recorded_recipe_python_version": json.loads(manifest_bytes)["recipe"]["recorded_python_version"],
        }
        record["evidence_origins"] = {
            "execution_and_observed_memory": "executable via public C instance API",
            "fixture_and_manifest_sha256": "Python standard-library host harness",
            "expected_values": "independent test literals and reviewed manual listing",
        }
        self.assertIs(raw_record, record)
        FINAL_RECORD = record

    def test_public_runner_rejects_failed_output_destination(self) -> None:
        if os.name != "posix":
            self.skipTest("closing child stdout is supported only on POSIX hosts")
        try:
            completed = subprocess.run(
                [str(self.runner), "--diagnostic", str(self.fixture), "--budget", "128"],
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                timeout=10.0,
                check=False,
                preexec_fn=lambda: os.close(1),
            )
        except OSError as error:
            self.skipTest(f"host could not launch with stdout closed: {error}")

        reject_report(completed)
        self.assertNotEqual(
            completed.returncode,
            0,
            "runner reported success after stdout delivery failed",
        )

    def test_validator_rejects_false_success_under_optimized_python(self) -> None:
        completed = run([
            str(self.runner), "--diagnostic", str(self.fixture), "--budget", "128",
        ])
        self.assertEqual(completed.returncode, 0, completed.stderr)
        record = parse_one_json(completed.stdout, "optimized validator control")
        record["semantic"]["pass"] = False
        validator_code = (
            "import json, runpy, sys\n"
            "namespace = runpy.run_path(sys.argv[1])\n"
            "namespace['validate_raw_record'](json.loads(sys.stdin.read()), "
            "namespace['EXPECTED_RESULTS'])\n"
        )
        optimized = subprocess.run(
            [sys.executable, "-O", "-c", validator_code, str(Path(__file__).resolve())],
            input=json.dumps(record),
            capture_output=True,
            text=True,
            timeout=10.0,
            check=False,
        )
        reject_report(optimized)
        self.assertNotEqual(optimized.returncode, 0, "optimized validator accepted a false pass")
        self.assertIn("semantic check did not pass", optimized.stderr)


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", type=Path, required=True,
                        help="headless executable to verify (native or sanitizer)")
    parser.add_argument("--fixture", type=Path,
                        help="encoder-generated binary in the build tree")
    arguments, unknown = parser.parse_known_args()
    if unknown:
        parser.error(f"unexpected arguments: {' '.join(unknown)}")
    return arguments


def main() -> int:
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(HeadlessRecordTests)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    if not result.wasSuccessful():
        return 1
    if FINAL_RECORD is None:
        raise AssertionError("successful headless record was not captured")
    print(json.dumps(FINAL_RECORD, sort_keys=True, separators=(",", ":")))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
