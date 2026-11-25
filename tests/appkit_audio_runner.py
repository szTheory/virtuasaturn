#!/usr/bin/env python3
"""Background-only AppKit offline-render host evidence (Phase 18 D-02, D-03, D-07, D-14).

Launches tests/appkit_audio_smoke.m twice: `--control probe` (manual-rendering
facts, no host) and `--control main` (the fork image on the Phase 17 schedule
through the production host). Probe facts that only gate the engine path are
hard gates; its leading offset, int16 round-trip error, thread split and wall
are recorded observations that bound the main comparison (18-RESEARCH.md C).
"""
import argparse
import copy
import hashlib
import json
import re
import sys
import time
from pathlib import Path

sys.dont_write_bytecode = True
from interaction_record import bounded_read, collect, excerpt, strict_json  # noqa: E402

# Phase 17 expectations for this schedule (build/<tree>/evidence/audio-four-cell-game/main/audio-digest.json).
PCM_SHA256 = "12e55fe492e8a78ce177ffbfb066e1b236d984f7e1703a77a8760199348c997b"
EXPECTED = dict(frames=10240, nonzero_frames=544, peak=16256, pcm_sha256=PCM_SHA256)
# Label index 5 (D-05): profiles 3/4 keep their bytes; profile 5 offline (18-RESEARCH.md B2).
SILENT_TEXT = "Silent, direct-loaded guest; firmware and CD boot are outside this route."
OFFLINE_TEXT = ("Direct-loaded guest with synthetic-timing audio, rendered offline; no speaker output. "
                "Firmware and CD boot are outside this route.")
PROBE_FRAMES = 32768
OFFSET_LIMIT = 16
PROHIBITED = 2
SAFETY_COUNTERS = ("activation_requests", "window_requests", "key_requests", "order_requests",
                   "responder_requests", "policy_requests", "active_notifications", "key_notifications",
                   "main_notifications")
SOURCE_LIMIT = 262144
CODES = ("audio_counter_identity", "audio_digest_mismatch", "audio_engine_inexact", "background_safety",
         "audio_scope_text")


def require(condition, code):
    if not condition:
        raise ValueError(code)


def is_int(value):
    return type(value) is int


# ---- host-source lint (D-02 order, A2) ----
def strip_comments(source):
    """C/Objective-C comments removed; string and character literals kept."""
    out, i, n = [], 0, len(source)
    while i < n:
        c = source[i]
        if c in "\"'":
            j = i + 1
            while j < n and source[j] != c and source[j] != "\n":
                j += 2 if source[j] == "\\" else 1
            out.append(source[i:j + 1])
            i = j + 1
        elif source.startswith("/*", i):
            j = source.find("*/", i + 2)
            require(j >= 0, "audio_setup_order")
            out.append(" ")
            i = j + 2
        elif source.startswith("//", i):
            j = source.find("\n", i)
            i = n if j < 0 else j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def lint(source):
    """startOfflineEngine creates the engine, then enables manual mode before any
    mixer, output, attach, connect or start use; no input-node getter anywhere."""
    code = strip_comments(source.decode("utf-8"))
    require("inputNode" not in code, "audio_setup_order")
    head = "- (BOOL)startOfflineEngine"
    require(code.count(head) == 1, "audio_setup_order")
    start = code.index(head)
    nxt = re.compile(r"^(?:[-+] \(|@end\b)", re.M).search(code, start + len(head))
    region = code[start:nxt.start() if nxt else len(code)]
    create = region.find("[[AVAudioEngine alloc] init]")
    enable = region.find("enableManualRenderingMode:")
    require(0 <= create < enable, "audio_setup_order")
    order = {}
    for token, needed in (("mainMixerNode", True), ("attachNode:", True), ("connect:", True),
                          ("startAndReturnError:", True), ("outputNode", False)):
        position = region.find(token)
        require(position > enable if needed else position < 0 or position > enable, "audio_setup_order")
        order[token] = position
    require(order["attachNode:"] < order["connect:"] < order["startAndReturnError:"], "audio_setup_order")
    return dict(pass_=True, region_bytes=len(region), enable_index=enable, after_enable=sorted(
        t for t, p in order.items() if p > enable), input_node_refs=0)


