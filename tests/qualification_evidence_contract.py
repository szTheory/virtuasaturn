#!/usr/bin/env python3
"""Offline validator controls. Controlled records NEVER qualify native/installed execution.

Only source-built images/admissions are reused. Executable artifacts and observations
below are explicit validator inputs; no app, guest, compiler, install or child launches.
"""
import argparse
import ast
import contextlib
import copy
import hashlib
import inspect
import io
import json
import os
from pathlib import Path
import platform
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET
import zlib

sys.dont_write_bytecode=True
import installed_consumer as installed
import bounded_process
import interaction_record
sys.path.insert(0,str(installed.ROOT/"scripts"))
import check
import release_gate
from check import (APPKIT_TESTS, CTEST_PARALLEL, HEADLESS, NATIVE, REQUIRED, appkit_configure_arguments,
    check_headless_selection, check_registry, check_selection_sets, cost_record, headless_ctest_argv, headless_run_argv,
    native_load_refused, parallel_level, parse_listing, require_canonical, scrub_sanitizer_environment, select_mode,
    stage_failure_code, validate_required_tests)

parser=argparse.ArgumentParser()
parser.add_argument("--build-dir",required=True,type=Path)
# Parsed only as a script so check_lock_groups stays importable (18-05 reads the AppKit-ON registry).
ARGS=parser.parse_args() if __name__=="__main__" else None

# ctest -j lock groups (CMakeLists.txt RESOURCE_LOCK, Phase 18 D-11). A registry holds a subset of
# these names (AppKit-only tests, tests registered by later plans); every group keeps a member.
LOCK_GROUPS={
    "vs_build_tree":frozenset(("installed_consumer","installed_copy_contract","installed_graphics_contract",
        "original_game_contract","appkit_background_smoke","qualification_evidence_contract",
        "installed_audio_contract","profile6_runner_contract","profile6_guest_proof",
        "profile6_interrupt_guest","profile6_mutant_contract","tile_mutant_contract",
        "indexed_mutant_contract","command_mutant_contract",
        "determinism_replay","headless_frame_artifact","address_error_mutant_contract",
        "nbg1_mutant_contract","original_graphics_game_contract")),
    "vs_sh2_tracer":frozenset(("direct_load_assembled","sh2_tracer_fixture_contract","headless_tracer_record")),
    "vs_appkit_process":frozenset(("installed_consumer","appkit_audio_smoke")),
}


def registry_locks(registry):
    """{test name: RESOURCE_LOCK values} from a decoded `ctest --show-only=json-v1` registry."""
    installed.require(registry.get("kind")=="ctestInfo" and isinstance(registry.get("tests"),list),"lock_registry")
    locks={}
    for test in registry["tests"]:
        name=test.get("name") if isinstance(test,dict) else None
        properties=test.get("properties",[]) if isinstance(test,dict) else None
        installed.require(isinstance(name,str) and name not in locks and isinstance(properties,list),"lock_registry")
        values=set()
        for prop in properties:
            installed.require(isinstance(prop,dict) and isinstance(prop.get("name"),str),"lock_registry")
            if prop["name"]=="RESOURCE_LOCK":
                value=prop.get("value")
                installed.require(isinstance(value,list) and value and all(isinstance(v,str) for v in value),
                    "lock_registry")
                values.update(value)
        locks[name]=frozenset(values)
    return locks


def check_lock_groups(registry):
    """Each group's holders equal LOCK_GROUPS[group] & registered names (nonempty); no other lock."""
    locks=registry_locks(registry)
    for name,values in sorted(locks.items()):
        unknown=sorted(values-set(LOCK_GROUPS))
        installed.require(not unknown,"lock_unknown:"+name+":"+",".join(unknown))
    for group,members in sorted(LOCK_GROUPS.items()):
        expected=members&set(locks)
        installed.require(expected,"lock_group_empty:"+group)
        holders={name for name,values in locks.items() if group in values}
        installed.require(not expected-holders,"lock_group_missing:"+group+":"+",".join(sorted(expected-holders)))
        installed.require(not holders-expected,"lock_group_extra:"+group+":"+",".join(sorted(holders-expected)))
    return locks


SANITIZER_PATTERNS=[":[0-9]+:[0-9]+: runtime error: ","==[0-9]+==ERROR: [A-Za-z]*Sanitizer","SUMMARY: [A-Za-z]*Sanitizer:"]


def check_sanitizer_regex(registry):
    """Every registered test carries exactly the three sanitizer FAIL_REGULAR_EXPRESSION patterns (D-09)."""
    installed.require(registry.get("kind")=="ctestInfo" and isinstance(registry.get("tests"),list) and
        registry["tests"],"sanitizer_regex_registry")
    for test in registry["tests"]:
        values=[p.get("value") for p in test.get("properties",[]) if p.get("name")=="FAIL_REGULAR_EXPRESSION"]
        installed.require(values==[SANITIZER_PATTERNS],"sanitizer_regex_missing:"+str(test.get("name")))


AUDIO_CONSUMER="tests/installed/audio_consumer.c"
AUDIO_FIXTURE="tests/fixtures/audio-four-cell-game/"


def audio_consumer_literals(source):
    """The consumer's schedule macros and literal tables, parsed by their anchored declarations."""
    values={}
    for name in ("SCHEDULE_START","SCHEDULE_STEP","SCHEDULE_END"):
        found=re.findall(r"^#define "+name+r" UINT64_C\(([0-9]+)\)$",source,re.M)
        installed.require(len(found)==1,"audio_literal_parse:"+name)
        values[name]=int(found[0])
    for name in ("STEPS","CHECKPOINTS","CUE_WINDOWS","ONSET_BOUND","NONZERO_FRAMES","PEAK","PREFIX_STEP"):
        found=re.findall(r"^#define "+name+r" ([0-9]+)U(?: /\*.*\*/)?$",source,re.M)
        installed.require(len(found)==1,"audio_literal_parse:"+name)
        values[name]=int(found[0])
    for kind,name,dims in (("uint32_t","schedule_buttons",(16,)),("uint32_t","cue_windows",(5,3)),
            ("uint32_t","checkpoint_words",(17,7)),("uint32_t","checkpoint_cue_words",(17,3)),
            ("int16_t","collect_frames",(96,2)),("int16_t","win_frames",(192,2)),("int16_t","replay_frames",(64,2))):
        found=re.findall(r"^static const "+kind+" "+name+"".join(r"\[([0-9]+)\]" for _ in dims)+r" = \{(.*?)\};$",
            source,re.M|re.S)
        installed.require(len(found)==1,"audio_literal_parse:"+name)
        *declared,body=found[0]
        installed.require(tuple(int(d) for d in declared)==dims,"audio_literal_parse:"+name)
        number=r"-?[0-9]+"
        if len(dims)==1:
            installed.require(re.fullmatch(r"\s*"+number+r"(\s*,\s*"+number+r")*\s*",body),"audio_literal_parse:"+name)
            rows=[int(v) for v in body.split(",")]
        else:
            row=r"\{\s*"+number+r"(?:\s*,\s*"+number+r")*\s*\}"
            installed.require(re.fullmatch(r"\s*"+row+r"(\s*,\s*"+row+r")*\s*",body),"audio_literal_parse:"+name)
            rows=[[int(v) for v in r.split(",")] for r in re.findall(r"\{([^{}]*)\}",body)]
            installed.require(all(len(r)==dims[1] for r in rows),"audio_literal_parse:"+name)
        installed.require(len(rows)==dims[0],"audio_literal_parse:"+name)
        values[name]=rows
    table=re.findall(r"^static const cue_literal cues\[4\] = \{(.*)\};$",source,re.M)
    installed.require(len(table)==1,"audio_literal_parse:cues")
    values["cues"]={int(i):(n,int(c)) for i,n,c in re.findall(r"\[([0-9])\] = \{([a-z]+)_frames, ([0-9]+)\}",table[0])}
    return values


def check_audio_literals(source, vectors, manifest):
    """The C literals equal expected-vectors.json and the manifest's observed onsets (Phase 18 D-09)."""
    c=audio_consumer_literals(source)
    s=vectors["schedule"]
    installed.require(c["SCHEDULE_START"]==s["start"] and c["SCHEDULE_STEP"]==s["step"] and
        c["SCHEDULE_END"]==s["end"] and c["STEPS"]==s["steps"]==len(s["buttons"]) and
        c["schedule_buttons"]==s["buttons"],"audio_literal_schedule")
    cadence=vectors["cadence"]["ticks_per_frame"]
    installed.require(cadence==512 and len(vectors["windows"])==s["steps"] and all(
        w["step"]==k and w["window_start_frame"]==(s["start"]+k*s["step"])//cadence and w["frames"]==s["step"]//cadence
        for k,w in enumerate(vectors["windows"])),"audio_literal_windows")
    cues=vectors["cues"]
    installed.require(c["cues"]=={cue["cue_id"]:(name,cue["frame_count"]) for name,cue in cues.items()},"audio_literal_cue_table")
    for name,cue in cues.items():
        frames=c[name+"_frames"]
        digest=sha("".join("%d %d\n" % (left,right) for left,right in frames).encode("ascii"))
        installed.require(frames==cue["frames"] and len(frames)==cue["frame_count"] and digest==cue["sha256"] and
            all(f!=[0,0] for f in frames),"audio_literal_frames:"+name)
    cue_steps={w["step"]:w["cue"] for w in vectors["windows"] if w["cue"] is not None}
    rows=c["cue_windows"]
    installed.require(c["CUE_WINDOWS"]==len(rows)==len(cue_steps) and [r[0] for r in rows]==sorted(cue_steps) and
        all(r[1]==cues[cue_steps[r[0]]]["cue_id"] for r in rows),"audio_literal_cue_ids")
    onsets=manifest["observations"]["onset_frames"]
    installed.require(c["ONSET_BOUND"]==vectors["onset_bound_frames"] and sorted(onsets)==sorted(str(r[0]) for r in rows) and
        all(type(onsets[str(r[0])]) is int and r[2]==onsets[str(r[0])]<=c["ONSET_BOUND"] for r in rows),"audio_literal_onsets")
    checkpoints=vectors["checkpoints"]
    installed.require(c["CHECKPOINTS"]==len(checkpoints)==s["steps"]+1 and
        [k["tick"] for k in checkpoints]==[s["start"]+k*s["step"] for k in range(s["steps"])]+[s["end"]] and
        c["checkpoint_words"]==[k["words"] for k in checkpoints] and
        c["checkpoint_cue_words"]==[k["cue_words"] for k in checkpoints],"audio_literal_checkpoints")
    used=[f for r in rows for f in cues[cue_steps[r[0]]]["frames"]]
    installed.require(c["NONZERO_FRAMES"]==len(used) and c["PEAK"]==max(abs(v) for f in used for v in f) and
        min(cue_steps)<c["PREFIX_STEP"]<s["steps"],"audio_literal_totals")
    return c


def ctest_command(build):
    """The ctest that configured this tree (CMakeCache.txt), else the one on PATH."""
    try:
        data=(Path(build)/"CMakeCache.txt").read_bytes()
    except OSError:
        data=b""
    if len(data)<=1<<20:
        for line in data.decode("utf-8","replace").splitlines():
            if line.startswith("CMAKE_CTEST_COMMAND:INTERNAL="):
                return line.split("=",1)[1]
    found=shutil.which("ctest")
    installed.require(found,"lock_registry_ctest")
    return found


# Read-only ctest listings, each collected at most once per contract process (D-02): the contract's
# CTest TIMEOUT is 10 s and its margin under real host load is unobserved, so the registry tests share these.
_LISTINGS={}
# The unfiltered json-v1 registry is the largest listing. Its raw bytes carry the absolute checkout
# and build-dir paths in every command; the registry content bound below normalizes both, but the
# collector must first read the raw stream. A dedicated cap keeps the shared 64 KiB default for every
# other child while letting this one listing reach its own path-independent 73728-byte content bound.
REGISTRY_STREAM_LIMIT=128*1024


def listing(kind):
    """Raw stdout of one listing-only ctest form on this tree: names (-N), headless (filtered json-v1)
    or registry (unfiltered json-v1). No test runs; each form is a nested ctest call made once."""
    if kind not in _LISTINGS:
        ctest=ctest_command(ARGS.build_dir)
        argv={"names":[ctest,"--test-dir",str(ARGS.build_dir),"-N"],
              "headless":headless_ctest_argv(ctest,ARGS.build_dir)+["--show-only=json-v1"],
              "registry":[ctest,"--test-dir",str(ARGS.build_dir),"--show-only=json-v1"]}[kind]
        if kind=="registry":
            p=interaction_record.collect(argv,deadline=10,limit=REGISTRY_STREAM_LIMIT)
        else:
            p=interaction_record.collect(argv,deadline=10)
        status={key:p[key] for key in ("return_code","timed_out","error","reaped","stdout_truncated","stderr_truncated")}
        if not (p["reaped"] and not p["timed_out"] and not p["error"] and p["return_code"]==0 and
                not p["stdout_truncated"] and not p["stderr_truncated"]):
            raise AssertionError("listing "+kind+": "+repr(status))
        _LISTINGS[kind]=p["stdout"]
    return _LISTINGS[kind]


def tree_cache(name):
    """One BOOL cache entry of this tree, or None."""
    try:
        data=(Path(ARGS.build_dir)/"CMakeCache.txt").read_bytes()
    except OSError:
        return None
    found=re.findall(r"^"+re.escape(name)+r":BOOL=(\w+)$",data.decode("utf-8","replace"),re.M)
    return found[-1] if found else None


def native_expected():
    """AppKit tests and --native are registered only on a macOS tree with both switches ON (D-20)."""
    return platform.system()=="Darwin" and tree_cache("VS_ENABLE_APPKIT")=="ON" and tree_cache("VS_ENABLE_NATIVE_TESTS")=="ON"


def expected_names():
    return set(REQUIRED) if native_expected() else set(REQUIRED)-APPKIT_TESTS


def sha(data):
    return hashlib.sha256(data).hexdigest()


def png_chunk(kind, data):
    return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data))


def png_image(width=640, height=448, raw=None, color=6):
    # Valid, explicitly synthetic validator input; no rendered/native claim.
    if raw is None:
        raw=(b"\0"+bytes(width*(4 if color==6 else 3)))*height
    return (b"\x89PNG\r\n\x1a\n"+png_chunk(b"IHDR",struct.pack(">IIBBBBB",width,height,8,color,0,0,0))+
            png_chunk(b"IDAT",zlib.compress(raw))+png_chunk(b"IEND",b""))


def native_record():
    record=dict(schema_version=3,component="appkit-background",profile=4,status="pass",detail="none",
        timer_callbacks=1,lifecycle_pass=True,negative_controls=[],observations=[],
        safety=[dict(safe=True,policy=2,active=False,windows=0,has_responder=False)])
    record.update({key:0 for key in ("activation_requests","window_requests","key_requests","order_requests",
        "responder_requests","policy_requests","active_notifications","key_notifications","main_notifications")})
    cases=[(1,0,0,0,1),(0,1,1,0,2),(0,1,1,0,2),(1,1,1,0,3),(1,1,1,0,3),
        (2,5,2,0,4),(2,5,2,0,4),(3,13,3,1,5),(3,13,3,1,5),(1,0,0,0,6),(1,0,0,0,6),(1,0,0,0,384)]
    for k,(cell,mask,count,won,frame_id) in enumerate(cases):
        record["observations"].append(dict(profile=3 if k==11 else 4,
            tick=393216 if k==11 else 2097152+min(k,9)*524288,frame_id=frame_id,cell=cell,mask=mask,count=count,
            won=won,raw_and_semantic_pass=True,capture_pass=True,shell_pass=True,literal_samples=16,capture_width=640,capture_height=448))
    return record


def item(classification,record=None):
    return dict(classification=classification,expected=classification,reaped=True,record=record,
        return_code=0 if classification=="pass" else 1)


