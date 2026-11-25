#!/usr/bin/env python3
"""Original audible four-cell game contract (Phase 17, AUD-09/AUD-10/AUD-11).

Lints and executes the fork's stdlib oracle (never imports it), checks the fork's
GENERATED table block, cue-table digest, product identity and admission evidence,
runs the test-only public-API consumer on profile 5 with the oracle's literal
schedule under the regular (4096) and irregular (1/17/997/4096/211) partitions,
parses each WAV strictly and matches cue windows frame for frame against the
oracle's literal render. Vectors are onset-relative: a cue window holds zeros,
then exactly the oracle's frames from the first nonzero frame, then zeros, with the
first nonzero frame at most ONSET_BOUND frames after the window start. Every frame
outside the windows is zero, and the consumer's nonzero-frame count equals the
cues' total. The runner
writes audio-digest.json beside the regular run's audio.wav and recomputes every
field from the written WAV, video and run bytes; both partitions must give equal
per-checkpoint audio, video and semantic digests, frame ids and work totals.

Lifecycle (D-08): reset during the collect cue and after its slot ENDED with KYONB=1, and
load-without-reset during the cue, each taken with the last advance's frames still pending, leave
all sound RAM and guest-view register bytes zero and an empty FIFO from frame id 0, and a rerun
equals a fresh run. These cases cannot see a surviving ENDED slot (the guest's own key-off clears
it), or a surviving init gate or MVOL (+400 reads 0 in the guest view, and with the gate left set
the boot's 0x0200 store sets MVOL 0 anyway). Phase 16's stale_state case covers the init gate (its
probe after the reset or load must fault AUDIO_UNINITIALIZED), sound RAM, registers and the FIFO, not
slot-internal state (its slot is PLAYING and its probe faults at tick 2, before any frame renders).
audio_fault_contract slot_state_cleared covers slot-internal state: from an ENDED and a PLAYING slot,
reset and load must clear every slot, the init gate, MVOL, FIFO count, carry and produced counter,
with 32 skip-clear controls. Absence and recognition (D-09): no diagnostic table run, slot or SA byte
in the game; slot 0/1 words zero in every fork run; a patched collect table plays its own render; a
host-scripted register replay equals both oracles (audio_slot_player --script compiles a host-authored
script of each cue's register writes into a generated SH-2 store program: a different guest program
making the same register writes, not a second hand-written game); a scripted preempt equals the slot
oracle. The src scan is a lint, not proof.
"""
from __future__ import annotations

import sys

sys.dont_write_bytecode = True

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import tempfile
import types

from audio_oracle_self_check import TAIL_FRAMES, cue_script
from audio_profile_contract_runner import check_oracle_source, load_oracle
from audio_slot_contract_runner import END_FIELDS, load_slot_oracle, player_stream, run_player
from interaction_record import collect
from vdp1_diagnostic_contract_runner import (
    Rejected, expect_rejected, load_json_record, require, validate_process,
)

GAME_INTERFACE = ("frames_for_ticks", "cue_samples", "cue_registers", "render_cue", "table_words",
                  "table_sha256", "program_block", "build_vectors", "vectors_text")
ADMISSION_MODULE = "scripts/sh2_audio_game_admission.py"
# Build-evidence negative_admission_tests must equal this list exactly (names, order, count): the
# builder's generic controls, at least one reject_audio_game_* control per admission check (the *_bool
# and *_float controls give an integer field an equal value of the wrong type), then the tool-identity controls.
REQUIRED_ADMISSION_CONTROLS = (
    "test_rejects_wrong_tool_identity", "test_rejects_mutated_elf_header", "test_rejects_mutated_linker_map",
    "test_rejects_mutated_image_bounds",
) + tuple("reject_audio_game_" + name for name in (
    "manifest_identity", "manifest_identity_bool", "manifest_not_object", "source_digest", "linker_digest",
    "strip_digest", "generated_outside_hunk", "marker_unclosed", "marker_nested", "marker_stray_end",
    "marker_unknown_name", "marker_duplicate_name", "marker_order", "malformed_marker", "malformed_marker_trailing",
    "hunk_digest", "hunk_digest_record", "hunk_mnemonic", "hunk_mnemonic_data_word", "hunk_mnemonic_tables",
    "hunk_mnemonic_comment", "hunk_register", "hunk_register_macro", "hunk_register_load",
    "baseline_program_drift", "baseline_manifest_drift", "tool_provenance", "tool_hash_missing", "recipe",
    "memory_contract", "memory_contract_float", "cue_table_record", "cue_table_record_float", "oracle_record",
    "cue_table_bounds", "cue_table_digest",
    "product_identity",
)) + ("test_detects_same_version_substitute", "test_rejects_malformed_observation_set",
      "test_rejects_nonregular_and_oversized_tool")
CADENCE = 512  # synthetic policy ticks per frame (VS_AUDIO_TICKS_PER_FRAME), not hardware timing
ADVANCE_TICKS = 4096  # the consumer's regular advance budget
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
RUN_KEYS = ("schema_version", "origin", "profile", "partition", "ticks", "advance_calls", "drain_calls", "audio",
            "checkpoints")
# Lifecycle (D-08): the guest is ready at tick 501,797; Left at 600,000 moves to cell 0 and A at 800,000 (frame
# 1562) collects it, so the collect cue sounds frames 1567-1662 (17-RESEARCH section 5, observed). Each case
# interrupts that schedule at `tick` with vs_instance_reset (then a load) or with vs_instance_load_direct alone,
# and reruns the whole schedule on the same instance; `phase` names the collect slot's state at the operation.
LIFECYCLE_SCHEDULE = {"start": 600000, "step": 200000, "buttons": [4, 32], "end": 900000}
# D-11 consolidation (17-05): the reload case at 880,000 was dropped after the sanitizer ctest stage measured
# above 45 s. Reload shares reset's clear_execution_state helper, and reset_ended keeps the ENDED-state case.
LIFECYCLE_CASES = (("reset_during", "reset", 810000, "during"), ("reset_ended", "reset", 880000, "ended"),
                   ("reload_during", "reload", 810000, "during"))
LIFECYCLE_ONSET = 5  # observed frames after the A frame (17-RESEARCH section 5: frames 1567-1662)
LIFECYCLE_FIELDS = ("operation", "tick", "before", "sound_ram_zero", "registers_zero", "drain_frames",
                    "drain_first_frame_id")
BEFORE_FIELDS = ("frames", "nonzero_frames", "last_frame_nonzero", "pending_frames", "pending_refused",
                 "sound_ram_zero", "registers_zero", "key_words")
