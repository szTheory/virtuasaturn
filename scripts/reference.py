#!/usr/bin/env python3
"""Operator driver for the private Beetle Saturn reference capture (Phase 74, BOOT-09).

The harness decodes the pinned core's documented `MDFNSVST` savestate by section
and field name, converts WorkRAM and sound RAM to guest byte order, reproduces
the project's frame-hash recipe, samples the matching guest frames and
classifies a divergence as not implemented or wrongly implemented. Every
failure is a typed refusal with a stable code.

Modes:
    --static-check
        Pure source scan: the reference harness is absent from every automated
        selection, install and release member, and the headless gate still
        selects 71 tests.
    --self-test
        Authored synthetic fixture and stub only. No protected content.

The private capture (`--run`), the comparison (`--compare`) and the report lint
(`--lint-report`) are added by later plans. Nothing here writes a capture into
the public repository.
"""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import struct
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from bounded_process import bounded_read, collect  # noqa: E402

MANIFEST_LIMIT = 1024 * 1024
STATE_LIMIT = 16 * 1024 * 1024
WORKRAM_BYTES = 1 << 20
SOUND_RAM_BYTES = 512 * 1024
TICKS_PER_FRAME = 320512
STUB_DEADLINE = 120
STUB_STATE_LIMIT = 16 * 1024 * 1024
STUB_WORKRAM_LIMIT = 2 * WORKRAM_BYTES
MAGIC = b"MDFNSVST"


def load_python_module(name, path):
    """Load a module by path without writing bytecode."""
    spec = importlib.util.spec_from_file_location(name, Path(path))
    if spec is None or spec.loader is None:
        raise ImportError("module_load")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


# Reuse the probe's descriptor, digest, path and refusal helpers instead of
# copying them: one descriptor contract and one digest gate for both drivers.
_PROBE = load_python_module("vs_reference_probe", ROOT / "scripts" / "probe.py")
Refusal = _PROBE.Refusal
refuse = _PROBE.refuse
require = _PROBE.require
normalize_descriptor = _PROBE.normalize_descriptor
parse_descriptor = _PROBE.parse_descriptor
gate = _PROBE.gate
digest_regular_file = _PROBE.digest_regular_file
read_cue = _PROBE.read_cue
resolve_record_path = _PROBE.resolve_record_path


def sections(data):
    """Walk the MDFNSVST container by name, bounded by the header length."""
    if len(data) < 32:
        refuse("state_truncated")
    if data[:8] != MAGIC:
        refuse("state_magic")
    total = struct.unpack_from("<I", data, 20)[0]
    if total < 32 or total > len(data):
        refuse("state_length")
    parsed = {}
    position = 32
    while position < total:
        if position + 36 > total:
            refuse("state_section_header")
        raw_name = data[position:position + 32].split(b"\0")[0]
        if not raw_name:
            refuse("state_section_name")
        try:
            name = raw_name.decode("ascii")
        except UnicodeDecodeError:
            refuse("state_section_name")
        length = struct.unpack_from("<I", data, position + 32)[0]
        if length == 0 or length > total - (position + 36):
            refuse("state_section_length")
        body_start = position + 36
        parsed[name] = data[body_start:body_start + length]
        position = body_start + length
    if position != total:
        refuse("state_missing_terminator")
    return parsed


def fields(chunk):
    """Walk one section body: u8 name length, name, u32 LE size, payload."""
    parsed = {}
    position = 0
    while position < len(chunk):
        name_length = chunk[position]
        position += 1
        if name_length == 0 or position + name_length + 4 > len(chunk):
            refuse("state_field_header")
        try:
            name = chunk[position:position + name_length].decode("ascii")
        except UnicodeDecodeError:
            refuse("state_field_name")
        position += name_length
        size = struct.unpack_from("<I", chunk, position)[0]
        position += 4
        if size > len(chunk) - position:
            refuse("state_field_length")
        parsed[name] = chunk[position:position + size]
        position += size
    return parsed


def cpu_state(data, section):
    """Decode one CPU section (SH2-M or SH2-S) by field name."""
    body = sections(data).get(section)
    require(body is not None, "state_section_missing")
    parsed = fields(body)
    require("R" in parsed and len(parsed["R"]) == 64, "state_field_r")
    require("PC" in parsed and len(parsed["PC"]) == 4, "state_field_pc")
    require("CtrlRegs" in parsed and len(parsed["CtrlRegs"]) == 12,
            "state_field_ctrl")
    registers = struct.unpack("<16I", parsed["R"])
    pc = struct.unpack("<I", parsed["PC"])[0]
    sr, gbr, vbr = struct.unpack("<III", parsed["CtrlRegs"])
    decoded = {"r": registers, "pc": pc, "sr": sr, "gbr": gbr, "vbr": vbr}
    for name in ("IPRA", "IPRB", "VCRWDT", "ICR"):
        if name in parsed:
            require(len(parsed[name]) == 2, "state_field_register")
            decoded[name.lower()] = struct.unpack("<H", parsed[name])[0]
    return decoded


