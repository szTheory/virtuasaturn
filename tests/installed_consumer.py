#!/usr/bin/env python3
"""Install once, relocate, and exercise a copied public-only C project."""
import argparse
import contextlib
import hashlib
import json
import math
import os
import re
import shlex
import stat
import struct
from pathlib import Path
import shutil
import sys
import tempfile
import time
import uuid
import zlib

sys.dont_write_bytecode = True
from interaction_record import bounded_read, collect, excerpt

ROOT = Path(__file__).resolve().parents[1]
FILE_CAP = 65536
TOTAL_CAP = 262144
PACKAGE_METADATA = {"package_config", "package_targets", "package_targets_configuration"}
COPY_MANIFEST = {
    "tests/installed/CMakeLists.txt": "CMakeLists.txt",
    "tests/installed/consumer.c": "consumer.c",
    "tests/installed/graphics_consumer.c": "graphics_consumer.c",
    "tests/installed/audio_consumer.c": "audio_consumer.c",
    **{name: name for name in (
        "tests/original_game_contract.c", "tests/original_game_record.py",
        "tests/bounded_process.py", "tests/appkit_background_smoke.m",
        "tests/appkit_host_runner.py", "src/host/macos/appkit_host.h",
        "src/host/macos/appkit_host.m", "src/host/macos/audio_sink.h", "src/host/macos/main.m",
        "tests/fixtures/original-game/manifest.json",
        "tests/fixtures/original-four-cell-graphics/manifest.json")},
    "original_image": "resources/original-game.bin",
    "video_image": "resources/vdp2-frame.bin",
    "diagnostic_image": "resources/vdp1-diagnostic.bin",
    "graphics_image": "resources/original-four-cell-graphics.bin",
    "audio_image": "resources/audio-four-cell-game.bin",
}
AUDIO_IMAGE = "fixtures/audio-four-cell-game/program.bin"
GENERATED = {
    "original_image": "fixtures/original-game/program.bin",
    "video_image": "fixtures/vdp2-frame/program.bin",
    "diagnostic_image": "fixtures/vdp1-diagnostic/program.bin",
    "graphics_image": "fixtures/original-four-cell-graphics/program.bin",
    "audio_image": AUDIO_IMAGE,
}


# Phase 17 audio-digest.json pcm_sha256 (the WAV data chunk of the regular profile-5 run).
PHASE17_PCM_SHA256 = "12e55fe492e8a78ce177ffbfb066e1b236d984f7e1703a77a8760199348c997b"
AUDIO_PCM_BYTES = 40960
# Exit code and record values per child. A control reports what it observed before its stop
# (wrong-sample and withheld-input complete the run; no PCM is written on any failure).
AUDIO_COUNTS = ("frames","nonzero_frames","peak","pcm_bytes","checkpoints","refusals","prefix_frames")
AUDIO_RUNS = {name:dict(exit=code,detail=detail,**dict(zip(AUDIO_COUNTS,counts))) for name,code,detail,counts in (
    ("positive",0,"none",(10240,544,16256,AUDIO_PCM_BYTES,17,4,3584)),
    ("wrong-metadata",1,"audio_metadata",(0,0,0,0,0,0,0)),
    ("wrong-sample",1,"audio_sample",(10240,544,16256,0,0,4,3584)),
    ("withheld-input",1,"audio_cue_window",(10240,0,0,0,0,4,3584)),
    ("no-drain",1,"fifo_full",(0,0,0,0,0,4,0)))}


# The relocated consumer's fixed profile-6 guest: MOV #0x12,R0; MOV #0x34,R1; BRA over
# MOV #0x99,R2; slot ADD #1,R1; SLEEP at the public default address. These expected values
# are authored here, independently of the child's output, and compared with exact types.
PROFILE6_PUBLIC_BASE = 0x06004000
PROFILE6_PUBLIC_STACK = 0x06100000


def profile6_public_expected():
    base = PROFILE6_PUBLIC_BASE
    return dict(schema_version=1, component="profile6-public-state", status="pass",
                pending=dict(pc=base+6, r0=0x12, target=base+10, delay_pending=1),
                slot=dict(r1=0x35, pc=base+10, delay_pending=0),
                final=dict(stop="waiting_for_interrupt", ticks=5, r1=0x35, r2=0,
                           stack=PROFILE6_PUBLIC_STACK))


def validate_profile6_public(observation, identities):
    """The headless-only profile-6 child record: closed raw shape, exact typed values and the
    harness-measured package identity. Returns the bound record; the child never supplies identities."""
    error = "evidence_profile6_public"
    expected = profile6_public_expected()
    require(isinstance(observation, dict) and isinstance(identities, dict), error+"_shape")
    require(set(observation) == set(expected), error+"_shape")
    require(set(identities) == {"header_sha256","archive_sha256"} and all(
        type(value) is str and re.fullmatch(r"[0-9a-f]{64}", value) is not None
        for value in identities.values()), error+"_identity")
    for key in ("schema_version","component","status"):
        require(type(observation[key]) is type(expected[key]) and observation[key] == expected[key],
                error+"_"+key)
    for group in ("pending","slot","final"):
        actual, want = observation[group], expected[group]
        require(isinstance(actual, dict) and set(actual) == set(want), error+"_"+group+"_shape")
        for field, value in want.items():
            require(type(actual[field]) is type(value) and actual[field] == value,
                    error+"_"+group+"_"+field)
    return dict(observation, identities=identities)


# The interrupt-path observation: one HBlank wake (tick 768) through the installed header.
# sleep_ticks is derived, not assumed: the SLEEP instruction is word 13 of the hand-encoded
# guest, so it executes at tick 13 and the pure waiting ticks are 768 - (13 + 1) = 754.
def profile6_interrupt_expected():
    return dict(schema_version=1, component="profile6-interrupt-state", status="pass",
                accepted_hblank=1, handler_count=1, last_line=0, last_tick_in_line=773,
                sleep_ticks=754, expected_sleep_ticks=754, wake_tick=768, ticks=774)


def validate_profile6_interrupt_state(observation, identities):
    """The headless-only profile-6 interrupt record: closed raw shape, exact typed values and
    the harness-measured package identity (never supplied by the child)."""
    error = "evidence_profile6_interrupt_state"
    expected = profile6_interrupt_expected()
    require(isinstance(observation, dict) and isinstance(identities, dict), error+"_shape")
    require(set(observation) == set(expected), error+"_shape")
    require(set(identities) == {"header_sha256","archive_sha256"} and all(
        type(value) is str and re.fullmatch(r"[0-9a-f]{64}", value) is not None
        for value in identities.values()), error+"_identity")
    for key, want in expected.items():
        require(type(observation[key]) is type(want) and observation[key] == want, error+"_"+key)
    return dict(observation, identities=identities)


def copy_origins(build):
    return {name: build/GENERATED[name] if name in GENERATED else ROOT/name for name in COPY_MANIFEST}


def inventory_items(build):
    # Read-only: admit every byte through the same no-follow reader, no child or install.
    return {COPY_MANIFEST[name]: dict(bytes=len(data), sha256=hashlib.sha256(data).hexdigest())
            for name, path in copy_origins(build).items() for data in (read_regular(path),)}


def inventory(build):
    items = inventory_items(build)
    require(sum(item["bytes"] for item in items.values()) <= TOTAL_CAP, "copy_total_size")
    return items


def inventory_report(build):
    # The --inventory-only record, still reader-only. Unlike inventory(), a payload above
    # TOTAL_CAP (read at call time) is reported with its measured sum instead of raised,
    # so a cap change can cite the measurement; the per-file identities come along.
    items = inventory_items(build)
    actual = sum(item["bytes"] for item in items.values())
    if actual > TOTAL_CAP:
        return dict(status="fail", failure="copy_total_size", actual=actual, aggregate=TOTAL_CAP, inputs=items)
    return dict(status="pass", per_file=FILE_CAP, aggregate=TOTAL_CAP, inputs=items, actual=actual)


def file_digest(path):
    """SHA-256 of a bounded file read, independent of sha() so an identity check cannot compare a value with itself."""
    return hashlib.sha256(bounded_read(Path(path), 32 << 20)).hexdigest()


def graphics_public(runner, diagnostic, game, run=None):
    """Run the same compact consumer and real controls in Debug or copied Release."""
    # Expected identities are computed before the first child runs (D-11).
    expected_identities = dict(runner_sha256=file_digest(runner), diagnostic_sha256=file_digest(diagnostic),
                               game_sha256=file_digest(game))
    stages = {}
    def child(label, command):
        if run is not None:
            return run(label, command, success=False)
        then = time.monotonic()
        p = collect(command, deadline=10)
        stages[label] = process_record(p,time.monotonic()-then)
        return p
    command = [str(runner), "--diagnostic", str(diagnostic), "--game", str(game)]
    expected = {"positive": (0,"none"), "wrong-diagnostic-marker": (1,"diagnostic_marker"),
                "wrong-diagnostic-pixel": (1,"diagnostic_composition"), "wrong-semantic": (1,"game_semantic"),
                "wrong-pixel": (1,"game_pixel"), "withheld-input": (1,"game_semantic")}
    observations = {}
    for name, (code, detail) in expected.items():
        p = child("graphics_"+name.replace("-","_"), command+([] if name=="positive" else ["--"+name]))
        require(healthy(p) and not p["stdout_truncated"] and not p["stderr_truncated"],"graphics_collection")
        record = json.loads(p["stdout"])
        require(p["return_code"]==code and record["schema_version"]==1 and
                record["component"]=="installed-graphics-public" and record["detail"]==detail and
                record["status"]==("pass" if code==0 else "fail") and
                record["checkpoints"]==(11 if code==0 else 0) and record["full_frame_bytes"]==143360,
                "graphics_control_"+name.replace("-","_"))
        observations[name] = record
    result = dict(schema_version=1,component="graphics-public-evidence",status="pass",
                runs=observations,stages=stages,
                identities=dict(runner_sha256=sha(runner),diagnostic_sha256=sha(diagnostic),game_sha256=sha(game)))
    validate_graphics(result,expected_identities)
    return result


