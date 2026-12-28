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
    --run
        The private pinned-core capture: resolves the descriptor, core, core
        digest and record from arguments or environment variables, checks the
        core digest and the state version, and captures every frame in two
        fresh processes, writing only a byte-identical guest-number/digest
        capture. Nothing here writes a capture into the public repository.
    --compare
        Consumes a probe record and a reference capture, builds the per-frame
        table, names the first divergent frame and applies the verdict rule.
    --replay
        Bounded landmark-aligned comparison: anchors each run at its first
        WorkRAM PC and compares a fixed four-checkpoint window, recording each
        checkpoint's sampling phase, whether the anchors name the same guest
        PC, and the first deciding mismatch. A side that stops before the
        window completes is a typed `window_refusal` record, never a guessed
        comparison.
    --lint-report PATH
        Lints a private report under .planning/research/: the six provenance
        tags, the five required sections and the owner-path/protected-name
        scan. It checks the evidence shape, never the conclusion.
"""

from __future__ import annotations

import argparse
import contextlib
import hashlib
import importlib.util
import io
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
# Landmark-aligned replay (Phase 75). The anchor is the first master PC in the
# WorkRAM high bank; the Saturn mirrors the first 512 MiB every 0x20000000, so
# 0x2600073A and 0x0600073A are the same landmark. The window is a fixed four
# checkpoints (offset 0 is the non-deciding anchor).
REPLAY_CHECKPOINTS = 4
WORKRAM_HIGH_BASE = 0x06000000
WORKRAM_HIGH_END = 0x060FFFFF
PC_ALIAS_MASK = 0x1FFFFFFF
STUB_DEADLINE = 120
STUB_STATE_LIMIT = 16 * 1024 * 1024
STUB_WORKRAM_LIMIT = 2 * WORKRAM_BYTES
MAGIC = b"MDFNSVST"

REPORT_LIMIT = 1024 * 1024
REPORT_TAGS = ("source fact", "measurement", "inference",
               "recommendation", "owner decision", "unknown")
REPORT_SECTIONS = ("Blocker identity and evidence chain",
                   "Per-frame reference comparison",
                   "Not implemented vs wrongly implemented",
                   "Recommended next work",
                   "Privacy statement")
# Owner-path and protected-name literals, assembled from parts so the static
# owner-path scan of this file cannot match its own source.
REPORT_FORBIDDEN = ("/Us" + "ers/", "steam" + "-deck",
                    "private" + "-playtests", "mpr" + "-17933")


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


def cpu_state(data, section, bodies=None):
    """Decode one CPU section (SH2-M or SH2-S) by field name."""
    if bodies is None:
        bodies = sections(data)
    body = bodies.get(section)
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
    for name in ("IPRA", "IPRB", "VCRWDT", "ICR", "VCRA",
                 "VCRB", "VCRC", "VCRD"):
        if name in parsed:
            require(len(parsed[name]) == 2, "state_field_register")
            decoded[name.lower()] = struct.unpack("<H", parsed[name])[0]
    return decoded


def sound_ram(data, bodies=None):
    """Decode the SCSP RAM field; never guess or zero-fill a missing region."""
    if bodies is None:
        bodies = sections(data)
    body = bodies.get("SCSP")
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


def stop_frame_index(stop_tick, ticks_per_frame=TICKS_PER_FRAME):
    """The 1-based frame containing the 1-based stop tick count."""
    require(isinstance(stop_tick, int) and stop_tick >= 0, "sample_grid_stop")
    require(isinstance(ticks_per_frame, int) and ticks_per_frame > 0,
            "sample_grid_ticks")
    return max(1, (stop_tick + ticks_per_frame - 1) // ticks_per_frame)


def sample_grid(frames_observed, stop_tick, ticks_per_frame=TICKS_PER_FRAME):
    """Frames 1..frames_observed plus the frame containing the stop tick.

    `stop_tick` is the 1-based count of ticks consumed at the stop, the same
    value `src/retail.c` uses to index its stop-frame sample. It is not the
    0-based diagnostic tick carried by `first_fault`. The stop frame is
    therefore `ceil(stop_tick / ticks_per_frame)`, and a zero count still
    selects frame 1 so the grid never contains frame 0.
    """
    require(_is_plain_int(frames_observed) and
            0 <= frames_observed <= MAX_FRAMES, "sample_grid_frames")
    stop_frame = stop_frame_index(stop_tick, ticks_per_frame)
    return sorted(set(range(1, frames_observed + 1)) | {stop_frame})


def _command_field(bodies, section, field_name, width):
    """One saved field of `width` bytes; None when section or field is absent."""
    body = bodies.get(section)
    raw = None if body is None else fields(body).get(field_name)
    if raw is None:
        return None
    require(len(raw) == width, "state_field_command")
    return raw


def _command_state(bodies):
    """The five command sample keys, read by the names the core saves.

    The core names a field by its expression text: the SMPC command byte is the
    last byte of the `OREG` array. An absent value is None, never 0, because 0
    is a command code. `CTR.CD` is four 16-bit registers and `IMask` one 32-bit
    word.
    """
    oreg = _command_field(bodies, "SMPC", "OREG", 32)
    ireg = _command_field(bodies, "SMPC", "IREG", 7)
    command = _command_field(bodies, "CDB", "CTR.Command", 1)
    registers = _command_field(bodies, "CDB", "CTR.CD", 8)
    imask = _command_field(bodies, "SCU", "IMask", 4)
    return {
        "smpc_last_command": None if oreg is None else oreg[31],
        "cd_last_command": None if command is None else command[0],
        "smpc_ireg": None if ireg is None else ireg.hex(),
        # Saved as little-endian 16-bit registers; print each high byte first.
        "cd_ctr_cd": None if registers is None else guest_order(registers).hex(),
        "scu_imask": None if imask is None else int.from_bytes(imask, "little"),
    }


def _extract_stub_capture(output_dir, samples):
    """Decode the stub's files into guest numbers and digests only."""
    extracted = []
    for index in samples:
        state_bytes = bounded_read(output_dir / ("state-%d.bin" % index),
                                   STUB_STATE_LIMIT)
        workram = bounded_read(output_dir / ("workram-%d.bin" % index),
                               STUB_WORKRAM_LIMIT)
        require(len(workram) == 2 * WORKRAM_BYTES, "stub_workram_size")
        low = workram[:WORKRAM_BYTES]
        high = workram[WORKRAM_BYTES:]
        bodies = sections(state_bytes)
        master = cpu_state(state_bytes, "SH2-M", bodies)
        slave = cpu_state(state_bytes, "SH2-S", bodies)
        sound = sound_ram(state_bytes, bodies)
        require("MAIN" in bodies, "stub_main_missing")
        main = fields(bodies["MAIN"])
        require(main.get("WorkRAML") == low and main.get("WorkRAMH") == high,
                "stub_workram_mismatch")
        low_guest = guest_order(low)
        high_guest = guest_order(high)
        sound_guest = guest_order(sound)
        extracted.append({
            "index": index,
            "tick": index * TICKS_PER_FRAME,
            "master_pc": master["pc"],
            "master_sp": master["r"][15],
            "master_sr": master["sr"],
            "master_vbr": master["vbr"],
            "slave_pc": slave["pc"],
            "slave_sp": slave["r"][15],
            "slave_sr": slave["sr"],
            "slave_vbr": slave["vbr"],
            "ipra": master.get("ipra"),
            "iprb": master.get("iprb"),
            "vcrwdt": master.get("vcrwdt"),
            "icr": master.get("icr"),
            "vcra": master.get("vcra"),
            "vcrb": master.get("vcrb"),
            "vcrc": master.get("vcrc"),
            "vcrd": master.get("vcrd"),
            "workram_low_sha256": hashlib.sha256(low_guest).hexdigest(),
            "workram_high_sha256": hashlib.sha256(high_guest).hexdigest(),
            "sound_ram_sha256": hashlib.sha256(sound_guest).hexdigest(),
            "frame_hash": frame_hash(index, master, low_guest, high_guest, sound_guest),
            **_command_state(bodies),
        })
    return {"samples": extracted}


def _canonical_capture(capture):
    return json.dumps(capture, sort_keys=True, separators=(",", ":")).encode("utf-8")


def _capture_once(stub_path, frames, samples):
    with tempfile.TemporaryDirectory(prefix="vs-reference-stub-") as temp:
        output = Path(temp) / "output"
        output.mkdir()
        argv = [sys.executable, "-I", str(stub_path),
                "--frames", str(frames),
                "--samples", ",".join(str(sample) for sample in samples),
                "--output", str(output)]
        result = collect(argv, deadline=STUB_DEADLINE)
        require(result["error"] is None, "stub_collector_error")
        require(not result["timed_out"], "stub_timeout")
        require(not result["stdout_truncated"] and
                not result["stderr_truncated"], "stub_output_limit")
        require(result["reaped"], "stub_not_reaped")
        require(result["return_code"] == 0, "stub_failed")
        return _extract_stub_capture(output, samples)


def capture_from_stub(stub_path, frames, samples):
    """Run the stub twice in fresh processes and return one identical capture."""
    samples = sorted(set(int(sample) for sample in samples))
    require(bool(samples), "stub_samples")
    first = _canonical_capture(_capture_once(stub_path, frames, samples))
    second = _canonical_capture(_capture_once(stub_path, frames, samples))
    require(first == second, "stub_capture_mismatch")
    return first


def _probe_sample_map(probe_record):
    frames = probe_record.get("frames")
    require(isinstance(frames, list) and frames, "verdict_probe_frames")
    mapped = {}
    for sample in frames:
        require(isinstance(sample, dict) and "index" in sample,
                "verdict_probe_frames")
        # A plain-int index keeps dict keys hashable and sortable, so a
        # malformed capture is a typed refusal instead of a TypeError.
        require(_is_plain_int(sample["index"]), "verdict_probe_frames")
        mapped[sample["index"]] = sample
    return mapped


def _reference_map(reference_capture):
    samples = reference_capture.get("samples")
    require(isinstance(samples, list) and samples, "verdict_reference_frames")
    mapped = {}
    for sample in samples:
        require(isinstance(sample, dict) and "index" in sample,
                "verdict_reference_frames")
        require(_is_plain_int(sample["index"]), "verdict_reference_frames")
        mapped[sample["index"]] = sample
    return mapped


def in_workram(pc):
    """True when the masked PC lies in the WorkRAM high bank.

    The mask folds the Saturn's 0x20000000 alias so the project's 0x2600073A
    and a 0x0600073A PC name the same landmark.
    """
    return WORKRAM_HIGH_BASE <= (pc & PC_ALIAS_MASK) <= WORKRAM_HIGH_END


def sample_phase(sample):
    """A boundary sample lands on a frame tick; a mid-frame stop sample does not."""
    if sample["tick"] == sample["index"] * TICKS_PER_FRAME:
        return "boundary"
    return "stop"


def _is_plain_int(value):
    return isinstance(value, int) and not isinstance(value, bool)


def landmark(samples, pc_key, side):
    """Return the first sample whose PC is in WorkRAM, with its phase.

    The index is found dynamically; a record with no in-range sample is a typed
    refusal naming the side rather than a guessed index. Every sample is
    type-checked before the scan so a crafted record cannot select a landmark
    from a non-integer field.
    """
    samples = list(samples)
    require(bool(samples), "landmark_sample_shape")
    for sample in samples:
        require(isinstance(sample, dict), "landmark_sample_shape")
        require(_is_plain_int(sample.get("index")) and
                _is_plain_int(sample.get("tick")) and
                _is_plain_int(sample.get(pc_key)), "landmark_sample_shape")
    for sample in sorted(samples, key=lambda item: item["index"]):
        if in_workram(sample[pc_key]):
            return {"index": sample["index"], "pc": sample[pc_key],
                    "tick": sample["tick"], "phase": sample_phase(sample)}
    refuse("landmark_missing:" + side)


def _missing_command(observed, expected, names):
    for name in names:
        if expected[name] not in (None, 0) and observed[name] in (None, 0):
            return name
    return None


# ---------------------------------------------------------------------------
# Private pinned-core capture (--run) and field-level comparison (--compare)
# ---------------------------------------------------------------------------

COMPARISON_SCHEMA_VERSION = 1
# The version `--run` writes and compare and replay require. A version 1 capture
# does not tell whether its command fields were read by their saved names, or in
# which byte order its CD registers are written.
REFERENCE_CAPTURE_VERSION = 2
CORE_STATE_VERSION = 0x00103201
DEFAULT_FRAMES = 600
MAX_FRAMES = 4096
CAPTURE_LIMIT = 4 * 1024 * 1024
RETRO_MEMORY_SYSTEM_RAM = 2
# The pinned core's firmware filename, assembled from parts so the static
# owner-path scan cannot match its own source.
BIOS_FILENAME = "mpr" + "-17933.bin"
# The pinned core's documented region labels, each mapped to the firmware
# filename the core expects. Europe and North America share the existing
# Europe/US name; Japan uses the core's region-specific name, assembled from
# parts so no new bare firmware literal enters this source. Both the label
# passed to the core and the filename the parent renames the verified copy to
# are selected from one `--region` value, so they can never disagree.
REGION_BIOS_FILENAME = {"Europe": BIOS_FILENAME,
                        "North America": BIOS_FILENAME,
                        "Japan": "sega" + "_101.bin"}
PRIMARY_OBSERVABLES = ("pc", "workram_low_sha256", "workram_high_sha256",
                       "sound_ram_sha256", "smpc_last_command",
                       "cd_last_command")
DECOMPOSED_OBSERVABLES = PRIMARY_OBSERVABLES + ("sp", "sr")
# The bounded replay decides in this fixed order; sp and sr are recorded in the
# rows but never decide, and the command stream is compared as a change delta
# after the four state fields.
DECIDING_ORDER = ("pc", "workram_low_sha256", "workram_high_sha256",
                  "sound_ram_sha256")
COMMAND_OBSERVABLES = ("smpc_last_command", "cd_last_command")
STOP_REGISTERS = {
    0xFFFFFEE0: "icr",
    0xFFFFFEE2: "ipra",
    0xFFFFFEE3: "ipra",
    0xFFFFFEE4: "vcrwdt",
    0xFFFFFEE5: "vcrwdt",
    0xFFFFFE60: "iprb",
    0xFFFFFE61: "iprb",
    0xFFFFFE62: "vcra",
    0xFFFFFE63: "vcra",
    0xFFFFFE64: "vcrb",
    0xFFFFFE65: "vcrb",
    0xFFFFFE66: "vcrc",
    0xFFFFFE67: "vcrc",
    0xFFFFFE68: "vcrd",
    0xFFFFFE69: "vcrd",
}
# Documented reset values from src/onchip.c:181-188 (IPRA/IPRB/VCRWDT 0x0000,
# ICR 0x8000, VCRA-VCRD 0x0000). ICR's 0x8000 is the NMIL strap, fixed high by
# model policy, not a documented device reset. A register write is detected
# against the reset value of its *writable* bits, never the strap bits and never
# the first sampled value: a frame-1 stop cannot see a write that predates its
# first sample otherwise (WR-03), and a serialized ICR that keeps NMIL high must
# not look like a write (WR-01).
REGISTER_RESET_VALUES = {"ipra": 0x0000, "iprb": 0x0000,
                         "vcrwdt": 0x0000, "icr": 0x8000,
                         "vcra": 0x0000, "vcrb": 0x0000,
                         "vcrc": 0x0000, "vcrd": 0x0000}
# Writable-bit masks from the src/onchip.c write handlers: IPRA 0xFFF0,
# IPRB 0xFF00, VCRWDT/VCRA/VCRB/VCRC 0x7F7F, VCRD 0x7F00 (its low byte is
# reserved), ICR NMIE|VECMD 0x0101. Comparing only these bits ignores read-only
# strap and reserved bits.
REGISTER_WRITABLE_MASKS = {"ipra": 0xFFF0, "iprb": 0xFF00,
                           "vcrwdt": 0x7F7F, "icr": 0x0101,
                           "vcra": 0x7F7F, "vcrb": 0x7F7F,
                           "vcrc": 0x7F7F, "vcrd": 0x7F00}


def _abi():
    """Build the libretro ABI structs without importing ctypes at module load."""
    import ctypes

    class RetroGameInfo(ctypes.Structure):
        _fields_ = [("path", ctypes.c_char_p),
                    ("data", ctypes.c_void_p),
                    ("size", ctypes.c_size_t),
                    ("meta", ctypes.c_char_p)]

    class RetroVariable(ctypes.Structure):
        _fields_ = [("key", ctypes.c_char_p),
                    ("value", ctypes.c_char_p)]

    return ctypes, RetroGameInfo, RetroVariable


def _install_abi(core, system_dir, save_dir, region="Europe"):
    """Set the callbacks the pinned core accepts; keep them alive until unload."""
    ctypes, RetroGameInfo, RetroVariable = _abi()
    system_bytes = str(system_dir).encode("utf-8")
    save_bytes = str(save_dir).encode("utf-8")
    # Encode once at function scope: the callback below stores this exact
    # buffer, so the closure (held in `keep`) keeps the bytes alive until the
    # core is unloaded rather than handing it a freed temporary.
    region_bytes = region.encode("utf-8")

    Environment = ctypes.CFUNCTYPE(ctypes.c_bool, ctypes.c_uint, ctypes.c_void_p)
    Video = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_uint,
                             ctypes.c_uint, ctypes.c_size_t)
    Audio = ctypes.CFUNCTYPE(None, ctypes.c_int16, ctypes.c_int16)
    AudioBatch = ctypes.CFUNCTYPE(ctypes.c_size_t, ctypes.c_void_p,
                                  ctypes.c_size_t)
    Poll = ctypes.CFUNCTYPE(None)
    Input = ctypes.CFUNCTYPE(ctypes.c_int16, ctypes.c_uint, ctypes.c_uint,
                             ctypes.c_uint, ctypes.c_uint)

    @Environment
    def environment(command, data):
        if command == 9:
            ctypes.cast(data, ctypes.POINTER(ctypes.c_char_p))[0] = system_bytes
        elif command == 31:
            ctypes.cast(data, ctypes.POINTER(ctypes.c_char_p))[0] = save_bytes
        elif command == 3:
            ctypes.cast(data, ctypes.POINTER(ctypes.c_bool))[0] = True
        elif command == 17:
            ctypes.cast(data, ctypes.POINTER(ctypes.c_bool))[0] = False
        elif command == 15:
            variable = ctypes.cast(data, ctypes.POINTER(RetroVariable)).contents
            if variable.key != b"beetle_saturn_region":
                return False
            variable.value = region_bytes
        elif command in (39, 52):
            ctypes.cast(data, ctypes.POINTER(ctypes.c_uint))[0] = 0
        elif command != 10:
            return False
        return True

    @Video
    def video(data, width, height, pitch):
        return None

    @Audio
    def audio(left, right):
        return None

    @AudioBatch
    def audio_batch(data, count):
        return count

    @Poll
    def poll():
        return None

    @Input
    def input_state(port, device, index, identifier):
        return 0

    core.retro_set_environment.argtypes = [Environment]
    core.retro_set_video_refresh.argtypes = [Video]
    core.retro_set_audio_sample.argtypes = [Audio]
    core.retro_set_audio_sample_batch.argtypes = [AudioBatch]
    core.retro_set_input_poll.argtypes = [Poll]
    core.retro_set_input_state.argtypes = [Input]
    core.retro_set_environment(environment)
    core.retro_set_video_refresh(video)
    core.retro_set_audio_sample(audio)
    core.retro_set_audio_sample_batch(audio_batch)
    core.retro_set_input_poll(poll)
    core.retro_set_input_state(input_state)
    return (environment, video, audio, audio_batch, poll, input_state,
            RetroGameInfo)