class QualificationEvidence(unittest.TestCase):
    def setUp(self):
        reader=installed.read_regular
        def observed_read(path,*args,**kwargs):
            try:
                return reader(path,*args,**kwargs)
            except ValueError as error:
                if str(error)=="copy_changed":
                    print("Validator input changed during read: "+Path(path).name,file=sys.stderr)
                raise
        probe=patch.object(installed,"read_regular",observed_read)
        probe.start();self.addCleanup(probe.stop)
        # The shared system temp directory changes as unrelated processes create
        # entries. Keep our inputs under this build's quiet, owned parent so the
        # no-follow reader can retain its strict ancestor metadata comparisons.
        self.tmp=tempfile.TemporaryDirectory(dir=ARGS.build_dir)
        self.addCleanup(self.tmp.cleanup)
        self.build=Path(self.tmp.name).resolve()
        for name in (*installed.GENERATED.values(),"fixtures/vdp1-diagnostic/build-evidence.json",
                     "fixtures/original-four-cell-graphics/build-evidence.json",
                     "fixtures/audio-four-cell-game/build-evidence.json"):
            dest=self.build/name;dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(ARGS.build_dir/name,dest)
        for source in (ARGS.build_dir/"CMakeFiles").glob("*/CMakeCCompiler.cmake"):
            dest=self.build/source.relative_to(ARGS.build_dir);dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(source,dest)
        for name in ("CMakeCache.txt","CMakeFiles/virtuasaturn.dir/flags.make"):
            dest=self.build/name;dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(ARGS.build_dir/name,dest)
        instrumented=b"-fsanitize=address,undefined" in (self.build/"CMakeFiles/virtuasaturn.dir/flags.make").read_bytes()
        self.mode="sanitize" if instrumented else "native"
        (self.build/"libvirtuasaturn.a").write_bytes(b"offline controlled archive")
        self.report=dict(schema_version=2,component="installed-route-evidence",status="pass",mode=self.mode,
            run_id="a"*32,owner_pid=os.getppid(),invocation_id="b"*32,generator="Unix Makefiles",
            copied_inputs=installed.inventory(self.build),sources=installed.source_identities(self.build),
            fixture_admissions=installed.fixture_admissions(self.build),tools=installed.build_tools(self.build),
            isolation={key:True for key in ("outside_roots","old_prefix_absent","installed_archive","installed_header",
                "build_inputs_checked","runtime_cwd_outside_roots","sanitizer_interface_checked")},identities={},artifacts={})
        r=self.report
        r["copy_bounds"]=dict(per_file=65536,aggregate=installed.TOTAL_CAP,actual=sum(i["bytes"] for i in r["copied_inputs"].values()))
        targets=["installed-consumer","installed_graphics_consumer","installed_audio_consumer","original_game_contract"]
        sources=["consumer.c","graphics_consumer.c","audio_consumer.c","tests/original_game_contract.c"]
        if sys.platform=="darwin":
            targets += ["virtuasaturn-appkit","appkit_background_smoke"]
            sources += ["src/host/macos/appkit_host.m","src/host/macos/main.m","tests/appkit_background_smoke.m"]
        r["build_contract"]=dict(consumer_configuration="Release",ndebug=True,consumer_instrumented=instrumented,
            core_instrumented=instrumented,executable_targets=targets,compile_sources=sources,
            **{key:"c"*64 for key in ("compile_commands_sha256","link_commands_sha256","core_flags_sha256")})
        r["build_contract"]["core_flags_sha256"]=installed.sha(self.build/"CMakeFiles/virtuasaturn.dir/flags.make")
        artifacts=self.build/"installed-artifacts";artifacts.mkdir()
        for name in targets+["archive","header"]+sorted(installed.PACKAGE_METADATA):
            data=((installed.ROOT/"include/virtuasaturn/core.h").read_bytes() if name=="header" else
                  (self.build/"libvirtuasaturn.a").read_bytes() if name=="archive" else b"offline control: "+name.encode())
            (artifacts/name).write_bytes(data)
            r["artifacts"][name]=dict(artifact="installed-artifacts/"+name,bytes=len(data),sha256=sha(data))
            r["identities"][name]=sha(data)
            if name in installed.PACKAGE_METADATA:
                r["artifacts"][name]["installed_name"]={"package_config":"VirtuaSaturnConfig.cmake",
                    "package_targets":"VirtuaSaturnTargets.cmake","package_targets_configuration":"VirtuaSaturnTargets-debug.cmake"}[name]
        r["graphics_public"]=dict(schema_version=1,component="graphics-public-evidence",status="pass",runs={},
            identities=dict(runner_sha256=r["identities"]["installed_graphics_consumer"],
                diagnostic_sha256=r["copied_inputs"]["resources/vdp1-diagnostic.bin"]["sha256"],
                game_sha256=r["copied_inputs"]["resources/original-four-cell-graphics.bin"]["sha256"]))
        for name,detail in {"positive":"none","wrong-diagnostic-marker":"diagnostic_marker",
                "wrong-diagnostic-pixel":"diagnostic_composition","wrong-semantic":"game_semantic",
                "wrong-pixel":"game_pixel","withheld-input":"game_semantic"}.items():
            r["graphics_public"]["runs"][name]=dict(schema_version=1,component="installed-graphics-public",
                status="pass" if name=="positive" else "fail",detail=detail,checkpoints=11 if name=="positive" else 0,
                full_frame_bytes=143360,timing_seconds=dict(diagnostic=.01,game=.01))
        # Shaped like audio_public(): five exact child records, the copied runner/image identities and the
        # Phase 17 PCM digest literal. Explicitly synthetic; no consumer ran.
        r["audio_public"]=dict(schema_version=1,component="audio-public-evidence",status="pass",
            runs={name:installed.audio_record(name) for name in installed.AUDIO_RUNS},stages={},
            identities=dict(runner_sha256=r["identities"]["installed_audio_consumer"],
                image_sha256=r["copied_inputs"]["resources/audio-four-cell-game.bin"]["sha256"]),
            pcm_sha256=installed.PHASE17_PCM_SHA256,pcm_bytes=installed.AUDIO_PCM_BYTES)
        legacy=dict(schema_version=1,component="original-game-evidence",status="pass",controls={},runs=[item("pass",
            dict(schema_version=1,component="original-game",profile=3,status="pass",split_invariance=True,completed_checkpoints=49,
                observations=[dict(semantic_pass=True,pixel_pass=True,split_pass=True,tick=393216+k*32768,
                    frame=dict(width=320,height=224,stride=640,id=(393216+k*32768)//1024)) for k in range(50)]))])
        for name,detail in zip(("wrong-semantic","wrong-pixel","no-input","missing-frame","truncated-frame","malformed-frame",
            "unsupported-profile","guest-fault","launch","timeout","crash","cleanup-refusal"),
            ("initial_semantics","initial_pixels","game_semantics","frame_unavailable","frame_capacity","frame_geometry",
            "load","guest_fault","harness_failure","timeout","crash","cleanup_failure")):
            legacy["controls"][name]=item(detail)
        self.components={"original_game":legacy}
        if sys.platform=="darwin":
            native=dict(schema_version=1,component="appkit-evidence",status="pass",runs={"success":item("pass",native_record())},
                controls={},captures={},production=dict(explicit_image_argument=True,background_close=True,profile=4,return_code=0,reaped=True))
            for name,detail in {"native-failures":"pass","guest-fault":"guest_time_or_fault","launch":"harness_failure",
                "malformed-output":"malformed_output","timeout":"timeout","crash":"crash","cleanup-refusal":"cleanup_failure"}.items():
                native["controls"][name]=item(detail,native_record() if name in ("native-failures","guest-fault") else None)
            native["controls"]["timeout"]["descendant_reaped"]=True
            native["controls"]["guest-fault"]["record"].update(status="fail",detail="guest_time_or_fault")
            native["controls"]["native-failures"]["record"]["negative_controls"]=[dict(control=name,detail=detail,observed_success=False)
                for name,detail in {"wrong-semantic":"semantic","wrong-pixel":"capture_pixel","no-input":"semantic",
                    "missing-frame":"raw_frame","malformed-frame":"frame_geometry","missing-capture":"capture_missing"}.items()]
            captures=self.build/"appkit-captures";captures.mkdir()
            for name in ("initial","win","replay","fault","legacy-initial"):
                data=png_image()
                (captures/(name+".png")).write_bytes(data)
                native["captures"][name+".png"]=dict(bytes=len(data),sha256=sha(data))
            self.components["appkit_background"]=native
        for name,component in self.components.items():
            game="original-game" if name=="original_game" else "original-four-cell-graphics"
            component["identities"]=dict(runner_sha256=r["identities"]["original_game_contract" if name=="original_game" else "appkit_background_smoke"],
                image_sha256=r["copied_inputs"]["resources/"+game+".bin"]["sha256"],
                manifest_sha256=r["copied_inputs"]["tests/fixtures/"+game+"/manifest.json"]["sha256"])
            if name!="original_game":
                component["identities"].update(app_sha256=r["identities"]["virtuasaturn-appkit"],
                    legacy_image_sha256=r["copied_inputs"]["resources/original-game.bin"]["sha256"],
                    legacy_manifest_sha256=r["copied_inputs"]["tests/fixtures/original-game/manifest.json"]["sha256"])
        self.marker={key:r[key] for key in ("run_id","mode","owner_pid","invocation_id")}
        self.marker["build_contract_sha256"]=sha(json.dumps(r["build_contract"],sort_keys=True).encode())
        self.write()

    def write(self):
        for name,component in self.components.items():
            artifact="original-game-evidence.json" if name=="original_game" else "appkit-evidence.json"
            data=json.dumps(component).encode();(self.build/artifact).write_bytes(data)
            self.report[name]=dict(artifact=artifact,sha256=sha(data),identities=component["identities"],
                run_id=self.report["run_id"],mode=self.report["mode"])
        (self.build/"installed-run.json").write_text(json.dumps(self.marker))
        (self.build/"installed-consumer.json").write_text(json.dumps(self.report))

    def validate(self):
        return installed.validate_evidence(self.build,self.mode,"all",invocation="b"*32)

    def test_exact_required_set(self):
        tests=[ET.fromstring('<testcase name="'+name+'" status="run"/>') for name in sorted(REQUIRED)]
        validate_required_tests(tests)
        for change in (lambda rows:rows.pop(),lambda rows:rows.append(copy.deepcopy(rows[0])),
                lambda rows:rows[0].set("name","unexpected"),lambda rows:rows[0].set("status","notrun"),
                lambda rows:ET.SubElement(rows[0],"skipped"),lambda rows:ET.SubElement(rows[0],"failure")):
            rows=copy.deepcopy(tests);change(rows)
            with self.subTest(change=change),self.assertRaises(ValueError):validate_required_tests(rows)

    def test_current_and_mutated_reports(self):
        self.validate()
        baseline=copy.deepcopy(self.report)
        mutations=[("evidence_schema",lambda r:r.update(schema_version=1)),
            ("evidence_invocation",lambda r:r.update(run_id="0"*32)),
            ("evidence_invocation",lambda r:r.update(mode="native" if self.mode=="sanitize" else "sanitize")),
            ("evidence_invocation",lambda r:r.update(status="skip")),
            ("evidence_invocation",lambda r:r.update(invocation_id="0"*32)),
            ("evidence_sources",lambda r:r["sources"].update({"src/core.c":"0"*64})),
            ("evidence_copy_closure",lambda r:r["copied_inputs"].pop("resources/vdp1-diagnostic.bin")),
            ("evidence_copy_identity",lambda r:r["copied_inputs"]["resources/original-four-cell-graphics.bin"].update(sha256="0"*64)),
            ("evidence_admissions",lambda r:r["fixture_admissions"]["vdp1-diagnostic"].update(admission_sha256="0"*64)),
            ("evidence_targets",lambda r:r["build_contract"]["executable_targets"].append("old-focus-runner")),
            ("evidence_compile_sources",lambda r:r["build_contract"]["compile_sources"].append("private.c")),
            ("evidence_instrumentation",lambda r:r["build_contract"].update(consumer_instrumented=not (self.mode=="sanitize"))),
            ("evidence_build_contract",lambda r:r["build_contract"].update(link_commands_sha256="0"*64)),
            ("evidence_tools",lambda r:r["tools"].update(compiler="stale")),
            ("evidence_graphics_result",lambda r:r["graphics_public"]["runs"]["wrong-semantic"].update(status="pass")),
            ("evidence_graphics_result",lambda r:r["graphics_public"]["runs"]["wrong-pixel"].update(status="pass")),
            ("evidence_graphics_result",lambda r:r["graphics_public"]["runs"]["withheld-input"].update(status="pass")),
            ("evidence_graphics_result",lambda r:r["graphics_public"]["runs"]["positive"].update(full_frame_bytes=1)),
            ("evidence_audio_result",lambda r:r["audio_public"]["runs"]["wrong-sample"].update(status="pass")),
            ("evidence_audio_result",lambda r:r["audio_public"]["runs"]["no-drain"].update(status="pass")),
            ("evidence_audio_result",lambda r:r["audio_public"]["runs"]["positive"].update(detail="audio_sample")),
            ("evidence_audio_result",lambda r:r["audio_public"]["runs"]["withheld-input"].update(nonzero_frames=544)),
            ("evidence_audio_pcm",lambda r:r["audio_public"].update(pcm_sha256="0"*64)),
            ("evidence_audio_pcm",lambda r:r["audio_public"].update(pcm_bytes=40956)),
            ("evidence_audio_identity",lambda r:r["audio_public"]["identities"].update(image_sha256="0"*64)),
            ("evidence_targets",lambda r:r["build_contract"]["executable_targets"].remove("installed_audio_consumer")),
            ("evidence_compile_sources",lambda r:r["build_contract"]["compile_sources"].remove("audio_consumer.c")),
            ("evidence_copy_closure",lambda r:r["copied_inputs"].pop("resources/audio-four-cell-game.bin")),
            ("evidence_admissions",lambda r:r["fixture_admissions"]["audio-four-cell-game"].update(admission_sha256="0"*64)),
            ("evidence_sources",lambda r:r["sources"].update(
                {"tests/fixtures/audio-four-cell-game/expected-vectors.json":"0"*64}))]
        for reason,mutation in mutations:
            self.report=copy.deepcopy(baseline);mutation(self.report);self.write()
            with self.subTest(reason=reason),self.assertRaisesRegex(ValueError,reason):self.validate()
        self.report=baseline;self.write();self.validate()

    def test_headless_modes_are_never_canonical_evidence(self):
        # D-14: a headless installed report must not be accepted, or read, as canonical installed evidence.
        self.validate()
        for mode in ("headless","headless-sanitize"):
            self.report["mode"]=self.marker["mode"]=mode;self.write()
            with self.subTest(mode=mode,asked=mode),self.assertRaisesRegex(ValueError,"^evidence_schema$"):
                installed.validate_evidence(self.build,mode,"all",invocation="b"*32)
            with self.subTest(mode=mode,asked=self.mode),self.assertRaisesRegex(ValueError,"^evidence_invocation$"):
                installed.validate_evidence(self.build,self.mode,"all",invocation="b"*32)
        self.report["mode"]=self.marker["mode"]=self.mode;self.write();self.validate()
        # The headless file names are never read: a record under them leaves the canonical names missing.
        (self.build/"installed-consumer.json").rename(self.build/"installed-headless.json")
        (self.build/"installed-run.json").rename(self.build/"installed-headless-run.json")
        with self.assertRaises((ValueError,OSError)):self.validate()

    def test_component_and_capture_mutations(self):
        baseline=copy.deepcopy(self.components)
        changes=[("original_game",lambda c:c.update(schema_version=0),"evidence_public_pass"),
            ("original_game",lambda c:c["runs"][0]["record"]["observations"][0].update(pixel_pass=False),"evidence_public_pass")]
        if sys.platform=="darwin":
            changes += [("appkit_background",lambda c:c["runs"]["success"]["record"].update(schema_version=1),"evidence_native_safety"),
                ("appkit_background",lambda c:c["runs"]["success"]["record"].update(activation_requests=1),"evidence_native_safety"),
                ("appkit_background",lambda c:c["runs"]["success"]["record"]["safety"][0].update(policy=1),"evidence_native_safety"),
                ("appkit_background",lambda c:c["runs"]["success"]["record"]["observations"][0].update(capture_pass=False),"evidence_native_checkpoint"),
                ("appkit_background",lambda c:c["controls"]["native-failures"]["record"]["negative_controls"][0].update(observed_success=True),"evidence_native_negatives"),
                ("appkit_background",lambda c:c["controls"]["native-failures"]["record"]["negative_controls"][1].update(observed_success=True),"evidence_native_negatives"),
                ("appkit_background",lambda c:c["captures"].pop("legacy-initial.png"),"evidence_capture_set"),
                ("appkit_background",lambda c:c["captures"]["initial.png"].update(sha256="0"*64),"evidence_capture_digest")]
        for name,mutation,reason in changes:
            self.components=copy.deepcopy(baseline);mutation(self.components[name]);self.write()
            with self.subTest(reason=reason),self.assertRaisesRegex(ValueError,reason):self.validate()
        self.components=baseline;self.write();self.validate()

    def test_reference_and_component_closure(self):
        self.validate()
        path=self.build/"installed-consumer.json";baseline=path.read_bytes()
        for mutation,reason in ((lambda r:r["original_game"].update(run_id="0"*32),"evidence_reference"),
                (lambda r:r["original_game"].update(mode="stale"),"evidence_reference"),
                (lambda r:r.pop("graphics_public"),None),
                (lambda r:r.pop("audio_public"),None),
                (lambda r:r["audio_public"]["runs"].pop("no-drain"),"evidence_audio_runs"),
                (lambda r:r.pop("original_game"),None),
                (lambda r:r["graphics_public"]["runs"].pop("positive"),"evidence_graphics_runs")):
            report=json.loads(baseline);mutation(report);path.write_text(json.dumps(report))
            if reason:
                with self.assertRaisesRegex(ValueError,reason):self.validate()
            else:
                with self.assertRaises(KeyError):self.validate()
        path.write_bytes(baseline);self.validate()

    def test_audio_digest_tie(self):
        """--validate audio: the record's PCM digest equals Phase 17's audio-digest.json and the literal."""
        report=self.validate()
        path=self.build/"evidence/audio-four-cell-game/main/audio-digest.json"
        path.parent.mkdir(parents=True)
        pcm=installed.PHASE17_PCM_SHA256;image=report["copied_inputs"]["resources/audio-four-cell-game.bin"]["sha256"]
        good='{"schema_version":1,"pcm_sha256":"%s","image_sha256":"%s"}' % (pcm,image)
        path.write_text(good)
        self.assertEqual(installed.validate_audio_digest(self.build,report)["pcm_sha256"],pcm)
        argv=["installed_consumer.py","--build-dir",str(self.build),"--validate","audio"]+(
            ["--sanitize"] if self.mode=="sanitize" else [])
        def cli():
            with patch.object(sys,"argv",argv),patch("builtins.print"):return installed.main()
        self.assertEqual(cli(),0)
        for name,data in (("changed pcm",good.replace(pcm,"0"*64)),("changed image",good.replace(image,"0"*64)),
                ("duplicated key",good[:-1]+',"pcm_sha256":"%s"}' % pcm),("missing key",'{"image_sha256":"%s"}' % image),
                ("malformed",good[:-1]),("oversized",good+" "*65536)):
            path.write_text(data)
            with self.subTest(name),self.assertRaisesRegex(ValueError,"^audio_digest_tie$"):
                installed.validate_audio_digest(self.build,report)
        # A digest file that agrees with a record off the pinned literal still fails.
        off=copy.deepcopy(report);off["audio_public"]["pcm_sha256"]="0"*64
        path.write_text(good.replace(pcm,"0"*64))
        with self.assertRaisesRegex(ValueError,"^audio_digest_tie$"):installed.validate_audio_digest(self.build,off)
        path.unlink()
        with self.assertRaisesRegex(ValueError,"^audio_digest_tie$"):installed.validate_audio_digest(self.build,report)
        self.assertEqual(cli(),1)

    def test_png_structure_and_bounded_decode(self):
        valid=png_image()
        installed.validate_capture_png(valid,640,448)
        installed.validate_capture_png(png_image(color=2),640,448)
        # Match native ancillary metadata and consecutive split IDAT chunks.
        start=33;size=struct.unpack_from(">I",valid,start)[0]
        compressed=valid[start+8:start+8+size]
        split=(valid[:start]+png_chunk(b"sRGB",b"\0")+png_chunk(b"IDAT",compressed[:5])+
               png_chunk(b"IDAT",compressed[5:])+valid[-12:])
        installed.validate_capture_png(split,640,448)
        bad_crc=bytearray(valid);bad_crc[32]^=1
        row=b"\0"+bytes(640*4)
        malformed=[b"\x89PNG\r\n\x1a\nplain text",valid[:40],bytes(bad_crc),valid[:-12],valid+b"trailing",
            valid[:33]+png_chunk(b"IDAT",compressed[:-2])+valid[-12:],
            png_image(raw=row*449),png_image(raw=row*447),png_image(raw=b"\5"+row[1:]+row*447),
            valid[:33]+png_chunk(b"WHAT",b"")+valid[33:],
            valid[:8]+png_chunk(b"IHDR",struct.pack(">IIBBBBB",1601,448,8,6,0,0,0))+valid[33:],
            valid[:33]+valid[8:33]+valid[33:],valid[:33]+valid[-12:],
            valid[:33]+png_chunk(b"IDAT",compressed[:5])+png_chunk(b"sRGB",b"\0")+
                png_chunk(b"IDAT",compressed[5:])+valid[-12:],
            valid[:33]+png_chunk(b"IDAT",compressed+zlib.compress(row))+valid[-12:]]
        for number,data in enumerate(malformed):
            with self.subTest(case=number),self.assertRaisesRegex(ValueError,"^evidence_capture_png$"):
                installed.validate_capture_png(data,640,448)
        with self.assertRaisesRegex(ValueError,"^evidence_capture_dimensions$"):
            installed.validate_capture_png(png_image(width=641),640,448)
        installed.validate_capture_png(valid,640,448)

    @unittest.skipUnless(sys.platform=="darwin","native report validator is Darwin-only")
    def test_persisted_png_corruption_and_checkpoint_dimensions(self):
        self.validate()
        native=self.components["appkit_background"]
        valid=png_image();bad_crc=bytearray(valid);bad_crc[32]^=1
        for capture,index in zip(("initial","win","replay","fault","legacy-initial"),(0,7,9,10,11)):
            name=capture+".png";path=self.build/"appkit-captures"/name
            mutations=[(valid[:40],"evidence_capture_png"),(bytes(bad_crc),"evidence_capture_png"),
                (png_image(width=641),"evidence_capture_dimensions"),(valid[:-12],"evidence_capture_png"),
                (valid+b"trailing","evidence_capture_png")]
            for data,reason in mutations:
                # Update both hashes so the PNG predicate, not stale identity, must reject.
                path.write_bytes(data);native["captures"][name]=dict(bytes=len(data),sha256=sha(data));self.write()
                with self.subTest(capture=capture,reason=reason),self.assertRaisesRegex(ValueError,"^"+reason+"$"):
                    self.validate()
            path.write_bytes(valid);native["captures"][name]=dict(bytes=len(valid),sha256=sha(valid))
            bitmap=native["runs"]["success"]["record"]["observations"][index]
            bitmap["capture_width"]=641;self.write()
            with self.subTest(checkpoint=index),self.assertRaisesRegex(ValueError,"^evidence_capture_dimensions$"):
                self.validate()
            bitmap["capture_width"]=640;self.write();self.validate()

    def test_missing_malformed_swapped_and_changed_files(self):
        self.validate()
        for name in ("installed-run.json","installed-consumer.json","original-game-evidence.json","installed-artifacts/header",
                     *(("appkit-evidence.json","appkit-captures/initial.png") if sys.platform=="darwin" else ())):
            path=self.build/name;data=path.read_bytes();path.unlink()
            with self.subTest(name=name),self.assertRaises((ValueError,KeyError,OSError)):self.validate()
            path.write_bytes(data+b"corrupt")
            with self.subTest(name=name),self.assertRaises((ValueError,KeyError,OSError)):self.validate()
            path.write_bytes(data)
        if sys.platform=="darwin":
            a=self.build/"original-game-evidence.json";b=self.build/"appkit-evidence.json"
            data=a.read_bytes();a.write_bytes(b.read_bytes())
            with self.assertRaisesRegex(ValueError,"evidence_report_digest"):self.validate()
            a.write_bytes(data)
        self.validate()

    def test_strict_json_and_inventory_never_launches(self):
        for data in (b'{"schema_version":1,"schema_version":2}',b'{"number":NaN}',b'[]',b'{'):
            with self.subTest(data=data),self.assertRaises(ValueError):installed.decode(data)
        with patch.object(installed,"collect",side_effect=AssertionError("inventory launched child")):
            inventory=installed.inventory(self.build)
        self.assertEqual(set(inventory),set(installed.COPY_MANIFEST.values()))
        self.assertLessEqual(sum(i["bytes"] for i in inventory.values()),installed.TOTAL_CAP)

    def test_copy_payload_cap_boundaries(self):
        # No child process: the real no-follow reader and the real manifest, caps patched only here.
        self.assertEqual((installed.TOTAL_CAP,installed.FILE_CAP),(262144,65536))
        total=sum(i["bytes"] for i in installed.inventory_items(self.build).values())
        with patch.object(installed,"TOTAL_CAP",total):
            self.assertEqual(sum(i["bytes"] for i in installed.inventory(self.build).values()),total)
        with patch.object(installed,"TOTAL_CAP",total-1),self.assertRaisesRegex(ValueError,"copy_total_size"):
            installed.inventory(self.build)
        for size,reason in ((installed.FILE_CAP,None),(installed.FILE_CAP+1,"copy_file_size")):
            path=self.build/("cap-%d.bin"%size);path.write_bytes(b"x"*size)
            if reason is None:self.assertEqual(len(installed.read_regular(path)),size)
            else:
                with self.assertRaisesRegex(ValueError,reason):installed.read_regular(path)
        # Headroom is recorded as exact integers, never rounded: at least 40000 bytes free.
        self.assertLessEqual(total,installed.TOTAL_CAP-40000,"copy_headroom:%d_free"%(installed.TOTAL_CAP-total))

    def test_builder_input_limit_boundary(self):
        import sh2_admission
        tree=ast.parse((installed.ROOT/"scripts/build_sh2_tracer.py").read_bytes())
        limit=[eval(compile(ast.Expression(n.value),"limit","eval")) for n in tree.body
               if isinstance(n,ast.Assign) and any(getattr(t,"id","")=="INPUT_LIMIT" for t in n.targets)]
        self.assertEqual(limit,[65536])
        for size,reason in ((65536,None),(65537,"file_size_limit")):
            path=self.build/("input-%d.bin"%size);path.write_bytes(b"y"*size)
            if reason is None:self.assertEqual(len(sh2_admission.bounded_read(path,65536)),size)
            else:
                with self.assertRaisesRegex(Exception,reason):sh2_admission.bounded_read(path,65536)
        source=(installed.ROOT/"scripts/build_sh2_tracer.py").stat().st_size
        self.assertLessEqual(source,55000,"builder_headroom:%d_free"%(65536-source))

    def test_other_instrumentation_mode_is_sensitive(self):
        # Controlled flag bytes test mode validation; no instrumented execution claim.
        flags=self.build/"CMakeFiles/virtuasaturn.dir/flags.make"
        instrumented=self.mode!="sanitize"
        flags.write_text("-fsanitize=address,undefined" if instrumented else "controlled native flags")
        self.mode="sanitize" if instrumented else "native"
        self.report["mode"]=self.marker["mode"]=self.mode
        contract=self.report["build_contract"]
        contract.update(core_flags_sha256=installed.sha(flags),consumer_instrumented=instrumented,core_instrumented=instrumented)
        self.marker["build_contract_sha256"]=sha(json.dumps(contract,sort_keys=True).encode())
        self.write();self.validate()
        flags.write_text("mismatched flags")
        with self.assertRaisesRegex(ValueError,"evidence_core_flags"):self.validate()


class CopyImportClosure(unittest.TestCase):
    """Repository files only, no build tree or launch (D-12)."""
    def test_copied_python_imports_resolve_to_the_manifest(self):
        destinations=set(installed.COPY_MANIFEST.values())
        seen=0
        for name in sorted(installed.COPY_MANIFEST):
            if not name.endswith(".py"):continue
            seen+=1
            tree=ast.parse((installed.ROOT/name).read_bytes())
            roots={a.name.split(".")[0] for n in ast.walk(tree) if isinstance(n,ast.Import) for a in n.names}
            roots|={n.module.split(".")[0] for n in ast.walk(tree) if isinstance(n,ast.ImportFrom) and n.level==0 and n.module}
            for root in sorted(roots):
                with self.subTest(file=name,module=root):
                    self.assertTrue(root in sys.stdlib_module_names or "tests/"+root+".py" in destinations,
                                    "import_closure:"+name+":"+root)
        self.assertGreaterEqual(seen,3)
        for wrapper in ("tests/original_game_record.py","tests/appkit_host_runner.py"):
            tree=ast.parse((installed.ROOT/wrapper).read_bytes())
            local={n.module for n in ast.walk(tree) if isinstance(n,ast.ImportFrom) and n.module and
                   n.module.split(".")[0] not in sys.stdlib_module_names}
            self.assertEqual(local,{"bounded_process"},wrapper)
        self.assertNotIn("tests/interaction_record.py",installed.COPY_MANIFEST)
        self.assertIn("tests/bounded_process.py",installed.COPY_MANIFEST)


class AudioConsumerLiterals(unittest.TestCase):
    """Repository files only, no build tree or launch: the installed audio consumer's literal tables
    cannot drift from the Phase 17 vectors and the manifest's observed onsets unnoticed (D-09)."""
    def test_audio_consumer_literal_drift(self):
        source=installed.read_regular(installed.ROOT/AUDIO_CONSUMER).decode("utf-8")
        vectors=installed.decode(installed.read_regular(installed.ROOT/AUDIO_FIXTURE/"expected-vectors.json"))
        manifest=installed.decode(installed.read_regular(installed.ROOT/AUDIO_FIXTURE/"manifest.json"))
        literals=check_audio_literals(source,vectors,manifest)
        self.assertEqual(literals["cue_windows"],[[2,1,4],[7,1,4],[10,2,0],[13,3,5],[15,1,2]])
        def edit(old,new):
            self.assertEqual(source.count(old),1,old)
            return source.replace(old,new)
        def bump(pattern):
            changed,count=re.subn(pattern,lambda m:m.group(1)+str(int(m.group(2))+1),source,count=1)
            self.assertEqual(count,1,pattern)
            return changed
        moved=copy.deepcopy(manifest);moved["observations"]["onset_frames"]["7"]+=1
        controls=[(bump(r"(collect_frames\[96\]\[2\] = \{\s*\{)(-?[0-9]+)"),manifest,"^audio_literal_frames:collect$"),
            (bump(r"(replay_frames\[64\]\[2\] = \{(?:\s*\{[^}]*\},){40}\s*\{-?[0-9]+, )(-?[0-9]+)"),manifest,
                "^audio_literal_frames:replay$"),
            (edit("{13, 3, 5}","{13, 3, 6}"),manifest,"^audio_literal_onsets$"),
            (source,moved,"^audio_literal_onsets$"),
            (edit("{10, 2, 0}, {13, 3, 5}","{10, 3, 0}, {13, 2, 5}"),manifest,"^audio_literal_cue_ids$"),
            (edit("{1448298311, 1, 2, 5, 2, 0, 40}","{1448298311, 1, 2, 5, 2, 0, 41}"),manifest,"^audio_literal_checkpoints$"),
            (bump(r"(checkpoint_cue_words\[17\]\[3\] = \{(?:\s*\{[^}]*\},){16}\s*\{[0-9]+, )([0-9]+)"),manifest,
                "^audio_literal_checkpoints$"),
            (edit("schedule_buttons[16] = {32, 4,","schedule_buttons[16] = {32, 5,"),manifest,"^audio_literal_schedule$"),
            (edit("#define PEAK 16256U","#define PEAK 16257U"),manifest,"^audio_literal_totals$")]
        for changed,pins,reason in controls:
            with self.subTest(reason=reason),self.assertRaisesRegex(ValueError,reason):
                check_audio_literals(changed,vectors,pins)
        # Frames (two cues), onsets, cue ids, checkpoints, schedule and totals: seven distinct messages.
        self.assertEqual(len({reason for _,_,reason in controls}),7)
        self.assertEqual(check_audio_literals(source,vectors,manifest),literals)


class ResourceLockGroups(unittest.TestCase):
    """Registry-only drift control: lists the CTest registry and never runs a test."""
    def test_resource_lock_groups(self):
        registry=installed.decode(listing("registry"))
        locks=check_lock_groups(registry)
        self.assertIn("vs_build_tree",locks["qualification_evidence_contract"])
        member=sorted(LOCK_GROUPS["vs_build_tree"]&set(locks))[0]
        outsider=sorted(set(locks)-set().union(*LOCK_GROUPS.values()))[0]
        def mutated(change):
            copied=copy.deepcopy(registry)
            for test in copied["tests"]:
                change(test)
            return copied
        def drop(test):
            # A member loses vs_build_tree; any other lock it holds (vs_appkit_process) stays.
            if test["name"]!=member:return
            for prop in test["properties"]:
                if prop["name"]=="RESOURCE_LOCK":prop["value"]=[v for v in prop["value"] if v!="vs_build_tree"]
            test["properties"]=[prop for prop in test["properties"] if prop["name"]!="RESOURCE_LOCK" or prop["value"]]
        def gain(lock):
            def change(test):
                if test["name"]==outsider:test.setdefault("properties",[]).append(dict(name="RESOURCE_LOCK",value=[lock]))
            return change
        controls=[(mutated(drop),"^lock_group_missing:vs_build_tree:"+member+"$"),
            (mutated(gain("vs_sh2_tracer")),"^lock_group_extra:vs_sh2_tracer:"+outsider+"$"),
            (mutated(gain("vs_unlisted")),"^lock_unknown:"+outsider+":vs_unlisted$"),
            (dict(registry,tests=[t for t in registry["tests"] if t["name"] not in LOCK_GROUPS["vs_sh2_tracer"]]),
                "^lock_group_empty:vs_sh2_tracer$")]
        for changed,reason in controls:
            with self.subTest(reason=reason),self.assertRaisesRegex(ValueError,reason):check_lock_groups(changed)
        self.assertEqual(check_lock_groups(registry),locks)


class PublicIdentityControls(unittest.TestCase):
    """graphics_public with a stub runner (no process launch): identities are fixed before the children run."""
    @staticmethod
    def stub(label, command, success=False):
        flag=command[-1] if command[-1].startswith("--wrong") or command[-1]=="--withheld-input" else None
        name=flag[2:] if flag else "positive"
        code,detail={"positive":(0,"none"),"wrong-diagnostic-marker":(1,"diagnostic_marker"),
            "wrong-diagnostic-pixel":(1,"diagnostic_composition"),"wrong-semantic":(1,"game_semantic"),
            "wrong-pixel":(1,"game_pixel"),"withheld-input":(1,"game_semantic")}[name]
        record=dict(schema_version=1,component="installed-graphics-public",detail=detail,
            status="pass" if code==0 else "fail",checkpoints=11 if code==0 else 0,full_frame_bytes=143360,
            timing_seconds=dict(diagnostic=0.25,game=0.5))
        return dict(return_code=code,timed_out=False,error=None,reaped=True,
            stdout=(json.dumps(record)+"\n").encode(),stderr=b"",stdout_truncated=False,stderr_truncated=False)

    def test_graphics_identity_is_independent_of_the_result_builder(self):
        with tempfile.TemporaryDirectory(prefix="vs-identity-") as directory:
            root=Path(directory)
            files=[root/name for name in ("runner","diagnostic","game")]
            for number,path in enumerate(files):path.write_bytes(bytes([number+1])*32)
            result=installed.graphics_public(*files,run=self.stub)
            self.assertEqual(result["identities"],dict(runner_sha256=sha(files[0].read_bytes()),
                diagnostic_sha256=sha(files[1].read_bytes()),game_sha256=sha(files[2].read_bytes())))
            with patch.object(installed,"sha",lambda path:"0"*64),self.assertRaisesRegex(ValueError,"^evidence_graphics_identity$"):
                installed.graphics_public(*files,run=self.stub)


class SanitizerRegexRegistry(unittest.TestCase):
    """Registry-only: every test fails on report text, a removed property is rejected, and the listing stays small."""
    def test_every_registration_carries_the_patterns(self):
        raw=listing("registry")
        # The bound measures registry content (names, commands, properties), not the absolute
        # checkout/build-dir path length: normalize both the checkout root and this tree's build
        # directory so the sanitize tree's longer path does not count against it.
        normalized=raw.replace(str(Path(ARGS.build_dir).resolve()).encode(),b"<build>")
        normalized=normalized.replace(str(installed.ROOT).encode(),b"<root>")
        # 80 KiB keeps the content bound under the 128 KiB collector stream cap; the
        # Phase 32 tests pushed the normalized registry past the old 60000-byte bound,
        # the Phase 36 original-indexed-game registration pushed it past 64 KiB and
        # the Phase 53 address-error registrations push it past 72 KiB. This is a
        # harness listing cap, not a product time/size/tick bound.
        self.assertLessEqual(len(normalized),81920)
        registry=installed.decode(raw)
        check_sanitizer_regex(registry)
        name=registry["tests"][0]["name"]
        def without(change):
            copied=copy.deepcopy(registry)
            change(copied["tests"][0])
            return copied
        def drop(test):test["properties"]=[p for p in test["properties"] if p["name"]!="FAIL_REGULAR_EXPRESSION"]
        def narrow(test):
            for p in test["properties"]:
                if p["name"]=="FAIL_REGULAR_EXPRESSION":p["value"]=p["value"][:2]
        for change in (drop,narrow):
            with self.subTest(change=change.__name__),self.assertRaisesRegex(ValueError,"^sanitizer_regex_missing:"+re.escape(name)+"$"):
                check_sanitizer_regex(without(change))
        self.assertFalse(bounded_process.sanitizer_report_present(raw))


NATIVE_GATE="APPLE AND VS_ENABLE_APPKIT AND VS_ENABLE_NATIVE_TESTS"
GATE_EXEMPT=frozenset(("appkit_audio_runner_self_test",))


def cmake_lines(text):
    """Non-comment CMake lines (no comment in this file's strings contains a hash)."""
    return [line.split("#",1)[0] for line in text.splitlines()]


def check_native_gating(cmake_text):
    """Source-structure check of CMakeLists.txt (D-20): the option defaults OFF and is declared once; both
    AppKit smoke registrations and every --native token sit directly inside the exact three-part condition."""
    lines=cmake_lines(cmake_text)
    declared=[m.group(1) for line in lines for m in [re.match(r"\s*option\(\s*VS_ENABLE_NATIVE_TESTS\s+\"[^\"]*\"\s+(\w+)\s*\)",line)] if m]
    installed.require(declared==["OFF"] and not any(re.match(r"\s*set\(\s*VS_ENABLE_NATIVE_TESTS\b",l) for l in lines),
        "native_option_default")
    stack=[];registered=set();tokens=0
    for line in lines:
        match=re.match(r"\s*(if|elseif|else|endif)\s*\((.*)\)\s*$",line,re.I)
        if match:
            word,condition=match.group(1).lower()," ".join(match.group(2).split())
            if word=="if":stack.append(condition)
            elif word=="elseif" and stack:stack[-1]=condition
            elif word=="else" and stack:stack[-1]="else:"+stack[-1]
            elif word=="endif" and stack:stack.pop()
            continue
        innermost=stack[-1] if stack else ""
        test=re.match(r"\s*add_test\(\s*NAME\s+(\S+)",line)
        if test and test.group(1).startswith("appkit_") and test.group(1) not in GATE_EXEMPT:
            registered.add(test.group(1))
            installed.require(innermost==NATIVE_GATE,"native_gate_missing")
        for _ in re.finditer(r"(?<![\w-])--native(?![\w-])",line):
            tokens+=1
            installed.require(innermost==NATIVE_GATE,"native_gate_missing")
    installed.require(registered>=APPKIT_TESTS and tokens>=1,"native_gate_missing")


def check_native_registry(registry,native_expected):
    """Unfiltered json-v1 registry: AppKit tests and the installed route's --native appear together, and only
    when expected (macOS, AppKit ON and the native-tests option ON)."""
    installed.require(registry.get("kind")=="ctestInfo" and isinstance(registry.get("tests"),list),"native_registry")
    commands={t.get("name"):t.get("command") for t in registry["tests"]}
    route=commands.get("installed_consumer")
    installed.require(isinstance(route,list) and route,"native_registry")
    present=APPKIT_TESTS&set(commands)
    if native_expected:
        installed.require(present==APPKIT_TESTS and "--native" in route,"native_registry")
    else:
        installed.require(not present and "--native" not in route,"native_registry")


def headless_registry(commands=None):
    """A synthetic json-v1 registry of exactly the HEADLESS tests (explicit controlled input, nothing runs)."""
    commands=commands or {}
    return dict(kind="ctestInfo",tests=[dict(name=name,command=commands.get(name,[sys.executable,"tests/"+name+".py"]),
        properties=[]) for name in sorted(HEADLESS)])


class HeadlessGate(unittest.TestCase):
    """Classification, selection verdicts, mode logic and record rules (D-04..D-08, D-21). Pure functions
    on synthetic data, plus read-only listings of the configured tree; no test or check is run."""
    def code(self,function,*args,**kwargs):
        with self.assertRaises(ValueError) as caught:
            function(*args,**kwargs)
        return str(caught.exception)

    def test_invariants_on_the_real_sets(self):
        self.assertEqual(len(HEADLESS),71)
        self.assertTrue({"sanitizer_halt_contract","appkit_audio_runner_self_test","profile6_runner_contract",
                         "profile6_guest_proof","scu_raster_contract","profile6_interrupt_guest",
                         "profile6_mutant_contract","command_profile_contract",
                         "indexed_mutant_contract","original_command_game_contract",
                         "command_oracle_self_check","command_mutant_contract"}<=HEADLESS)
        self.assertTrue(HEADLESS.isdisjoint(NATIVE))
        self.assertEqual(set(HEADLESS)|set(NATIVE),set(REQUIRED))
        check_selection_sets(REQUIRED,HEADLESS,NATIVE)
        source=ast.parse(inspect.getsource(check))
        values=[n.value for n in source.body if isinstance(n,ast.Assign) and
                any(isinstance(t,ast.Name) and t.id=="HEADLESS" for t in n.targets)]
        self.assertEqual(len(values),1)
        self.assertIsInstance(values[0],ast.Set,"HEADLESS must be a literal, never derived from REQUIRED")

    def test_gate_record_facts(self):
        """BND-01: the Phase 38 gate record keeps every required fact, label and
        citation marker. The token set is the stable contract; a fact whose
        recheck gap was recorded may cite no specific page."""
        phase = installed.ROOT / ".planning/phases/38-research-gate-contract-truth-up-and-profile-9-identity"
        if not phase.is_dir():
            phase = installed.ROOT / ".planning/milestones/v1.8-phases/38-research-gate-contract-truth-up-and-profile-9-identity"
        text = " ".join((phase / "38-GATE.md").read_text(encoding="utf-8").casefold().split())
        required = ["sptype","prisa","prisb","prisc","prisd","cmdlink","cmdctrl","14-12",
                    "0x7ffe0","0x20","4096","[s]","[i]","[u]","model policy","8bpp",
                    "call/return","what would falsify"]
        for token in required:
            with self.subTest(token=token):
                self.assertIn(token, text,
                              f"38-GATE.md is missing required gate token: {token}")

    def test_skipped_row_is_never_a_pass(self):
        """D-11: a skipped row for either skip-capable Phase 20 test makes the gate report required_tests_not_passed."""
        tests=[ET.fromstring('<testcase name="'+name+'" status="run"/>') for name in sorted(REQUIRED)]
        validate_required_tests(tests)
        for name in ("sh2_decode_oracle","sh2_kernel_oracle"):
            rows=copy.deepcopy(tests)
            row=[r for r in rows if r.get("name")==name]
            self.assertEqual(len(row),1)
            ET.SubElement(row[0],"skipped")
            with self.subTest(name=name),self.assertRaises(ValueError) as caught:validate_required_tests(rows)
            self.assertEqual(str(caught.exception),"required_tests_not_passed")

    def test_set_mutations(self):
        controls=[(set(),NATIVE,"selection_empty"),
            (set(HEADLESS)|{"installed_consumer"},NATIVE,"selection_overlap"),
            (set(HEADLESS)-{"media_contract"},NATIVE,"selection_incomplete"),
            (set(HEADLESS)|{"not_a_required_test"},NATIVE,"selection_incomplete"),
            (HEADLESS,set(NATIVE)-{"installed_consumer"},"selection_incomplete")]
        for headless,native,reason in controls:
            with self.subTest(reason=reason):
                self.assertEqual(self.code(check_selection_sets,REQUIRED,headless,native),reason)
        self.assertEqual(self.code(check_selection_sets,REQUIRED,list(HEADLESS)+["media_contract"],NATIVE),"selection_overlap")
        self.assertEqual(self.code(check_selection_sets,REQUIRED,HEADLESS,list(NATIVE)+["installed_consumer"]),"selection_overlap")

    def test_listing_and_registry_mutations(self):
        names=sorted(REQUIRED-APPKIT_TESTS)
        text="Test project x\n"+"".join("  Test #%d: %s\n" % (k+1,n) for k,n in enumerate(names))+"\nTotal Tests: %d\n" % len(names)
        self.assertEqual(parse_listing(text.encode()),names)
        for label,data in (("empty",b""),("no total",text.replace("Total Tests","Total Test").encode()),
                ("count",text.replace("Total Tests: %d" % len(names),"Total Tests: %d" % (len(names)+1)).encode()),
                ("two totals",(text+"Total Tests: %d\n" % len(names)).encode()),
                ("non ascii",text.encode()+b"\xff"),("unparsable",b"garbage\n")):
            with self.subTest(label=label):
                self.assertEqual(self.code(parse_listing,data),"registry_listing")
        self.assertEqual(parse_listing(b"Total Tests: 0\n"),[])
        expected=set(names)
        check_registry(names,expected);check_registry(list(reversed(names)),expected)
        controls=[([],"selection_empty"),(names+[names[0]],"registry_duplicate"),
            (names+["new_native_test"],"registry_unclassified"),(names[1:],"registry_missing"),
            (names[1:]+["new_native_test"],"registry_unclassified")]
        for changed,reason in controls:
            for order in (changed,list(reversed(changed))):
                with self.subTest(reason=reason):
                    self.assertEqual(self.code(check_registry,order,expected),reason)

    def test_selection_mutations(self):
        check_headless_selection(headless_registry(),HEADLESS)
        good={"installed_graphics_public":[sys.executable,"tests/installed_consumer.py","--build-dir","b","--graphics-public-only"],
              "audio_oracle_self_check":[sys.executable,"tests/appkit_audio_runner.py","--self-test"]}
        check_headless_selection(headless_registry(good),HEADLESS)
        def mutate(change):
            registry=headless_registry(good);change(registry["tests"]);return registry
        def command(name,value):
            def change(tests):
                for test in tests:
                    if test["name"]==name:test["command"]=value
            return change
        def prop(name,value):
            def change(tests):
                for test in tests:
                    if test["name"]==name:test["properties"]=[dict(name=value,value=["x"])]
            return change
        installed_script="tests/installed_consumer.py"
        controls=[("selection_mismatch",lambda t:t.pop()),("selection_mismatch",lambda t:t.append(dict(t[0]))),
            ("selection_mismatch",lambda t:t.append(dict(name="appkit_audio_smoke",command=["x"],properties=[]))),
            ("selection_mismatch",lambda t:t[0].update(name="renamed")),
            ("selection_empty",lambda t:t.clear()),
            ("selection_fixture",prop("media_contract","FIXTURES_REQUIRED")),
            ("selection_fixture",prop("media_contract","FIXTURES_SETUP")),
            ("selection_command",command("media_contract",[])),
            ("selection_command",command("media_contract",["/x/virtuasaturn-appkit"])),
            ("selection_command",command("media_contract",["/x/appkit_background_smoke"])),
            ("selection_command",command("media_contract",[sys.executable,"/x/appkit_background_smoke"])),
            ("selection_command",command("media_contract",[sys.executable,"tests/appkit_host_runner.py"])),
            ("selection_command",command("media_contract",[sys.executable,installed_script,"--build-dir","b"])),
            ("selection_command",command("media_contract",[sys.executable,installed_script,"--graphics-public-only","--native"])),
            ("selection_command",command("media_contract",[sys.executable,installed_script,"--graphics-public-only","/x/appkit_audio_smoke"])),
            ("selection_command",command("media_contract",[sys.executable,"tests/media_contract.py","--native"])),
            ("selection_command",command("media_contract",[sys.executable,"tests/media_contract.py","/x/virtuasaturn-appkit"])),
            ("selection_command",command("media_contract",[sys.executable,"tests/appkit_audio_runner.py","--runner","r"]))]
        for reason,change in controls:
            registry=mutate(change)
            for order in (registry,dict(registry,tests=list(reversed(registry["tests"])))):
                with self.subTest(reason=reason):
                    self.assertEqual(self.code(check_headless_selection,order,HEADLESS),reason)
        self.assertEqual(self.code(check_headless_selection,dict(headless_registry(),kind="other"),HEADLESS),"selection_kind")

    def test_native_cache_assertion(self):
        """WR-01/D-15: main asserts VS_ENABLE_NATIVE_TESTS:BOOL=OFF after the AppKit assertion, before the registry stage."""
        source=inspect.getsource(check.main)
        self.assertEqual(source.count("headless_native_tests_cache"),1)
        pattern=re.search(r're\.search\(r"(\^VS_ENABLE_NATIVE_TESTS:BOOL=OFF\$)",cache_text,re\.MULTILINE\) is not None,"headless_native_tests_cache"',source)
        self.assertIsNotNone(pattern)
        appkit=source.index("headless_appkit_cache")
        native=source.index("headless_native_tests_cache")
        self.assertLess(appkit,native)
        self.assertLess(native,source.index('run("registry"'))
        self.assertLess(native,source.index('"selection"'))
        self.assertLess(native,source.index('"ctest",headless_run_argv'))
        rule=re.compile(pattern.group(1),re.MULTILINE)
        for text in ("VS_ENABLE_NATIVE_TESTS:BOOL=OFF\n","//n\nVS_ENABLE_APPKIT:BOOL=OFF\nVS_ENABLE_NATIVE_TESTS:BOOL=OFF\n"):
            self.assertIsNotNone(rule.search(text),text)
        for text in ("VS_ENABLE_NATIVE_TESTS:BOOL=ON\n","","//VS_ENABLE_NATIVE_TESTS:BOOL=OFF\n","VS_ENABLE_NATIVE_TESTS:BOOL=OFFX\n",
                "VS_ENABLE_NATIVE_TESTS:STRING=OFF\n"):
            with self.subTest(text=text):
                self.assertIsNone(rule.search(text))

    def test_mode_selection_and_load(self):
        for system,flags,mode in (("Darwin",(True,False,False),"headless"),("Darwin",(True,False,True),"headless-sanitize"),
                ("Darwin",(False,True,False),"native"),("Darwin",(False,True,True),"sanitize"),
                ("Linux",(False,False,False),"native"),("Linux",(False,False,True),"sanitize"),
                ("Linux",(True,False,False),"headless"),("Linux",(False,True,False),"native")):
            self.assertEqual(select_mode(system,*flags),mode,(system,flags))
        for flags in ((False,False,False),(False,False,True)):
            self.assertEqual(self.code(select_mode,"Darwin",*flags),"native_flag_required")
        for system in ("Darwin","Linux"):
            self.assertEqual(self.code(select_mode,system,True,True,False),"mode_flags_conflict")
        cpus=18
        self.assertEqual(parallel_level(True,[18.0,1,1],cpus),min(CTEST_PARALLEL,cpus))
        self.assertEqual(parallel_level(True,[18.01,1,1],cpus),1)
        self.assertEqual(parallel_level(True,None,cpus),1)
        self.assertEqual(parallel_level(False,None,cpus),min(CTEST_PARALLEL,cpus))
        self.assertEqual(parallel_level(False,[99.0,1,1],cpus),min(CTEST_PARALLEL,cpus))
        self.assertEqual(parallel_level(True,[2.0,1,1],2),min(CTEST_PARALLEL,2))
        # The measurable headless modes serialize under load; the canonical route stays fixed.
        self.assertEqual(select_mode("Darwin",True,False,True),"headless-sanitize")
        self.assertEqual(parallel_level(True,[cpus+1.0,0,0],cpus),1)
        loaded=dict()
        self.assertEqual(cost_record(loaded,1,cpus,[cpus+1.0,0,0],[cpus+1.0,0,0],True)["ctest_parallel_rule"],
                         "load_serial")
        self.assertEqual(cost_record(loaded,1,cpus,None,None,True)["ctest_parallel_rule"],"load_serial")
        self.assertEqual(cost_record(loaded,min(CTEST_PARALLEL,cpus),cpus,[0.5,0,0],[0.5,0,0],True)
                         ["ctest_parallel_rule"],"fixed")
        self.assertEqual(cost_record(loaded,min(CTEST_PARALLEL,cpus),cpus,None,None,False)
                         ["ctest_parallel_rule"],"fixed")
        # D-21: argv composed from simulated load values; nothing runs and no host load is generated.
        base=headless_ctest_argv("ctest","build/headless")
        def flag(argv):return argv[argv.index("-j")+1]
        busy=headless_run_argv("ctest","build/headless",[cpus+1.5,0,0],cpus,"j.xml")
        level=headless_run_argv("ctest","build/headless",[float(cpus),0,0],cpus,"j.xml")
        unknown=headless_run_argv("ctest","build/headless",None,cpus,"j.xml")
        self.assertEqual((flag(busy),flag(level),flag(unknown)),("1",str(min(CTEST_PARALLEL,cpus)),"1"))
        for argv in (busy,level,unknown):
            self.assertEqual(argv[:len(base)],base)
            self.assertIn("--no-tests=error",argv);self.assertIn("--output-on-failure",argv)
            self.assertEqual(argv[argv.index("--output-junit")+1],"j.xml")
        self.assertEqual(base[base.index("-R")+1],"^("+"|".join(sorted(HEADLESS))+")$")
        self.assertIn("--fixture-exclude-any",base);self.assertEqual(base[base.index("--fixture-exclude-any")+1],".*")
        self.assertTrue(native_load_refused("Darwin",[cpus+0.01,0,0],cpus))
        self.assertFalse(native_load_refused("Darwin",[float(cpus),0,0],cpus))
        self.assertFalse(native_load_refused("Darwin",None,cpus))
        self.assertFalse(native_load_refused("Linux",[999.0,0,0],cpus))

    def test_record_and_configure_rules(self):
        for mode in ("native","sanitize"):
            require_canonical(dict(mode=mode,status="pass"))
        record=dict(schema_version=2,mode="headless",canonical=False,not_run=sorted(NATIVE))
        for changed in (record,dict(record,mode="headless-sanitize"),dict(record,mode="native"),
                dict(mode="native",not_run=[]),dict(mode="native",canonical=False),dict(mode="other"),dict(),[],None):
            with self.subTest(record=changed):
                self.assertEqual(self.code(require_canonical,changed),"noncanonical_evidence")
        for system,mode,expected in (("Darwin","headless",["-DVS_ENABLE_APPKIT=OFF","-DVS_ENABLE_NATIVE_TESTS=OFF"]),
                ("Darwin","headless-sanitize",["-DVS_ENABLE_APPKIT=OFF","-DVS_ENABLE_NATIVE_TESTS=OFF"]),
                ("Linux","headless",["-DVS_ENABLE_APPKIT=OFF","-DVS_ENABLE_NATIVE_TESTS=OFF"]),
                ("Linux","headless-sanitize",["-DVS_ENABLE_APPKIT=OFF","-DVS_ENABLE_NATIVE_TESTS=OFF"]),
                ("Darwin","native",["-DVS_ENABLE_APPKIT=ON","-DVS_ENABLE_NATIVE_TESTS=ON"]),
                ("Darwin","sanitize",["-DVS_ENABLE_APPKIT=ON","-DVS_ENABLE_NATIVE_TESTS=ON"]),
                ("Linux","native",[]),("Linux","sanitize",[])):
            self.assertEqual(appkit_configure_arguments(system,mode),expected,(system,mode))
        self.assertEqual(self.code(appkit_configure_arguments,"Darwin","bare"),"mode_unknown")

    def test_real_registry_listings(self):
        """Read-only: the configured tree's unfiltered names and the headless subset of the
        unfiltered json-v1 registry. The filtered `-R` selection is validated by the gate
        itself, so this contract reuses the 128 KiB registry listing instead of a second
        filtered listing that can exceed the shared 64 KiB collector cap on long paths."""
        names=parse_listing(listing("names"))
        check_registry(names,expected_names());check_registry(list(reversed(names)),expected_names())
        self.assertEqual(self.code(check_registry,names[1:],expected_names()),"registry_missing")
        self.assertEqual(self.code(check_registry,names+["new_native_test"],expected_names()),"registry_unclassified")
        registry=installed.decode(listing("registry"))
        selection=dict(registry,tests=[t for t in registry["tests"] if t["name"] in HEADLESS])
        check_headless_selection(selection,HEADLESS)
        self.assertEqual({t["name"] for t in selection["tests"]},set(HEADLESS))
        self.assertEqual(set(names)&APPKIT_TESTS,APPKIT_TESTS if native_expected() else set())


class LaunchRefusals(unittest.TestCase):
    """check.main() with no mode flag cannot start anything or create a directory (T-19-01, T-19-05). The
    collector, process start and mkdir are patched to raise; no test passes --headless or --native."""
    def run_main(self,*argv):
        stderr=io.StringIO()
        with patch.object(check,"collect",side_effect=AssertionError("collect called")), \
                patch("subprocess.Popen",side_effect=AssertionError("Popen called")), \
                patch("pathlib.Path.mkdir",side_effect=AssertionError("mkdir called")), \
                patch.object(check.platform,"system",return_value="Darwin"), \
                patch.object(sys,"argv",["check.py",*argv]), contextlib.redirect_stderr(stderr):
            try:
                return check.main(),stderr.getvalue()
            except SystemExit as error:
                return error.code,stderr.getvalue()

    def test_missing_flag_refuses_before_any_side_effect(self):
        for argv in ((),("--sanitize",)):
            with self.subTest(argv=argv):
                code,text=self.run_main(*argv)
                self.assertEqual(code,2)
                for needle in ("native_flag_required","--headless (no native tests)",
                               "--native (full check; needs current native authority)"):
                    self.assertIn(needle,text)

    def test_shortened_and_conflicting_flags_exit_two(self):
        for argv in (("--nat",),("--head",),("--headless","--native"),("--hea","--sanitize"),("--nati",)):
            with self.subTest(argv=argv):
                self.assertEqual(self.run_main(*argv)[0],2)

    def test_refusal_precedes_the_first_mkdir(self):
        source=inspect.getsource(check.main)
        self.assertLess(source.index("select_mode"),source.index("build.mkdir"))
        self.assertLess(source.rindex("return 2"),source.index("build.mkdir"))
        self.assertGreater(source.index("build.mkdir"),source.index("native_load_refused"))
        # mkdir stays outside the guarded body so a broken refusal fails loudly instead of being recorded.
        self.assertLess(source.index("build.mkdir"),source.index("    try:\n        check_selection_sets"))


class NativeOptIn(unittest.TestCase):
    """The installed route refuses on macOS without --native, and CMake registers native work only on request.
    Hermetic or read-only: nothing is built, configured with AppKit ON or run."""
    def test_route_selection_matrix(self):
        for platform_name in ("darwin","linux","win32"):
            for native in (False,True):
                if platform_name=="darwin" and not native:
                    with self.assertRaisesRegex(ValueError,"^native_flag_required$"):
                        installed.route_selection(platform_name,native)
                else:
                    installed.route_selection(platform_name,native)

    def run_main(self,*argv):
        stdout=io.StringIO();stderr=io.StringIO()
        with patch.object(installed,"collect",side_effect=AssertionError("collect called")), \
                patch("subprocess.Popen",side_effect=AssertionError("Popen called")), \
                patch.object(installed.tempfile,"TemporaryDirectory",side_effect=AssertionError("temporary directory made")), \
                patch.object(sys,"platform","darwin"), patch.object(sys,"argv",["installed_consumer.py",*argv]), \
                contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            try:
                return installed.main(),stdout.getvalue()
            except SystemExit as error:
                return error.code,stdout.getvalue()

    def test_macos_run_path_refuses_without_the_flag(self):
        # Only --build-dir (a new empty directory): no consumer source or images, so even a broken
        # refusal stops at input_arguments and writes only inside this directory.
        with tempfile.TemporaryDirectory(dir=ARGS.build_dir) as empty:
            code,out=self.run_main("--build-dir",empty)
            self.assertEqual(code,2)
            self.assertEqual(json.loads(out),dict(status="fail",failure="native_flag_required"))
            self.assertEqual(os.listdir(empty),[])
            self.assertEqual(self.run_main("--build-dir",empty,"--nat")[0],2)
            self.assertEqual(os.listdir(empty),[])

    def test_native_gating_source_and_mutations(self):
        text=(installed.ROOT/"CMakeLists.txt").read_text()
        check_native_gating(text)
        def edit(old,new,count=1):
            self.assertGreaterEqual(text.count(old),count,old)
            return text.replace(old,new,1)
        three="if(APPLE AND VS_ENABLE_APPKIT AND VS_ENABLE_NATIVE_TESTS)"
        self.assertEqual(text.count(three),2)
        both=text.replace(three,"if(APPLE AND VS_ENABLE_APPKIT)")
        controls=[("native_option_default",edit('"Register native AppKit tests and run the installed route natively" OFF)',
                '"Register native AppKit tests and run the installed route natively" ON)')),
            ("native_option_default",text+"\noption(VS_ENABLE_NATIVE_TESTS \"again\" OFF)\n"),
            ("native_gate_missing",edit(three,"if(APPLE AND VS_ENABLE_APPKIT)")),
            ("native_gate_missing",both),
            ("native_gate_missing",text[:text.rindex(three)]+"if(APPLE AND VS_ENABLE_APPKIT)"+text[text.rindex(three)+len(three):]),
            ("native_gate_missing",edit("    # The AppKit tests start native programs: registered only when asked for (VS_ENABLE_NATIVE_TESTS).\n"
                "    "+three+"\n        add_test(NAME appkit_background_smoke",
                "    # moved\n    add_test(NAME appkit_background_smoke")),
            ("native_gate_missing",text.replace("add_test(NAME installed_consumer","if(BUILD_TESTING)\n    set(X --native)\n    endif()\n    add_test(NAME installed_consumer",1))]
        for number,(reason,mutated) in enumerate(controls):
            with self.subTest(reason=reason,mutation=number),self.assertRaisesRegex(ValueError,"^"+reason+"$"):
                check_native_gating(mutated)

    def test_native_registry_expectation(self):
        registry=installed.decode(listing("registry"))
        check_native_registry(registry,native_expected())
        route=[t for t in registry["tests"] if t["name"]=="installed_consumer"][0]
        self.assertEqual("--native" in route["command"],native_expected())
        def synthetic(appkit=(),flag=False):
            tests=[dict(name="installed_consumer",command=["py","installed_consumer.py"]+(["--native"] if flag else []))]
            tests+=[dict(name=name,command=["py"]) for name in appkit]
            return dict(kind="ctestInfo",tests=tests)
        check_native_registry(synthetic(),False)
        check_native_registry(synthetic(sorted(APPKIT_TESTS),True),True)
        for registry_,expected in ((synthetic(["appkit_audio_smoke"]),False),(synthetic(flag=True),False),
                (synthetic(sorted(APPKIT_TESTS),True),False),(synthetic(),True),(synthetic(sorted(APPKIT_TESTS)),True),
                (synthetic(["appkit_audio_smoke"],True),True),(dict(kind="ctestInfo",tests=[]),False)):
            with self.subTest(expected=expected),self.assertRaisesRegex(ValueError,"^native_registry$"):
                check_native_registry(registry_,expected)


NO_NATIVE_NAMES=("installed-headless.json","installed-headless-run.json","original-game-headless-evidence.json",
    "installed-headless-artifacts")
CANONICAL_NAMES=("installed-consumer.json","installed-run.json","original-game-evidence.json","installed-artifacts")
CANONICAL_ONLY_NAMES=CANONICAL_NAMES+("appkit-evidence.json","appkit-captures")


def check_consumer_appkit_gating(text):
    """The copied CMake file declares VS_CONSUMER_APPKIT once, default OFF, and mentions AppKit, AVFAudio or
    Objective-C only inside its single `if(APPLE AND VS_CONSUMER_APPKIT)` block (D-17)."""
    declarations=re.findall(r"^option\(VS_CONSUMER_APPKIT\b[^\n]*$",text,re.M)
    installed.require(len(declarations)==1 and declarations[0].rstrip().endswith(" OFF)") and
        text.count("option(VS_CONSUMER_APPKIT")==1,"consumer_option_default")
    gate="if(APPLE AND VS_CONSUMER_APPKIT)"
    installed.require(text.count(gate)==1 and len(re.findall(r"^\s*if\(APPLE\b",text,re.M))==1,"consumer_gate_missing")
    start=text.index(gate);end=text.index("\nendif()",start)
    outside=(text[:start]+text[end:]).replace(declarations[0],"")
    installed.require(re.search(r"appkit|avfaudio|objc|fobjc|\.mm?\b",outside,re.I) is None,"consumer_gate_missing")


class NoNativeRoute(unittest.TestCase):
    """Pure functions, static source checks and mutations for the no-native installed route (VER-08, D-14, D-17).
    Nothing is configured, built or run, and main() is never called with --no-native."""
    def code(self,function,*args,**kwargs):
        with self.assertRaises(ValueError) as caught:
            function(*args,**kwargs)
        return str(caught.exception)

    def absent(self,needle,text):
        # A failing check names the needle only; the searched source text is never echoed.
        self.assertTrue(needle not in text,"unexpected text: "+needle)

    def present(self,needle,text):
        self.assertTrue(needle in text,"missing text: "+needle)

    def test_route_selection_flags(self):
        for platform_name in ("darwin","linux","win32"):
            with self.subTest(platform=platform_name):
                self.assertEqual(self.code(installed.route_selection,platform_name,True,True),"route_flags_conflict")
                self.assertFalse(installed.route_selection(platform_name,False,True))
        self.assertTrue(installed.route_selection("darwin",True,False))
        self.assertTrue(installed.route_selection("darwin",True))
        self.assertEqual(self.code(installed.route_selection,"darwin",False,False),"native_flag_required")
        self.assertEqual(self.code(installed.route_selection,"darwin",False),"native_flag_required")
        for platform_name in ("linux","win32"):
            self.assertFalse(installed.route_selection(platform_name,False,False))
            self.assertFalse(installed.route_selection(platform_name,True,False))

    def test_route_outputs_share_no_name_with_the_canonical_route(self):
        headless=[installed.route_outputs(True,sanitize) for sanitize in (False,True)]
        canonical=[installed.route_outputs(False,sanitize) for sanitize in (False,True)]
        self.assertEqual([o["mode"] for o in headless],["headless","headless-sanitize"])
        self.assertEqual([o["mode"] for o in canonical],["native","sanitize"])
        keys=("report","marker","observation","artifacts")
        for output in headless:
            self.assertEqual(tuple(output[k] for k in keys),NO_NATIVE_NAMES)
            self.assertEqual(output["unlink"],("installed-headless.json","original-game-headless-evidence.json"))
            self.assertFalse(output["canonical"])
        for output in canonical:
            self.assertEqual(tuple(output[k] for k in keys),CANONICAL_NAMES)
            self.assertEqual(set(output["unlink"]),{"installed-consumer.json","original-game-evidence.json","appkit-evidence.json"})
            self.assertTrue(output["canonical"])
        self.assertTrue(set(NO_NATIVE_NAMES).isdisjoint(CANONICAL_ONLY_NAMES))
        names=lambda o:{o[k] for k in keys}|set(o["unlink"])
        for output in headless:
            self.assertTrue(names(output).isdisjoint(CANONICAL_ONLY_NAMES))
        for output in canonical:
            self.assertTrue(names(output).isdisjoint(NO_NATIVE_NAMES))

    def test_cache_assertion(self):
        installed.require_appkit_off("//note\nVS_ENABLE_APPKIT:BOOL=OFF\nOTHER:BOOL=ON\n","darwin")
        for text in ("VS_ENABLE_APPKIT:BOOL=ON\n","","VS_ENABLE_NATIVE_TESTS:BOOL=OFF\n","//VS_ENABLE_APPKIT:BOOL=OFF\n",
                "VS_ENABLE_APPKIT:BOOL=OFF\nVS_ENABLE_APPKIT:BOOL=ON\n","VS_ENABLE_APPKIT:BOOL=ON\nVS_ENABLE_APPKIT:BOOL=OFF\n",
                "VS_ENABLE_APPKIT:BOOL=OFFX\n","XVS_ENABLE_APPKIT:BOOL=OFF\n","VS_ENABLE_APPKIT:STRING=OFF\n",
                "VS_ENABLE_APPKIT:BOOL=OFF\r\n",None,b"VS_ENABLE_APPKIT:BOOL=OFF\n"):
            with self.subTest(text=text):
                self.assertEqual(self.code(installed.require_appkit_off,text,"darwin"),"no_native_requires_appkit_off")
        for platform_name in ("linux","win32"):
            installed.require_appkit_off("VS_ENABLE_APPKIT:BOOL=ON\n",platform_name)
            installed.require_appkit_off("",platform_name)

    def test_product_assertion(self):
        compile_commands=[dict(file="/t/src/consumer.c",command="cc -DNDEBUG -c consumer.c"),
            dict(file="/t/src/tests/original_game_contract.c",command="cc -DNDEBUG -c original_game_contract.c")]
        links=["cc consumer.o -o installed-consumer /p/lib/libvirtuasaturn.a\n",
            "cc game.o -o original_game_contract /p/lib/libvirtuasaturn.a -fsanitize=address,undefined\n"]
        installed.require_no_native_products(compile_commands,links)
        objective=dict(file="/t/src/src/host/macos/main.m",command="cc -fobjc-arc -c main.m")
        controls=[("objective-c source",compile_commands+[objective],links),
            ("objective-c++ source",compile_commands+[dict(file="/t/src/x.mm",command="c++ -c x.mm")],links),
            ("objective-c language flag",compile_commands+[dict(file="/t/src/x.c",command="cc -x objective-c -c x.c")],links),
            ("arc flag",compile_commands+[dict(file="/t/src/x.c",command="cc -fobjc-arc -c x.c")],links),
            ("AppKit framework link",compile_commands,links+["cc a.o -framework AppKit -o a\n"]),
            ("AVFAudio framework link",compile_commands,links+["cc a.o /System/AVFAudio.framework/AVFAudio -o a\n"]),
            ("AppKit host library link",compile_commands,links+["cc a.o libvirtuasaturn-appkit-host.a -o a\n"]),
            ("no compile commands",[],links),("no links",compile_commands,[]),
            ("malformed compile entry",compile_commands+["main.m"],links),
            ("compile entry without a file",[dict(command="cc -c x.c")],links),
            ("compile entry without a command",[dict(file="/t/src/x.c")],links),
            ("binary link text",compile_commands,[b"AppKit"])]
        for label,compiled,linked in controls:
            with self.subTest(label=label):
                self.assertEqual(self.code(installed.require_no_native_products,compiled,linked),"no_native_product")

    def test_configure_arguments_carry_the_option(self):
        source,dest,prefix=Path("/s"),Path("/d"),Path("/p")
        def expected(sanitize,native):
            return ["cmake","-G","Unix Makefiles","-S","/s","-B","/d","-DCMAKE_BUILD_TYPE=Release",
                "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON","-DVS_CONSUMER_SANITIZERS="+("ON" if sanitize else "OFF"),
                "-DVS_CONSUMER_APPKIT="+("ON" if native else "OFF"),"-DVS_RELOCATED_PREFIX=/p",
                "-DVirtuaSaturn_DIR=/p/lib/cmake/VirtuaSaturn","-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF",
                "-DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF"]
        for sanitize in (False,True):
            for native in (False,True):
                with self.subTest(sanitize=sanitize,native=native):
                    self.assertEqual(installed.configure_arguments(source,dest,prefix,sanitize,native),expected(sanitize,native))
        self.assertEqual(sum(a.startswith("-DVS_CONSUMER_APPKIT=") for a in
            installed.configure_arguments(source,dest,prefix,True,False)),1)
        main=inspect.getsource(installed.main)
        # Every probe and the restored-package build go through the one helper, which is the only configure.
        self.assertEqual(main.count("configure_arguments("),1)
        self.assertIsNotNone(re.search(r"configure_arguments\([^)]*\bnative\)",main))
        self.absent('"-S"',main)
        self.absent("VS_CONSUMER_APPKIT",main)

    def test_run_path_uses_one_native_predicate(self):
        source=inspect.getsource(installed.main)
        run_path=source[source.index("start=time.monotonic()"):]
        self.absent("sys.platform",run_path)
        self.assertGreaterEqual(len(re.findall(r"\bnative\b",run_path)),3)
        self.assertIsNotNone(re.search(r"native\s*=\s*route_selection\(",source))
        self.absent('"darwin"',run_path)

    def test_assertions_precede_the_first_write_and_the_first_built_binary(self):
        source=inspect.getsource(installed.main)
        self.assertEqual((source.count("require_appkit_off("),source.count("require_no_native_products(")),(1,1))
        cache=source.index("require_appkit_off(")
        self.assertLess(source.index("route_selection("),cache)
        self.present("args.no_native",source[source.index("route_selection("):cache])
        for write in (".write_text(",".unlink(",".mkdir(","publish_regular(","admit_copy(","shutil."):
            with self.subTest(write=write):
                self.assertGreater(source.index(write),cache)
        products=source.index("require_no_native_products(")
        self.present("args.no_native",source[products-120:products])
        self.assertGreater(products,source.index('run("build"'))
        self.assertGreater(products,source.index('"target_link_inputs"'))
        first_binary=source.index('report["graphics_public"] = graphics_public(')
        self.assertLess(products,first_binary)
        for later in ('report["audio_public"] = audio_public(',"original_game_record.py",'run("execute"'):
            with self.subTest(later=later):
                self.assertGreater(source.index(later),products)

    def test_main_never_names_an_output_file_it_must_not_write(self):
        source=inspect.getsource(installed.main)
        for name in CANONICAL_NAMES+NO_NATIVE_NAMES:
            with self.subTest(name=name):
                self.absent(name,source)
        for name in CANONICAL_NAMES+NO_NATIVE_NAMES:
            with self.subTest(route_outputs=name):
                self.present(name,inspect.getsource(installed.route_outputs))

    def test_no_native_record_is_marked_non_canonical(self):
        self.assertEqual(tuple(installed.NO_NATIVE_NOT_RUN),("appkit_copy_controls","virtuasaturn-appkit",
            "appkit_background_smoke","appkit_background_observation"))
        source=inspect.getsource(installed.main)
        self.assertIsNotNone(re.search(r"if args\.no_native:\s*\n\s*report\.update\(canonical=False,not_run=",source))

    def test_copied_cmake_gating_and_mutations(self):
        text=(installed.ROOT/"tests/installed/CMakeLists.txt").read_text()
        check_consumer_appkit_gating(text)
        gate="if(APPLE AND VS_CONSUMER_APPKIT)"
        declaration=re.search(r"^option\(VS_CONSUMER_APPKIT[^\n]*\n",text,re.M)
        self.assertIsNotNone(declaration)
        moved=text.replace(gate+"\n    enable_language(OBJC)\n","enable_language(OBJC)\n"+gate+"\n")
        controls=[("consumer_option_default",text.replace(declaration.group(0),declaration.group(0).replace(" OFF)"," ON)"))),
            ("consumer_option_default",text.replace(declaration.group(0),"")),
            ("consumer_option_default",text+declaration.group(0)),
            ("consumer_gate_missing",text.replace(gate,"if(APPLE)")),
            ("consumer_gate_missing",text.replace(gate,"if(APPLE OR VS_CONSUMER_APPKIT)")),
            ("consumer_gate_missing",text.replace(gate,"if(VS_CONSUMER_APPKIT)")),
            ("consumer_gate_missing",moved),
            ("consumer_gate_missing",text+"\nif(APPLE)\n    add_executable(extra tests/appkit_background_smoke.m)\nendif()\n"),
            ("consumer_gate_missing",text+"\nadd_executable(virtuasaturn-appkit src/host/macos/main.m)\n")]
        self.assertNotEqual(moved,text)
        for reason,mutated in controls:
            with self.subTest(reason=reason):
                self.assertNotEqual(mutated,text)
                self.assertEqual(self.code(check_consumer_appkit_gating,mutated),reason)


class Profile6PublicEvidence(unittest.TestCase):
    """Synthetic validator controls for the relocated profile-6 observation (PRF-02, T-23-08).
    Pure records only: no child, install, configure or native path is invoked."""
    identities={"header_sha256":"1"*64,"archive_sha256":"2"*64}
    # Independently authored literal record, so a change to the validator's own expectation
    # cannot silently satisfy both sides. The guest runs at 0x06004000.
    valid=dict(schema_version=1,component="profile6-public-state",status="pass",
        pending=dict(pc=0x06004006,r0=0x12,target=0x0600400a,delay_pending=1),
        slot=dict(r1=0x35,pc=0x0600400a,delay_pending=0),
        final=dict(stop="waiting_for_interrupt",ticks=5,r1=0x35,r2=0,stack=0x06100000))

    def record(self):
        return copy.deepcopy(self.valid)

    def code(self,record,identities=None):
        with self.assertRaises(ValueError) as caught:
            installed.validate_profile6_public(record,self.identities if identities is None else identities)
        return str(caught.exception)

    def test_valid_record_binds_the_harness_identities(self):
        self.assertEqual(installed.profile6_public_expected(),self.valid)
        record=self.record()
        bound=installed.validate_profile6_public(record,self.identities)
        self.assertEqual(bound,{**record,"identities":self.identities})
        self.assertNotIn("identities",record)
        self.assertEqual(bound["pending"]["target"],installed.PROFILE6_PUBLIC_BASE+10)
        self.assertEqual(bound["slot"]["pc"],installed.PROFILE6_PUBLIC_BASE+10)
        self.assertNotEqual(bound["slot"]["pc"],installed.PROFILE6_PUBLIC_BASE+8)

    def test_wrong_target_cleared_flag_and_shape_are_rejected(self):
        record=self.record()
        target=copy.deepcopy(record);target["pending"]["target"]+=2
        cleared=copy.deepcopy(record);cleared["slot"]["delay_pending"]=1
        missing=copy.deepcopy(record);del missing["final"]["ticks"]
        extra=copy.deepcopy(record);extra["identities"]=dict(self.identities)
        boolean=copy.deepcopy(record);boolean["pending"]["delay_pending"]=True
        floating=copy.deepcopy(record);floating["final"]["ticks"]=5.0
        for label,control,error in (
                ("target",target,"evidence_profile6_public_pending_target"),
                ("cleared",cleared,"evidence_profile6_public_slot_delay_pending"),
                ("missing",missing,"evidence_profile6_public_final_shape"),
                ("extra",extra,"evidence_profile6_public_shape"),
                ("boolean",boolean,"evidence_profile6_public_pending_delay_pending"),
                ("float",floating,"evidence_profile6_public_final_ticks")):
            with self.subTest(label=label):
                self.assertEqual(self.code(control),error)

    def test_identity_shape_is_required(self):
        for identities in ({"header_sha256":"1"*64},{"header_sha256":"1"*64,"archive_sha256":"2"*63},
                           {"header_sha256":"1"*64,"archive_sha256":"2"*64,"extra":"3"*64},
                           {"header_sha256":1,"archive_sha256":"2"*64}):
            with self.subTest(identities=identities):
                self.assertEqual(self.code(self.record(),identities),"evidence_profile6_public_identity")

    def test_headless_only_and_canonical_format_unchanged(self):
        # Exactly one probe call, inside a no-native guard; exactly one report write, guarded by
        # the staged local. Canonical names and the canonical validator never require the key.
        tree=ast.parse(inspect.getsource(installed.main))
        parents={child:parent for parent in ast.walk(tree) for child in ast.iter_child_nodes(parent)}
        def ancestors(node):
            while node in parents:
                node=parents[node]
                yield node
        def in_body(node,if_node):
            return any(candidate is node for stmt in if_node.body for candidate in ast.walk(stmt))
        def no_native(test):
            return (isinstance(test,ast.Attribute) and test.attr=="no_native" and
                    isinstance(test.value,ast.Name) and test.value.id=="args")
        def write_guarded(test):
            return (isinstance(test,ast.Compare) and isinstance(test.left,ast.Name) and
                    test.left.id=="profile6_public" and len(test.ops)==1 and
                    isinstance(test.ops[0],ast.IsNot) and len(test.comparators)==1 and
                    isinstance(test.comparators[0],ast.Constant) and test.comparators[0].value is None)
        calls=[node for node in ast.walk(tree) if isinstance(node,ast.Call) and
               isinstance(node.func,ast.Name) and node.func.id=="run" and node.args and
               isinstance(node.args[0],ast.Constant) and node.args[0].value=="profile6_state"]
        self.assertEqual(len(calls),1)
        guards=[a for a in ancestors(calls[0]) if isinstance(a,ast.If) and no_native(a.test)]
        self.assertTrue(guards and all(in_body(calls[0],a) for a in guards))
        # The one probe call launches the fixed --profile6-state argv, and no other call site
        # names that flag, so a second unguarded launch cannot hide behind a different label.
        self.assertEqual(inspect.getsource(installed.main).count('"--profile6-state"'),1)
        argv=calls[0].args[1]
        self.assertIsInstance(argv,ast.BinOp)
        self.assertIsInstance(argv.left,ast.Subscript)
        self.assertIsInstance(argv.left.value,ast.Name)
        self.assertEqual(argv.left.value.id,"command")
        upper=argv.left.slice.upper
        self.assertIsInstance(upper,ast.UnaryOp)
        self.assertIsInstance(upper.op,ast.USub)
        self.assertEqual(upper.operand.value,1)
        self.assertIsNone(argv.left.slice.lower)
        self.assertIsNone(argv.left.slice.step)
        self.assertEqual([e.value for e in argv.right.elts],["--profile6-state"])
        self.assertEqual(len(calls[0].args),2)
        self.assertEqual(calls[0].keywords,[])
        writes=[node for node in ast.walk(tree) if isinstance(node,ast.Subscript) and
                isinstance(node.value,ast.Name) and node.value.id=="report" and
                isinstance(node.slice,ast.Constant) and node.slice.value=="profile6_public"]
        self.assertEqual(len(writes),1)
        self.assertIsInstance(writes[0].ctx,ast.Store)
        write_guards=[a for a in ancestors(writes[0]) if isinstance(a,ast.If) and write_guarded(a.test)]
        self.assertTrue(write_guards and all(in_body(writes[0],a) for a in write_guards))
        assigns=[node for node in ast.walk(tree) if isinstance(node,ast.Assign) and
                 len(node.targets)==1 and isinstance(node.targets[0],ast.Name) and
                 node.targets[0].id=="profile6_public"]
        self.assertEqual(len(assigns),2)
        init=[n for n in assigns if isinstance(n.value,ast.Constant) and n.value.value is None]
        bound=[n for n in assigns if isinstance(n.value,ast.Call) and
               isinstance(n.value.func,ast.Name) and n.value.func.id=="validate_profile6_public"]
        self.assertEqual((len(init),len(bound)),(1,1))
        bound_guards=[a for a in ancestors(bound[0]) if isinstance(a,ast.If) and no_native(a.test)]
        self.assertTrue(bound_guards and all(in_body(bound[0],a) for a in bound_guards))
        self.assertNotIn("profile6_public",inspect.getsource(installed.route_outputs))
        self.assertNotIn("profile6_public",inspect.getsource(installed.validate_evidence))
        self.assertEqual(tuple(installed.route_outputs(True,False)[k] for k in
            ("report","marker","observation","artifacts")),NO_NATIVE_NAMES)
        self.assertEqual(tuple(installed.route_outputs(False,False)[k] for k in
            ("report","marker","observation","artifacts")),CANONICAL_NAMES)


class Profile6InterruptState(unittest.TestCase):
    """Synthetic validator controls for the installed profile-6 interrupt record (DEBT-01, T-28-04).
    Pure records only: no child, install, configure or native path is invoked."""
    identities={"header_sha256":"1"*64,"archive_sha256":"2"*64}
    # Independently authored literal record (the DEBT-01 "seven fields" wording is satisfied by
    # this superset 11-key record), so a change to the validator's own expectation cannot
    # silently satisfy both sides. The HBlank handler runs at tick 768; the hand-encoded
    # guest's SLEEP is word 13, so the pure waiting ticks are 768 - (13 + 1) = 754.
    valid=dict(schema_version=1,component="profile6-interrupt-state",status="pass",
        accepted_hblank=1,handler_count=1,last_line=0,last_tick_in_line=773,
        sleep_ticks=754,expected_sleep_ticks=754,wake_tick=768,ticks=774)
    numeric=("schema_version","accepted_hblank","handler_count","last_line","last_tick_in_line",
             "sleep_ticks","expected_sleep_ticks","wake_tick","ticks")
    strings={"component":"profile6-public-state","status":"fail"}

    def record(self):
        return copy.deepcopy(self.valid)

    def code(self,record,identities=None):
        with self.assertRaises(ValueError) as caught:
            installed.validate_profile6_interrupt_state(record,self.identities if identities is None else identities)
        return str(caught.exception)

    def test_valid_record_binds_the_harness_identities(self):
        self.assertEqual(installed.profile6_interrupt_expected(),self.valid)
        record=self.record()
        bound=installed.validate_profile6_interrupt_state(record,self.identities)
        self.assertEqual(bound,{**record,"identities":self.identities})
        self.assertNotIn("identities",record)

    def test_every_expected_key_is_mutated(self):
        self.assertEqual(set(self.valid),set(self.numeric)|set(self.strings))
        self.assertEqual(len(self.valid),11)
        for key in self.numeric:
            with self.subTest(key=key):
                mutated=self.record();mutated[key]+=1
                self.assertEqual(self.code(mutated),"evidence_profile6_interrupt_state_"+key)
        for key,wrong in self.strings.items():
            with self.subTest(key=key):
                mutated=self.record();mutated[key]=wrong
                self.assertIs(type(mutated[key]),type(self.valid[key]))
                self.assertEqual(self.code(mutated),"evidence_profile6_interrupt_state_"+key)

    def test_shape_and_types_are_rejected(self):
        missing=self.record();del missing["ticks"]
        extra=self.record();extra["identities"]=dict(self.identities)
        boolean=self.record();boolean["schema_version"]=True
        floating=self.record();floating["ticks"]=774.0
        for label,control,error in (
                ("missing",missing,"evidence_profile6_interrupt_state_shape"),
                ("extra",extra,"evidence_profile6_interrupt_state_shape"),
                ("boolean",boolean,"evidence_profile6_interrupt_state_schema_version"),
                ("float",floating,"evidence_profile6_interrupt_state_ticks")):
            with self.subTest(label=label):
                self.assertEqual(self.code(control),error)

    def test_identity_shape_is_required(self):
        for identities in ({"header_sha256":"1"*64},{"header_sha256":"1"*64,"archive_sha256":"2"*63},
                           {"header_sha256":"1"*64,"archive_sha256":"2"*64,"extra":"3"*64},
                           {"header_sha256":1,"archive_sha256":"2"*64}):
            with self.subTest(identities=identities):
                self.assertEqual(self.code(self.record(),identities),"evidence_profile6_interrupt_state_identity")


class SanitizerEnvironmentAndStageCodes(unittest.TestCase):
    """Pure functions on synthetic data (D-09, T-19-13): the scrub and the stage failure classification.
    No child starts and the process environment is never touched."""
    def test_scrub_removes_exactly_the_three_option_variables(self):
        names=("ASAN_OPTIONS","UBSAN_OPTIONS","LSAN_OPTIONS")
        self.assertEqual(check.SANITIZER_OPTION_VARIABLES,names)
        environment=dict(PATH="/usr/bin",HOME="/h",ASAN_OPTIONS="halt_on_error=0",UBSAN_OPTIONS="a=b",
                         LSAN_OPTIONS="c=d",ASAN_SYMBOLIZER_PATH="/x",MALLOC_NANO="1")
        self.assertEqual(scrub_sanitizer_environment(environment),list(names))
        self.assertEqual(environment,dict(PATH="/usr/bin",HOME="/h",ASAN_SYMBOLIZER_PATH="/x",MALLOC_NANO="1"))
        self.assertEqual(scrub_sanitizer_environment(environment),[])
        only=dict(UBSAN_OPTIONS="print_stacktrace=1")
        self.assertEqual(scrub_sanitizer_environment(only),["UBSAN_OPTIONS"])
        self.assertEqual(only,{})
        self.assertEqual(scrub_sanitizer_environment({}),[])

    def test_scrub_runs_after_mode_selection_and_before_the_first_child(self):
        source=inspect.getsource(check.main)
        self.assertLess(source.index("select_mode"),source.index("scrub_sanitizer_environment(os.environ)"))
        self.assertLess(source.index("scrub_sanitizer_environment(os.environ)"),source.index("build.mkdir"))
        self.assertLess(source.index("scrub_sanitizer_environment(os.environ)"),source.index("collect(argv"))

    def test_stage_failure_code_classifies_a_report_first(self):
        def process(**changes):
            return dict(dict(return_code=0,timed_out=False,error=None,reaped=True),**changes)
        self.assertIsNone(stage_failure_code("build",process()))
        self.assertIsNone(stage_failure_code("ctest",process(return_code=1)))
        for changes in (dict(error="sanitizer_report"),dict(error="sanitizer_report",timed_out=True),
                        dict(error="sanitizer_report",reaped=False)):
            with self.subTest(changes=changes):
                self.assertEqual(stage_failure_code("build",process(**changes)),"build_sanitizer_report")
        for changes in (dict(error="collector_or_launch"),dict(error="output_limit"),dict(error="cleanup_failure"),
                        dict(timed_out=True),dict(reaped=False),dict(error="timeout",timed_out=True)):
            with self.subTest(changes=changes):
                self.assertEqual(stage_failure_code("configure",process(**changes)),"configure_collection")
        for name in ("cmake_version","registry","selection","ctest"):
            self.assertTrue(stage_failure_code(name,process(error="sanitizer_report")).replace("_","").isalnum())

    def test_run_uses_the_stage_classification(self):
        source=inspect.getsource(check.main)
        self.assertIn("stage_failure_code(name,p)",source)
        self.assertNotIn('+"_collection")',source)


class SanitizerReportDetector(unittest.TestCase):
    """Pure-function controls on synthetic bytes (D-09); no child starts and no sample text is printed."""
    REPORTS=(b"vdp1.c:12:7: runtime error: signed integer overflow\n",
             b"==4242==ERROR: AddressSanitizer: heap-buffer-overflow on address\n",
             b"SUMMARY: UndefinedBehaviorSanitizer: undefined-behavior vdp1.c:12:7 in\n")
    CLEAN=(b"",b"all checks passed\n",b'{"status":"pass","runtime":"error"}\n')
    PATTERNS=(":[0-9]+:[0-9]+: runtime error: ","==[0-9]+==ERROR: [A-Za-z]*Sanitizer","SUMMARY: [A-Za-z]*Sanitizer:")

    def test_detector_shapes_on_both_streams(self):
        for report in self.REPORTS:
            for streams in ((report,b""),(b"",report),(b"ok\n",b"x"+report),(report.decode(),b"")):
                with self.subTest(report=len(report),kind=type(streams[0]).__name__):
                    self.assertTrue(bounded_process.sanitizer_report_present(*streams))
                    self.assertEqual(bounded_process.report_error(None,*streams),"sanitizer_report")
                    self.assertEqual(bounded_process.report_error("timeout",*streams),"sanitizer_report")
        for clean in self.CLEAN:
            self.assertFalse(bounded_process.sanitizer_report_present(clean,clean))
            self.assertIsNone(bounded_process.report_error(None,clean,clean))
            self.assertEqual(bounded_process.report_error("output_limit",clean,clean),"output_limit")

    def test_cleanup_failure_is_kept(self):
        self.assertEqual(bounded_process.report_error("cleanup_failure",self.REPORTS[0],b""),"cleanup_failure")

    def test_pattern_text_is_not_a_report(self):
        text="\n".join(self.PATTERNS).encode()
        self.assertFalse(bounded_process.sanitizer_report_present(text,text))
        self.assertFalse(bounded_process.sanitizer_report_present(json.dumps(dict(value=list(self.PATTERNS))),b""))

    def test_classification(self):
        def process(error,stderr=b""):
            return dict(return_code=1,timed_out=False,error=error,stdout=b"",stderr=stderr,
                        stdout_truncated=False,stderr_truncated=False,reaped=True)
        attempt=interaction_record.classify_attempt(process("sanitizer_report",self.REPORTS[1]))
        self.assertEqual((attempt["classification"],attempt["detail"]["code"]),("sanitizer_report","sanitizer_report"))
        other=interaction_record.classify_attempt(process("collector_or_launch"))
        self.assertEqual(other["classification"],"harness_failure")
        self.assertEqual(interaction_record.REQUIRED_CONTROLS["validator_exception"],"harness_failure")
        self.assertNotIn("sanitizer_report",interaction_record.REQUIRED_CONTROLS.values())

    def test_runners_reject_a_report_before_the_exit_code(self):
        source=(installed.ROOT/"tests/smpc_contract_runner.py").read_text()
        self.assertLess(source.index("sanitizer_report_present"),source.index("returncode != expected"))
        record=(installed.ROOT/"tests/headless_record.py").read_text()
        self.assertGreaterEqual(record.count("reject_report("),4)


PHASE21_FORBIDDEN_CLAIMS = (
    re.compile(r"\b(?:observed|tested|verified|validated|confirmed|measured)\s+(?:directly\s+)?(?:on|against)\s+(?:real\s+)?hardware\b", re.I),
    re.compile(r"\bhardware[- ]accurate\b", re.I),
    re.compile(r"\bhardware\s+(?:behavior|results?)\s+(?:match|matches|matched)\b", re.I),
    re.compile(r"\bhardware\s+(?:accuracy|fidelity)\s+(?:is|was|has been)\s+(?:confirmed|verified|proven|established)\b", re.I),
    re.compile(r"\b(?:match(?:es|ed)?|agree(?:s|d)?\s+with|align(?:s|ed)?\s+with|conform(?:s|ed)?\s+to|equivalent\s+to|reproduc(?:e|es|ed)|replicat(?:e|es|ed)|mirror(?:s|ed))\s+(?:the\s+)?(?:real\s+)?hardware\b", re.I),
)
PHASE21_DIRECT_CLAIM_NEGATION = re.compile(
    r"\b(?:not|never|cannot|can't)\s+(?:(?:be|been|directly|actually|yet|ever)\s+){0,2}$", re.I)
PHASE21_NEGATION_WORD = re.compile(r"\b(?:not|never|cannot|can't)\b", re.I)
PHASE21_TEXT_SUFFIXES = {".c", ".h", ".s", ".json", ".md"}
PHASE21_MAX_TEXT_FILE_BYTES = 2 * 1024 * 1024
PHASE21_MAX_TEXT_TREE_BYTES = 16 * 1024 * 1024


def phase21_unsupported_hardware_claims(text):
    """Known positive claim forms; only negation immediately attached to a claim permits it."""
    claims = []
    for line in text.splitlines():
        line_claim = False
        for pattern in PHASE21_FORBIDDEN_CLAIMS:
            for match in pattern.finditer(line):
                prefix = line[max(0, match.start() - 48):match.start()]
                negation = PHASE21_DIRECT_CLAIM_NEGATION.search(prefix)
                prior_negation = (PHASE21_NEGATION_WORD.search(
                    prefix[max(0, negation.start() - 48):negation.start()]) if negation else None)
                if negation is None or prior_negation is not None:
                    line_claim = True
                    break
            if line_claim:
                break
        if line_claim:
            claims.append(line.strip())
    return claims


def phase21_text_tree_violations(root):
    """Reject links, unlisted file types, and non-text inputs in protected fixture trees."""
    if root.is_symlink():
        return ["<root>: symlink"]
    if not root.is_dir():
        return ["<root>: missing or non-directory"]
    violations = []
    total_bytes = 0
    for path in sorted(root.rglob("*")):
        if path.name == ".DS_Store":
            continue
        relative = path.relative_to(root).as_posix()
        if path.is_symlink():
            violations.append(f"{relative}: symlink")
            continue
        if path.is_dir():
            continue
        if not path.is_file():
            violations.append(f"{relative}: non-regular file")
            continue
        if path.suffix.casefold() not in PHASE21_TEXT_SUFFIXES:
            violations.append(f"{relative}: unapproved file type")
            continue
        size = path.stat().st_size
        if size > PHASE21_MAX_TEXT_FILE_BYTES or total_bytes + size > PHASE21_MAX_TEXT_TREE_BYTES:
            violations.append(f"{relative}: text input exceeds policy size limit")
            continue
        total_bytes += size
        raw = path.read_bytes()
        if b"\0" in raw:
            violations.append(f"{relative}: NUL byte")
            continue
        try:
            raw.decode("utf-8", errors="strict")
        except UnicodeDecodeError:
            violations.append(f"{relative}: invalid UTF-8")
    return violations


class Phase21PolicyBoundaries(unittest.TestCase):
    """Phase 21 policy contracts; repository reads only, no build or application launches."""
    def test_phase21_fixture_admission_is_original_text_only(self):
        fixture_root = installed.ROOT / "tests/fixtures/sh2-noncontrol"
        paths = sorted(path.relative_to(fixture_root).as_posix()
                       for path in fixture_root.rglob("*")
                       if path.name != ".DS_Store" and (path.is_file() or path.is_symlink()))
        self.assertEqual(paths, ["vectors.h"])
        vectors = fixture_root / "vectors.h"
        self.assertFalse(vectors.is_symlink())
        raw = vectors.read_bytes()
        self.assertNotIn(b"\0", raw)
        source = raw.decode("utf-8", errors="strict")
        self.assertIn("const char *manual_section;", source)
        self.assertIn("Renesas Rev. 5 sec. 6.1.", source)

        kernels = installed.ROOT / "tests/kernels"
        self.assertEqual(phase21_text_tree_violations(fixture_root), [])
        self.assertEqual(phase21_text_tree_violations(kernels), [])

    def test_phase21_fixture_policy_rejects_unknown_and_extensionless_binary_files(self):
        with tempfile.TemporaryDirectory(prefix="virtuasaturn-phase21-policy-") as temp_dir:
            root = Path(temp_dir)
            (root / "boot.img").write_bytes(b"\0\x01\x02")
            (root / "linked-image").write_bytes(b"\0\x03\x04")
            violations = phase21_text_tree_violations(root)
        self.assertTrue(any("boot.img: unapproved file type" == item for item in violations), violations)
        self.assertTrue(any("linked-image: unapproved file type" == item for item in violations), violations)

    def test_phase21_fixture_policy_rejects_a_symlinked_root(self):
        with tempfile.TemporaryDirectory(prefix="virtuasaturn-phase21-root-link-") as temp_dir:
            parent = Path(temp_dir)
            source_root = parent / "source"
            source_root.mkdir()
            (source_root / "vectors.h").write_text("/* bounded text */\n", encoding="utf-8")
            linked_root = parent / "linked"
            linked_root.symlink_to(source_root, target_is_directory=True)
            violations = phase21_text_tree_violations(linked_root)
        self.assertEqual(violations, ["<root>: symlink"])

    def test_phase21_vectors_and_public_evidence_keep_the_hardware_boundary(self):
        phase = installed.ROOT / ".planning/phases/21-non-control-instructions"
        if not phase.is_dir():
            phase = installed.ROOT / ".planning/milestones/v1.4-phases/21-non-control-instructions"
        documents = sorted(phase.glob("*.md")) + [installed.ROOT / "docs/api-contract.md"]
        for path in documents:
            with self.subTest(path=path.relative_to(installed.ROOT)):
                self.assertEqual(phase21_unsupported_hardware_claims(path.read_text(encoding="utf-8")), [])

        required_labels = {
            phase / "21-RESEARCH.md": "The manual specifies instruction semantics, not observed Saturn behavior.",
            phase / "21-05-SUMMARY.md": "this interpretation has no hardware observation",
            phase / "21-07-SUMMARY.md": "do not claim native behavior or independent hardware accuracy",
            phase / "21-VALIDATION.md": "do not establish hardware accuracy or native behavior",
            installed.ROOT / "docs/api-contract.md": "These are software-model rules, not Saturn timing or hardware observations.",
        }
        for path, label in required_labels.items():
            content = " ".join(path.read_text(encoding="utf-8").casefold().split())
            with self.subTest(label=path.relative_to(installed.ROOT)):
                self.assertIn(" ".join(label.casefold().split()), content,
                              f"{path.relative_to(installed.ROOT)} is missing required policy text")

        self.assertEqual(phase21_unsupported_hardware_claims("The result was verified on hardware."),
                         ["The result was verified on hardware."])
        self.assertEqual(phase21_unsupported_hardware_claims(
            "There is no timing evidence; these results were verified on hardware."),
            ["There is no timing evidence; these results were verified on hardware."])
        self.assertEqual(phase21_unsupported_hardware_claims("The result was not verified on hardware."), [])
        self.assertEqual(phase21_unsupported_hardware_claims("The result was not not verified on hardware."),
                         ["The result was not not verified on hardware."])
        self.assertEqual(phase21_unsupported_hardware_claims("Emulator results match hardware."),
                         ["Emulator results match hardware."])
        self.assertEqual(phase21_unsupported_hardware_claims("Emulator results do not match hardware."), [])
        self.assertEqual(phase21_unsupported_hardware_claims("Emulator results did not not match hardware."),
                         ["Emulator results did not not match hardware."])


class ContractTruthUp(unittest.TestCase):
    """BND-02 truth-up: stale public profile-range claims cannot return."""

    @staticmethod
    def _normalized(relative):
        return " ".join((installed.ROOT / relative).read_text(encoding="utf-8").casefold().split())

    def test_contract_truth_up(self):
        readme = self._normalized("README.md")
        with self.subTest(document="README.md"):
            self.assertIn("71 tests", readme, "README no longer names the 71-test headless gate")
            self.assertNotIn("68 tests", readme, "README still names the stale 68-test count")
            self.assertNotIn("57 tests", readme, "README still names the stale 57-test count")

        qualification = self._normalized("docs/qualification.md")
        with self.subTest(document="docs/qualification.md"):
            self.assertIn("--profile 5|6|7|9|10|11|12", qualification,
                          "qualification --frame profile list is not 5|6|7|9|10|11|12")
            self.assertNotIn("--profile 5|6|7 ", qualification,
                             "qualification still names the pre-profile-9 5|6|7 list")
            self.assertNotIn("--profile 6|7", qualification,
                             "qualification still names the stale --profile 6|7 list")
            self.assertIn("profile 8 remains unadmitted", qualification,
                          "qualification no longer states that profile 8 remains unadmitted")
        with self.subTest(document="docs/qualification.md", phrase="headless usage citations"):
            self.assertIn("src/headless.c:1175", qualification,
                          "qualification lost the corrected frame usage citation")
            self.assertIn("src/headless.c:1970", qualification,
                          "qualification lost the corrected usage-string citation")
            self.assertIn("src/headless.c:1530", qualification,
                          "qualification lost the corrected --frame parser citation")
            self.assertNotIn("src/headless.c:1163", qualification, "the stale :1163 citation returned")
            self.assertNotIn("src/headless.c:1957", qualification, "the stale :1957 citation returned")
            # Pin the CONTENT of each cited line, so a later edit that shifts
            # src/headless.c cannot leave a truthful-looking but stale citation.
            source = (installed.ROOT / "src" / "headless.c").read_text(encoding="utf-8").splitlines()
            for line_no, needle, label in (
                    (1175, "--profile 5|6|7|9|10|11|12", "frame usage string"),
                    (1970, "--profile 5|6|7|9|10|11|12", "top-level usage string"),
                    (1530, "parsed != 12U", "frame parser set")):
                with self.subTest(source_line=line_no, label=label):
                    self.assertIn(needle, source[line_no - 1],
                                  "src/headless.c:%d is not the %s" % (line_no, label))

        header = self._normalized("include/virtuasaturn/core.h")
        stale = ("profile-6 master sh-2", "profiles 4 and 5", "profiles 6 and 7",
                 "profile 7 only",
                 "direct-load profiles 3, 4, 5 and provisional profile 6",
                 "profiles 2 to 5", "profiles 3 to 5",
                 "profile-3, 4 or 5 frame", "profiles 4 and 5 increment",
                 "profiles 6-9", "profiles 4-9", "profiles 7-9", "profiles 3-9",
                 "profiles 2-9", "profile-3 through profile-9 frame",
                 "profiles 4-9 increment",
                 "profiles 6-10", "profiles 7-10", "profiles 4-10",
                 "profiles 3-10", "profiles 2-10",
                 "profile-3 through profile-10 frame",
                 "profiles 4-10 increment",
                 "profiles 6-11", "profiles 7-11", "profiles 4-11",
                 "profiles 3-11", "profiles 2-11",
                 "profile-3 through profile-11 frame",
                 "profiles 4-11 increment", "profile 8 only")
        for phrase in stale:
            with self.subTest(header="stale", phrase=phrase):
                self.assertNotIn(phrase, header, f"stale header phrase returned: {phrase}")
        corrected = ("profiles 6-12", "profiles 7-12", "profiles 4-12",
                     "profiles 3-12", "profiles 2-12",
                     "profile-3 through profile-12 frame",
                     "profiles 4-12 increment")
        for phrase in corrected:
            with self.subTest(header="corrected", phrase=phrase):
                self.assertIn(phrase, header, f"corrected header phrase missing: {phrase}")

        contract = self._normalized("docs/api-contract.md")
        with self.subTest(document="docs/api-contract.md"):
            self.assertIn("vs_vdp1_command_profile_get", contract,
                          "api-contract lacks the profile-9 command query row")
            self.assertIn("profiles 8 and 12: copies the pinned indexed-sprite contract", contract,
                          "api-contract lost the profiles 8 and 12 sprite row")
            self.assertIn("sr = 0x000000f0", contract,
                          "api-contract no longer states the profiles 6-12 SR default")
            self.assertIn("refuse profiles outside 6-12", contract,
                          "api-contract still claims the raster/interrupt queries "
                          "refuse every profile except 6")

    def test_address_error_contract(self):
        """EXC-01: the pinned address-error record keeps every required fact."""
        contract = self._normalized("docs/address-error-contract.md")
        phrases = (
            "label key", "[s]", "[p]", "[u]", "project model policy",
            "vbr + 4 x vector", "vector 9", "vbr+0x24", "vector 10", "vbr+0x28",
            "saved pc", "faulting instruction", "faulting fetch address",
            "latched branch target", "sp-4", "sp-8", "sr-then-pc",
            "no address error is accepted between a delayed branch and its slot",
            "saves sr as-is", "sets s=1", "clears t", "leaves imask unchanged",
            "never commits", "destination register and memory are unchanged",
            "resumes from the faulting instruction", "unrouted", "hardware timing",
            "sh7095", "sh7604", "not-taken", "applies only on address-error entry",
            "illegal, slot-illegal and trapa leave sr unchanged",
            "interrupt entry still sets the sr i field to the accepted level",
            "must not be applied to any of these paths",
            "--frame", "libretro selector", "profile 10", "phase 53",
            "profiles 1-9", "terminal-fault",
            "profile-11 boundary", "profiles 10 and 11 route", "profile 11",
            "profiles 8-10", "profile-12 boundary",
        )
        for phrase in phrases:
            with self.subTest(document="docs/address-error-contract.md", phrase=phrase):
                self.assertIn(phrase, contract,
                              f"address-error contract lost required phrase: {phrase}")

        # Pin the load-bearing associations, not just the individual tokens: a
        # swapped vector/address or register/offset mapping must fail the gate.
        associations = (
            "vector 9, cpu address error | `vbr + 4 x vector` computes to `vbr+0x24`",
            "vector 10, dma address error | `vbr + 4 x vector` computes to `vbr+0x28`",
            "stores sr at `sp-4` and pc at `sp-8`",
            "sr at sp-4, pc at sp-8",
        )
        for phrase in associations:
            with self.subTest(document="docs/address-error-contract.md", association=phrase):
                self.assertIn(phrase, contract,
                              f"address-error contract lost required association: {phrase}")

        api_contract = self._normalized("docs/api-contract.md")
        with self.subTest(document="docs/api-contract.md"):
            self.assertIn("address-error-contract.md", api_contract,
                          "api-contract no longer cross-references the address-error contract")

    def test_nbg1_contract(self):
        """PLANE-01: the pinned NBG1 contract keeps every required fact."""
        contract = self._normalized("docs/nbg1-profile.md")
        phrases = (
            "label key", "[s]", "[i]", "[u]",
            "chctla", "chctlb", "pncn1", "mpabn1", "mpcdn1", "mpofn",
            "scxin1", "scxdn1", "scyin1", "scydn1",
            "zmxin1", "zmxdn1", "zmyin1", "zmydn1",
            "prina", "prinb", "prir", "n1on", "n1tpon",
            "0x2000", "0x0415", "0xefff",
            "graphics_composition_admitted", "dual-plane", "profiles 8, 9 and 10",
            "16-colour", "tie order",
            "16.77m-colour chctla encoding", "not pinned in the repo",
        )
        for phrase in phrases:
            with self.subTest(document="docs/nbg1-profile.md", phrase=phrase):
                self.assertIn(phrase, contract,
                              f"nbg1 contract lost required phrase: {phrase}")
        raw = (installed.ROOT / "docs" / "nbg1-profile.md").read_text(encoding="utf-8")
        self.assertIsNone(PHASE_NUMBER_RE.search(raw),
                          "nbg1 contract names an internal phase")
        for marker in ("/Users/", "/home/"):
            self.assertNotIn(marker, raw, "nbg1 contract carries a private path")

        # Pin the load-bearing associations, not just the individual tokens: a
        # swapped field, bit range, register offset or value must fail the gate.
        associations = (
            "n1on is bgon bit 1",
            "n1tpon is bgon bit 9",
            "prina bits 10-8 carry the nbg1 priority and bits 2-0 carry the nbg0 priority",
            "sprite > rbg0 > nbg0 > nbg1 > nbg2 > nbg3",
            "the map unit is 0x2000 for a 1x1 page with a one-word pnt and 1x1 cells",
            "bits 13-12 `n1chcn=00` (16 colours)",
            "map number x `0x2000`",
            "cyca0l `0x0415`, cyca0u `0xefff`",
            "scxin1 `0x080`, scxdn1 `0x082`, scyin1 `0x084`, scydn1 `0x086`",
            "bit 9 `n1tpon=0` makes dot 0 transparent",
        )
        for phrase in associations:
            with self.subTest(document="docs/nbg1-profile.md", association=phrase):
                self.assertIn(phrase, contract,
                              f"nbg1 contract lost required association: {phrase}")

    def test_vdp1_breadth_contract(self):
        """VDP1B-01: the pinned VDP1 breadth contract keeps every required fact."""
        contract = self._normalized("docs/vdp1-breadth-profile.md")
        phrases = (
            "label key", "[s]", "[i]", "[u]",
            "vdp1 user's manual", "st-013-r3-061694", "st-058-r2-060194",
            "jp_call", "jp_return", "call_nested", "return_empty", "0x20h",
            "1230h", "12cdh", "120dh",
            "(word & 0x7ff) + (offset << 8)", "0x7ffe0",
            "pr1-0", "pr2-0", "pr_type0", "pr_type1",
            "ecd", "spd", "second end code", "tvmr", "0000",
            "capability query values",
            "direct-load-sh2-vdp1-breadth-provisional",
            "profile-12 identity boundary",
            "profiles 1-11 keep their recorded digests",
        )
        for phrase in phrases:
            with self.subTest(document="docs/vdp1-breadth-profile.md", phrase=phrase):
                self.assertIn(phrase, contract,
                              f"vdp1 breadth contract lost required phrase: {phrase}")
        raw = (installed.ROOT / "docs" / "vdp1-breadth-profile.md").read_text(
            encoding="utf-8")
        self.assertIsNone(PHASE_NUMBER_RE.search(raw),
                          "vdp1 breadth contract names an internal phase")
        for marker in ("/Users/", "/home/"):
            self.assertNotIn(marker, raw, "vdp1 breadth contract carries a private path")

        # Pin the load-bearing associations, not just the individual tokens: a
        # swapped bank row, return target, index formula or end-code condition
        # must fail the gate.
        associations = (
            "bank `1230h` + dot `cdh` -> `12cdh`",
            "the same bank `1230h` and dot `cdh` compose to `120dh`",
            "return target | call-site + `0x20h`",
            "the model index is `(word & 0x7ff) + (offset << 8)` modulo 11 bits",
            "an end code only under `ecd=0` and `spd=0`",
            "the horizontal drawing ends when the end code is read twice",
        )
        for phrase in associations:
            with self.subTest(document="docs/vdp1-breadth-profile.md", association=phrase):
                self.assertIn(phrase, contract,
                              f"vdp1 breadth contract lost required association: {phrase}")

    def test_phase_53_delta(self):
        """EXC-02: the Phase 53 delivery delta and its measured budgets are pinned."""
        qualification = self._normalized("docs/qualification.md")
        with self.subTest(document="docs/qualification.md", phrase="delta heading"):
            self.assertIn("## phase 53 address-error delivery delta", qualification,
                          "qualification lost the Phase 53 address-error delivery delta heading")
        with self.subTest(phrase="profile-10 delivery"):
            self.assertIn("profile 10 delivers the sh-2 address-error vector 9 at `vbr+0x24`",
                          qualification,
                          "qualification lost the profile-10 vector-9 delivery statement")
        with self.subTest(phrase="vector 10 unrouted"):
            self.assertIn("vector 10 (dma address error) stays recorded and unrouted",
                          qualification,
                          "qualification lost the unrouted vector-10 statement")
        with self.subTest(phrase="profiles 1-9 terminal"):
            self.assertIn("profiles 1-9 keep their terminal-fault behavior", qualification,
                          "qualification lost the profiles 1-9 terminal-fault statement")
        with self.subTest(phrase="68-test count"):
            self.assertIn("68 tests", qualification,
                          "qualification no longer names the 68-test headless gate")
        with self.subTest(phrase="canonical sanitizer composition"):
            self.assertIn("canonical sanitizer composition", qualification,
                          "qualification lost the canonical sanitizer composition record")
            self.assertTrue(re.search(r"\b\d+\.\d+\s*s\b", qualification) or "unobserved" in qualification,
                            "the canonical sanitizer composition is neither measured nor unobserved")

    def test_phase_58_delta(self):
        """PLANE-01: the Phase 58 NBG1 contract delta and its measured budgets are pinned."""
        qualification = self._normalized("docs/qualification.md")
        with self.subTest(document="docs/qualification.md", phrase="delta heading"):
            self.assertIn("## phase 58 nbg1 contract delta", qualification,
                          "qualification lost the Phase 58 NBG1 contract delta heading")
        with self.subTest(phrase="contract pinned"):
            self.assertIn("the nbg1 contract is pinned in", qualification,
                          "qualification lost the pinned NBG1 contract statement")
        with self.subTest(phrase="profile 11 inherits vector 9"):
            self.assertIn("profile 11 inherits the profile-10 vector-9", qualification,
                          "qualification lost the profile-11 vector-9 inheritance statement")
        with self.subTest(phrase="preservation digest"):
            self.assertIn("0x13d34bad", qualification,
                          "qualification lost the preservation digest")
        with self.subTest(phrase="300 s bound unchanged"):
            self.assertIn("the 300 s bound is unchanged", qualification,
                          "qualification lost the unchanged 300 s bound statement")
        with self.subTest(phrase="canonical unobserved"):
            self.assertIn("canonical sanitizer composition is unobserved", qualification,
                          "qualification lost the canonical-unobserved statement")
        with self.subTest(phrase="68-test count"):
            self.assertIn("68 tests", qualification,
                          "qualification no longer names the 68-test headless gate")

    def test_phase_59_delta(self):
        """PLANE-02/PLANE-03: the Phase 59 NBG1 render delta is recorded and pinned."""
        qualification = self._normalized("docs/qualification.md")
        with self.subTest(document="docs/qualification.md", phrase="delta heading"):
            self.assertIn("## phase 59 nbg1 render delta", qualification,
                          "qualification lost the Phase 59 NBG1 render delta heading")
        for phrase in (
            "nbg1 renders",
            "three-layer comparator",
            "0x0707",
            "0x0415",
            "nbg1_mode",
            "nbg1_conflict",
            "0x13d34bad",
            "68 tests",
            "the 300 s bound is unchanged",
            "canonical sanitizer composition is unobserved",
        ):
            with self.subTest(document="docs/qualification.md", phrase=phrase):
                self.assertIn(phrase, qualification,
                              f"Phase 59 delta lost required phrase: {phrase}")

    def test_phase_60_delta(self):
        """PLANE-04: the Phase 60 NBG1 proof delta is recorded and pinned."""
        qualification = self._normalized("docs/qualification.md")
        with self.subTest(document="docs/qualification.md", phrase="delta heading"):
            self.assertIn("## phase 60 nbg1 proof delta", qualification,
                          "qualification lost the Phase 60 NBG1 proof delta heading")
        for phrase in (
            "original dual-plane guest",
            "seven frames",
            "independent oracle",
            "mutating self-check",
            "12 named mutants",
            "compile-failure control",
            "marked per-plane",
            "ppm inversion",
            "3046a3342ddf07ccc40d37a85e3b9196c30fad880fafe503c8726319f0743b8a",
            "2d38cac0e94516076de252e3abfa98bb6bfd0123c63f7cd029ebcf1a69cd15ac",
            "00336c47d0df68e258ba5993335b22137ac688cf8874fb8a291c80f85a374476",
            "headless sanitize",
            "71 tests",
            "the 300 s bound is unchanged",
            "canonical sanitizer composition is unobserved",
            "profiles 1-10 keep their recorded digests",
        ):
            with self.subTest(document="docs/qualification.md", phrase=phrase):
                self.assertIn(phrase, qualification,
                              f"Phase 60 delta lost required phrase: {phrase}")

    def test_phase_61_delta(self):
        """CORE-04: the Phase 61 selectable demo delta is recorded and pinned."""
        qualification = self._normalized("docs/qualification.md")
        with self.subTest(document="docs/qualification.md", phrase="delta heading"):
            self.assertIn("## phase 61 selectable demo delta", qualification,
                          "qualification lost the Phase 61 selectable demo delta heading")
        for phrase in (
            "profile 11",
            "selector",
            "exact-string",
            "profile 5",
            "profile 10",
            "dual-plane demo",
            "parallax",
            "input response",
            "paired",
            "frame digest",
            "eleven",
            "release notes",
            "71 tests",
            "the 300 s bound is unchanged",
            "canonical sanitizer composition is unobserved",
            "profiles 1-10 keep their recorded digests",
            "no ctest is added",
        ):
            with self.subTest(document="docs/qualification.md", phrase=phrase):
                self.assertIn(phrase, qualification,
                              f"Phase 61 delta lost required phrase: {phrase}")

    def test_phase_63_delta(self):
        """REL-14: the Phase 63 VDP1 breadth contract and identity delta is recorded and pinned."""
        qualification = self._normalized("docs/qualification.md")
        with self.subTest(document="docs/qualification.md", phrase="delta heading"):
            self.assertIn("## phase 63 vdp1 breadth contract and identity delta", qualification,
                          "qualification lost the Phase 63 VDP1 breadth delta heading")
        for phrase in (
            "docs/vdp1-breadth-profile.md",
            "direct-load-sh2-vdp1-breadth-provisional",
            "profiles 8 and 12",
            "profiles 9 and 12",
            "0.3.0",
            "v1.13",
            "release-as: 0.3.0",
            "release-please manifest",
            "unknown-id",
            "71 tests",
            "the 300 s bound is unchanged",
            "the 58 s canonical deadline is unchanged",
            "canonical sanitizer composition is unobserved",
            "profiles 1-11 keep their recorded digests",
            "no ctest is added",
            "profile 8 remains unadmitted",
            "profile 10 stays --frame-only",
            "no diff-only mode",
            "phase 38 same-cycle citation is out of scope",
        ):
            with self.subTest(document="docs/qualification.md", phrase=phrase):
                self.assertIn(phrase, qualification,
                              f"Phase 63 delta lost required phrase: {phrase}")

    def test_same_cycle_ordering_doc(self):
        qualification = self._normalized("docs/qualification.md")
        with self.subTest(section="same-cycle ordering"):
            self.assertIn("phase 38 same-cycle ordering contract (model policy)", qualification,
                          "same-cycle ordering section is missing")
        for phrase in ("input delivery", "scu transfer (shared)", "smpc completion (direct-load)",
                       "synthetic raster/scu tick", "interrupt delivery", "cpu step",
                       "graphics device step"):
            with self.subTest(phrase=phrase):
                self.assertIn(phrase, qualification, f"fixed-order phrase missing: {phrase}")
        with self.subTest(marker="[u]"):
            self.assertIn("[u]", qualification,
                          "same-cycle cross-device questions are not labelled [u]")


class CILibretroJob(unittest.TestCase):
    """REL-04: the CI workflow keeps the separate libretro job wired."""

    @staticmethod
    def _job_block(workflow, name):
        """Slice one top-level job block out of the workflow text."""
        lines = workflow.splitlines()
        start = None
        for index, line in enumerate(lines):
            if re.match(r"^  %s:\s*$" % re.escape(name), line):
                start = index + 1
                break
        if start is None:
            return ""
        body = []
        for line in lines[start:]:
            if re.match(r"^  [A-Za-z0-9_-]+:\s*$", line):
                break
            if line.lstrip().startswith("#"):
                continue
            body.append(line)
        return "\n".join(body)

    def test_workflow_keeps_the_libretro_job(self):
        workflow = (installed.ROOT / ".github" / "workflows" / "core.yml").read_text(
            encoding="utf-8")
        libretro = self._job_block(workflow, "libretro")
        self.assertTrue(libretro, "CI workflow has no libretro job block")
        required = (
            ("libretro option", "-DVS_ENABLE_LIBRETRO=ON"),
            ("testing registration", "-DBUILD_TESTING=ON"),
            ("libretro targets", "--target virtuasaturn_libretro libretro_smoke"),
            ("runner", "runs-on:"),
            ("job timeout", "timeout-minutes:"),
        )
        for label, text in required:
            with self.subTest(fact=label):
                self.assertIn(text, libretro,
                              "libretro job lost the wiring fact: %s" % label)

        self.assertNotIn("-DBUILD_TESTING=OFF", libretro,
                         "libretro job regressed to BUILD_TESTING=OFF")

        ctest_runs = [line for line in libretro.splitlines()
                      if re.search(r"\brun:\s*.*\bctest\b", line)]
        self.assertTrue(ctest_runs, "libretro job has no ctest run step")
        self.assertTrue(
            any("libretro_smoke|libretro_determinism_scan" in line
                and "--no-tests=error" in line for line in ctest_runs),
            "libretro job does not run both checks with --no-tests=error")

        core = self._job_block(workflow, "core")
        self.assertTrue(core, "CI workflow has no core job block")
        core_facts = (
            ("portable core stays BUILD_TESTING=OFF", "-DBUILD_TESTING=OFF"),
            ("portable core sanitizer matrix", "sanitizers: [OFF, ON]"),
        )
        for label, text in core_facts:
            with self.subTest(fact=label):
                self.assertIn(text, core,
                              "CI workflow lost the portable core fact: %s" % label)
        self.assertNotIn("-DVS_ENABLE_LIBRETRO=ON", core,
                         "portable core job gained the libretro option")


PHASE_NUMBER_RE = re.compile(r"\b[Pp]hase[-_ ]?\d+\b")
PUBLIC_ARTIFACT_FILES = (
    "virtuasaturn_libretro.info",
    "README.md",
    "docs/libretro-core.md",
    "docs/nbg1-profile.md",
    "docs/vdp1-breadth-profile.md",
    "INSTALL.md",
    "docs/es-de-route.md",
)


def shell_function_bounds(text, name):
    """Return (lines, start, end) for a POSIX shell function `name() { ... }`."""
    lines = text.splitlines()
    start = None
    for index, line in enumerate(lines):
        if re.match(r"^%s\(\) \{" % re.escape(name), line):
            start = index
            break
    if start is None:
        raise AssertionError("shell function missing: %s" % name)
    for index in range(start + 1, len(lines)):
        if lines[index].startswith("}"):
            return lines, start, index
    raise AssertionError("unterminated shell function: %s" % name)


def shell_function(text, name):
    """The body lines of a POSIX shell function, without the `}` terminator."""
    lines, start, end = shell_function_bounds(text, name)
    return lines[start + 1:end]


def mutate_shell_function(text, name, mutate):
    """An in-memory copy of `text` with function `name`'s body transformed."""
    lines, start, end = shell_function_bounds(text, name)
    body = mutate(lines[start + 1:end])
    return "\n".join(lines[:start + 1] + body + lines[end:]) + "\n"


def python_function_bounds(text, name):
    """Return (lines, start, end) for the `def name` in `text`."""
    tree = ast.parse(text)
    for node in ast.walk(tree):
        if isinstance(node, ast.FunctionDef) and node.name == name:
            return text.splitlines(), node.lineno - 1, node.end_lineno
    raise AssertionError("python function missing: %s" % name)


def shell_sh_c_block(text):
    """The lines of the single-quoted `sh -c '...'` block in a shell script."""
    lines = text.splitlines()
    starts = [index for index, line in enumerate(lines) if "sh -c '" in line]
    if len(starts) != 1:
        raise AssertionError("expected one sh -c block, found %d" % len(starts))
    start = starts[0]
    for end in range(start, len(lines)):
        if lines[end].rstrip().endswith("'"):
            return lines[start:end + 1]
    raise AssertionError("unterminated sh -c block")


def c_function_bounds(text, name):
    """Return (lines, start, end) for a column-0 C function `name`."""
    lines = text.splitlines()
    pattern = re.compile(
        r"^(?:static\s+)?[A-Za-z_][A-Za-z0-9_\s\*]*\b%s\s*\(" % re.escape(name))
    start = None
    for index, line in enumerate(lines):
        if pattern.match(line):
            start = index
            break
    if start is None:
        raise AssertionError("C function missing: %s" % name)
    for index in range(start + 1, len(lines)):
        if lines[index] == "}":
            return lines, start, index
    raise AssertionError("unterminated C function: %s" % name)


class PublicArtifactPhaseNumbers(unittest.TestCase):
    """REL-06: no internal GSD phase number in a named public artifact."""

    def test_named_artifacts_have_no_phase_numbers(self):
        paths = [installed.ROOT / name for name in PUBLIC_ARTIFACT_FILES]
        paths += sorted((installed.ROOT / "docs").glob("release-notes-v*.md"))
        for path in paths:
            with self.subTest(path=path.relative_to(installed.ROOT)):
                hits = PHASE_NUMBER_RE.findall(path.read_text(encoding="utf-8"))
                self.assertEqual(hits, [], "%s names an internal phase: %s"
                                 % (path.relative_to(installed.ROOT), hits))

    def test_scan_self_test(self):
        self.assertEqual(PHASE_NUMBER_RE.findall("The input and audio layer."), [])
        self.assertEqual(PHASE_NUMBER_RE.findall("Phase 45 input"), ["Phase 45"])
        self.assertEqual(PHASE_NUMBER_RE.findall("phase-20 provisional"), ["phase-20"])

    def test_profile6_heading_and_anchor_are_phase_free(self):
        """The api-contract heading rename and README anchor cannot regress."""
        api = (installed.ROOT / "docs" / "api-contract.md").read_text(encoding="utf-8")
        readme = (installed.ROOT / "README.md").read_text(encoding="utf-8")
        with self.subTest(document="docs/api-contract.md"):
            self.assertIn("## Profile 6 (provisional)", api,
                          "api-contract lost the phase-free Profile 6 heading")
            self.assertNotIn("#profile-6-provisional-phase-20", api,
                             "api-contract still carries the phase-token anchor")
        with self.subTest(document="README.md"):
            self.assertIn("#profile-6-provisional)", readme,
                          "README lost the phase-free Profile 6 anchor")
            self.assertNotIn("#profile-6-provisional-phase-20", readme,
                             "README still links the phase-token anchor")


class ReleaseGateContract(unittest.TestCase):
    """Static wiring for the release gate: the shell driver and the verifier.

    Each shell assertion also runs against an in-memory mutated copy, so
    removing the fix makes this class fail instead of silently passing.
    """

    def setUp(self):
        self.shell = (installed.ROOT / "scripts" / "release.sh").read_text(
            encoding="utf-8")

    def assert_shell_function_has(self, name, needle):
        self.assertTrue(
            any(needle in line for line in shell_function(self.shell, name)),
            "%s lacks %r" % (name, needle))
        mutated = mutate_shell_function(
            self.shell, name, lambda body: [l for l in body if needle not in l])
        self.assertFalse(
            any(needle in line for line in shell_function(mutated, name)),
            "negative control: dropping %r from %s was not detected"
            % (needle, name))

    def test_public_artifact_files_include_install(self):
        expected = ("virtuasaturn_libretro.info", "README.md",
                    "docs/libretro-core.md", "docs/nbg1-profile.md",
                    "docs/vdp1-breadth-profile.md",
                    "INSTALL.md", "docs/es-de-route.md")

        def matches(files):
            return tuple(files) == expected

        self.assertTrue(matches(PUBLIC_ARTIFACT_FILES),
                        "PUBLIC_ARTIFACT_FILES lost INSTALL.md or the ES-DE route")
        mutated = tuple(name for name in expected if name != "docs/es-de-route.md")
        self.assertFalse(matches(mutated),
                         "negative control: dropping the ES-DE route was not detected")

    def test_check_runs_public_artifact_guards(self):
        self.assert_shell_function_has("run_check", "PublicArtifactPhaseNumbers")
        self.assert_shell_function_has("run_check", "PublicArtifactPrivatePaths")

    def test_check_writes_manifest(self):
        self.assert_shell_function_has("run_check", "--write-manifest")

    def test_gate_self_tests_run(self):
        """WR-09: both gate self-tests execute in the automated path."""
        for script in ("release_gate.py", "verify_release.py"):
            with self.subTest(script=script):
                process = subprocess.run(
                    [sys.executable, "-I",
                     str(installed.ROOT / "scripts" / script), "--self-test"],
                    stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                    timeout=120, check=False)
                self.assertEqual(
                    process.returncode, 0,
                    "%s --self-test failed:\n%s" % (
                        script, process.stderr.decode("utf-8", "replace")))

    def test_release_self_test_survives_unrelated_workflow_edits(self):
        """Only gated workflow text may fail the self-test that publish runs."""
        workflow = (installed.ROOT / ".github" / "workflows" / "release.yml"
                    ).read_text(encoding="utf-8")
        config = (installed.ROOT / "release-please-config.json").read_text(
            encoding="utf-8")
        edited = re.sub(r"(?m)^(\s*timeout-minutes: \d+)$", r"\g<1>1", workflow)
        edited = re.sub(r"(?m)^(\s*- name: .*)$", r"\1 (renamed)", edited)
        edited = edited.replace("needs: [release-please, ci]",
                                "needs: [ci, release-please]")
        self.assertNotEqual(workflow, edited)
        release_gate.self_test_release_workflow(edited, config)
        # The live files are still the ones checked.
        broken = workflow.replace("needs.ci.result == 'success'",
                                  "needs.ci.result != 'failure'")
        with self.assertRaisesRegex(ValueError,
                                    "release_workflow_publish_ran:ci_cancelled"):
            release_gate.self_test_release_workflow(broken, config)
        undrafted = json.loads(config)
        undrafted["packages"]["."]["draft"] = False
        with self.assertRaisesRegex(ValueError, "release_config_not_draft"):
            release_gate.self_test_release_workflow(workflow,
                                                    json.dumps(undrafted))

    def test_release_self_test_refusal_is_typed(self):
        refusal = ValueError("release_workflow_ci_ref")
        with patch.object(release_gate, "self_test", side_effect=refusal), \
                contextlib.redirect_stderr(io.StringIO()) as captured:
            self.assertEqual(release_gate.main(["--self-test"]), 1)
        self.assertEqual(captured.getvalue(),
                         "release_gate: release_workflow_ci_ref\n")

    def test_check_has_pipe_free_digest(self):
        """WR-06: the tarball digest is computed without a masking pipe."""
        self.assertNotIn("| awk '{print $1}'", self.shell,
                         "the tarball digest is computed through a masking pipe")
        self.assert_shell_function_has("run_check", "sha256_of")

    def test_publish_gates_verify_manifest(self):
        self.assert_shell_function_has("run_publish_gates", "--verify-manifest")

    def test_milestone_audit_gate(self):
        self.assert_shell_function_has("require_milestone_audit", "--audit")

    def test_publish_calls_publish_gates(self):
        """WR-07: deleting the gates call must not leave every control green."""
        self.assert_shell_function_has("run_publish", "run_publish_gates")

    def test_owner_record_required(self):
        """T-56-03: publish refuses without the untracked owner record."""
        self.assert_shell_function_has("run_publish", "require_owner_record")
        self.assert_shell_function_has("generate_notes", "owner-deck-record.txt")

    def test_publish_never_rebuilds(self):
        body = shell_function(self.shell, "run_publish")
        self.assertFalse([line for line in body if line.strip() == "run_check"],
                         "run_publish calls run_check instead of shipping the "
                         "tested --check artifact")
        mutated = mutate_shell_function(
            self.shell, "run_publish", lambda body: body + ["    run_check"])
        self.assertTrue(
            any(line.strip() == "run_check"
                for line in shell_function(mutated, "run_publish")),
            "negative control: an injected run_check call was not detected")

    def test_command_fixture_dependency(self):
        cmake = (installed.ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        line = "add_dependencies(frame_artifact_contract original_command_game_fixture)"

        def depends(text):
            return line in [l.strip() for l in text.splitlines()]

        self.assertTrue(depends(cmake),
                        "frame_artifact_contract does not depend on the command fixture")
        mutated = "\n".join(l for l in cmake.splitlines() if l.strip() != line)
        self.assertFalse(depends(mutated),
                         "negative control: dropping the dependency line was not detected")

    def test_install_layout_requires_tarball(self):
        source = (installed.ROOT / "scripts" / "verify_release.py").read_text(
            encoding="utf-8")
        guard = 'require(contents is not None, "tarball_required")'

        def has_guard(text):
            lines, start, end = python_function_bounds(
                text, "check_install_layout_requires")
            return any(guard in line for line in lines[start:end])

        self.assertTrue(has_guard(source),
                        "check_install_layout_requires lacks the tarball guard")
        lines, start, end = python_function_bounds(
            source, "check_install_layout_requires")
        mutated = "\n".join(lines[:start]
                            + [l for l in lines[start:end] if guard not in l]
                            + lines[end:]) + "\n"
        self.assertFalse(has_guard(mutated),
                         "negative control: removing the tarball guard was not detected")

    def test_version_check_uses_docs_root(self):
        """IN-02: `--docs-root` scopes the version check, not just the docs."""
        source = (installed.ROOT / "scripts" / "verify_release.py").read_text(
            encoding="utf-8")
        call = "check_version(contents, args.version, args.docs_root)"

        def uses_docs_root(text):
            lines, start, end = python_function_bounds(text, "main")
            return any(call in line for line in lines[start:end])

        self.assertTrue(uses_docs_root(source),
                        "main checks the version against the repository root")
        mutated = source.replace(call, "check_version(contents, args.version, ROOT)")
        self.assertNotEqual(source, mutated)
        self.assertFalse(uses_docs_root(mutated),
                         "negative control: a repo-rooted version check was not "
                         "detected")

    def test_main_ties_notes_digest_to_tarball(self):
        """46 IN-04: the notes digest is compared to the tarball bytes."""
        source = (installed.ROOT / "scripts" / "verify_release.py").read_text(
            encoding="utf-8")
        call = "check_notes(args.notes, args.tarball)"

        def ties_notes(text):
            lines, start, end = python_function_bounds(text, "main")
            return any(call in line for line in lines[start:end])

        self.assertTrue(ties_notes(source),
                        "main does not pass the tarball to check_notes")
        mutated = source.replace(call, "check_notes(args.notes)")
        self.assertNotEqual(source, mutated)
        self.assertFalse(ties_notes(mutated),
                         "negative control: a notes-only check_notes call was "
                         "not detected")

    def test_tarball_pipeline_has_no_pipe(self):
        """46 IN-08: the tar/gzip step is `&&`-chained, never a masked pipe."""
        block = shell_sh_c_block(self.shell)
        self.assertFalse([line for line in block if "| gzip" in line],
                         "the docker tar step pipes into gzip, masking tar failure")
        self.assertTrue([line for line in block if "&& gzip" in line],
                        "the docker tar step does not chain gzip with &&")
        mutated = self.shell.replace(
            '&& gzip -n -f "/out/${TARBALL%.tar.gz}.tar"',
            '| gzip -n > "/out/${TARBALL}"')
        self.assertNotEqual(self.shell, mutated)
        self.assertTrue(
            [line for line in shell_sh_c_block(mutated) if "| gzip" in line],
            "negative control: restoring the piped tar step was not detected")

    def test_publish_accepts_manifest_tag(self):
        """46 IN-11: an existing tag is accepted only at the manifest commit."""
        names = [line.split("(")[0] for line in self.shell.splitlines()
                 if re.match(r"^[A-Za-z_]\w*\(\) \{", line)]
        self.assertIn("require_tag_state", names,
                      "require_tag_state is not defined")
        renamed = self.shell.replace("require_tag_state", "require_tag_state_gone")
        mutated_names = [line.split("(")[0] for line in renamed.splitlines()
                         if re.match(r"^[A-Za-z_]\w*\(\) \{", line)]
        self.assertNotIn("require_tag_state", mutated_names,
                         "negative control: a missing require_tag_state was not "
                         "detected")
        self.assert_shell_function_has("run_publish_gates", "require_tag_state")

    def test_publish_resumes_existing_release(self):
        """46 IN-11: gh auth is checked and an existing release is validated."""
        self.assert_shell_function_has("run_publish", "gh auth status")
        self.assert_shell_function_has("run_publish", "gh release view")
        self.assert_shell_function_has(
            "run_publish", "--json assets --jq '.assets[].name'")
        self.assert_shell_function_has(
            "run_publish", '[ "$actual_assets" = "$expected_assets" ]')
        self.assert_shell_function_has("run_publish", "gh release download")
        self.assert_shell_function_has(
            "run_publish", "does not match the manifest digest")

    def test_core_requires_little_endian_host(self):
        """45 IN-06: CMake refuses a big-endian host."""
        cmake = (installed.ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        guard = (
            "include(TestBigEndian)",
            "test_big_endian(VS_BIG_ENDIAN)",
            "if(VS_BIG_ENDIAN)",
            'message(FATAL_ERROR "VS_ENABLE_LIBRETRO requires a little-endian host")',
        )
        def has_guard(text):
            stripped = [line.strip() for line in text.splitlines()]
            return all(line in stripped for line in guard)

        self.assertTrue(has_guard(cmake),
                        "CMake lacks the little-endian guard")
        mutated = "\n".join(line for line in cmake.splitlines()
                            if line.strip() not in guard)
        self.assertFalse(has_guard(mutated),
                         "negative control: removing the little-endian guard "
                         "was not detected")

    def test_little_endian_documented(self):
        """45 IN-06: the core doc states the little-endian requirement."""
        doc = (installed.ROOT / "docs" / "libretro-core.md").read_text(
            encoding="utf-8")
        sentence = "The core requires a little-endian x86_64 host."

        def documents(text):
            return sentence in text

        self.assertTrue(documents(doc),
                        "docs/libretro-core.md lacks the little-endian sentence")
        mutated = doc.replace(sentence, "The core requires an x86_64 host.")
        self.assertNotEqual(doc, mutated)
        self.assertFalse(documents(mutated),
                         "negative control: dropping the little-endian sentence "
                         "was not detected")

    def test_reference_advance_mirrors_stop_handling(self):
        """44 IN-08: the reference continues on a waiting stop with progress."""
        source = (installed.ROOT / "tests" / "libretro_smoke.c").read_text(
            encoding="utf-8")
        lines, start, end = c_function_bounds(source, "reference_advance_frame")
        body = lines[start:end]
        forbidden = (
            "audio_available) {",
            "stop != VS_ADVANCE_STOP_BUDGET_EXHAUSTED",
        )
        for needle in forbidden:
            self.assertFalse([line for line in body if needle in line],
                             "reference_advance_frame keeps the divergent "
                             "early break: %s" % needle)
        injected = [
            "        if (audio_available) {",
            "            if (stop != VS_ADVANCE_STOP_BUDGET_EXHAUSTED || result.consumed_ticks == 0U) {",
            "                break;",
            "            }",
            "        }",
        ]
        mutated = "\n".join(lines[:end] + injected + lines[end:]) + "\n"
        mlines, mstart, mend = c_function_bounds(mutated, "reference_advance_frame")
        mbody = mlines[mstart:mend]
        self.assertTrue([line for line in mbody if "audio_available) {" in line],
                        "negative control: restoring the early break was not "
                        "detected")

    def test_waiting_drain_control_called_from_main(self):
        """44 IN-07: the loaded core's waiting drain has a focused control."""
        source = (installed.ROOT / "tests" / "libretro_smoke.c").read_text(
            encoding="utf-8")
        lines, start, end = c_function_bounds(source, "main")
        self.assertTrue(
            any("check_waiting_drain_control" in line for line in lines[start:end]),
            "main does not call check_waiting_drain_control")
        mutated = "\n".join(
            line for line in source.splitlines()
            if "check_waiting_drain_control(&game)" not in line) + "\n"
        mlines, mstart, mend = c_function_bounds(mutated, "main")
        self.assertFalse(
            any("check_waiting_drain_control" in line for line in mlines[mstart:mend]),
            "negative control: dropping the waiting-path control call was not "
            "detected")

    def test_pacing_comment_is_reference_scoped(self):
        """44 IN-07: the comment names the reference mirror, not the core."""
        source = (installed.ROOT / "tests" / "libretro_smoke.c").read_text(
            encoding="utf-8")
        lines, start, end = c_function_bounds(source, "main")
        body = "\n".join(lines[start:end])
        self.assertIn("/* Reference pacing proof:", body,
                      "main lacks the reference-scoped pacing comment")
        self.assertNotIn("/* Pacing proof:", source,
                         "the overstating pacing comment remains")
        mutated = source.replace("/* Reference pacing proof:", "/* Pacing proof:")
        self.assertNotEqual(source, mutated)
        mlines, mstart, mend = c_function_bounds(mutated, "main")
        self.assertNotIn(
            "/* Reference pacing proof:", "\n".join(mlines[mstart:mend]),
            "negative control: reverting the pacing comment was not detected")


CONTROL_CAPTURE_RE = re.compile(
    r'^CONTROL_CAPTURE_SHA256\s*=\s*"[0-9a-f]{64}"', re.MULTILINE)


class ReleaseHonestyContract(unittest.TestCase):
    """Static pins for the release-honesty residuals (43 IN-09, 49 W1, docs).

    Each assertion also runs against an in-memory mutated copy that
    reintroduces the defect, so removing the fix makes this class fail.
    """

    def test_rgb565_rejection_control_pinned(self):
        """43 IN-09: the runtime RGB565-rejection control cannot vanish."""
        source = (installed.ROOT / "tests" / "libretro_smoke.c").read_text(
            encoding="utf-8")
        lines, start, end = c_function_bounds(source, "main")
        body = lines[start:end]
        needles = (
            "g_reject_pixel_format = true",
            "CHECK(!p_retro_load_game(&game));",
            'strstr(g_last_message, "RGB565")',
        )
        for needle in needles:
            self.assertTrue([line for line in body if needle in line],
                            "the RGB565-rejection control lost: %s" % needle)
        mutated = "\n".join(
            line for line in source.splitlines()
            if not any(needle in line for needle in needles)) + "\n"
        mlines, mstart, mend = c_function_bounds(mutated, "main")
        mbody = mlines[mstart:mend]
        self.assertFalse(
            [needle for needle in needles
             if any(needle in line for line in mbody)],
            "negative control: removing the RGB565-rejection control was not "
            "detected")

    def test_control_digest_is_read_from_vectors(self):
        """49 W1: no hardcoded control digest; the vector source supplies it."""
        harness = (installed.ROOT / "tests" / "headless_frame_record.py").read_text(
            encoding="utf-8")
        self.assertIsNone(CONTROL_CAPTURE_RE.search(harness),
                          "the harness still hardcodes CONTROL_CAPTURE_SHA256")
        # The scoped regex must not be overbroad: the three unrelated 64-hex
        # constants stay, and only the control assignment is forbidden.
        for name in ("PROFILE9_PPM_SHA256", "PROFILE10_PPM_SHA256",
                     "RECOVERY_RGB555_SHA256"):
            self.assertRegex(harness, r"%s\s*=\s*\"[0-9a-f]{64}\"" % name,
                             "the control regex would also trip %s" % name)
        self.assertIn("control_capture_digest(args.command_vectors)", harness,
                      "the harness does not read the control digest")
        mutated = harness + (
            '\nCONTROL_CAPTURE_SHA256 = "%s"\n' % ("0" * 64))
        self.assertIsNotNone(CONTROL_CAPTURE_RE.search(mutated),
                             "negative control: reintroducing the hardcoded "
                             "control digest was not detected")

    def test_cmake_passes_command_vectors(self):
        """49 W1: the CTest command supplies the vector source."""
        cmake = (installed.ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        line = ('--command-vectors "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/'
                'original-command-game/expected-vectors.json"')

        def passes_vectors(text):
            return line in [l.strip() for l in text.splitlines()]

        self.assertTrue(passes_vectors(cmake),
                        "headless_frame_artifact omits --command-vectors")
        mutated = "\n".join(l for l in cmake.splitlines() if l.strip() != line)
        self.assertFalse(passes_vectors(mutated),
                         "negative control: dropping --command-vectors was not "
                         "detected")

    def test_release_notes_milestone_mapping(self):
        """The v0.1.0 notes stay true at MILESTONE=v1.11."""
        notes = (installed.ROOT / "docs" / "release-notes-v0.1.0.md").read_text(
            encoding="utf-8")
        mapping = "maps to milestones **v1.9-v1.11**"

        def maps_milestones(text):
            return mapping in text

        self.assertTrue(maps_milestones(notes),
                        "the release notes do not state the v1.9-v1.11 mapping")
        mutated = notes.replace(
            mapping,
            'maps to milestone **v1.9**, "Libretro core and first public release"')
        self.assertNotEqual(notes, mutated)
        self.assertFalse(maps_milestones(mutated),
                         "negative control: reverting the milestone mapping was "
                         "not detected")


PRIVATE_PATH_RE = re.compile(r"\.planning/|/Users/|/home/")
# release/CHECKLIST.md:76,79,89 carry approved `/Users/example/` scrub
# instructions. Strip the placeholder only when it is the whole path segment: a
# following `..` or another path component means it is not the placeholder, so
# a real path that merely starts with it still fails.
SCRUB_PLACEHOLDER_RE = re.compile(r"/(?:Users|home)/example/(?![\w./-])")


class PublicArtifactPrivatePaths(unittest.TestCase):
    """T-55-07: no private planning path or real home path in a public artifact."""

    def scan(self, text):
        return PRIVATE_PATH_RE.findall(SCRUB_PLACEHOLDER_RE.sub("", text))

    def test_public_artifacts_have_no_private_paths(self):
        paths = [installed.ROOT / name for name in PUBLIC_ARTIFACT_FILES]
        paths += sorted((installed.ROOT / "docs").glob("release-notes-v*.md"))
        paths.append(installed.ROOT / "release" / "CHECKLIST.md")
        for path in paths:
            with self.subTest(path=path.relative_to(installed.ROOT)):
                hits = self.scan(path.read_text(encoding="utf-8"))
                self.assertEqual(
                    hits, [], "%s names a private path: %s"
                    % (path.relative_to(installed.ROOT), hits))

    def test_scan_self_test(self):
        self.assertEqual(self.scan("no private paths here"), [])
        self.assertEqual(self.scan("see .planning/milestones/x.md"),
                         [".planning/"])
        self.assertEqual(self.scan("scrub to /Users/example/ and /home/example/"),
                         [])
        # The synthetic owner-name fixture is constructed at runtime so the
        # tracked test source carries no literal private-path-shaped blob.
        owner_name = "owner-name"
        self.assertEqual(self.scan("real /Users/" + owner_name + "/project"),
                         ["/Users/"])
        self.assertEqual(self.scan("real /home/" + owner_name + "/project"),
                         ["/home/"])
        self.assertEqual(
            self.scan("/Users/example/ then /Users/" + owner_name + "/secret"),
            ["/Users/"],
            "a real path sharing a line with the scrub placeholder must fail")
        self.assertEqual(
            self.scan("/Users/example/../owner/secret"), ["/Users/"],
            "a placeholder prefix with a `..` component must fail")
        self.assertEqual(
            self.scan("/Users/example/secret"), ["/Users/"],
            "a real home named `example` with a child path must fail")


if __name__=="__main__":
    unittest.main(argv=[sys.argv[0]])
