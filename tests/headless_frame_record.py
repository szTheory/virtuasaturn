#!/usr/bin/env python3
"""Phase 33 visible frame artifact harness (Plan 33-02).

Runs the build-tree CLI profile-7 PPM path, the independent comparator's pass
and its three typed controls, the optional profile-5 WAV path on the literal
schedule and the zero-budget failure. Every produced artifact must stay under
--work-dir, be git-ignored and be untracked. The artifact is presentation,
not correctness: this harness makes no release claim.

Standard library only; child processes go through bounded_process.collect with
an explicit 20 s deadline (under the CTest TIMEOUT 30). The profile-9 oracle
digest is read from the committed `expected-vectors.json` (`--command-vectors`),
not hardcoded, so the fixture and the harness share one literal. The profile-11
dual-plane branch runs the original NBG1 guest (`--nbg1-fixture`) and ties its
inverted first published frame to the composed digest read from the committed
vectors (`--nbg1-vectors`).
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import bounded_process

WIDTH = 320
HEIGHT = 224
PPM_HEADER = b"P6\n320 224\n255\n"
PIXEL_PAYLOAD_BYTES = WIDTH * HEIGHT * 3
PPM_TOTAL_BYTES = len(PPM_HEADER) + PIXEL_PAYLOAD_BYTES
SIDECAR_LIMIT = 4096
WAV_DATA_LIMIT = 65536
WAV_TOTAL_LIMIT = 44 + WAV_DATA_LIMIT
DEADLINE = 20
TICKS = 5242880
SCHEDULE_START = 1048576
SCHEDULE_STEP = 262144
SCHEDULE_BUTTONS = "32,4,32,0,32,8,0,40,0,8,32,0,32,16,4,32"
SIDECAR_KEYS = {
    "schema_version", "profile", "tick", "frame_id", "width", "height",
    "stride", "ppm_row_bytes", "format", "pixel_payload_bytes", "total_bytes",
    "rgb555_to_8bit", "rgb555_to_8bit_rule", "presentation_only",
    "release_claim",
}
RULE = "r8=(r5<<3)|(r5>>2); g8=(g5<<3)|(g5>>2); b8=(b5<<3)|(b5>>2)"
PROFILE9_TICK = 401408
PROFILE9_FRAME_ID = 1
# The breadth guest's first published frame is the observed measurement that
# the fixture manifest pins; assert it instead of only tick > 0.
BREADTH_FIRST_FRAME_TICK = 401408
PROFILE9_PPM_SHA256 = "8164fb9791615f8961dc7efaa3edac7b1e1179626a41fcb2ad560306f7d72db5"
# Profile 10 on the original address-error guest: the post-recovery tile frame
# pinned from the first successful recovery run, tied back to the fixture's
# expected.json frame marker by the independent RGB555 inversion.
PROFILE10_PPM_SHA256 = "c583bd5243d6b0457d984bb690b790c369c102b57b9367e2e57f1c5029edc995"
RECOVERY_RGB555_SHA256 = "a86ec569c1f0a83ad0e5961bc6e3a3da5068765d59d4c1e51dcc30f7d3fb39e1"
# Profile 11 on the original dual-plane guest: the CLI frames the guest's first
# published scene and the independent inversion ties the PPM back to that
# scene's composed digest in the committed vectors. Pinned from the first
# successful run; presentation evidence only, no release or hardware claim.
PROFILE11_NBG1_PPM_SHA256 = "00336c47d0df68e258ba5993335b22137ac688cf8874fb8a291c80f85a374476"


def require(condition, code):
    if not condition:
        raise ValueError(code)


def control_capture_digest(path):
    """Read the single `control` frame digest from the committed vector source.

    49 W1: the profile-9 oracle digest lives in expected-vectors.json, so a
    guest or oracle change updates one literal instead of two.
    """
    record = json.loads(Path(path).read_text(encoding="utf-8"))
    frames = record.get("frames")
    require(isinstance(frames, list), "control_vectors_frames")
    control = [frame for frame in frames
               if isinstance(frame, dict) and frame.get("name") == "control"]
    require(len(control) == 1, "control_vectors_count")
    digest = control[0].get("sha256")
    require(isinstance(digest, str) and len(digest) == 64 and
            all(character in "0123456789abcdef" for character in digest),
            "control_vectors_digest")
    return digest


def nbg1_frame_digest(path, name):
    """Read one named composed-frame digest from the committed vectors.

    The profile-11 PPM inversion is tied to the independent oracle's composed
    digest for the guest's first published frame. Reading it from the committed
    file (rather than hardcoding a second copy) keeps one literal in step with a
    guest or oracle change, mirroring `control_capture_digest`.
    """
    record = json.loads(Path(path).read_text(encoding="utf-8"))
    frames = record.get("frames")
    require(isinstance(frames, list), "nbg1_vectors_frames")
    matching = [frame for frame in frames
                if isinstance(frame, dict) and frame.get("name") == name]
    require(len(matching) == 1, "nbg1_vectors_count")
    digest = matching[0].get("sha256")
    require(isinstance(digest, str) and len(digest) == 64 and
            all(character in "0123456789abcdef" for character in digest),
            "nbg1_vectors_digest")
    return digest


def breadth_frame_digest(path, name):
    """Read one named composed-frame digest from the committed breadth vectors.

    The profile-12 PPM inversion is tied to the independent oracle's call_return
    digest, read from the committed vectors rather than hardcoded, so a guest or
    oracle change updates one literal.
    """
    record = json.loads(Path(path).read_text(encoding="utf-8"))
    frames = record.get("frames")
    require(isinstance(frames, list), "breadth_vectors_frames")
    matching = [frame for frame in frames
                if isinstance(frame, dict) and frame.get("name") == name]
    require(len(matching) == 1, "breadth_vectors_count")
    digest = matching[0].get("sha256")
    require(isinstance(digest, str) and len(digest) == 64 and
            all(character in "0123456789abcdef" for character in digest),
            "breadth_vectors_digest")
    return digest


def collect(argv):
    """Run one bounded child and refuse timeouts, collector errors and truncation."""
    process = bounded_process.collect(argv, deadline=DEADLINE)
    require(process["reaped"] and not process["timed_out"] and not process["error"] and
            not process["stdout_truncated"] and not process["stderr_truncated"], "process")
    return process


def check_breadth_oracle(oracle, vectors):
    """Run the independent breadth oracle's self-check and vector check.

    Both are bounded children of the existing headless_frame_artifact test, so
    no new CTest is registered. The self-check flips one rule at a time and the
    stale-vector control flips one literal row, so the oracle cannot pass by
    agreeing with itself or with a copied expectation.
    """
    self_check = collect([sys.executable, "-B", str(oracle), "--self-check"])
    require(self_check["return_code"] == 0 and
            b"oracle self-check: PASS" in self_check["stdout"],
            "breadth_oracle_self_check")
    vector_check = collect([sys.executable, "-B", str(oracle), "--check-vectors",
                            str(vectors)])
    require(vector_check["return_code"] == 0 and vector_check["stderr"] == b"",
            "breadth_oracle_vectors")


def one_line(process):
    text = process["stdout"].decode("utf-8")
    require(text.endswith("\n") and text.count("\n") == 1, "single_line")
    return json.loads(text)


def run_record(argv):
    process = collect(argv)
    require(process["return_code"] == 0, "exit")
    return one_line(process)


def run_failure(argv):
    process = collect(argv)
    require(process["return_code"] == 1, "failure_exit")
    return one_line(process)


def run_usage_refusal(argv):
    """Require a typed usage refusal: exit 2, empty stdout and usage on stderr."""
    process = collect(argv)
    require(process["return_code"] == 2, "usage_exit")
    require(process["stdout"] == b"", "usage_stdout")
    require(b"usage:" in process["stderr"], "usage_stderr")
    return process


def git(argv):
    """Return (return_code, stdout bytes) for one bounded git command."""
    process = collect(["git", *argv])
    require(process["reaped"] and not process["timed_out"] and not process["error"], "git")
    return process["return_code"], process["stdout"]


def repo_root():
    code, out = git(["rev-parse", "--show-toplevel"])
    require(code == 0 and out.strip(), "repo_root")
    return Path(out.decode("utf-8").strip()).resolve()


def check_artifact(path, work_root, root):
    resolved = path.resolve()
    require(resolved.is_relative_to(work_root), "artifact_outside_work_dir")
    relative = str(resolved.relative_to(root))
    ignored, _ = git(["-C", str(root), "check-ignore", "-q", relative])
    require(ignored == 0, "artifact_not_ignored")
    tracked, _ = git(["-C", str(root), "ls-files", "--error-unmatch", relative])
    require(tracked != 0, "artifact_tracked")


def validate_ppm(path):
    data = bounded_process.bounded_read(path, PPM_TOTAL_BYTES)
    require(len(data) == PPM_TOTAL_BYTES, "ppm_total")
    require(data[:len(PPM_HEADER)] == PPM_HEADER, "ppm_header")
    return data


def validate_sidecar(path, expected_profile=7):
    raw = bounded_process.bounded_read(path, SIDECAR_LIMIT)
    sidecar = json.loads(raw)
    require(set(sidecar) == SIDECAR_KEYS, "sidecar_keys")
    require(sidecar["schema_version"] == 1 and sidecar["profile"] == expected_profile,
            "sidecar_identity")
    require(sidecar["tick"] > 0 and sidecar["frame_id"] > 0, "sidecar_observation")
    require(sidecar["width"] == WIDTH and sidecar["height"] == HEIGHT and
            sidecar["stride"] == 640 and sidecar["ppm_row_bytes"] == WIDTH * 3 and
            sidecar["format"] == "P6", "sidecar_geometry")
    require(sidecar["pixel_payload_bytes"] == PIXEL_PAYLOAD_BYTES and
            sidecar["total_bytes"] == PPM_TOTAL_BYTES, "sidecar_sizes")
    require(sidecar["rgb555_to_8bit"] == "bit_replication" and
            sidecar["rgb555_to_8bit_rule"] == RULE, "sidecar_rule")
    require(sidecar["presentation_only"] is True and sidecar["release_claim"] is False,
            "sidecar_nonclaim")
    return sidecar


def rgb555_from_ppm(data):
    """Invert the pinned bit-replication PPM back to big-endian RGB555.

    Bit replication c8 = (c5 << 3) | (c5 >> 2) is injective on 5-bit values, so
    c5 = c8 >> 3 recovers the original channel exactly.
    """
    payload = data[len(PPM_HEADER):]
    out = bytearray(WIDTH * HEIGHT * 2)
    for pixel in range(WIDTH * HEIGHT):
        r5 = payload[pixel * 3] >> 3
        g5 = payload[pixel * 3 + 1] >> 3
        b5 = payload[pixel * 3 + 2] >> 3
        word = (b5 << 10) | (g5 << 5) | r5
        out[pixel * 2] = word >> 8
        out[pixel * 2 + 1] = word & 0xff
    return bytes(out)


def validate_wav(path, record):
    data = bounded_process.bounded_read(path, WAV_TOTAL_LIMIT)
    data_bytes = record["frames"] * 4
    require(record["status"] == "pass" and record["profile"] == 5 and
            record["presentation_only"] is True, "wav_record")
    require(record["ticks"] == TICKS and record["frames"] > 0, "wav_ticks")
    require(record["wav_bytes"] == data_bytes and data_bytes <= WAV_DATA_LIMIT, "wav_sizes")
    require(record["rate"] == 44100 and record["channels"] == 2 and record["bits"] == 16,
            "wav_format")
    require(len(data) == 44 + data_bytes, "wav_total")
    require(data[:4] == b"RIFF" and data[8:12] == b"WAVE" and data[12:16] == b"fmt ",
            "wav_chunks")
    require(struct.unpack("<I", data[4:8])[0] == 36 + data_bytes, "wav_riff_size")
    require(struct.unpack("<H", data[20:22])[0] == 1, "wav_pcm")
    require(struct.unpack("<H", data[22:24])[0] == 2, "wav_channels")
    require(struct.unpack("<I", data[24:28])[0] == 44100, "wav_rate")
    require(struct.unpack("<I", data[28:32])[0] == 176400, "wav_byte_rate")
    require(struct.unpack("<H", data[32:34])[0] == 4, "wav_block_align")
    require(struct.unpack("<H", data[34:36])[0] == 16, "wav_bits")
    require(data[36:40] == b"data", "wav_data_chunk")
    require(struct.unpack("<I", data[40:44])[0] == data_bytes, "wav_data_size")
    require(any(data[k:k + 2] != b"\x00\x00" for k in range(44, len(data), 2)),
            "wav_nonzero")


def run_all(args):
    work_root = args.work_dir.resolve()
    require(work_root.is_dir(), "work_dir")
    root = repo_root()
    temporary = Path(tempfile.mkdtemp(prefix="frame-artifact-", dir=work_root))
    try:
        ppm_path = temporary / "frame.ppm"
        sidecar_path = Path(str(ppm_path) + ".json")
        wav_path = temporary / "audio.wav"
        zero_path = temporary / "zero.ppm"
        control_digest = control_capture_digest(args.command_vectors)

        record = run_record([args.runner, "--frame", str(args.fixture), "--profile", "7",
                             "--ticks", "1048576", "--out", str(ppm_path)])
        require(record["status"] == "pass" and record["profile"] == 7 and
                record["format"] == "P6" and
                record["stride"] == 640 and record["ppm_row_bytes"] == WIDTH * 3 and
                record["pixel_payload_bytes"] == PIXEL_PAYLOAD_BYTES and
                record["total_bytes"] == PPM_TOTAL_BYTES, "ppm_record")
        require(record["out"] == str(ppm_path) and record["sidecar"] == str(sidecar_path),
                "ppm_paths")
        validate_ppm(ppm_path)
        sidecar = validate_sidecar(sidecar_path)
        require(sidecar["tick"] == record["tick"] and
                sidecar["frame_id"] == record["frame_id"], "sidecar_cli_match")

        # Profile 9 (Phase 48 original command guest): the CLI frames the guest's
        # control scene and the artifact is pinned by digest. The independent
        # inversion ties the PPM back to the control digest in the committed
        # expected-vectors.json (49 W1: read, not hardcoded).
        profile9_ppm = temporary / "profile9.ppm"
        profile9_sidecar = Path(str(profile9_ppm) + ".json")
        profile9_record = run_record([args.runner, "--frame", str(args.command_fixture),
                                      "--profile", "9", "--ticks", "1048576",
                                      "--out", str(profile9_ppm)])
        require(profile9_record["status"] == "pass" and
                profile9_record["profile"] == 9 and
                profile9_record["tick"] == PROFILE9_TICK and
                profile9_record["frame_id"] == PROFILE9_FRAME_ID and
                profile9_record["format"] == "P6" and
                profile9_record["stride"] == 640 and
                profile9_record["ppm_row_bytes"] == WIDTH * 3 and
                profile9_record["pixel_payload_bytes"] == PIXEL_PAYLOAD_BYTES and
                profile9_record["total_bytes"] == PPM_TOTAL_BYTES, "profile9_record")
        require(profile9_record["out"] == str(profile9_ppm) and
                profile9_record["sidecar"] == str(profile9_sidecar), "profile9_paths")
        profile9_data = validate_ppm(profile9_ppm)
        require(hashlib.sha256(profile9_data).hexdigest() == PROFILE9_PPM_SHA256,
                "profile9_ppm")
        profile9_sidecar_record = validate_sidecar(profile9_sidecar, expected_profile=9)
        require(profile9_sidecar_record["tick"] == PROFILE9_TICK and
                profile9_sidecar_record["frame_id"] == PROFILE9_FRAME_ID,
                "profile9_sidecar")
        require(hashlib.sha256(rgb555_from_ppm(profile9_data)).hexdigest() ==
                control_digest, "profile9_oracle")
        # Profile 9 is graphics-only: the summary is the non-audio shape.
        require("frames" not in profile9_record and "wav_bytes" not in profile9_record,
                "profile9_non_audio")
        # Admission is the explicit set {5,6,7,9,10,11,12}; profile 8 stays refused.
        profile8_refusal = run_usage_refusal([args.runner, "--frame", str(args.command_fixture),
                                              "--profile", "8",
                                              "--out", str(temporary / "profile8.ppm")])
        require(b"--profile 5|6|7|9|10|11|12" in profile8_refusal["stderr"], "profile8_usage")
        # Profile 10 (Phase 53) renders the original address-error guest's
        # post-recovery frame. The digest is pinned from the first successful
        # recovery run and the independent inversion ties the PPM back to the
        # fixture's pinned RGB555 frame marker.
        profile10_ppm = temporary / "profile10.ppm"
        profile10_sidecar = Path(str(profile10_ppm) + ".json")
        profile10_record = run_record([args.runner, "--frame", str(args.address_error_fixture),
                                       "--profile", "10", "--ticks", "1048576",
                                       "--out", str(profile10_ppm)])
        require(profile10_record["status"] == "pass" and
                profile10_record["profile"] == 10 and
                profile10_record["tick"] > 0 and
                profile10_record["frame_id"] > 0 and
                profile10_record["format"] == "P6" and
                profile10_record["stride"] == 640 and
                profile10_record["ppm_row_bytes"] == WIDTH * 3 and
                profile10_record["pixel_payload_bytes"] == PIXEL_PAYLOAD_BYTES and
                profile10_record["total_bytes"] == PPM_TOTAL_BYTES, "profile10_record")
        require(profile10_record["out"] == str(profile10_ppm) and
                profile10_record["sidecar"] == str(profile10_sidecar), "profile10_paths")
        profile10_data = validate_ppm(profile10_ppm)
        require(hashlib.sha256(profile10_data).hexdigest() == PROFILE10_PPM_SHA256,
                "profile10_ppm")
        profile10_sidecar_record = validate_sidecar(profile10_sidecar, expected_profile=10)
        require(profile10_sidecar_record["tick"] == profile10_record["tick"] and
                profile10_sidecar_record["frame_id"] == profile10_record["frame_id"],
                "profile10_sidecar")
        require(hashlib.sha256(rgb555_from_ppm(profile10_data)).hexdigest() ==
                RECOVERY_RGB555_SHA256, "profile10_oracle")
        # Profile 10 is graphics-only: the summary is the non-audio shape.
        require("frames" not in profile10_record and "wav_bytes" not in profile10_record,
                "profile10_non_audio")
        # Profile 11 is a --frame-only identity built on profile 10: it renders the
        # same post-recovery frame, so the PPM bytes are identical while the sidecar
        # records profile 11. No new digest is introduced.
        profile11_ppm = temporary / "profile11.ppm"
        profile11_sidecar = Path(str(profile11_ppm) + ".json")
        profile11_record = run_record([args.runner, "--frame", str(args.address_error_fixture),
                                       "--profile", "11", "--ticks", "1048576",
                                       "--out", str(profile11_ppm)])
        require(profile11_record["status"] == "pass" and
                profile11_record["profile"] == 11 and
                profile11_record["tick"] > 0 and
                profile11_record["frame_id"] > 0 and
                profile11_record["format"] == "P6" and
                profile11_record["stride"] == 640 and
                profile11_record["ppm_row_bytes"] == WIDTH * 3 and
                profile11_record["pixel_payload_bytes"] == PIXEL_PAYLOAD_BYTES and
                profile11_record["total_bytes"] == PPM_TOTAL_BYTES, "profile11_record")
        require(profile11_record["out"] == str(profile11_ppm) and
                profile11_record["sidecar"] == str(profile11_sidecar), "profile11_paths")
        profile11_data = validate_ppm(profile11_ppm)
        require(profile11_data == profile10_data, "profile11_ppm")
        profile11_sidecar_record = validate_sidecar(profile11_sidecar, expected_profile=11)
        require(profile11_sidecar_record["tick"] == profile11_record["tick"] and
                profile11_sidecar_record["frame_id"] == profile11_record["frame_id"],
                "profile11_sidecar")
        # Profile 11 on the original dual-plane guest: --frame copies the first
        # frame that becomes available, so the PPM presents the guest's first
        # published scene (map_base_1). The bit-replication inversion recovers
        # the RGB555 frame, and its digest is tied to that scene's composed
        # digest in the committed vectors. This proves the presentation route
        # renders the same dual plane; it is not a release or hardware claim.
        # The address-error identity branch above remains the separate anchor.
        profile11_nbg1_ppm = temporary / "profile11-nbg1.ppm"
        profile11_nbg1_sidecar = Path(str(profile11_nbg1_ppm) + ".json")
        profile11_nbg1_record = run_record(
            [args.runner, "--frame", str(args.nbg1_fixture),
             "--profile", "11", "--ticks", "1048576",
             "--out", str(profile11_nbg1_ppm)])
        require(profile11_nbg1_record["status"] == "pass" and
                profile11_nbg1_record["profile"] == 11 and
                profile11_nbg1_record["tick"] > 0 and
                profile11_nbg1_record["frame_id"] > 0 and
                profile11_nbg1_record["format"] == "P6" and
                profile11_nbg1_record["stride"] == 640 and
                profile11_nbg1_record["ppm_row_bytes"] == WIDTH * 3 and
                profile11_nbg1_record["pixel_payload_bytes"] == PIXEL_PAYLOAD_BYTES and
                profile11_nbg1_record["total_bytes"] == PPM_TOTAL_BYTES,
                "profile11_nbg1_record")
        require(profile11_nbg1_record["out"] == str(profile11_nbg1_ppm) and
                profile11_nbg1_record["sidecar"] == str(profile11_nbg1_sidecar),
                "profile11_nbg1_paths")
        profile11_nbg1_data = validate_ppm(profile11_nbg1_ppm)
        require(hashlib.sha256(profile11_nbg1_data).hexdigest() ==
                PROFILE11_NBG1_PPM_SHA256, "profile11_nbg1_ppm")
        profile11_nbg1_sidecar_record = validate_sidecar(
            profile11_nbg1_sidecar, expected_profile=11)
        require(profile11_nbg1_sidecar_record["tick"] ==
                profile11_nbg1_record["tick"] and
                profile11_nbg1_sidecar_record["frame_id"] ==
                profile11_nbg1_record["frame_id"], "profile11_nbg1_sidecar")
        require(hashlib.sha256(rgb555_from_ppm(profile11_nbg1_data)).hexdigest() ==
                nbg1_frame_digest(args.nbg1_vectors, "map_base_1"),
                "profile11_nbg1_oracle")
        require("frames" not in profile11_nbg1_record and
                "wav_bytes" not in profile11_nbg1_record, "profile11_nbg1_non_audio")
        check_artifact(profile11_nbg1_ppm, work_root, root)
        # The independent breadth oracle must falsify itself before its digest
        # anchors the profile-12 inversion: the self-check flips one rule at a
        # time and the stale-vector control flips one literal row.
        check_breadth_oracle(args.breadth_oracle, args.breadth_vectors)
        # Profile 12 (Phase 66) renders the original-vdp1-breadth guest's first
        # published scene (call_return) through a JP 2 call and a JP 3 return.
        # The independent oracle's call_return digest is read from the committed
        # vectors, and the bit-replication inversion ties the PPM back to that
        # composed frame. Presentation evidence only; no release or hardware claim.
        profile12_ppm = temporary / "profile12.ppm"
        profile12_sidecar = Path(str(profile12_ppm) + ".json")
        profile12_record = run_record([args.runner, "--frame", str(args.breadth_fixture),
                                       "--profile", "12", "--ticks", "1048576",
                                       "--out", str(profile12_ppm)])
        require(profile12_record["status"] == "pass" and
                profile12_record["profile"] == 12 and
                profile12_record["tick"] == BREADTH_FIRST_FRAME_TICK and
                profile12_record["frame_id"] > 0 and
                profile12_record["format"] == "P6" and
                profile12_record["stride"] == 640 and
                profile12_record["ppm_row_bytes"] == WIDTH * 3 and
                profile12_record["pixel_payload_bytes"] == PIXEL_PAYLOAD_BYTES and
                profile12_record["total_bytes"] == PPM_TOTAL_BYTES, "profile12_record")
        require(profile12_record["out"] == str(profile12_ppm) and
                profile12_record["sidecar"] == str(profile12_sidecar), "profile12_paths")
        profile12_data = validate_ppm(profile12_ppm)
        profile12_sidecar_record = validate_sidecar(profile12_sidecar, expected_profile=12)
        require(profile12_sidecar_record["tick"] == profile12_record["tick"] and
                profile12_sidecar_record["frame_id"] == profile12_record["frame_id"],
                "profile12_sidecar")
        require(hashlib.sha256(rgb555_from_ppm(profile12_data)).hexdigest() ==
                breadth_frame_digest(args.breadth_vectors, "call_return"),
                "profile12_oracle")
        require("frames" not in profile12_record and "wav_bytes" not in profile12_record,
                "profile12_non_audio")
        check_artifact(profile12_ppm, work_root, root)
        # --wav and the input flags remain profile-5-only under profile 9.
        run_usage_refusal([args.runner, "--frame", str(args.command_fixture),
                           "--profile", "9", "--wav", str(temporary / "profile9.wav"),
                           "--out", str(temporary / "profile9-wav.ppm")])
        run_usage_refusal([args.runner, "--frame", str(args.command_fixture),
                           "--profile", "9", "--buttons", "1",
                           "--out", str(temporary / "profile9-input.ppm")])
        check_artifact(profile9_ppm, work_root, root)
        check_artifact(profile10_ppm, work_root, root)

        passed = run_record([args.contract, "--fixture", str(args.fixture),
                             "--ppm", str(ppm_path), "--control", "none"])
        require(passed["status"] == "pass" and passed["tick"] == sidecar["tick"] and
                passed["frame_id"] == sidecar["frame_id"], "contract_match")
        require(passed["payload_bytes"] == PIXEL_PAYLOAD_BYTES and
                passed["total_bytes"] == PPM_TOTAL_BYTES, "contract_sizes")

        for control, detail, api_status in (
                ("wrong-pixel", "wrong_pixel", None),
                ("truncated-frame", "truncated_frame", 4),
                ("missing-frame", "missing_frame", 6)):
            failure = run_failure([args.contract, "--fixture", str(args.fixture),
                                   "--ppm", str(ppm_path), "--control", control])
            require(failure["status"] == "fail" and failure["detail"] == detail and
                    failure["control"] == control, "control:" + control)
            if api_status is not None:
                require(failure["api_status"] == api_status, "control_api:" + control)

        wav_record = run_record([args.runner, "--frame", str(args.audio_fixture),
                                 "--profile", "5", "--ticks", str(TICKS),
                                 "--wav", str(wav_path),
                                 "--input-start", str(SCHEDULE_START),
                                 "--input-step", str(SCHEDULE_STEP),
                                 "--buttons", SCHEDULE_BUTTONS])
        validate_wav(wav_path, wav_record)

        zero_failure = run_failure([args.runner, "--frame", str(args.fixture),
                                    "--profile", "7", "--ticks", "0",
                                    "--out", str(zero_path)])
        require(zero_failure["status"] == "fail" and
                zero_failure["detail"] == "frame_unavailable", "zero_budget")
        require(not zero_path.exists() and
                not Path(str(zero_path) + ".json").exists(), "zero_artifacts")

        # A --wav-only zero-tick run writes an empty bounded header and exits 0;
        # it makes no frame claim (see 33-PRESENTATION.md).
        zero_wav = temporary / "zero.wav"
        zero_wav_record = run_record([args.runner, "--frame", str(args.audio_fixture),
                                      "--profile", "5", "--ticks", "0",
                                      "--wav", str(zero_wav)])
        require(zero_wav_record["status"] == "pass" and
                zero_wav_record["frames"] == 0 and
                zero_wav_record["wav_bytes"] == 0, "zero_wav_record")
        require(zero_wav.stat().st_size == 44, "zero_wav_header")

        # A failed run must not delete a pre-existing file it never wrote.
        previous = temporary / "previous.ppm"
        previous.write_bytes(b"previous-artifact")
        previous_failure = run_failure([args.runner, "--frame", str(args.fixture),
                                        "--profile", "7", "--ticks", "0",
                                        "--out", str(previous)])
        require(previous_failure["status"] == "fail" and
                previous_failure["detail"] == "frame_unavailable", "previous_failure")
        require(previous.read_bytes() == b"previous-artifact", "previous_preserved")

        # An output that aliases the input image is refused before any read, so
        # the input is never deleted even on a zero-tick failure.
        alias_image = temporary / "alias.bin"
        shutil.copyfile(args.fixture, alias_image)
        original = alias_image.read_bytes()
        alias_failure = run_failure([args.runner, "--frame", str(alias_image),
                                     "--profile", "7", "--ticks", "0",
                                     "--out", str(alias_image)])
        require(alias_failure["status"] == "fail" and
                alias_failure["detail"] == "output_aliases_image", "alias_refused")
        require(alias_image.read_bytes() == original, "alias_preserved")

        # Resolved identity, not the exact string: a "./"-spelled, symlinked or
        # hardlinked name of the input is refused before any read, so a run
        # that would otherwise succeed cannot truncate the input.
        alias_spellings = [f"{temporary}/./alias.bin"]
        alias_link = temporary / "alias-link.bin"
        try:
            alias_link.symlink_to(alias_image)
        except OSError:
            pass  # Symlink creation is unavailable on some hosts.
        else:
            alias_spellings.append(str(alias_link))
        alias_hardlink = temporary / "alias-hardlink.bin"
        try:
            os.link(alias_image, alias_hardlink)
        except OSError:
            pass  # Hardlink creation is unavailable on some filesystems.
        else:
            alias_spellings.append(str(alias_hardlink))
        for alias_out in alias_spellings:
            resolved_failure = run_failure([args.runner, "--frame", str(alias_image),
                                            "--profile", "7", "--ticks", "1048576",
                                            "--out", alias_out])
            require(resolved_failure["status"] == "fail" and
                    resolved_failure["detail"] == "output_aliases_image",
                    "resolved_alias_refused")
            require(alias_image.read_bytes() == original, "resolved_alias_preserved")

        # Colliding output paths are refused before any read or write.
        collision = run_failure([args.runner, "--frame", str(args.audio_fixture),
                                 "--profile", "5", "--ticks", "0",
                                 "--out", str(temporary / "same"),
                                 "--wav", str(temporary / "same")])
        require(collision["status"] == "fail" and
                collision["detail"] == "output_collision", "output_collision")

        # A differently-spelled name of the same not-yet-created output is also
        # a collision: parent-directory identity plus the final component.
        spelled_collision = run_failure([args.runner, "--frame", str(args.audio_fixture),
                                         "--profile", "5", "--ticks", "0",
                                         "--out", str(temporary / "spelled"),
                                         "--wav", f"{temporary}/./spelled"])
        require(spelled_collision["status"] == "fail" and
                spelled_collision["detail"] == "output_collision",
                "spelled_output_collision")

        for artifact in (ppm_path, sidecar_path, wav_path):
            check_artifact(artifact, work_root, root)
    finally:
        shutil.rmtree(temporary, ignore_errors=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", required=True)
    parser.add_argument("--contract", required=True)
    parser.add_argument("--fixture", type=Path, required=True)
    parser.add_argument("--audio-fixture", type=Path, required=True)
    parser.add_argument("--command-fixture", type=Path, required=True)
    parser.add_argument("--command-vectors", type=Path, required=True)
    parser.add_argument("--address-error-fixture", type=Path, required=True)
    parser.add_argument("--nbg1-fixture", type=Path, required=True)
    parser.add_argument("--nbg1-vectors", type=Path, required=True)
    parser.add_argument("--breadth-fixture", type=Path, required=True)
    parser.add_argument("--breadth-vectors", type=Path, required=True)
    parser.add_argument("--breadth-oracle", type=Path, required=True)
    parser.add_argument("--work-dir", type=Path, required=True)
    args = parser.parse_args()
    try:
        run_all(args)
    except (ValueError, OSError, json.JSONDecodeError) as error:
        print("headless_frame_artifact: FAIL " + str(error), file=sys.stderr)
        return 1
    print("headless_frame_artifact: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