def _capture_sample(index, state_bytes, core, ctypes):
    """Extract one guest-number/digest sample from the state and WorkRAM."""
    pointer = core.retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)
    require(pointer is not None and pointer != 0, "workram_missing")
    memory_size = core.retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)
    require(memory_size == 2 * WORKRAM_BYTES, "workram_size")
    raw = ctypes.string_at(pointer, memory_size)
    low = raw[:WORKRAM_BYTES]
    high = raw[WORKRAM_BYTES:]
    bodies = sections(state_bytes)
    master = cpu_state(state_bytes, "SH2-M", bodies)
    slave = cpu_state(state_bytes, "SH2-S", bodies)
    sound = sound_ram(state_bytes, bodies)
    low_guest = guest_order(low)
    high_guest = guest_order(high)
    sound_guest = guest_order(sound)
    # The core build and state version are pinned here, so an absent field means
    # the decoder asked for a name the core does not save.
    command = _command_state(bodies)
    require(all(value is not None for value in command.values()),
            "state_field_command_absent")
    return {
        "index": index,
        "tick": index * TICKS_PER_FRAME,
        "master_pc": master["pc"],
        "master_sp": master["r"][15],
        "master_sr": master["sr"],
        "master_vbr": master["vbr"],
        "slave_pc": slave["pc"],
        "slave_sp": slave["r"][15],
        "slave_sr": slave["sr"],
        "slave_vbr": slave["vbr"],
        "ipra": master.get("ipra"),
        "iprb": master.get("iprb"),
        "vcrwdt": master.get("vcrwdt"),
        "icr": master.get("icr"),
        "vcra": master.get("vcra"),
        "vcrb": master.get("vcrb"),
        "vcrc": master.get("vcrc"),
        "vcrd": master.get("vcrd"),
        "workram_low_sha256": hashlib.sha256(low_guest).hexdigest(),
        "workram_high_sha256": hashlib.sha256(high_guest).hexdigest(),
        "sound_ram_sha256": hashlib.sha256(sound_guest).hexdigest(),
        "frame_hash": frame_hash(index, master, low_guest, high_guest,
                                 sound_guest),
        **command,
    }


def capture_once(core_path, core_sha256, cue_path, system_dir, save_dir, frames,
                 core_loader=None, region="Europe"):
    """Load the pinned core once, run `frames` frames and extract a capture."""
    core_path = Path(core_path)
    digest, _ = digest_regular_file(core_path, "core_not_regular")
    require(digest == core_sha256, "core_digest_mismatch")
    ctypes, RetroGameInfo, RetroVariable = _abi()
    try:
        loader = ctypes.CDLL if core_loader is None else core_loader
        core = loader(str(core_path))
        keep = _install_abi(core, Path(system_dir), Path(save_dir), region)
    except (OSError, AttributeError):
        refuse("core_load_failed")
    RetroGameInfo = keep[-1]

    core.retro_init.argtypes = []
    core.retro_init.restype = None
    core.retro_load_game.argtypes = [ctypes.POINTER(RetroGameInfo)]
    core.retro_load_game.restype = ctypes.c_bool
    core.retro_run.argtypes = []
    core.retro_run.restype = None
    core.retro_serialize_size.argtypes = []
    core.retro_serialize_size.restype = ctypes.c_size_t
    core.retro_serialize.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
    core.retro_serialize.restype = ctypes.c_bool
    core.retro_get_memory_data.argtypes = [ctypes.c_uint]
    core.retro_get_memory_data.restype = ctypes.c_void_p
    core.retro_get_memory_size.argtypes = [ctypes.c_uint]
    core.retro_get_memory_size.restype = ctypes.c_size_t
    core.retro_unload_game.argtypes = []
    core.retro_unload_game.restype = None
    core.retro_deinit.argtypes = []
    core.retro_deinit.restype = None

    core.retro_init()
    loaded = False
    try:
        info = RetroGameInfo(path=str(Path(cue_path).resolve()).encode("utf-8"),
                             data=None, size=0, meta=None)
        require(bool(core.retro_load_game(ctypes.byref(info))),
                "core_load_failed")
        loaded = True
        size = core.retro_serialize_size()
        require(32 <= size <= STATE_LIMIT, "core_serialize_size")
        buffer = ctypes.create_string_buffer(size)
        samples = []
        version = None
        for index in range(1, frames + 1):
            core.retro_run()
            require(bool(core.retro_serialize(buffer, size)),
                    "core_serialize_failed")
            real_length = struct.unpack_from("<I", buffer, 20)[0]
            require(32 <= real_length <= size, "state_length")
            state_bytes = buffer[:real_length]
            if index == 1:
                version = struct.unpack_from("<I", state_bytes, 16)[0]
                # The version exists only after init/load/serialize; a mismatch
                # refuses before any sample is recorded or a capture written.
                require(version == CORE_STATE_VERSION, "core_version_mismatch")
            samples.append(_capture_sample(index, state_bytes, core, ctypes))
        return {"schema_version": REFERENCE_CAPTURE_VERSION,
                "core_version": version,
                "core_sha256": core_sha256,
                "samples": samples}
    finally:
        # retro_unload_game is defined only for a loaded game; a refused load
        # must stay the typed core_load_failed rather than risk a core crash.
        if loaded:
            core.retro_unload_game()
        core.retro_deinit()


def _resolve_option(value, environment_name, missing_code):
    """Resolve an argument or its environment variable; never a hard-coded path."""
    if value is not None:
        return value
    from_environment = os.environ.get(environment_name)
    require(bool(from_environment), missing_code)
    return from_environment


def _write_capture(path, payload):
    try:
        Path(path).write_bytes(payload)
    except OSError:
        refuse("capture_write_failed")


def run_reference(arguments):
    """Run the pinned-core capture twice in fresh processes and write one."""
    descriptor_path = _resolve_option(arguments.descriptor,
                                      "VS_RETAIL_DESCRIPTOR", "descriptor_missing")
    core_path = _resolve_option(arguments.core, "VS_REFERENCE_CORE",
                                "core_missing")
    core_sha256 = _resolve_option(arguments.core_sha256,
                                  "VS_REFERENCE_CORE_SHA256",
                                  "core_sha256_missing")
    require(isinstance(core_sha256, str) and
            _PROBE.DIGEST_PATTERN.fullmatch(core_sha256) is not None,
            "core_sha256")
    require(arguments.record is not None, "record_missing")
    destination = resolve_record_path(arguments.record)
    require(_PROBE.is_integer(arguments.frames) and
            1 <= arguments.frames <= MAX_FRAMES, "frames_range")
    require(arguments.timeout > 0, "timeout_range")
    # The region label and the BIOS filename are selected from this one value;
    # an unsupported label is a typed refusal, never a silent wrong region.
    region = arguments.region
    require(region in REGION_BIOS_FILENAME, "region_unsupported")
    bios_filename = REGION_BIOS_FILENAME[region]

    raw = _PROBE.read_descriptor(descriptor_path)
    descriptor = parse_descriptor(raw)
    cue_environment = os.environ.get("VS_RETAIL_DISC")
    require(bool(cue_environment), "disc_env_missing")
    cue_path = Path(cue_environment).resolve()

    core_digest, _ = digest_regular_file(Path(core_path), "core_not_regular")
    require(core_digest == core_sha256, "core_digest_mismatch")

    with tempfile.TemporaryDirectory(prefix="vs-reference-run-") as temp:
        temp_path = Path(temp)
        system_dir = temp_path / "system"
        system_dir.mkdir()
        # Each fresh child gets its own save directory: a core that persists
        # backup RAM on unload must not hand run 2 the state run 1 wrote.
        save_dirs = []
        for index in range(2):
            save_dir = temp_path / ("save-%d" % index)
            save_dir.mkdir()
            save_dirs.append(save_dir)
        bios_path, _bin_path, _tracks = gate(descriptor, system_dir)
        expected = system_dir / bios_filename
        if bios_path.name != bios_filename:
            bios_path.rename(expected)
        captures = []
        for index in range(2):
            output = temp_path / ("capture-%d.json" % index)
            argv = [
                sys.executable, "-I", str(Path(__file__).resolve()),
                "--capture-once",
                "--core", str(Path(core_path).resolve()),
                "--core-sha256", core_sha256,
                "--cue", str(cue_path),
                "--system", str(system_dir),
                "--save", str(save_dirs[index]),
                "--frames", str(arguments.frames),
                "--region", region,
                "--output", str(output),
            ]
            result = collect(argv, deadline=arguments.timeout)
            require(result["error"] is None, "capture_collector_error")
            require(not result["timed_out"], "capture_timeout")
            require(not result["stdout_truncated"] and
                    not result["stderr_truncated"], "capture_output_limit")
            require(result["reaped"], "capture_not_reaped")
            require(result["return_code"] == 0, "capture_failed")
            captures.append(bounded_read(output, CAPTURE_LIMIT))
        require(captures[0] == captures[1], "capture_mismatch")
        _write_capture(destination, captures[0])


def capture_child(arguments):
    """One capture in a fresh process; the parent launches this twice."""
    require(arguments.core is not None, "core_missing")
    require(isinstance(arguments.core_sha256, str) and
            _PROBE.DIGEST_PATTERN.fullmatch(arguments.core_sha256) is not None,
            "core_sha256")
    require(arguments.cue is not None, "cue_missing")
    require(arguments.system is not None, "system_missing")
    require(arguments.save is not None, "save_missing")
    require(arguments.output is not None, "output_missing")
    require(_PROBE.is_integer(arguments.frames) and
            1 <= arguments.frames <= MAX_FRAMES, "frames_range")
    capture = capture_once(Path(arguments.core), arguments.core_sha256,
                           Path(arguments.cue), Path(arguments.system),
                           Path(arguments.save), arguments.frames,
                           region=arguments.region)
    _write_capture(arguments.output, _canonical_capture(capture))


def _probe_frame_hashes(probe_record):
    entries = probe_record.get("frame_sha256")
    require(isinstance(entries, list), "probe_frames_missing")
    mapped = {}
    for entry in entries:
        require(isinstance(entry, dict) and "frame" in entry and
                "sha256" in entry, "probe_frames_missing")
        # A plain-int frame keeps the dict key hashable; a malformed capture is
        # a typed refusal, not a TypeError from an unhashable key.
        require(_is_plain_int(entry["frame"]), "probe_frames_missing")
        mapped[entry["frame"]] = entry["sha256"]
    return mapped


def _probe_stop(probe_record):
    """The project stop, with the 1-based tick count the sample grid expects.

    `src/retail.c` selects the stop frame from `last.total_ticks`, the 1-based
    count of ticks consumed, and records it as the top-level `ticks` field.
    `first_fault.tick` is the 0-based diagnostic index (stored before the
    advance loop increments it), so it is only a fallback and is shifted by
    one to agree with the C stop sample.
    """
    ticks = probe_record.get("ticks")
    ticks = ticks if _PROBE.is_integer(ticks) else None
    stall = probe_record.get("stall")
    if isinstance(stall, dict) and stall.get("tick") is not None:
        return {"kind": "stall", "stage": None, "pc": stall.get("last_pc"),
                "address": None,
                "tick": ticks if ticks is not None else stall.get("tick")}
    fault = probe_record.get("first_fault")
    if isinstance(fault, dict):
        fault_tick = fault.get("tick")
        if ticks is None and _PROBE.is_integer(fault_tick):
            ticks = fault_tick + 1
        return {"kind": fault.get("kind"), "stage": fault.get("stage"),
                "pc": fault.get("pc"), "address": fault.get("address"),
                "tick": ticks}
    return None


def _stop_register(probe_record):
    fault = probe_record.get("first_fault")
    if not isinstance(fault, dict):
        return None
    address = fault.get("address")
    if address is None:
        return None
    # A plain-int address keeps STOP_REGISTERS.get hashable; a malformed
    # capture is a typed refusal, not a TypeError from an unhashable key.
    require(_is_plain_int(address), "probe_stop_address")
    return STOP_REGISTERS.get(address)


def _reference_writes_register(reference_map, field, stop_tick):
    """Whether the reference writes `field` at or before `stop_tick`.

    A write is a sampled value whose writable bits (REGISTER_WRITABLE_MASKS)
    differ from the register's documented reset value (REGISTER_RESET_VALUES),
    never a change from the first sampled value: a frame-1 stop whose first
    sample is already written must still see the write. Read-only strap and
    reserved bits are masked out, so ICR's NMIL policy bit cannot look like a
    write. The scan is limited to the ticks the project actually reached.
    Reference samples land on frame boundaries while a mid-frame stop does not,
    so selection is by tick, never by frame index: a sample captured after the
    project's stop cannot decide the verdict. Returns None for an unknown field
    or when the capture omits the field (the pinned core may not serialize it),
    so the caller annotates instead of guessing.
    """
    reset = REGISTER_RESET_VALUES.get(field)
    mask = REGISTER_WRITABLE_MASKS.get(field)
    if reset is None or mask is None or not _is_plain_int(stop_tick):
        return None
    values = [sample.get(field) for sample in reference_map.values()
              if isinstance(sample, dict) and
              _is_plain_int(sample.get("tick")) and
              sample["tick"] <= stop_tick]
    if not values or any(not _is_plain_int(value) for value in values):
        return None
    return any((value & mask) != (reset & mask) for value in values)


def _project_row(sample):
    return {name: sample.get(name) for name in DECOMPOSED_OBSERVABLES}


def _reference_row(sample):
    # An absent command value is unknown; compared, it would read as agreement
    # with a project that issued no command.
    for name in COMMAND_OBSERVABLES:
        require(_is_plain_int(sample.get(name)), "reference_command_absent")
    return {"pc": sample.get("master_pc"),
            "sp": sample.get("master_sp"),
            "sr": sample.get("master_sr"),
            "workram_low_sha256": sample.get("workram_low_sha256"),
            "workram_high_sha256": sample.get("workram_high_sha256"),
            "sound_ram_sha256": sample.get("sound_ram_sha256"),
            "smpc_last_command": sample.get("smpc_last_command"),
            "cd_last_command": sample.get("cd_last_command"),
            "slave_pc": sample.get("slave_pc")}


def _masked_pc(row):
    pc = row.get("pc")
    return pc & PC_ALIAS_MASK if _is_plain_int(pc) else pc


def _command_changed(row, previous):
    if previous is None:
        return False
    return row.get("smpc_last_command") != previous.get("smpc_last_command")


def _cd_command_changed(row, previous):
    if previous is None:
        return False
    return row.get("cd_last_command") != previous.get("cd_last_command")


def _command_change_mismatch(project_row, reference_row, project_prev,
                             reference_prev):
    """The first command column that changed on one side only, or None.

    Commands are compared as changes since the previous sample, never as
    absolute values: a project RESDISA completed before frame 1 is not a
    mismatch against a reference OREG31 of 0.
    """
    if _command_changed(project_row, project_prev) != \
            _command_changed(reference_row, reference_prev):
        return "smpc_last_command"
    if _cd_command_changed(project_row, project_prev) != \
            _cd_command_changed(reference_row, reference_prev):
        return "cd_last_command"
    return None


def first_mismatch(project_row, reference_row, project_prev, reference_prev):
    """Name the first deciding observable between two checkpoint rows.

    The order is PC (with the 0x20000000 alias masked), WorkRAM low, WorkRAM
    high, sound RAM, then the command-change delta. sp and sr are recorded in
    the rows but never decide.
    """
    if _masked_pc(project_row) != _masked_pc(reference_row):
        return {"observable": "pc", "project": project_row.get("pc"),
                "reference": reference_row.get("pc")}
    for name in DECIDING_ORDER[1:]:
        if project_row.get(name) != reference_row.get(name):
            return {"observable": name, "project": project_row.get(name),
                    "reference": reference_row.get(name)}
    name = _command_change_mismatch(project_row, reference_row, project_prev,
                                    reference_prev)
    if name is not None:
        return {"observable": name, "project": project_row.get(name),
                "reference": reference_row.get(name)}
    return None


def checkpoint_replay(probe_record, reference_capture):
    """Compare a fixed four-checkpoint window anchored at each run's landmark.

    Offset 0 is the anchor. It decides like any other checkpoint when both
    sides sample at the same phase; when one side stopped mid-frame and the
    other sampled a frame boundary the phases differ and it is recorded
    non-deciding. `anchor_pc_match` states whether the two runs aligned on the
    same guest PC (with the 0x20000000 alias masked), so a report can tell an
    aligned comparison from one that compared unrelated guest points; when the
    anchors differ, offsets 1+ are non-deciding. The window never exceeds
    REPLAY_CHECKPOINTS and never reads past the shorter record.
    """
    project = _probe_sample_map(probe_record)
    reference = _reference_map(reference_capture)
    project_anchor = landmark(project.values(), "pc", "project")
    reference_anchor = landmark(reference.values(), "master_pc", "reference")
    anchor_pc_match = _masked_pc(project_anchor) == _masked_pc(reference_anchor)
    checkpoints = []
    first = None
    project_prev = None
    reference_prev = None
    for offset in range(REPLAY_CHECKPOINTS):
        project_index = project_anchor["index"] + offset
        reference_index = reference_anchor["index"] + offset
        require(project_index in project, "replay_window_missing:project")
        require(reference_index in reference, "replay_window_missing:reference")
        project_sample = project[project_index]
        reference_sample = reference[reference_index]
        project_row = _project_row(project_sample)
        reference_row = _reference_row(reference_sample)
        project_phase = sample_phase(project_sample)
        reference_phase = sample_phase(reference_sample)
        mismatch = None
        deciding = False
        if project_phase == reference_phase and (offset == 0 or anchor_pc_match):
            deciding = True
            mismatch = first_mismatch(project_row, reference_row,
                                      project_prev, reference_prev)
        checkpoints.append({
            "offset": offset,
            "project_index": project_index,
            "reference_index": reference_index,
            "project": project_row,
            "reference": reference_row,
            "project_phase": project_phase,
            "reference_phase": reference_phase,
            "deciding": deciding,
            "first_mismatch": mismatch,
        })
        project_prev = project_row
        reference_prev = reference_row
        if mismatch is not None:
            first = mismatch
            break
    return {"landmark": {"project": project_anchor,
                         "reference": reference_anchor},
            "anchor_pc_match": anchor_pc_match,
            "checkpoints": checkpoints,
            "first_mismatch": first}


def _observables(project_row, reference_row, frame_hash_equal):
    observed = {name: project_row[name] == reference_row[name]
                for name in DECOMPOSED_OBSERVABLES}
    observed["frame_hash"] = frame_hash_equal
    return observed


