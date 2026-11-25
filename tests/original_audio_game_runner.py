#!/usr/bin/env python3
"""Original audible four-cell game contract (Phase 17, AUD-09/AUD-10/AUD-11).

Lints and executes the fork's stdlib oracle (never imports it), checks the fork's
GENERATED table block, cue-table digest, product identity and admission evidence,
runs the test-only public-API consumer on profile 5 with the oracle's literal
schedule under the regular (4096) and irregular (1/17/997/4096/211) partitions,
parses each WAV strictly and matches cue windows frame for frame against the
oracle's literal render. Vectors are onset-relative: a cue window holds zeros,
then exactly the oracle's frames from the first nonzero frame, then zeros, with the
first nonzero frame at most ONSET_BOUND frames after the window start. The runner
writes audio-digest.json beside the regular run's audio.wav and recomputes every
field from the written WAV, video and run bytes; both partitions must give equal
per-checkpoint audio, video and semantic digests, frame ids and work totals.
"""
from __future__ import annotations

import sys

sys.dont_write_bytecode = True

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import tempfile
import types

from audio_profile_contract_runner import check_oracle_source
from interaction_record import collect
from vdp1_diagnostic_contract_runner import (
    Rejected, expect_rejected, load_json_record, require, validate_process,
)

GAME_INTERFACE = ("frames_for_ticks", "cue_samples", "cue_registers", "render_cue", "table_words",
                  "table_sha256", "program_block", "build_vectors", "vectors_text")
ADMISSION_MODULE = "scripts/sh2_audio_game_admission.py"
# Build-evidence negative_admission_tests must equal this list exactly (names, order, count): the
# builder's generic controls, one reject_audio_game_* control per admission check, then the
# tool-identity controls.
REQUIRED_ADMISSION_CONTROLS = (
    "test_rejects_wrong_tool_identity", "test_rejects_mutated_elf_header", "test_rejects_mutated_linker_map",
    "test_rejects_mutated_image_bounds",
) + tuple("reject_audio_game_" + name for name in (
    "manifest_identity", "manifest_not_object", "source_digest", "linker_digest",
    "strip_digest", "generated_outside_hunk", "marker_unclosed", "marker_nested", "marker_stray_end",
    "marker_unknown_name", "marker_duplicate_name", "marker_order", "malformed_marker", "malformed_marker_trailing",
    "hunk_digest", "hunk_digest_record", "hunk_mnemonic", "hunk_mnemonic_data_word", "hunk_mnemonic_tables",
    "hunk_mnemonic_comment", "hunk_register", "hunk_register_macro", "hunk_register_load",
    "baseline_program_drift", "baseline_manifest_drift", "tool_provenance", "tool_hash_missing", "recipe",
    "memory_contract", "cue_table_record", "oracle_record", "cue_table_bounds", "cue_table_digest",
    "product_identity",
)) + ("test_detects_same_version_substitute", "test_rejects_malformed_observation_set",
      "test_rejects_nonregular_and_oversized_tool")
CADENCE = 512  # synthetic policy ticks per frame (VS_AUDIO_TICKS_PER_FRAME), not hardware timing
WINDOW_FRAMES = 512
ONSET_BOUND = 16
VECTORS_LIMIT = 65536  # load_json_record's bound
PROGRAM_LIMIT = 64 * 1024
IMAGE_LIMIT = 65536
WAV_LIMIT = 16 * 1024 * 1024
WAV_RATE = 44100
ICMT_TEXT = (b"synthetic cadence 512 ticks/frame; header rate 44100 is a playback convention, "
             b"not hardware or tick timing")
FMT_FIELDS = (("format", 1), ("channels", 2), ("sample_rate", WAV_RATE), ("byte_rate", WAV_RATE * 4),
              ("block_align", 4), ("bits_per_sample", 16))
