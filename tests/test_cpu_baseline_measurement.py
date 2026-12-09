"""Pure controls for the Phase 23 final-source measurement record."""
import copy
import hashlib
import importlib.util
import json
import os
import tempfile
import unittest
from types import SimpleNamespace
from unittest import mock


ROOT = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
SCRIPT = os.path.join(ROOT, "scripts", "capture_cpu_baseline.py")
SPEC = importlib.util.spec_from_file_location("capture_cpu_baseline", SCRIPT)
capture = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(capture)
MEASUREMENT_SOURCE_FILES = (
    "tests/cpu_throughput_public.c",
    "include/virtuasaturn/core.h",
    *capture.LIBRARY_SOURCES,
    "src/scsp.h",
    "src/sh2.h",
    "src/sh2_decode.h",
    "scripts/capture_cpu_baseline.py",
)


class MeasurementAssemblyTests(unittest.TestCase):
    def setUp(self):
        self.baseline = capture.read_json(capture.QUAL01_JSON)
        self.baseline_sha256 = capture.sha256_file(capture.QUAL01_JSON)
        self.recheck = capture.read_json(os.path.join(
            ROOT, ".planning", "phases", "20-cpu-seam-and-oracles",
            "20-QUAL01-RECHECK.json"))
        self.source_hashes = {
            name: hashlib.sha256(("source:" + name).encode("ascii")).hexdigest()
            for name in MEASUREMENT_SOURCE_FILES
        }
        self.image_hashes = {
            name: self.baseline["guests"][name]["image_sha256"]
            for name, _profile in capture.GUESTS
        }
        self.batches = self.synthetic_batches()

    def synthetic_batches(self):
        batches = {}
        for name, _profile in capture.GUESTS:
            baseline = self.baseline["guests"][name]
            expected = {
                "profile": baseline["profile"],
                "image_bytes": 128,
                "image_sha256": baseline["image_sha256"],
                "ticks_requested": baseline["ticks_budget"],
                "stop_reason": baseline["stop_reason"],
                "fault_kind": baseline["fault_kind"],
                "total_ticks": baseline["total_ticks"],
                "total_instructions": baseline["total_instructions"],
                "frame_available": baseline["frame_available"],
                "pcm_frames": baseline["pcm_frames"],
                "video_sha256": baseline["video_sha256"],
                "pcm_sha256": baseline["pcm_sha256"],
                "wram_sha256": baseline["wram_sha256"],
            }
            batches[name] = [
                {"load1": 20.0, "host_cpus": 18,
                 "observations": [dict(expected, advance_ns=100 + index)
                                  for index in range(5)]},
                {"load1": 4.0, "host_cpus": 18,
                 "observations": [dict(expected, advance_ns=200 + index)
                                  for index in range(5)]},
            ]
        return batches

    def assemble(self, batches=None, source_after=None, image_after=None):
        assembler = getattr(capture, "assemble_measurement_record", None)
        self.assertTrue(callable(assembler), "final-source comparison record assembly is available")
        return assembler(
            baseline=self.baseline,
            baseline_sha256=self.baseline_sha256,
            recheck=self.recheck,
            guest_batches=self.batches if batches is None else batches,
            source_before=self.source_hashes,
            source_after=self.source_hashes if source_after is None else source_after,
            image_hashes_before=self.image_hashes,
            image_hashes_after=self.image_hashes if image_after is None else image_after,
            run_source_commit="a" * 40,
            build_tree="build/headless",
        )

    def test_assembles_complete_comparison_with_independently_derived_rates(self):
        record = self.assemble()

        self.assertFalse(record["canonical"])
        self.assertEqual("measurement only, no speed claim", record["statement"])
        self.assertEqual(self.baseline_sha256, record["baseline"]["sha256"])
        self.assertEqual(self.source_hashes, record["source_identity"]["implementation_sha256"])
        self.assertEqual(set(self.image_hashes), set(record["guests"]))
        for name, _profile in capture.GUESTS:
            entry = record["guests"][name]
            baseline = self.baseline["guests"][name]
            self.assertEqual("match", entry["status"])
            self.assertEqual(2, len(entry["batches"]))
            self.assertEqual([5, 5], [len(batch["observations"]) for batch in entry["batches"]])
            self.assertEqual(1, entry["selected_batch_index"])
            self.assertEqual([200, 201, 202, 203, 204], entry["after_wall_ns_all"])
            self.assertEqual(202, entry["after_wall_ns_median"])
            self.assertAlmostEqual(baseline["total_instructions"] * 1_000_000_000
                                   / baseline["wall_ns_median"],
                                   entry["before_instructions_per_second"])
            self.assertAlmostEqual(baseline["total_instructions"] * 1_000_000_000 / 202,
                                   entry["after_instructions_per_second"])
        self.assertEqual("clock_resolution_dominated",
                         record["guests"]["sh2-tracer"]["timing_status"])

    def test_rejects_changed_output_in_any_repeat(self):
        batches = copy.deepcopy(self.batches)
        batches["vdp2-frame"][0]["observations"][3]["video_sha256"] = "0" * 64

        with self.assertRaises(capture.Failure):
            self.assemble(batches=batches)

    def test_rejects_instruction_count_mismatch_in_a_repeat(self):
        batches = copy.deepcopy(self.batches)
        batches["audio-four-cell-game"][1]["observations"][4]["total_instructions"] -= 1

        with self.assertRaises(capture.Failure):
            self.assemble(batches=batches)

    def test_rejects_omitted_guest_and_incomplete_batch(self):
        omitted = copy.deepcopy(self.batches)
        del omitted["original-game"]
        with self.assertRaises(capture.Failure):
            self.assemble(batches=omitted)

        incomplete = copy.deepcopy(self.batches)
        incomplete["original-game"][0]["observations"].pop()
        with self.assertRaises(capture.Failure):
            self.assemble(batches=incomplete)

    def test_rejects_source_or_image_changes_during_capture(self):
        changed_source = dict(self.source_hashes)
        first_source = next(iter(changed_source))
        changed_source[first_source] = "f" * 64
        with self.assertRaises(capture.Failure):
            self.assemble(source_after=changed_source)

        changed_images = dict(self.image_hashes)
        changed_images["original-game"] = "e" * 64
        with self.assertRaises(capture.Failure):
            self.assemble(image_after=changed_images)

    def test_rejects_malformed_baseline_and_observation_shapes(self):
        malformed = copy.deepcopy(self.baseline)
        del malformed["guests"]["sh2-tracer"]
        with self.assertRaises(capture.Failure):
            capture.require_measurement_baseline(malformed, self.baseline_sha256, self.recheck)

        batches = copy.deepcopy(self.batches)
        del batches["vdp2-frame"][0]["observations"][0]["frame_available"]
        with self.assertRaises(capture.Failure):
            self.assemble(batches=batches)