def _compare_verdict(project_row, reference_row, observed, register,
                     reference_writes, command_change):
    """Apply the plan's verdict rule to one decomposed frame."""
    if not observed["pc"] and observed["workram_low_sha256"] and \
            observed["workram_high_sha256"]:
        return "wrongly_implemented", "pc"
    if observed["pc"] and (not observed["workram_low_sha256"] or
                           not observed["workram_high_sha256"]):
        return ("wrongly_implemented",
                "workram_low" if not observed["workram_low_sha256"]
                else "workram_high")
    if (observed["pc"] and observed["workram_low_sha256"] and
            observed["workram_high_sha256"] and
            not observed["sound_ram_sha256"]):
        return "wrongly_implemented", "sound_ram"
    # WR-01: a stop at a modelled register is stronger evidence than a
    # stop-frame command delta. Decide the register before _missing_command so a
    # reference command difference cannot preempt the register verdict.
    if register is not None:
        if reference_writes is None:
            return "unclassified", "register_unavailable:" + register
        if reference_writes:
            return "not_implemented", "register:" + register
        return "wrongly_implemented", "stop_register:" + register
    matched = (observed["pc"] and observed["workram_low_sha256"] and
               observed["workram_high_sha256"])
    # A column that changed is named ahead of a constant difference elsewhere.
    names = (COMMAND_OBSERVABLES if command_change is None
             else (command_change,))
    missing = _missing_command(project_row, reference_row, names)
    if matched and missing is not None:
        return "not_implemented", missing
    if matched and command_change is not None:
        return "unclassified", command_change
    if not observed["sp"] or not observed["sr"]:
        return "unclassified", ("sp" if not observed["sp"] else "sr")
    return "unclassified", "frame_hash"


def compare_records(probe_record, reference_capture):
    """Build the per-frame table, the first divergence and the verdict."""
    frames = probe_record.get("frames")
    require(isinstance(frames, list) and frames, "probe_frames_missing")
    stop = _probe_stop(probe_record)
    require(isinstance(stop, dict) and stop.get("tick") is not None,
            "probe_stop_missing")
    grid = sample_grid(probe_record.get("frames_observed"), stop["tick"])
    stop_frame = stop_frame_index(stop["tick"])
    reference_map = _reference_map(reference_capture)
    require(all(index in reference_map for index in grid),
            "reference_frames_missing")
    probe_map = _probe_sample_map(probe_record)
    require(all(index in probe_map for index in grid), "probe_frames_missing")
    project_hashes = _probe_frame_hashes(probe_record)
    register = _stop_register(probe_record)

    table = []
    first_divergent = None
    deciding_observable = None
    deciding_verdict = None
    project_previous = None
    reference_previous = None
    for index in grid:
        project_row = _project_row(probe_map[index])
        reference_sample = reference_map[index]
        reference_row = _reference_row(reference_sample)
        project_hash = project_hashes.get(index)
        reference_hash = reference_sample.get("frame_hash")
        if project_hash is not None:
            frame_hash_equal = project_hash == reference_hash
            differs = not frame_hash_equal
        else:
            # The stop frame has no project frame hash; its decomposed fields
            # are the evidence. Candidate fields (SP/SR) never decide, and the
            # command bytes are compared below as a change delta, never as
            # absolute values.
            frame_hash_equal = None
            differs = any(not project_row[name] == reference_row[name]
                          for name in PRIMARY_OBSERVABLES
                          if name not in COMMAND_OBSERVABLES)
            # A stop at a modelled register is itself the evidence: the project
            # could not perform the access, so the register rule must run even
            # when PC, WorkRAM and sound RAM all match. Without this, a real
            # mid-frame record (which carries no project hash for its stop
            # frame) would report no_divergence and never reach the
            # stop-register branch.
            if index == stop_frame and register is not None:
                differs = True
        # The frame hash does not cover the command columns.
        command_change = _command_change_mismatch(
            project_row, reference_row, project_previous, reference_previous)
        differs = differs or command_change is not None
        project_previous = project_row
        reference_previous = reference_row
        observed = _observables(project_row, reference_row, frame_hash_equal)
        table.append({"frame": index,
                      "project": project_row,
                      "reference": reference_row,
                      "observables": observed})
        if first_divergent is None and differs:
            first_divergent = index
            # The register rule is about the project's stop: apply it only at
            # the stop frame, and scan only the reference ticks the project
            # actually reached.
            frame_register = register if index == stop_frame else None
            reference_writes = (
                _reference_writes_register(reference_map, frame_register,
                                           stop["tick"])
                if frame_register is not None else False)
            deciding_verdict, deciding_observable = _compare_verdict(
                project_row, reference_row, observed, frame_register,
                reference_writes, command_change)

    if first_divergent is None:
        deciding_verdict, deciding_observable = "no_divergence", None

    return {
        "schema_version": COMPARISON_SCHEMA_VERSION,
        "first_divergent_frame": first_divergent,
        "observable": deciding_observable,
        "verdict": deciding_verdict,
        "project_stop": stop,
        "reference_first_divergence": (
            {"frame": first_divergent, "observable": deciding_observable}
            if first_divergent is not None else None),
        "not_compared": ["SMPC SR", "OREG10", "OREG11"],
        "table": table,
    }


def _read_json_record(path, limit, code="record_schema"):
    try:
        raw = bounded_read(Path(path), limit)
    except ValueError:
        refuse("record_limit")
    except OSError:
        refuse("record_unreadable")
    try:
        record = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        refuse("record_json")
    # Both consumers read named keys, so any non-object top-level value (a
    # list, string, number or null) is a typed refusal here rather than an
    # AttributeError traceback from compare_records.
    require(isinstance(record, dict), code)
    return record


def _read_reference_capture(path):
    capture = _read_json_record(path, CAPTURE_LIMIT, "reference_record_schema")
    require(capture.get("schema_version") == REFERENCE_CAPTURE_VERSION,
            "reference_record_stale")
    return capture


def compare_mode(arguments):
    require(arguments.probe_record is not None, "probe_record_missing")
    require(arguments.reference_record is not None, "reference_record_missing")
    probe_record = _read_json_record(arguments.probe_record,
                                     _PROBE.RECORD_LIMIT,
                                     "probe_record_schema")
    reference_capture = _read_reference_capture(arguments.reference_record)
    comparison = compare_records(probe_record, reference_capture)
    payload = json.dumps(comparison, sort_keys=True,
                         separators=(",", ":")).encode("utf-8")
    if arguments.output is not None:
        destination = resolve_record_path(arguments.output)
        _write_capture(destination, payload)
    sys.stdout.write(payload.decode("utf-8") + "\n")
    return 0


def _emit_replay(record, arguments):
    payload = json.dumps(record, sort_keys=True,
                         separators=(",", ":")).encode("utf-8")
    if arguments.output is not None:
        destination = resolve_record_path(arguments.output)
        _write_capture(destination, payload)
    sys.stdout.write(payload.decode("utf-8") + "\n")


def _cross_payload(record):
    """Serialize a cross-disc record in the locked `CROSS_DISC_KEYS` order.

    The cross record is never re-sorted: `lint_cross_record` enforces the key
    tuple, so a sorted serialization would reorder the emitted artifact into a
    shape the project's own validator refuses. Both builders insert the keys in
    `CROSS_DISC_KEYS` order; the require here keeps a future edit honest.
    """
    require(tuple(record) == CROSS_DISC_KEYS, "cross_disc_schema")
    return json.dumps(record, separators=(",", ":")).encode("utf-8")


def _emit_cross(record, arguments):
    payload = _cross_payload(record)
    if arguments.output is not None:
        destination = resolve_record_path(arguments.output)
        _write_capture(destination, payload)
    sys.stdout.write(payload.decode("utf-8") + "\n")


def _replay_refusal_record(probe_record, reference_capture, code):
    """Build the window_refusal record the report quotes when the replay stops.

    Each side's landmark is extracted in its own try/except so a side that
    never reached WorkRAM records null instead of aborting the other side.
    """
    project_landmark = None
    reference_landmark = None
    try:
        project = _probe_sample_map(probe_record)
        project_landmark = landmark(project.values(), "pc", "project")
    except Refusal:
        project_landmark = None
    try:
        reference = _reference_map(reference_capture)
        reference_landmark = landmark(reference.values(), "master_pc",
                                      "reference")
    except Refusal:
        reference_landmark = None
    # State whether the two landmarks name the same guest PC (alias-masked).
    # Both must be present; a side that never reached WorkRAM leaves it null.
    match = None
    if project_landmark is not None and reference_landmark is not None:
        match = _masked_pc(project_landmark) == _masked_pc(reference_landmark)
    return {"landmark": {"project": project_landmark,
                         "reference": reference_landmark},
            "anchor_pc_match": match,
            "checkpoints": [],
            "first_mismatch": None,
            "window_refusal": code}


def replay_mode(arguments):
    require(arguments.probe_record is not None, "probe_record_missing")
    require(arguments.reference_record is not None, "reference_record_missing")
    probe_record = _read_json_record(arguments.probe_record,
                                     _PROBE.RECORD_LIMIT,
                                     "probe_record_schema")
    reference_capture = _read_reference_capture(arguments.reference_record)
    try:
        replay = checkpoint_replay(probe_record, reference_capture)
    except Refusal as error:
        code = str(error)
        if code.startswith("landmark_missing:") or \
                code.startswith("replay_window_missing:"):
            _emit_replay(
                _replay_refusal_record(probe_record, reference_capture, code),
                arguments)
        raise
    _emit_replay(replay, arguments)
    return 0


# ---------------------------------------------------------------------------
# Probe-vs-probe cross-disc comparison (--compare-cross, Phase 78)
# ---------------------------------------------------------------------------
# The comparison record's identity is the descriptor *pair* (D-08): two peers
# named by operator label and role, never a project/reference baseline and never
# a digest. The record carries guest numbers, offsets, booleans and guest-memory
# digests only (D-03).
CROSS_DISC_KEYS = ("schema_version", "kind", "claim", "statement",
                   "descriptors", "determinism", "common_prefix",
                   "first_divergence", "landmark", "anchor_pc_match",
                   "post_anchor", "progress", "refusal")
CROSS_DISC_CLAIMS = ("unknown", "prefix_equality", "diverged",
                     "insufficient_evidence")
# Every statement reads as prefix equality / disc-independence; none names a
# firmware-level cause (D-04). The discovery logs are first-touch sets, never an
# ordered event stream.
CROSS_DISC_STATEMENTS = {
    "unknown": ("the two descriptors are compared as a peer pair; the record "
                "reports the observed common prefix and first divergence only"),
    "prefix_equality": ("the two descriptors agree on the compared pre-anchor "
                        "prefix; this is prefix equality and disc-independence"),
    "diverged": ("the two descriptors diverge inside the compared pre-anchor "
                 "prefix; the first divergence is recorded as a peer pair"),
    "insufficient_evidence": ("the comparison could not establish a prefix "
                              "because a required sample or landmark was "
                              "absent; the refusal code is recorded"),
}
# Shared-firmware wording is assembled from parts so the static owner-path scan
# cannot match its own source, and the record lint refuses it (D-04).
CROSS_DISC_WORDING = ("shared" + " BIOS", "shared" + "-BIOS",
                      "BIOS" + " mismatch", "BIOS" + " divergence",
                      "BIOS" + "-level")
CROSS_DISC_DISCOVERY = ("on_chip", "scu", "vdp2", "smpc", "smpc_commands",
                        "cd", "cd_commands")
# Refusals that mean the comparison lacked evidence (an absent or malformed
# sample/landmark), so an `insufficient_evidence` record is truthful. Every
# other refusal is an operator or schema error: the mode writes no record rather
# than mislabel it as missing evidence.
CROSS_DISC_EVIDENCE_REFUSALS = ("verdict_probe_frames", "cross_disc_entry",
                                "landmark_sample_shape",
                                "replay_window_missing")


def _entry_key(entry):
    """Return a hashable canonical key for one discovery entry.

    The `smpc_commands` entries carry an `ireg` array and the `cd_commands`
    entries carry a `cr` array, so a raw tuple of the entry's items would hold a
    list and be unhashable. Normalize every value first: a list becomes a tuple
    and a dict becomes a sorted tuple of its items, so the first-touch-set
    comparison works for every discovery entry shape.
    """
    def normalize(value):
        if isinstance(value, list):
            return tuple(normalize(item) for item in value)
        if isinstance(value, dict):
            return tuple(sorted((key, normalize(item))
                                for key, item in value.items()))
        return value

    require(isinstance(entry, dict), "cross_disc_entry")
    return tuple(sorted((key, normalize(value))
                        for key, value in entry.items()))


def _cross_reset_match(record_a, record_b):
    return (record_a.get("reset_pc") == record_b.get("reset_pc") and
            record_a.get("reset_sp") == record_b.get("reset_sp"))


def _cross_event_lists_equal(record_a, record_b):
    for name in CROSS_DISC_DISCOVERY:
        left = record_a.get(name) or []
        right = record_b.get(name) or []
        require(isinstance(left, list) and isinstance(right, list),
                "cross_disc_entry")
        if {_entry_key(entry) for entry in left} != \
                {_entry_key(entry) for entry in right}:
            return False
    return True


def _cross_prefix(record_a, record_b, anchor_a, anchor_b):
    """Compare reset identity, the first-touch sets and the pre-anchor frames.

    `frames_compared` counts the common frame indices below the earlier
    landmark; an absent landmark compares no frame and never fabricates one. A
    frame mismatch is translated to the peer pair (`a`/`b`) with its index.
    `equal` requires both anchors: an absent landmark leaves the prefix
    undefined, so it is never reported as equality even when the reset identity
    and first-touch sets match.
    """
    samples_a = _probe_sample_map(record_a)
    samples_b = _probe_sample_map(record_b)
    reset_match = _cross_reset_match(record_a, record_b)
    event_lists_equal = _cross_event_lists_equal(record_a, record_b)
    if anchor_a is None or anchor_b is None:
        frames_compared = 0
        first_divergence = None
    else:
        limit = min(anchor_a["index"], anchor_b["index"])
        common = sorted(index for index in samples_a
                        if index in samples_b and index < limit)
        frames_compared = len(common)
        first_divergence = None
        previous_a = None
        previous_b = None
        for index in common:
            row_a = _project_row(samples_a[index])
            row_b = _project_row(samples_b[index])
            mismatch = first_mismatch(row_a, row_b, previous_a, previous_b)
            previous_a = row_a
            previous_b = row_b
            if mismatch is not None:
                first_divergence = {"frame": index,
                                    "observable": mismatch["observable"],
                                    "a": mismatch["project"],
                                    "b": mismatch["reference"]}
                break
    equal = (anchor_a is not None and anchor_b is not None and
             reset_match and event_lists_equal and first_divergence is None)
    return {"reset_match": reset_match,
            "event_lists_equal": event_lists_equal,
            "frames_compared": frames_compared,
            "equal": equal,
            "first_divergence": first_divergence}


def _cross_anchor(samples, side):
    """Anchor at the first WorkRAM PC; an absent landmark is None, not a refusal."""
    try:
        return landmark(samples, "pc", side)
    except Refusal as error:
        if str(error) == "landmark_missing:" + side:
            return None
        raise


def _record_keys(value):
    """Yield every dict key in a nested JSON value (dicts and lists only)."""
    if isinstance(value, dict):
        for key, item in value.items():
            yield key
            yield from _record_keys(item)
    elif isinstance(value, list):
        for item in value:
            yield from _record_keys(item)


def lint_cross_record(record):
    """Refuse a comparison record that breaks the peer/claim/privacy contract.

    The key scans are exact-key scans, never substring scans, so the statement
    "disc-independence" is allowed while a `disc` or `bios` key is not.
    """
    require(isinstance(record, dict), "cross_disc_schema")
    for key in _record_keys(record):
        if key in ("project", "reference", "baseline"):
            refuse("cross_disc_identity")
        if key in ("descriptor_" + "sha256", "core_" + "sha256",
                   "bios", "disc"):
            refuse("cross_disc_private")
    require(record.get("claim") in CROSS_DISC_CLAIMS, "cross_disc_claim")
    payload = json.dumps(record, sort_keys=True, separators=(",", ":"))
    for pattern in CROSS_DISC_WORDING:
        require(pattern not in payload, "cross_disc_wording")
    for pattern in REPORT_FORBIDDEN:
        require(pattern not in payload, "cross_disc_private")
    require(tuple(record) == CROSS_DISC_KEYS, "cross_disc_schema")
    descriptors = record.get("descriptors")
    require(isinstance(descriptors, dict) and set(descriptors) == {"a", "b"},
            "cross_disc_schema")
    for side in ("a", "b"):
        descriptor = descriptors[side]
        require(isinstance(descriptor, dict) and
                set(descriptor) == {"label", "role"}, "cross_disc_schema")
        for field in ("label", "role"):
            value = descriptor[field]
            require(isinstance(value, str) and bool(value) and
                    "/" not in value and "\\" not in value,
                    "cross_disc_schema")


def lint_cross_readme(text):
    """Require every comparison key and claim to appear in the README (D-07).

    The documented schema must name every `CROSS_DISC_KEYS` key and every
    `CROSS_DISC_CLAIMS` value, so the next milestone can consume the record
    mechanically without the documentation drifting from the enforced constant.
    """
    require(isinstance(text, str), "cross_disc_readme_text")
    for name in CROSS_DISC_KEYS:
        require(name in text, "cross_disc_readme_key")
    for claim in CROSS_DISC_CLAIMS:
        require(claim in text, "cross_disc_readme_claim")


def compare_cross(record_a, record_b, descriptors, claim="unknown",
                  post_anchor=None):
    """Compare two probe records as a peer descriptor pair (D-03, D-04, D-08)."""
    require(claim in CROSS_DISC_CLAIMS, "cross_disc_claim")
    # `insufficient_evidence` is reserved for the refusal path, where the record
    # always carries a typed `refusal` code. A normal comparison computes a
    # prefix and records `refusal: null`, so accepting the claim here would emit
    # a record that contradicts the documented invariant.
    require(claim != "insufficient_evidence", "cross_disc_claim")
    samples_a = _probe_sample_map(record_a)
    samples_b = _probe_sample_map(record_b)
    anchor_a = _cross_anchor(samples_a.values(), "a")
    anchor_b = _cross_anchor(samples_b.values(), "b")
    if anchor_a is not None and anchor_b is not None:
        anchor_pc_match = _masked_pc(anchor_a) == _masked_pc(anchor_b)
    else:
        anchor_pc_match = None
    prefix = _cross_prefix(record_a, record_b, anchor_a, anchor_b)
    common_prefix = {"reset_match": prefix["reset_match"],
                     "event_lists_equal": prefix["event_lists_equal"],
                     "frames_compared": prefix["frames_compared"],
                     "equal": prefix["equal"]}
    record = {
        "schema_version": 1,
        "kind": "cross_disc_prefix",
        "claim": claim,
        "statement": CROSS_DISC_STATEMENTS[claim],
        "descriptors": descriptors,
        "determinism": {"inputs": 2, "per_input_runs": 2},
        "common_prefix": common_prefix,
        "first_divergence": prefix["first_divergence"],
        "landmark": {"a": anchor_a, "b": anchor_b},
        "anchor_pc_match": anchor_pc_match,
        "post_anchor": post_anchor,
        "progress": {"a": _PROBE.progress_observations(record_a),
                     "b": _PROBE.progress_observations(record_b)},
        "refusal": None,
    }
    require(tuple(record) == CROSS_DISC_KEYS, "cross_disc_schema")
    lint_cross_record(record)
    return record