FRAME_BYTES = 320 * 224 * 2  # one copied RGB555 frame per checkpoint in video.bin
SLOT_WORDS = 32  # host-read 16-bit words at 0x25B00000-0x25B0003F (slots 0 and 1), profile 5 only
WORK_FIELDS = ("job", "total_cpu_attempts", "total_device_units")
AUDIO_FIELDS = ("available", "frames", "nonzero_frames", "peak", "first_frame_continuous")
CONSUMER_DEADLINE = 15
DIGEST_NAME = "audio-digest.json"
CADENCE_LABEL = "synthetic policy"
HEADER_RATE_LABEL = "playback convention, not hardware or tick timing"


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
    check_admission_controls(evidence)


def check_admission_controls(evidence: dict) -> None:
    """Every admission check ran its named rejection control in the builder's --self-test."""
    require(evidence.get("negative_admission_tests") == list(REQUIRED_ADMISSION_CONTROLS),
            "admission_controls_mismatch")


def admission_controls_control(path: Path) -> None:
    """A temp evidence copy with one control name removed is refused (tracked files are never written)."""
    evidence = load_json_record(path, "admission")
    controls = evidence.get("negative_admission_tests")
    removed = "reject_audio_game_hunk_register"
    require(isinstance(controls, list) and controls.count(removed) == 1, "invalid_control:admission_controls")
    evidence["negative_admission_tests"] = [name for name in controls if name != removed]
    with tempfile.TemporaryDirectory() as scratch:
        copy = Path(scratch) / "build-evidence.json"
        copy.write_text(json.dumps(evidence, indent=2) + "\n", encoding="utf-8")
        expect_rejected(lambda: check_admission_controls(load_json_record(copy, "admission")),
                        "admission_controls_mismatch")


def is_int(value, low: int = 0, high: int = 2 ** 64 - 1) -> bool:
    return type(value) is int and low <= value <= high


def int_list(value, count: int, high: int) -> bool:
    return isinstance(value, list) and len(value) == count and all(is_int(item, 0, high) for item in value)


def evidence_directory(path: Path) -> Path:
    """Create a runner-owned output directory; a symlinked directory is refused before any write."""
    path.mkdir(parents=True, exist_ok=True)
    require(not path.is_symlink() and path.is_dir(), "evidence_directory:" + path.name)
    return path


def consumer_command(args, image: Path, out: Path, profile: int, partition: str, schedule: dict) -> list[str]:
    return [str(args.consumer), "--fixture", str(image), "--profile", str(profile), "--partition", partition,
            "--start", str(schedule["start"]), "--step", str(schedule["step"]), "--end", str(schedule["end"]),
            "--buttons", ",".join(str(value) for value in schedule["buttons"]), "--out-dir", str(out)]


def check_run_record(run: dict, oracle, profile: int, partition: str) -> None:
    """Strict shape of the consumer's run.json (values the runner owns are compared here, counts later)."""
    checkpoints = run.get("checkpoints")
    audio = run.get("audio")
    require(run.get("schema_version") == 1 and run.get("profile") == profile and run.get("partition") == partition and
            run.get("ticks") == oracle.SCHEDULE["end"] and is_int(run.get("advance_calls"), 1) and
            is_int(run.get("drain_calls")) and isinstance(audio, dict) and
            isinstance(checkpoints, list) and len(checkpoints) == len(oracle.CHECKPOINTS), "run_record")
    if profile == 5:
        require(sorted(audio) == sorted(AUDIO_FIELDS) and audio["available"] is True and
                all(is_int(audio[field]) for field in ("frames", "nonzero_frames", "peak")) and
                type(audio["first_frame_continuous"]) is bool, "run_record:audio")
    else:
        require(audio == {"available": False}, "run_record:audio_unavailable")
    keys = ["cue", "frame_id", "tick", "words", "work"] + (["slot_words"] if profile == 5 else [])
    for item, row in zip(checkpoints, oracle.CHECKPOINTS):
        require(isinstance(item, dict) and sorted(item) == sorted(keys) and item["tick"] == row[1] and
                is_int(item["frame_id"]) and int_list(item["words"], 8, 0xFFFFFFFF) and
                int_list(item["cue"], 3, 0xFFFFFFFF) and isinstance(item["work"], dict) and
                sorted(item["work"]) == sorted(WORK_FIELDS) and all(is_int(item["work"][f]) for f in WORK_FIELDS) and
                (profile != 5 or int_list(item["slot_words"], SLOT_WORDS, 0xFFFF)), "run_record:" + row[0])


