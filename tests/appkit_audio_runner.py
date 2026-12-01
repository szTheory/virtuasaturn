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
import os
import re
import stat
import sys
import time
import uuid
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
BINARY_LIMIT = 32 * 1024 * 1024
CODES = ("audio_counter_identity", "audio_digest_mismatch", "audio_engine_inexact", "background_safety",
         "audio_scope_text")
# Budget (W3): every child deadline, their sum (16.5 s) below the overall deadline, below this
# test's own CTest TIMEOUT (a new test; 15 s could not hold the 16.5 s sum; no existing bound changes).
CHILD_DEADLINES = dict(probe=3.0, main=6.0, production=3.0, refusal_background=1.0, refusal_close_after=1.0,
                       refusal_graphics=1.0, synthetic_malformed=0.5, synthetic_timeout=0.5, synthetic_crash=0.5)
OVERALL_DEADLINE = 18
CTEST_TIMEOUT = 20
# The headless self-test (CTest appkit_audio_runner_self_test, TIMEOUT 10) gives only its two completing
# synthetic children (malformed, crash) a longer deadline: each must start Python and finish, which a busy
# host may not allow in 0.5 s. The timeout child keeps its deadline; run() and CHILD_DEADLINES are unchanged.
# Behavior under real host load is unobserved.
SELF_TEST_COMPLETING_DEADLINE = 3.0
SELF_TEST_CTEST_TIMEOUT = 10
# Live output is owner-only (D-06): each refusal child carries a valid --image and a background
# flag, so a broken refusal can still only start a Prohibited, self-closing process.
REFUSALS = (("refusal_background", ["--audio-live", "--automation-background", "--profile", "audio"]),
            ("refusal_close_after", ["--audio-live", "--profile", "audio", "--close-after", "1"]),
            ("refusal_graphics", ["--audio-live", "--profile", "graphics", "--automation-background"]))
REFUSAL_MARKER = b"virtuasaturn-appkit: audio_live_refused"
USAGE_MARKER = b"Usage:"
SYNTHETIC = (("synthetic_malformed", "print('not a json record')", "malformed"),
             ("synthetic_timeout", "import time\ntime.sleep(30)", "timeout"),
             ("synthetic_crash", "import os, signal\nos.kill(os.getpid(), signal.SIGKILL)", "crash"))


# Every record field the smoke emits as a JSON boolean (its flag() helper or @YES/@NO). The first
# N-a run serialized a boxed C comparison as integer 1, which an `is True` gate refuses; the
# self-test lints the smoke source and the synthetic records against this set.
SMOKE_BOOLEAN_KEYS = frozenset(("active", "closed", "engine_frames_equal_pulled", "has_responder", "interleaved",
                                "manual", "opened", "overrun_moved", "pulled_equals_reference", "reached",
                                "refused", "request_returned", "safe", "underrun_moved"))
SMOKE_FLAG_HELPER = "static NSNumber *flag(BOOL value) { return value?@YES:@NO; }"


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


# ---- smoke serialization lint (JSON types of the smoke's record fields) ----
def boxed_expressions(code):
    """The balanced contents of every @( ... ) boxed expression."""
    found, i = [], code.find("@(")
    while i >= 0:
        depth, j = 1, i + 2
        while j < len(code) and depth:
            depth += {"(": 1, ")": -1}.get(code[j], 0)
            j += 1
        require(depth == 0, "smoke_serialization:unbalanced")
        found.append(code[i + 2:j - 1])
        i = code.find("@(", j)
    return found


def smoke_serialization_lint(source):
    """No boxed comparison or logical expression (it would serialize as an integer); every
    SMOKE_BOOLEAN_KEYS field is flag(...), @YES or @NO; no other field is."""
    code = strip_comments(source.decode("utf-8"))
    require(code.count(SMOKE_FLAG_HELPER) == 1, "smoke_serialization:flag_helper")
    for expression in boxed_expressions(code):
        bare = expression.replace("->", ".")
        require(not re.search(r"==|!=|<=|>=|&&|\|\||<|>|!", bare), "smoke_serialization:boxed:" + expression)
    seen = set()
    for match in re.finditer(r'@"(\w+)"\s*:\s*', code):
        key, rest = match.group(1), code[match.end():]
        boolean = rest.startswith(("flag(", "@YES", "@NO"))
        if key in SMOKE_BOOLEAN_KEYS:
            require(boolean, "smoke_serialization:not_boolean:" + key)
            seen.add(key)
        else:
            require(not boolean, "smoke_serialization:unlisted_boolean:" + key)
    require(seen == SMOKE_BOOLEAN_KEYS, "smoke_serialization:missing:" + ",".join(sorted(SMOKE_BOOLEAN_KEYS - seen)))
    return dict(pass_=True, boolean_keys=len(seen))