def _cross_refusal_record(record_a, record_b, descriptors, code,
                          post_anchor=None):
    """Build the insufficient_evidence record emitted before a typed refusal."""
    anchor_a = None
    anchor_b = None
    try:
        anchor_a = _cross_anchor(_probe_sample_map(record_a).values(), "a")
    except Refusal:
        anchor_a = None
    try:
        anchor_b = _cross_anchor(_probe_sample_map(record_b).values(), "b")
    except Refusal:
        anchor_b = None
    if anchor_a is not None and anchor_b is not None:
        anchor_pc_match = _masked_pc(anchor_a) == _masked_pc(anchor_b)
    else:
        anchor_pc_match = None
    return {
        "schema_version": 1,
        "kind": "cross_disc_prefix",
        "claim": "insufficient_evidence",
        "statement": CROSS_DISC_STATEMENTS["insufficient_evidence"],
        "descriptors": descriptors,
        "determinism": {"inputs": 2, "per_input_runs": 2},
        "common_prefix": {"reset_match": _cross_reset_match(record_a, record_b),
                          "event_lists_equal": False,
                          "frames_compared": 0,
                          "equal": False},
        "first_divergence": None,
        "landmark": {"a": anchor_a, "b": anchor_b},
        "anchor_pc_match": anchor_pc_match,
        "post_anchor": post_anchor,
        "progress": {"a": _PROBE.progress_observations(record_a),
                     "b": _PROBE.progress_observations(record_b)},
        "refusal": code,
    }


def _cross_refusal(record_a, record_b, descriptors, code, post_anchor=None):
    """Build the refusal record for an evidence refusal, or None.

    Only an evidence refusal (an absent or malformed sample/landmark) is
    truthfully described by the `insufficient_evidence` statement. An operator
    or schema refusal returns None so the mode writes nothing instead of a
    mislabeled record. The built record is linted before it is returned, so an
    invalid descriptor or record shape is never emitted; a builder refusal is
    swallowed and the original refusal is re-raised by the caller.
    """
    if not code.startswith(CROSS_DISC_EVIDENCE_REFUSALS):
        return None
    try:
        record = _cross_refusal_record(record_a, record_b, descriptors, code,
                                       post_anchor=post_anchor)
        lint_cross_record(record)
    except Refusal:
        return None
    return record


def compare_cross_mode(arguments):
    require(arguments.probe_record is not None, "probe_record_missing")
    require(arguments.probe_record_b is not None, "probe_record_b_missing")
    record_a = _read_json_record(arguments.probe_record,
                                 _PROBE.RECORD_LIMIT,
                                 "probe_record_schema")
    record_b = _read_json_record(arguments.probe_record_b,
                                 _PROBE.RECORD_LIMIT,
                                 "probe_record_schema")
    descriptors = {
        "a": {"label": arguments.label_a, "role": arguments.role_a},
        "b": {"label": arguments.label_b, "role": arguments.role_b},
    }
    try:
        record = compare_cross(record_a, record_b, descriptors,
                               claim=arguments.claim)
    except Refusal as error:
        refusal = _cross_refusal(record_a, record_b, descriptors, str(error))
        if refusal is not None:
            _emit_cross(refusal, arguments)
        raise
    _emit_cross(record, arguments)
    return 0


def post_anchor_window(record_a, record_b, anchor_a, anchor_b,
                       anchor_pc_match):
    """Measure the bounded post-anchor window between two probe records.

    The window decides only where both anchors name the same guest PC, sit on
    the same phase and a post-anchor sample exists; anything else is a typed
    refusal, never a guessed checkpoint table. The window walks offsets 1
    through `REPLAY_CHECKPOINTS - 1` from each anchor and never reads past the
    shorter record, so a missing sample ends the window non-deciding rather
    than fabricating one. A missing landmark is `landmark_missing`, a differing
    anchor PC is `anchor_mismatch` (with `anchor_pc_match:false`) and a
    boundary-vs-stop anchor is `phase_mismatch`. Each post-anchor sample pair is
    phase-checked before it decides (mirroring `checkpoint_replay`): a boundary
    sample against a mid-frame stop names the same index at two different guest
    times, so it is `phase_mismatch` rather than a false divergence.
    """
    if anchor_a is None or anchor_b is None:
        return {"decided": False, "anchor_mismatch": False,
                "anchor_pc_match": None, "window_refusal": "landmark_missing",
                "first_mismatch": None}
    if not anchor_pc_match:
        return {"decided": False, "anchor_mismatch": True,
                "anchor_pc_match": False, "window_refusal": None,
                "first_mismatch": None}
    if anchor_a["phase"] != anchor_b["phase"]:
        return {"decided": False, "anchor_mismatch": False,
                "anchor_pc_match": True, "window_refusal": "phase_mismatch",
                "first_mismatch": None}
    samples_a = _probe_sample_map(record_a)
    samples_b = _probe_sample_map(record_b)
    previous_a = _project_row(samples_a[anchor_a["index"]])
    previous_b = _project_row(samples_b[anchor_b["index"]])
    first = None
    for offset in range(1, REPLAY_CHECKPOINTS):
        index_a = anchor_a["index"] + offset
        index_b = anchor_b["index"] + offset
        if index_a not in samples_a:
            return {"decided": False, "anchor_mismatch": False,
                    "anchor_pc_match": True,
                    "window_refusal": "replay_window_missing:a",
                    "first_mismatch": None}
        if index_b not in samples_b:
            return {"decided": False, "anchor_mismatch": False,
                    "anchor_pc_match": True,
                    "window_refusal": "replay_window_missing:b",
                    "first_mismatch": None}
        sample_a = samples_a[index_a]
        sample_b = samples_b[index_b]
        if sample_phase(sample_a) != sample_phase(sample_b):
            return {"decided": False, "anchor_mismatch": False,
                    "anchor_pc_match": True,
                    "window_refusal": "phase_mismatch",
                    "first_mismatch": None}
        row_a = _project_row(sample_a)
        row_b = _project_row(sample_b)
        mismatch = first_mismatch(row_a, row_b, previous_a, previous_b)
        previous_a = row_a
        previous_b = row_b
        if mismatch is not None:
            first = {"frame": index_a, "observable": mismatch["observable"],
                     "a": mismatch["project"], "b": mismatch["reference"]}
            break
    return {"decided": True, "anchor_mismatch": False,
            "anchor_pc_match": True, "window_refusal": None,
            "first_mismatch": first}


def replay_cross_mode(arguments):
    require(arguments.probe_record is not None, "probe_record_missing")
    require(arguments.probe_record_b is not None, "probe_record_b_missing")
    record_a = _read_json_record(arguments.probe_record,
                                 _PROBE.RECORD_LIMIT,
                                 "probe_record_schema")
    record_b = _read_json_record(arguments.probe_record_b,
                                 _PROBE.RECORD_LIMIT,
                                 "probe_record_schema")
    descriptors = {
        "a": {"label": arguments.label_a, "role": arguments.role_a},
        "b": {"label": arguments.label_b, "role": arguments.role_b},
    }
    window = None
    try:
        anchor_a = _cross_anchor(_probe_sample_map(record_a).values(), "a")
        anchor_b = _cross_anchor(_probe_sample_map(record_b).values(), "b")
        if anchor_a is not None and anchor_b is not None:
            anchor_pc_match = _masked_pc(anchor_a) == _masked_pc(anchor_b)
        else:
            anchor_pc_match = None
        window = post_anchor_window(record_a, record_b, anchor_a, anchor_b,
                                    anchor_pc_match)
        record = compare_cross(record_a, record_b, descriptors,
                               claim=arguments.claim, post_anchor=window)
    except Refusal as error:
        refusal = _cross_refusal(record_a, record_b, descriptors, str(error),
                                 post_anchor=window)
        if refusal is not None:
            _emit_cross(refusal, arguments)
        raise
    _emit_cross(record, arguments)
    return 0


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


def control_landmark_extraction():
    # A project-like frames list: BIOS frames 1-6, then a mid-frame stop at
    # frame 7 whose PC is in WorkRAM.
    project_frames = [
        {"index": index, "tick": index * TICKS_PER_FRAME, "pc": 0x000002B6}
        for index in range(1, 7)]
    project_frames.append({"index": 7, "tick": 7 * TICKS_PER_FRAME + 123,
                           "pc": 0x0600073A})
    found = landmark(project_frames, "pc", "project")
    require(found["index"] == 7, "self_test_landmark_project_index")
    require(found["phase"] == "stop", "self_test_landmark_project_phase")
    require(found["pc"] == 0x0600073A, "self_test_landmark_project_pc")
    require(found["tick"] == 7 * TICKS_PER_FRAME + 123,
            "self_test_landmark_project_tick")

    # A reference-like samples list: BIOS frames 1-41, then a boundary frame 42.
    reference_samples = [
        {"index": index, "tick": index * TICKS_PER_FRAME,
         "master_pc": 0x000002B6}
        for index in range(1, 42)]
    reference_samples.append({"index": 42, "tick": 42 * TICKS_PER_FRAME,
                              "master_pc": 0x0600165E})
    found = landmark(reference_samples, "master_pc", "reference")
    require(found["index"] == 42, "self_test_landmark_reference_index")
    require(found["phase"] == "boundary", "self_test_landmark_reference_phase")
    require(found["pc"] == 0x0600165E, "self_test_landmark_reference_pc")


def control_landmark_alias():
    samples = [{"index": 3, "tick": 3 * TICKS_PER_FRAME, "pc": 0x2600073A}]
    found = landmark(samples, "pc", "project")
    require(found["index"] == 3, "self_test_landmark_alias_index")
    require(found["pc"] == 0x2600073A, "self_test_landmark_alias_pc")
    require(in_workram(0x0600073A), "self_test_landmark_workram")
    require(in_workram(0x2600073A), "self_test_landmark_alias_workram")
    require(not in_workram(0x000002B6), "self_test_landmark_bios")
    # A boundary sample records its phase, not a stop.
    require(sample_phase({"index": 3, "tick": 3 * TICKS_PER_FRAME}) ==
            "boundary", "self_test_landmark_boundary_phase")


def control_landmark_missing():
    project = [{"index": index, "tick": index * TICKS_PER_FRAME,
                "pc": 0x000002B6} for index in range(1, 5)]
    _PROBE.expect_refusal("landmark_missing:project", landmark, project, "pc",
                          "project")
    reference = [{"index": index, "tick": index * TICKS_PER_FRAME,
                  "master_pc": 0x000002B6} for index in range(1, 5)]
    _PROBE.expect_refusal("landmark_missing:reference", landmark, reference,
                          "master_pc", "reference")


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
    # The grid is 1-based: a zero count still selects frame 1, never frame 0.
    require(sample_grid(0, 0) == [1], "self_test_grid_zero")
    # WR-04: an unbounded frames_observed would allocate a huge grid; a value
    # above MAX_FRAMES or a bool is a typed refusal, not an OOM/hang.
    _PROBE.expect_refusal("sample_grid_frames", sample_grid, MAX_FRAMES + 1, 0)
    _PROBE.expect_refusal("sample_grid_frames", sample_grid, True, 0)
    require(sample_grid(MAX_FRAMES, 0) == list(range(1, MAX_FRAMES + 1)),
            "self_test_grid_max")


def control_stop_tick_convention():
    """The grid uses the same 1-based stop tick as src/retail.c's sample.

    `first_fault.tick` is the 0-based diagnostic index, so the comparator must
    use the record's top-level `ticks` (`last.total_ticks`). A fault on tick 0
    selects frame 1, and a fault on a frame boundary k*TICKS_PER_FRAME selects
    frame k+1 rather than k.
    """
    for fault_tick, expected_frame in ((0, 1), (TICKS_PER_FRAME, 2),
                                       (2 * TICKS_PER_FRAME, 3)):
        record = {
            "ticks": fault_tick + 1,
            "first_fault": {"kind": "data_range", "stage": "on_chip",
                            "pc": 0x100, "address": 0xFFFFFE60,
                            "tick": fault_tick},
        }
        stop = _probe_stop(record)
        require(stop is not None and stop["tick"] == fault_tick + 1,
                "self_test_stop_tick")
        require(sample_grid(0, stop["tick"]) == [expected_frame],
                "self_test_stop_frame")
    # A record without the top-level count falls back to the 0-based index + 1.
    record = {"first_fault": {"kind": "data_range", "stage": "on_chip",
                              "pc": 0x100, "address": 0xFFFFFE60, "tick": 0}}
    require(_probe_stop(record)["tick"] == 1, "self_test_stop_tick_fallback")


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