def audio_record(name):
    """The exact record each audio child prints: what a positive or control observed before its stop."""
    expected = AUDIO_RUNS[name]
    return dict(schema_version=1,component="installed-audio-public",status="pass" if name=="positive" else "fail",
                **{key:value for key,value in expected.items() if key!="exit"})


def audio_public(runner, image, run=None, scratch=None):
    """Run the compact audio consumer and its controls; the positive PCM equals the Phase 17 digest literal."""
    # Expected identities are computed before the first child runs (D-11).
    expected_identities = dict(runner_sha256=file_digest(runner), image_sha256=file_digest(image))
    stages = {}
    def child(label, command):
        if run is not None:
            return run(label, command, success=False)
        then = time.monotonic()
        p = collect(command, deadline=10)
        stages[label] = process_record(p,time.monotonic()-then)
        return p
    observations = {}
    owned = (tempfile.TemporaryDirectory(prefix="vs-audio-public-") if scratch is None else
             contextlib.nullcontext(scratch))
    with owned as directory:
        # A harness-owned output directory outside the repository and build roots.
        scratch = Path(directory).resolve()
        require(not within(scratch,ROOT),"audio_scratch_root")
        for name, expected in AUDIO_RUNS.items():
            label = "audio_"+name.replace("-","_")
            out = scratch/("audio.pcm" if name=="positive" else label+".pcm")
            require(not os.path.lexists(out),"audio_output_exists")
            p = child(label,[str(runner),"--game",str(image),"--out",str(out)]+([] if name=="positive" else ["--"+name]))
            # The consumer writes nothing to stderr; sanitizer reports would land there.
            require(healthy(p) and not p["stdout_truncated"] and not p["stderr_truncated"] and
                    p["stderr"]==b"","audio_collection")
            require(p["stdout"].count(b"\n")==1 and p["stdout"].endswith(b"\n"),"audio_record_line")
            record = decode(p["stdout"])
            require(p["return_code"]==expected["exit"] and record==audio_record(name),"audio_control_"+label[6:])
            if name=="positive":
                pcm = read_regular(out,FILE_CAP)
                pcm_sha256 = hashlib.sha256(pcm).hexdigest()
            else:
                require(not os.path.lexists(out),"audio_control_output")
            observations[name] = record
    result = dict(schema_version=1,component="audio-public-evidence",status="pass",
                  runs=observations,stages=stages,
                  identities=dict(runner_sha256=sha(runner),image_sha256=sha(image)),
                  pcm_sha256=pcm_sha256,pcm_bytes=len(pcm))
    validate_audio(result,expected_identities)
    return result


def require(ok, code):
    if not ok:
        raise ValueError(code)


def decode(data):
    def pairs(items):
        result = {}
        for key,value in items:
            require(key not in result,"evidence_duplicate_key")
            result[key] = value
        return result
    value = json.loads(data, object_pairs_hook=pairs,
        parse_constant=lambda _: require(False,"evidence_nonfinite"))
    require(isinstance(value,dict),"evidence_object")
    return value


def signature(info):
    return (info.st_dev, info.st_ino, info.st_mode, info.st_size,
            info.st_mtime_ns, info.st_ctime_ns)


def read_regular(path, cap=FILE_CAP, descriptor_hook=None):
    """Walk from / with no-follow descriptors; never open a special leaf."""
    parts = Path(os.path.abspath(path)).parts[1:]
    descriptors = [os.open("/", os.O_RDONLY | os.O_DIRECTORY)]
    try:
        for index, name in enumerate(parts):
            leaf = index == len(parts)-1
            before = os.stat(name, dir_fd=descriptors[-1], follow_symlinks=False)
            require(stat.S_ISREG(before.st_mode) if leaf else stat.S_ISDIR(before.st_mode),
                    "copy_file_type")
            if leaf:
                require(0 <= before.st_size <= cap, "copy_file_size")
            flags = os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK
            if not leaf:
                flags |= os.O_DIRECTORY
            fd = os.open(name, flags, dir_fd=descriptors[-1])
            descriptors.append(fd)
            require(signature(before) == signature(os.fstat(fd)), "copy_changed")
        if descriptor_hook:
            descriptor_hook()
        data = bytearray()
        while len(data) <= cap:
            chunk = os.read(descriptors[-1], min(65536, cap+1-len(data)))
            if not chunk:
                break
            data.extend(chunk)
        require(len(data) == before.st_size and len(data) <= cap and
                signature(before) == signature(os.fstat(descriptors[-1])) and
                signature(before) == signature(os.stat(parts[-1], dir_fd=descriptors[-2],
                                                       follow_symlinks=False)), "copy_changed")
        return bytes(data)
    except OSError:
        raise ValueError("copy_access") from None
    finally:
        for fd in reversed(descriptors):
            os.close(fd)


def admit_copy(entries, destination, file_cap=FILE_CAP, total_cap=TOTAL_CAP):
    """Preflight the complete closed payload before publishing any bytes."""
    require(len({name for name, _ in entries}) == len(entries), "copy_names")
    payload = {}
    for name, origin in entries:
        require(name in COPY_MANIFEST.values() and not Path(name).is_absolute() and
                ".." not in Path(name).parts, "copy_names")
        payload[name] = read_regular(origin, file_cap)
        require(sum(map(len, payload.values())) <= total_cap, "copy_total_size")
    identities = {}
    for name, data in payload.items():
        publish_regular(destination, name, data)
        identities[name] = dict(bytes=len(data), sha256=hashlib.sha256(data).hexdigest())
    return identities


def publish_regular(destination, name, data):
    """Publish into owned directories without following a replaced parent."""
    base = Path(os.path.abspath(destination))
    parts = (*base.parts[1:], *Path(name).parts)
    descriptors = [os.open("/", os.O_RDONLY | os.O_DIRECTORY)]
    try:
        for index, part in enumerate(parts[:-1]):
            if index >= len(base.parts)-1:
                try:
                    os.mkdir(part, dir_fd=descriptors[-1])
                except FileExistsError:
                    pass
            fd = os.open(part, os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW,
                         dir_fd=descriptors[-1])
            descriptors.append(fd)
        fd = os.open(parts[-1], os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW,
                     0o600, dir_fd=descriptors[-1])
        with os.fdopen(fd, "wb") as stream:
            stream.write(data)
    except OSError:
        raise ValueError("copy_destination") from None
    finally:
        for fd in reversed(descriptors):
            os.close(fd)


def source_identities(build):
    names = [name for name in COPY_MANIFEST if name not in GENERATED]
    names += ["CMakeLists.txt", "cmake/VirtuaSaturnConfig.cmake.in",
              "tests/installed_consumer.py", "tests/installed_copy_contract.py",
              "tests/interaction_record.py", "tests/qualification_evidence_contract.py",
              "scripts/check.py", "include/virtuasaturn/core.h", "src/core.c",
              "src/onchip.c", "src/onchip.h",
              "src/vdp2.c", "src/vdp2.h",
              "src/scsp.c", "src/scsp.h",
              "src/sh2.c", "src/sh2.h", "src/sh2_decode.c", "src/sh2_decode.h",
              "src/smpc.c", "src/smpc.h", "src/cd.c", "src/cd.h", "src/scu.c", "src/scu.h",
              "tests/fixtures/vdp1-diagnostic/manifest.json",
              "tests/fixtures/vdp1-diagnostic/program.s",
              "tests/fixtures/original-four-cell-graphics/program.s",
              *("tests/fixtures/audio-four-cell-game/"+name for name in
                ("manifest.json","program.s","expected-vectors.json")),
              "tests/fixtures/sh2-tracer/workram-h.ld"]
    result = {name:sha(ROOT/name) for name in names}
    result.update({"build/"+name:sha(build/name) for name in (
        *GENERATED.values(), "libvirtuasaturn.a",
        "fixtures/vdp1-diagnostic/build-evidence.json",
        "fixtures/original-four-cell-graphics/build-evidence.json",
        "fixtures/audio-four-cell-game/build-evidence.json")})
    return result