COLLECT_SLOT = 8
KYONB = 0x0800  # +00 key-on bit as the host reads it (KYONEX reads 0)
KYONEX = 0x1000
PCM8 = 0x0010  # +00 PCM8B
# Recognition and absence (D-09).
IMAGE_BASE = 0x06004000  # load address of the direct-load image (VS_DIRECT_LOAD_DEFAULT_ADDRESS)
GAME_SLOTS = frozenset({8, 9, 10})
GAME_SA_RANGE = (0x1000, 0x12C0)  # sound RAM bytes 0x1000-0x12BF hold the three cue tables
RUN_WORDS = 16  # a shared run this long would mean a diagnostic table was copied into the game
KEY_OFF_TRIPLE = ((8, 0x0000), (9, 0x0000), (10, 0x1010))  # the guest trigger's key-off stores; slot 10's has KYONEX
PREEMPT_SWITCH = 20  # 0-based sounding frames 0-19 are collect; the key-off and replay key-on land in frame 20
SRC_TOKENS = ("audio-four-cell-game", "four-cell", "0x06020420", "audio_cue_tables", "56534741")
HEX64 = re.compile(r"[0-9a-f]{64}")
SRC_LIMIT = 256 * 1024
REPOSITORY = Path(__file__).resolve().parent.parent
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
    Every size is bounded against the file length before use. A chunk that crosses the RIFF end is
    rule 1 or rule 2: the walk stops each chunk within the file, and the RIFF end must equal the file end,
    so no separate RIFF-size code exists.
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


def schedule_rows(schedule: dict) -> list[tuple[str, int]]:
    """(name, tick) of every consumer checkpoint: each event tick, then end unless end is the last event tick."""
    ticks = [schedule["start"] + index * schedule["step"] for index in range(len(schedule["buttons"]))]
    rows = [("step-%02d" % index, tick) for index, tick in enumerate(ticks)]
    return rows + ([("end", schedule["end"])] if schedule["end"] != ticks[-1] else [])


def check_run_record(run: dict, oracle, profile: int, partition: str, schedule: dict | None = None,
                     lifecycle: bool = False) -> None:
    """Strict shape of the consumer's run.json (values the runner owns are compared here, counts later)."""
    schedule = schedule or oracle.SCHEDULE
    rows = schedule_rows(schedule)
    checkpoints = run.get("checkpoints")
    audio = run.get("audio")
    require(sorted(run) == sorted(RUN_KEYS + (("lifecycle",) if lifecycle else ())) and
            run.get("schema_version") == 1 and run.get("profile") == profile and run.get("partition") == partition and
            run.get("ticks") == schedule["end"] and is_int(run.get("advance_calls"), 1) and
            is_int(run.get("drain_calls")) and isinstance(audio, dict) and
            isinstance(checkpoints, list) and len(checkpoints) == len(rows), "run_record")
    if profile == 5:
        require(sorted(audio) == sorted(AUDIO_FIELDS) and audio["available"] is True and
                all(is_int(audio[field]) for field in ("frames", "nonzero_frames", "peak")) and
                type(audio["first_frame_continuous"]) is bool, "run_record:audio")
    else:
        require(audio == {"available": False}, "run_record:audio_unavailable")
    keys = ["cue", "frame_id", "tick", "words", "work"] + (["slot_words"] if profile == 5 else [])
    for item, row in zip(checkpoints, rows):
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


CHILDREN = {"consumer": 0, "player": 0, "ticks": 0}  # children spawned and consumer ticks executed


def run_consumer(args, oracle, name: str, image: Path, profile: int = 5, partition: str = "regular",
                 schedule: dict | None = None, lifecycle: tuple[str, int] | None = None) -> dict:
    """One consumer child on the literal schedule (or `schedule`), optionally interrupted by a lifecycle
    operation at a tick and rerun; returns its run record and written bytes (the rerun's, for lifecycle)."""
    schedule = schedule or oracle.SCHEDULE
    out = evidence_directory(args.out_dir / name)
    for product in ("audio.wav", "video.bin", "run.json", DIGEST_NAME):
        (out / product).unlink(missing_ok=True)
    extra = ["--lifecycle", lifecycle[0], "--at", str(lifecycle[1])] if lifecycle else []
    process = collect(consumer_command(args, image, out, profile, partition, schedule) + extra,
                      deadline=CONSUMER_DEADLINE)
    CHILDREN["consumer"] += 1
    CHILDREN["ticks"] += schedule["end"] + (lifecycle[1] if lifecycle else 0)
    validate_process(process)
    stdout = process["stdout"].decode("utf-8", errors="replace")
    require(process["return_code"] == 0,
            "consumer_failed:%s:%d:%s" % (name, process["return_code"], stdout.strip()[:200]))
    run = load_json_record(out / "run.json", "run")
    check_run_record(run, oracle, profile, partition, schedule, lifecycle is not None)
    wav = None
    if profile == 5:
        check_audio_counts(run)
        wav = read_bounded(out / "audio.wav", WAV_LIMIT, "wav")
    else:
        require(not (out / "audio.wav").exists(), "run_record:audio_written")
    require(stdout == "consumer: ok frames=%d\n" % (run["audio"]["frames"] if profile == 5 else 0),
            "consumer_stdout")
    names = [row[0] for row in schedule_rows(schedule)]
    return {"name": name, "dir": out, "image": image, "profile": profile, "run": run, "wav": wav, "names": names,
            "video": read_video(out / "video.bin", len(names))}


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


def check_baseline_identity(args) -> None:
    """The --baseline-fixture image is the unmodified v1.2 product named by the v1.2 manifest."""
    manifest = load_json_record(args.baseline_manifest, "baseline_manifest")
    memory = manifest.get("memory_contract")
    identity = memory.get("image_identity") if isinstance(memory, dict) else None
    image = read_bounded(args.baseline_fixture, IMAGE_LIMIT, "baseline_fixture")
    require(isinstance(identity, dict) and identity.get("program_bin_bytes") == len(image) and
            identity.get("program_bin_sha256") == hashlib.sha256(image).hexdigest(), "baseline_identity_mismatch")


PRESERVED_FIELDS = (("frame_id", "frame_id"), ("video_sha256", "video"), ("work", "work"))


def check_preservation(fork: dict, p4: dict, p5: dict, oracle) -> None:
    """D-03: v1.2 on profile 4 equals v1.2 on profile 5 (all 8 words), the fork on profile 5 equals v1.2 on
    profile 4 in words 0-6 (word 7, the sample counter, differs by the boot upload), and v1.2's profile-5
    audio is floor(ticks / cadence) counted frames, every one zero."""
    names = [row[0] for row in oracle.CHECKPOINTS]
    rows4, rows5, rows_fork = (checkpoint_rows(result["run"], result["video"], None, names) for result in (p4, p5, fork))
    for a, b in zip(rows4, rows5):
        require(a["words"] == b["words"], "preservation_mismatch:p4_p5:%s:words" % a["name"])
        for field, label in PRESERVED_FIELDS:
            require(a[field] == b[field], "preservation_mismatch:p4_p5:%s:%s" % (a["name"], label))
    for a, b in zip(rows_fork, rows4):
        require(a["words"][:7] == b["words"][:7], "preservation_mismatch:fork:%s:words" % a["name"])
        for field, label in PRESERVED_FIELDS:
            require(a[field] == b[field], "preservation_mismatch:fork:%s:%s" % (a["name"], label))
    frames = p5["run"]["ticks"] // CADENCE
    try:
        stream = parse_wav(p5["wav"], frames)
    except Rejected as error:
        raise Rejected("preservation_mismatch:audio") from error
    audio = p5["run"]["audio"]
    require(len(stream) == frames and audio["frames"] == frames and audio["nonzero_frames"] == 0 and
            audio["peak"] == 0 and all(frame == (0, 0) for frame in stream), "preservation_mismatch:audio")