class MeasurementPathAndRequestTests(unittest.TestCase):
    def setUp(self):
        self.root_was_present = os.path.isdir(capture.QUALIFICATION_OUTPUT)
        os.makedirs(capture.QUALIFICATION_OUTPUT, exist_ok=True)
        self.scratch = tempfile.TemporaryDirectory(prefix="test-cpu-baseline-",
                                                   dir=capture.QUALIFICATION_OUTPUT)

    def tearDown(self):
        self.scratch.cleanup()
        if not self.root_was_present:
            try:
                os.rmdir(capture.QUALIFICATION_OUTPUT)
            except OSError:
                pass

    def args(self, **overrides):
        values = {
            "write": None,
            "compare": capture.QUAL01_JSON,
            "runs": 5,
            "deadline_s": 120.0,
            "tree": os.path.join(capture.BUILD, "headless"),
            "measurement_output": os.path.join(capture.QUALIFICATION_OUTPUT, "result.json"),
        }
        values.update(overrides)
        return SimpleNamespace(**values)

    def test_rejects_escaped_and_non_json_destinations(self):
        with self.assertRaises(capture.Failure):
            capture.measurement_output_path(os.path.join(capture.BUILD, "outside.json"))
        with self.assertRaises(capture.Failure):
            capture.measurement_output_path(os.path.join(capture.QUALIFICATION_OUTPUT,
                                                         "..", "outside.json"))
        with self.assertRaises(capture.Failure):
            capture.measurement_output_path(os.path.join(capture.QUALIFICATION_OUTPUT,
                                                         "report.txt"))

    def test_rejects_existing_report_and_symlinked_destination_or_parent(self):
        existing = os.path.join(self.scratch.name, "existing.json")
        with open(existing, "w", encoding="utf-8") as handle:
            handle.write("preserve this report\n")
        with self.assertRaises(capture.Failure):
            capture.measurement_output_path(existing)

        destination_link = os.path.join(self.scratch.name, "destination.json")
        os.symlink(existing, destination_link)
        with self.assertRaises(capture.Failure):
            capture.measurement_output_path(destination_link)

        parent_link = os.path.join(capture.QUALIFICATION_OUTPUT, "linked-parent")
        os.symlink(self.scratch.name, parent_link)
        try:
            with self.assertRaises(capture.Failure):
                capture.measurement_output_path(os.path.join(parent_link, "report.json"))
        finally:
            os.unlink(parent_link)

    def test_refuses_write_baseline_run_deadline_and_tree_incompatibilities(self):
        invalid_requests = (
            self.args(write="record.json"),
            self.args(compare=os.path.join(capture.FIXTURES, "other.json")),
            self.args(runs=1),
            self.args(deadline_s=121.0),
            self.args(tree=os.path.join(capture.BUILD, "phase20-baseline-tree")),
        )
        for args in invalid_requests:
            with self.subTest(args=args), self.assertRaises(capture.Failure):
                capture.validate_measurement_request(args)

    def test_rejects_appkit_or_native_enabled_cache(self):
        cases = (
            "VS_ENABLE_APPKIT:BOOL=ON\nVS_ENABLE_NATIVE_TESTS:BOOL=OFF\n",
            "VS_ENABLE_APPKIT:BOOL=OFF\nVS_ENABLE_NATIVE_TESTS:BOOL=ON\n",
        )
        for contents in cases:
            with self.subTest(contents=contents):
                project_root = os.path.realpath(tempfile.mkdtemp(prefix="headless-cache-"))
                build = os.path.join(project_root, "build")
                tree = os.path.join(build, "headless")
                os.makedirs(tree)
                try:
                    with mock.patch.object(capture, "ROOT", project_root), \
                            mock.patch.object(capture, "BUILD", build):
                        with open(os.path.join(tree, "CMakeCache.txt"), "w",
                                  encoding="utf-8") as handle:
                            handle.write(contents)
                        with self.assertRaises(capture.Failure) as caught:
                            capture.validate_headless_tree(tree)
                        self.assertEqual(str(caught.exception),
                                         "measurement_headless_flags_invalid")
                finally:
                    import shutil
                    shutil.rmtree(project_root)

    def test_existing_output_refusal_preserves_bytes_and_failed_shape_cannot_publish(self):
        existing = os.path.join(self.scratch.name, "result.json")
        original = b"existing evidence\n"
        with open(existing, "wb") as handle:
            handle.write(original)
        with self.assertRaises(capture.Failure):
            capture.write_measurement_report(existing, {"status": "match"})
        with open(existing, "rb") as handle:
            self.assertEqual(original, handle.read())

        bad_batches = {"unexpected": []}
        output = os.path.join(self.scratch.name, "failed.json")
        with self.assertRaises(capture.Failure):
            capture.assemble_measurement_record(
                baseline={}, baseline_sha256="0" * 64, recheck={},
                guest_batches=bad_batches, source_before={}, source_after={},
                image_hashes_before={}, image_hashes_after={}, run_source_commit="a" * 40,
                build_tree="build/headless")
        self.assertFalse(os.path.lexists(output))

    def test_rejects_malformed_record_before_publishing(self):
        output = os.path.join(self.scratch.name, "malformed.json")
        with self.assertRaises(capture.Failure):
            capture.write_measurement_report(output, {"status": "match"})
        self.assertFalse(os.path.lexists(output))


if __name__ == "__main__":
    unittest.main()