def fixture_admissions(build):
    result = {}
    for name in ("vdp1-diagnostic","original-four-cell-graphics","audio-four-cell-game"):
        manifest_path = ROOT/"tests/fixtures"/name/"manifest.json"
        manifest = json.loads(read_regular(manifest_path))
        admission_path = build/"fixtures"/name/"build-evidence.json"
        admission = json.loads(read_regular(admission_path))
        image = read_regular(build/"fixtures"/name/"program.bin")
        identity = manifest["memory_contract"]["image_identity"]
        primary, repeat = admission["primary"], admission["repeat"]
        require(admission["schema_version"]==1 and admission["status"]=="admitted" and
                admission["fixture"]==name and
                primary["binary_sha256"]==repeat["binary_sha256"]==identity["program_bin_sha256"]==hashlib.sha256(image).hexdigest() and
                primary["binary_size"]==repeat["binary_size"]==identity["program_bin_bytes"]==len(image) and
                primary["elf_sha256"]==repeat["elf_sha256"]==identity["program_elf_sha256"] and
                admission["source_sha256"]==manifest["source_identity"]["program_sha256"]==sha(ROOT/"tests/fixtures"/name/"program.s") and
                admission["linker_script_sha256"]==manifest["source_identity"]["linker_script_sha256"]==sha(ROOT/"tests/fixtures/sh2-tracer/workram-h.ld") and
                admission["tool_versions"]==primary["versions"]==repeat["versions"] and
                set(admission["selected_tool_executables"])==set(admission["tool_versions"]) and
                admission["negative_admission_tests"], "fixture_admission")
        result[name] = dict(admission_sha256=sha(admission_path),manifest_sha256=sha(manifest_path),
            image_sha256=hashlib.sha256(image).hexdigest(),source_sha256=admission["source_sha256"],
            linker_sha256=admission["linker_script_sha256"],tool_versions=admission["tool_versions"],
            measured_tools=admission["selected_tool_executables"])
    return result


def validate_graphics(observation, identities):
    require(observation["schema_version"]==1 and observation["component"]=="graphics-public-evidence" and
            observation["status"]=="pass" and observation["identities"]==identities,"evidence_graphics_identity")
    require(set(observation["runs"])=={"positive","wrong-diagnostic-marker","wrong-diagnostic-pixel",
            "wrong-semantic","wrong-pixel","withheld-input"},"evidence_graphics_runs")
    for name, record in observation["runs"].items():
        require({k:v for k,v in record.items() if k!="timing_seconds"}==dict(schema_version=1,component="installed-graphics-public",
            status="pass" if name=="positive" else "fail",
            detail={"positive":"none","wrong-diagnostic-marker":"diagnostic_marker","wrong-diagnostic-pixel":"diagnostic_composition",
                "wrong-semantic":"game_semantic","wrong-pixel":"game_pixel","withheld-input":"game_semantic"}[name],
            checkpoints=11 if name=="positive" else 0,full_frame_bytes=143360),"evidence_graphics_result")
        require(set(record["timing_seconds"])=={"diagnostic","game"} and all(
            type(v) in (int,float) and math.isfinite(v) and v>=0 for v in record["timing_seconds"].values()),"evidence_graphics_timings")


def validate_audio(observation, identities):
    require(observation["schema_version"]==1 and observation["component"]=="audio-public-evidence" and
            observation["status"]=="pass" and observation["identities"]==identities,"evidence_audio_identity")
    require(set(observation["runs"])==set(AUDIO_RUNS),"evidence_audio_runs")
    for name, record in observation["runs"].items():
        require(record==audio_record(name),"evidence_audio_result")
    require(observation["pcm_sha256"]==PHASE17_PCM_SHA256 and
            observation["pcm_bytes"]==AUDIO_PCM_BYTES==observation["runs"]["positive"]["pcm_bytes"],"evidence_audio_pcm")


def validate_native(observation):
    require(observation["schema_version"]==1 and observation["component"]=="appkit-evidence" and
            observation["status"]=="pass","evidence_native_schema")
    require(set(observation["runs"])=={"success"},"evidence_native_runs")
    controls = {"native-failures","guest-fault","launch","malformed-output","timeout","crash","cleanup-refusal"}
    require(set(observation["controls"])==controls,"evidence_native_controls")
    outcomes={"native-failures":"pass","guest-fault":"guest_time_or_fault","launch":"harness_failure",
        "malformed-output":"malformed_output","timeout":"timeout","crash":"crash","cleanup-refusal":"cleanup_failure"}
    require(observation["runs"]["success"]["classification"]=="pass" and
        observation["runs"]["success"]["return_code"]==0 and observation["runs"]["success"]["reaped"] and
        all(item["classification"]==item["expected"]==outcomes[name] for name,item in observation["controls"].items()),
        "evidence_native_outcomes")
    expected = {"wrong-semantic":"semantic","wrong-pixel":"capture_pixel","no-input":"semantic",
        "missing-frame":"raw_frame","malformed-frame":"frame_geometry","missing-capture":"capture_missing"}
    negative = observation["controls"]["native-failures"]["record"]["negative_controls"]
    require(len(negative)==6 and {r["control"]:r["detail"] for r in negative}==expected and
            all(r["observed_success"] is False for r in negative),"evidence_native_negatives")
    for item in (observation["runs"]["success"],observation["controls"]["native-failures"],observation["controls"]["guest-fault"]):
        record = item["record"]
        require(record["schema_version"]==3 and record["component"]=="appkit-background" and record["profile"]==4 and
                all(record[k]==0 for k in ("activation_requests","window_requests","key_requests","order_requests",
                    "responder_requests","policy_requests","active_notifications","key_notifications","main_notifications")) and
                record["safety"] and all(r["safe"] and r["policy"]==2 and not r["active"] and r["windows"]==0 and
                    not r["has_responder"] for r in record["safety"]),"evidence_native_safety")
    good = observation["runs"]["success"]["record"]
    require(good["status"]=="pass" and good["detail"]=="none" and good["lifecycle_pass"] and good["timer_callbacks"]>0 and
            len(good["observations"])==12,"evidence_native_pass")
    require(observation["controls"]["native-failures"]["record"]["status"]=="pass" and
        observation["controls"]["guest-fault"]["record"]["status"]=="fail" and
        observation["controls"]["guest-fault"]["record"]["detail"]=="guest_time_or_fault","evidence_native_fault")
    cells=[1,0,0,1,1,2,2,3,3,1,1,1]; masks=[0,1,1,1,1,5,5,13,13,0,0,0]
    counts=[0,1,1,1,1,2,2,3,3,0,0,0]; ids=[1,2,2,3,3,4,4,5,5,6,6,384]
    for k,r in enumerate(good["observations"]):
        require(r["profile"]==(3 if k==11 else 4) and r["tick"]==(393216 if k==11 else 2097152+min(k,9)*524288) and
            r["frame_id"]==ids[k] and r["cell"]==cells[k] and r["mask"]==masks[k] and r["count"]==counts[k] and
            r["won"]==(1 if k in (7,8) else 0) and r["raw_and_semantic_pass"] and r["capture_pass"] and r["shell_pass"] and
            r["literal_samples"]==16 and 0<r["capture_width"]<=1600 and 0<r["capture_height"]<=1120,"evidence_native_checkpoint")
    production = observation["production"]
    require(production["explicit_image_argument"] and production["background_close"] and production["profile"]==4 and
            production["return_code"]==0 and production["reaped"] and
            observation["controls"]["timeout"]["descendant_reaped"],"evidence_native_production")


def validate_capture_png(data, width, height):
    """Check native RGB/RGBA8 PNGs without allocating a decoded image."""
    error = "evidence_capture_png"
    require(8 <= len(data) <= 2*1024*1024 and data[:8] == b"\x89PNG\r\n\x1a\n", error)
    require(type(width) is int and type(height) is int and 0 < width <= 1600 and 0 < height <= 1120,
            "evidence_capture_dimensions")
    view = memoryview(data)
    position = 8
    seen_header = seen_data = ended_data = seen_palette = False
    decoder = zlib.decompressobj()
    decoded = expected = stride = 0
    while position < len(data):
        require(position+12 <= len(data), error)
        length, kind = struct.unpack_from(">I4s", data, position)
        end = position+8+length
        require(end+4 <= len(data) and all(65 <= c <= 90 or 97 <= c <= 122 for c in kind) and
                65 <= kind[2] <= 90, error)
        require(zlib.crc32(view[position+4:end]) == struct.unpack_from(">I", data, end)[0], error)
        payload = view[position+8:end]
        require(seen_header or kind == b"IHDR", error)
        if kind == b"IHDR":
            require(not seen_header and length == 13, error)
            w, h, depth, color, compression, filtering, interlace = struct.unpack(">IIBBBBB", payload)
            require(0 < w <= 1600 and 0 < h <= 1120 and depth == 8 and color in (2,6) and
                    (compression,filtering,interlace) == (0,0,0), error)
            require((w,h) == (width,height), "evidence_capture_dimensions")
            stride = w*(4 if color == 6 else 3)+1
            expected = stride*h
            seen_header = True
        elif kind == b"IDAT":
            require(not ended_data, error)
            seen_data = True
            try:
                pending = payload
                while pending:
                    # At most 64 KiB of output at a time, including one overflow
                    # byte to reject bombs; never allocate the full bitmap.
                    block = decoder.decompress(pending, min(65536,expected-decoded+1))
                    require(decoded+len(block) <= expected and not decoder.unused_data, error)
                    require(all(block[i] <= 4 for i in range((-decoded)%stride,len(block),stride)), error)
                    decoded += len(block)
                    pending = decoder.unconsumed_tail
            except zlib.error:
                raise ValueError(error) from None
        else:
            ended_data = seen_data
            if kind == b"IEND":
                require(length == 0 and end+4 == len(data) and seen_data and decoder.eof and
                        decoded == expected, error)
                return
            if kind == b"PLTE":
                require(not seen_palette and not seen_data and 0 < length <= 768 and length%3 == 0, error)
                seen_palette = True
            else:
                require(kind[0] & 32, error)  # Unknown critical chunks are unsupported.
        position = end+4
    require(False, error)  # Missing IEND, even when the zlib stream is complete.


