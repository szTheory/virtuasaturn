#!/usr/bin/env python3
"""Bounded public graphics-game observation, admission and failure controls."""
from __future__ import annotations

import argparse
import copy
import hashlib
import json
from pathlib import Path
import sys
import time
import struct
import zlib

sys.dont_write_bytecode = True
from interaction_record import collect, bounded_read
from vdp1_diagnostic_contract_runner import Rejected, require, validate_process, expect_rejected

FIRST, STEP, END = 2097152, 524288, 27787264
# Independent literal input/state cases; no guest/build/core symbols imported.
CASES = [
    (32,1,0,0,0),(32,1,0,0,0),(0,1,0,0,0),
    (4,0,0,0,0),(4,0,0,0,0),(0,0,0,0,0),(4,0,0,0,0),(0,0,0,0,0),
    (32,0,1,1,0),(0,0,1,1,0),(32,0,1,1,0),(0,0,1,1,0),
    (12,0,1,1,0),(0,0,1,1,0),(8,1,1,1,0),(8,1,1,1,0),(0,1,1,1,0),
    (40,2,5,2,0),(40,2,5,2,0),(0,2,5,2,0),(8,3,5,2,0),(0,3,5,2,0),
    (8,3,5,2,0),(0,3,5,2,0),(32,3,13,3,1),(0,3,13,3,1),
    (36,3,13,3,1),(0,3,13,3,1),(60,1,0,0,0),(60,1,0,0,0),(0,1,0,0,0),
    (36,0,1,1,0),(0,0,1,1,0),(56,1,0,0,0),(56,1,0,0,0),(0,1,0,0,0),
    (1,1,0,0,0),(0,1,0,0,0),(36,0,1,1,0),(0,0,1,1,0),
    (8,1,1,1,0),(0,1,1,1,0),(40,2,5,2,0),(0,2,5,2,0),
    (40,3,13,3,1),(0,3,13,3,1),(16,1,0,0,0),(16,1,0,0,0),(0,1,0,0,0),
]
MEASUREMENTS = dict(readiness_tick=499712, initial_cpu=499712, initial_units=145672,
    final_cpu=END, final_units=2186448, max_action_latency=151552,
    first_erase=356352, first_composition=430080, first_changed=499712, final_frame_id=15)


def pairs(items):
    result = {}
    for key, value in items:
        require(key not in result, "duplicate_json_key")
        result[key] = value
    return result


def decode(data: bytes) -> dict:
    require(0 < len(data) <= 65536, "record_size")
    try:
        value = json.loads(data.decode("utf-8"), object_pairs_hook=pairs,
            parse_constant=lambda _: (_ for _ in ()).throw(Rejected("nonfinite_json")))
    except Rejected:
        raise
    except (ValueError, UnicodeError) as error:
        raise Rejected("malformed_json") from error
    require(isinstance(value, dict), "record_object")
    return value


def integer(value, expected=None):
    require(type(value) is int and value >= 0 and (expected is None or value == expected), "integer_field")


def record(process: dict) -> dict:
    validate_process(process)
    require(type(process["return_code"]) is int and process["return_code"] >= 0, "child_crash")
    require(not process["stderr"], "unexpected_stderr")
    return decode(process["stdout"])