def check_audio_counts(run: dict) -> None:
    """Profile 5: floor(ticks / cadence) frames drained, and every drain continued the previous frame id."""
    audio = run["audio"]
    require(audio["frames"] == run["ticks"] // CADENCE, "frame_count_mismatch")
    require(audio["first_frame_continuous"] is True, "first_frame_discontinuity")


def read_video(path: Path, count: int) -> bytes:
    """video.bin is exactly one copied frame per checkpoint."""
    data = read_bounded(path, count * FRAME_BYTES, "video")
    require(len(data) == count * FRAME_BYTES, "video_length")
    return data


def run_consumer(args, oracle, name: str, image: Path, profile: int = 5, partition: str = "regular") -> dict:
    """One consumer child on the literal schedule; returns its run record and written bytes."""
    out = evidence_directory(args.out_dir / name)
    for product in ("audio.wav", "video.bin", "run.json", DIGEST_NAME):
        (out / product).unlink(missing_ok=True)
    process = collect(consumer_command(args, image, out, profile, partition, oracle.SCHEDULE),
                      deadline=CONSUMER_DEADLINE)
    validate_process(process)
    stdout = process["stdout"].decode("utf-8", errors="replace")
    require(process["return_code"] == 0, "consumer_failed:" + stdout.strip()[:200])
    run = load_json_record(out / "run.json", "run")
    check_run_record(run, oracle, profile, partition)
    wav = None
    if profile == 5:
        check_audio_counts(run)
        wav = read_bounded(out / "audio.wav", WAV_LIMIT, "wav")
    else:
        require(not (out / "audio.wav").exists(), "run_record:audio_written")
    require(stdout == "consumer: ok frames=%d\n" % (run["audio"]["frames"] if profile == 5 else 0),
            "consumer_stdout")
    return {"name": name, "dir": out, "image": image, "profile": profile, "run": run, "wav": wav,
            "video": read_video(out / "video.bin", len(oracle.CHECKPOINTS))}


def wav_data(wav: bytes, frames: int) -> bytes:
    """The data chunk of a WAV that parses strictly (it is the last chunk and has no pad)."""
    parse_wav(wav, frames)
    return wav[len(wav) - 4 * frames:]


def segment_stats(pcm: bytes) -> dict:
    samples = struct.unpack("<%dh" % (len(pcm) // 2), pcm)
    pairs = list(zip(samples[0::2], samples[1::2]))
    onset = next((index for index, frame in enumerate(pairs) if frame != (0, 0)), None)
    return {"onset": onset, "peak": max((abs(value) for value in samples), default=0),
            "nonzero_frames": sum(1 for frame in pairs if frame != (0, 0))}


def checkpoint_rows(run: dict, video: bytes, pcm: bytes | None, names: list[str]) -> list[dict]:
    """Per checkpoint: semantic digest (8 record words + 3 cue words), the copied frame's digest, frame id,
    work totals and, on profile 5, the audio drained since the previous checkpoint (frames
    [previous_tick // cadence, tick // cadence)) with its digest, onset, peak and nonzero frames."""
    rows, previous = [], 0
    for index, (name, item) in enumerate(zip(names, run["checkpoints"])):
        row = {"name": name, "tick": item["tick"], "frame_id": item["frame_id"], "work": item["work"],
               "words": item["words"],
               "semantic_sha256": hashlib.sha256(struct.pack(">8I3I", *item["words"], *item["cue"])).hexdigest(),
               "video_sha256": hashlib.sha256(video[index * FRAME_BYTES:(index + 1) * FRAME_BYTES]).hexdigest()}
        if pcm is not None:
            stop = item["tick"] // CADENCE
            segment = pcm[4 * previous:4 * stop]
            row.update(segment_first_frame=previous, segment_frames=stop - previous,
                       audio_sha256=hashlib.sha256(segment).hexdigest(), **segment_stats(segment))
            previous = stop
        rows.append(row)
    return rows


DIGEST_ROW_FIELDS = ("name", "tick", "frame_id", "segment_first_frame", "segment_frames", "onset", "peak",
                     "nonzero_frames", "audio_sha256", "video_sha256", "semantic_sha256")


def digest_document(wav: bytes, video: bytes, run: dict, image: bytes, oracle) -> dict:
    """audio-digest.json, recomputed from the WAV and video bytes (and run.json words), never from the
    consumer's own counts: frames come from the data chunk, the rate from the fmt chunk."""
    frames = oracle.SCHEDULE["end"] // CADENCE
    pcm = wav_data(wav, frames)
    rows = checkpoint_rows(run, video, pcm, [row[0] for row in oracle.CHECKPOINTS])
    stats = segment_stats(pcm)
    return {
        "schema_version": 1,
        "image_sha256": hashlib.sha256(image).hexdigest(),
        "profile": 5,
        "cadence": {"ticks_per_frame": CADENCE, "label": CADENCE_LABEL},
        "wav_bytes": len(wav),
        "header_rate": {"value": u32(wav, 24), "label": HEADER_RATE_LABEL},
        "frames": len(pcm) // 4,
        "pcm_sha256": hashlib.sha256(pcm).hexdigest(),
        "nonzero_frames": stats["nonzero_frames"],
        "peak": stats["peak"],
        "checkpoints": [{field: row[field] for field in DIGEST_ROW_FIELDS} for row in rows],
    }


def canonical_json(value) -> bytes:
    return (json.dumps(value, indent=2, sort_keys=True) + "\n").encode("utf-8")


def write_digest(directory: Path, document: dict) -> Path:
    """Write audio-digest.json only into the runner-created directory, never through a symlink."""
    require(not directory.is_symlink() and directory.is_dir(), "evidence_directory:" + directory.name)
    path = directory / DIGEST_NAME
    try:
        descriptor = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC | os.O_NOFOLLOW, 0o600)
    except OSError as error:
        raise Rejected("digest_write") from error
    with os.fdopen(descriptor, "wb") as stream:
        stream.write(canonical_json(document))
    return path


def verify_digest(path: Path, directory: Path, image: Path, oracle) -> dict:
    """Re-read audio-digest.json strictly and require every field to equal its recomputation from the
    audio.wav, video.bin and run.json bytes on disk; the consumer's counts must equal the runner's."""
    record = load_json_record(path, "digest")
    require(read_bounded(path, VECTORS_LIMIT, "digest") == canonical_json(record), "digest_mismatch:canonical")
    run = load_json_record(directory / "run.json", "run")
    check_run_record(run, oracle, 5, "regular")
    expected = digest_document(read_bounded(directory / "audio.wav", WAV_LIMIT, "wav"),
                               read_video(directory / "video.bin", len(oracle.CHECKPOINTS)), run,
                               read_bounded(image, IMAGE_LIMIT, "fixture"), oracle)
    for field in sorted((set(record) | set(expected)) - {"checkpoints"}):
        require(record.get(field) == expected.get(field), "digest_mismatch:" + field)
    rows = record.get("checkpoints")
    require(isinstance(rows, list) and len(rows) == len(expected["checkpoints"]) and
            all(isinstance(row, dict) for row in rows), "digest_mismatch:checkpoints")
    for got, want in zip(rows, expected["checkpoints"]):
        for key in sorted(set(got) | set(want)):
            require(got.get(key) == want.get(key), "digest_mismatch:%s:%s" % (want["name"], key))
    for field in ("frames", "nonzero_frames", "peak"):
        require(run["audio"][field] == expected[field], "digest_mismatch:" + field)
    require(expected["header_rate"]["value"] == WAV_RATE and expected["frames"] == run["ticks"] // CADENCE,
            "digest_mismatch:policy")
    return record


def check_digest_onsets(record: dict, onsets: dict[int, int], vectors: dict) -> None:
    """The window starting at step k is the segment drained by checkpoint k + 1: its onset is the cue onset."""
    rows = record["checkpoints"]
    for window in vectors["windows"]:
        step = window["step"]
        require(rows[step + 1]["onset"] == onsets.get(step), "digest_mismatch:%s:onset" % rows[step + 1]["name"])


def digest_controls(directory: Path, image: Path, oracle) -> int:
    """Copies of the four evidence files: a changed digest field and a changed consumer count are refused."""
    with tempfile.TemporaryDirectory() as scratch:
        copy = Path(scratch)
        for name in ("audio.wav", "video.bin", "run.json", DIGEST_NAME):
            (copy / name).write_bytes(read_bounded(directory / name, WAV_LIMIT, "evidence"))
        verify_digest(copy / DIGEST_NAME, copy, image, oracle)  # the unchanged copy verifies
        original = (copy / DIGEST_NAME).read_bytes()
        record = load_json_record(copy / DIGEST_NAME, "digest")
        record["pcm_sha256"] = "0" * 64
        (copy / DIGEST_NAME).write_bytes(canonical_json(record))
        expect_rejected(lambda: verify_digest(copy / DIGEST_NAME, copy, image, oracle), "digest_mismatch:pcm_sha256")
        (copy / DIGEST_NAME).write_bytes(original)
        run = load_json_record(copy / "run.json", "run")
        run["audio"]["peak"] += 1
        (copy / "run.json").write_bytes(canonical_json(run))
        expect_rejected(lambda: verify_digest(copy / DIGEST_NAME, copy, image, oracle), "digest_mismatch:peak")
    return 2


def compare_partitions(regular: list[dict], irregular: list[dict]) -> None:
    for a, b in zip(regular, irregular):
        for field, label in (("semantic_sha256", "semantic"), ("frame_id", "frame_id"), ("video_sha256", "video"),
                             ("audio_sha256", "audio"), ("work", "work")):
            require(a.get(field) == b.get(field), "partition_mismatch:%s:%s" % (a["name"], label))


def partition_evidence(run_result: dict, oracle) -> tuple[list[dict], bytes]:
    pcm = wav_data(run_result["wav"], oracle.SCHEDULE["end"] // CADENCE)
    return checkpoint_rows(run_result["run"], run_result["video"], pcm, [row[0] for row in oracle.CHECKPOINTS]), pcm


def check_partitions(regular: dict, irregular: dict, oracle) -> None:
    """Fresh regular and irregular runs: equal per-checkpoint evidence and byte-identical WAV data."""
    rows_a, pcm_a = partition_evidence(regular, oracle)
    rows_b, pcm_b = partition_evidence(irregular, oracle)
    compare_partitions(rows_a, rows_b)
    require(pcm_a == pcm_b, "partition_mismatch:end:wav_data")
    # The irregular schedule really partitioned differently (more, smaller advances).
    require(irregular["run"]["advance_calls"] > regular["run"]["advance_calls"], "partition_not_irregular")


def partition_controls(regular: dict, irregular: dict, oracle) -> int:
    """Temp copies of the irregular run.json and video.bin with one changed word or byte are refused with the
    exact checkpoint and field; in-memory count, continuity and digest mutations hit their own codes."""
    rows_a, _ = partition_evidence(regular, oracle)
    names = [row[0] for row in oracle.CHECKPOINTS]
    word_at, byte_at = names.index("step-07"), names.index("step-10")
    with tempfile.TemporaryDirectory() as scratch:
        run = json.loads(json.dumps(irregular["run"]))
        run["checkpoints"][word_at]["words"][3] ^= 1
        changed_run = Path(scratch) / "run.json"
        changed_run.write_bytes(canonical_json(run))
        video = bytearray(irregular["video"])
        video[byte_at * FRAME_BYTES + 5000] ^= 1
        changed_video = Path(scratch) / "video.bin"
        changed_video.write_bytes(bytes(video))
        pcm = wav_data(irregular["wav"], oracle.SCHEDULE["end"] // CADENCE)

        def compare_copy(run_path: Path, video_path: Path) -> None:
            copy = load_json_record(run_path, "run")
            check_run_record(copy, oracle, 5, "irregular")
            compare_partitions(rows_a, checkpoint_rows(copy, read_video(video_path, len(names)), pcm, names))

        original_run = Path(scratch) / "original.json"
        original_run.write_bytes(canonical_json(irregular["run"]))
        original_video = Path(scratch) / "original.bin"
        original_video.write_bytes(irregular["video"])
        compare_copy(original_run, original_video)  # the unchanged copies still compare equal
        expect_rejected(lambda: compare_copy(changed_run, original_video), "partition_mismatch:step-07:semantic")
        expect_rejected(lambda: compare_copy(original_run, changed_video), "partition_mismatch:step-10:video")
    for field, value, code in (("frames", regular["run"]["audio"]["frames"] - 1, "frame_count_mismatch"),
                               ("first_frame_continuous", False, "first_frame_discontinuity")):
        run = json.loads(json.dumps(regular["run"]))
        run["audio"][field] = value
        expect_rejected(lambda: check_audio_counts(run), code)
    return 4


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


def load_vectors(path: Path, oracle) -> dict:
    """Committed vectors: strict JSON first, then byte equality with the oracle's regeneration."""
    record = load_json_record(path, "vectors")
    require(read_bounded(path, VECTORS_LIMIT, "vectors") == oracle.vectors_text().encode("utf-8"),
            "vectors_not_regenerated")
    return record


def frames_digest(frames) -> str:
    return hashlib.sha256("".join("%d %d\n" % (left, right) for left, right in frames).encode("ascii")).hexdigest()


def match_windows(stream: list[tuple[int, int]], vectors: dict) -> dict[int, int]:
    """Every window: cue windows onset-relative and exact, the others all zero. Returns cue onsets."""
    cues = vectors["cues"]
    onsets = {}
    for window in vectors["windows"]:
        name = window["cue"]
        frames = None
        if name is not None:
            frames = [tuple(frame) for frame in cues[name]["frames"]]
            require(frames_digest(frames) == cues[name]["sha256"], "vectors_cue_digest:" + name)
        onset = match_window(stream, window["step"], window["window_start_frame"], frames)
        if name is not None:
            onsets[window["step"]] = onset
    return onsets


def match_checkpoints(run: dict, vectors: dict) -> None:
    """Semantic words 0-6 and the three cue-record words at every checkpoint (word 7 is not compared)."""
    for observed, expected in zip(run["checkpoints"], vectors["checkpoints"]):
        require(observed.get("tick") == expected["tick"], "semantic_mismatch:%s:tick" % expected["name"])
        words, cue = observed.get("words"), observed.get("cue")
        require(isinstance(words, list) and len(words) == 8 and isinstance(cue, list) and len(cue) == 3,
                "run_record")
        for index, value in enumerate(expected["words"]):
            require(words[index] == value, "semantic_mismatch:%s:%d" % (expected["name"], index))
        for index, value in enumerate(expected["cue_words"]):
            require(cue[index] == value, "semantic_mismatch:%s:cue%d" % (expected["name"], index))


def match_onsets(onsets: dict[int, int], manifest: dict) -> None:
    """Observed onsets equal the manifest's pinned observations (core observations, not oracle output)."""
    pinned = (manifest.get("observations") or {}).get("onset_frames")
    require(isinstance(pinned, dict) and sorted(pinned) == sorted(str(step) for step in onsets),
            "onset_observation_mismatch:steps")
    for step, onset in sorted(onsets.items()):
        require(type(pinned[str(step)]) is int and pinned[str(step)] == onset and 0 <= onset <= ONSET_BOUND,
                "onset_observation_mismatch:%d" % step)


def vector_controls(args, oracle, stream: list[tuple[int, int]], vectors: dict, onsets: dict[int, int]) -> int:
    """Exact-predicate controls on temp copies and in-memory data; tracked files are never written."""
    committed = read_bounded(args.vectors, VECTORS_LIMIT, "vectors")
    first = vectors["cues"]["collect"]["frames"][0]
    token = ("[%d, %d]" % tuple(first)).encode("ascii")
    require(committed.count(token) >= 1, "invalid_control:vectors_token")
    with tempfile.TemporaryDirectory() as scratch:
        changed = Path(scratch) / "changed.json"
        changed.write_bytes(committed.replace(token, ("[%d, %d]" % (first[0] + 1, first[1])).encode("ascii"), 1))
        expect_rejected(lambda: load_vectors(changed, oracle), "vectors_not_regenerated")
        duplicate = Path(scratch) / "duplicate.json"
        duplicate.write_bytes(committed.replace(b'{\n  "schema_version": 1,', b'{\n  "schema_version": 1, "schema_version": 1,', 1))
        require(duplicate.read_bytes() != committed, "invalid_control:duplicate")
        expect_rejected(lambda: load_vectors(duplicate, oracle), "vectors_duplicate_json_key")
    window = next(item for item in vectors["windows"] if item["step"] == 2)
    frame = window["window_start_frame"] + onsets[2] + 10
    flipped = list(stream)
    flipped[frame] = (flipped[frame][0], -flipped[frame][1])
    require(flipped[frame] != stream[frame], "invalid_control:flip")
    expect_rejected(lambda: match_windows(flipped, vectors), "audio_vector_mismatch:2:%d:1" % frame)
    return 3


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    for name in ("consumer", "fixture", "manifest", "admission", "oracle", "program", "vectors", "baseline-fixture",
                 "baseline-manifest", "slot-oracle", "diagnostic-oracle", "player", "out-dir"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    try:
        for name in ("consumer", "fixture", "manifest", "admission", "oracle", "program", "vectors", "baseline_fixture",
                     "baseline_manifest", "slot_oracle", "diagnostic_oracle", "player"):
            require(getattr(args, name).is_file(), "missing_input:" + name)
        oracle = load_game_oracle(args.oracle)
        manifest = load_json_record(args.manifest, "manifest")
        check_provenance(args, oracle, manifest)
        vectors = load_vectors(args.vectors, oracle)
        evidence_directory(args.out_dir)
        regular = run_consumer(args, oracle, "main", args.fixture)
        irregular = run_consumer(args, oracle, "irregular", args.fixture, partition="irregular")
        for result in (irregular, regular):  # literal vectors, words and pinned onsets hold on both partitions
            stream = parse_wav(result["wav"], result["run"]["ticks"] // CADENCE)
            onsets = match_windows(stream, vectors)
            match_checkpoints(result["run"], vectors)
            match_onsets(onsets, manifest)
        run = regular["run"]
        check_partitions(regular, irregular, oracle)
        digest = verify_digest(write_digest(regular["dir"], digest_document(
            regular["wav"], regular["video"], run, read_bounded(args.fixture, IMAGE_LIMIT, "fixture"), oracle)),
            regular["dir"], args.fixture, oracle)
        check_digest_onsets(digest, onsets, vectors)
        controls = vector_controls(args, oracle, stream, vectors, onsets)
        partition_control_count = partition_controls(regular, irregular, oracle)
        digest_control_count = digest_controls(regular["dir"], args.fixture, oracle)
        admission_controls_control(args.admission)
        # Exact-predicate controls on the parser: a raw cut and a whole-frame rewrite both truncate.
        wav = regular["wav"]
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
    print("original audio game contract passed; frames=%d; windows=%d; checkpoints=%d; onsets=%s; "
          "partitions=regular(%d calls),irregular(%d calls) equal; digest=%s pcm_sha256=%s; "
          "vector controls=%d; partition controls=%d; digest controls=%d; admission controls=%d (+1 runner control)" % (
              len(stream), len(vectors["windows"]), len(vectors["checkpoints"]),
              ",".join("%d:%d" % item for item in sorted(onsets.items())), run["advance_calls"],
              irregular["run"]["advance_calls"], DIGEST_NAME, digest["pcm_sha256"][:12], controls + 3,
              partition_control_count, digest_control_count, len(REQUIRED_ADMISSION_CONTROLS)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