def validate_evidence(build, mode, component, owner=None, invocation=None):
    """Only this CTest parent's fresh setup and unchanged artifacts can pass."""
    owner = os.getppid() if owner is None else owner
    marker = decode(bounded_read(build/"installed-run.json",4096))
    report = decode(bounded_read(build/"installed-consumer.json",128*1024))
    require(report["schema_version"]==2 and report["component"]=="installed-route-evidence" and
            mode in ("native","sanitize"),"evidence_schema")
    require(marker["owner_pid"] == owner and report["owner_pid"] == owner and
            marker["run_id"] == report["run_id"] and marker["mode"] == report["mode"] == mode and
            re.fullmatch(r"[0-9a-f]{32}",report["run_id"]) is not None and
            marker["invocation_id"] == report["invocation_id"] and report["status"] == "pass", "evidence_invocation")
    if invocation is not None:
        require(marker["invocation_id"] == report["invocation_id"] == invocation,"evidence_invocation")
    require(report["sources"] == source_identities(build), "evidence_sources")
    for name in ("src/smpc.c", "src/smpc.h", "src/cd.c", "src/cd.h", "src/scu.c", "src/scu.h"):
        require(name in report["sources"], "evidence_source_presence")
    require(report["identities"]["archive"]==report["sources"]["build/libvirtuasaturn.a"] and
        report["identities"]["header"]==report["sources"]["include/virtuasaturn/core.h"],"evidence_package_identity")
    require(set(report["copied_inputs"]) == set(COPY_MANIFEST.values()),"evidence_copy_closure")
    for origin, destination in COPY_MANIFEST.items():
        source="build/"+GENERATED[origin] if origin in GENERATED else origin
        identity=report["copied_inputs"][destination]
        require(identity["sha256"] == report["sources"][source] and
                0 <= identity["bytes"] <= FILE_CAP and identity["bytes"]==len(read_regular(copy_origins(build)[origin])),"evidence_copy_identity")
    require(sum(i["bytes"] for i in report["copied_inputs"].values()) <= TOTAL_CAP,"evidence_copy_bounds")
    contract = report["build_contract"]
    require(contract["consumer_configuration"] == "Release" and contract["ndebug"] is True and
            contract["consumer_instrumented"] == contract["core_instrumented"] == (mode=="sanitize"),
            "evidence_instrumentation")
    require(report["fixture_admissions"]==fixture_admissions(build),"evidence_admissions")
    require(report["copy_bounds"]==dict(per_file=FILE_CAP,aggregate=TOTAL_CAP,
        actual=sum(i["bytes"] for i in report["copied_inputs"].values())),"evidence_copy_limits")
    expected_targets = {"installed-consumer","installed_graphics_consumer","installed_audio_consumer","original_game_contract"}
    if sys.platform == "darwin":
        expected_targets.update(("virtuasaturn-appkit","appkit_background_smoke"))
    require(set(contract["executable_targets"]) == expected_targets, "evidence_targets")
    expected_sources={"consumer.c","graphics_consumer.c","audio_consumer.c","tests/original_game_contract.c"}
    if sys.platform=="darwin":
        expected_sources.update(("src/host/macos/appkit_host.m","src/host/macos/main.m","tests/appkit_background_smoke.m"))
    require(len(contract["executable_targets"])==len(expected_targets) and
        len(contract["compile_sources"])==len(expected_sources) and set(contract["compile_sources"])==expected_sources,
        "evidence_compile_sources")
    require(report["generator"]=="Unix Makefiles" and all(report["isolation"].get(k) is True for k in
        ("outside_roots","old_prefix_absent","installed_archive","installed_header","build_inputs_checked",
         "runtime_cwd_outside_roots","sanitizer_interface_checked")),"evidence_isolation")
    require(report["tools"]==build_tools(build),"evidence_tools")
    require(marker["build_contract_sha256"]==hashlib.sha256(json.dumps(contract,sort_keys=True).encode()).hexdigest(),
        "evidence_build_contract")
    require(all(re.fullmatch(r"[0-9a-f]{64}",contract[k]) for k in
        ("compile_commands_sha256","link_commands_sha256","core_flags_sha256")),"evidence_build_digests")
    core_flags=read_regular(build/"CMakeFiles/virtuasaturn.dir/flags.make")
    require(contract["core_flags_sha256"]==hashlib.sha256(core_flags).hexdigest() and
        (b"-fsanitize=address,undefined" in core_flags)==(mode=="sanitize"),"evidence_core_flags")
    require(set(report["artifacts"]) == expected_targets | {"archive","header"} | PACKAGE_METADATA,
            "evidence_artifacts")
    require({p.name for p in (build/"installed-artifacts").iterdir()}==set(report["artifacts"]),"evidence_artifact_closure")
    for name, identity in report["artifacts"].items():
        path = "installed-artifacts/"+name
        require(identity["artifact"] == path, "evidence_artifact_path")
        if name in PACKAGE_METADATA:
            installed_name=identity["installed_name"]
            require(installed_name == {"package_config":"VirtuaSaturnConfig.cmake",
                    "package_targets":"VirtuaSaturnTargets.cmake"}.get(name) or
                    name == "package_targets_configuration" and
                    re.fullmatch(r"VirtuaSaturnTargets-[a-z0-9_]+\.cmake",installed_name) is not None,
                    "evidence_metadata_name")
        data = read_regular(build/path,FILE_CAP if name in PACKAGE_METADATA else 32*1024*1024)
        require(len(data) == identity["bytes"] and hashlib.sha256(data).hexdigest() == identity["sha256"] and
                identity["sha256"] == report["identities"][name], "evidence_artifact_digest")
    components = {"original_game":"original-game-evidence.json"}
    if sys.platform == "darwin":
        components["appkit_background"] = "appkit-evidence.json"
    require(component in components or component in ("graphics_public","audio","all"), "evidence_component")
    validate_graphics(report["graphics_public"],dict(runner_sha256=report["identities"]["installed_graphics_consumer"],
        diagnostic_sha256=report["copied_inputs"]["resources/vdp1-diagnostic.bin"]["sha256"],
        game_sha256=report["copied_inputs"]["resources/original-four-cell-graphics.bin"]["sha256"]))
    validate_audio(report["audio_public"],dict(runner_sha256=report["identities"]["installed_audio_consumer"],
        image_sha256=report["copied_inputs"]["resources/audio-four-cell-game.bin"]["sha256"]))
    for name, artifact in components.items():
        reference = report[name]
        require(reference["artifact"] == artifact and reference["run_id"] == marker["run_id"] and
                reference["mode"] == mode, "evidence_reference")
        data = bounded_read(build/artifact,512*1024)
        require(hashlib.sha256(data).hexdigest() == reference["sha256"], "evidence_report_digest")
        observation = decode(data)
        require(observation["status"] == "pass" and observation["component"] ==
                ("original-game-evidence" if name == "original_game" else "appkit-evidence"),
                "evidence_observation")
        image_name="original-game" if name=="original_game" else "original-four-cell-graphics"
        require(observation["identities"] == reference["identities"] and
                observation["identities"]["runner_sha256"] == report["identities"][
                    "original_game_contract" if name == "original_game" else "appkit_background_smoke"] and
                observation["identities"]["image_sha256"] == report["copied_inputs"]["resources/"+image_name+".bin"]["sha256"] and
                observation["identities"]["manifest_sha256"] == report["copied_inputs"]["tests/fixtures/"+image_name+"/manifest.json"]["sha256"],
                "evidence_observation_identity")
        if name == "original_game":
            record=observation["runs"][0]["record"]
            require(observation["schema_version"]==1 and len(observation["runs"]) == 1 and
                    observation["runs"][0]["classification"] == "pass" and
                    record["schema_version"]==1 and record["component"]=="original-game" and
                    record["status"]=="pass" and record["profile"]==3 and record["split_invariance"] and
                    record["completed_checkpoints"] == 49 and len(record["observations"])==50 and
                    all(r["semantic_pass"] and r["pixel_pass"] and r["split_pass"] and
                        r["tick"]==393216+k*32768 and r["frame"]==dict(width=320,height=224,stride=640,id=r["tick"]//1024)
                        for k,r in enumerate(record["observations"])),
                    "evidence_public_pass")
            outcomes=dict(zip(("wrong-semantic","wrong-pixel","no-input","missing-frame","truncated-frame","malformed-frame",
                "unsupported-profile","guest-fault","launch","timeout","crash","cleanup-refusal"),
                ("initial_semantics","initial_pixels","game_semantics","frame_unavailable","frame_capacity","frame_geometry",
                "load","guest_fault","harness_failure","timeout","crash","cleanup_failure")))
            require(set(observation["controls"])==set(outcomes) and all(
                r["classification"]==r["expected"]==outcomes[k] for k,r in observation["controls"].items()),"evidence_public_controls")
        else:
            require(observation["identities"]["app_sha256"] == report["identities"]["virtuasaturn-appkit"] and
                observation["identities"]["legacy_image_sha256"]==report["copied_inputs"]["resources/original-game.bin"]["sha256"] and
                observation["identities"]["legacy_manifest_sha256"]==report["copied_inputs"]["tests/fixtures/original-game/manifest.json"]["sha256"],"evidence_native_identity")
            validate_native(observation)
            checkpoints = dict(zip((state+".png" for state in ("initial","win","replay","fault","legacy-initial")),
                                   (0,7,9,10,11)))
            expected = set(checkpoints)
            require(set(observation["captures"]) == expected and
                {p.name for p in (build/"appkit-captures").iterdir()}==expected,"evidence_capture_set")
            for capture, identity in observation["captures"].items():
                data = read_regular(build/"appkit-captures"/capture,2*1024*1024)
                require(len(data) == identity["bytes"] and hashlib.sha256(data).hexdigest() == identity["sha256"],
                        "evidence_capture_digest")
                bitmap = observation["runs"]["success"]["record"]["observations"][checkpoints[capture]]
                validate_capture_png(data,bitmap["capture_width"],bitmap["capture_height"])
        require(all(item["classification"] == item["expected"] and item["reaped"] or
                    item["classification"] in ("harness_failure","cleanup_failure") and
                    item["classification"] == item["expected"]
                    for item in observation["controls"].values()), "evidence_controls")
    return report


def validate_audio_digest(build, report):
    """The installed PCM digest equals Phase 17's audio-digest.json and the pinned literal (correction 6).
    The digest file comes from original_audio_game_contract (CTest DEPENDS); absent or unreadable fails closed."""
    try:
        digest = decode(bounded_read(build/"evidence/audio-four-cell-game/main/audio-digest.json",65536))
    except (OSError, ValueError):
        raise ValueError("audio_digest_tie") from None
    pcm = report["audio_public"]["pcm_sha256"]
    require(digest.get("pcm_sha256")==pcm==PHASE17_PCM_SHA256 and
            digest.get("image_sha256")==report["copied_inputs"]["resources/audio-four-cell-game.bin"]["sha256"],
            "audio_digest_tie")
    return digest


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def within(path, root):
    return path.resolve().is_relative_to(root.resolve())

def process_record(p, elapsed):
    return dict(return_code=p["return_code"], timed_out=p["timed_out"],
                error=p["error"], reaped=p["reaped"], elapsed_seconds=round(elapsed,6),
                **{s:dict(excerpt=excerpt(p[s]), bytes=len(p[s]),
                          sha256=hashlib.sha256(p[s]).hexdigest(),
                          truncated=p[s+"_truncated"]) for s in ("stdout","stderr")})

def healthy(p):
    return not p["error"] and not p["timed_out"] and p["reaped"]


def build_tools(build):
    files=list((build/"CMakeFiles").glob("*/CMakeCCompiler.cmake"))
    require(len(files)==1,"compiler_metadata")
    text=read_regular(files[0]).decode()
    result={"python":sys.version.split()[0]}
    for field,label in (("CMAKE_C_COMPILER_ID","compiler"),("CMAKE_C_COMPILER_VERSION","compiler_version")):
        match=re.search(r'set\('+field+r' "([A-Za-z0-9_.+-]+)"\)',text)
        require(match is not None,"compiler_identity")
        result[label]=match.group(1)
    cache=read_regular(build/"CMakeCache.txt").decode()
    parts=[]
    for component in ("MAJOR","MINOR","PATCH"):
        match=re.search(r"^CMAKE_CACHE_"+component+r"_VERSION:INTERNAL=([0-9]+)$",cache,re.MULTILINE)
        require(match is not None,"cmake_identity")
        parts.append(match.group(1))
    result["cmake"]=".".join(parts)
    return result

def route_selection(platform_name, native, no_native=False):
    """The run path builds and launches the copied AppKit wrapper on macOS, so it needs an explicit
    request (D-17): without --native or --no-native it refuses before it writes or starts anything.
    Returns the single native predicate for the run path: macOS and --native."""
    require(not (native and no_native), "route_flags_conflict")
    if platform_name == "darwin" and not native and not no_native:
        raise ValueError("native_flag_required")
    return platform_name == "darwin" and native


# What the no-native record lists as not run (D-14); canonical is always false for it.
NO_NATIVE_NOT_RUN = ("appkit_copy_controls", "virtuasaturn-appkit", "appkit_background_smoke",
                     "appkit_background_observation")


def route_outputs(no_native, sanitize):
    """The mode and the output names of one route. The no-native names share nothing with the canonical
    route, so a headless run can neither overwrite nor remove canonical evidence (D-14)."""
    if no_native:
        return dict(mode="headless-sanitize" if sanitize else "headless", canonical=False,
                    report="installed-headless.json", marker="installed-headless-run.json",
                    observation="original-game-headless-evidence.json", artifacts="installed-headless-artifacts",
                    unlink=("installed-headless.json", "original-game-headless-evidence.json"))
    return dict(mode="sanitize" if sanitize else "native", canonical=True,
                report="installed-consumer.json", marker="installed-run.json",
                observation="original-game-evidence.json", artifacts="installed-artifacts",
                unlink=("installed-consumer.json", "original-game-evidence.json", "appkit-evidence.json"))


def require_appkit_off(cache_text, platform_name):
    """A macOS build tree whose cache is not exactly AppKit OFF is refused before the first write."""
    if platform_name != "darwin":
        return
    require(isinstance(cache_text, str) and
            re.findall(r"^VS_ENABLE_APPKIT:[A-Z]+=.*$", cache_text, re.M) == ["VS_ENABLE_APPKIT:BOOL=OFF"],
            "no_native_requires_appkit_off")


def require_no_native_products(compile_commands, link_texts):
    """Fail closed when any compile entry is Objective-C or any link line names AppKit or AVFAudio.
    An empty set observed nothing and fails too."""
    require(isinstance(compile_commands, list) and compile_commands and
            isinstance(link_texts, list) and link_texts, "no_native_product")
    for entry in compile_commands:
        require(isinstance(entry, dict) and isinstance(entry.get("file"), str) and
                isinstance(entry.get("command"), str), "no_native_product")
        require(Path(entry["file"]).suffix.lower() not in (".m", ".mm") and
                re.search(r"(^|\s)-x\s*objective-c|-fobjc-", entry["command"]) is None, "no_native_product")
    for text in link_texts:
        require(isinstance(text, str) and re.search(r"appkit|avfaudio", text, re.I) is None, "no_native_product")


def configure_arguments(source, dest, prefix, sanitize, native):
    """The one configure command line of the copied project. Only the native route passes the AppKit
    option ON, so every probe and the restored-package build inherit the choice (D-17)."""
    return ["cmake","-G","Unix Makefiles","-S",str(source),"-B",str(dest),
            "-DCMAKE_BUILD_TYPE=Release","-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
            "-DVS_CONSUMER_SANITIZERS="+("ON" if sanitize else "OFF"),
            "-DVS_CONSUMER_APPKIT="+("ON" if native else "OFF"),
            "-DVS_RELOCATED_PREFIX="+str(prefix),
            "-DVirtuaSaturn_DIR="+str(prefix/"lib/cmake/VirtuaSaturn"),
            "-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF",
            "-DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF"]


def main():
    parser=argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument("--build-dir",type=Path,required=True)
    parser.add_argument("--consumer-source",type=Path)
    parser.add_argument("--fixture",type=Path)
    parser.add_argument("--original-image",type=Path)
    parser.add_argument("--original-manifest",type=Path)
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--native",action="store_true")
    parser.add_argument("--no-native",action="store_true")
    parser.add_argument("--inventory-only",action="store_true")
    parser.add_argument("--graphics-public-only",action="store_true")
    parser.add_argument("--audio-public-only",action="store_true")
    parser.add_argument("--validate",choices=("original_game","graphics_public","appkit_background","audio","all"))
    args=parser.parse_args()
    build=args.build_dir.resolve()
    outputs=route_outputs(args.no_native,args.sanitize)
    mode=outputs["mode"]
    if args.inventory_only or args.graphics_public_only or args.audio_public_only:
        try:
            if args.inventory_only:
                result = inventory_report(build)
                print(json.dumps(result,sort_keys=True))
                return 0 if result["status"]=="pass" else 1
            elif args.graphics_public_only:
                result = graphics_public(build/"installed_graphics_consumer",
                    build/GENERATED["diagnostic_image"],build/GENERATED["graphics_image"])
            else:
                result = audio_public(build/"installed_audio_consumer",build/AUDIO_IMAGE)
            print(json.dumps(result,sort_keys=True))
            return 0
        except Exception as error:
            print(json.dumps(dict(status="fail", failure=str(error) if type(error) is ValueError else
                ("audio_harness" if args.audio_public_only else "graphics_harness"))))
            return 1
    if args.validate:
        try:
            report = validate_evidence(build,mode,args.validate)
            if args.validate == "audio":
                validate_audio_digest(build,report)
            print("installed "+args.validate+": pass")
            return 0
        except Exception:
            print("installed evidence validation: fail")
            return 1
    try:
        native=route_selection(sys.platform,args.native,args.no_native)
        if args.no_native:
            require_appkit_off(read_regular(build/"CMakeCache.txt",1<<20).decode(),sys.platform)
    except ValueError as error:
        print(json.dumps(dict(status="fail",failure=str(error) if str(error).replace("_","").isalnum() else "harness_exception")))
        return 2
    start=time.monotonic()
    report=dict(schema_version=2, component="installed-route-evidence", mode=mode, run_id=uuid.uuid4().hex,owner_pid=os.getppid(),
                invocation_id=os.environ.get("VS_CHECK_RUN_ID"),
                status="fail", stages={}, identities={}, isolation={})
    if args.no_native:
        report.update(canonical=False,not_run=list(NO_NATIVE_NOT_RUN))
    for name in outputs["unlink"]:
        (build/name).unlink(missing_ok=True)
    (build/outputs["marker"]).write_text(json.dumps({k:report[k] for k in ("mode","run_id","owner_pid","invocation_id")}))
    def require(ok, code):
        if not ok:
            raise ValueError(code)
    def run(label, command, success=True, deadline=10):
        remaining=40-(time.monotonic()-start)
        require(remaining>0,"overall_deadline")
        then=time.monotonic()
        p=collect(command,deadline=min(deadline,remaining))
        report["stages"][label]=process_record(p,time.monotonic()-then)
        require(healthy(p),label+"_collection")
        if success:
            require(p["return_code"]==0,label+"_failed")
        return p
    try:
        require(all((args.consumer_source,args.fixture,args.original_image,args.original_manifest)),"input_arguments")
        report["tools"] = build_tools(build)
        report["fixture_admissions"] = fixture_admissions(build)
        profile6_public=None
        profile6_interrupt=None
        with tempfile.TemporaryDirectory(prefix="vs-installed-") as tmp:
            home=Path(tmp).resolve()
            require(not within(home,ROOT) and not within(home,build),"temporary_root")
            old=home/"old-prefix"; prefix=home/"relocated-prefix"
            source=home/"consumer-src"; target=home/"consumer-build"
            source.mkdir()
            origins=copy_origins(build)
            origins.update(original_image=args.original_image, video_image=args.fixture)
            origins["tests/installed/consumer.c"]=args.consumer_source/"consumer.c"
            origins["tests/installed/CMakeLists.txt"]=args.consumer_source/"CMakeLists.txt"
            origins["tests/fixtures/original-game/manifest.json"]=args.original_manifest
            report["copied_inputs"]=admit_copy(
                [(dest,origins[name]) for name,dest in COPY_MANIFEST.items()],source)
            require(report["copied_inputs"]==inventory(build),"copy_source_identity")
            report["copy_bounds"]=dict(per_file=FILE_CAP, aggregate=TOTAL_CAP,
                                       actual=sum(i["bytes"] for i in report["copied_inputs"].values()))
            fixture=source/"resources/vdp2-frame.bin"
            fixture_bytes=read_regular(fixture)
            require(len(fixture_bytes)==308 and hashlib.sha256(fixture_bytes).hexdigest()==
                    "4be6123e77e1be957a0d383820275c948fe3f74b4f4eb84471a171f7218c7719","fixture_identity")
            run("install",["cmake","--install",str(build),"--prefix",str(old)])
            then=time.monotonic()
            old.rename(prefix)
            require(not old.exists(),"old_prefix_present")
            report["relocation_seconds"]=round(time.monotonic()-then,6)
            package_dir=prefix/"lib/cmake/VirtuaSaturn"
            configurations=list(package_dir.glob("VirtuaSaturnTargets-*.cmake"))
            require(len(configurations)==1,"package_metadata_closure")
            metadata={"package_config":package_dir/"VirtuaSaturnConfig.cmake",
                      "package_targets":package_dir/"VirtuaSaturnTargets.cmake",
                      "package_targets_configuration":configurations[0]}
            metadata_bytes={name:read_regular(path) for name,path in metadata.items()}
            def configure(label, dest):
                return run(label,configure_arguments(source,dest,prefix,args.sanitize,native),success=False)
            copy_controls={}
            if native:
                for name in ("src/host/macos/appkit_host.h","src/host/macos/appkit_host.m",
                             "tests/appkit_background_smoke.m"):
                    artifact=source/name
                    hidden=artifact.with_suffix(artifact.suffix+".hidden")
                    artifact.rename(hidden)
                    try:
                        dest=home/("missing-copy-"+Path(name).name)
                        label="missing_copy_"+Path(name).name.replace(".","_")
                        p=configure(label+"_configure",dest)
                        if p["return_code"]==0:
                            p=run(label+"_build",
                                  ["cmake","--build",str(dest),"--target","appkit_background_smoke"],success=False)
                        require(p["return_code"] is not None and p["return_code"]>0 and
                                Path(name).name.encode() in p["stdout"]+p["stderr"],"missing_copy_source_control")
                        copy_controls[name]=True
                    finally:
                        hidden.rename(artifact)
            for name in ("graphics_consumer.c","audio_consumer.c",*(name for name in COPY_MANIFEST.values()
                         if name.startswith(("resources/","tests/fixtures/")))):
                artifact=source/name
                hidden=artifact.with_suffix(artifact.suffix+".hidden")
                artifact.rename(hidden)
                try:
                    try:
                        read_regular(artifact)
                    except ValueError:
                        copy_controls[name]=True
                    else:
                        raise ValueError("missing_copy_resource_control")
                finally:
                    hidden.rename(artifact)
                require(sha(artifact)==report["copied_inputs"][name]["sha256"],"copy_resource_recovery")
            p=configure("configure",target)
            require(p["return_code"]==0,"configure_failed")
            generator=re.search(r"^CMAKE_GENERATOR:INTERNAL=(.+)$",
                                (target/"CMakeCache.txt").read_text(),re.MULTILINE)
            require(generator is not None and generator.group(1)=="Unix Makefiles","generator_identity")
            report["generator"]=generator.group(1)
            # Resolve the installed package inputs from the configured target, hash them before
            # the build, then require the same bytes after it and at probe time.
            archive, includes, options=(target/"package-inputs.txt").read_text().splitlines()
            archive=Path(archive)
            header=Path(includes)/"virtuasaturn/core.h"
            require(within(archive,prefix) and archive.is_file(),"archive_path")
            require(within(header,prefix) and header.is_file(),"header_path")
            package_prebuild=dict(
                header_sha256=hashlib.sha256(read_regular(header)).hexdigest(),
                archive_sha256=hashlib.sha256(read_regular(archive,32*1024*1024)).hexdigest())
            def staged_identity():
                return (hashlib.sha256(read_regular(source/"consumer.c")).hexdigest()==
                        report["copied_inputs"]["consumer.c"]["sha256"] and
                        hashlib.sha256(read_regular(source/"CMakeLists.txt")).hexdigest()==
                        report["copied_inputs"]["CMakeLists.txt"]["sha256"])
            require(staged_identity(),"staged_input_identity")
            run("build",["cmake","--build",str(target)])
            require(staged_identity(),"staged_input_identity")
            require(dict(header_sha256=hashlib.sha256(read_regular(header)).hexdigest(),
                         archive_sha256=hashlib.sha256(
                             read_regular(archive,32*1024*1024)).hexdigest())==package_prebuild,
                    "package_stable")
            commands=json.loads((target/"compile_commands.json").read_text())
            expected={"consumer.c","graphics_consumer.c","audio_consumer.c","tests/original_game_contract.c"}
            executables=["installed-consumer","installed_graphics_consumer","installed_audio_consumer",
                         "original_game_contract"]
            if native:
                expected.update(("src/host/macos/appkit_host.m","src/host/macos/main.m",
                                 "tests/appkit_background_smoke.m"))
                executables.extend(("virtuasaturn-appkit","appkit_background_smoke"))
            require({str(Path(c["file"]).relative_to(source)) for c in commands}==expected and
                    len(commands)==len(expected),"compile_inputs")
            for c in commands:
                require("-DNDEBUG" in c["command"] and
                        ("-fsanitize=address,undefined" in c["command"])==args.sanitize and
                        (not args.sanitize or ("-fno-omit-frame-pointer" in c["command"] and
                                               "-fno-sanitize-recover=all" in c["command"])),
                        "consumer_compile_mode")
                arguments=shlex.split(c["command"])
                include_dirs=[]
                for index,argument in enumerate(arguments):
                    if argument in ("-I","-isystem","-iquote"):
                        include_dirs.append(Path(arguments[index+1]))
                    elif argument.startswith("-I"):
                        include_dirs.append(Path(argument[2:]))
                require(all(p.resolve() in (header.parent.parent,source/"src/host/macos")
                            for p in include_dirs),"consumer_include_closure")
                if c["file"].endswith(".m"):
                    require("-fobjc-arc" in arguments,"consumer_arc")
            link="\n".join((target/("CMakeFiles/"+name+".dir/link.txt")).read_text()
                            for name in executables)
            inputs=json.dumps(commands)+link+(target/"package-inputs.txt").read_text()
            require(all(str(p) not in inputs for p in (ROOT,build,old)),"forbidden_input_path")
            require(str(archive) in link and str(header.parent.parent) in inputs,"actual_installed_inputs")
            require(("-fsanitize=address,undefined" in options)==args.sanitize,"sanitizer_interface")
            require(("-fsanitize=address,undefined" in link)==args.sanitize,"sanitizer_link")
            for name in executables:
                actual=(target/("CMakeFiles/"+name+".dir/link.txt")).read_text()
                require(str(archive) in actual and
                        ("-fsanitize=address,undefined" in actual)==args.sanitize,"target_link_inputs")
                if name in ("virtuasaturn-appkit","appkit_background_smoke"):
                    require(("AppKit.framework" in actual or "-framework AppKit" in actual) and
                            ("AVFAudio.framework" in actual or "-framework AVFAudio" in actual),
                            "target_framework")
            if args.no_native:
                require_no_native_products(commands,
                    [path.read_text() for path in sorted(target.glob("CMakeFiles/*.dir/link.txt"))])
            core_flags=(build/"CMakeFiles/virtuasaturn.dir/flags.make").read_text()
            require(("-fsanitize=address,undefined" in core_flags)==args.sanitize,"core_instrumentation")
            symbols=run("archive_symbols",["nm","-u",str(archive)])
            require((b"__asan_" in symbols["stdout"])==args.sanitize and
                    (b"__ubsan_" in symbols["stdout"])==args.sanitize,"archive_instrumentation")
            report["build_contract"]=dict(consumer_configuration="Release", ndebug=True,
                consumer_instrumented=args.sanitize, core_instrumented=args.sanitize,
                compile_sources=sorted(expected), executable_targets=executables,
                compile_commands_sha256=sha(target/"compile_commands.json"),
                link_commands_sha256=hashlib.sha256(link.encode()).hexdigest(),
                core_flags_sha256=sha(build/"CMakeFiles/virtuasaturn.dir/flags.make"))
            report["isolation"]=dict(outside_roots=True,old_prefix_absent=True,
                installed_archive=True,installed_header=True,build_inputs_checked=True,
                runtime_cwd_outside_roots=True,sanitizer_interface_checked=True)
            report["identities"]={"archive":sha(archive),"header":sha(header),
                "video_fixture":sha(fixture),
                "consumer_source":sha(source/"consumer.c"),"consumer_cmake":sha(source/"CMakeLists.txt"),
                "consumer_executable":sha(target/"installed-consumer")}
            report["identities"].update({name:sha(target/name) for name in executables})
            report["identities"].update({name:hashlib.sha256(data).hexdigest()
                                         for name,data in metadata_bytes.items()})
            artifacts=build/outputs["artifacts"]
            artifacts.mkdir(exist_ok=True)
            # This owned output directory is closed. Remove only known outputs,
            # including the retired focus-only executable, before publishing anew.
            known=set(executables)|{"archive","header","appkit_host_integration"}|PACKAGE_METADATA
            require(all(p.name in known for p in artifacts.iterdir()),"artifact_output_closure")
            for path in artifacts.iterdir():
                read_regular(path,32*1024*1024)
                path.unlink()
            report["artifacts"]={}
            for name, origin in [(name,target/name) for name in executables]+[("archive",archive),("header",header)]:
                shutil.copyfile(origin,artifacts/name)
                report["artifacts"][name]=dict(artifact=outputs["artifacts"]+"/"+name,
                    bytes=(artifacts/name).stat().st_size,sha256=sha(artifacts/name))
            for name,data in metadata_bytes.items():
                (artifacts/name).unlink(missing_ok=True)
                publish_regular(artifacts,name,data)
                report["artifacts"][name]=dict(artifact=outputs["artifacts"]+"/"+name,
                    installed_name=metadata[name].name,
                    bytes=len(data),sha256=hashlib.sha256(data).hexdigest())
            image=source/"resources/original-game.bin"
            manifest=source/"tests/fixtures/original-game/manifest.json"
            report["graphics_public"] = graphics_public(target/"installed_graphics_consumer",
                source/"resources/vdp1-diagnostic.bin",source/"resources/original-four-cell-graphics.bin",run)
            # The same five audio children through the shared run(); outputs in an owned home directory.
            audio_scratch=home/"audio-out"
            audio_scratch.mkdir()
            report["audio_public"] = audio_public(target/"installed_audio_consumer",
                source/"resources/audio-four-cell-game.bin",run,scratch=audio_scratch)
            for label, wrapper, executable, output in (
                    ("original_game","original_game_record.py","original_game_contract",outputs["observation"]),
                    *(([("appkit_background","appkit_host_runner.py","appkit_background_smoke","appkit-evidence.json")])
                      if native else [])):
                argv=[sys.executable,str(source/"tests"/wrapper),"--runner",str(target/executable),
                      "--fixture",str(image),"--manifest",str(manifest),"--output",str(source/output)]
                if label=="appkit_background":
                    argv = [sys.executable,str(source/"tests"/wrapper),"--runner",str(target/executable),
                        "--fixture",str(source/"resources/original-four-cell-graphics.bin"),
                        "--manifest",str(source/"tests/fixtures/original-four-cell-graphics/manifest.json"),
                        "--legacy-fixture",str(image),"--legacy-manifest",str(manifest),
                        "--output",str(source/output),"--app",str(target/"virtuasaturn-appkit")]
                p=run(label,["cmake","-E","chdir",str(source)]+argv,deadline=15,success=False)
                observation=json.loads(bounded_read(source/output,512*1024))
                shutil.copyfile(source/output,build/output)
                if label=="appkit_background":
                    captures=build/"appkit-captures"
                    captures.mkdir(exist_ok=True)
                    known={state+".png" for state in ("initial","win","replay","fault","legacy-initial")}
                    known.update(f"{state}-{variant}.png" for state in ("play","win","large","fault") for variant in (0,1))
                    require(all(p.name in known for p in captures.iterdir()),"capture_output_closure")
                    for path in captures.iterdir():
                        read_regular(path,2*1024*1024)
                        path.unlink()
                    for name in observation.get("captures",{}):
                        shutil.copyfile(source/"appkit-captures"/name,captures/name)
                require(p["return_code"]==0 and observation["status"]=="pass",label+"_observation")
                report[label]=dict(artifact=output,sha256=sha(build/output),
                    run_id=report["run_id"],mode=mode,
                    elapsed_seconds=observation["elapsed_seconds"],identities=observation["identities"])
            command=["cmake","-E","chdir",str(home),str(target/"installed-consumer"),str(fixture)]
            p=run("execute",command)
            semantic=json.loads(p["stdout"])
            require(semantic.get("status")=="pass" and semantic.get("direct_ticks")==19,"semantic_result")
            report["semantic"]=semantic
            require(semantic.get("video") is True,"video_result")
            require(semantic.get("smpc") is True and semantic.get("smpc_press_release") is True,
                    "smpc_result")
            require(semantic.get("frame_id")==644 and semantic.get("video_attempts")==659456 and
                    semantic.get("video_chunk_invariance") is True and
                    semantic.get("video_refusals") is True,"video_contract")
            require(semantic.get("shared_ticks")==20 and semantic.get("shared_attempts")==27 and
                    semantic.get("scu_transfers")==1 and all(semantic.get(k) is True for k in
                    ("media","persistence_refusals","isolation","waiting")),"shared_result")
            if args.no_native:
                # The fixed profile-6 state guest, only on the headless route. The relocated package
                # is verified before launch; exit, stderr and the closed typed tuple are checked before
                # the record is staged.
                package=dict(header_sha256=report["identities"]["header"],
                             archive_sha256=report["identities"]["archive"])
                executable=target/"installed-consumer"
                executable_sha256=hashlib.sha256(
                    read_regular(executable,32*1024*1024)).hexdigest()
                require(executable_sha256==report["identities"]["installed-consumer"],
                        "profile6_public_executable")
                require(package==package_prebuild and
                        package["archive_sha256"]==hashlib.sha256(
                            read_regular(build/"libvirtuasaturn.a",32*1024*1024)).hexdigest() and
                        package["header_sha256"]==hashlib.sha256(
                            read_regular(ROOT/"include/virtuasaturn/core.h")).hexdigest(),
                        "profile6_public_package_identity")
                p=run("profile6_state",command[:-1]+["--profile6-state"])
                require(p["stderr"]==b"" and p["stdout"].count(b"\n")==1 and
                        p["stdout"].endswith(b"\n"),"profile6_public_record_line")
                profile6_public=validate_profile6_public(decode(p["stdout"]),package)
                require(profile6_public is not None and
                        hashlib.sha256(read_regular(executable,32*1024*1024)).hexdigest()==
                        executable_sha256 and
                        hashlib.sha256(read_regular(build/outputs["artifacts"]/"installed-consumer",
                                                    32*1024*1024)).hexdigest()==executable_sha256,
                        "profile6_public_executable")
                # The interrupt-path observation reuses the same verified package identities;
                # the header/archive change from API-01 is re-recorded here by the harness.
                p=run("profile6_interrupt_state",command[:-1]+["--profile6-interrupt-state"])
                require(p["stderr"]==b"" and p["stdout"].count(b"\n")==1 and
                        p["stdout"].endswith(b"\n"),"profile6_interrupt_record_line")
                profile6_interrupt=validate_profile6_interrupt_state(decode(p["stdout"]),package)
                require(profile6_interrupt is not None and
                        hashlib.sha256(read_regular(executable,32*1024*1024)).hexdigest()==
                        executable_sha256 and
                        hashlib.sha256(read_regular(build/outputs["artifacts"]/"installed-consumer",
                                                    32*1024*1024)).hexdigest()==executable_sha256,
                        "profile6_interrupt_executable")
            p=run("wrong_expectation",command+["--wrong-expectation"],success=False)
            require(p["return_code"]==1 and json.loads(p["stdout"])==
                    dict(status="video_expectation_mismatch"),"wrong_video_expectation_control")
            p=run("wrong_diagnostic_expectation",command+["--wrong-diagnostic-expectation"],success=False)
            require(p["return_code"]==1 and json.loads(p["stdout"])==
                    dict(status="guest_expectation_mismatch",direct_ticks=19),"wrong_expectation_control")
            for flag in ("--wrong-smpc-report","--wrong-smpc-pixel","--no-smpc-input"):
                p=run(flag[2:].replace("-","_"),command+[flag],success=False)
                require(p["return_code"]==1 and json.loads(p["stdout"])==
                        dict(status="smpc_expectation_mismatch"),"smpc_negative_control")
            fixture_controls={}
            for name, data in (("missing",None),("truncated",fixture_bytes[:-1]),
                               ("oversized",bytes(65537)),("malformed",bytes(308))):
                invalid=home/(name+".bin")
                if data is not None:
                    invalid.write_bytes(data)
                p=run("fixture_"+name,command[:-1]+[str(invalid)],success=False)
                require(p["return_code"]==2 and json.loads(p["stdout"])==
                        dict(status="fixture_input_failure"),"fixture_"+name+"_control")
                fixture_controls[name]=True
            controls={}
            config=prefix/"lib/cmake/VirtuaSaturn/VirtuaSaturnConfig.cmake"
            for name, artifact in (("config",config),("archive",archive),("header",header)):
                hidden=artifact.with_name(artifact.name+".hidden")
                artifact.rename(hidden)
                try:
                    dest=home/("missing-"+name)
                    p=configure("missing_"+name+"_configure",dest)
                    if name=="header" and p["return_code"]==0:
                        for consumer in executables:
                            p=run("missing_header_"+consumer,["cmake","--build",str(dest),"--target",consumer],success=False)
                            require(p["return_code"] is not None and p["return_code"]>0 and
                                    b"virtuasaturn/core.h" in p["stdout"]+p["stderr"],"missing_header_target_control")
                    require(p["return_code"] is not None and p["return_code"]>0,"missing_"+name+"_control")
                    # Identify intended CMake/compiler failure without publishing raw diagnostics.
                    data=p["stdout"]+p["stderr"]
                    needle={"config":b"VirtuaSaturn", "archive":archive.name.encode(),
                            "header":b"virtuasaturn/core.h"}[name]
                    require(needle in data,"missing_"+name+"_failure_class")
                    controls[name]=True
                finally:
                    hidden.rename(artifact)
                recovery=run("restored_"+name,command)
                require(json.loads(recovery["stdout"])==semantic,"restoration_semantics")
            p=configure("restored_package_configure",dest)
            require(p["return_code"]==0,"restored_package_configure")
            run("restored_package_build",["cmake","--build",str(dest)])
            private=run("private_output",[sys.executable,"-c","import sys; print(sys.argv[1])",str(home)])
            require(str(home).encode() in private["stdout"] and
                    str(home) not in json.dumps(report),"private_output_omission")
            failed=run("failed_child",[sys.executable,"-c","raise SystemExit(7)"],success=False)
            require(failed["return_code"]==7,"failed_child_control")
            then=time.monotonic()
            missing=collect([str(home/"no-executable")],deadline=1)
            report["stages"]["missing_child"]=process_record(missing,time.monotonic()-then)
            require(not healthy(missing) and missing["return_code"] is None,"missing_child_control")
            report["controls"]=dict(missing_artifacts=controls,wrong_expectation=True,
                                    missing_copied_inputs=copy_controls,
                                    wrong_diagnostic_expectation=True,fixture_inputs=fixture_controls,
                                    private_output_omitted=True,failed_child=True,missing_child=True)
            report["sources"]=source_identities(build)
            # The copied inputs and the retained artifacts must still be the bytes this run
            # measured; re-read them at publication like the canonical validator does.
            for origin,destination in COPY_MANIFEST.items():
                source="build/"+GENERATED[origin] if origin in GENERATED else origin
                require(report["copied_inputs"][destination]["sha256"]==report["sources"][source],
                        "evidence_copy_identity")
            if profile6_public is not None:
                # The observation is published only after the same verified package identities the
                # canonical route compares, so a stale or mispackaged install cannot pass.
                require(profile6_public["identities"]["archive_sha256"]==
                        report["sources"]["build/libvirtuasaturn.a"] and
                        profile6_public["identities"]["header_sha256"]==
                        report["sources"]["include/virtuasaturn/core.h"] and
                        hashlib.sha256(read_regular(build/outputs["artifacts"]/"archive",
                                                    32*1024*1024)).hexdigest()==
                        profile6_public["identities"]["archive_sha256"] and
                        hashlib.sha256(read_regular(build/outputs["artifacts"]/"header")).hexdigest()==
                        profile6_public["identities"]["header_sha256"] and
                        hashlib.sha256(read_regular(build/outputs["artifacts"]/"installed-consumer",
                                                    32*1024*1024)).hexdigest()==
                        report["identities"]["installed-consumer"],
                        "profile6_public_package_identity")
            if profile6_interrupt is not None:
                # The interrupt record is published under the same staged-publication identity
                # checks; its header/archive hashes are the harness-computed package values.
                require(profile6_interrupt["identities"]["archive_sha256"]==
                        report["sources"]["build/libvirtuasaturn.a"] and
                        profile6_interrupt["identities"]["header_sha256"]==
                        report["sources"]["include/virtuasaturn/core.h"] and
                        hashlib.sha256(read_regular(build/outputs["artifacts"]/"archive",
                                                    32*1024*1024)).hexdigest()==
                        profile6_interrupt["identities"]["archive_sha256"] and
                        hashlib.sha256(read_regular(build/outputs["artifacts"]/"header")).hexdigest()==
                        profile6_interrupt["identities"]["header_sha256"],
                        "profile6_interrupt_package_identity")
            if args.no_native:
                require(profile6_public is not None,"profile6_public_missing")
                require(profile6_interrupt is not None,"profile6_interrupt_missing")
            require(time.monotonic()-start<=40,"overall_deadline")
            if profile6_public is not None:
                report["profile6_public"]=profile6_public
            if profile6_interrupt is not None:
                report["profile6_interrupt_state"]=profile6_interrupt
            report["status"]="pass"
    except Exception as error:
        # Only our fixed error labels are publishable; never serialize exception text.
        report["status"]="fail"
        report.pop("profile6_public",None)
        report.pop("profile6_interrupt_state",None)
        report["failure"]=str(error) if type(error) is ValueError and str(error).replace("_","").isalnum() else "harness_exception"
    report["elapsed_seconds"]=round(time.monotonic()-start,6)
    report["costs"]=dict(total_wall_seconds=report["elapsed_seconds"],
        stages_seconds={k:v["elapsed_seconds"] for k,v in report["stages"].items()},
        relocation_seconds=report.get("relocation_seconds",0),
        counts=dict(installs=int("install" in report["stages"]),relocations=int("relocation_seconds" in report),
            primary_external_configures=int("configure" in report["stages"]),
            primary_external_builds=int("build" in report["stages"]),
            all_configure_probes=sum(k.endswith("configure") or k=="configure" for k in report["stages"]),
            all_build_probes=sum(k.endswith("build") or k=="build" for k in report["stages"]),
            graphics_consumers=sum(k.startswith("graphics_") for k in report["stages"]),
            audio_consumers=sum(k.startswith("audio_") for k in report["stages"]),
            legacy_wrappers=int("original_game" in report["stages"]),
            native_wrappers=int("appkit_background" in report["stages"])),
        graphics_nested_seconds={k:v["timing_seconds"] for k,v in report.get("graphics_public",{}).get("runs",{}).items()},
        nesting="wrapper child times are contained in wrapper stages; stages are contained in total wall time")
    marker={k:report[k] for k in ("mode","run_id","owner_pid","invocation_id")}
    if "build_contract" in report:
        marker["build_contract_sha256"]=hashlib.sha256(json.dumps(report["build_contract"],sort_keys=True).encode()).hexdigest()
    (build/outputs["marker"]).write_text(json.dumps(marker))
    (build/outputs["report"]).write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report))
    return 0 if report["status"]=="pass" else 1

if __name__=="__main__":
    sys.exit(main())
