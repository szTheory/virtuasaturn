#!/usr/bin/env python3
"""Bounded canonical local check; raw child text never enters the evidence."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import sys
import time
import uuid
import xml.etree.ElementTree as ET

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tests"))
from interaction_record import bounded_read, collect, excerpt
from installed_consumer import validate_evidence

REQUIRED={"headless_interaction_record","lifecycle_headless","headless_diagnostic_record",
          "lifecycle_contract","profile_contract","output_capabilities","execution_contract",
          "execution_overflow","shared_machine_contract","media_contract","persistence_contract",
          "direct_load_contract","direct_load_assembled","sh2_tracer_fixture_contract",
          "headless_tracer_record","installed_consumer","vdp2_frame_contract","smpc_contract",
          "original_game_contract","installed_copy_contract"}
REQUIRED.update({"vdp1_diagnostic_baseline","vdp1_diagnostic_drawing","vdp1_diagnostic_contract",
    "graphics_profile_contract","graphics_work_overflow","graphics_legacy_game",
    "original_graphics_game_contract","installed_graphics_public",
    "installed_graphics_contract","qualification_evidence_contract",
    "audio_profile_contract","audio_access_contract","audio_fault_contract","audio_slot_contract",
    "original_audio_game_contract","audio_oracle_self_check"})
REQUIRED.update({"host_audio_sink_contract","installed_audio_contract"})
if platform.system()=="Darwin":
    REQUIRED.add("appkit_background_smoke")
    REQUIRED.add("appkit_audio_smoke")
# CTest parallel level, the measured `ctest_parallel` in
# .planning/phases/18-installed-and-host-playback-qualification/evidence/headless-parallel.json
# (RESOURCE_LOCK groups keep build-tree walkers, the SH-2 tracer fixture and AppKit processes apart).
CTEST_PARALLEL=4

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def load_average():
    try:
        return [round(value,2) for value in os.getloadavg()]
    except OSError:
        return None

def appkit_audio_summary(record,digest):
    """Probe and counter summary of a passing appkit-audio record (tests/appkit_audio_runner.py)."""
    observed=record["observation"]
    return dict(artifact="appkit-audio/appkit-audio-evidence.json",sha256=digest,
        elapsed_seconds=record["elapsed_seconds"],identities=record["identities"],
        probe=dict(status=record["probe"]["status"],detail=record["probe"]["detail"],
                   observation=record["probe_observation"]),
        audio_mode=observed["audio_mode"],policy=observed["policy"],audio_counters=observed["audio"],
        engine={k:observed["engine"][k] for k in ("engine_inits","manual_enables","realtime_starts",
            "live_engine_constructed","touched_before_enable","input_touches")},
        pulled_sha256=observed["capture"]["pulled_sha256"],
        engine_frames_equal_pulled=observed["capture"]["engine_frames_equal_pulled"])

def cost_record(report,parallel,cpu_count,load_before,load_after):
    """Stage costs. Under ctest -j tests overlap, so the ctest stage's own wall is the cost and the
    per-test sum is reported separately; it may exceed the wall."""
    tests=report.get("tests",[])
    ctest=report.get("stages",{}).get("ctest")
    longest=max(tests,key=lambda t:t["elapsed_seconds"]) if tests else None
    return dict(total_wall_seconds=report.get("elapsed_seconds"),
        top_level_stages_seconds={k:v["elapsed_seconds"] for k,v in report.get("stages",{}).items()},
        validation_seconds=report.get("validation_seconds",0),
        nested_installed=report.get("installed",{}).get("costs",{}),
        ctest_wall_seconds=ctest["elapsed_seconds"] if ctest else None,
        ctest_test_seconds_sum=round(sum(t["elapsed_seconds"] for t in tests),6),
        ctest_parallel=parallel,cpu_count=cpu_count,
        load_average=dict(before=None if load_before is None else list(load_before),
                          after=None if load_after is None else list(load_after)),
        critical_path_test=None if longest is None else dict(name=longest["name"],seconds=longest["elapsed_seconds"]),
        counts=dict(configures=int("configure" in report.get("stages",{})),
            core_builds=int("build" in report.get("stages",{})),
            ctest_invocations=int(ctest is not None),tests=len(tests)),
        nesting="installed and test durations are nested under ctest; do not add them to top-level wall time. "
                "Tests overlap under ctest -j, so ctest_test_seconds_sum can exceed ctest_wall_seconds")

def validate_required_tests(tests,required=REQUIRED):
    if len(tests)!=len(required) or {t.get("name") for t in tests}!=required:
        raise ValueError("required_tests_absent")
    if not all(t.get("status")=="run" and t.find("failure") is None and
               t.find("skipped") is None for t in tests):
        raise ValueError("required_tests_not_passed")

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--sanitize",action="store_true")
    args=parser.parse_args()
    mode="sanitize" if args.sanitize else "native"
    build=ROOT/"build"/mode
    build.mkdir(parents=True,exist_ok=True)
    cpu_count=os.cpu_count() or 1
    parallel=min(CTEST_PARALLEL,cpu_count)
    load_before=load_after=None
    start=time.monotonic()
    report=dict(schema_version=2,mode=mode,status="fail",stages={},tests=[],
                host=dict(system=platform.system(),release=platform.release(),architecture=platform.machine()),
                tools=dict(python=platform.python_version()),identities={})
    def require(ok,code):
        if not ok:
            raise ValueError(code)
    def run(name,argv,success=True):
        remaining=58-(time.monotonic()-start)
        require(remaining>0,"overall_deadline")
        then=time.monotonic()
        p=collect(argv,deadline=remaining)
        stage=dict(return_code=p["return_code"],timed_out=p["timed_out"],error=p["error"],
                   reaped=p["reaped"],elapsed_seconds=round(time.monotonic()-then,6))
        for s in ("stdout","stderr"):
            stage[s]=dict(excerpt=excerpt(p[s]),bytes=len(p[s]),
                          sha256=hashlib.sha256(p[s]).hexdigest(),truncated=p[s+"_truncated"])
        report["stages"][name]=stage
        require(p["reaped"] and not p["timed_out"] and not p["error"],name+"_collection")
        if success:
            require(p["return_code"]==0,name+"_failed")
        return p
    try:
        cache=build/"CMakeCache.txt"
        if cache.exists():
            generator=re.search(r"^CMAKE_GENERATOR:INTERNAL=(.+)$",cache.read_text(),re.MULTILINE)
            require(generator is not None and generator.group(1)=="Unix Makefiles","generator_conflict")
        for tool in ("cmake","ctest"):
            p=run(tool+"_version",[tool,"--version"])
            match=re.search(rb"version ([0-9]+(?:\.[0-9]+)+)",p["stdout"])
            require(match is not None,"tool_identity")
            report["tools"][tool]=match.group(1).decode("ascii")
        configure=["cmake","-G","Unix Makefiles","-S",str(ROOT),"-B",str(build),"-DCMAKE_BUILD_TYPE=Debug",
                   "-DBUILD_TESTING=ON","-DVS_ENABLE_SANITIZERS="+("ON" if args.sanitize else "OFF")]
        if platform.system()=="Darwin":
            # Canonical macOS qualification always observes the real native host,
            # including when a prior raw CMake build cached the C-only option.
            configure.append("-DVS_ENABLE_APPKIT=ON")
        run("configure",configure)
        generator=re.search(r"^CMAKE_GENERATOR:INTERNAL=(.+)$",cache.read_text(),re.MULTILINE)
        require(generator is not None and generator.group(1)=="Unix Makefiles","generator_identity")
        report["generator"]=generator.group(1)
        compiler_files=list((build/"CMakeFiles").glob("*/CMakeCCompiler.cmake"))
        require(len(compiler_files)==1,"compiler_metadata")
        metadata=compiler_files[0].read_text()
        for field,label in (("CMAKE_C_COMPILER_ID","compiler"),("CMAKE_C_COMPILER_VERSION","compiler_version")):
            match=re.search(r'set\('+field+r' "([A-Za-z0-9_.+-]+)"\)',metadata)
            require(match is not None,"compiler_identity")
            report["tools"][label]=match.group(1)
        run("build",["cmake","--build",str(build)])
        junit=build/"check-ctest.xml"
        junit.unlink(missing_ok=True) # No stale report may count as this invocation.
        (build/"installed-consumer.json").unlink(missing_ok=True)
        (build/"installed-run.json").unlink(missing_ok=True)
        (build/"original-game-evidence.json").unlink(missing_ok=True)
        (build/"appkit-evidence.json").unlink(missing_ok=True)
        (build/"appkit-audio"/"appkit-audio-evidence.json").unlink(missing_ok=True)
        invocation=uuid.uuid4().hex
        report["invocation_id"]=invocation
        load_before=load_average()
        try:
            result=run("ctest",["cmake","-E","env","VS_CHECK_RUN_ID="+invocation,
                         "ctest","--test-dir",str(build),"-j",str(parallel),"--output-on-failure","--no-tests=error",
                         "--output-junit",str(junit)],success=False)
        finally:
            load_after=load_average()
        require(junit.is_file(),"ctest_report_absent")
        suite=ET.fromstring(bounded_read(junit,1024*1024))
        tests=suite.findall(".//testcase")
        report["tests"]=[dict(name=t.get("name") if t.get("name") in REQUIRED else "unexpected_test",
                              status=t.get("status") if t.get("status") in ("run","notrun","disabled") else "unknown",
                              elapsed_seconds=float(t.get("time","0")),
                              failed=t.find("failure") is not None,
                              skipped=t.find("skipped") is not None) for t in tests]
        validate_required_tests(tests)
        require(result["return_code"]==0,"ctest_failed")
        marker=json.loads(bounded_read(build/"installed-run.json",4096))
        then=time.monotonic()
        installed=validate_evidence(build,mode,"all",owner=marker["owner_pid"],invocation=invocation)
        report["validation_seconds"]=round(time.monotonic()-then,6)
        require(installed["status"]=="pass" and installed["mode"]==mode,"installed_evidence")
        report["installed"]=dict(artifact="installed-consumer.json",sha256=sha(build/"installed-consumer.json"),
                                 elapsed_seconds=installed["elapsed_seconds"],
                                 stages_seconds={k:v["elapsed_seconds"] for k,v in installed["stages"].items()},
                                 identities=installed["identities"])
        report["installed"].update(run_id=installed["run_id"], copied_inputs=installed["copied_inputs"],
            build_contract=installed["build_contract"],copy_bounds=installed["copy_bounds"],
            tools=installed["tools"],fixture_admissions=installed["fixture_admissions"],costs=installed["costs"],
            observation_boundary="copied relocated Release public/native consumers")
        report["graphics_public"]=installed["graphics_public"]
        report["graphics_fixture_identities"]={name:{product:dict(bytes=(build/"fixtures"/name/product).stat().st_size,
            sha256=sha(build/"fixtures"/name/product)) for product in ("program.bin","program.elf","build-evidence.json")}
            for name in ("vdp1-diagnostic","original-four-cell-graphics")}
        report["audio_public"]=installed["audio_public"]
        audio_game=build/"fixtures"/"audio-four-cell-game"
        report["audio_fixture_identities"]={product:dict(bytes=(audio_game/product).stat().st_size,
            sha256=sha(audio_game/product)) for product in ("program.bin","program.elf","build-evidence.json")}
        tracer=build/"fixtures"/"sh2-tracer"
        generated=("program.bin","program.elf","program.map","program.lst","build-evidence.json")
        report["tracer_fixture_identities"]={name:dict(
            path=f"build/{mode}/fixtures/sh2-tracer/{name}",byte_length=(tracer/name).stat().st_size,
            sha256=sha(tracer/name)) for name in generated}
        vdp2=build/"fixtures"/"vdp2-frame"
        vdp2_generated=("program.bin","program.elf","program.map","program.lst","build-evidence.json")
        report["vdp2_frame_fixture_identities"]={name:dict(
            path=f"build/{mode}/fixtures/vdp2-frame/{name}",byte_length=(vdp2/name).stat().st_size,
            sha256=sha(vdp2/name)) for name in vdp2_generated}
        game=build/"fixtures"/"original-game"
        report["original_game_fixture_identities"]={name:dict(
            path=f"build/{mode}/fixtures/original-game/{name}",byte_length=(game/name).stat().st_size,
            sha256=sha(game/name)) for name in generated}
        game_record=json.loads(bounded_read(build/"original-game-evidence.json",512*1024))
        require(game_record["status"]=="pass","original_game_evidence")
        report["original_game"]=dict(artifact="original-game-evidence.json",
            sha256=sha(build/"original-game-evidence.json"),elapsed_seconds=game_record["elapsed_seconds"],
            identities=game_record["identities"])
        if platform.system()=="Darwin":
            native_record=json.loads(bounded_read(build/"appkit-evidence.json",512*1024))
            require(native_record["status"]=="pass","appkit_evidence")
            report["appkit_background"]=dict(artifact="appkit-evidence.json",sha256=sha(build/"appkit-evidence.json"),
                elapsed_seconds=native_record["elapsed_seconds"],identities=native_record["identities"])
            audio_path=build/"appkit-audio"/"appkit-audio-evidence.json"
            audio_record=json.loads(bounded_read(audio_path,512*1024))
            require(audio_record["status"]=="pass","appkit_audio_evidence")
            require(audio_record["invocation"]==invocation,"appkit_audio_invocation")
            report["appkit_audio"]=appkit_audio_summary(audio_record,sha(audio_path))
        files=["CMakeLists.txt","cmake/VirtuaSaturnConfig.cmake.in","src/core.c","src/scsp.c",
               "src/scsp.h","src/headless.c",
               "include/virtuasaturn/core.h","scripts/check.sh","scripts/check.py",
               "scripts/build_sh2_tracer.py","scripts/sh2_admission.py","scripts/sh2_audio_admission.py",
               "scripts/sh2_audio_game_admission.py",
               "src/host/macos/audio_sink.h","tests/audio_reference.h","tests/installed/audio_consumer.c",
               "tests/installed/CMakeLists.txt","tests/installed/consumer.c",
               "tests/installed_consumer.py","tests/installed/graphics_consumer.c","tests/qualification_evidence_contract.py",
               "tests/installed_copy_contract.py","tests/interaction_record.py","tests/headless_record.py",
               "tests/tracer_record.py","tests/vdp2_frame_contract_runner.py",
               "tests/audio_profile_contract_runner.py","tests/audio_slot_contract_runner.py",
               "tests/original_audio_game_runner.py","tests/audio_oracle_self_check.py",
               "tests/original_game_record.py"]
        files+=sorted(str(p.relative_to(ROOT)) for p in (ROOT/"tests").glob("*.c"))
        if platform.system()=="Darwin":
            files+=["src/host/macos/appkit_host.h","src/host/macos/appkit_host.m",
                    "src/host/macos/main.m","tests/appkit_background_smoke.m","tests/appkit_host_runner.py",
                    "tests/appkit_audio_smoke.m","tests/appkit_audio_runner.py"]
        files+=sorted(str(p.relative_to(ROOT)) for p in (ROOT/"tests/fixtures").glob("*/*") if p.is_file())
        report["identities"]={name:sha(ROOT/name) for name in files}
        report["artifacts"]={"core_archive":sha(build/"libvirtuasaturn.a"),
                             "headless":sha(build/"virtuasaturn-headless"),
                             "ctest_result":sha(junit),
                             "tracer_raw_image":sha(tracer/"program.bin"),
                             "tracer_elf":sha(tracer/"program.elf"),
                             "tracer_build_evidence":sha(tracer/"build-evidence.json"),
                             "vdp2_frame_raw_image":sha(vdp2/"program.bin"),
                             "vdp2_frame_elf":sha(vdp2/"program.elf"),
                             "vdp2_frame_build_evidence":sha(vdp2/"build-evidence.json")}
        report["artifacts"].update(original_game_runner=sha(build/"original_game_contract"),
            original_game_raw_image=sha(game/"program.bin"),original_game_elf=sha(game/"program.elf"))
        require(time.monotonic()-start<=58,"overall_deadline")
        report["status"]="pass"
    except Exception as error:
        report["failure"]=str(error) if type(error) is ValueError and str(error).replace("_","").isalnum() else "check_exception"
    report["elapsed_seconds"]=round(time.monotonic()-start,6)
    report["costs"]=cost_record(report,parallel,cpu_count,load_before,load_after)
    (build/"check-evidence.json").write_text(json.dumps(report,indent=2)+"\n")
    print("VirtuaSaturn "+mode+": "+report["status"]+"; evidence build/"+mode+"/check-evidence.json")
    for name,stage in report["stages"].items():
        print(name+": "+str(stage["return_code"])+" ("+str(stage["elapsed_seconds"])+"s)")
    if report["status"]!="pass":
        print("failure: "+report["failure"],file=sys.stderr)
    return 0 if report["status"]=="pass" else 1

if __name__=="__main__":
    sys.exit(main())