# ---- child launch and classification ----
def classify(process, control):
    if process["error"] == "cleanup_failure" or not process["reaped"]:
        return "cleanup_failure", None
    if process["timed_out"]:
        return "timeout", None
    if process["error"] or process["stdout_truncated"] or process["stderr_truncated"]:
        return "harness_failure", None
    if process["return_code"] < 0:
        return "crash", None
    try:
        text = process["stdout"].decode("utf-8")
        lines = text.split("\n")
        require(len(lines) == 2 and lines[1] == "" and lines[0], "lines")
        record = strict_json(lines[0].encode("utf-8"))
        require(record.get("schema_version") == 1 and record.get("component") == "appkit-audio" and
                record.get("control") == control and record.get("status") in ("pass", "fail") and
                type(record.get("detail")) is str, "schema")
    except (ValueError, KeyError, TypeError, UnicodeError):
        return "malformed", None
    if process["return_code"] == 0 and record["status"] == "pass":
        return "pass", record
    if process["return_code"] != 0 and record["status"] == "fail":
        return "fail:" + record["detail"], record
    return "inconsistent_exit", record


def stream_summary(process):
    err = process["stderr"]
    return dict(stdout=excerpt(process["stdout"]), stderr=excerpt(err), stderr_bytes=len(err),
                address_sanitizer=b"AddressSanitizer" in err, ubsan_runtime_error=b"runtime error:" in err)


def launch(argv, deadline):
    then = time.monotonic()
    process = collect(argv, deadline)
    return process, dict(return_code=process["return_code"], reaped=process["reaped"],
                         timed_out=process["timed_out"], collector_error=process["error"],
                         deadline_seconds=deadline, elapsed_seconds=round(time.monotonic() - then, 6),
                         **stream_summary(process))


# ---- validation ----
def safety_ok(record):
    return (all(record["counters"][key] == 0 for key in SAFETY_COUNTERS) and record["safety"] and
            all(item["safe"] and item["policy"] == PROHIBITED and not item["active"] and item["windows"] == 0 and
                not item["has_responder"] for item in record["safety"]) and
            record["policy"]["after"] == PROHIBITED and record["policy"]["end"] == PROHIBITED and
            record["engine"]["realtime_starts"] == 0 and record["engine"]["touched_before_enable"] == 0 and
            record["engine"]["live_engine_constructed"] == 0)


def validate_probe(record):
    """Hard gates of the engine path; returns the recorded observations."""
    def gate(condition, operand):
        require(condition, "audio_probe_gate:" + operand)
    gate(record["status"] == "pass", "status:" + str(record.get("detail")))
    gate(safety_ok(record), "background_safety")
    p = record["probe"]
    gate(all(value is None for value in p["errors"].values()) and {"enable", "start"} <= set(p["errors"]), "nserror")
    r = p["renders"]
    gate(r["status_failures"] == 0 and r["first_error"] is None, "render_status")
    gate(r["length_mismatches"] == 0, "frame_length")
    gate(r["frames"] == r["sample_time"] == r["block_frames"] == PROBE_FRAMES and r["block_bad_buffers"] == 0,
         "sample_time_frames_block_frames")
    gate(p["oversize"]["refused"] is True, "oversize_render_accepted")
    gate(p["unstarted"]["refused"] is True, "unstarted_render_accepted")
    f = p["manual_format"]
    gate(f["channels"] == 2 and f["interleaved"] is False and f["sample_rate"] == 44100 and f["manual"] is True,
         "manual_format")
    t = p["round_trip"]
    return dict(leading_offset=t["leading_offset"], first_equal_index=t["first_equal_index"],
                max_error_lsb=t["max_error_lsb"], mismatch_frames=t["mismatch_frames"],
                block_main_thread_calls=r["block_main_thread_calls"],
                block_other_thread_calls=r["block_other_thread_calls"], wall_ms=p["wall_ms"],
                exact=t["leading_offset"] == 0 and t["max_error_lsb"] == 0)