def sound_ram(data):
    """Decode the SCSP RAM field; never guess or zero-fill a missing region."""
    body = sections(data).get("SCSP")
    require(body is not None, "sound_ram_missing")
    parsed = fields(body)
    require("RAM" in parsed, "sound_ram_missing")
    require(len(parsed["RAM"]) == SOUND_RAM_BYTES, "sound_ram_size")
    return parsed["RAM"]


def guest_order(raw):
    """Swap each byte pair: guest byte n is raw byte n ^ 1 on the LE build."""
    require(len(raw) % 2 == 0, "region_length")
    swapped = bytearray(raw)
    swapped[0::2], swapped[1::2] = raw[1::2], raw[0::2]
    return bytes(swapped)


def frame_hash(index, cpu, workram_low, workram_high, sound_ram):
    """Reproduce src/retail.c's frame-hash recipe over guest-order regions."""
    require(isinstance(index, int) and index >= 0, "frame_index")
    digest = hashlib.sha256()
    digest.update(struct.pack(">Q", index * TICKS_PER_FRAME))
    digest.update(struct.pack(">I", cpu["pc"]))
    digest.update(struct.pack(">I", cpu["r"][15]))
    digest.update(struct.pack(">I", cpu["sr"]))
    digest.update(workram_low)
    digest.update(workram_high)
    digest.update(sound_ram)
    return digest.hexdigest()


def sample_grid(frames_observed, stop_tick, ticks_per_frame=TICKS_PER_FRAME):
    """Frames 1..frames_observed plus the frame containing the stop tick."""
    require(isinstance(frames_observed, int) and frames_observed >= 0,
            "sample_grid_frames")
    require(isinstance(stop_tick, int) and stop_tick >= 0, "sample_grid_stop")
    require(isinstance(ticks_per_frame, int) and ticks_per_frame > 0,
            "sample_grid_ticks")
    stop_frame = (stop_tick + ticks_per_frame - 1) // ticks_per_frame
    return sorted(set(range(1, frames_observed + 1)) | {stop_frame})


def _fixture_module():
    return load_python_module("vs_reference_state",
                              ROOT / "tests" / "fixtures" / "reference" / "state.py")


def _manifest():
    with (ROOT / "tests" / "fixtures" / "reference" / "manifest.json").open("rb") as stream:
        raw = stream.read(MANIFEST_LIMIT + 1)
    require(len(raw) <= MANIFEST_LIMIT, "manifest_limit")
    try:
        return json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        refuse("manifest_json")


def _canonical_fixture():
    fixture = _fixture_module()
    low = bytes(WORKRAM_BYTES)
    high = bytearray(WORKRAM_BYTES)
    high[0:2] = b"\x22\x11"
    return fixture.state(pc=0x2B6, sr=0x0F0, vbr=0,
                         workram_low=low, workram_high=bytes(high))


def control_synthetic_state_decode():
    manifest = _manifest()
    data = _canonical_fixture()
    expected = manifest["expected"]
    master = cpu_state(data, "SH2-M")
    slave = cpu_state(data, "SH2-S")
    for side, decoded in (("master", master), ("slave", slave)):
        require(decoded["pc"] == expected[side]["pc"], "self_test_pc " + side)
        require(decoded["sr"] == expected[side]["sr"], "self_test_sr " + side)
        require(decoded["vbr"] == expected[side]["vbr"], "self_test_vbr " + side)
    bodies = sections(data)
    require(sorted(bodies) == sorted(expected["sections"]), "self_test_sections")
    for section, names in expected["fields"].items():
        require(sorted(fields(bodies[section])) == sorted(names),
                "self_test_fields")
    require(len(data) == manifest["fixture"]["length_bytes"], "self_test_length")
    require(hashlib.sha256(data).hexdigest() == manifest["fixture"]["sha256"],
            "self_test_fixture_digest")


def control_workram_guest_order():
    manifest = _manifest()
    raw = b"\x22\x11"
    require(guest_order(raw) == b"\x11\x22", "self_test_guest_prefix")
    low = bytes(WORKRAM_BYTES)
    high = bytearray(WORKRAM_BYTES)
    high[0:2] = raw
    region = guest_order(low + bytes(high))
    require(hashlib.sha256(region).hexdigest() ==
            manifest["workram"]["guest_sha256"], "self_test_guest_digest")
    require(hashlib.sha256(bytes(SOUND_RAM_BYTES)).hexdigest() ==
            manifest["sound_ram"]["zero_sha256"], "self_test_sound_digest")


