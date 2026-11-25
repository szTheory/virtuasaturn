#!/usr/bin/env python3
"""Original audible four-cell game contract (Phase 17, AUD-09/AUD-11).

Lints and executes the fork's stdlib oracle (never imports it), checks the fork's
GENERATED table block, cue-table digest, product identity and admission evidence,
runs the test-only public-API consumer on profile 5 with the oracle's literal
schedule, parses its WAV strictly and matches cue windows frame for frame against
the oracle's literal render. Vectors are onset-relative: a cue window holds zeros,
then exactly the oracle's frames from the first nonzero frame, then zeros, with the
first nonzero frame at most ONSET_BOUND frames after the window start.
"""
from __future__ import annotations

import sys

sys.dont_write_bytecode = True

import argparse
import hashlib
from pathlib import Path
import struct
import types

from audio_profile_contract_runner import check_oracle_source
from interaction_record import collect
from vdp1_diagnostic_contract_runner import (
    Rejected, expect_rejected, load_json_record, require, validate_process,
)

GAME_INTERFACE = ("frames_for_ticks", "cue_samples", "cue_registers", "render_cue", "table_words",
                  "table_sha256", "program_block")
ADMISSION_MODULE = "scripts/sh2_audio_game_admission.py"
CADENCE = 512  # synthetic policy ticks per frame (VS_AUDIO_TICKS_PER_FRAME), not hardware timing
WINDOW_FRAMES = 512
ONSET_BOUND = 16
TRACER_STEPS = (2,)  # Task 2 tracer: the first collect cue
PROGRAM_LIMIT = 64 * 1024
IMAGE_LIMIT = 65536
WAV_LIMIT = 16 * 1024 * 1024
WAV_RATE = 44100
ICMT_TEXT = (b"synthetic cadence 512 ticks/frame; header rate 44100 is a playback convention, "
             b"not hardware or tick timing")
FMT_FIELDS = (("format", 1), ("channels", 2), ("sample_rate", WAV_RATE), ("byte_rate", WAV_RATE * 4),
              ("block_align", 4), ("bits_per_sample", 16))


def read_bounded(path: Path, limit: int, kind: str) -> bytes:
    try:
        with path.open("rb") as stream:
            data = stream.read(limit + 1)
    except OSError as error:
        raise Rejected(kind + "_unreadable") from error
    require(len(data) <= limit, kind + "_size_limit")
    return data


def load_game_oracle(path: Path) -> types.ModuleType:
    """Lint, then execute exactly the checked tree in a fresh module (no import, no bytecode cache)."""
    tree = check_oracle_source(path)
    module = types.ModuleType("audio_game_oracle")
    module.__file__ = str(path)
    try:
        exec(compile(tree, str(path), "exec"), module.__dict__)
    except Exception as error:
        raise Rejected("oracle_load") from error
    for name in GAME_INTERFACE:
        require(callable(getattr(module, name, None)), "oracle_interface:" + name)
    require(isinstance(getattr(module, "SCHEDULE", None), dict) and
            isinstance(getattr(module, "CHECKPOINTS", None), list), "oracle_interface:schedule")
    return module


def u16(data: bytes, offset: int) -> int:
    return int.from_bytes(data[offset:offset + 2], "little")


def u32(data: bytes, offset: int) -> int:
    return int.from_bytes(data[offset:offset + 4], "little")