def record_types(record, path=""):
    """The smoke's JSON types: SMOKE_BOOLEAN_KEYS fields are bool and no other field is."""
    if isinstance(record, dict):
        for key, value in record.items():
            require((type(value) is bool) == (key in SMOKE_BOOLEAN_KEYS), "smoke_types:" + path + key)
            record_types(value, path + key + ".")
    elif isinstance(record, list):
        for item in record:
            record_types(item, path)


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


class Budget:
    """Each child gets min(its deadline, what remains of OVERALL_DEADLINE); every child is reaped by collect."""
    def __init__(self):
        self.start = time.monotonic()
        self.children = {}

    def child(self, name, argv, deadline=None):
        remaining = OVERALL_DEADLINE - (time.monotonic() - self.start)
        require(remaining > 0, "overall_deadline:" + name)
        process, item = launch(argv, min(CHILD_DEADLINES[name] if deadline is None else deadline, remaining))
        self.children[name] = item
        return process, item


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
            record["engine"]["live_engine_constructed"] == 0 and record["engine"]["input_touches"] == 0 and
            record["engine"]["config_changes"] == 0)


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
    bound = probe["max_error_lsb"]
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


def refusal_failure(process):
    """None when the child refused live output the refusal-specific way, else the reason."""
    err = process["stderr"]
    if process["error"] or not process["reaped"] or process["timed_out"]:
        return "process"
    if process["return_code"] != 1:
        return "return_code"
    if process["stdout"]:
        return "stdout"
    if USAGE_MARKER in err:
        return "usage_text"
    if REFUSAL_MARKER not in err.split(b"\n"):
        return "marker"
    return None


def refusal_argv(app, fixture, rest):
    return [str(app), "--image", str(fixture)] + list(rest)


def synthetic_children(budget, completing_deadline=None):
    """(d) Fail-closed classification of Python-only children: malformed, timeout, crash. A completing
    deadline, when given, replaces the deadline of the two children that must finish (never the timeout one)."""
    results = {}
    for name, body, expected in SYNTHETIC:
        process, item = budget.child(name, [sys.executable, "-I", "-B", "-c", body],
                                     completing_deadline if expected != "timeout" else None)
        classification, _ = classify(process, "synthetic")
        item["classification"] = classification
        results[name] = dict(item, expected=expected)
        require(classification == expected and process["reaped"], "synthetic_control:" + name)
    return results