def control_sample_grid():
    # The Phase 73 stop tick 2,101,367 at 320,512 ticks per frame is frame 7.
    require(sample_grid(6, 2101367) == [1, 2, 3, 4, 5, 6, 7],
            "self_test_grid_stop")
    # A stop exactly on the frame-6 boundary deduplicates to 1..6.
    require(sample_grid(5, 6 * TICKS_PER_FRAME) == [1, 2, 3, 4, 5, 6],
            "self_test_grid_boundary")


def control_state_bounds_refused():
    data = _canonical_fixture()
    _PROBE.expect_refusal("state_truncated", sections, data[:16])
    past_total = bytearray(data)
    struct.pack_into("<I", past_total, 32 + 32, 0xFFFFFFFF)
    _PROBE.expect_refusal("state_section_length", sections, bytes(past_total))
    # The SH2-M body starts after the 32-byte header and its 36-byte chunk
    # header; its first field is [u8 nlen=1]["R"][u32 LE size].
    past_field = bytearray(data)
    struct.pack_into("<I", past_field, 32 + 36 + 2, 0xFFFFFFFF)
    _PROBE.expect_refusal("state_field_length", cpu_state, bytes(past_field), "SH2-M")


def control_digest_mismatch():
    with tempfile.TemporaryDirectory(prefix="vs-reference-control-") as temp:
        bios = Path(temp) / "bios.bin"
        bios.write_bytes(bytes(_PROBE.BIOS_SIZE))
        disc = Path(temp) / "disc.cue"
        saved = _PROBE.use_environment(bios, disc)
        try:
            descriptor = {"bios": {"sha256": "0" * 64},
                          "disc": {"bin_sha256": "0" * 64}}
            _PROBE.expect_refusal("digest_mismatch bios", gate, descriptor)
        finally:
            _PROBE.restore_environment(saved)


def control_record_path_inside_repository():
    _PROBE.expect_refusal("record_path_inside_repository", resolve_record_path,
                          ROOT / "record.json")
    allowed = ROOT / ".planning" / "record.json"
    require(resolve_record_path(allowed) == allowed.resolve(),
            "self_test_record_path_allowed")


def static_check(root):
    """Pure source scan proving the reference is absent from every selection."""
    root = Path(root).resolve()
    tag = hashlib.sha256(str(root).encode("utf-8")).hexdigest()[:16]

    check_module = load_python_module("vs_reference_check_" + tag,
                                      root / "scripts" / "check.py")
    require(len(check_module.HEADLESS) == 71, "headless_count")
    for name in ("HEADLESS", "REQUIRED", "NATIVE"):
        require(not any("reference" in entry for entry in getattr(check_module, name)),
                "reference_selection")

    cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    require("virtuasaturn-reference" not in cmake, "cmake_reference_target")
    require(not any("add_test(" in line and "reference" in line
                    for line in cmake.splitlines()), "cmake_reference_test")
    require(not any("install(TARGETS" in line and "reference" in line
                    for line in cmake.splitlines()), "cmake_reference_install")

    release_module = load_python_module("vs_reference_release_" + tag,
                                        root / "scripts" / "verify_release.py")
    require(len(release_module.MEMBERS) == 12, "release_members")
    require(not any("reference" in member for member in release_module.MEMBERS),
            "release_reference_member")

    # Build the forbidden literals from parts so the scan does not match itself.
    source = (root / "scripts" / "reference.py").read_text(encoding="utf-8")
    forbidden = ("/Us" + "ers/", "steam" + "-deck", "private" + "-playtests",
                 "mpr" + "-17933", "." + "dylib")
    for pattern in forbidden:
        require(pattern not in source, "reference_owner_path")

    _PROBE.static_check(root)


def self_test():
    controls = (
        control_synthetic_state_decode,
        control_workram_guest_order,
        control_sample_grid,
        control_state_bounds_refused,
        control_digest_mismatch,
        control_record_path_inside_repository,
    )
    for control in controls:
        control()
    print("reference self-test: %d controls passed" % len(controls))
    return 0


def build_argument_parser():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--static-check", action="store_true",
                      help="source scan: the reference is absent from every automated selection")
    mode.add_argument("--self-test", action="store_true",
                      help="authored synthetic fixture and stub controls")
    return parser


def main(argv=None):
    parser = build_argument_parser()
    arguments = parser.parse_args(argv)
    try:
        if arguments.static_check:
            static_check(ROOT)
            print("reference static check: pass")
            return 0
        if arguments.self_test:
            return self_test()
    except Refusal as error:
        sys.stderr.write("reference: refused: %s\n" % error)
        return 2
    parser.error("no mode selected")
    return 2


if __name__ == "__main__":
    sys.exit(main())