def parse_wav(data: bytes, expected_frames: int) -> list[tuple[int, int]]:
    """Strict WAV parse; the only producer of wav_truncated. Precedence:
    (1) cut file: under 12 bytes, RIFF size + 8 past the file end, or a chunk header or chunk
        size past the file end -> wav_truncated;
    (2) RIFF size + 8 short of the file end -> wav_trailing_bytes;
    (3) RIFF/WAVE magic and fmt fields -> wav_header:<field>, chunk order other than
        fmt/LIST/data -> wav_chunk_order, ICMT text or pad -> wav_icmt_text;
    (4) a header-consistent data chunk shorter than 4 * expected_frames bytes -> wav_truncated,
        longer -> wav_data_excess.
    Every size is bounded against the file length before use.
    """
    size = len(data)
    require(size >= 12, "wav_truncated")
    riff_end = u32(data, 4) + 8
    require(riff_end <= size, "wav_truncated")
    chunks: list[tuple[bytes, int, int]] = []
    offset = 12
    while offset < riff_end:
        require(offset + 8 <= size, "wav_truncated")
        length = u32(data, offset + 4)
        stop = offset + 8 + length + (length & 1)
        require(stop <= size, "wav_truncated")
        chunks.append((data[offset:offset + 4], offset + 8, length))
        offset = stop
    require(riff_end == size, "wav_trailing_bytes")
    require(data[0:4] == b"RIFF", "wav_header:riff")
    require(data[8:12] == b"WAVE", "wav_header:wave")
    require(offset == riff_end, "wav_header:riff_size")
    require([chunk[0] for chunk in chunks] == [b"fmt ", b"LIST", b"data"], "wav_chunk_order")
    (_, fmt, fmt_length), (_, info, info_length), (_, pcm, pcm_length) = chunks
    require(fmt_length == 16, "wav_header:fmt_size")
    for index, (field, value) in enumerate(FMT_FIELDS):
        width = 2 if field in ("format", "channels", "block_align", "bits_per_sample") else 4
        position = fmt + (0, 2, 4, 8, 12, 14)[index]
        actual = u16(data, position) if width == 2 else u32(data, position)
        require(actual == value, "wav_header:" + field)
    text_length = len(ICMT_TEXT)
    pad = text_length & 1
    require(info_length == 4 + 8 + text_length + pad and data[info:info + 4] == b"INFO" and
            data[info + 4:info + 8] == b"ICMT" and u32(data, info + 8) == text_length and
            data[info + 12:info + 12 + text_length] == ICMT_TEXT and
            data[info + 12 + text_length:info + 12 + text_length + pad] == b"\0" * pad, "wav_icmt_text")
    require(pcm_length >= 4 * expected_frames, "wav_truncated")
    require(pcm_length == 4 * expected_frames, "wav_data_excess")
    samples = struct.unpack_from("<%dh" % (2 * expected_frames), data, pcm)
    return list(zip(samples[0::2], samples[1::2]))


def extract_generated(program: bytes, block: str) -> str:
    lines = program.decode("utf-8", errors="strict").split("\n")
    first, last = block.split("\n")[0], block.split("\n")[-2]
    begin = [index for index, line in enumerate(lines) if line == first]
    end = [index for index, line in enumerate(lines) if line == last]
    require(len(begin) == 1 and len(end) == 1 and begin[0] < end[0], "program_block_mismatch")
    return "".join(line + "\n" for line in lines[begin[0]:end[0] + 1])


def check_provenance(args, oracle, manifest: dict) -> None:
    program = read_bounded(args.program, PROGRAM_LIMIT, "program")
    try:
        generated = extract_generated(program, oracle.program_block())
    except UnicodeError as error:
        raise Rejected("program_block_mismatch") from error
    require(generated == oracle.program_block(), "program_block_mismatch")
    tables = manifest.get("cue_tables")
    require(isinstance(tables, dict) and tables.get("sha256") == oracle.table_sha256(), "cue_table_digest_mismatch")
    image = read_bounded(args.fixture, IMAGE_LIMIT, "fixture")
    memory = manifest.get("memory_contract")
    identity = memory.get("image_identity") if isinstance(memory, dict) else None
    require(isinstance(identity, dict) and identity.get("program_bin_bytes") == len(image) and
            identity.get("program_bin_sha256") == hashlib.sha256(image).hexdigest(), "fixture_identity_mismatch")
    evidence = load_json_record(args.admission, "admission")
    sources = evidence.get("builder_sources")
    require(evidence.get("status") == "admitted" and evidence.get("fixture") == "audio-four-cell-game" and
            isinstance(sources, dict) and ADMISSION_MODULE in sources and
            (evidence.get("primary") or {}).get("binary_sha256") == identity["program_bin_sha256"],
            "admission_evidence")


