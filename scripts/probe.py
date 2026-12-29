#!/usr/bin/env python3
"""Operator driver for the private retail boot probe (Phase 69, BOOT-01).

Reads an owner-supplied descriptor, verifies the BIOS and disc digests host-side
before the machine runs, invokes the opt-in `virtuasaturn-probe` binary twice
through a bounded collector, compares the two records byte-for-byte and prints
one summary line. The real BIOS and disc stay on the owner's machine; nothing
here writes a record into the public repository.

Modes:
    --static-check
        Pure source scan: the probe is absent from HEADLESS/REQUIRED/NATIVE,
        install, the release tarball and the public header, and the headless
        gate still selects 71 tests.
    --self-test --probe PATH
        Authored synthetic fixture only. No protected content.
    --run --descriptor PATH --probe PATH [--record PATH] [--timeout SECONDS]
        [--trace-on-chip]
        The owner run. Requires VS_RETAIL_BIOS and VS_RETAIL_DISC in the
        environment. `--trace-on-chip` requests the opt-in discovery record.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import stat
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from bounded_process import bounded_read, collect  # noqa: E402

DESCRIPTOR_LIMIT = 1024 * 1024
RECORD_LIMIT = 1024 * 1024
DISC_BIN_LIMIT = 4 * 1024 * 1024 * 1024
BIOS_SIZE = 524288
SECTOR_BYTES = 2352
DEFAULT_TIMEOUT = 120
DIGEST_PATTERN = re.compile(r"^[0-9a-f]{64}$")
FILE_PATTERN = re.compile(r'^FILE\s+"([^"]+)"\s+BINARY\s*$', re.IGNORECASE)
# Match every TRACK line so an unsupported type is a typed refusal rather than
# a silently ignored directive whose INDEX 01 lands on the previous track.
TRACK_PATTERN = re.compile(r"^TRACK\s+(\d+)\s+(\S+)\s*$", re.IGNORECASE)
INDEX_PATTERN = re.compile(r"^INDEX\s+(\d+)\s+(\d+):(\d+):(\d+)\s*$", re.IGNORECASE)


class Refusal(Exception):
    """A typed refusal with a stable code; no probe is launched."""


def refuse(code):
    raise Refusal(code)


def require(condition, code):
    """Raise a typed refusal unless `condition` holds."""
    if not condition:
        refuse(code)


def is_integer(value):
    return isinstance(value, int) and not isinstance(value, bool)


def read_descriptor(path):
    return read_regular_bounded(path, DESCRIPTOR_LIMIT,
                                "descriptor_limit", "descriptor_unreadable")


def normalize_descriptor(descriptor):
    """Normalise the owner and driver descriptor shapes to one canonical dict.

    The owner shape nests `probe`, `firmware` and `media`; the driver shape
    carries the same facts at the top level. Both become the canonical dict
    `parse_descriptor` already validates, so `gate()` and the digest
    comparisons stay single-sourced. The owner shape may omit `schema_version`
    (defaulting to 1) and must supply `media.bin_sha256`; a missing digest is
    refused as `descriptor_disc_bin_sha256` by the canonical check below.
    """
    require(isinstance(descriptor, dict), "descriptor_object")
    if not any(key in descriptor for key in ("probe", "firmware", "media")):
        return descriptor
    probe = descriptor.get("probe")
    probe = probe if isinstance(probe, dict) else {}
    firmware = descriptor.get("firmware")
    firmware = firmware if isinstance(firmware, dict) else {}
    media = descriptor.get("media")
    media = media if isinstance(media, dict) else {}

    def pick(name):
        if name in descriptor:
            return descriptor[name]
        return probe.get(name)

    if isinstance(descriptor.get("bios"), dict):
        bios = descriptor["bios"]
    else:
        bios = {"sha256": firmware.get("sha256"), "size": firmware.get("bytes")}

    if isinstance(descriptor.get("disc"), dict):
        disc = descriptor["disc"]
    else:
        tracks = media.get("track_count")
        if tracks is None:
            raw_tracks = media.get("tracks")
            if isinstance(raw_tracks, list):
                tracks = len(raw_tracks)
            elif is_integer(raw_tracks):
                tracks = raw_tracks
        disc = {
            "bin_sha256": media.get("bin_sha256"),
            "sector_bytes": media.get("sector_size"),
        }
        if tracks is not None:
            disc["tracks"] = tracks

    return {
        "schema_version": descriptor.get("schema_version", 1),
        "max_frames": pick("max_frames"),
        "start": pick("start"),
        "stop_on_first_fault": pick("stop_on_first_fault"),
        "bios": bios,
        "disc": disc,
    }


def parse_descriptor(raw):
    try:
        descriptor = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        refuse("descriptor_json")
    descriptor = normalize_descriptor(descriptor)
    require(isinstance(descriptor, dict), "descriptor_object")
    require(is_integer(descriptor.get("schema_version")) and
            descriptor["schema_version"] == 1, "descriptor_schema_version")
    require(is_integer(descriptor.get("max_frames")) and
            1 <= descriptor["max_frames"] <= 4096, "descriptor_max_frames")
    require(descriptor.get("start") == "reset", "descriptor_start")
    require(descriptor.get("stop_on_first_fault") is True, "descriptor_stop_on_first_fault")
    bios = descriptor.get("bios")
    require(isinstance(bios, dict), "descriptor_bios")
    require(isinstance(bios.get("sha256"), str) and
            DIGEST_PATTERN.fullmatch(bios["sha256"]) is not None, "descriptor_bios_sha256")
    require(is_integer(bios.get("size")) and bios["size"] == BIOS_SIZE, "descriptor_bios_size")
    disc = descriptor.get("disc")
    require(isinstance(disc, dict), "descriptor_disc")
    require(isinstance(disc.get("bin_sha256"), str) and
            DIGEST_PATTERN.fullmatch(disc["bin_sha256"]) is not None,
            "descriptor_disc_bin_sha256")
    require(is_integer(disc.get("sector_bytes")) and disc["sector_bytes"] == SECTOR_BYTES,
            "descriptor_disc_sector_bytes")
    if "tracks" in disc:
        require(is_integer(disc["tracks"]) and disc["tracks"] >= 1,
                "descriptor_disc_tracks")
    # `never_record` is accepted when present; unknown keys are ignored.
    return descriptor


def open_regular(path):
    # O_NONBLOCK keeps opening a FIFO from waiting for a writer. No O_NOFOLLOW:
    # a symlink to a regular file is accepted, matching the resolved BIOS path,
    # the C probe and the repository's other bounded readers; the fstat type
    # check applies to the descriptor actually opened.
    flags = os.O_RDONLY
    if hasattr(os, "O_NONBLOCK"):
        flags |= os.O_NONBLOCK
    return os.open(str(path), flags)


def read_regular_bounded(path, limit, limit_code, not_regular_code):
    """Read at most `limit` bytes from a regular file; refuse a FIFO/device.

    O_NONBLOCK keeps opening a FIFO from waiting for a writer, and the fstat
    type check refuses it before any read, matching the C probe's contract.
    """
    try:
        descriptor = open_regular(path)
    except OSError:
        refuse(not_regular_code)
    try:
        info = os.fstat(descriptor)
        require(stat.S_ISREG(info.st_mode), not_regular_code)
        require(info.st_size <= limit, limit_code)
        data = bytearray()
        while len(data) <= limit:
            chunk = os.read(descriptor, limit + 1 - len(data))
            if not chunk:
                break
            data.extend(chunk)
        require(len(data) <= limit, limit_code)
        return bytes(data)
    finally:
        os.close(descriptor)


def digest_regular_file(path, not_regular_code, expected_size=None,
                        size_multiple=None, limit=None, copy_to=None):
    try:
        descriptor = open_regular(path)
    except OSError:
        refuse(not_regular_code)
    try:
        info = os.fstat(descriptor)
        require(stat.S_ISREG(info.st_mode), not_regular_code)
        size = info.st_size
        if expected_size is not None:
            require(size == expected_size, "bios_size")
        if size_multiple is not None:
            require(size > 0 and size % size_multiple == 0, "disc_bin_size")
        if limit is not None:
            require(size <= limit, "disc_bin_size")
        digest = hashlib.sha256()
        # copy_to receives exactly the bytes that were hashed, so the child can
        # run against verified content even if the source path changes later.
        sink = open(copy_to, "wb") if copy_to is not None else None
        try:
            remaining = size
            while remaining > 0:
                chunk = os.read(descriptor, min(1 << 20, remaining))
                if not chunk:
                    break
                digest.update(chunk)
                if sink is not None:
                    sink.write(chunk)
                remaining -= len(chunk)
            if sink is not None:
                sink.flush()
                os.fsync(sink.fileno())
        finally:
            if sink is not None:
                sink.close()
        return digest.hexdigest(), size
    finally:
        os.close(descriptor)


def track_kind(token):
    """Map a cue TRACK type to the served kind, or None when unsupported.

    Only MODE1/2352 (data) and AUDIO are served; MODE2/2352, MODE1/2048, CDG
    and every other type are refused so their INDEX 01 cannot corrupt the
    preceding track's start LBA.
    """
    token = token.upper()
    if token == "MODE1/2352":
        return "MODE1"
    if token == "AUDIO":
        return "AUDIO"
    return None


def read_cue(path):
    raw = read_regular_bounded(path, DESCRIPTOR_LIMIT,
                               "cue_limit", "cue_unreadable")
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError:
        refuse("cue_encoding")

    files = []
    indices = []
    tracks = []
    for line in text.splitlines():
        line = line.strip()
        if not line:
            continue
        match = FILE_PATTERN.fullmatch(line)
        if match:
            files.append(match.group(1))
            continue
        match = TRACK_PATTERN.fullmatch(line)
        if match:
            kind = track_kind(match.group(2))
            require(kind is not None, "cue_track_type")
            tracks.append({"type": kind, "start_lba": None})
            indices.append([])
            continue
        match = INDEX_PATTERN.fullmatch(line)
        if match:
            require(bool(indices), "cue_index_without_track")
            number = int(match.group(1))
            minutes = int(match.group(2))
            seconds = int(match.group(3))
            frames = int(match.group(4))
            require(minutes <= 99 and seconds <= 59 and frames <= 74, "cue_index_format")
            if number == 1:
                lba = ((minutes * 60) + seconds) * 75 + frames
                indices[-1].append(lba)
                tracks[-1]["start_lba"] = lba
            continue
        # PREGAP, POSTGAP, REM, FLAGS and other directives are ignored.

    require(len(files) != 0, "cue_file_missing")
    require(len(files) == 1, "cue_multiple_files")
    require(bool(indices), "cue_track_missing")
    require(all(track_indices for track_indices in indices), "cue_index_missing")
    require(all(track["start_lba"] is not None for track in tracks),
            "cue_index_missing")
    return (files[0], len(tracks),
            [lba for track in indices for lba in track], tracks)


def gate(descriptor, copy_dir=None):
    """Verify the descriptor and BIOS/disc digests before any probe launch.

    The BIOS is digest-checked and, when copy_dir is given, copied to a private
    path that the child reads. The disc bin is digest-checked, but the resolved
    original bin_path is returned and re-opened by path. The cue is read for
    track layout, not digest-checked. The pinned core is hashed by the capture
    driver and then loaded from the same path. No path is held open across its
    digest check, so a file that changes between the check and the open is not
    detected here.
    """
    bios_env = os.environ.get("VS_RETAIL_BIOS")
    require(bool(bios_env), "bios_env_missing")
    disc_env = os.environ.get("VS_RETAIL_DISC")
    require(bool(disc_env), "disc_env_missing")

    bios_path = Path(bios_env).resolve()
    verified_bios = Path(copy_dir) / "bios.bin" if copy_dir is not None else None
    try:
        bios_digest, _ = digest_regular_file(bios_path, "bios_not_regular",
                                             expected_size=BIOS_SIZE,
                                             copy_to=verified_bios)
    except OSError:
        refuse("bios_read_failed")
    require(bios_digest == descriptor["bios"]["sha256"], "digest_mismatch bios")

    # Resolve so a symlinked cue reads its sibling bin from the target's
    # directory, matching how the BIOS path is resolved before hashing.
    cue_path = Path(disc_env).resolve()
    bin_name, track_count, indices, tracks = read_cue(cue_path)
    bin_path = (cue_path.parent / bin_name).resolve()
    bin_digest, bin_size = digest_regular_file(bin_path, "disc_bin_not_regular",
                                               size_multiple=SECTOR_BYTES,
                                               limit=DISC_BIN_LIMIT)
    require(bin_digest == descriptor["disc"]["bin_sha256"], "digest_mismatch disc")

    sectors = bin_size // SECTOR_BYTES
    require(all(lba < sectors for lba in indices), "cue_track_out_of_bounds")
    if "tracks" in descriptor["disc"]:
        require(descriptor["disc"]["tracks"] == track_count, "cue_track_count")
    return (verified_bios if verified_bios is not None else bios_path), bin_path, tracks


def collect_records(probe_path, descriptor_path, timeout, discovery=False):
    raw = read_descriptor(descriptor_path)
    descriptor = parse_descriptor(raw)
    descriptor_digest = hashlib.sha256(raw).hexdigest()

    records = []
    with tempfile.TemporaryDirectory(prefix="vs-retail-probe-") as temp:
        # The child reads this private copy of the verified bytes, not the
        # owner path that was hashed.
        bios_path, bin_path, tracks = gate(descriptor, temp)
        for index in range(2):
            record_file = Path(temp) / ("record-%d.json" % index)
            argv = [
                str(probe_path),
                "--bios", str(bios_path),
                "--descriptor-digest", descriptor_digest,
                "--max-frames", str(descriptor["max_frames"]),
                "--disc", str(bin_path),
                "--record", str(record_file),
            ]
            for track in tracks:
                argv.extend(["--track", "%s:%d" % (track["type"], track["start_lba"])])
            if discovery:
                argv.append("--trace-on-chip")
            result = collect(argv, deadline=timeout)
            require(result["error"] is None, "probe_collector_error")
            require(not result["timed_out"], "probe_timeout")
            require(not result["stdout_truncated"] and
                    not result["stderr_truncated"], "probe_output_limit")
            require(result["reaped"], "probe_not_reaped")
            if result["return_code"] != 0:
                # The probe refuses a discovery record that cannot fit its
                # shared 1 MiB cap with a stable token; surface it as the same
                # typed refusal the driver uses for an oversized record.
                if b"record_capacity" in result["stderr"]:
                    refuse("record_limit")
                refuse("probe_failed")
            try:
                records.append(bounded_read(record_file, RECORD_LIMIT))
            except ValueError:
                refuse("record_limit")
            except OSError:
                refuse("record_unreadable")
    return records, descriptor


def is_within(child, parent):
    try:
        child.relative_to(parent)
        return True
    except ValueError:
        return False


def resolve_record_path(path):
    resolved = Path(path).resolve()
    root = ROOT.resolve()
    planning = (root / ".planning").resolve()
    if is_within(resolved, root) and not is_within(resolved, planning):
        refuse("record_path_inside_repository")
    return resolved


def progress_observations(record):
    """Report the three progress observations separately from one probe record.

    A normal record carries no discovery fields, so all three are
    observed:false with a null value. The boot-valid gate is enforced here as
    well as in C: a game-owned frame is observed only when cd_boot.valid is true
    and the raw field is non-null, so a non-null value on an invalid boot sector
    is never reported as observed. The record may come from disk (the cross-disc
    modes read operator-supplied records), so the two `cd_boot` fields this
    function reads are type-checked at that trust boundary: a crafted
    `valid: "false"` or a non-integer `first_command` is a typed refusal rather
    than a truthy value.
    """
    cd_boot = record.get("cd_boot")
    discovery = isinstance(cd_boot, dict)
    if discovery:
        valid = cd_boot.get("valid")
        first_command = cd_boot.get("first_command")
        require(isinstance(valid, bool), "record_schema")
        require(first_command is None or is_integer(first_command),
                "record_schema")
    else:
        valid = None
        first_command = None
    game_owned = record.get("first_game_owned_frame")
    game_owned_observed = bool(discovery and valid and game_owned is not None)
    return {
        "boot_sector_valid": {"observed": discovery, "value": valid},
        "cd_command_observed": {
            "observed": discovery,
            "value": (first_command is not None) if discovery else None,
        },
        "first_game_owned_frame": {
            "observed": game_owned_observed,
            "value": game_owned if game_owned_observed else None,
        },
    }


def run_probe(probe_path, descriptor_path, record_path=None,
              timeout=DEFAULT_TIMEOUT, emit_summary=True, discovery=False):
    destination = resolve_record_path(record_path) if record_path is not None else None
    records, _ = collect_records(probe_path, descriptor_path, timeout, discovery)
    require(records[0] == records[1], "two_run_mismatch")
    if destination is not None:
        try:
            destination.write_bytes(records[0])
        except OSError:
            refuse("record_write_failed")
    try:
        record = json.loads(records[0].decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        refuse("record_json")
    require(isinstance(record, dict), "record_schema")
    for key in ("outcome", "reset_pc", "reset_sp", "ticks"):
        require(key in record, "record_schema")
    if emit_summary:
        print("probe: pass outcome=%s reset_pc=%s reset_sp=%s ticks=%s" % (
            record["outcome"], record["reset_pc"], record["reset_sp"], record["ticks"]))
        if discovery:
            print("probe progress: " + json.dumps(
                progress_observations(record), sort_keys=True,
                separators=(",", ":")))
    return record


def load_python_module(name, path):
    spec = importlib.util.spec_from_file_location(name, Path(path))
    require(spec is not None and spec.loader is not None, "module_load")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def static_check(root):
    """Pure source scan proving the probe is absent from every automated selection."""
    root = Path(root).resolve()
    tag = hashlib.sha256(str(root).encode("utf-8")).hexdigest()[:16]

    check_module = load_python_module("vs_check_" + tag, root / "scripts" / "check.py")
    require(len(check_module.HEADLESS) == 71, "headless_count")
    for name in ("HEADLESS", "REQUIRED", "NATIVE"):
        require("virtuasaturn-probe" not in getattr(check_module, name), "probe_selection")

    cmake_path = root / "CMakeLists.txt"
    require(cmake_path.is_file(), "cmake_missing")
    cmake = cmake_path.read_text(encoding="utf-8")
    option_lines = [line for line in cmake.splitlines()
                    if "option(VS_ENABLE_RETAIL_PROBE" in line]
    require(len(option_lines) == 1 and "OFF" in option_lines[0], "cmake_probe_option")
    require("add_executable(virtuasaturn-probe src/retail.c)" in cmake,
            "cmake_probe_target")
    added = re.search(r"target_sources\(virtuasaturn-probe PRIVATE\s([^)]*)\)",
                      cmake)
    require(added is not None and
            set(PROBE_SOURCES) <= set(added.group(1).split()),
            "cmake_probe_sources")
    require(not any("add_test(" in line and "probe" in line
                    for line in cmake.splitlines()), "cmake_probe_test")
    require(not any("install(TARGETS virtuasaturn-probe" in line
                    for line in cmake.splitlines()), "cmake_probe_install")

    release_module = load_python_module("vs_release_" + tag,
                                        root / "scripts" / "verify_release.py")
    require(len(release_module.MEMBERS) == 12, "release_members")
    require(not any("probe" in member for member in release_module.MEMBERS),
            "release_probe_member")

    header = (root / "include" / "virtuasaturn" / "core.h").read_text(encoding="utf-8")
    require("VS_RETAIL" not in header, "public_header_retail")
    require("vs_retail_" not in header, "public_header_retail")
    require("VS_ENABLE_RETAIL_PROBE" not in header, "public_header_retail")
    require("VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH = 12" in header,
            "public_header_breadth")

    headless = (root / "src" / "headless.c").read_text(encoding="utf-8")
    require(headless.count("--profile 5|6|7|9|10|11|12") == 2, "headless_source_pin")
    require("parsed != 12U" in headless, "headless_source_pin")
    require("vs_retail_" not in headless, "headless_source_retail")
    require("virtuasaturn-probe" not in headless, "headless_source_retail")

    probe_source = (root / "scripts" / "probe.py").read_text(encoding="utf-8")
    test_marker = "add_test("
    target_marker = "virtuasaturn-probe"
    require(not any(test_marker in line and target_marker in line
                    for line in probe_source.splitlines()), "probe_registers_test")


def load_encoder():
    path = ROOT / "tests" / "fixtures" / "retail-probe" / "encode.py"
    return load_python_module("vs_retail_probe_encode", path)


def build_exception_image(opcode):
    """Build a 512 KiB image whose reset fetch executes `opcode` at 0x100.

    The invalid-opcode vector (VBR+0x10) and TRAPA #4 (VBR + 4*4) both read the
    handler long at 0x10, which points at a SLEEP at 0x104. The record therefore
    proves the retail exception frame was entered: it stalls for an interrupt
    instead of recording a data fault at the readable vector address.
    """
    image = bytearray(BIOS_SIZE)
    image[0:4] = (0x00000100).to_bytes(4, "big")
    image[4:8] = (0x06010000).to_bytes(4, "big")
    image[0x10:0x14] = (0x00000104).to_bytes(4, "big")
    image[0x100:0x102] = opcode.to_bytes(2, "big")
    image[0x104:0x106] = (0x001B).to_bytes(2, "big")  # SLEEP
    return bytes(image)


def write_fixture(root, max_frames=1, bios_sha256=None, bin_sha256=None,
                  index_lba=0, include_max_frames=True, bios_image=None,
                  shape="driver", include_bin_sha256=True, variant=0):
    """Write the authored synthetic BIOS, a 2352-byte bin, a cue and a descriptor.

    `shape` selects the descriptor form: the driver shape (top-level keys) or
    the owner shape (`probe`, `firmware`, `media`, no `schema_version`).
    `variant` folds into the deterministic disc expression so a second authored
    descriptor differs in its disc bytes and `bin_sha256`; the default 0 is
    byte-identical to the original fixture.
    """
    root = Path(root)
    if bios_image is None:
        encoder = load_encoder()
        bios = encoder.encode(ROOT / "tests" / "fixtures" / "retail-probe" / "program.s")
    else:
        bios = bytes(bios_image)
    bios_path = root / "bios.bin"
    bios_path.write_bytes(bios)

    disc = bytes(((index * 37) + 11 + variant) % 256
                 for index in range(SECTOR_BYTES))
    bin_path = root / "disc.bin"
    bin_path.write_bytes(disc)

    minutes, remainder = divmod(index_lba, 75 * 60)
    seconds, frames = divmod(remainder, 75)
    cue_path = root / "disc.cue"
    cue_path.write_text(
        'FILE "disc.bin" BINARY\n'
        "  TRACK 01 MODE1/2352\n"
        "    INDEX 01 %02d:%02d:%02d\n" % (minutes, seconds, frames),
        encoding="utf-8")

    if shape == "owner":
        descriptor = {
            "probe": {
                "max_frames": max_frames,
                "start": "reset",
                "stop_on_first_fault": True,
            },
            "firmware": {
                "name": "authored-synthetic-bios",
                "bytes": len(bios),
                "sha256": hashlib.sha256(bios).hexdigest(),
            },
            "media": {
                "bin": "disc.bin",
                "bin_bytes": len(disc),
                "sector_size": SECTOR_BYTES,
                "track_count": 1,
                "bin_sha256": hashlib.sha256(disc).hexdigest(),
            },
        }
        if not include_max_frames:
            del descriptor["probe"]["max_frames"]
        if bios_sha256 is not None:
            descriptor["firmware"]["sha256"] = bios_sha256
        if not include_bin_sha256:
            del descriptor["media"]["bin_sha256"]
        elif bin_sha256 is not None:
            descriptor["media"]["bin_sha256"] = bin_sha256
    else:
        descriptor = {
            "schema_version": 1,
            "max_frames": max_frames,
            "start": "reset",
            "stop_on_first_fault": True,
            "bios": {"sha256": hashlib.sha256(bios).hexdigest(), "size": len(bios)},
            "disc": {
                "bin_sha256": hashlib.sha256(disc).hexdigest(),
                "sector_bytes": SECTOR_BYTES,
                "tracks": 1,
            },
        }
        if not include_max_frames:
            del descriptor["max_frames"]
        if bios_sha256 is not None:
            descriptor["bios"]["sha256"] = bios_sha256
        if bin_sha256 is not None:
            descriptor["disc"]["bin_sha256"] = bin_sha256
    descriptor_path = root / "probe.json"
    descriptor_path.write_text(json.dumps(descriptor, indent=2, sort_keys=True) + "\n",
                               encoding="utf-8")
    return bios_path, bin_path, cue_path, descriptor_path


def use_environment(bios_path, cue_path):
    saved = {name: os.environ.get(name) for name in ("VS_RETAIL_BIOS", "VS_RETAIL_DISC")}
    os.environ["VS_RETAIL_BIOS"] = str(bios_path)
    os.environ["VS_RETAIL_DISC"] = str(cue_path)
    return saved


def restore_environment(saved):
    for name, value in saved.items():
        if value is None:
            os.environ.pop(name, None)
        else:
            os.environ[name] = value


SENTINEL_PROBE = Path("/nonexistent/virtuasaturn-probe-sentinel")
# Sources the probe target lists beside src/retail.c.
PROBE_SOURCES = (
    "src/retail_selftest_cd.c",
    "src/retail_selftest_onchip.c",
    "src/retail_selftest_scu.c",
    "src/retail_selftest_smpc.c",
)
GUARDED_FILES = (
    "scripts/check.py",
    "CMakeLists.txt",
    "scripts/verify_release.py",
    "include/virtuasaturn/core.h",
    "src/headless.c",
    "scripts/probe.py",
)
STATIC_HELPERS = (
    "tests/interaction_record.py",
    "tests/bounded_process.py",
    "tests/installed_consumer.py",
)


def expect_refusal(expected, function, *args, **kwargs):
    try:
        function(*args, **kwargs)
    except Refusal as error:
        require(str(error) == expected, "control_wrong_code")
        return
    require(False, "control_not_refused")


def control_positive(probe_path):
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(temp)
        saved = use_environment(bios_path, cue_path)
        try:
            record = run_probe(probe_path, descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)

    require(record["reset_pc"] == 256, "self_test_reset_pc")
    require(record["reset_sp"] == 100728832, "self_test_reset_sp")
    require(record["outcome"] == "first_fault", "self_test_outcome")
    first_fault = record.get("first_fault")
    require(isinstance(first_fault, dict), "self_test_first_fault")
    require(first_fault.get("stage") == "on_chip", "self_test_stage")
    require(first_fault.get("tick") == 1, "self_test_tick")
    require(first_fault.get("address") == 0xFFFFFFB4, "self_test_address")


def control_exception_entry(probe_path):
    # CR-02: a retail invalid opcode and TRAPA must enter the modeled exception
    # frame, not record an out-of-map data fault at the readable vector address.
    for name, opcode in (("invalid_opcode", 0xFFFF), ("trapa", 0xC304)):
        with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
            bios_path, _, cue_path, descriptor_path = write_fixture(
                temp, bios_image=build_exception_image(opcode))
            saved = use_environment(bios_path, cue_path)
            try:
                record = run_probe(probe_path, descriptor_path, emit_summary=False)
            finally:
                restore_environment(saved)
        require(record["outcome"] == "stall",
                "self_test_exception_outcome " + name)
        require(record["first_fault"] is None,
                "self_test_exception_fault " + name)
        require(record["stall"]["pending_device"] == "interrupt",
                "self_test_exception_pending " + name)
        require(record["stall"]["last_pc"] == 0x106,
                "self_test_exception_last_pc " + name)


def control_bios_digest():
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(
            temp, bios_sha256="0" * 64)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("digest_mismatch bios", run_probe, SENTINEL_PROBE,
                           descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)


def control_owner_shape(probe_path):
    # The owner shape (probe/firmware/media, no schema_version) parses through
    # the same canonical dict and reaches the same first fault.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(temp, shape="owner")
        saved = use_environment(bios_path, cue_path)
        try:
            record = run_probe(probe_path, descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)
    require(record["outcome"] == "first_fault", "self_test_owner_outcome")
    first_fault = record.get("first_fault")
    require(isinstance(first_fault, dict), "self_test_owner_first_fault")
    require(first_fault.get("stage") == "on_chip", "self_test_owner_stage")
    require(first_fault.get("address") == 0xFFFFFFB4, "self_test_owner_address")


def control_owner_missing_bin_digest():
    # The owner shape must supply media.bin_sha256; the canonical check refuses
    # before the gate or any probe launch.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(
            temp, shape="owner", include_bin_sha256=False)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("descriptor_disc_bin_sha256", run_probe, SENTINEL_PROBE,
                           descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)


def control_owner_wrong_bin_digest():
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(
            temp, shape="owner", bin_sha256="0" * 64)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("digest_mismatch disc", run_probe, SENTINEL_PROBE,
                           descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)


def control_owner_missing_max_frames():
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(
            temp, shape="owner", include_max_frames=False)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("descriptor_max_frames", run_probe, SENTINEL_PROBE,
                           descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)


def control_disc_digest():
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(
            temp, bin_sha256="0" * 64)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("digest_mismatch disc", run_probe, SENTINEL_PROBE,
                           descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)


def control_missing_max_frames():
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(
            temp, include_max_frames=False)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("descriptor_max_frames", run_probe, SENTINEL_PROBE,
                           descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)


def control_max_frames_bounds():
    for value in (0, 4097):
        with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
            bios_path, _, cue_path, descriptor_path = write_fixture(
                temp, max_frames=value)
            saved = use_environment(bios_path, cue_path)
            try:
                expect_refusal("descriptor_max_frames", run_probe, SENTINEL_PROBE,
                               descriptor_path, emit_summary=False)
            finally:
                restore_environment(saved)


def control_cue_out_of_bounds():
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(temp, index_lba=2)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("cue_track_out_of_bounds", run_probe, SENTINEL_PROBE,
                           descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)


def control_cue_unsupported_track():
    # WR-01: an unsupported TRACK type must be a typed refusal, not a silently
    # ignored line whose INDEX 01 rewrites the previous track's start LBA.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        _, _, cue_path, _ = write_fixture(temp)
        cue_path.write_text(
            'FILE "disc.bin" BINARY\n'
            "  TRACK 01 MODE1/2352\n"
            "    INDEX 01 00:00:00\n"
            "  TRACK 02 MODE2/2352\n"
            "    INDEX 01 00:02:00\n",
            encoding="utf-8")
        expect_refusal("cue_track_type", read_cue, cue_path)


def control_directory_bios():
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        _, _, cue_path, descriptor_path = write_fixture(temp)
        saved = use_environment(temp, cue_path)
        try:
            expect_refusal("bios_not_regular", run_probe, SENTINEL_PROBE,
                           descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)


def control_symlink_and_fifo(probe_path):
    # WR-09: a symlinked descriptor and cue are accepted (matching the resolved
    # BIOS path and the C probe's symlink-tolerant reader); a FIFO is still a
    # typed refusal for both.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        temp = Path(temp)
        bios_path, _, cue_path, descriptor_path = write_fixture(temp)
        linked = temp / "linked"
        linked.mkdir()
        linked_cue = linked / "disc.cue"
        linked_cue.symlink_to(cue_path)
        linked_descriptor = linked / "probe.json"
        linked_descriptor.symlink_to(descriptor_path)
        saved = use_environment(bios_path, linked_cue)
        try:
            record = run_probe(probe_path, linked_descriptor, emit_summary=False)
        finally:
            restore_environment(saved)
        require(record["outcome"] == "first_fault", "self_test_symlink_outcome")

        if hasattr(os, "mkfifo"):
            fifo_descriptor = temp / "descriptor.fifo"
            os.mkfifo(fifo_descriptor)
            expect_refusal("descriptor_unreadable", read_descriptor, fifo_descriptor)
            fifo_cue = temp / "cue.fifo"
            os.mkfifo(fifo_cue)
            expect_refusal("cue_unreadable", read_cue, fifo_cue)


def control_missing_record():
    # A probe that exits 0 without writing a record must be a typed refusal,
    # not an uncaught FileNotFoundError from the driver.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(temp)
        probe = Path(temp) / "empty-probe"
        probe.write_text("#!%s\nimport sys\nsys.exit(0)\n" % sys.executable,
                         encoding="utf-8")
        probe.chmod(0o755)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("record_unreadable", run_probe, probe,
                           descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)


def control_two_run_identical(probe_path):
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(temp)
        saved = use_environment(bios_path, cue_path)
        try:
            records, _ = collect_records(probe_path, descriptor_path, DEFAULT_TIMEOUT)
        finally:
            restore_environment(saved)
    require(records[0] == records[1], "two_run_mismatch")


def control_fixture_variant(probe_path):
    # A second authored descriptor differs in its disc bytes and digest, so the
    # cross-disc fallback compares a real pair, and both variants still run.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        temp = Path(temp)
        first = temp / "first"
        second = temp / "second"
        first.mkdir()
        second.mkdir()
        bios_a, _, cue_a, descriptor_a = write_fixture(first, variant=0)
        bios_b, _, cue_b, descriptor_b = write_fixture(second, variant=1)
        require((first / "disc.bin").read_bytes() !=
                (second / "disc.bin").read_bytes(),
                "self_test_fixture_variant_bytes")
        first_descriptor = json.loads(descriptor_a.read_text(encoding="utf-8"))
        second_descriptor = json.loads(descriptor_b.read_text(encoding="utf-8"))
        require(first_descriptor["disc"]["bin_sha256"] !=
                second_descriptor["disc"]["bin_sha256"],
                "self_test_fixture_variant_digest")
        for bios_path, cue_path, descriptor_path in (
                (bios_a, cue_a, descriptor_a),
                (bios_b, cue_b, descriptor_b)):
            saved = use_environment(bios_path, cue_path)
            try:
                record = run_probe(probe_path, descriptor_path,
                                   emit_summary=False)
            finally:
                restore_environment(saved)
            require(record["outcome"] == "first_fault",
                    "self_test_fixture_variant_run")


def control_discovery(probe_path):
    # The fixture reads the unmodelled 0xFFFFFFB4 longword, so a discovery run
    # names it and stubs it, while the normal run keeps the exact 13-key record.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(temp)
        saved = use_environment(bios_path, cue_path)
        try:
            records, _ = collect_records(probe_path, descriptor_path,
                                         DEFAULT_TIMEOUT, discovery=True)
            normal = run_probe(probe_path, descriptor_path, emit_summary=False)
        finally:
            restore_environment(saved)
    require(records[0] == records[1], "two_run_mismatch")
    try:
        record = json.loads(records[0].decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        refuse("record_json")
    require(record.get("discovery") is True, "self_test_discovery_flag")
    entries = record.get("on_chip")
    require(isinstance(entries, list) and len(entries) == 1,
            "self_test_discovery_entries")
    entry = entries[0]
    require(isinstance(entry, dict), "self_test_discovery_entry")
    require(entry.get("address") == 0xFFFFFFB4, "self_test_discovery_address")
    require(entry.get("width") == 4, "self_test_discovery_width")
    require(entry.get("write") is False, "self_test_discovery_write")
    # The on-chip fixture touches no SCU, VDP2, SMPC or CD window, so every
    # appended array is empty and the nine discovery keys stay in append order.
    require(record.get("scu") == [], "self_test_discovery_scu")
    require(record.get("vdp2") == [], "self_test_discovery_vdp2")
    require(record.get("smpc") == [], "self_test_discovery_smpc")
    require(record.get("smpc_commands") == [], "self_test_discovery_smpc_commands")
    require(record.get("cd") == [], "self_test_discovery_cd")
    require(record.get("cd_commands") == [], "self_test_discovery_cd_commands")
    stall = record.get("stall")
    require(isinstance(stall, dict), "self_test_discovery_stall")
    require(record.get("cd_boot") == {
        "fad": 150,
        "valid": False,
        "load_pc": 0,
        "entry_pc": stall.get("last_pc"),
        "first_command": None,
        "first_command_tick": None,
    }, "self_test_discovery_cd_boot")
    # The typed reset states are derived from the SMPC flags: the fixture issues
    # no SNDON/SSHON, so only the master is running.
    require(record.get("cpus") == {"master": "running", "slave": "held",
                                   "m68k": "held"},
            "self_test_discovery_cpus")
    require(list(record)[-11:] ==
            ["on_chip", "scu", "vdp2", "smpc", "smpc_commands",
             "cd", "cd_commands", "cd_boot", "cpus", "frames",
             "first_game_owned_frame"],
            "self_test_discovery_order")
    frames = record.get("frames")
    require(isinstance(frames, list) and frames, "self_test_discovery_frames")
    frame_keys = ["index", "tick", "pc", "sp", "sr", "workram_low_sha256",
                  "workram_high_sha256", "sound_ram_sha256",
                  "smpc_last_command", "cd_last_command"]
    for sample in frames:
        require(isinstance(sample, dict) and list(sample) == frame_keys,
                "self_test_discovery_frame_keys")
        for name in ("index", "tick", "pc", "sp", "sr"):
            require(is_integer(sample[name]),
                    "self_test_discovery_frame_int")
        for name in ("workram_low_sha256", "workram_high_sha256",
                     "sound_ram_sha256"):
            require(isinstance(sample[name], str) and len(sample[name]) == 64 and
                    all(character in "0123456789abcdef"
                        for character in sample[name]),
                    "self_test_discovery_frame_digest")
        for name in ("smpc_last_command", "cd_last_command"):
            require(is_integer(sample[name]),
                    "self_test_discovery_frame_command")
    require(frames[0]["index"] == 1, "self_test_discovery_frame_first")
    require([sample["index"] for sample in frames] ==
            list(range(1, len(frames) + 1)),
            "self_test_discovery_frame_consecutive")
    require(list(normal) == [
        "schema_version", "profile", "descriptor_sha256", "reset_pc", "reset_sp",
        "outcome", "first_fault", "stall", "frame_sha256", "frames_observed",
        "ticks_per_frame", "ticks", "instructions",
    ], "self_test_normal_keys")
    require("discovery" not in normal and "on_chip" not in normal and
            "scu" not in normal and "vdp2" not in normal and
            "smpc" not in normal and "smpc_commands" not in normal and
            "cd" not in normal and "cd_commands" not in normal and
            "cd_boot" not in normal and "cpus" not in normal and
            "frames" not in normal and "first_game_owned_frame" not in normal,
            "self_test_normal_keys")


def control_discovery_capacity(probe_path):
    # A 4096-frame discovery record cannot fit the shared 1 MiB cap. The probe
    # refuses with record_capacity before advancing and the driver maps it to
    # the typed record_limit refusal; the normal record path is untouched.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(
            temp, max_frames=4096)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("record_limit", run_probe, probe_path,
                           descriptor_path, emit_summary=False, discovery=True)
        finally:
            restore_environment(saved)


def control_progress_observations(probe_path):
    # The three progress observations are a pure function of the record: a
    # normal record reports none, a discovery record reports boot validity and
    # command presence, and a game-owned frame is claimed only when the boot
    # sector validated and the raw field is non-null.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(temp)
        saved = use_environment(bios_path, cue_path)
        try:
            normal = run_probe(probe_path, descriptor_path, emit_summary=False)
            records, _ = collect_records(probe_path, descriptor_path,
                                         DEFAULT_TIMEOUT, discovery=True)
        finally:
            restore_environment(saved)
    require(records[0] == records[1], "two_run_mismatch")
    try:
        discovery = json.loads(records[0].decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        refuse("record_json")

    # (a) A normal record carries no discovery fields: every observation is
    # absent with a null value.
    normal_progress = progress_observations(normal)
    for name in ("boot_sector_valid", "cd_command_observed",
                 "first_game_owned_frame"):
        require(normal_progress[name] == {"observed": False, "value": None},
                "self_test_progress_normal")

    # (b) A discovery record reports boot validity and command presence; the
    # game-owned claim follows the same gate as the C emission.
    discovery_progress = progress_observations(discovery)
    cd_boot = discovery.get("cd_boot")
    require(isinstance(cd_boot, dict), "self_test_progress_discovery")
    require(discovery_progress["boot_sector_valid"] ==
            {"observed": True, "value": cd_boot.get("valid")},
            "self_test_progress_discovery")
    command = discovery_progress["cd_command_observed"]
    require(command["observed"] is True and
            isinstance(command["value"], bool),
            "self_test_progress_discovery")
    game_owned = discovery_progress["first_game_owned_frame"]
    expected_observed = bool(cd_boot.get("valid") and
                             discovery.get("first_game_owned_frame") is not None)
    require(game_owned["observed"] is expected_observed,
            "self_test_progress_discovery")
    if expected_observed:
        require(game_owned["value"] == discovery.get("first_game_owned_frame"),
                "self_test_progress_discovery")
    else:
        require(game_owned["value"] is None, "self_test_progress_discovery")

    # (c) The boot-valid gate: a non-null raw value on an invalid boot sector is
    # never reported as observed.
    require(progress_observations({
        "cd_boot": {"valid": False, "first_command": None},
        "first_game_owned_frame": 7,
    })["first_game_owned_frame"] == {"observed": False, "value": None},
        "self_test_progress_gate")

    # (d) A valid boot with no WorkRAM-high frame stays unobserved.
    require(progress_observations({
        "cd_boot": {"valid": True, "first_command": None},
        "first_game_owned_frame": None,
    })["first_game_owned_frame"] == {"observed": False, "value": None},
        "self_test_progress_no_frame")

    # (e) A crafted record read off disk is a typed refusal at the trust
    # boundary: a string "valid" or a non-integer command is never coerced to a
    # truthy observed value.
    for crafted in ({"cd_boot": {"valid": "false", "first_command": None}},
                    {"cd_boot": {"valid": 1, "first_command": None}},
                    {"cd_boot": {"valid": True, "first_command": "1"}},
                    {"cd_boot": {"valid": True, "first_command": True}}):
        expect_refusal("record_schema", progress_observations, crafted)


def control_record_path_refusal():
    # The refusal runs before the descriptor is read or any probe launch; the
    # sentinel probe proves nothing ran.
    with tempfile.TemporaryDirectory(prefix="vs-retail-control-") as temp:
        bios_path, _, cue_path, descriptor_path = write_fixture(temp)
        saved = use_environment(bios_path, cue_path)
        try:
            expect_refusal("record_path_inside_repository", run_probe,
                           SENTINEL_PROBE, descriptor_path,
                           ROOT / "record.json", emit_summary=False)
        finally:
            restore_environment(saved)
    # A record path under .planning is allowed (resolve only; nothing written).
    allowed = ROOT / ".planning" / "record.json"
    require(resolve_record_path(allowed) == allowed.resolve(),
            "self_test_record_path_allowed")


def control_static_check():
    with tempfile.TemporaryDirectory(prefix="vs-retail-static-") as temp:
        root = Path(temp)
        for relative in GUARDED_FILES + STATIC_HELPERS:
            destination = root / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(ROOT / relative, destination)
        header = root / "include" / "virtuasaturn" / "core.h"
        original = header.read_text(encoding="utf-8")
        mutated = original.replace(
            "VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH = 12",
            "VS_PROFILE_DIRECT_LOAD_SH2_VDP1_BREADTH = 13")
        require(mutated != original, "static_control_mutation")
        header.write_text(mutated, encoding="utf-8")
        expect_refusal("public_header_breadth", static_check, root)
        # Unlisting a probe source is refused; the header is restored first so
        # the mutation above cannot mask this one.
        header.write_text(original, encoding="utf-8")
        cmake_path = root / "CMakeLists.txt"
        listed = cmake_path.read_text(encoding="utf-8")
        for source in PROBE_SOURCES:
            unlisted = listed.replace(source, "")
            require(unlisted != listed, "static_control_mutation")
            cmake_path.write_text(unlisted, encoding="utf-8")
            expect_refusal("cmake_probe_sources", static_check, root)


def control_probe_self_tests(probe_path):
    # The retail SCU/VDP2 admission, SMPC command engine, discovery contract and
    # external-input-16 delivery self-tests are not CTest members
    # (len(HEADLESS) is binding), so the probe driver exercises them here. The
    # named cases cover the phase-72 fixes (a wrong-width upper-byte refusal and
    # a window-crossing refusal), the phase-71 SMPC handshake and interrupt, and
    # the documented SCU mask and status writes.
    expected_cases = {
        "--scu-self-test": ("raster_geometry", "ims_documented_mask_accepted",
                            "ims_unknown_bits_discarded",
                            "ist_write_one_keeps", "ist_write_zero_resets",
                            "ist_write_zero_resets_internal"),
        "--vdp2-self-test": ("discovery_upper_byte_refused",
                             "discovery_crossing_window_refused"),
        "--smpc-self-test": ("comreg_issue_completes", "intback_europe",
                             "smpc_interrupt_unmasked",
                             "reset_states_default", "snd_toggle_reset_state",
                             "ssh_toggle_reset_state"),
        "--cd-self-test": ("cd_register_reset", "cd_command_0x01",
                           "cd_command_byte_high", "cd_parameter_byte_low",
                           "cd_command_0x10", "cd_play_fad_bounds",
                           "cd_play_track_refused", "cd_play_keep_refused",
                           "cd_provider_mode1", "cd_provider_audio_refused",
                           "cd_provider_out_of_range", "cd_provider_unavailable",
                           "cd_provider_non_mode1", "cd_toc_served",
                           "cd_auth_no_ring",
                           "discovery_cd_unmodelled_stubbed",
                           "discovery_cd_modelled_refusal",
                           "discovery_cd_command_logged",
                           "cd_refused_trigger_named",
                           "discovery_cd_busy_logged",
                           "discovery_cd_completion_refusal",
                           "discovery_cd_access_cap_256",
                           "discovery_cd_command_cap_no_latch"),
        # The phase-74 IPRA/VCRWDT byte lanes and the longword refusal are
        # probe-only cases; running them here keeps them enforced without
        # registering a CTest (len(HEADLESS) is binding).
        "--on-chip-self-test": ("ipra_byte_roundtrip", "ipra_long_refused",
                                "vcrwdt_byte_roundtrip",
                                "discovery_iprb_byte_modelled",
                                "iprb_byte_roundtrip", "iprb_long_refused",
                                "vcra_byte_roundtrip", "vcrb_byte_roundtrip",
                                "vcrc_byte_roundtrip", "vcrd_byte_roundtrip",
                                "vcr_reserved_bits", "vcr_long_refused",
                                "vcrd_odd_byte_noop",
                                "discovery_vcr_byte_modelled"),
    }
    for option, names in expected_cases.items():
        result = collect([str(probe_path), option], deadline=DEFAULT_TIMEOUT)
        require(result["error"] is None, "self_test_probe_error")
        require(not result["timed_out"], "self_test_probe_timeout")
        require(not result["stdout_truncated"] and
                not result["stderr_truncated"], "self_test_probe_output_limit")
        require(result["reaped"], "self_test_probe_not_reaped")
        require(result["return_code"] == 0, "self_test_probe_failed")
        try:
            record = json.loads(result["stdout"].decode("utf-8"))
        except (UnicodeDecodeError, json.JSONDecodeError):
            refuse("self_test_probe_json")
        require(isinstance(record, dict), "self_test_probe_json")
        require(record.get("status") == "pass", "self_test_probe_status")
        cases = record.get("cases")
        require(isinstance(cases, list) and cases, "self_test_probe_cases")
        for name in names:
            require(name in cases, "self_test_probe_case")


def self_test(probe_path):
    controls = (
        lambda: control_positive(probe_path),
        lambda: control_exception_entry(probe_path),
        control_bios_digest,
        lambda: control_owner_shape(probe_path),
        control_owner_missing_bin_digest,
        control_owner_wrong_bin_digest,
        control_owner_missing_max_frames,
        control_disc_digest,
        control_missing_max_frames,
        control_max_frames_bounds,
        control_cue_out_of_bounds,
        control_cue_unsupported_track,
        control_directory_bios,
        lambda: control_symlink_and_fifo(probe_path),
        control_missing_record,
        control_record_path_refusal,
        lambda: control_two_run_identical(probe_path),
        lambda: control_fixture_variant(probe_path),
        lambda: control_discovery(probe_path),
        lambda: control_discovery_capacity(probe_path),
        lambda: control_progress_observations(probe_path),
        lambda: control_probe_self_tests(probe_path),
        control_static_check,
    )
    for control in controls:
        control()
    print("probe self-test: %d controls passed" % len(controls))
    return 0


def build_argument_parser():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--static-check", action="store_true",
                      help="source scan: the probe is absent from every automated selection")
    mode.add_argument("--self-test", action="store_true",
                      help="authored synthetic positive and refusal controls")
    mode.add_argument("--run", action="store_true",
                      help="digest-gated two-run owner probe")
    parser.add_argument("--descriptor", type=Path, help="descriptor JSON path")
    parser.add_argument("--probe", type=Path, help="virtuasaturn-probe binary path")
    parser.add_argument("--record", type=Path, help="write the first record to this path")
    parser.add_argument("--timeout", type=float, default=DEFAULT_TIMEOUT,
                        help="deadline in seconds for each probe child (default: 120)")
    parser.add_argument("--trace-on-chip", action="store_true",
                        help="request the opt-in discovery record on the owner run")
    return parser


def main(argv=None):
    parser = build_argument_parser()
    arguments = parser.parse_args(argv)
    try:
        if arguments.static_check:
            static_check(ROOT)
            print("probe static check: pass")
            return 0
        if arguments.self_test:
            if arguments.probe is None:
                parser.error("--self-test requires --probe")
            return self_test(arguments.probe)
        if arguments.probe is None or arguments.descriptor is None:
            parser.error("--run requires --descriptor and --probe")
        require(arguments.timeout > 0, "timeout_invalid")
        run_probe(arguments.probe, arguments.descriptor, arguments.record,
                  arguments.timeout, discovery=arguments.trace_on_chip)
        return 0
    except (Refusal, ValueError, OSError) as error:
        print("probe.py: %s" % error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