def preservation_controls(fork: dict, p4: dict, p5: dict, oracle) -> int:
    """In-memory copies: a changed v1.2 profile-4 word 7, a changed fork word 6 and one nonzero v1.2 profile-5
    sample are refused; a changed fork word 7 is accepted because word 7 is not compared across images."""
    names = [row[0] for row in oracle.CHECKPOINTS]
    at = names.index("step-07")

    def changed(result: dict, word: int) -> dict:
        run = json.loads(json.dumps(result["run"]))
        run["checkpoints"][at]["words"][word] ^= 1
        return dict(result, run=run)

    expect_rejected(lambda: check_preservation(fork, changed(p4, 7), p5, oracle),
                    "preservation_mismatch:p4_p5:step-07:words")
    expect_rejected(lambda: check_preservation(changed(fork, 6), p4, p5, oracle),
                    "preservation_mismatch:fork:step-07:words")
    check_preservation(changed(fork, 7), p4, p5, oracle)
    wav = bytearray(p5["wav"])
    wav[len(wav) - 4 * 100] ^= 1  # the left sample of the 100th frame from the end
    expect_rejected(lambda: check_preservation(fork, p4, dict(p5, wav=bytes(wav)), oracle),
                    "preservation_mismatch:audio")
    return 4


def match_window(stream: list[tuple[int, int]], step, start: int, cue, length: int = WINDOW_FRAMES) -> int | None:
    """Onset of the window's cue (None when silent) or audio_vector_mismatch:<step>:<frame>:<channel>."""
    window = stream[start:start + length]
    require(len(window) == length, "audio_vector_mismatch:%s:%d:L" % (step, start + len(window)))
    onset = next((index for index, frame in enumerate(window) if frame != (0, 0)), None)
    expected = [(0, 0)] * length
    if cue is not None:
        frames = cue
        at = onset if onset is not None and onset <= ONSET_BOUND else ONSET_BOUND
        expected[at:at + len(frames)] = frames
        expected = expected[:length]
    for index, (got, want) in enumerate(zip(window, expected)):
        for channel, label in ((0, "L"), (1, "R")):
            require(got[channel] == want[channel], "audio_vector_mismatch:%s:%d:%s" % (step, start + index, label))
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
    """Every frame outside the windows (frames [0, 2048) of the literal schedule) is zero
    (audio_vector_mismatch:outside:<frame>:<channel>); then every window: cue windows onset-relative and exact,
    the others all zero. Returns cue onsets."""
    covered = set()
    for window in vectors["windows"]:
        covered.update(range(window["window_start_frame"], window["window_start_frame"] + WINDOW_FRAMES))
    for index, frame in enumerate(stream):
        if index not in covered:
            for channel, label in ((0, "L"), (1, "R")):
                require(frame[channel] == 0, "audio_vector_mismatch:outside:%d:%s" % (index, label))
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


def expected_nonzero_frames(vectors: dict) -> int:
    """Every nonzero frame lies in a cue window, so the stream's total is the cues' nonzero frames (544)."""
    return sum(sum(1 for frame in vectors["cues"][window["cue"]]["frames"] if frame != [0, 0])
               for window in vectors["windows"] if window["cue"] is not None)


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
    expect_rejected(lambda: match_windows(flipped, vectors), "audio_vector_mismatch:2:%d:R" % frame)
    return 3