def validate_correct(process: dict, manifest: dict) -> dict:
    r = record(process)
    require(process["return_code"] == 0 and r.get("status") == "pass" and r.get("detail") == "none", "child_exit")
    require(r.get("component") == "original-four-cell-graphics" and r.get("control") == "none" and
            r.get("fixture") == "original-four-cell-graphics/program.bin", "identity_fields")
    for field, value in dict(schema_version=1, profile=4, image_bytes=7104, readiness_tick=499712,
            readiness_limit=FIRST, input_start=FIRST, step_ticks=STEP, per_call_limit=4096,
            requested_ticks=END, consumed_ticks=END, fault_kind=0, completed_checkpoints=49).items():
        integer(r.get(field), value)
    for field in ("split_invariance", "lifecycle_pass", "pending_input_pass"):
        require(r.get(field) is True, "missing_assertion:"+field)
    build = r.get("build")
    require(isinstance(build, dict) and all(isinstance(build.get(k), str) and build[k] and
        build[k] != "unspecified" for k in ("compiler", "compiler_version", "configuration")), "build_identity")
    observed = manifest.get("observed_measurements")
    require(observed == MEASUREMENTS and all(type(v) is int for v in observed.values()), "manifest_measurements")
    work = r.get("work")
    require(isinstance(work, dict), "work_fields")
    for key in MEASUREMENTS.keys()-{"readiness_tick", "final_frame_id"}:
        integer(work.get(key), observed[key])
    integer(work.get("jobs"),431)
    integer(work.get("partial_checks"))
    require(work["partial_checks"] > 100 and work["max_action_latency"] < STEP, "partial_and_latency")
    observations = r.get("observations")
    require(isinstance(observations,list) and len(observations)==50, "checkpoint_count")
    last_state, last_buttons, identity = (1,0,0,0), 0, 1
    previous = None
    for i, o in enumerate(observations):
        require(isinstance(o,dict), "observation_object")
        buttons,cell,mask,count,won = (0,1,0,0,0) if not i else CASES[i-1]
        integer(o.get("tick"), FIRST+i*STEP)
        integer(o.get("input_tick"), 0 if not i else FIRST+(i-1)*STEP)
        integer(o.get("buttons"), buttons)
        words = o.get("words")
        require(isinstance(words,list) and len(words)==8, "state_words")
        for k, expected in enumerate([0x56534747,1,cell,mask,count,won,buttons&60]):integer(words[k],expected)
        integer(words[7]);require(words[7]>0,"sample_counter")
        state = cell,mask,count,won
        restart = bool(buttons&16 and not last_buttons&16)
        if i and (state != last_state or restart):identity += 1
        frame = o.get("frame")
        require(isinstance(frame,dict), "frame_object")
        for key,value in dict(width=320,height=224,stride=640,id=identity).items():integer(frame.get(key),value)
        for field in ("semantic_pass","pixel_pass","split_pass"):require(o.get(field) is True,"checkpoint_assertion")
        integer(o.get("cpu"),FIRST+i*STEP);integer(o.get("units"));integer(o.get("job"),7)
        if previous:
            require(o["units"]>=previous["units"],"work_progress")
            require(words[7] < previous["words"][7] if restart else words[7] > previous["words"][7],"counter_progress")
        previous=o;last_state=state;last_buttons=buttons
    require(identity==observed["final_frame_id"] and observations[-1]["units"]==observed["final_units"],"final_measurement")
    return r


def validate_capture(directory: Path, r: dict) -> list[dict]:
    captures=[]
    for name,index in (("initial",0),("win",25),("replay",29)):
        raw=bounded_read(directory/(name+".rgb555"),143360)
        meta=decode(bounded_read(directory/(name+".json"),65536))
        o=r["observations"][index]
        require(len(raw)==143360 and all(raw[k]&0x80==0 for k in range(0,len(raw),2)),"capture_bytes")
        require(meta==dict(schema_version=1,fixture="original-four-cell-graphics",origin="public_copy_video_frame",
            tick=o["tick"],frame_id=o["frame"]["id"],width=320,height=224,stride=640,bytes=143360,words=o["words"]),"capture_metadata")
        captures.append(dict(name=name,sha256=hashlib.sha256(raw).hexdigest(),**meta))
        # Faithful optional preview, derived only from the actual copied words.
        rows=bytearray()
        for y in range(224):
            rows.append(0)
            for x in range(320):
                offset=2*(y*320+x);v=int.from_bytes(raw[offset:offset+2],"big")
                rows.extend(((v&31)*255//31,((v>>5)&31)*255//31,((v>>10)&31)*255//31))
        def chunk(kind,data):
            return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data))
        png=b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",320,224,8,2,0,0,0))+chunk(b"IDAT",zlib.compress(rows))+chunk(b"IEND",b"")
        (directory/(name+".png")).write_bytes(png)
    require((directory/"initial.rgb555").read_bytes()==(directory/"replay.rgb555").read_bytes() and
            (directory/"initial.rgb555").read_bytes()!=(directory/"win.rgb555").read_bytes(),"capture_distinction")
    return captures