def validate_main(record, expected, probe):
    """Every hard identity of the main child; probe bounds only the engine-vs-pulled comparison."""
    require(record["status"] == "pass" and record["detail"] == "none", "audio_counter_identity")
    require(safety_ok(record) and record["engine"]["manual_enables"] == record["engine"]["engine_inits"] >= 1,
            "background_safety")
    frames = expected["frames"]
    a, ref, cap, ctl = record["audio"], record["reference"], record["capture"], record["controls"]
    produced = a["produced"]
    require(all(is_int(a[key]) for key in ("produced", "enqueued", "overrun_frames", "pulled", "underrun_frames",
                                             "core_not_ready", "engine_frames", "engine_sample_time",
                                             "source_frames", "pending", "core_next_frame_id")) and
            produced == a["enqueued"] + a["overrun_frames"] and produced == a["pulled"] and
            a["overrun_frames"] == a["underrun_frames"] == a["core_not_ready"] == a["pending"] == 0 and
            a["engine_frames"] == a["engine_sample_time"] == a["source_frames"] == produced == frames and
            a["core_next_frame_id"] == frames and record["ticks"] == record["schedule"]["end"] and
            ref["status"] == 0 and ref["frames"] == frames and ref["bytes"] == 4 * frames and
            ref["nonzero_frames"] == expected["nonzero_frames"] and ref["peak"] == expected["peak"] and
            cap["pulled_bytes"] == cap["engine_bytes"] == 4 * frames and cap["engine_frames_equal_pulled"] is True,
            "audio_counter_identity")
    u, o = ctl["underrun"]["audio"], ctl["overrun"]["audio"]
    require(ctl["underrun"]["reached"] is True and u["underrun_frames"] > 0 and u["underrun_events"] > 0 and
            u["source_frames"] == u["pulled"] + u["underrun_frames"] and
            ctl["overrun"]["reached"] is True and o["overrun_frames"] > 0 and
            o["produced"] == o["enqueued"] + o["overrun_frames"] and o["enqueued"] == o["pulled"] + o["pending"],
            "audio_counter_identity")
    require(ref["sha256"] == expected["pcm_sha256"] and cap["pulled_sha256"] == expected["pcm_sha256"] and
            cap["pulled_equals_reference"] is True, "audio_digest_mismatch")
    bound = max(1, probe["max_error_lsb"])
    require(0 <= cap["engine_offset"] <= OFFSET_LIMIT and cap["engine_max_error_lsb"] <= bound,
            "audio_engine_inexact")
    s, m = record["scope_texts"], record["audio_modes"]
    require(s["3"] == s["4"] == SILENT_TEXT and s["5"] == OFFLINE_TEXT and m["3"] == m["4"] == "none" and
            m["5"] == "offline" and record["audio_mode"] == "offline" and
            record["engine_inits_profile34"]["before"] == record["engine_inits_profile34"]["after"] and
            record["audio_counters_profile_3"] == record["audio_counters_profile_4"] == 0, "audio_scope_text")
    return dict(pass_=True, engine_bound_lsb=bound, engine_offset=cap["engine_offset"],
                engine_max_error_lsb=cap["engine_max_error_lsb"], engine_mismatch_frames=cap["engine_mismatch_frames"])