def classify(wav: bytes, run: dict, vectors: dict) -> str | None:
    """None for a good stream, else in precedence order: parse_wav's code unchanged (wav_truncated is
    produced only there; the other parse codes stay distinct), silent_guest (the WAV parses but every
    cue window is all zero), then audio_vector_mismatch:<outside|step>:<frame>:<channel> (a nonzero frame
    outside the windows first, else the first differing frame of a window)."""
    try:
        stream = parse_wav(wav, run["ticks"] // CADENCE)
    except Rejected as error:
        return str(error)
    cue_windows = [window for window in vectors["windows"] if window["cue"] is not None]
    if all(frame == (0, 0) for window in cue_windows
           for frame in stream[window["window_start_frame"]:window["window_start_frame"] + WINDOW_FRAMES]):
        return "silent_guest"
    try:
        match_windows(stream, vectors)
    except Rejected as error:
        return str(error)
    return None


def raise_code(code: str | None) -> None:
    if code is not None:
        raise Rejected(code)


def harness_self_test() -> None:
    """Every control runs once through expect_rejected, which requires its exact code. Shown once here: a control
    that fails with another code is refused as wrong_control_predicate:<actual>, and an accepted mutation as
    mutation_accepted:<expected>."""
    expect_rejected(lambda: expect_rejected(lambda: raise_code("silent_guest"), "wav_truncated"),
                    "wrong_control_predicate:silent_guest")
    expect_rejected(lambda: expect_rejected(lambda: raise_code(None), "silent_guest"), "mutation_accepted:silent_guest")


def resize_wav(wav: bytes, frames: int, delta: int) -> bytes:
    """Header-consistent copy whose data chunk is `delta` bytes longer (shorter when negative): the RIFF and
    data size fields change by exactly delta."""
    start = len(wav) - 4 * frames
    data = wav[start:] + b"\0" * delta if delta > 0 else wav[start:len(wav) + delta]
    copy = bytearray(wav[:start] + data)
    copy[4:8] = (u32(wav, 4) + delta).to_bytes(4, "little")
    copy[start - 4:start] = (u32(wav, start - 4) + delta).to_bytes(4, "little")
    require(u32(copy, 4) + 8 == len(copy) and copy[start - 8:start - 4] == b"data", "invalid_control:resize")
    return bytes(copy)


def audio_controls(regular: dict, baseline_p5: dict, vectors: dict, onsets: dict[int, int]) -> list[str]:
    """D-07 controls on temp WAV copies (no rerun): wrong sample, audio before the first window, truncation by
    both parse rules, the parse-ownership codes, and the v1.2 profile-5 run (shared with preservation) as the
    silent guest."""
    run, wav = regular["run"], regular["wav"]
    frames = run["ticks"] // CADENCE
    start = len(wav) - 4 * frames
    require(classify(wav, run, vectors) is None, "classify_positive")
    window = next(item for item in vectors["windows"] if item["step"] == 2)
    sample = window["window_start_frame"] + onsets[2] + 17  # collect frame 17, left channel
    flipped = bytearray(wav)
    flipped[start + 4 * sample] ^= 1
    # A 100-frame burst (left sample 0x0010) in frames 1800-1899, before step-00's window at frame 2048.
    require(1900 <= min(item["window_start_frame"] for item in vectors["windows"]), "invalid_control:burst")
    burst = bytearray(wav)
    for frame in range(1800, 1900):
        burst[start + 4 * frame] = 0x10
    icmt = wav.replace(ICMT_TEXT, b"S" + ICMT_TEXT[1:], 1)
    # Rule guards: the 3-frame copy is header-consistent (it parses as a 3-frame-shorter stream, so only rule 4
    # can refuse it), and the 6-byte cut leaves the RIFF size past the file end (rule 1).
    require(len(parse_wav(resize_wav(wav, frames, -12), frames - 3)) == frames - 3, "invalid_control:rule4")
    require(u32(wav, 4) + 8 > len(wav[:-6]), "invalid_control:rule1")
    cases = (
        ("wrong_sample", bytes(flipped), run, "audio_vector_mismatch:2:%d:L" % sample),
        ("pre_window_burst", bytes(burst), run, "audio_vector_mismatch:outside:1800:L"),
        ("drop_3_frames", resize_wav(wav, frames, -12), run, "wav_truncated"),  # parse rule 4
        ("cut_6_bytes", wav[:-6], run, "wav_truncated"),  # parse rule 1
        ("cut_3_bytes", wav[:-3], run, "wav_truncated"),
        ("drop_1_frame", resize_wav(wav, frames, -4), run, "wav_truncated"),
        ("trailing_4_bytes", wav + b"\0" * 4, run, "wav_trailing_bytes"),
        ("data_excess_4_bytes", resize_wav(wav, frames, 4), run, "wav_data_excess"),
        ("icmt_changed", icmt, run, "wav_icmt_text"),
        ("silent_guest", baseline_p5["wav"], baseline_p5["run"], "silent_guest"),
    )
    with tempfile.TemporaryDirectory() as scratch:
        for name, data, record, code in cases:
            require(data != wav, "invalid_control:" + name)
            path = Path(scratch) / (name + ".wav")
            path.write_bytes(data)
            copy = read_bounded(path, WAV_LIMIT, "wav")
            expect_rejected(lambda: raise_code(classify(copy, record, vectors)), code)
    return [case[0] for case in cases]


FIFO_EXPECTED = {"advance_call": 33, "consumed_ticks": 131072, "pending_frames": 256,
                 "after_drain_first_frame_id": 0, "next_advance_ok": True}


def parse_fifo_stdout(stdout: bytes) -> dict:
    """Exactly one JSON object line, strict (duplicate keys and non-finite numbers refused)."""
    require(stdout.endswith(b"\n") and stdout.count(b"\n") == 1, "fifo_control_mismatch:stdout")
    with tempfile.TemporaryDirectory() as scratch:
        path = Path(scratch) / "stdout.json"
        path.write_bytes(stdout)
        return load_json_record(path, "fifo_stdout")


def fifo_control(args, oracle) -> dict:
    """The only extra child: --control no-drain must be refused at advance call 33 after 131,072 consumed
    ticks with 256 pending frames; a drain then returns first_frame_id 0 and the next advance succeeds."""
    out = evidence_directory(args.out_dir / "fifo-control")
    for product in ("audio.wav", "video.bin", "run.json"):
        (out / product).unlink(missing_ok=True)
    process = collect(consumer_command(args, args.fixture, out, 5, "regular", oracle.SCHEDULE) +
                      ["--control", "no-drain"], deadline=CONSUMER_DEADLINE)
    CHILDREN["consumer"] += 1
    validate_process(process)
    require(process["return_code"] == 1, "fifo_control_mismatch:return_code")
    record = parse_fifo_stdout(process["stdout"])
    require(sorted(record) == sorted(["failure", *FIFO_EXPECTED]) and type(record["failure"]) is str,
            "fifo_control_mismatch:fields")
    for field, value in FIFO_EXPECTED.items():
        require(type(record[field]) is type(value) and record[field] == value, "fifo_control_mismatch:" + field)
    CHILDREN["ticks"] += record["consumed_ticks"] + ADVANCE_TICKS  # the accepted advances, then the retried budget
    require(not any((out / product).exists() for product in ("audio.wav", "video.bin", "run.json")),
            "fifo_control_mismatch:outputs")
    expect_rejected(lambda: parse_fifo_stdout(b'{"failure":"fifo_full","failure":"fifo_full"}\n'),
                    "fifo_stdout_duplicate_json_key")
    expect_rejected(lambda: raise_code(record["failure"]), "fifo_full")
    return record


def lifecycle_stream(result: dict) -> list[tuple[int, int]]:
    return parse_wav(result["wav"], LIFECYCLE_SCHEDULE["end"] // CADENCE)


def check_lifecycle_reference(reference: dict, oracle) -> int:
    """The fresh lifecycle-schedule run: silence before the A frame, then the collect cue onset-relative (the
    observed onset pinned), then silence. At the A tick the record holds the rules' words after Left (cell 0,
    nothing collected, prior input Left) and no cue; at end the cue record names one collect cue. The semantic
    record is not compared at end: the guest republishes it only after its redraw, about 146k ticks after the
    trigger (17-RESEARCH C1), which is past end."""
    stream = lifecycle_stream(reference)
    start = (LIFECYCLE_SCHEDULE["start"] + LIFECYCLE_SCHEDULE["step"]) // CADENCE  # the A frame, 1562
    label = "lifecycle-reference"
    for index, frame in enumerate(stream[:start]):
        for channel, name in ((0, "L"), (1, "R")):
            require(frame[channel] == 0, "audio_vector_mismatch:%s:%d:%s" % (label, index, name))
    onset = match_window(stream, label, start, [tuple(frame) for frame in oracle.render_cue("collect")],
                         len(stream) - start)
    require(onset == LIFECYCLE_ONSET, "lifecycle_mismatch:reference:onset")
    press, end = reference["run"]["checkpoints"][1:]
    require(press["words"][:7] == [oracle.RECORD_MAGIC, 1, 0, 0, 0, 0, 4] and
            press["cue"] == [oracle.CUE_RECORD_MAGIC, 0, 0] and
            end["cue"] == [oracle.CUE_RECORD_MAGIC, 1, oracle.CUE_IDS["collect"]], "lifecycle_mismatch:reference:words")
    return onset


def lifecycle_rows(result: dict) -> list[dict]:
    pcm = wav_data(result["wav"], LIFECYCLE_SCHEDULE["end"] // CADENCE)
    return checkpoint_rows(result["run"], result["video"], pcm, [row[0] for row in schedule_rows(LIFECYCLE_SCHEDULE)])


RERUN_FIELDS = (("audio_sha256", "audio"), ("semantic_sha256", "words"), ("words", "words"),
                ("frame_id", "frame_id"), ("video_sha256", "video"), ("work", "work"))


def check_lifecycle_case(result: dict, reference: dict, cue_frames: int) -> None:
    """One lifecycle case: the run.json lifecycle record is strict; after the operation all sound RAM and
    guest-view register bytes read zero and a drain returns 0 frames from frame id 0
    (stale_state:<case>:<field>); the operation really met the named state, with the last advance's frames
    still pending in the FIFO; and the rerun equals the fresh reference (lifecycle_mismatch)."""
    case = result["case"]
    life = result["run"].get("lifecycle")
    require(isinstance(life, dict) and sorted(life) == sorted(LIFECYCLE_FIELDS) and
            life["operation"] == result["operation"] and type(life["tick"]) is int and
            life["tick"] == result["tick"], "lifecycle_record:" + case)
    before = life["before"]
    require(isinstance(before, dict) and sorted(before) == sorted(BEFORE_FIELDS) and
            all(is_int(before[field]) for field in ("frames", "nonzero_frames", "pending_frames")) and
            all(type(before[field]) is bool
                for field in ("last_frame_nonzero", "pending_refused", "sound_ram_zero", "registers_zero")) and
            int_list(before["key_words"], 32, 0xFFFF), "lifecycle_record:" + case)
    for field, want in (("sound_ram_zero", True), ("registers_zero", True), ("drain_frames", 0),
                        ("drain_first_frame_id", 0)):
        require(type(life[field]) is type(want) and life[field] == want, "stale_state:%s:%s" % (case, field))
    # The operation met the intended state, and the same zero checks saw the live sound RAM and registers. The
    # last advance before the operation was not drained: its frames (produced minus drained) were pending, and the
    # core refused a read one frame short of them, so the drain checks above see a FIFO that held frames.
    during = result["phase"] == "during"
    for field, holds in (
            ("frames", before["frames"] + before["pending_frames"] == result["tick"] // CADENCE),
            ("pending_frames", 0 < before["pending_frames"] <= ADVANCE_TICKS // CADENCE and
             before["pending_refused"] is True),
            ("sound_ram_zero", before["sound_ram_zero"] is False),
            ("registers_zero", before["registers_zero"] is False),
            ("key_words", before["key_words"][COLLECT_SLOT] == KYONB),
            ("last_frame_nonzero", before["last_frame_nonzero"] is during),
            ("nonzero_frames", 0 < before["nonzero_frames"] < cue_frames if during else
             before["nonzero_frames"] == cue_frames)):
        require(holds, "lifecycle_precondition:%s:%s" % (case, field))
    try:
        rows = lifecycle_rows(result)
    except Rejected as error:
        raise Rejected("lifecycle_mismatch:%s:audio" % case) from error
    for got, want in zip(rows, lifecycle_rows(reference)):
        for field, label in RERUN_FIELDS:
            require(got[field] == want[field], "lifecycle_mismatch:%s:%s" % (case, label))
    for got, want in zip(result["run"]["checkpoints"], reference["run"]["checkpoints"]):
        require(got["slot_words"] == want["slot_words"], "lifecycle_mismatch:%s:words" % case)
    require(result["wav"] == reference["wav"], "lifecycle_mismatch:%s:audio" % case)
    require(result["video"] == reference["video"], "lifecycle_mismatch:%s:video" % case)
    require(all(result["run"][field] == reference["run"][field]
                for field in ("ticks", "advance_calls", "drain_calls", "audio")), "lifecycle_mismatch:%s:record" % case)


def run_lifecycle(args, oracle) -> tuple[dict, int, list[dict]]:
    """The fresh reference (shared with the patched-table run), then the three reset/reload cases."""
    reference = run_consumer(args, oracle, "lifecycle-reference", args.fixture, schedule=LIFECYCLE_SCHEDULE)
    onset = check_lifecycle_reference(reference, oracle)
    cue_frames = len(oracle.render_cue("collect"))
    cases = []
    for case, operation, tick, phase in LIFECYCLE_CASES:
        require(0 < tick < LIFECYCLE_SCHEDULE["end"], "invalid_control:lifecycle_tick")
        result = run_consumer(args, oracle, "lifecycle-" + case, args.fixture, schedule=LIFECYCLE_SCHEDULE,
                              lifecycle=(operation, tick))
        result.update(case=case, operation=operation, tick=tick, phase=phase)
        check_lifecycle_case(result, reference, cue_frames)
        cases.append(result)
    return reference, onset, cases


def lifecycle_controls(case: dict, reference: dict, cue_frames: int) -> int:
    """Temp copies: a lifecycle run.json with sound_ram_zero false, one whose pending-frame read was not refused
    and a rerun WAV with one changed sample are refused with their exact codes; the unchanged copies are
    accepted."""
    name = case["case"]
    with tempfile.TemporaryDirectory() as scratch:
        run_path, wav_path = Path(scratch) / "run.json", Path(scratch) / "audio.wav"
        run_path.write_bytes(canonical_json(case["run"]))
        wav_path.write_bytes(case["wav"])

        def from_copies() -> dict:
            return dict(case, run=load_json_record(run_path, "run"), wav=read_bounded(wav_path, WAV_LIMIT, "wav"))

        check_lifecycle_case(from_copies(), reference, cue_frames)
        for mutate, code in ((lambda life: life.update(sound_ram_zero=False), "stale_state:%s:sound_ram_zero" % name),
                             (lambda life: life["before"].update(pending_refused=False),
                              "lifecycle_precondition:%s:pending_frames" % name)):
            run = json.loads(json.dumps(case["run"]))
            mutate(run["lifecycle"])
            run_path.write_bytes(canonical_json(run))
            expect_rejected(lambda: check_lifecycle_case(from_copies(), reference, cue_frames), code)
        run_path.write_bytes(canonical_json(case["run"]))
        wav = bytearray(case["wav"])
        at = len(wav) - 4 * (LIFECYCLE_SCHEDULE["end"] // CADENCE - 1580)  # left sample of frame 1580 (in the cue)
        wav[at] ^= 1
        wav_path.write_bytes(bytes(wav))
        expect_rejected(lambda: check_lifecycle_case(from_copies(), reference, cue_frames),
                        "lifecycle_mismatch:%s:audio" % name)
    return 3


def table_words_at(image: bytes, offset: int, count: int) -> list[int]:
    data = image[offset:offset + 2 * count]
    require(offset >= 0 and len(data) == 2 * count, "cue_table_location")
    return [int.from_bytes(data[index:index + 2], "big") for index in range(0, len(data), 2)]


def cue_table_offset(args, oracle, image: bytes) -> int:
    """The image offset of the audio_cue_tables symbol that admission reports; its bytes are the oracle's tables."""
    evidence = load_json_record(args.admission, "admission")
    address = (evidence.get("primary") or {}).get("cue_table_address")
    require(isinstance(address, str) and re.fullmatch(r"0x[0-9a-f]{8}", address) is not None, "cue_table_location")
    offset = int(address, 16) - IMAGE_BASE
    require(offset % 2 == 0 and table_words_at(image, offset, len(oracle.table_words())) == oracle.table_words(),
            "cue_table_location")
    return offset


def check_table_absence(diagnostic_words: list[int], game_words: list[int]) -> int:
    """No 16-word run of the diagnostic tables occurs anywhere in the game's cue tables."""
    runs = {tuple(diagnostic_words[i:i + RUN_WORDS]) for i in range(len(diagnostic_words) - RUN_WORDS + 1)}
    require(runs and len(game_words) >= RUN_WORDS, "invalid_control:table_runs")
    for index in range(len(game_words) - RUN_WORDS + 1):
        require(tuple(game_words[index:index + RUN_WORDS]) not in runs, "diagnostic_table_present")
    return len(runs)


def game_slot_layout(oracle) -> tuple[set[int], list[tuple[int, int]]]:
    """Slots and sound RAM byte ranges [SA, SA + LEA * sample bytes) of the three cues."""
    slots, ranges = set(), []
    for name in oracle.CUE_ORDER:
        registers = oracle.cue_registers(name)
        sa, lea = registers["words"][0x02], registers["words"][0x06]
        slots.add(registers["slot"])
        ranges.append((sa, sa + lea * (1 if registers["key_on"] & PCM8 else 2)))
    return slots, ranges


def diagnostic_slot_layout(diagnostic) -> tuple[set[int], list[tuple[int, int]]]:
    slots, ranges = set(), []
    for slot in diagnostic.SCENARIO["slots"]:
        sa = int(slot["sa"], 16)
        slots.add(slot["slot"])
        ranges.append((sa, sa + slot["lea"] * (1 if slot["pcm8b"] else 2)))
    return slots, ranges


def check_slot_disjoint(game: tuple, diagnostic: tuple) -> None:
    """Game slots 8-10 and SA bytes 0x1000-0x12BF share no slot and no sound RAM byte with the diagnostic."""
    game_slots, game_ranges = game
    diagnostic_slots, diagnostic_ranges = diagnostic
    ordered = sorted(game_ranges)
    require(game_slots == GAME_SLOTS and (ordered[0][0], ordered[-1][1]) == GAME_SA_RANGE and
            all(a[1] == b[0] for a, b in zip(ordered, ordered[1:])), "game_slot_layout")
    require(not game_slots & diagnostic_slots, "diagnostic_slot_overlap")
    for low, high in game_ranges:
        for other_low, other_high in diagnostic_ranges:
            require(high <= other_low or other_high <= low, "diagnostic_slot_overlap")


def check_slot_words(result: dict) -> int:
    """The host-read slot 0 and 1 register words (the diagnostic's slots) are zero at every checkpoint."""
    for label, item in zip(result["names"], result["run"]["checkpoints"]):
        require(all(word == 0 for word in item["slot_words"]), "diagnostic_slot_touched:%s:%s" % (result["name"], label))
    return len(result["run"]["checkpoints"])


def absence_controls(image: bytes, offset: int, diagnostic, oracle, regular: dict) -> int:
    """A game-table copy with a diagnostic 16-word run spliced in, a diagnostic layout sharing slot 8 or one sound
    RAM byte, and a run.json copy with a nonzero slot-0 word are each refused with the exact code."""
    run = diagnostic.table_words()[40:40 + RUN_WORDS]
    count = len(oracle.table_words())
    spliced = image[:offset + 64] + b"".join(word.to_bytes(2, "big") for word in run) + image[offset + 64 + 32:]
    require(len(spliced) == len(image) and spliced != image, "invalid_control:splice")
    with tempfile.TemporaryDirectory() as scratch:
        copy = Path(scratch) / "program.bin"
        copy.write_bytes(spliced)
        game_words = table_words_at(read_bounded(copy, IMAGE_LIMIT, "fixture"), offset, count)
        expect_rejected(lambda: check_table_absence(diagnostic.table_words(), game_words), "diagnostic_table_present")
        run_json = json.loads(json.dumps(regular["run"]))
        at = regular["names"].index("step-07")
        run_json["checkpoints"][at]["slot_words"][0] = 0x0820  # the diagnostic's slot 0 +00 word
        path = Path(scratch) / "run.json"
        path.write_bytes(canonical_json(run_json))
        copied = dict(regular, run=load_json_record(path, "run"))
        expect_rejected(lambda: check_slot_words(copied), "diagnostic_slot_touched:%s:step-07" % regular["name"])
    game = game_slot_layout(oracle)
    slots, ranges = diagnostic_slot_layout(diagnostic)
    expect_rejected(lambda: check_slot_disjoint(game, (slots | {COLLECT_SLOT}, ranges)), "diagnostic_slot_overlap")
    expect_rejected(lambda: check_slot_disjoint(game, (slots, ranges + [(0x12BF, 0x12C1)])), "diagnostic_slot_overlap")
    return 4


def patched_table(image: bytes, offset: int, oracle) -> tuple[bytes, list[int]]:
    """A copy whose collect table (the first 96 table words) holds every collect sample negated."""
    samples = oracle.cue_samples("collect")
    require(table_words_at(image, offset, len(samples)) == [value & 0xFFFF for value in samples],
            "invalid_control:patched_table")
    patched_samples = [-value for value in samples]
    data = b"".join((value & 0xFFFF).to_bytes(2, "big") for value in patched_samples)
    copy = image[:offset] + data + image[offset + len(data):]
    require(len(copy) == len(image) and copy != image, "invalid_control:patched_table")
    return copy, patched_samples


def check_patched(stream: list[tuple[int, int]], cue: list[tuple[int, int]], onset: int) -> None:
    """Lifecycle schedule: silence before the A frame, then `cue` from the reference onset, then silence."""
    start = (LIFECYCLE_SCHEDULE["start"] + LIFECYCLE_SCHEDULE["step"]) // CADENCE
    try:
        require(all(frame == (0, 0) for frame in stream[:start]), "recognition_patched_mismatch")
        got = match_window(stream, "patched", start, cue, len(stream) - start)
    except Rejected as error:
        raise Rejected("recognition_patched_mismatch") from error
    require(got == onset, "recognition_patched_mismatch")


def run_patched(args, oracle, image: bytes, offset: int, manifest: dict, reference: dict, onset: int) -> dict:
    """The patched copy (TemporaryDirectory only, never the admitted product) runs the lifecycle schedule: its
    collect window plays the oracle's render of the replaced bytes, and nothing but the audio changes."""
    copy, samples = patched_table(image, offset, oracle)
    identity = manifest["memory_contract"]["image_identity"]
    require(hashlib.sha256(copy).hexdigest() != identity["program_bin_sha256"], "recognition_patched_identity")
    patched_render = [tuple(frame) for frame in oracle.render_cue("collect", samples)]
    original_render = [tuple(frame) for frame in oracle.render_cue("collect")]
    require(patched_render != original_render and len(patched_render) == len(original_render),
            "recognition_patched_mismatch")
    with tempfile.TemporaryDirectory() as scratch:
        path = Path(scratch) / "patched-table.bin"
        path.write_bytes(copy)
        result = run_consumer(args, oracle, "patched-table", path, schedule=LIFECYCLE_SCHEDULE)
    stream = lifecycle_stream(result)
    check_patched(stream, patched_render, onset)
    for got, want in zip(lifecycle_rows(result), lifecycle_rows(reference)):
        for field, label in (("semantic_sha256", "words"), ("frame_id", "frame_id"), ("video_sha256", "video"),
                             ("work", "work")):
            require(got[field] == want[field], "recognition_patched_mismatch:" + label)
    # Controls: the patched stream against the unpatched render, and the reference against the patched render.
    expect_rejected(lambda: check_patched(stream, original_render, onset), "recognition_patched_mismatch")
    expect_rejected(lambda: check_patched(lifecycle_stream(reference), patched_render, onset),
                    "recognition_patched_mismatch")
    return result


def end_state(end: bytes, code: str) -> dict:
    match = END_FIELDS.fullmatch(end)
    require(match is not None, code)
    ticks, count, stop, fault, _pc, address = match.groups()
    return {"ticks": int(ticks), "frames": int(count), "stop": stop.decode(), "fault": fault.decode(),
            "address": address.decode()}


def play_script(args, slot, directory: Path, name: str, script, count: int, code: str) -> tuple[list, list]:
    """One audio_slot_player --script child (10 s deadline through collect, script in the TemporaryDirectory);
    its frames and end line must equal the slot oracle's simulate of the same stores."""
    require(1 <= count <= slot.MAX_FRAMES and len(script.ops) <= slot.MAX_OPS, code)
    text = script.text(name)
    require(len(text.encode("utf-8")) <= slot.SCRIPT_LIMIT, code)
    process = run_player(str(args.player), directory, name, text, count)
    CHILDREN["player"] += 1
    frames, end = player_stream(process, code)
    frames = [tuple(frame) for frame in frames]
    simulated, simulated_end = slot.simulate(script.stores, count)
    require(end_state(end, code) == simulated_end and simulated_end["stop"] == "budget_exhausted", code)
    return frames, [tuple(frame) for frame in simulated]


def host_register_replay(args, oracle, slot, directory: Path) -> dict[str, int]:
    """Engine independence from the fork's image identity: for each cue, audio_slot_player --script compiles a
    host-authored script of the cue's register writes into a generated SH-2 store program (a different guest
    program making the same register writes, not a second hand-written game). Its frames equal the slot
    oracle's simulation and, from the first nonzero frame, the game oracle's render."""
    onsets = {}
    for name in oracle.CUE_ORDER:
        code = "cue_cross_check_mismatch:player:" + name
        script = cue_script(oracle, slot, name)
        render = [tuple(frame) for frame in oracle.render_cue(name)]
        onset = (script.stores[-1][0] - 1) // slot.CADENCE  # the key-on store's frame
        frames, simulated = play_script(args, slot, directory, "register-replay-" + name, script,
                                        onset + len(render) + TAIL_FRAMES, code)
        require(frames == simulated, code)
        first = next((index for index, frame in enumerate(frames) if frame != (0, 0)), None)
        require(first == onset and frames == [(0, 0)] * onset + render + [(0, 0)] * TAIL_FRAMES, code)
        onsets[name] = onset
    return onsets


def preempt_script(oracle, slot):
    """Collect and replay set up as the boot hunk does, collect keyed on at sounding frame 0, then the guest
    trigger's key-off triple and the replay key-on together in sounding frame 20 (17-RESEARCH C1, Pitfall 13)."""
    collect, replay = oracle.cue_registers("collect"), oracle.cue_registers("replay")
    table = oracle.table_words()
    script = slot.Script()
    script.w(slot.COMMON, slot.INIT_MUTE)
    for registers in (collect, replay):
        words = registers["words"]
        first = (words[0x02] - oracle.SOUND_RAM_TABLE_BASE) // 2
        count = (words[0x06] if registers["key_on"] & PCM8 else 2 * words[0x06]) // 2
        for index, word in enumerate(table[first:first + count]):
            script.w(slot.RAM_BASE + words[0x02] + 2 * index, word)
    for registers in (collect, replay):
        for offset in sorted(registers["words"]):
            script.w(registers["base"] + offset, registers["words"][offset])
        script.w(registers["base"], registers["key_off"])
    script.w(slot.COMMON, slot.INIT_FULL)
    keyon = script.w(collect["base"], collect["key_on"])
    onset = (keyon - 1) // slot.CADENCE
    switch = slot.CADENCE * (onset + PREEMPT_SWITCH)  # the last tick of sounding frame 19
    triple = [oracle.cue_registers(name) for name in oracle.CUE_ORDER]
    require([(item["slot"], item["key_off"] | (KYONEX if item is triple[-1] else 0)) for item in triple] ==
            list(KEY_OFF_TRIPLE), "invalid_control:preempt_triple")
    ordinals = [script.w_at(switch + 3, triple[0]["base"], KEY_OFF_TRIPLE[0][1])]
    ordinals += [script.w(item["base"], value) for item, (_, value) in zip(triple[1:], KEY_OFF_TRIPLE[1:])]
    ordinals.append(script.w(replay["base"], replay["key_on"]))
    # Both KYONEX stores (the slot-10 key-off and the replay key-on) land in sounding frame 20.
    require(all((ordinal - 1) // slot.CADENCE == onset + PREEMPT_SWITCH for ordinal in ordinals),
            "invalid_control:preempt_frame")
    return script, onset


def preempt_expected(onset: int, total: int, collect: list, replay: list, switch: int = PREEMPT_SWITCH) -> list:
    """0-based player frames: collect frames 0..switch-1 at onset.., replay frames 0..63 from onset + switch."""
    frames = [(0, 0)] * total
    frames[onset:onset + switch] = collect[:switch]
    frames[onset + switch:onset + switch + len(replay)] = replay
    return frames[:total]


def check_preempt(frames: list, simulated: list, expected: list) -> None:
    for index in range(max(len(frames), len(simulated), len(expected))):
        got = frames[index] if index < len(frames) else None
        require(got is not None and index < len(simulated) and index < len(expected) and
                got == simulated[index] == expected[index], "preempt_control_mismatch:%d" % index)


def scripted_preempt(args, oracle, slot, directory: Path) -> tuple[int, int]:
    """The preempt the guest cannot produce (C1), as a host-scripted register replay of the same three register
    sets: player = slot simulate = collect 0-19 then replay 0-63 from sounding frame 20, every other frame zero.
    Control: the expectation shifted by one frame fails at the first shifted player frame."""
    script, onset = preempt_script(oracle, slot)
    collect = [tuple(frame) for frame in oracle.render_cue("collect")]
    replay = [tuple(frame) for frame in oracle.render_cue("replay")]
    total = onset + PREEMPT_SWITCH + len(replay) + TAIL_FRAMES
    frames, simulated = play_script(args, slot, directory, "register-replay-preempt", script, total,
                                    "preempt_control_mismatch:%d" % total)
    check_preempt(frames, simulated, preempt_expected(onset, total, collect, replay))
    shifted = preempt_expected(onset, total, collect, replay, PREEMPT_SWITCH + 1)
    expect_rejected(lambda: check_preempt(frames, simulated, shifted),
                    "preempt_control_mismatch:%d" % (onset + PREEMPT_SWITCH))
    return onset, len(script.ops)


def scan_sources(root: Path) -> int:
    """Lint, not proof: src/*.c and src/*.h name no fixture, cue-record address or magic, cue-table symbol and no
    64-hex-digit run (a digest). The no-recognition claim rests on the patched-table run and the host-scripted
    register replay; a core could recognize the fixture without naming it."""
    files = sorted(path for pattern in ("*.c", "*.h") for path in (root / "src").glob(pattern) if path.is_file())
    require(files, "src_scan_empty")
    for path in files:
        label = path.relative_to(root).as_posix()
        text = read_bounded(path, SRC_LIMIT, "src").decode("utf-8", errors="replace").lower()
        for token in SRC_TOKENS:
            require(token not in text, "src_fixture_reference:%s:%s" % (label, token))
        require(HEX64.search(text) is None, "src_fixture_reference:%s:hex64" % label)
    return len(files)


def src_scan_control(root: Path) -> None:
    """A temp copy of one src file with the fixture name appended is refused through the same function."""
    original = root / "src" / "scsp.h"
    with tempfile.TemporaryDirectory() as scratch:
        copy = Path(scratch) / "src" / "scsp.h"
        copy.parent.mkdir()
        copy.write_bytes(read_bounded(original, SRC_LIMIT, "src") + b"/* audio-four-cell-game */\n")
        expect_rejected(lambda: scan_sources(Path(scratch)), "src_fixture_reference:src/scsp.h:audio-four-cell-game")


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
        harness_self_test()
        oracle = load_game_oracle(args.oracle)
        require(schedule_rows(oracle.SCHEDULE) == [(row[0], row[1]) for row in oracle.CHECKPOINTS],
                "oracle_interface:schedule")
        manifest = load_json_record(args.manifest, "manifest")
        check_provenance(args, oracle, manifest)
        vectors = load_vectors(args.vectors, oracle)
        check_baseline_identity(args)
        evidence_directory(args.out_dir)
        # Consumer children: fork regular and irregular, v1.2 on profiles 4 and 5, and the no-drain control.
        regular = run_consumer(args, oracle, "main", args.fixture)
        irregular = run_consumer(args, oracle, "irregular", args.fixture, partition="irregular")
        baseline_p4 = run_consumer(args, oracle, "baseline-p4", args.baseline_fixture, profile=4)
        baseline_p5 = run_consumer(args, oracle, "baseline-p5", args.baseline_fixture)
        nonzero_frames = expected_nonzero_frames(vectors)
        for result in (irregular, regular):  # literal vectors, words and pinned onsets hold on both partitions
            stream = parse_wav(result["wav"], result["run"]["ticks"] // CADENCE)
            onsets = match_windows(stream, vectors)
            match_checkpoints(result["run"], vectors)
            match_onsets(onsets, manifest)
            require(result["run"]["audio"]["nonzero_frames"] == nonzero_frames,
                    "audio_nonzero_frames_mismatch:" + result["name"])
        run = regular["run"]
        check_partitions(regular, irregular, oracle)
        check_preservation(regular, baseline_p4, baseline_p5, oracle)
        preservation_control_count = preservation_controls(regular, baseline_p4, baseline_p5, oracle)
        digest = verify_digest(write_digest(regular["dir"], digest_document(
            regular["wav"], regular["video"], run, read_bounded(args.fixture, IMAGE_LIMIT, "fixture"), oracle)),
            regular["dir"], args.fixture, oracle)
        check_digest_onsets(digest, onsets, vectors)
        controls = vector_controls(args, oracle, stream, vectors, onsets)
        partition_control_count = partition_controls(regular, irregular, oracle)
        digest_control_count = digest_controls(regular["dir"], args.fixture, oracle)
        admission_controls_control(args.admission)
        wav_controls = audio_controls(regular, baseline_p5, vectors, onsets)
        fifo = fifo_control(args, oracle)
        reference, lifecycle_onset, lifecycle_runs = run_lifecycle(args, oracle)
        lifecycle_control_count = lifecycle_controls(lifecycle_runs[0], reference, len(oracle.render_cue("collect")))
        # D-09: diagnostic cues absent (static tables and layout, dynamic slot 0/1 words) and no recognition.
        diagnostic = load_oracle(args.diagnostic_oracle)
        slot = load_slot_oracle(args.slot_oracle)
        image = read_bounded(args.fixture, IMAGE_LIMIT, "fixture")
        offset = cue_table_offset(args, oracle, image)
        table_runs = check_table_absence(diagnostic.table_words(),
                                         table_words_at(image, offset, len(oracle.table_words())))
        check_slot_disjoint(game_slot_layout(oracle), diagnostic_slot_layout(diagnostic))
        patched = run_patched(args, oracle, image, offset, manifest, reference, lifecycle_onset)
        fork_runs = [regular, irregular, reference, *lifecycle_runs, patched]
        slot_checkpoints = sum(check_slot_words(result) for result in fork_runs)
        absence_control_count = absence_controls(image, offset, diagnostic, oracle, regular)
        with tempfile.TemporaryDirectory(prefix="audio-game-register-replay-") as scratch:
            replay_onsets = host_register_replay(args, oracle, slot, Path(scratch))
            preempt_onset, preempt_ops = scripted_preempt(args, oracle, slot, Path(scratch))
        src_files = scan_sources(REPOSITORY)
        src_scan_control(REPOSITORY)
    except Rejected as error:
        print("original audio game contract failed: " + str(error))
        return 1
    print("original audio game contract passed; frames=%d; windows=%d; checkpoints=%d; onsets=%s; "
          "partitions=regular(%d calls),irregular(%d calls) equal; v1.2 preserved on profiles 4 and 5; "
          "digest=%s pcm_sha256=%s; classify=none for the fork; D-07 controls: audio_vector_mismatch (wrong_sample), "
          "wav_truncated (drop_3_frames, cut_6_bytes), fifo_full (call %d, %d ticks, %d pending), silent_guest "
          "(v1.2 profile 5); wav controls=%d (%s); vector controls=%d; partition controls=%d; "
          "preservation controls=%d; digest controls=%d; admission controls=%d (+1 runner control); "
          "lifecycle: %s each leave sound RAM and guest-view registers zero, drop the pending FIFO frames and "
          "rerun equal to the fresh run "
          "(reference collect onset %d); lifecycle controls=%d; absence: no 16-word run of the diagnostic tables "
          "(%d runs) in the cue tables, slots 8-10 and SA 0x1000-0x12BF disjoint from the diagnostic's, slot 0/1 "
          "words zero at %d checkpoints of %d fork runs, absence controls=%d; recognition: the patched collect table "
          "plays its own render (2 controls); host-scripted register replay of %s equals the slot oracle and the "
          "game render; scripted preempt (%d ops, collect from player frame %d, replay from sounding frame %d) "
          "equals the slot oracle (1 shifted-frame control); src scan is a lint, not proof (%d files, 1 control): "
          "no-recognition rests on the patched-table run and the host-scripted register replay; "
          "consumer children=%d; player children=%d; consumer ticks=%d" % (
              len(stream), len(vectors["windows"]), len(vectors["checkpoints"]),
              ",".join("%d:%d" % item for item in sorted(onsets.items())), run["advance_calls"],
              irregular["run"]["advance_calls"], DIGEST_NAME, digest["pcm_sha256"][:12], fifo["advance_call"],
              fifo["consumed_ticks"], fifo["pending_frames"], len(wav_controls), ",".join(wav_controls), controls,
              partition_control_count, preservation_control_count, digest_control_count,
              len(REQUIRED_ADMISSION_CONTROLS),
              ",".join("%s@%d" % (item["case"], item["tick"]) for item in lifecycle_runs), lifecycle_onset,
              lifecycle_control_count, table_runs, slot_checkpoints, len(fork_runs), absence_control_count,
              ",".join("%s@%d" % item for item in replay_onsets.items()), preempt_ops, preempt_onset, PREEMPT_SWITCH,
              src_files, CHILDREN["consumer"], CHILDREN["player"], CHILDREN["ticks"]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