def no_follow_read(path, limit):
    """Bounded regular-file read through an O_NOFOLLOW descriptor."""
    fd = os.open(str(path), os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    try:
        info = os.fstat(fd)
        require(stat.S_ISREG(info.st_mode) and 0 < info.st_size <= limit, "file_admission:" + Path(path).name)
        chunks, size = [], 0
        while size <= limit:
            chunk = os.read(fd, min(65536, limit + 1 - size))
            if not chunk:
                break
            chunks.append(chunk)
            size += len(chunk)
        require(size <= limit, "file_limit:" + Path(path).name)
        return b"".join(chunks)
    finally:
        os.close(fd)


def identity(path, limit):
    return dict(name=Path(path).name, sha256=hashlib.sha256(no_follow_read(path, limit)).hexdigest())


def write_atomic(output, payload):
    temporary = output.with_name(output.name + ".tmp-%d" % os.getpid())
    temporary.unlink(missing_ok=True)
    fd = os.open(str(temporary), os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o644)
    with os.fdopen(fd, "w") as stream:
        stream.write(payload)
    os.replace(temporary, output)


def expectation_controls(record, probe):
    """(a) The real record against wrong expectations: distinct codes."""
    results = {}
    for name, change, code in (("wrong_pcm_sha256", dict(pcm_sha256="0" * 64), "audio_digest_mismatch"),
                               ("wrong_peak", dict(peak=EXPECTED["peak"] - 1), "audio_counter_identity")):
        try:
            validate_main(record, dict(EXPECTED, **change), probe)
            observed = "accepted"
        except ValueError as error:
            observed = str(error)
        results[name] = dict(expected=code, observed=observed)
        require(observed == code, "expectation_control:" + name)
    return results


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
                           manual_format=dict(channels=2, interleaved=False, sample_rate=44100, manual=True),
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
                  controls=dict(underrun=dict(opened=True, reached=True, closed=True,
                                              audio=dict(underrun_frames=16, underrun_events=1,
                                                         source_frames=144, pulled=128)),
                                overrun=dict(opened=True, reached=True, closed=True,
                                             audio=dict(overrun_frames=128, produced=256,
                                                        enqueued=128, pulled=128, pending=0)),
                                underrun_moved=True, overrun_moved=True),
                  input_admission=dict(tick=1048576, status=0, events=16,
                                       host_events_before=[dict(tick=0, buttons=0)]),
                  host_events=[dict(tick=0, buttons=0)],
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
        ("audio_engine_inexact", edit(("capture", "engine_max_error_lsb"), 1)),
        ("audio_engine_inexact", edit(("capture", "engine_offset"), OFFSET_LIMIT + 1)),
        ("background_safety", edit(("counters", "window_requests"), 1)),
        ("background_safety", edit(("engine", "realtime_starts"), 1)),
        ("background_safety", edit(("engine", "live_engine_constructed"), 1)),
        ("background_safety", edit(("engine", "input_touches"), 1)),
        ("background_safety", edit(("engine", "config_changes"), 1)),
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
    # The smoke's own serialization: boolean fields are JSON booleans (first N-a run defect).
    smoke = bounded_read(Path(__file__).resolve().with_name("appkit_audio_smoke.m"), SOURCE_LIMIT)
    checks["smoke_serialization"] = smoke_serialization_lint(smoke)["boolean_keys"]
    text = smoke.decode("utf-8")
    flagged = '@"engine_frames_equal_pulled":flag(engineFrames==pulledFrames)'
    require(text.count(flagged) == 1, "self_test:serialization_anchor")
    for mutated in (text.replace(flagged, '@"engine_frames_equal_pulled":@(engineFrames==pulledFrames)', 1),
                    text.replace('@"reached":flag(reached)', '@"reached":@(reached)', 1),
                    text.replace('@"opened":@YES', '@"opened":@1', 1),
                    text.replace('@"ticks":@(ticks)', '@"ticks":flag(ticks)', 1),
                    text.replace(SMOKE_FLAG_HELPER, SMOKE_FLAG_HELPER.replace("@YES:@NO", "@1:@0"), 1)):
        require(mutated != text, "self_test:serialization_mutation")
        rejects(smoke_serialization_lint, "smoke_serialization", mutated.encode("utf-8"))
    checks["serialization_mutations_rejected"] = 5
    vectors = strict_json(bounded_read(args.vectors, 1 << 20))
    expected_from_vectors(vectors)
    probe_record = synthetic_probe()
    record_types(probe_record)
    record_types(synthetic_main())
    for path, value in ((("capture", "engine_frames_equal_pulled"), 1), (("safety", 0, "has_responder"), 0),
                        (("audio", "produced"), True)):
        mutated = synthetic_main()
        target = mutated
        for key in path[:-1]:
            target = target[key]
        target[path[-1]] = value
        rejects(record_types, "smoke_types", mutated)
    checks["type_mutations_rejected"] = 3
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
    for counter in ("input_touches", "config_changes"):
        mutated = copy.deepcopy(probe_record)
        mutated["engine"][counter] = 1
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
    checks["expectation_controls"] = sorted(expectation_controls(good, observed))
    # Every refusal child carries a valid --image and a background flag.
    for name, rest in REFUSALS:
        argv = refusal_argv("app", "fixture.bin", rest)
        require(argv[1:3] == ["--image", "fixture.bin"] and "--audio-live" in argv and
                ("--automation-background" in argv or "--close-after" in argv), "self_test:refusal_argv:" + name)
    def outcome(code, out=b"", err=REFUSAL_MARKER + b"\n"):
        return dict(error=None, reaped=True, timed_out=False, return_code=code, stdout=out, stderr=err)
    require(refusal_failure(outcome(1)) is None, "self_test:refusal_pass")
    for name, case in (("usage_text", outcome(1, err=REFUSAL_MARKER + b"\nUsage: virtuasaturn-appkit --image FILE\n")),
                       ("marker", outcome(1, err=b"VirtuaSaturn: Host launch failed.\n")),
                       ("stdout", outcome(1, out=b"{}\n")),
                       ("return_code", outcome(0)),
                       ("process", dict(outcome(1), timed_out=True))):
        require(refusal_failure(case) == name, "self_test:refusal_classifier:" + name)
    checks["refusal_classifier_rejections"] = 5
    total = sum(CHILD_DEADLINES.values())
    require(total == 16.5 and total < OVERALL_DEADLINE < CTEST_TIMEOUT and
            set(CHILD_DEADLINES) == {"probe", "main", "production"} | {n for n, _ in REFUSALS} |
            {n for n, _, _ in SYNTHETIC}, "self_test:budget")
    checks["budget"] = dict(child_deadline_sum=total, overall=OVERALL_DEADLINE, ctest_timeout=CTEST_TIMEOUT)
    budget = Budget()
    require(2 * SELF_TEST_COMPLETING_DEADLINE + CHILD_DEADLINES["synthetic_timeout"] < SELF_TEST_CTEST_TIMEOUT,
            "self_test:synthetic_budget")
    checks["synthetic_children"] = {
        name: dict(classification=item["classification"], elapsed_seconds=item["elapsed_seconds"],
                   deadline_seconds=item["deadline_seconds"])
        for name, item in synthetic_children(budget, SELF_TEST_COMPLETING_DEADLINE).items()}
    print(json.dumps(checks, sort_keys=True))
    print("appkit audio runner self-test passed")
    return 0


def run(args):
    budget = Budget()
    args.output.unlink(missing_ok=True)
    report = dict(schema_version=1, component="appkit-audio-evidence", status="fail", failure=None,
                  run_id=uuid.uuid4().hex, owner_pid=os.getpid(), invocation=os.environ.get("VS_CHECK_RUN_ID"),
                  mode="sanitize" if args.sanitized else "native",
                  budget=dict(child_deadlines=CHILD_DEADLINES, child_deadline_sum=sum(CHILD_DEADLINES.values()),
                              overall=OVERALL_DEADLINE, ctest_timeout=CTEST_TIMEOUT),
                  children=budget.children, controls={})
    try:
        report["identities"] = dict(runner_script=identity(Path(__file__), SOURCE_LIMIT),
                                    smoke_binary=identity(args.runner, BINARY_LIMIT),
                                    app_binary=identity(args.app, BINARY_LIMIT),
                                    fixture=identity(args.fixture, 65536),
                                    host_source=identity(args.host_source, SOURCE_LIMIT),
                                    vectors=identity(args.vectors, 1 << 20))
        report["lint"] = lint(no_follow_read(args.host_source, SOURCE_LIMIT))
        schedule = expected_from_vectors(strict_json(no_follow_read(args.vectors, 1 << 20)))
        process, item = budget.child("probe", [str(args.runner), "--control", "probe"])
        classification, record = classify(process, "probe")
        item["classification"] = classification
        report["probe"] = record
        require(classification == "pass", "audio_probe_gate:" + classification)
        probe = validate_probe(record)
        report["probe_observation"] = probe
        argv = [str(args.runner), "--control", "main", "--image", str(args.fixture), "--schedule",
                "%d,%d,%d" % (schedule["start"], schedule["step"], schedule["end"]),
                "--buttons", ",".join(str(b) for b in schedule["buttons"])]
        process, item = budget.child("main", argv)
        classification, record = classify(process, "main")
        item["classification"] = classification
        report["observation"] = record
        require(classification == "pass", classification[5:] if classification[5:] in CODES and
                classification.startswith("fail:") else "audio_main_child:" + classification)
        report["main_validation"] = validate_main(record, EXPECTED, probe)
        report["controls"]["expectation"] = expectation_controls(record, probe)
        process, item = budget.child("production", [str(args.app), "--image", str(args.fixture), "--profile", "audio",
                                                    "--automation-background", "--close-after", ".2"])
        item["classification"] = "pass" if (process["return_code"] == 0 and process["reaped"] and
                                             not process["timed_out"] and not process["error"]) else "fail"
        report["controls"]["production"] = dict(profile=5, close_after=0.2, background=True,
                                                passed=item["classification"] == "pass")
        require(item["classification"] == "pass", "production_launch_close")
        refusals = {}
        for name, rest in REFUSALS:
            process, item = budget.child(name, refusal_argv(args.app, args.fixture, rest))
            reason = refusal_failure(process)
            item["classification"] = "refused" if reason is None else "fail:" + reason
            refusals[name] = dict(arguments=rest, image_argument=True, refused=reason is None, reason=reason)
            report["controls"]["refusals"] = refusals
            require(reason is None, "audio_live_refusal:" + name)
        report["controls"]["synthetic"] = synthetic_children(budget)
        report["status"] = "pass"
    except (ValueError, OSError, KeyError, TypeError) as error:
        report["failure"] = str(error) if isinstance(error, ValueError) else "harness_failure:" + type(error).__name__
    report["elapsed_seconds"] = round(time.monotonic() - budget.start, 6)
    payload = json.dumps(report, indent=2, sort_keys=True, allow_nan=False) + "\n"
    write_atomic(args.output, payload)
    summary = dict(status=report["status"], failure=report["failure"], elapsed_seconds=report["elapsed_seconds"],
                   children={name: dict(classification=item.get("classification"),
                                        elapsed_seconds=item["elapsed_seconds"], return_code=item["return_code"])
                             for name, item in budget.children.items()})
    print(json.dumps(summary, sort_keys=True))
    if report["status"] == "pass":
        print("appkit audio smoke passed")
        return 0
    return 1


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