def expected_from_vectors(vectors):
    schedule = vectors["schedule"]
    require(schedule["steps"] == 16 and len(schedule["buttons"]) == 16 and
            all(is_int(v) and 0 <= v < 2**32 for v in schedule["buttons"]) and
            schedule["end"] // 512 == EXPECTED["frames"] and schedule["end"] % 512 == 0, "vectors")
    return schedule


# ---- synthetic records for the self-test (no AppKit child) ----
def synthetic_probe():
    safety = [dict(stage="before_engine", seconds=0.0, policy=2, active=False, windows=0, has_responder=False,
                   safe=True)]
    return dict(schema_version=1, component="appkit-audio", control="probe", status="pass", detail="none",
                policy=dict(before=2, request_returned=False, after=2, end=2),
                counters={key: 0 for key in SAFETY_COUNTERS}, safety=safety,
                engine=dict(engine_inits=2, enable_calls=2, manual_enables=2, realtime_starts=0,
                            touched_before_enable=0, touched_inside_setup=0, input_touches=0, off_main_touches=0,
                            config_changes=0, live_engine_constructed=0, events=[]),
                probe=dict(errors={"enable": None, "start": None, "unstarted_enable": None},
                           renders=dict(calls=1000, status_failures=0, length_mismatches=0, first_error=None,
                                        frames=PROBE_FRAMES, sample_time=PROBE_FRAMES, block_frames=PROBE_FRAMES,
                                        block_bad_buffers=0, block_main_thread_calls=1000,
                                        block_other_thread_calls=0),
                           oversize=dict(refused=True), unstarted=dict(refused=True),
                           manual_format=dict(channels=2, interleaved=False, sample_rate=44100.0, manual=True),
                           round_trip=dict(leading_offset=0, first_equal_index=0, max_error_lsb=0,
                                           mismatch_frames=0),
                           wall_ms=50.0))


def synthetic_main():
    frames = EXPECTED["frames"]
    record = synthetic_probe()
    del record["probe"]
    record.update(control="main", engine=dict(record["engine"], engine_inits=3, enable_calls=3, manual_enables=3),
                  schedule=dict(start=1048576, step=262144, end=5242880), ticks=5242880, audio_mode="offline",
                  audio=dict(produced=frames, enqueued=frames, overrun_frames=0, core_not_ready=0, pulled=frames,
                             underrun_frames=0, underrun_events=0, source_frames=frames, pending=0,
                             core_next_frame_id=frames, engine_frames=frames, engine_sample_time=frames,
                             render_calls=80),
                  reference=dict(status=0, frames=frames, nonzero_frames=544, peak=16256, bytes=4 * frames,
                                 sha256=PCM_SHA256),
                  capture=dict(pulled_bytes=4 * frames, pulled_sha256=PCM_SHA256, pulled_equals_reference=True,
                               first_mismatch_frame=-1, engine_bytes=4 * frames, engine_offset=0,
                               engine_max_error_lsb=0, engine_mismatch_frames=0, engine_frames_equal_pulled=True),
                  controls=dict(underrun=dict(reached=True, audio=dict(underrun_frames=16, underrun_events=1,
                                                                       source_frames=144, pulled=128)),
                                overrun=dict(reached=True, audio=dict(overrun_frames=128, produced=256,
                                                                      enqueued=128, pulled=128, pending=0))),
                  scope_texts={"3": SILENT_TEXT, "4": SILENT_TEXT, "5": OFFLINE_TEXT},
                  audio_modes={"3": "none", "4": "none", "5": "offline"},
                  engine_inits_profile34=dict(before=3, after=3), audio_counters_profile_3=0,
                  audio_counters_profile_4=0)
    return record


def rejects(function, code, *arguments):
    try:
        function(*arguments)
    except ValueError as error:
        require(str(error) == code or str(error).startswith(code + ":"), "self_test:" + code + ":" + str(error))
        return True
    raise ValueError("self_test_accepted:" + code)


def main_mutations():
    """One mutation per validate_main code (and its probe-dependent bound)."""
    def edit(path, value):
        def change(record):
            target = record
            for key in path[:-1]:
                target = target[key]
            target[path[-1]] = value
        return change
    return [
        ("audio_counter_identity", edit(("audio", "underrun_frames"), 1)),
        ("audio_counter_identity", edit(("audio", "engine_sample_time"), EXPECTED["frames"] - 1)),
        ("audio_counter_identity", edit(("reference", "nonzero_frames"), 543)),
        ("audio_counter_identity", edit(("controls", "overrun", "audio", "overrun_frames"), 0)),
        ("audio_digest_mismatch", edit(("capture", "pulled_sha256"), "0" * 64)),
        ("audio_digest_mismatch", edit(("capture", "pulled_equals_reference"), False)),
        ("audio_engine_inexact", edit(("capture", "engine_max_error_lsb"), 2)),
        ("audio_engine_inexact", edit(("capture", "engine_offset"), OFFSET_LIMIT + 1)),
        ("background_safety", edit(("counters", "window_requests"), 1)),
        ("background_safety", edit(("engine", "realtime_starts"), 1)),
        ("background_safety", edit(("engine", "live_engine_constructed"), 1)),
        ("background_safety", edit(("policy", "end"), 0)),
        ("audio_scope_text", edit(("scope_texts", "4"), SILENT_TEXT + " ")),
        ("audio_scope_text", edit(("scope_texts", "5"), SILENT_TEXT)),
    ]


def self_test(args):
    checks = {}
    host = bounded_read(args.host_source, SOURCE_LIMIT)
    checks["lint"] = lint(host)["pass_"]
    code = host.decode("utf-8")
    enable_line = "[engine enableManualRenderingMode:"
    require(code.count(enable_line) == 1, "self_test:lint_anchor")
    for mutated in (code.replace(enable_line, "(void)engine.mainMixerNode; " + enable_line, 1),
                    code.replace(enable_line, "(void)engine.outputNode; " + enable_line, 1),
                    code.replace("- (BOOL)startOfflineEngine {", "- (BOOL)startOfflineEngine { (void)self.inputNode;", 1)):
        rejects(lint, "audio_setup_order", mutated.encode("utf-8"))
    lint(code.replace("- (BOOL)startOfflineEngine {", "- (BOOL)startOfflineEngine { /* inputNode */", 1).encode())
    checks["lint_mutations_rejected"] = 3
    vectors = strict_json(bounded_read(args.vectors, 1 << 20))
    expected_from_vectors(vectors)
    probe_record = synthetic_probe()
    observed = validate_probe(probe_record)
    require(observed["exact"], "self_test:probe_exact")
    # Recorded observations, not gates: a leading offset and a 2-LSB round trip still pass.
    loose = copy.deepcopy(probe_record)
    loose["probe"]["round_trip"].update(leading_offset=3, first_equal_index=3, max_error_lsb=2, mismatch_frames=9)
    loose["probe"]["renders"].update(block_main_thread_calls=0, block_other_thread_calls=1000)
    loose["probe"]["wall_ms"] = 5000.0
    loose_observed = validate_probe(loose)
    for path, value, operand in ((("renders", "length_mismatches"), 1, "frame_length"),
                                 (("renders", "sample_time"), PROBE_FRAMES - 1, "sample_time_frames_block_frames"),
                                 (("oversize", "refused"), False, "oversize_render_accepted"),
                                 (("unstarted", "refused"), False, "unstarted_render_accepted"),
                                 (("errors", "start"), -80802, "nserror")):
        mutated = copy.deepcopy(probe_record)
        mutated["probe"][path[0]][path[1]] = value
        rejects(validate_probe, "audio_probe_gate:" + operand, mutated)
    mutated = copy.deepcopy(probe_record)
    mutated["engine"]["touched_before_enable"] = 1
    rejects(validate_probe, "audio_probe_gate:background_safety", mutated)
    good = synthetic_main()
    validate_main(good, EXPECTED, observed)
    inexact = copy.deepcopy(good)
    inexact["capture"].update(engine_offset=3, engine_max_error_lsb=2)
    validate_main(inexact, EXPECTED, loose_observed)
    for code_name, change in main_mutations():
        mutated = copy.deepcopy(good)
        change(mutated)
        rejects(validate_main, code_name, mutated, EXPECTED, observed)
    checks["main_mutations_rejected"] = len(main_mutations())
    require({name for name, _ in main_mutations()} == set(CODES), "self_test:code_coverage")
    print(json.dumps(checks, sort_keys=True))
    print("appkit audio runner self-test passed")
    return 0


def run(args):
    start = time.monotonic()
    report = dict(schema_version=1, component="appkit-audio-evidence", status="fail", failure=None)
    try:
        report["lint"] = lint(bounded_read(args.host_source, SOURCE_LIMIT))
        vectors = strict_json(bounded_read(args.vectors, 1 << 20))
        schedule = expected_from_vectors(vectors)
        process, item = launch([args.runner, "--control", "probe"], 3)
        classification, record = classify(process, "probe")
        report["children"] = dict(probe=dict(item, classification=classification))
        report["probe"] = record
        require(classification == "pass", "audio_probe_gate:" + classification)
        probe = validate_probe(record)
        report["probe_observation"] = probe
        argv = [args.runner, "--control", "main", "--image", str(args.fixture), "--schedule",
                "%d,%d,%d" % (schedule["start"], schedule["step"], schedule["end"]),
                "--buttons", ",".join(str(b) for b in schedule["buttons"])]
        process, item = launch(argv, 6)
        classification, record = classify(process, "main")
        report["children"]["main"] = dict(item, classification=classification)
        report["observation"] = record
        require(classification == "pass", classification[5:] if classification[5:] in CODES and
                classification.startswith("fail:") else "audio_main_child:" + classification)
        report["main_validation"] = validate_main(record, EXPECTED, probe)
        report["status"] = "pass"
    except (ValueError, OSError, KeyError, TypeError) as error:
        report["failure"] = str(error) if isinstance(error, ValueError) else "harness_failure"
    report["elapsed_seconds"] = round(time.monotonic() - start, 6)
    print(json.dumps(report, indent=2, allow_nan=False))
    return 0 if report["status"] == "pass" else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner")
    parser.add_argument("--app")
    parser.add_argument("--fixture", type=Path)
    parser.add_argument("--vectors", type=Path, required=True)
    parser.add_argument("--host-source", type=Path, required=True)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--sanitized", action="store_true")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        return self_test(args)
    if not (args.runner and args.app and args.fixture and args.output):
        parser.error("--runner, --app, --fixture and --output are required")
    return run(args)


if __name__ == "__main__":
    raise SystemExit(main())