def controls(args, correct, manifest):
    details={"wrong-semantic":"initial_semantics", "wrong-pixel":"initial_pixels",
        "missing-frame":"frame_unavailable", "truncated-frame":"frame_capacity",
        "malformed-frame":"frame_geometry", "no-input":"game_semantics",
        "unsupported-profile":"unsupported_profile"}
    for flag, detail in details.items():
        p=collect([args.runner,"--fixture",str(args.fixture),"--"+flag],deadline=10)
        validate_process(p)
        r=decode(p["stdout"])
        require(p["return_code"]==1 and r.get("status")=="fail" and r.get("detail")==detail and
                r.get("control")==flag and r.get("split_invariance") is False,"negative_classification:"+flag)
        expect_rejected(lambda: validate_correct({**p,"stderr":b""},manifest),"child_exit")
    for code, expected in (("import time; time.sleep(2)","child_timeout"),
                           ("import sys; sys.stdout.write('x'*70000)","child_output_limit")):
        p=collect([sys.executable,"-c",code],deadline=0.25)
        require(p["reaped"],"control_not_reaped")
        expect_rejected(lambda: validate_process(p),expected)
    p=collect(["/nonexistent/original-graphics-game-control"],deadline=0.25)
    expect_rejected(lambda: validate_process(p),"harness_failure")
    p=collect([sys.executable,"-c","import os,signal; os.kill(os.getpid(),signal.SIGTERM)"],deadline=1)
    expect_rejected(lambda: record(p),"child_crash")
    for raw, expected in ((b"", "record_size"),(b"{}\n{}", "malformed_json"),
                           (b'{"status":"fail","status":"pass"}',"duplicate_json_key")):
        expect_rejected(lambda: decode(raw),expected)
    mutated=copy.deepcopy(manifest);mutated["observed_measurements"]["initial_units"]+=1
    expect_rejected(lambda: validate_correct(correct,mutated),"manifest_measurements")
    altered=decode(correct["stdout"]);altered["work"]["initial_units"]+=1
    expect_rejected(lambda: validate_correct({**correct,"stdout":json.dumps(altered).encode()},manifest),"integer_field")
    expect_rejected(lambda: validate_process({**correct,"reaped":False}),"child_reap_failure")


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--runner",required=True)
    p.add_argument("--fixture",type=Path,required=True)
    p.add_argument("--manifest",type=Path,required=True)
    p.add_argument("--admission",type=Path,required=True)
    p.add_argument("--capture-dir",type=Path,required=True)
    args=p.parse_args();start=time.monotonic()
    try:
        manifest=decode(bounded_read(args.manifest,65536));admission=decode(bounded_read(args.admission,65536))
        require(admission.get("status")=="admitted" and admission.get("fixture")=="original-four-cell-graphics" and
            admission.get("source_sha256")==manifest["source_identity"]["program_sha256"] and
            admission.get("linker_script_sha256")==manifest["source_identity"]["linker_script_sha256"],"source_admission")
        identity=manifest["memory_contract"]["image_identity"]
        raw=bounded_read(args.fixture,65536)
        require(len(raw)==identity["program_bin_bytes"] and hashlib.sha256(raw).hexdigest()==identity["program_bin_sha256"],"fixture_identity")
        for build in ("primary","repeat"):
            require(admission[build]["binary_sha256"]==identity["program_bin_sha256"] and
                admission[build]["elf_sha256"]==identity["program_elf_sha256"],"repeat_admission")
        require({"reject_changed_source","reject_changed_linker","reject_changed_product_identity",
            "reject_changed_observed_measurements","reject_changed_initial","reject_changed_colors"}
            <=set(admission["negative_admission_tests"]),"admission_controls")
        args.capture_dir.mkdir(parents=True,exist_ok=True)
        child_start=time.monotonic()
        correct=collect([args.runner,"--fixture",str(args.fixture),"--capture-dir",str(args.capture_dir)],deadline=10)
        child_seconds=time.monotonic()-child_start
        r=validate_correct(correct,manifest)
        captures=validate_capture(args.capture_dir,r)
        controls(args,correct,manifest)
        evidence=dict(schema_version=1,status="pass",measurements=manifest["observed_measurements"],
            successful_child_seconds=child_seconds,total_seconds=time.monotonic()-start,
            captures=captures,observation=r,controls="actual_api_and_expectation_failures_plus_process_rejections")
        (args.capture_dir/"evidence.json").write_text(json.dumps(evidence,indent=2)+"\n")
        print("Original graphics game contract passed; fixed states, pixels, partitions, cancellation, captures and bounded controls verified.")
        return 0
    except (Rejected,OSError,KeyError,TypeError,ValueError) as error:
        print("Original graphics game runner: "+str(error),file=sys.stderr)
        return 1


if __name__=="__main__":
    raise SystemExit(main())