def run_consumer(args, oracle, name: str) -> tuple[dict, list[tuple[int, int]]]:
    schedule = oracle.SCHEDULE
    out = args.out_dir / name
    out.mkdir(parents=True, exist_ok=True)
    for product in ("audio.wav", "run.json"):
        (out / product).unlink(missing_ok=True)
    process = collect([str(args.consumer), "--fixture", str(args.fixture), "--profile", "5",
                       "--partition", "regular", "--start", str(schedule["start"]),
                       "--step", str(schedule["step"]), "--end", str(schedule["end"]),
                       "--buttons", ",".join(str(value) for value in schedule["buttons"]),
                       "--out-dir", str(out)], deadline=15)
    validate_process(process)
    stdout = process["stdout"].decode("utf-8", errors="replace")
    require(process["return_code"] == 0, "consumer_failed:" + stdout.strip()[:200])
    run = load_json_record(out / "run.json", "run")
    expected_frames = oracle.frames_for_ticks(schedule["end"], CADENCE)
    checkpoints = run.get("checkpoints")
    require(run.get("schema_version") == 1 and run.get("profile") == 5 and run.get("partition") == "regular" and
            run.get("ticks") == schedule["end"] and run.get("frames") == expected_frames and
            isinstance(checkpoints, list) and len(checkpoints) == len(oracle.CHECKPOINTS) and
            [item.get("tick") if isinstance(item, dict) else None for item in checkpoints] ==
            [row[1] for row in oracle.CHECKPOINTS], "run_record")
    require(stdout == "consumer: ok frames=%d\n" % expected_frames, "consumer_stdout")
    stream = parse_wav(read_bounded(out / "audio.wav", WAV_LIMIT, "wav"), run["ticks"] // CADENCE)
    return run, stream


def match_window(stream: list[tuple[int, int]], step: int, start: int, cue) -> int | None:
    """Onset of the window's cue (None when silent) or audio_vector_mismatch:<step>:<frame>:<channel>."""
    window = stream[start:start + WINDOW_FRAMES]
    require(len(window) == WINDOW_FRAMES, "audio_vector_mismatch:%d:%d:0" % (step, start + len(window)))
    onset = next((index for index, frame in enumerate(window) if frame != (0, 0)), None)
    expected = [(0, 0)] * WINDOW_FRAMES
    if cue is not None:
        frames = cue
        at = onset if onset is not None and onset <= ONSET_BOUND else ONSET_BOUND
        expected[at:at + len(frames)] = frames
        expected = expected[:WINDOW_FRAMES]
    for index, (got, want) in enumerate(zip(window, expected)):
        for channel in (0, 1):
            require(got[channel] == want[channel], "audio_vector_mismatch:%d:%d:%d" % (step, start + index, channel))
    return onset if cue is not None else None


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for name in ("consumer", "fixture", "manifest", "admission", "oracle", "program", "vectors", "baseline-fixture",
                 "baseline-manifest", "slot-oracle", "diagnostic-oracle", "player", "out-dir"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    try:
        # The vectors file is generated in Task 3 of 17-01; every other input must exist now.
        for name in ("consumer", "fixture", "manifest", "admission", "oracle", "program", "baseline_fixture",
                     "baseline_manifest", "slot_oracle", "diagnostic_oracle", "player"):
            require(getattr(args, name).is_file(), "missing_input:" + name)
        oracle = load_game_oracle(args.oracle)
        manifest = load_json_record(args.manifest, "manifest")
        check_provenance(args, oracle, manifest)
        run, stream = run_consumer(args, oracle, "main")
        onsets = {}
        for step, row in enumerate(oracle.CHECKPOINTS[:-1]):
            if step in TRACER_STEPS:
                cue = row[3]
                require(cue is not None, "oracle_schedule:%d" % step)
                onsets[step] = match_window(stream, step, row[4], oracle.render_cue(cue))
        # Exact-predicate controls on the parser: a raw cut and a whole-frame rewrite both truncate.
        wav = read_bounded(args.out_dir / "main" / "audio.wav", WAV_LIMIT, "wav")
        frames = run["ticks"] // CADENCE
        expect_rejected(lambda: parse_wav(wav[:-3], frames), "wav_truncated")
        dropped = bytearray(wav[:-4])
        dropped[4:8] = (len(dropped) - 8).to_bytes(4, "little")
        dropped[-(4 * frames - 4) - 4:-(4 * frames - 4)] = (4 * frames - 4).to_bytes(4, "little")
        expect_rejected(lambda: parse_wav(bytes(dropped), frames), "wav_truncated")
        expect_rejected(lambda: parse_wav(wav + b"\0\0\0\0", frames), "wav_trailing_bytes")
    except Rejected as error:
        print("original audio game contract failed: " + str(error))
        return 1
    print("original audio game contract passed; frames=%d; onsets=%s" %
          (len(stream), ",".join("%d:%d" % item for item in sorted(onsets.items()))))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
