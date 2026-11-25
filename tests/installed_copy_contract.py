#!/usr/bin/env python3
"""Focused installed-boundary contracts using only owned files."""
import json
import os
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET

sys.dont_write_bytecode = True
EVIDENCE = None
BUILD = None
if "--build-dir" in sys.argv:
    index = sys.argv.index("--build-dir")
    BUILD = Path(sys.argv[index+1]).resolve()
    del sys.argv[index:index+2]
if "--evidence" in sys.argv:
    index = sys.argv.index("--evidence")
    EVIDENCE = Path(sys.argv[index+1])
    del sys.argv[index:index+2]


import installed_consumer as installed
sys.path.insert(0,str(installed.ROOT/"scripts"))
from check import validate_required_tests


if EVIDENCE:
    class InstalledObservations(unittest.TestCase):
        def test_copied_observations(self):
            report = json.loads(EVIDENCE.read_text())
            self.assertEqual(report["status"], "pass")
            self.assertTrue("original_game" in report, "copied public game observation required")
            self.assertTrue("appkit_background" in report, "copied background production AppKit observation required")


class Admission(unittest.TestCase):
    def test_required_skip_and_absence(self):
        # Real retained CTest report; the helper applies the same rule to any set.
        path=installed.ROOT/"build/native/check-ctest.xml"
        if path.exists():
            tests=ET.fromstring(path.read_bytes()).findall(".//testcase")
            required={t.get("name") for t in tests}
        else:
            tests=[ET.fromstring('<testcase name="required" status="run"/>')]
            required={"required"}
        validate_required_tests(tests,required)
        ET.SubElement(tests[0],"skipped")
        with self.assertRaises(ValueError):
            validate_required_tests(tests,required)
        with self.assertRaises(ValueError):
            validate_required_tests(tests[1:],required)
    def test_regular_boundary_and_aggregate(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            source = root/"input"
            source.write_bytes(b"x"*installed.FILE_CAP)
            # Whole files of FILE_CAP bytes land exactly on the aggregate cap.
            self.assertEqual(installed.TOTAL_CAP % installed.FILE_CAP, 0)
            names = list(installed.COPY_MANIFEST.values())[:installed.TOTAL_CAP//installed.FILE_CAP]
            destination = root/"destination"
            destination.mkdir()
            identities = installed.admit_copy([(n,source) for n in names],destination)
            self.assertEqual(sum(i["bytes"] for i in identities.values()),installed.TOTAL_CAP)
            for name in names:
                self.assertEqual((destination/name).read_bytes(),source.read_bytes())
            with self.assertRaises(ValueError):
                installed.admit_copy([(n,source) for n in names],destination,total_cap=installed.TOTAL_CAP-1)

    def test_hostile_leaf_and_parent(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            regular = root/"regular"
            regular.write_bytes(b"ok")
            (root/"symlink").symlink_to(regular)
            (root/"parent").symlink_to(root,target_is_directory=True)
            os.mkfifo(root/"fifo")
            (root/"oversize").write_bytes(bytes(installed.FILE_CAP+1))
            for path in (root/"symlink",root/"parent/regular",root/"fifo",root,
                         root/"oversize",root/"absent"):
                with self.subTest(path=path.name), self.assertRaises(ValueError):
                    installed.read_regular(path)

    def test_closed_names_and_preflight(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            source = root/"input"
            source.write_bytes(b"ok")
            dest = root/"dest"
            dest.mkdir()
            for name in ("../consumer.c","/consumer.c","other.c","tests/../consumer.c"):
                with self.subTest(name=name), self.assertRaises(ValueError):
                    installed.admit_copy([(name,source)],dest)
            with self.assertRaises(ValueError):
                installed.admit_copy([("consumer.c",source),("CMakeLists.txt",root/"absent")],dest)
            self.assertEqual(list(dest.iterdir()),[])

    def test_descriptor_changes(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory).resolve()/"input"
            for change in (lambda: path.write_bytes(b"longer"), lambda: path.write_bytes(b""),
                           lambda: path.write_bytes(b"new"),
                           lambda: (path.unlink(),path.write_bytes(b"old"))):
                path.write_bytes(b"old")
                with self.assertRaises(ValueError):
                    installed.read_regular(path,descriptor_hook=change)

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


if BUILD:
    class Evidence(unittest.TestCase):
        def test_actual_current_reports_and_failures(self):
            marker = json.loads((BUILD/"installed-run.json").read_text())
            installed.validate_evidence(BUILD,marker["mode"],"all")
            with tempfile.TemporaryDirectory() as directory:
                root = Path(directory).resolve()
                for name in ("installed-artifacts","appkit-captures","fixtures"):
                    if (BUILD/name).exists():
                        shutil.copytree(BUILD/name,root/name)
                for name in ("installed-run.json","installed-consumer.json","original-game-evidence.json",
                             "appkit-evidence.json","libvirtuasaturn.a"):
                    if (BUILD/name).exists():
                        shutil.copyfile(BUILD/name,root/name)
                for source in [BUILD/"CMakeCache.txt",BUILD/"CMakeFiles/virtuasaturn.dir/flags.make",
                               *(BUILD/"CMakeFiles").glob("*/CMakeCCompiler.cmake")]:
                    destination=root/source.relative_to(BUILD)
                    destination.parent.mkdir(parents=True,exist_ok=True)
                    shutil.copyfile(source,destination)
                def validate():
                    return installed.validate_evidence(root,marker["mode"],"all")
                validate()
                # Change the actual template bytes used by the current-source
                # comparison, keeping the retained report untouched.
                source_root=root/"current-source"
                for name in json.loads((root/"installed-consumer.json").read_bytes())["sources"]:
                    if not name.startswith("build/"):
                        destination=source_root/name
                        destination.parent.mkdir(parents=True,exist_ok=True)
                        shutil.copyfile(installed.ROOT/name,destination)
                with patch.object(installed,"ROOT",source_root):
                    validate()
                    template=source_root/"cmake/VirtuaSaturnConfig.cmake.in"
                    template.write_bytes(template.read_bytes()+b"\n# changed package template\n")
                    with self.assertRaisesRegex(ValueError,"evidence_sources"):
                        validate()
                with self.assertRaises(ValueError):
                    installed.validate_evidence(root,marker["mode"],"all",owner=-1)
                baseline=(root/"installed-consumer.json").read_bytes()
                for mutation in (lambda p:p.update(run_id="stale"), lambda p:p.update(mode="wrong"),
                        lambda p:p.update(status="skip"),lambda p:p.pop("original_game"),
                        lambda p:p["build_contract"].update(consumer_instrumented=not (marker["mode"]=="sanitize")),
                        lambda p:p["original_game"].update(sha256="0"*64),
                        lambda p:p["sources"].update({"src/core.c":"0"*64}),
                        lambda p:p.pop("audio_public"),
                        *(([lambda p:p.pop("appkit_background")]) if sys.platform=="darwin" else [])):
                    report=json.loads(baseline)
                    mutation(report)
                    (root/"installed-consumer.json").write_text(json.dumps(report))
                    with self.assertRaises((ValueError,KeyError)):
                        validate()
                (root/"installed-consumer.json").write_bytes(baseline)
                for name in ("installed-consumer.json","installed-run.json","original-game-evidence.json",
                             "installed-artifacts/header","installed-artifacts/original_game_contract",
                             *["installed-artifacts/"+name for name in sorted(installed.PACKAGE_METADATA)],
                             *((["appkit-evidence.json","appkit-captures/initial.png"]) if sys.platform=="darwin" else [])):
                    path=root/name
                    data=path.read_bytes()
                    path.unlink()
                    with self.assertRaises((ValueError,KeyError,OSError)):
                        validate()
                    path.write_bytes(data+b"corrupted")
                    with self.assertRaises((ValueError,KeyError,OSError)):
                        validate()
                    path.write_bytes(data)
                validate()


if __name__ == "__main__":
    unittest.main()