def control_two_capture_identical():
    stub = ROOT / "tests" / "reference_stub.py"
    capture_bytes = capture_from_stub(stub, 3, (1, 2, 3))
    try:
        capture = json.loads(capture_bytes.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        refuse("self_test_capture_json")
    samples = capture.get("samples")
    require(isinstance(samples, list) and len(samples) == 3,
            "self_test_capture_samples")
    require([sample["index"] for sample in samples] == [1, 2, 3],
            "self_test_capture_index")
    high_raw = b"\x22\x11" + bytes(WORKRAM_BYTES - 2)
    low_guest = guest_order(bytes(WORKRAM_BYTES))
    high_guest = guest_order(high_raw)
    sound_guest = guest_order(bytes(SOUND_RAM_BYTES))
    expected_high = hashlib.sha256(high_guest).hexdigest()
    for sample in samples:
        require(sample["workram_high_sha256"] == expected_high,
                "self_test_capture_workram")
        # WR-01: the capture path emits vcra; the synthetic state has no VCRA
        # field, so it is null rather than an invented value.
        require("vcra" in sample and sample["vcra"] is None,
                "self_test_capture_vcra")
        cpu = {"pc": sample["master_pc"], "sr": sample["master_sr"],
               "r": [0] * 15 + [sample["master_sp"]]}
        require(sample["frame_hash"] ==
                frame_hash(sample["index"], cpu, low_guest, high_guest, sound_guest),
                "self_test_capture_frame_hash")
    text = capture_bytes.decode("utf-8")
    require(str(ROOT) not in text, "self_test_capture_path")
    require("/tmp" not in text and "/private/" not in text,
            "self_test_capture_path")
    require("timestamp" not in text, "self_test_capture_timestamp")


def control_capture_vcr_fields():
    # VCR-03: the capture decodes VCRA-VCRD. The stub state has no VCR fields,
    # so each one is recorded as typed absence (None), never a zero-filled value.
    capture_bytes = capture_from_stub(ROOT / "tests" / "reference_stub.py",
                                      1, (1,))
    try:
        capture = json.loads(capture_bytes.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError):
        refuse("self_test_capture_vcr_json")
    samples = capture.get("samples")
    require(isinstance(samples, list) and samples,
            "self_test_capture_vcr_samples")
    sample = samples[0]
    for name in ("vcrb", "vcrc", "vcrd"):
        require(name in sample and sample[name] is None,
                "self_test_capture_vcr_field")


def control_state_vcr_decode():
    """A present VCRB/C/D field decodes; an absent one is not invented.

    `control_capture_vcr_fields` only proves the absent path (the stub state
    has no VCR fields), so removing a name from the `cpu_state()` decode tuple
    would still leave every capture control green. This variant carries the
    three fields with distinct values so a swapped or dropped mapping fails.
    """
    values = {"VCRB": 0x1234, "VCRC": 0x5678, "VCRD": 0x7F00}
    fixture = _fixture_module()
    data = fixture.state(
        pc=0x2B6, sr=0x0F0, vbr=0, workram_low=bytes(WORKRAM_BYTES),
        cpu_fields={name: struct.pack("<H", value)
                    for name, value in values.items()})
    for section in ("SH2-M", "SH2-S"):
        decoded = cpu_state(data, section)
        for name, value in values.items():
            require(decoded.get(name.lower()) == value,
                    "self_test_vcr_decode " + section + " " + name)
    # The canonical fixture carries no VCR field, so the decoder must report
    # typed absence rather than a zero-filled register.
    canonical = cpu_state(_canonical_fixture(), "SH2-M")
    for name in ("vcrb", "vcrc", "vcrd"):
        require(name not in canonical, "self_test_vcr_absent " + name)


COMMAND_SAMPLE_KEYS = ("smpc_last_command", "cd_last_command", "smpc_ireg",
                       "cd_ctr_cd", "scu_imask")


def control_capture_command_values():
    """The capture reads the command fields under the names the core saves."""
    capture_bytes = capture_from_stub(ROOT / "tests" / "reference_stub.py",
                                      1, (1,))
    try:
        sample = json.loads(capture_bytes.decode("utf-8"))["samples"][0]
    except (UnicodeDecodeError, json.JSONDecodeError):
        refuse("self_test_capture_command_json")
    expected = (6, 1, "a1a2a3a4a5a6a7", "c1c2c3c4c5c6c7c8", 0x3FBD)
    for name, value in zip(COMMAND_SAMPLE_KEYS, expected):
        require(name in sample and sample[name] == value,
                "self_test_capture_command_value")


def control_capture_command_absent():
    """A missing section or field is null, never a zero."""
    fixture = _fixture_module()
    other = {"SR": b"\x00"}
    low = bytes(WORKRAM_BYTES)
    high = bytes(WORKRAM_BYTES)
    for extra in ({}, {"smpc": other, "cdb": other, "scu": other}):
        with tempfile.TemporaryDirectory(prefix="vs-reference-control-") as temp:
            output = Path(temp)
            (output / "state-1.bin").write_bytes(fixture.state(
                pc=0x2B6, sr=0x0F0, vbr=0, workram_low=low,
                workram_high=high, **extra))
            (output / "workram-1.bin").write_bytes(low + high)
            sample = _extract_stub_capture(output, (1,))["samples"][0]
        for name in COMMAND_SAMPLE_KEYS:
            require(name in sample and sample[name] is None,
                    "self_test_capture_command_absent")
    # A command field of the wrong size is refused, never read at an offset.
    for extra in ({"smpc": {"OREG": bytes(31)}},
                  {"cdb": {"CTR.Command": bytes(2)}}):
        with tempfile.TemporaryDirectory(prefix="vs-reference-control-") as temp:
            output = Path(temp)
            (output / "state-1.bin").write_bytes(fixture.state(
                pc=0x2B6, sr=0x0F0, vbr=0, workram_low=low,
                workram_high=high, **extra))
            (output / "workram-1.bin").write_bytes(low + high)
            _PROBE.expect_refusal("state_field_command", _extract_stub_capture,
                                  output, (1,))


class _StubCore:
    """A synthetic libretro core for the capture-control tests.

    It implements only the ABI surface `capture_once` touches, so the
    load-refusal path runs without a private core. Every method is a plain
    function so the harness can set `.argtypes`/`.restype` on it.
    """

    def __init__(self, load_result, serialize_size=0):
        self.load_result = load_result
        self.serialize_size = serialize_size
        self.unloaded = 0
        self.deinited = 0
        self.environment = None
        self.retro_init = lambda: None
        self.retro_set_environment = lambda callback: setattr(
            self, "environment", callback)
        self.retro_set_video_refresh = lambda callback: None
        self.retro_set_audio_sample = lambda callback: None
        self.retro_set_audio_sample_batch = lambda callback: None
        self.retro_set_input_poll = lambda callback: None
        self.retro_set_input_state = lambda callback: None
        self.retro_load_game = lambda info: self.load_result
        self.retro_run = lambda: None
        self.retro_serialize_size = lambda: self.serialize_size
        self.retro_serialize = lambda buffer, size: True
        self.retro_get_memory_data = lambda kind: None
        self.retro_get_memory_size = lambda kind: 0
        self.retro_unload_game = lambda: setattr(
            self, "unloaded", self.unloaded + 1)
        self.retro_deinit = lambda: setattr(
            self, "deinited", self.deinited + 1)


def control_capture_load_refusal():
    """A refused load stays typed and must not unload; a loaded core still does."""
    with tempfile.TemporaryDirectory(prefix="vs-reference-control-") as temp:
        root = Path(temp)
        core_path = root / "stub-core.bin"
        core_path.write_bytes(b"synthetic core")
        core_sha256 = hashlib.sha256(core_path.read_bytes()).hexdigest()
        cue_path = root / "disc.cue"
        system_dir = root / "system"
        save_dir = root / "save"

        refused = _StubCore(load_result=False)
        _PROBE.expect_refusal(
            "core_load_failed", capture_once, core_path, core_sha256, cue_path,
            system_dir, save_dir, 1, lambda path: refused)
        require(refused.unloaded == 0,
                "self_test_capture_unload_after_refusal")
        require(refused.deinited == 1,
                "self_test_capture_deinit_after_refusal")

        # A successful load followed by a later refusal still unloads exactly
        # once, so the load-tracking flag does not skip a real unload.
        broken = _StubCore(load_result=True, serialize_size=0)
        _PROBE.expect_refusal(
            "core_serialize_size", capture_once, core_path, core_sha256,
            cue_path, system_dir, save_dir, 1, lambda path: broken)
        require(broken.unloaded == 1, "self_test_capture_unload_after_load")
        require(broken.deinited == 1, "self_test_capture_deinit_after_load")


LIVE_FIELDS = {"smpc": {"OREG": bytes(32), "IREG": bytes(7)},
               "cdb": {"CTR.Command": b"\x00", "CTR.CD": bytes(8)},
               "scu": {"IMask": bytes(4)}}


def _live_state(sections_fields=LIVE_FIELDS):
    """A synthetic state carrying the command fields a live capture reads."""
    return _fixture_module().state(
        pc=0x2B6, sr=0x0F0, vbr=0, workram_low=bytes(WORKRAM_BYTES),
        **sections_fields)


class _LiveStubCore(_StubCore):
    """A stub core whose run succeeds and serves one synthetic state."""

    def __init__(self, state_bytes):
        super().__init__(load_result=True, serialize_size=len(state_bytes))
        ctypes, _game_info, _variable = _abi()
        workram = ctypes.create_string_buffer(2 * WORKRAM_BYTES)

        def serialize(buffer, size):
            ctypes.memmove(buffer, state_bytes, len(state_bytes))
            return True

        self.retro_serialize = serialize
        self.retro_get_memory_data = lambda kind: ctypes.addressof(workram)
        self.retro_get_memory_size = lambda kind: len(workram)


def _live_capture(root, state_bytes):
    """One frame through `capture_once` against the succeeding stub core."""
    core_path = root / "stub-core.bin"
    core_path.write_bytes(b"synthetic core")
    core_sha256 = hashlib.sha256(core_path.read_bytes()).hexdigest()
    stub = _LiveStubCore(state_bytes)
    return capture_once(core_path, core_sha256, root / "disc.cue",
                        root / "system", root / "save", 1, lambda path: stub)


def control_reference_capture_stale():
    """Compare and replay accept only the version the live capture writes."""
    with tempfile.TemporaryDirectory(prefix="vs-reference-control-") as temp:
        root = Path(temp)
        live = _live_capture(root, _live_state())
        require(live["schema_version"] == REFERENCE_CAPTURE_VERSION,
                "self_test_capture_version_written")
        probe_path = root / "probe.json"
        reference_path = root / "reference.json"
        arguments = argparse.Namespace(probe_record=str(probe_path),
                                       reference_record=str(reference_path),
                                       output=None)
        for mode, (probe_record, reference) in (
                (compare_mode, _synthetic_compare_records()),
                (replay_mode, _replay_records([{}] * 4, [{}] * 4))):
            probe_path.write_text(json.dumps(probe_record), encoding="utf-8")
            for stale in ({}, {"schema_version": 1}):
                reference_path.write_text(json.dumps(dict(reference, **stale)),
                                          encoding="utf-8")
                _PROBE.expect_refusal("reference_record_stale", mode,
                                      arguments)
            reference_path.write_text(json.dumps(dict(
                reference, schema_version=REFERENCE_CAPTURE_VERSION)),
                encoding="utf-8")
            with contextlib.redirect_stdout(io.StringIO()):
                require(mode(arguments) == 0, "self_test_capture_current")


def control_live_capture_command_fields():
    """The live capture refuses a command field that is absent or misshapen."""
    with tempfile.TemporaryDirectory(prefix="vs-reference-control-") as temp:
        root = Path(temp)
        sample = _live_capture(root, _live_state())["samples"][0]
        require(all(sample[name] is not None for name in COMMAND_SAMPLE_KEYS),
                "self_test_capture_live_fields")
        for section, present in LIVE_FIELDS.items():
            for name, payload in present.items():
                # SR keeps the section in the state when the field is dropped.
                without = {other: value for other, value in present.items()
                           if other != name}
                without["SR"] = b"\x00"
                _PROBE.expect_refusal(
                    "state_field_command_absent", _live_capture, root,
                    _live_state(dict(LIVE_FIELDS, **{section: without})))
                # Two bytes short is still a whole number of 16-bit words.
                for width in (max(len(payload) - 2, 0), len(payload) - 1,
                              len(payload) + 1):
                    changed = dict(present, **{name: bytes(width)})
                    _PROBE.expect_refusal(
                        "state_field_command", _live_capture, root,
                        _live_state(dict(LIVE_FIELDS, **{section: changed})))


def control_region_parameterization():
    """The region value reaches the core environment callback end-to-end."""
    ctypes, _game_info, RetroVariable = _abi()
    with tempfile.TemporaryDirectory(prefix="vs-reference-control-") as temp:
        root = Path(temp)
        core_path = root / "stub-core.bin"
        core_path.write_bytes(b"synthetic core")
        core_sha256 = hashlib.sha256(core_path.read_bytes()).hexdigest()
        cue_path = root / "disc.cue"
        system_dir = root / "system"
        save_dir = root / "save"

        def observed(region):
            # A zero serialize size refuses after _install_abi has run, so the
            # callback is installed and the load path stayed typed.
            stub = _StubCore(load_result=True, serialize_size=0)
            if region is None:
                _PROBE.expect_refusal(
                    "core_serialize_size", capture_once, core_path,
                    core_sha256, cue_path, system_dir, save_dir, 1,
                    lambda path: stub)
            else:
                _PROBE.expect_refusal(
                    "core_serialize_size", capture_once, core_path,
                    core_sha256, cue_path, system_dir, save_dir, 1,
                    lambda path: stub, region=region)
            require(stub.environment is not None,
                    "self_test_region_environment")
            variable = RetroVariable(key=b"beetle_saturn_region", value=None)
            require(bool(stub.environment(15, ctypes.byref(variable))),
                    "self_test_region_accept")
            return variable.value

        require(observed("Japan") == b"Japan", "self_test_region_japan")
        require(observed(None) == b"Europe", "self_test_region_default")


def control_region_map():
    """The region map, the Europe default and the parent-to-child threading."""
    require(REGION_BIOS_FILENAME["Europe"] == BIOS_FILENAME,
            "self_test_region_europe_filename")
    require(REGION_BIOS_FILENAME["North America"] == BIOS_FILENAME,
            "self_test_region_north_america_filename")
    require(REGION_BIOS_FILENAME["Japan"] != BIOS_FILENAME,
            "self_test_region_japan_filename")
    parser = build_argument_parser()
    require(parser.parse_args(["--run"]).region == "Europe",
            "self_test_region_parser_default")
    require(parser.parse_args(["--run", "--region", "Japan"]).region ==
            "Japan", "self_test_region_parser_label")
    # The fresh-child argv and the ABI encode cannot be dropped silently: a
    # source scan fails if either threading line is removed.
    source = (ROOT / "scripts" / "reference.py").read_text(encoding="utf-8")
    require('"--region", region' in source, "self_test_region_child_argv")
    require('region.encode("utf-8")' in source, "self_test_region_abi_encode")


def _synthetic_compare_records():
    """A probe record and capture whose grid is frames 1..7 and all match."""
    digest = hashlib.sha256(b"region").hexdigest()
    frames = []
    samples = []
    for index in range(1, 8):
        frames.append({
            "index": index, "tick": index * TICKS_PER_FRAME,
            "pc": 0x000002B6, "sp": 0x06002000, "sr": 0x0F0,
            "workram_low_sha256": digest, "workram_high_sha256": digest,
            "sound_ram_sha256": digest,
            "smpc_last_command": 0, "cd_last_command": 0,
        })
        samples.append({
            "index": index, "tick": index * TICKS_PER_FRAME,
            "master_pc": 0x000002B6, "master_sp": 0x06002000,
            "master_sr": 0x0F0, "master_vbr": 0,
            "slave_pc": 0x000002B6, "slave_sp": 0x06002000,
            "slave_sr": 0x0F0, "slave_vbr": 0,
            "ipra": 0, "iprb": 0, "vcrwdt": 0, "icr": 0,
            "workram_low_sha256": digest, "workram_high_sha256": digest,
            "sound_ram_sha256": digest, "frame_hash": "a" * 64,
            "smpc_last_command": 0, "cd_last_command": 0,
        })
    probe_record = {
        "frames_observed": 6,
        "ticks": 2101367,
        "first_fault": None,
        "stall": {"last_pc": 0x000002B6, "pending_device": "frame_budget",
                  "tick": 2101367},
        "frame_sha256": [{"frame": index, "sha256": "a" * 64}
                         for index in range(1, 7)],
        "frames": frames,
    }
    return probe_record, {"samples": samples}


def _stop_frame_records(fault_tick, frame_count, stop_index):
    """A fault stop record whose boundary frames 1..frame_count all match."""
    digest = hashlib.sha256(b"region").hexdigest()
    frames = []
    samples = []
    for index in range(1, frame_count + 1):
        frames.append({
            "index": index, "tick": index * TICKS_PER_FRAME,
            "pc": 0x000002B6, "sp": 0x06002000, "sr": 0x0F0,
            "workram_low_sha256": digest, "workram_high_sha256": digest,
            "sound_ram_sha256": digest,
            "smpc_last_command": 0, "cd_last_command": 0,
        })
        samples.append({
            "index": index, "tick": index * TICKS_PER_FRAME,
            "master_pc": 0x000002B6, "master_sp": 0x06002000,
            "master_sr": 0x0F0, "master_vbr": 0,
            "slave_pc": 0x000002B6, "slave_sp": 0x06002000,
            "slave_sr": 0x0F0, "slave_vbr": 0,
            "ipra": 0, "iprb": 0, "vcrwdt": 0, "icr": 0,
            "workram_low_sha256": digest, "workram_high_sha256": digest,
            "sound_ram_sha256": digest, "frame_hash": "a" * 64,
            "smpc_last_command": 0, "cd_last_command": 0,
        })
    # The stop sample sits inside the next frame and carries no frame hash.
    frames.append({
        "index": stop_index, "tick": fault_tick + 1,
        "pc": 0x000002B6, "sp": 0x06002000, "sr": 0x0F0,
        "workram_low_sha256": digest, "workram_high_sha256": digest,
        "sound_ram_sha256": digest,
        "smpc_last_command": 0, "cd_last_command": 0,
    })
    samples.append({
        "index": stop_index, "tick": stop_index * TICKS_PER_FRAME,
        "master_pc": 0x000002B6, "master_sp": 0x06002000,
        "master_sr": 0x0F0, "master_vbr": 0,
        "slave_pc": 0x000002B6, "slave_sp": 0x06002000,
        "slave_sr": 0x0F0, "slave_vbr": 0,
        "ipra": 0, "iprb": 0, "vcrwdt": 0, "icr": 0,
        "workram_low_sha256": digest, "workram_high_sha256": digest,
        "sound_ram_sha256": digest, "frame_hash": "a" * 64,
        "smpc_last_command": 0, "cd_last_command": 0,
    })
    probe_record = {
        "ticks": fault_tick + 1,
        "frames_observed": frame_count,
        "first_fault": {"kind": "data_range", "stage": "on_chip",
                        "pc": 0x000002B6, "address": 0xFFFFFE60,
                        "tick": fault_tick},
        "stall": None,
        "frame_sha256": [{"frame": index, "sha256": "a" * 64}
                         for index in range(1, frame_count + 1)],
        "frames": frames,
    }
    return probe_record, {"samples": samples}


def _boundary_stop_records(stop_frame, reference_iprb):
    """A stop exactly on a frame boundary, with a per-frame reference register."""
    digest = hashlib.sha256(b"region").hexdigest()
    frames = []
    samples = []
    for index in range(1, stop_frame + 1):
        frames.append({
            "index": index, "tick": index * TICKS_PER_FRAME,
            "pc": 0x000002B6, "sp": 0x06002000, "sr": 0x0F0,
            "workram_low_sha256": digest, "workram_high_sha256": digest,
            "sound_ram_sha256": digest,
            "smpc_last_command": 0, "cd_last_command": 0,
        })
        samples.append({
            "index": index, "tick": index * TICKS_PER_FRAME,
            "master_pc": 0x000002B6, "master_sp": 0x06002000,
            "master_sr": 0x0F0, "master_vbr": 0,
            "slave_pc": 0x000002B6, "slave_sp": 0x06002000,
            "slave_sr": 0x0F0, "slave_vbr": 0,
            "ipra": 0, "iprb": reference_iprb[index - 1],
            "vcrwdt": 0, "icr": 0, "vcra": 0,
            "vcrb": 0, "vcrc": 0, "vcrd": 0,
            "workram_low_sha256": digest, "workram_high_sha256": digest,
            "sound_ram_sha256": digest,
            "frame_hash": "a" * 64 if index < stop_frame else "b" * 64,
            "smpc_last_command": 0, "cd_last_command": 0,
        })
    probe_record = {
        "ticks": stop_frame * TICKS_PER_FRAME,
        "frames_observed": stop_frame,
        "first_fault": {"kind": "data_range", "stage": "on_chip",
                        "pc": 0x000002B6, "address": 0xFFFFFE60,
                        "tick": stop_frame * TICKS_PER_FRAME - 1},
        "stall": None,
        "frame_sha256": [{"frame": index, "sha256": "a" * 64}
                         for index in range(1, stop_frame + 1)],
        "frames": frames,
    }
    return probe_record, {"samples": samples}


def control_register_rule_scope():
    # A reference register write after the project's stop frame must not decide.
    probe_record, reference = _boundary_stop_records(2, [0, 0])
    reference["samples"].append({
        "index": 3, "tick": 3 * TICKS_PER_FRAME,
        "master_pc": 0x000002B6, "master_sp": 0x06002000,
        "master_sr": 0x0F0, "master_vbr": 0,
        "slave_pc": 0x000002B6, "slave_sp": 0x06002000,
        "slave_sr": 0x0F0, "slave_vbr": 0,
        "ipra": 0, "iprb": 0x0100, "vcrwdt": 0, "icr": 0,
        "workram_low_sha256": hashlib.sha256(b"region").hexdigest(),
        "workram_high_sha256": hashlib.sha256(b"region").hexdigest(),
        "sound_ram_sha256": hashlib.sha256(b"region").hexdigest(),
        "frame_hash": "a" * 64, "smpc_last_command": 0, "cd_last_command": 0,
    })
    result = compare_records(probe_record, reference)
    require(result["first_divergent_frame"] == 2,
            "self_test_register_stop_frame")
    require(result["observable"] == "stop_register:iprb",
            "self_test_register_after_stop")
    require(result["verdict"] == "wrongly_implemented",
            "self_test_register_after_stop_verdict")
    # A write at or before the stop frame flips the verdict. The value must set
    # a writable IPRB bit (bits 15-8), not a reserved one.
    probe_record, reference = _boundary_stop_records(2, [0x0F00, 0x0000])
    result = compare_records(probe_record, reference)
    require(result["observable"] == "register:iprb",
            "self_test_register_before_stop")
    require(result["verdict"] == "not_implemented",
            "self_test_register_before_stop_verdict")
    # The register rule is not applied at a non-stop frame.
    probe_record, reference = _boundary_stop_records(2, [0, 0])
    reference["samples"][0]["frame_hash"] = "b" * 64
    reference["samples"][1]["frame_hash"] = "a" * 64
    result = compare_records(probe_record, reference)
    require(result["first_divergent_frame"] == 1,
            "self_test_register_non_stop_frame")
    require(result["observable"] == "frame_hash",
            "self_test_register_non_stop_observable")
    require(result["verdict"] == "unclassified",
            "self_test_register_non_stop_verdict")
    # A capture without the register field annotates instead of guessing.
    probe_record, reference = _boundary_stop_records(2, [None, None])
    result = compare_records(probe_record, reference)
    require(result["observable"] == "register_unavailable:iprb",
            "self_test_register_unavailable")
    require(result["verdict"] == "unclassified",
            "self_test_register_unavailable_verdict")


def control_register_reset_frame_one():
    # WR-03: a frame-1 stop whose reference IPRB is already written must read
    # not_implemented. Comparing against the first sample would call it
    # wrongly_implemented because there is only one sample.
    probe_record, reference = _boundary_stop_records(1, [0x0F00])
    result = compare_records(probe_record, reference)
    require(result["observable"] == "register:iprb",
            "self_test_register_reset_written")
    require(result["verdict"] == "not_implemented",
            "self_test_register_reset_written_verdict")
    # A reference still at the documented reset value is the project's own
    # missing write: wrongly_implemented at the stop register.
    probe_record, reference = _boundary_stop_records(1, [0x0000])
    result = compare_records(probe_record, reference)
    require(result["observable"] == "stop_register:iprb",
            "self_test_register_reset_unchanged")
    require(result["verdict"] == "wrongly_implemented",
            "self_test_register_reset_unchanged_verdict")
    # A capture that omits the field annotates; it never guesses a write.
    probe_record, reference = _boundary_stop_records(1, [None])
    result = compare_records(probe_record, reference)
    require(result["observable"] == "register_unavailable:iprb",
            "self_test_register_reset_missing")
    require(result["verdict"] == "unclassified",
            "self_test_register_reset_missing_verdict")


def control_register_reset_unknown():
    # An unknown field has no documented reset value, so the detector refuses
    # to decide instead of inventing one.
    require(_reference_writes_register({1: {"index": 1}}, "unknown", 1) is None,
            "self_test_register_unknown_field")
    # A known field whose samples omit it is unavailable, not a write.
    require(_reference_writes_register({1: {"index": 1}}, "iprb", 1) is None,
            "self_test_register_missing_field")
    # The documented reset value itself is not a write; any other value is.
    require(_reference_writes_register({1: {"index": 1, "tick": 1,
                                            "iprb": 0x0000}},
                                       "iprb", 1) is False,
            "self_test_register_reset_value")
    require(_reference_writes_register({1: {"index": 1, "tick": 1,
                                            "iprb": 0x0F00}},
                                       "iprb", 1) is True,
            "self_test_register_written_value")


def control_register_writable_mask():
    # WR-01: ICR's NMIL bit (0x8000) is a model-policy strap, not a writable
    # bit. A serialized ICR that keeps it high must not look like a write.
    require(_reference_writes_register(
        {1: {"index": 1, "tick": 1, "icr": 0x8000}}, "icr", 1) is False,
        "self_test_register_icr_strap")
    require(_reference_writes_register(
        {1: {"index": 1, "tick": 1, "icr": 0x0000}}, "icr", 1) is False,
        "self_test_register_icr_reset")
    require(_reference_writes_register(
        {1: {"index": 1, "tick": 1, "icr": 0x0101}}, "icr", 1) is True,
        "self_test_register_icr_written")
    # A reserved bit alone is masked out, so it is not a write either.
    require(_reference_writes_register(
        {1: {"index": 1, "tick": 1, "icr": 0xC000}}, "icr", 1) is False,
        "self_test_register_icr_reserved")


def control_register_midframe_stop():
    # CR-01: a reference sample captured after a mid-frame stop must not decide.
    # The project stops inside frame 7 (tick 6*TICKS + 123); the only reference
    # sample that has written IPRB is the frame-7 boundary at 7*TICKS, 142,217
    # ticks later. Counting by frame index would call this not_implemented;
    # counting by tick leaves it wrongly_implemented at the stop register.
    probe_record, reference = _boundary_stop_records(
        7, [0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0F00])
    stop_tick = 6 * TICKS_PER_FRAME + 123
    probe_record["ticks"] = stop_tick
    probe_record["frames"][-1]["tick"] = stop_tick
    result = compare_records(probe_record, reference)
    require(result["first_divergent_frame"] == 7,
            "self_test_register_midframe_frame")
    require(result["observable"] == "stop_register:iprb",
            "self_test_register_midframe_observable")
    require(result["verdict"] == "wrongly_implemented",
            "self_test_register_midframe_verdict")


def control_register_midframe_realistic():
    # CR-01: the real mid-frame record has no project frame hash for its stop
    # frame, so the register rule must decide from the stop itself. PC, WorkRAM
    # and sound RAM all match here; the VCRA stop is the only evidence.
    probe_record, reference = _stop_frame_records(TICKS_PER_FRAME, 1, 2)
    probe_record["first_fault"]["address"] = 0xFFFFFE62
    for sample in reference["samples"]:
        sample["vcra"] = 0
    result = compare_records(probe_record, reference)
    require(result["first_divergent_frame"] == 2,
            "self_test_register_midframe_real_frame")
    require(result["observable"] == "stop_register:vcra",
            "self_test_register_midframe_real_observable")
    require(result["verdict"] == "wrongly_implemented",
            "self_test_register_midframe_real_verdict")
    # A reference VCRA write within the reached ticks flips the verdict.
    probe_record, reference = _stop_frame_records(TICKS_PER_FRAME, 1, 2)
    probe_record["first_fault"]["address"] = 0xFFFFFE62
    reference["samples"][0]["vcra"] = 0x0F0F
    result = compare_records(probe_record, reference)
    require(result["observable"] == "register:vcra",
            "self_test_register_midframe_real_written")
    require(result["verdict"] == "not_implemented",
            "self_test_register_midframe_real_written_verdict")


def control_register_vcra():
    # WR-05: VCRA (0xFFFFFE62/0xFFFFFE63) is the next measured blocker. A VCRA
    # stop must name its register instead of falling through to unclassified.
    for address in (0xFFFFFE62, 0xFFFFFE63):
        probe_record, reference = _boundary_stop_records(2, [0, 0])
        probe_record["first_fault"]["address"] = address
        result = compare_records(probe_record, reference)
        require(result["observable"] == "stop_register:vcra",
                "self_test_register_vcra_reset")
        require(result["verdict"] == "wrongly_implemented",
                "self_test_register_vcra_reset_verdict")
    # A reference VCRA write within the reached ticks flips the verdict.
    probe_record, reference = _boundary_stop_records(2, [0, 0])
    probe_record["first_fault"]["address"] = 0xFFFFFE62
    reference["samples"][-1]["vcra"] = 0x0F0F
    result = compare_records(probe_record, reference)
    require(result["observable"] == "register:vcra",
            "self_test_register_vcra_written")
    require(result["verdict"] == "not_implemented",
            "self_test_register_vcra_written_verdict")


def control_register_vcrb_c_d():
    """The VCRB/C/D stops name the right register and honour its mask.

    The VCR group extends to 0xFFFFFE64-0xFFFFFE69, but every other register
    control stops at IPRB or VCRA. Without this control a swapped address, a
    wrong name, or a wrong reset/mask entry on the three new registers would
    pass the whole self-test.
    """
    for address, name in ((0xFFFFFE64, "vcrb"), (0xFFFFFE65, "vcrb"),
                          (0xFFFFFE66, "vcrc"), (0xFFFFFE67, "vcrc"),
                          (0xFFFFFE68, "vcrd"), (0xFFFFFE69, "vcrd")):
        probe_record, reference = _boundary_stop_records(2, [0, 0])
        probe_record["first_fault"]["address"] = address
        # At the documented reset value the reference has written nothing, so
        # the stop is upstream and the register is named, not unclassified.
        result = compare_records(probe_record, reference)
        require(result["observable"] == "stop_register:" + name,
                "self_test_register_vcr_reset " + name)
        require(result["verdict"] == "wrongly_implemented",
                "self_test_register_vcr_reset_verdict " + name)
        # A value confined to reserved bits is not a write: VCRB/VCRC keep
        # 0x7F7F (bits 15 and 7 reserved) and VCRD keeps 0x7F00 (its whole low
        # byte reserved). A wrong mask would call these writes.
        reference["samples"][-1][name] = 0x00FF if name == "vcrd" else 0x8080
        result = compare_records(probe_record, reference)
        require(result["observable"] == "stop_register:" + name,
                "self_test_register_vcr_reserved " + name)
        # A writable bit set is a reference write: the project missed it.
        reference["samples"][-1][name] = 0x0F00 if name == "vcrd" else 0x0F0F
        result = compare_records(probe_record, reference)
        require(result["observable"] == "register:" + name,
                "self_test_register_vcr_written " + name)
        require(result["verdict"] == "not_implemented",
                "self_test_register_vcr_written_verdict " + name)


def control_register_preempts_command():
    # WR-01: a stop-frame command difference must not mask the register stop.
    # The reference has a non-zero SMPC command while the project records 0, so
    # the old order returned not_implemented/smpc_last_command. The register
    # stop must win: wrongly_implemented/stop_register:vcra.
    probe_record, reference = _boundary_stop_records(2, [0, 0])
    probe_record["first_fault"]["address"] = 0xFFFFFE62
    reference["samples"][-1]["smpc_last_command"] = 0x01
    result = compare_records(probe_record, reference)
    require(result["observable"] == "stop_register:vcra",
            "self_test_register_preempts_command_observable")
    require(result["verdict"] == "wrongly_implemented",
            "self_test_register_preempts_command_verdict")


def control_compare_stop_frame_alignment():
    # A fault on tick 0 selects frame 1; the old 0-based grid selected frame 0
    # and refused reference_frames_missing instead of comparing. The fault is a
    # non-register address so the stop-register rule does not preempt the grid
    # assertion: a stop at a modelled register always decides (CR-01).
    probe_record, reference = _stop_frame_records(0, 0, 1)
    probe_record["first_fault"]["address"] = 0x06000000
    result = compare_records(probe_record, reference)
    require([row["frame"] for row in result["table"]] == [1],
            "self_test_stop_grid_first")
    require(result["first_divergent_frame"] is None,
            "self_test_stop_grid_first_divergence")
    # A fault on the frame-1 boundary selects frame 2; the old grid stopped at
    # frame 1 and silently excluded the actual stop frame.
    probe_record, reference = _stop_frame_records(TICKS_PER_FRAME, 1, 2)
    reference["samples"][-1]["master_pc"] = 0x000002B2
    result = compare_records(probe_record, reference)
    require([row["frame"] for row in result["table"]] == [1, 2],
            "self_test_stop_grid_boundary")
    require(result["first_divergent_frame"] == 2,
            "self_test_stop_grid_boundary_divergence")
    require(result["observable"] == "pc",
            "self_test_stop_grid_boundary_observable")


def control_compare_stop_command_delta():
    # WR-04: the stop frame's command bytes are a change delta, not an absolute
    # value. A project RESDISA (26) that completed before frame 1 is not a
    # mismatch against a reference last-command of 0 when PC and memory match.
    probe_record, reference = _stop_frame_records(TICKS_PER_FRAME, 1, 2)
    probe_record["first_fault"]["address"] = 0x06000000
    for sample in probe_record["frames"]:
        sample["smpc_last_command"] = 26
    result = compare_records(probe_record, reference)
    require(result["first_divergent_frame"] is None,
            "self_test_compare_stop_command_frame")
    require(result["verdict"] == "no_divergence",
            "self_test_compare_stop_command_verdict")
    # A change first seen at the stop frame is a difference.
    probe_record, reference = _stop_frame_records(TICKS_PER_FRAME, 1, 2)
    probe_record["first_fault"]["address"] = 0x06000000
    probe_record["frames"][-1]["smpc_last_command"] = 26
    result = compare_records(probe_record, reference)
    require(result["first_divergent_frame"] == 2,
            "self_test_compare_stop_command_change_frame")
    require(result["observable"] == "smpc_last_command",
            "self_test_compare_stop_command_change_observable")
    # A non-command field divergence at the stop frame still decides.
    probe_record, reference = _stop_frame_records(TICKS_PER_FRAME, 1, 2)
    reference["samples"][-1]["master_pc"] = 0x000002B2
    result = compare_records(probe_record, reference)
    require(result["observable"] == "pc",
            "self_test_compare_stop_command_pc")


def control_compare_command_change():
    """A command change on one side only is a difference, named by column."""
    def outcome(probe_record, reference):
        result = compare_records(probe_record, reference)
        return (result["first_divergent_frame"], result["verdict"],
                result["observable"])

    for name in COMMAND_OBSERVABLES:
        # The reference issues a command at frame 2; the project never does.
        probe_record, reference = _synthetic_compare_records()
        for sample in reference["samples"][1:]:
            sample[name] = 16
        require(outcome(probe_record, reference) ==
                (2, "not_implemented", name),
                "self_test_compare_command_reference")
        # The project changes at frame 3 and the reference does not.
        probe_record, reference = _synthetic_compare_records()
        for sample in probe_record["frames"][2:]:
            sample[name] = 16
        require(outcome(probe_record, reference) == (3, "unclassified", name),
                "self_test_compare_command_project")
    # The column that changed is named, not a constant difference in the other.
    probe_record, reference = _synthetic_compare_records()
    for sample in reference["samples"]:
        sample["smpc_last_command"] = 16
    for sample in reference["samples"][2:]:
        sample["cd_last_command"] = 1
    require(outcome(probe_record, reference) ==
            (3, "not_implemented", "cd_last_command"),
            "self_test_compare_command_column")
    # A constant difference is not a change.
    probe_record, reference = _synthetic_compare_records()
    for sample in probe_record["frames"]:
        sample["smpc_last_command"] = 26
    require(outcome(probe_record, reference) == (None, "no_divergence", None),
            "self_test_compare_command_constant")


def control_compare_grid_selection():
    # The Phase 73 stop tick 2,101,367 is frame 7; the probe grid selects
    # frames 1..7 and the matching reference samples produce no divergence.
    probe_record, reference = _synthetic_compare_records()
    result = compare_records(probe_record, reference)
    require([row["frame"] for row in result["table"]] == [1, 2, 3, 4, 5, 6, 7],
            "self_test_compare_grid")
    require(result["first_divergent_frame"] is None,
            "self_test_compare_grid_divergence")
    require(result["verdict"] == "no_divergence",
            "self_test_compare_grid_verdict")
    # The stop frame has no project frame hash; a differing PC there is still
    # detected from the decomposed fields.
    probe_record, reference = _synthetic_compare_records()
    reference["samples"][-1]["master_pc"] = 0x000002B2
    result = compare_records(probe_record, reference)
    require(result["first_divergent_frame"] == 7,
            "self_test_compare_grid_stop_frame")
    require(result["observable"] == "pc", "self_test_compare_grid_observable")
    require(result["verdict"] == "wrongly_implemented",
            "self_test_compare_grid_stop_verdict")


def control_compare_shape_refused():
    probe_record, reference = _synthetic_compare_records()
    no_frames = dict(probe_record)
    no_frames["frames"] = []
    _PROBE.expect_refusal("probe_frames_missing", compare_records,
                          no_frames, reference)
    short_reference = {"samples": reference["samples"][:-1]}
    _PROBE.expect_refusal("reference_frames_missing", compare_records,
                          probe_record, short_reference)
    # A record whose top-level value is not an object is refused where it is
    # read, with a code naming the file, instead of raising AttributeError from
    # compare_records. `null`/`true`/`0` and the two containers are all shapes
    # json.loads accepts but neither consumer can use.
    with tempfile.TemporaryDirectory(prefix="vs-reference-control-") as temp:
        path = Path(temp) / "record.json"
        for payload in (b"[]", b"\"text\"", b"0", b"null", b"true"):
            path.write_bytes(payload)
            for code in ("probe_record_schema", "reference_record_schema"):
                _PROBE.expect_refusal(code, _read_json_record, path,
                                      _PROBE.RECORD_LIMIT, code)
        path.write_bytes(b"{}")
        require(_read_json_record(path, _PROBE.RECORD_LIMIT) == {},
                "self_test_record_object")


def control_record_index_refused():
    # WR-03: a malformed index is a typed refusal, not a TypeError from an
    # unhashable dict key or a mixed-key sort. Strings, lists, dicts and bools
    # are all rejected on both the probe and reference side.
    for bad in ("1", [1], {"a": 1}, True):
        _PROBE.expect_refusal("verdict_probe_frames", _probe_sample_map,
                              {"frames": [{"index": bad}]})
        _PROBE.expect_refusal("verdict_reference_frames", _reference_map,
                              {"samples": [{"index": bad}]})
    # WR-02: the sibling record keys are validated too. A malformed frame key
    # or fault address is a typed refusal, not an unhashable-key TypeError.
    for bad in ("1", [1], {"a": 1}, True):
        _PROBE.expect_refusal(
            "probe_frames_missing", _probe_frame_hashes,
            {"frame_sha256": [{"frame": bad, "sha256": "a" * 64}]})
        _PROBE.expect_refusal(
            "probe_stop_address", _stop_register,
            {"first_fault": {"address": bad}})


def _replay_records(project_specs, reference_specs):
    """Build a probe record and reference capture for the replay controls.

    Each spec overrides the default observables for one sample; the defaults
    agree on every deciding field and sit in WorkRAM, so the first sample is
    the landmark and offsets 1-3 decide unless a control changes one.
    """
    digest = hashlib.sha256(b"region").hexdigest()
    project_frames = []
    for index, spec in enumerate(project_specs, start=1):
        project_frames.append({
            "index": index,
            "tick": spec.get("tick", index * TICKS_PER_FRAME),
            "pc": spec.get("pc", 0x06001000),
            "sp": spec.get("sp", 0x06002000),
            "sr": spec.get("sr", 0x0F0),
            "workram_low_sha256": spec.get("workram_low_sha256", digest),
            "workram_high_sha256": spec.get("workram_high_sha256", digest),
            "sound_ram_sha256": spec.get("sound_ram_sha256", digest),
            "smpc_last_command": spec.get("smpc_last_command", 0),
            "cd_last_command": spec.get("cd_last_command", 0),
        })
    reference_samples = []
    for index, spec in enumerate(reference_specs, start=1):
        reference_samples.append({
            "index": index,
            "tick": spec.get("tick", index * TICKS_PER_FRAME),
            "master_pc": spec.get("master_pc", 0x06001000),
            "master_sp": spec.get("master_sp", 0x06002000),
            "master_sr": spec.get("master_sr", 0x0F0),
            "master_vbr": 0,
            "slave_pc": 0, "slave_sp": 0, "slave_sr": 0, "slave_vbr": 0,
            "ipra": 0, "iprb": 0, "vcrwdt": 0, "icr": 0,
            "workram_low_sha256": spec.get("workram_low_sha256", digest),
            "workram_high_sha256": spec.get("workram_high_sha256", digest),
            "sound_ram_sha256": spec.get("sound_ram_sha256", digest),
            "frame_hash": "a" * 64,
            "smpc_last_command": spec.get("smpc_last_command", 0),
            "cd_last_command": spec.get("cd_last_command", 0),
        })
    probe_record = {"ticks": len(project_specs) * TICKS_PER_FRAME,
                    "frames_observed": len(project_specs),
                    "first_fault": None, "stall": None,
                    "frame_sha256": [], "frames": project_frames}
    return probe_record, {"samples": reference_samples}


def control_replay_no_mismatch():
    project, reference = _replay_records([{}, {}, {}, {}], [{}, {}, {}, {}])
    result = checkpoint_replay(project, reference)
    require(result["first_mismatch"] is None, "self_test_replay_no_mismatch")
    require(len(result["checkpoints"]) == REPLAY_CHECKPOINTS,
            "self_test_replay_window_size")
    require(result["landmark"]["project"]["index"] == 1,
            "self_test_replay_project_anchor")
    require(result["landmark"]["reference"]["index"] == 1,
            "self_test_replay_reference_anchor")
    require(result["anchor_pc_match"] is True,
            "self_test_replay_anchor_match")
    require(result["checkpoints"][0]["deciding"] is True,
            "self_test_replay_anchor_decides")
    require(result["checkpoints"][0]["first_mismatch"] is None,
            "self_test_replay_anchor_mismatch")


def control_replay_anchor_mismatch():
    # WR-02: each side's landmark is its own first WorkRAM PC. When they differ
    # the runs were never aligned, so offset 0 decides and reports the PC
    # divergence instead of silently comparing unrelated guest points.
    project, reference = _replay_records(
        [{"pc": 0x0600073A}, {}, {}, {}],
        [{"master_pc": 0x0600165E}, {}, {}, {}])
    result = checkpoint_replay(project, reference)
    require(result["anchor_pc_match"] is False,
            "self_test_replay_anchor_mismatch_flag")
    require(result["first_mismatch"] is not None,
            "self_test_replay_anchor_mismatch_first")
    require(result["first_mismatch"]["observable"] == "pc",
            "self_test_replay_anchor_mismatch_observable")
    require(result["checkpoints"][0]["deciding"] is True,
            "self_test_replay_anchor_mismatch_deciding")
    # The alias-masked forms name the same landmark.
    project, reference = _replay_records(
        [{"pc": 0x2600073A}, {}, {}, {}],
        [{"master_pc": 0x0600073A}, {}, {}, {}])
    result = checkpoint_replay(project, reference)
    require(result["anchor_pc_match"] is True,
            "self_test_replay_anchor_alias")
    require(result["first_mismatch"] is None,
            "self_test_replay_anchor_alias_mismatch")


def control_replay_first_mismatch():
    project, reference = _replay_records(
        [{}, {}, {"pc": 0x06002000}, {}],
        [{}, {}, {"master_pc": 0x06001000}, {}])
    result = checkpoint_replay(project, reference)
    require(result["first_mismatch"] is not None,
            "self_test_replay_first_missing")
    require(result["first_mismatch"]["observable"] == "pc",
            "self_test_replay_first_observable")
    deciding = [row for row in result["checkpoints"] if row["deciding"]]
    require(deciding and deciding[-1]["offset"] == 2,
            "self_test_replay_first_offset")
    require(len(result["checkpoints"]) == 3,
            "self_test_replay_stops_at_mismatch")


def control_replay_stop_phase():
    # A mid-frame project stop against a reference boundary is non-deciding.
    project, reference = _replay_records(
        [{}, {}, {}, {"tick": 4 * TICKS_PER_FRAME + 100, "pc": 0x06003000}],
        [{}, {}, {}, {}])
    result = checkpoint_replay(project, reference)
    require(result["first_mismatch"] is None,
            "self_test_replay_stop_phase_mismatch")
    last = result["checkpoints"][-1]
    require(last["offset"] == 3, "self_test_replay_stop_phase_offset")
    require(last["project_phase"] == "stop",
            "self_test_replay_stop_phase_project")
    require(last["reference_phase"] == "boundary",
            "self_test_replay_stop_phase_reference")
    require(last["deciding"] is False,
            "self_test_replay_stop_phase_deciding")
    # The same fixture with a boundary PC difference at offset 2 still decides.
    project, reference = _replay_records(
        [{}, {}, {"pc": 0x06002000},
         {"tick": 4 * TICKS_PER_FRAME + 100, "pc": 0x06003000}],
        [{}, {}, {}, {}])
    result = checkpoint_replay(project, reference)
    require(result["first_mismatch"] is not None,
            "self_test_replay_boundary_missing")
    require(result["first_mismatch"]["observable"] == "pc",
            "self_test_replay_boundary_observable")
    deciding = [row for row in result["checkpoints"] if row["deciding"]]
    require(deciding and deciding[-1]["offset"] == 2,
            "self_test_replay_boundary_offset")


def control_replay_window_missing():
    # A reference with three samples cannot cover offsets 0-3.
    project, reference = _replay_records([{}, {}, {}, {}], [{}, {}, {}])
    _PROBE.expect_refusal("replay_window_missing:reference",
                          checkpoint_replay, project, reference)
    # A project with three samples refuses naming the project side.
    project, reference = _replay_records([{}, {}, {}], [{}, {}, {}, {}])
    _PROBE.expect_refusal("replay_window_missing:project",
                          checkpoint_replay, project, reference)
    # WR-03: the refusal record states whether the two extracted landmarks name
    # the same guest PC (alias-masked), not a hardcoded null.
    project, reference = _replay_records([{}, {}, {}, {}], [{}, {}, {}])
    record = _replay_refusal_record(project, reference,
                                    "replay_window_missing:reference")
    require(record["anchor_pc_match"] is True,
            "self_test_replay_refusal_anchor_match")
    project, reference = _replay_records(
        [{"pc": 0x0600073A}, {}, {}, {}],
        [{"master_pc": 0x0600165E}, {}, {}])
    record = _replay_refusal_record(project, reference,
                                    "replay_window_missing:reference")
    require(record["anchor_pc_match"] is False,
            "self_test_replay_refusal_anchor_mismatch")
    project, reference = _replay_records(
        [{"pc": 0x2600073A}, {}, {}, {}],
        [{"master_pc": 0x0600073A}, {}, {}])
    record = _replay_refusal_record(project, reference,
                                    "replay_window_missing:reference")
    require(record["anchor_pc_match"] is True,
            "self_test_replay_refusal_anchor_alias")
    # Through --replay, the refusal writes a record and re-raises so the CLI
    # exits 2.
    project, reference = _replay_records([{}, {}, {}, {}], [{}, {}, {}])
    with tempfile.TemporaryDirectory(prefix="vs-replay-control-") as temp:
        probe_path = Path(temp) / "probe.json"
        reference_path = Path(temp) / "reference.json"
        output_path = Path(temp) / "replay.json"
        probe_path.write_text(json.dumps(project), encoding="utf-8")
        reference_path.write_text(json.dumps(dict(
            reference, schema_version=REFERENCE_CAPTURE_VERSION)),
            encoding="utf-8")
        arguments = argparse.Namespace(probe_record=str(probe_path),
                                       reference_record=str(reference_path),
                                       output=str(output_path))
        try:
            replay_mode(arguments)
        except Refusal as error:
            require(str(error) == "replay_window_missing:reference",
                    "self_test_replay_refusal_code")
        else:
            require(False, "self_test_replay_refusal_not_raised")
        record = json.loads(output_path.read_text(encoding="utf-8"))
        require(record["window_refusal"] == "replay_window_missing:reference",
                "self_test_replay_refusal_record")
        require(record["checkpoints"] == [],
                "self_test_replay_refusal_checkpoints")
        require(record["first_mismatch"] is None,
                "self_test_replay_refusal_mismatch")
        require(record["landmark"]["project"] is not None,
                "self_test_replay_refusal_project_landmark")
        require(record["landmark"]["reference"] is not None,
                "self_test_replay_refusal_reference_landmark")


def control_replay_checkpoint_bound():
    project_specs = [{} for _ in range(10)]
    reference_specs = [{} for _ in range(10)]
    # A mismatch at offset 5 is outside the four-checkpoint window.
    project_specs[5] = {"pc": 0x06004000}
    project, reference = _replay_records(project_specs, reference_specs)
    result = checkpoint_replay(project, reference)
    require(len(result["checkpoints"]) == REPLAY_CHECKPOINTS,
            "self_test_replay_bound")
    require(result["first_mismatch"] is None,
            "self_test_replay_bound_mismatch")
    require(all(row["offset"] < REPLAY_CHECKPOINTS
                for row in result["checkpoints"]),
            "self_test_replay_bound_offsets")
    require(not any(row["offset"] == 5 for row in result["checkpoints"]),
            "self_test_replay_bound_no_five")


def control_replay_command_change():
    # The project's RESDISA (26) completed before frame 1; the reference reads
    # 0 at every checkpoint. Neither side changes, so the absolute difference
    # is not a mismatch.
    project, reference = _replay_records(
        [{"smpc_last_command": 26} for _ in range(4)],
        [{"smpc_last_command": 0} for _ in range(4)])
    result = checkpoint_replay(project, reference)
    require(result["first_mismatch"] is None,
            "self_test_replay_command_absolute")
    # A reference change at offset 2 with no project change is a mismatch.
    project, reference = _replay_records(
        [{}, {}, {}, {}],
        [{}, {}, {"smpc_last_command": 5}, {}])
    result = checkpoint_replay(project, reference)
    require(result["first_mismatch"] is not None,
            "self_test_replay_command_missing")
    require(result["first_mismatch"]["observable"] == "smpc_last_command",
            "self_test_replay_command_observable")
    deciding = [row for row in result["checkpoints"] if row["deciding"]]
    require(deciding and deciding[-1]["offset"] == 2,
            "self_test_replay_command_offset")


def _cross_control_descriptors():
    return {"a": {"label": "a", "role": "probe"},
            "b": {"label": "b", "role": "probe"}}


def _cross_mode_arguments(path_a, path_b, output=None, label_a="a",
                          label_b="b", role_a="probe", role_b="probe",
                          claim="unknown"):
    """Build the argparse namespace the cross-disc modes read."""
    return argparse.Namespace(
        probe_record=str(path_a), probe_record_b=str(path_b),
        label_a=label_a, label_b=label_b, role_a=role_a, role_b=role_b,
        claim=claim, output=None if output is None else str(output))


def control_reference_command_absent():
    """A reference sample without a command value is refused, never compared."""
    for name in COMMAND_OBSERVABLES:
        for keep_key in (True, False):
            compare_project, compare_reference = _synthetic_compare_records()
            replay_project, replay_reference = _replay_records([{}] * 4,
                                                               [{}] * 4)
            for sample in (compare_reference["samples"] +
                           replay_reference["samples"]):
                if keep_key:
                    sample[name] = None
                else:
                    del sample[name]
            _PROBE.expect_refusal("reference_command_absent", compare_records,
                                  compare_project, compare_reference)
            _PROBE.expect_refusal("reference_command_absent",
                                  checkpoint_replay, replay_project,
                                  replay_reference)


def control_cross_compare_shape():
    record_a, _ = _replay_records([{}, {}, {}], [])
    record_b, _ = _replay_records([{}, {}, {}], [])
    record = compare_cross(record_a, record_b, _cross_control_descriptors())
    require(tuple(record) == CROSS_DISC_KEYS, "self_test_cross_schema")
    require(record["claim"] == "unknown", "self_test_cross_claim_default")
    require(set(record["descriptors"]) == {"a", "b"},
            "self_test_cross_descriptors")
    for side in ("a", "b"):
        require(set(record["descriptors"][side]) == {"label", "role"},
                "self_test_cross_descriptor_fields")
    require(record["refusal"] is None, "self_test_cross_refusal")
    # Both anchors sit at index 1, so no pre-anchor frame is compared.
    require(record["common_prefix"]["frames_compared"] == 0,
            "self_test_cross_prefix_count")
    require(record["first_divergence"] is None,
            "self_test_cross_no_divergence")
    require(set(record["landmark"]) == {"a", "b"},
            "self_test_cross_landmark_pair")
    # A non-WorkRAM first sample on both sides moves the anchor to index 2, so
    # the differing index-1 PC is inside the compared prefix and must diverge.
    record_a, _ = _replay_records([{"pc": 0x00001000},
                                   {"pc": 0x06001000}], [])
    record_b, _ = _replay_records([{"pc": 0x00002000},
                                   {"pc": 0x06001000}], [])
    diverged = compare_cross(record_a, record_b, _cross_control_descriptors())
    divergence = diverged["first_divergence"]
    require(isinstance(divergence, dict), "self_test_cross_divergence")
    require(divergence["frame"] == 1 and
            divergence["observable"] == "pc", "self_test_cross_divergence_shape")
    require("a" in divergence and "b" in divergence and
            "project" not in divergence and "reference" not in divergence,
            "self_test_cross_divergence_pair")
    # The command logs carry arrays (`ireg`, `cr`); the canonical key must stay
    # hashable so the first-touch-set comparison cannot raise TypeError.
    smpc_entry = {"tick": 1, "pc": 0x06001000, "command": 0x11,
                  "ireg": [1, 2, 3, 4, 5, 6, 7]}
    cd_entry = {"tick": 1, "pc": 0x06001000, "command": 0x01,
                "cr": [1, 0, 0, 0], "status": 2, "refusal": 0}
    require(_entry_key(smpc_entry) == _entry_key(dict(smpc_entry)),
            "self_test_cross_entry_key")
    require(isinstance(hash(_entry_key(smpc_entry)), int) and
            isinstance(hash(_entry_key(cd_entry)), int),
            "self_test_cross_entry_hash")
    record_a, _ = _replay_records([{}, {}], [])
    record_b, _ = _replay_records([{}, {}], [])
    record_a["smpc_commands"] = [smpc_entry]
    record_a["cd_commands"] = [cd_entry]
    record_b["smpc_commands"] = [dict(smpc_entry)]
    record_b["cd_commands"] = [dict(cd_entry)]
    lists = compare_cross(record_a, record_b, _cross_control_descriptors())
    require(lists["common_prefix"]["event_lists_equal"] is True,
            "self_test_cross_entry_equal")


def _cross_control_record():
    record_a, _ = _replay_records([{}, {}], [])
    record_b, _ = _replay_records([{}, {}], [])
    return compare_cross(record_a, record_b, _cross_control_descriptors())


def _cross_control_copy(record):
    return json.loads(json.dumps(record))


def control_cross_disc_identity():
    record = _cross_control_record()
    require(set(record["descriptors"]) == {"a", "b"},
            "self_test_cross_identity_pair")
    for side in ("a", "b"):
        require(set(record["descriptors"][side]) == {"label", "role"},
                "self_test_cross_identity_fields")
    keys = set(_record_keys(record))
    require(not keys & {"project", "reference", "baseline"},
            "self_test_cross_identity_keys")
    require(set(record["landmark"]) == {"a", "b"},
            "self_test_cross_identity_landmark")
    mutated = _cross_control_copy(record)
    mutated["descriptors"]["project"] = {"label": "x", "role": "y"}
    _PROBE.expect_refusal("cross_disc_identity", lint_cross_record, mutated)


def control_cross_disc_claim():
    record_a, _ = _replay_records([{}, {}], [])
    record_b, _ = _replay_records([{}, {}], [])
    require(compare_cross(record_a, record_b,
                          _cross_control_descriptors())["claim"] == "unknown",
            "self_test_cross_claim_default")
    for claim in ("unknown", "prefix_equality", "diverged"):
        record = compare_cross(record_a, record_b, _cross_control_descriptors(),
                               claim=claim)
        require(record["claim"] == claim and
                record["statement"] == CROSS_DISC_STATEMENTS[claim],
                "self_test_cross_claim_vocabulary")
    # WR-04: `insufficient_evidence` is reserved for the refusal path; the
    # normal comparison records `refusal: null`, so it is refused here.
    _PROBE.expect_refusal("cross_disc_claim", compare_cross, record_a,
                          record_b, _cross_control_descriptors(),
                          claim="insufficient_evidence")
    _PROBE.expect_refusal("cross_disc_claim", compare_cross, record_a,
                          record_b, _cross_control_descriptors(),
                          claim="bogus")
    mutated = _cross_control_copy(_cross_control_record())
    mutated["statement"] = "the runs share a " + "shared" + "-BIOS diagnosis"
    _PROBE.expect_refusal("cross_disc_wording", lint_cross_record, mutated)


def control_cross_disc_private():
    record = _cross_control_record()
    lint_cross_record(record)
    for key in ("descriptor_" + "sha256", "core_" + "sha256",
                "bios", "disc"):
        mutated = _cross_control_copy(record)
        mutated[key] = "x"
        _PROBE.expect_refusal("cross_disc_private", lint_cross_record, mutated)
    mutated = _cross_control_copy(record)
    mutated["statement"] = "/Us" + "ers/private"
    _PROBE.expect_refusal("cross_disc_private", lint_cross_record, mutated)


def control_cross_disc_schema():
    record = _cross_control_record()
    reordered = list(CROSS_DISC_KEYS)
    reordered[0], reordered[1] = reordered[1], reordered[0]
    mutated = {key: record[key] for key in reordered}
    _PROBE.expect_refusal("cross_disc_schema", lint_cross_record, mutated)
    mutated = _cross_control_copy(record)
    del mutated["refusal"]
    _PROBE.expect_refusal("cross_disc_schema", lint_cross_record, mutated)


def control_cross_emit_roundtrip():
    # CR-02: the emitted artifact must satisfy the documented validator after a
    # JSON round-trip. The pre-fix emitter re-sorted the keys, which
    # lint_cross_record refuses as cross_disc_schema.
    record_a, _ = _replay_records([{}, {}, {}], [])
    record_b, _ = _replay_records([{}, {}, {}], [])
    with tempfile.TemporaryDirectory(prefix="vs-cross-emit-") as temp:
        path_a = Path(temp) / "a.json"
        path_b = Path(temp) / "b.json"
        destination = Path(temp) / "out.json"
        path_a.write_text(json.dumps(record_a), encoding="utf-8")
        path_b.write_text(json.dumps(record_b), encoding="utf-8")
        arguments = _cross_mode_arguments(path_a, path_b, destination)
        require(compare_cross_mode(arguments) == 0,
                "self_test_cross_emit_mode")
        emitted = json.loads(destination.read_text(encoding="utf-8"))
        require(list(emitted) == list(CROSS_DISC_KEYS),
                "self_test_cross_emit_order")
        lint_cross_record(emitted)
    # A sorted serialization (the pre-fix emitter) reorders the keys and is
    # refused by the validator the README points at.
    sorted_payload = json.dumps(_cross_control_record(), sort_keys=True,
                                separators=(",", ":")).encode("utf-8")
    _PROBE.expect_refusal("cross_disc_schema", lint_cross_record,
                          json.loads(sorted_payload))


def control_cross_disc_determinism():
    # Per-input two-run identity is enforced by probe.py --run before a record
    # exists, so this control records the contract rather than re-running the
    # probe: two identical inputs compare equal, and a differing pre-anchor
    # frame is a real divergence.
    record_a, _ = _replay_records([{}, {}, {}], [])
    record_b, _ = _replay_records([{}, {}, {}], [])
    equal = compare_cross(record_a, record_b, _cross_control_descriptors(),
                          claim="prefix_equality")
    require(equal["determinism"] == {"inputs": 2, "per_input_runs": 2},
            "self_test_cross_determinism")
    require(equal["common_prefix"]["equal"] is True,
            "self_test_cross_determinism_equal")
    require(equal["first_divergence"] is None,
            "self_test_cross_determinism_divergence")
    require(equal["claim"] == "prefix_equality",
            "self_test_cross_determinism_claim")
    # Non-WorkRAM first samples move both anchors to index 2, so the differing
    # index-1 PC is inside the compared prefix.
    record_a, _ = _replay_records([{"pc": 0x00001000},
                                   {"pc": 0x06001000}], [])
    record_b, _ = _replay_records([{"pc": 0x00002000},
                                   {"pc": 0x06001000}], [])
    diverged = compare_cross(record_a, record_b, _cross_control_descriptors(),
                             claim="diverged")
    require(diverged["first_divergence"] is not None,
            "self_test_cross_determinism_diverged")
    require(diverged["first_divergence"]["frame"] == 1,
            "self_test_cross_determinism_frame")
    require(diverged["claim"] == "diverged",
            "self_test_cross_determinism_diverged_claim")


def _cross_replay_anchor(record, side):
    return _cross_anchor(_probe_sample_map(record).values(), side)


def control_cross_replay_anchor_mismatch():
    # Each side's anchor is its own first WorkRAM PC; differing anchor PCs mean
    # the runs were never aligned, so the window is a typed anchor mismatch and
    # never compares unrelated guest points.
    record_a, _ = _replay_records([{"pc": 0x0600073A}, {}, {}, {}], [])
    record_b, _ = _replay_records([{"pc": 0x0600165E}, {}, {}, {}], [])
    window = post_anchor_window(record_a, record_b,
                                _cross_replay_anchor(record_a, "a"),
                                _cross_replay_anchor(record_b, "b"), False)
    require(window["decided"] is False, "self_test_cross_replay_anchor_decided")
    require(window["anchor_mismatch"] is True,
            "self_test_cross_replay_anchor_flag")
    require(window["anchor_pc_match"] is False,
            "self_test_cross_replay_anchor_pc")
    require(window["window_refusal"] is None,
            "self_test_cross_replay_anchor_refusal")


def control_cross_replay_window_missing():
    # Non-WorkRAM leading samples move both anchors to the last index, so there
    # is no post-anchor sample and the window is a typed missing-window refusal.
    specs = [{"pc": 0x00001000}, {"pc": 0x00002000}, {"pc": 0x06001000}]
    record_a, _ = _replay_records(specs, [])
    record_b, _ = _replay_records(specs, [])
    anchor_a = _cross_replay_anchor(record_a, "a")
    anchor_b = _cross_replay_anchor(record_b, "b")
    require(anchor_a["index"] == 3, "self_test_cross_replay_anchor_last")
    window = post_anchor_window(record_a, record_b, anchor_a, anchor_b, True)
    require(window["decided"] is False, "self_test_cross_replay_window_decided")
    require(window["window_refusal"].startswith("replay_window_missing:"),
            "self_test_cross_replay_window_refusal")
    require(window["anchor_pc_match"] is True,
            "self_test_cross_replay_window_pc")
    require(window["first_mismatch"] is None,
            "self_test_cross_replay_window_first")


def control_cross_replay_decides():
    # Matching anchors plus a post-anchor sample whose PC changed decide the
    # window with a non-null first mismatch.
    record_a, _ = _replay_records([{}, {}, {"pc": 0x06002000}, {}], [])
    record_b, _ = _replay_records([{}, {}, {}, {}], [])
    window = post_anchor_window(record_a, record_b,
                                _cross_replay_anchor(record_a, "a"),
                                _cross_replay_anchor(record_b, "b"), True)
    require(window["decided"] is True, "self_test_cross_replay_decides")
    require(window["first_mismatch"] is not None,
            "self_test_cross_replay_decides_mismatch")
    require(window["first_mismatch"]["observable"] == "pc",
            "self_test_cross_replay_decides_observable")
    require("a" in window["first_mismatch"] and
            "b" in window["first_mismatch"],
            "self_test_cross_replay_decides_pair")


def control_cross_replay_phase_mismatch():
    # A mid-frame anchor against a boundary anchor is non-deciding even when
    # the anchor PCs match.
    record_a, _ = _replay_records(
        [{"tick": TICKS_PER_FRAME + 100}, {}, {}, {}], [])
    record_b, _ = _replay_records([{}, {}, {}, {}], [])
    anchor_a = _cross_replay_anchor(record_a, "a")
    require(anchor_a["phase"] == "stop", "self_test_cross_replay_phase_a")
    window = post_anchor_window(record_a, record_b, anchor_a,
                                _cross_replay_anchor(record_b, "b"), True)
    require(window["decided"] is False, "self_test_cross_replay_phase_decided")
    require(window["anchor_mismatch"] is False,
            "self_test_cross_replay_phase_mismatch_flag")
    require(window["anchor_pc_match"] is True,
            "self_test_cross_replay_phase_pc")
    require(window["window_refusal"] == "phase_mismatch",
            "self_test_cross_replay_phase_refusal")


def control_cross_replay_window_phase_mismatch():
    # CR-01: the anchors align at index 1, but the post-anchor sample at index 2
    # is a mid-frame stop on side a and a frame boundary on side b. The pair
    # names the same index at two different guest times, so the window is
    # non-deciding even though the PCs differ; before the per-offset phase check
    # this was a false divergence.
    record_a, _ = _replay_records(
        [{}, {"tick": 2 * TICKS_PER_FRAME + 100, "pc": 0x06002000}], [])
    record_b, _ = _replay_records([{}, {}], [])
    window = post_anchor_window(record_a, record_b,
                                _cross_replay_anchor(record_a, "a"),
                                _cross_replay_anchor(record_b, "b"), True)
    require(window["decided"] is False,
            "self_test_cross_replay_offset_phase")
    require(window["anchor_mismatch"] is False,
            "self_test_cross_replay_offset_flag")
    require(window["anchor_pc_match"] is True,
            "self_test_cross_replay_offset_pc")
    require(window["window_refusal"] == "phase_mismatch",
            "self_test_cross_replay_offset_refusal")
    require(window["first_mismatch"] is None,
            "self_test_cross_replay_offset_first")


def control_cross_prefix_decides():
    # The post-anchor window never changes the common-prefix decision or the
    # claim: matching anchors with a differing post-anchor sample keep
    # common_prefix.equal true and first_divergence null.
    record_a, _ = _replay_records([{}, {}, {"pc": 0x06002000}, {}], [])
    record_b, _ = _replay_records([{}, {}, {}, {}], [])
    window = post_anchor_window(record_a, record_b,
                                _cross_replay_anchor(record_a, "a"),
                                _cross_replay_anchor(record_b, "b"), True)
    record = compare_cross(record_a, record_b, _cross_control_descriptors(),
                           post_anchor=window)
    require(record["common_prefix"]["equal"] is True,
            "self_test_cross_prefix_equal")
    require(record["first_divergence"] is None,
            "self_test_cross_prefix_divergence")
    require(record["post_anchor"]["decided"] is True,
            "self_test_cross_prefix_decided")
    require(record["post_anchor"]["first_mismatch"] is not None,
            "self_test_cross_prefix_window_mismatch")
    require(record["claim"] == "unknown", "self_test_cross_prefix_claim")
    # Non-WorkRAM leading samples move both anchors to index 2, so the differing
    # index-1 PC is inside the compared prefix and must diverge with a/b keys.
    record_a, _ = _replay_records([{"pc": 0x00001000},
                                   {"pc": 0x06001000}], [])
    record_b, _ = _replay_records([{"pc": 0x00002000},
                                   {"pc": 0x06001000}], [])
    record = compare_cross(record_a, record_b, _cross_control_descriptors())
    require(record["common_prefix"]["equal"] is False,
            "self_test_cross_prefix_diverged")
    divergence = record["first_divergence"]
    require(isinstance(divergence, dict) and "a" in divergence and
            "b" in divergence, "self_test_cross_prefix_divergence_pair")
    # A reordered discovery list is the same first-touch set (D-04).
    entry_one = {"tick": 1, "pc": 0x06001000, "command": 0x11,
                 "ireg": [1, 2, 3, 4, 5, 6, 7]}
    entry_two = {"tick": 2, "pc": 0x06002000, "command": 0x12,
                 "ireg": [0, 0, 0, 0, 0, 0, 0]}
    record_a, _ = _replay_records([{}, {}], [])
    record_b, _ = _replay_records([{}, {}], [])
    record_a["smpc_commands"] = [entry_one, entry_two]
    record_b["smpc_commands"] = [entry_two, entry_one]
    record = compare_cross(record_a, record_b, _cross_control_descriptors())
    require(record["common_prefix"]["event_lists_equal"] is True,
            "self_test_cross_prefix_event_sets")


def control_cross_refusal_privacy():
    # A missing WorkRAM landmark is not a refusal: the claim-unknown common
    # prefix record is emitted with null landmarks and a schema/privacy-clean
    # shape.
    record_a, _ = _replay_records([{"pc": 0x00001000}, {"pc": 0x00002000}], [])
    record_b, _ = _replay_records([{"pc": 0x00001000}, {"pc": 0x00002000}], [])
    record = compare_cross(record_a, record_b, _cross_control_descriptors())
    require(tuple(record) == CROSS_DISC_KEYS, "self_test_cross_refusal_schema")
    require(record["claim"] == "unknown", "self_test_cross_refusal_claim")
    require(record["landmark"] == {"a": None, "b": None},
            "self_test_cross_refusal_landmark")
    require(record["anchor_pc_match"] is None,
            "self_test_cross_refusal_anchor")
    require(record["common_prefix"]["frames_compared"] == 0,
            "self_test_cross_refusal_frames")
    require(record["common_prefix"]["equal"] is False,
            "self_test_cross_refusal_prefix_undefined")
    require(record["first_divergence"] is None,
            "self_test_cross_refusal_divergence")
    lint_cross_record(record)
    # A refusal record carries the typed window and stays schema/privacy clean.
    window = {"decided": False, "anchor_mismatch": False,
              "anchor_pc_match": None, "window_refusal": "landmark_missing",
              "first_mismatch": None}
    refusal = _cross_refusal_record(record_a, record_b,
                                    _cross_control_descriptors(),
                                    "verdict_probe_frames",
                                    post_anchor=window)
    require(tuple(refusal) == CROSS_DISC_KEYS,
            "self_test_cross_refusal_window_schema")
    require(refusal["claim"] == "insufficient_evidence",
            "self_test_cross_refusal_window_claim")
    require(refusal["refusal"] == "verdict_probe_frames",
            "self_test_cross_refusal_window_code")
    require(refusal["post_anchor"]["window_refusal"] == "landmark_missing",
            "self_test_cross_refusal_window_post")
    lint_cross_record(refusal)


def control_cross_refusal_contract():
    # WR-01: only an evidence refusal emits an insufficient_evidence record,
    # and that record must pass the documented validator. An operator/schema
    # refusal writes nothing rather than mislabel itself as missing evidence.
    record_a, _ = _replay_records([{"pc": 0x00001000}, {"pc": 0x00002000}], [])
    record_b, _ = _replay_records([{"pc": 0x00001000}, {"pc": 0x00002000}], [])
    evidence = _cross_refusal(record_a, record_b, _cross_control_descriptors(),
                              "verdict_probe_frames")
    require(evidence is not None, "self_test_cross_refusal_evidence")
    lint_cross_record(evidence)
    require(evidence["claim"] == "insufficient_evidence",
            "self_test_cross_refusal_evidence_claim")
    require(evidence["refusal"] == "verdict_probe_frames",
            "self_test_cross_refusal_evidence_code")
    # An invalid descriptor is never written into a refusal record.
    bad_descriptors = {"a": {"label": "x/y", "role": "probe"},
                       "b": {"label": "b", "role": "probe"}}
    require(_cross_refusal(record_a, record_b, bad_descriptors,
                           "verdict_probe_frames") is None,
            "self_test_cross_refusal_bad_descriptor")
    # An operator/schema refusal is not mislabeled as missing evidence.
    for code in ("cross_disc_claim", "cross_disc_schema", "cross_disc_private",
                 "cross_disc_wording", "cross_disc_identity"):
        require(_cross_refusal(record_a, record_b,
                               _cross_control_descriptors(), code) is None,
                "self_test_cross_refusal_operator")

    with tempfile.TemporaryDirectory(prefix="vs-cross-refusal-") as temp:
        path_a = Path(temp) / "a.json"
        path_b = Path(temp) / "b.json"
        path_a.write_text(json.dumps(record_a), encoding="utf-8")
        path_b.write_text(json.dumps(record_b), encoding="utf-8")
        # An operator error writes no record at all.
        bad_output = Path(temp) / "bad.json"
        _PROBE.expect_refusal(
            "cross_disc_schema", compare_cross_mode,
            _cross_mode_arguments(path_a, path_b, bad_output, label_a="x/y"))
        require(not bad_output.exists(),
                "self_test_cross_refusal_bad_written")
        # An evidence refusal writes a lintable insufficient_evidence record.
        empty_a = Path(temp) / "empty-a.json"
        empty_b = Path(temp) / "empty-b.json"
        empty_a.write_text(json.dumps({"ticks": 0}), encoding="utf-8")
        empty_b.write_text(json.dumps({"ticks": 0}), encoding="utf-8")
        evidence_output = Path(temp) / "evidence.json"
        _PROBE.expect_refusal(
            "verdict_probe_frames", compare_cross_mode,
            _cross_mode_arguments(empty_a, empty_b, evidence_output))
        emitted = json.loads(evidence_output.read_text(encoding="utf-8"))
        lint_cross_record(emitted)
        require(emitted["claim"] == "insufficient_evidence",
                "self_test_cross_refusal_emitted_claim")
        require(emitted["refusal"] == "verdict_probe_frames",
                "self_test_cross_refusal_emitted_code")


def control_cross_disc_readme():
    text = (ROOT / "tests" / "fixtures" / "reference" /
            "README.md").read_text(encoding="utf-8")
    lint_cross_readme(text)
    _PROBE.expect_refusal("cross_disc_readme_key", lint_cross_readme,
                          text.replace("refusal", ""))
    _PROBE.expect_refusal("cross_disc_readme_claim", lint_cross_readme,
                          text.replace("insufficient_evidence", ""))


def _report_fixture_text():
    """Read the synthetic report fixture for the lint self-test."""
    path = ROOT / "tests" / "fixtures" / "reference" / "report-sample.md"
    raw = _PROBE.read_regular_bounded(path, REPORT_LIMIT, "report_too_large",
                                      "report_unreadable")
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        refuse("report_encoding")


def lint_report_text(text):
    """Enforce the six tags, five sections and privacy scan on a report.

    The provenance tags and section headings are matched as exact ASCII
    strings; the CLI enforces a byte-length bound. This checks the evidence
    shape, never the verdict or the recommendation.
    """
    require(isinstance(text, str), "report_text")
    for tag in REPORT_TAGS:
        require(tag in text, "report_missing_tag:" + tag)
    for section in REPORT_SECTIONS:
        require("## " + section in text, "report_missing_section:" + section)
    for pattern in REPORT_FORBIDDEN:
        require(pattern not in text, "report_private_leak")


def resolve_report_path(path):
    """Require a report under .planning/research/; never the public tree."""
    resolved = Path(path).resolve()
    research = (ROOT / ".planning" / "research").resolve()
    if not _PROBE.is_within(resolved, research):
        refuse("report_public_path")
    return resolved


def lint_report_mode(arguments):
    """Lint a private report path from the CLI."""
    require(arguments.lint_report is not None, "report_path_missing")
    path = resolve_report_path(arguments.lint_report)
    raw = _PROBE.read_regular_bounded(path, REPORT_LIMIT, "report_too_large",
                                      "report_unreadable")
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError:
        refuse("report_encoding")
    lint_report_text(text)
    sys.stdout.write("report lint: pass\n")
    return 0


def control_lint_report_pass():
    text = _report_fixture_text()
    lint_report_text(text)
    # Every tag and heading is present at least once; the mutation controls
    # below rely on removing all occurrences, so a repeated tag is harmless.
    for tag in REPORT_TAGS:
        require(text.count(tag) >= 1, "self_test_report_fixture")
    for section in REPORT_SECTIONS:
        require(text.count("## " + section) >= 1, "self_test_report_fixture")


def control_lint_report_missing_tag():
    text = _report_fixture_text()
    for tag in REPORT_TAGS:
        mutated = text.replace(tag, "removed-tag")
        _PROBE.expect_refusal("report_missing_tag:" + tag, lint_report_text,
                              mutated)


def control_lint_report_missing_section():
    text = _report_fixture_text()
    for section in REPORT_SECTIONS:
        mutated = text.replace("## " + section, "## Removed section")
        _PROBE.expect_refusal("report_missing_section:" + section,
                              lint_report_text, mutated)


def control_lint_report_private_leak():
    text = _report_fixture_text()
    leak = "/Us" + "ers/private"
    _PROBE.expect_refusal("report_private_leak", lint_report_text,
                          text + "\n" + leak + "\n")


def control_lint_report_public_path():
    public = ROOT / "tests" / "fixtures" / "reference" / "report-sample.md"
    _PROBE.expect_refusal("report_public_path", resolve_report_path, public)
    allowed = ROOT / ".planning" / "research" / "report-sample.md"
    require(resolve_report_path(allowed) == allowed.resolve(),
            "self_test_report_path_allowed")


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

    # The comparison schema is static-checked in the source and the README so
    # the next milestone can consume it mechanically (D-07).
    for name in ("CROSS_DISC_KEYS", "CROSS_DISC_CLAIMS", "compare_cross",
                 "post_anchor_window", "--compare-cross", "--replay-cross"):
        require(name in source, "cross_disc_schema_source")
    readme = (root / "tests" / "fixtures" / "reference" /
              "README.md").read_text(encoding="utf-8")
    try:
        lint_cross_readme(readme)
    except Refusal:
        refuse("cross_disc_schema_readme")

    _PROBE.static_check(root)


def self_test():
    controls = (
        control_synthetic_state_decode,
        control_workram_guest_order,
        control_sample_grid,
        control_landmark_extraction,
        control_landmark_alias,
        control_landmark_missing,
        control_stop_tick_convention,
        control_state_bounds_refused,
        control_digest_mismatch,
        control_record_path_inside_repository,
        control_two_capture_identical,
        control_capture_vcr_fields,
        control_capture_command_values,
        control_capture_command_absent,
        control_state_vcr_decode,
        control_capture_load_refusal,
        control_reference_capture_stale,
        control_live_capture_command_fields,
        control_region_parameterization,
        control_region_map,
        control_compare_grid_selection,
        control_compare_stop_frame_alignment,
        control_compare_stop_command_delta,
        control_compare_command_change,
        control_register_rule_scope,
        control_register_reset_frame_one,
        control_register_reset_unknown,
        control_register_writable_mask,
        control_register_midframe_stop,
        control_register_midframe_realistic,
        control_register_vcra,
        control_register_vcrb_c_d,
        control_register_preempts_command,
        control_replay_no_mismatch,
        control_replay_anchor_mismatch,
        control_replay_first_mismatch,
        control_replay_stop_phase,
        control_replay_window_missing,
        control_replay_checkpoint_bound,
        control_replay_command_change,
        control_reference_command_absent,
        control_cross_compare_shape,
        control_cross_disc_identity,
        control_cross_disc_claim,
        control_cross_disc_private,
        control_cross_disc_schema,
        control_cross_emit_roundtrip,
        control_cross_disc_determinism,
        control_cross_replay_anchor_mismatch,
        control_cross_replay_window_missing,
        control_cross_replay_decides,
        control_cross_replay_phase_mismatch,
        control_cross_replay_window_phase_mismatch,
        control_cross_prefix_decides,
        control_cross_refusal_privacy,
        control_cross_refusal_contract,
        control_cross_disc_readme,
        control_compare_shape_refused,
        control_record_index_refused,
        control_lint_report_pass,
        control_lint_report_missing_tag,
        control_lint_report_missing_section,
        control_lint_report_private_leak,
        control_lint_report_public_path,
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
    mode.add_argument("--run", action="store_true",
                      help="private pinned-core capture, twice in fresh processes")
    mode.add_argument("--compare", action="store_true",
                      help="compare a probe record with a reference capture")
    mode.add_argument("--replay", action="store_true",
                      help="bounded landmark-aligned checkpoint replay")
    mode.add_argument("--compare-cross", action="store_true",
                      help="compare two probe records as a peer descriptor pair")
    mode.add_argument("--replay-cross", action="store_true",
                      help="bounded landmark-aligned replay of two probe "
                      "records (--replay-cross)")
    mode.add_argument("--lint-report", metavar="PATH",
                      help="lint a private report under .planning/research/")
    mode.add_argument("--capture-once", action="store_true",
                      help=argparse.SUPPRESS)
    parser.add_argument("--descriptor",
                        help="probe descriptor (or VS_RETAIL_DESCRIPTOR)")
    parser.add_argument("--core", help="pinned core (or VS_REFERENCE_CORE)")
    parser.add_argument("--core-sha256",
                        help="pinned core digest (or VS_REFERENCE_CORE_SHA256)")
    parser.add_argument("--record", help="capture output path")
    parser.add_argument("--frames", type=int, default=DEFAULT_FRAMES,
                        help="frames to capture (default %d, max %d)"
                        % (DEFAULT_FRAMES, MAX_FRAMES))
    parser.add_argument("--timeout", type=float, default=_PROBE.DEFAULT_TIMEOUT,
                        help="deadline for each core child, seconds")
    parser.add_argument("--region", default="Europe",
                        help="core region label: Europe (default), "
                        "North America or Japan; selects the BIOS filename too")
    parser.add_argument("--probe-record", help="probe record to compare")
    parser.add_argument("--probe-record-b",
                        help="second probe record for --compare-cross")
    parser.add_argument("--label-a", default="a",
                        help="label for the first descriptor (default a)")
    parser.add_argument("--label-b", default="b",
                        help="label for the second descriptor (default b)")
    parser.add_argument("--role-a", default="probe",
                        help="role for the first descriptor (default probe)")
    parser.add_argument("--role-b", default="probe",
                        help="role for the second descriptor (default probe)")
    parser.add_argument("--claim", default="unknown",
                        help="cross-disc claim (default unknown)")
    parser.add_argument("--reference-record", help="reference capture to compare")
    parser.add_argument("--output", help="comparison output path")
    parser.add_argument("--cue", help=argparse.SUPPRESS)
    parser.add_argument("--system", help=argparse.SUPPRESS)
    parser.add_argument("--save", help=argparse.SUPPRESS)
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
        if arguments.run:
            run_reference(arguments)
            print("reference capture: pass")
            return 0
        if arguments.compare:
            return compare_mode(arguments)
        if arguments.replay:
            return replay_mode(arguments)
        if arguments.compare_cross:
            return compare_cross_mode(arguments)
        if arguments.replay_cross:
            return replay_cross_mode(arguments)
        if arguments.lint_report is not None:
            return lint_report_mode(arguments)
        if arguments.capture_once:
            capture_child(arguments)
            return 0
    except Refusal as error:
        sys.stderr.write("reference: refused: %s\n" % error)
        return 2
    parser.error("no mode selected")
    return 2


if __name__ == "__main__":
    sys.exit(main())
