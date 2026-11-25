#!/usr/bin/env python3
"""Bounded canonical local check; raw child text never enters the evidence."""
import argparse
import hashlib
import json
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
if platform.system()=="Darwin":
    REQUIRED.add("appkit_background_smoke")

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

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
        invocation=uuid.uuid4().hex
        report["invocation_id"]=invocation
        result=run("ctest",["cmake","-E","env","VS_CHECK_RUN_ID="+invocation,
                     "ctest","--test-dir",str(build),"--output-on-failure","--no-tests=error",
                     "--output-junit",str(junit)],success=False)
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
        files=["CMakeLists.txt","cmake/VirtuaSaturnConfig.cmake.in","src/core.c","src/scsp.c",
               "src/scsp.h","src/headless.c",
               "include/virtuasaturn/core.h","scripts/check.sh","scripts/check.py",
               "scripts/build_sh2_tracer.py","scripts/sh2_admission.py","scripts/sh2_audio_admission.py",
               "scripts/sh2_audio_game_admission.py",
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
                    "src/host/macos/main.m","tests/appkit_background_smoke.m","tests/appkit_host_runner.py"]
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
    report["costs"]=dict(total_wall_seconds=report["elapsed_seconds"],
        top_level_stages_seconds={k:v["elapsed_seconds"] for k,v in report["stages"].items()},
        validation_seconds=report.get("validation_seconds",0),
        nested_installed=report.get("installed",{}).get("costs",{}),
        ctest_seconds=sum(t["elapsed_seconds"] for t in report["tests"]),
        counts=dict(configures=int("configure" in report["stages"]),core_builds=int("build" in report["stages"]),
            ctest_invocations=int("ctest" in report["stages"]),tests=len(report["tests"])),
        nesting="installed and test durations are nested under ctest; do not add them to top-level wall time")
    (build/"check-evidence.json").write_text(json.dumps(report,indent=2)+"\n")
    print("VirtuaSaturn "+mode+": "+report["status"]+"; evidence build/"+mode+"/check-evidence.json")
    for name,stage in report["stages"].items():
        print(name+": "+str(stage["return_code"])+" ("+str(stage["elapsed_seconds"])+"s)")
    if report["status"]!="pass":
        print("failure: "+report["failure"],file=sys.stderr)
    return 0 if report["status"]=="pass" else 1

if __name__=="__main__":
    sys.exit(main())
