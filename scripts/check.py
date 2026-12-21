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
from installed_consumer import decode, validate_evidence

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
REQUIRED.update({"sanitizer_halt_contract","appkit_audio_runner_self_test"})
REQUIRED.update({"profile6_contract","cpu_classification_sweep","sh2_decode_oracle","sh2_kernel_incomplete_control",
          "sh2_kernel_oracle","sh2_noncontrol_contract","profile6_runner_contract","profile6_guest_proof",
          "scu_raster_contract","profile6_interrupt_guest","profile6_mutant_contract",
          "tile_profile_cram_contract","tile_plane_contract","original_tile_game_contract",
          "tile_oracle_self_check","tile_mutant_contract","sprite_profile_contract",
          "command_profile_contract",
          "indexed_mutant_contract",
          "original_indexed_game_contract","indexed_oracle_self_check",
          "original_command_game_contract","command_oracle_self_check",
          "command_mutant_contract",
          "determinism_replay","core_determinism_lint","fault_history_contract",
          "launch_guard_self_test","process_brakes_contract","headless_frame_artifact",
          "address_error_guest_proof","address_error_oracle_self_check",
          "address_error_mutant_contract"})
REQUIRED.update({"original_nbg1_game_contract","nbg1_oracle_self_check","nbg1_mutant_contract"})
APPKIT_TESTS=frozenset(("appkit_background_smoke","appkit_audio_smoke"))
if platform.system()=="Darwin":
    REQUIRED.update(APPKIT_TESTS)
# Native (canonical-only) tests: anything that starts or depends on a native app, the installed route or a
# native observation. Literal, never derived from REQUIRED (D-06).
NATIVE={"installed_consumer","installed_copy_contract","installed_graphics_contract",
        "installed_audio_contract","original_game_contract"}
if platform.system()=="Darwin":
    NATIVE.update(APPKIT_TESTS)
# Headless selection (D-06): a literal set, disjoint from NATIVE and together with it equal to REQUIRED.
HEADLESS={"headless_interaction_record","lifecycle_headless","headless_diagnostic_record",
    "lifecycle_contract","profile_contract","output_capabilities","execution_contract",
    "execution_overflow","shared_machine_contract","media_contract","persistence_contract",
    "direct_load_contract","direct_load_assembled","sh2_tracer_fixture_contract",
    "headless_tracer_record","vdp2_frame_contract","smpc_contract","vdp1_diagnostic_baseline",
    "vdp1_diagnostic_drawing","vdp1_diagnostic_contract","graphics_profile_contract",
    "graphics_work_overflow","graphics_legacy_game","original_graphics_game_contract",
    "installed_graphics_public","qualification_evidence_contract","audio_profile_contract",
    "audio_access_contract","audio_fault_contract","audio_slot_contract",
    "original_audio_game_contract","audio_oracle_self_check","host_audio_sink_contract",
    "sanitizer_halt_contract","appkit_audio_runner_self_test","profile6_contract",
    "cpu_classification_sweep","sh2_decode_oracle","sh2_kernel_incomplete_control","sh2_kernel_oracle",
    "sh2_noncontrol_contract","profile6_runner_contract","profile6_guest_proof","scu_raster_contract",
    "profile6_interrupt_guest","profile6_mutant_contract","tile_profile_cram_contract",
    "tile_plane_contract","original_tile_game_contract","tile_oracle_self_check",
    "tile_mutant_contract","sprite_profile_contract","original_indexed_game_contract",
    "command_profile_contract",
    "indexed_mutant_contract",
    "indexed_oracle_self_check",
    "original_command_game_contract","command_oracle_self_check",
    "command_mutant_contract",
    "determinism_replay",
    "core_determinism_lint","fault_history_contract","launch_guard_self_test",
    "process_brakes_contract","headless_frame_artifact",
    "address_error_guest_proof","address_error_oracle_self_check",
    "address_error_mutant_contract",
    "original_nbg1_game_contract","nbg1_oracle_self_check","nbg1_mutant_contract"}
# Overall bounds in seconds. The canonical bound is unchanged; the headless bound is new and sits under
# the 600 s GSD gate (D-18). Per-test CTest timeouts are unchanged.
CANONICAL_DEADLINE=58
HEADLESS_DEADLINE=300
# D-15/WR-01: a literal set, derived from nothing. A built native executable is also any extensionless appkit_ name.
NATIVE_COMMAND_NAMES=frozenset(("virtuasaturn-appkit","appkit_background_smoke","appkit_audio_smoke","appkit_host_runner.py"))
# CTest parallel level, the measured `ctest_parallel` in
# .planning/phases/18-installed-and-host-playback-qualification/evidence/headless-parallel.json
# (RESOURCE_LOCK groups keep build-tree walkers, the SH-2 tracer fixture and AppKit processes apart).
CTEST_PARALLEL=4
# The filtered `ctest --show-only=json-v1` selection listing is a trusted, bounded artifact whose
# raw size grows with the test count. It gets the same dedicated 128 KiB collector cap as the
# qualification-evidence registry listing (Phase 30-02); the shared STREAM_LIMIT default is unchanged.
LISTING_STREAM_LIMIT=128*1024

# Sanitizer option variables of the inherited environment: any of them can silence or soften a report, so
# no child may see them (D-09). The control runner proves a halting build still halts.
SANITIZER_OPTION_VARIABLES=("ASAN_OPTIONS","UBSAN_OPTIONS","LSAN_OPTIONS")

def scrub_sanitizer_environment(environment):
    """Remove exactly the sanitizer option variables from a mapping in place; returns the names removed."""
    removed=[name for name in SANITIZER_OPTION_VARIABLES if name in environment]
    for name in removed:
        del environment[name]
    return removed

def stage_failure_code(name,process):
    """Failure code of a collected stage, or None. A sanitizer report is classified before the generic
    collection failure, so a report is never reported as a mere collector fault."""
    if process["error"]=="sanitizer_report":
        return name+"_sanitizer_report"
    if not process["reaped"] or process["timed_out"] or process["error"]:
        return name+"_collection"
    return None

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

def cost_record(report,parallel,cpu_count,load_before,load_after,headless):
    """Stage costs. Under ctest -j tests overlap, so the ctest stage's own wall is the cost and the
    per-test sum is reported separately; it may exceed the wall. ctest_parallel_rule names the applied
    level: load_serial when a headless run serialized under unknown or above-CPU load, else fixed."""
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
        ctest_parallel_rule=("load_serial" if headless and
            (load_before is None or load_before[0]>cpu_count) else "fixed"),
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

def _fail(ok,code):
    if not ok:
        raise ValueError(code)

def select_mode(system,headless,native,sanitize):
    """Run mode from the flags. A bare macOS command refuses (D-05); elsewhere it stays canonical."""
    _fail(not (headless and native),"mode_flags_conflict")
    if headless:
        return "headless-sanitize" if sanitize else "headless"
    if native or system!="Darwin":
        return "sanitize" if sanitize else "native"
    raise ValueError("native_flag_required")

def parallel_level(headless,load,cpu_count):
    """Serial when headless and the 1-minute load is unknown or above the CPU count (D-08)."""
    if headless and (load is None or load[0]>cpu_count):
        return 1
    return min(CTEST_PARALLEL,cpu_count)

def native_load_refused(system,load,cpu_count):
    """The macOS --native mode refuses to configure under a known load above the CPU count (D-08)."""
    return system=="Darwin" and load is not None and load[0]>cpu_count

def sanitize_load_refused(headless,sanitize,load,cpu_count):
    """The headless sanitize selection refuses under a known load above the CPU count.

    The sanitized selection compiles and runs the whole suite with ASan/UBSan, so under sustained
    external load its wall clock can exceed the unchanged 300 s headless deadline for reasons
    unrelated to the code (observed twice at load ~28 and ~42 while the plain headless gate passed).
    Refusing here keeps a load-driven run from reading as a code regression, without raising a bound.
    """
    return headless and sanitize and load is not None and load[0]>cpu_count

def check_selection_sets(required,headless,native):
    """The two sets never merge silently: nonempty headless, disjoint, together exactly the required set."""
    headless=list(headless);native=list(native);required=set(required)
    _fail(headless,"selection_empty")
    _fail(len(headless)==len(set(headless)) and len(native)==len(set(native)) and
          not set(headless)&set(native),"selection_overlap")
    _fail(set(headless)|set(native)==required,"selection_incomplete")

def parse_listing(data):
    """Test names from `ctest -N` output; the Total Tests line must exist once and equal the count."""
    try:
        text=data.decode("ascii") if isinstance(data,(bytes,bytearray)) else str(data)
    except UnicodeDecodeError:
        raise ValueError("registry_listing") from None
    names=[];totals=[]
    for line in text.splitlines():
        match=re.fullmatch(r"\s*Test\s+#[0-9]+:\s+(\S+)\s*",line)
        if match:
            names.append(match.group(1))
        total=re.fullmatch(r"Total Tests: ([0-9]+)\s*",line)
        if total:
            totals.append(int(total.group(1)))
    _fail(len(totals)==1 and totals[0]==len(names),"registry_listing")
    return names

def check_registry(names,expected):
    """Unfiltered registry names equal the expected set, with no duplicate; order never matters."""
    names=list(names)
    _fail(names,"selection_empty")
    _fail(len(names)==len(set(names)),"registry_duplicate")
    _fail(not set(names)-set(expected),"registry_unclassified")
    _fail(not set(expected)-set(names),"registry_missing")

def headless_ctest_argv(ctest,build,names=None):
    """One -R argument from the sorted HEADLESS names; listing and running share it (D-06)."""
    names=sorted(HEADLESS if names is None else names)
    return [ctest,"--test-dir",str(build),"-R","^("+"|".join(names)+")$","--fixture-exclude-any",".*"]

def headless_run_argv(ctest,build,load,cpu_count,junit,run_id=None):
    argv=headless_ctest_argv(ctest,build)+["-j",str(parallel_level(True,load,cpu_count)),
        "--output-on-failure","--no-tests=error","--output-junit",str(junit)]
    if run_id is not None:
        # The canonical mode exports VS_CHECK_RUN_ID the same way; the headless children
        # record the opaque invocation without a shell.
        argv=["cmake","-E","env","VS_CHECK_RUN_ID="+run_id]+argv
    return argv

def check_headless_selection(registry,headless=None):
    """The filtered `ctest --show-only=json-v1` registry holds exactly the HEADLESS tests, with no fixture
    property and no command that could start a native target."""
    headless=HEADLESS if headless is None else headless
    _fail(isinstance(registry,dict) and registry.get("kind")=="ctestInfo" and
          isinstance(registry.get("tests"),list),"selection_kind")
    tests=registry["tests"]
    _fail(tests,"selection_empty")
    names=[t.get("name") if isinstance(t,dict) else None for t in tests]
    _fail(all(isinstance(n,str) for n in names) and len(names)==len(set(names)) and
          set(names)==set(headless) and len(names)==len(set(headless)),"selection_mismatch")
    for test in tests:
        properties=test.get("properties",[])
        _fail(isinstance(properties,list) and all(isinstance(p,dict) for p in properties),"selection_mismatch")
        _fail(not any(str(p.get("name","")).startswith("FIXTURES_") for p in properties),"selection_fixture")
        command=test.get("command")
        _fail(isinstance(command,list) and command and all(isinstance(a,str) for a in command),"selection_command")
        bases=[os.path.basename(a) for a in command]
        _fail(not any(b in NATIVE_COMMAND_NAMES or (b.startswith("appkit_") and "." not in b) for b in bases),
              "selection_command")
        _fail("--native" not in command,"selection_command")
        if "installed_consumer.py" in bases:
            _fail("--graphics-public-only" in command or "--no-native" in command,"selection_command")
        if "appkit_audio_runner.py" in bases:
            _fail("--self-test" in command,"selection_command")

def require_canonical(record):
    """A record qualifies as canonical only from a native or sanitize run, with nothing recorded as not run."""
    _fail(isinstance(record,dict) and record.get("mode") in ("native","sanitize") and
          "not_run" not in record and record.get("canonical") is not False,"noncanonical_evidence")

def appkit_configure_arguments(system,mode):
    """AppKit and native-test configure switches: off for headless, on for the macOS canonical modes (D-20)."""
    _fail(mode in ("headless","headless-sanitize","native","sanitize"),"mode_unknown")
    if mode.startswith("headless"):
        return ["-DVS_ENABLE_APPKIT=OFF","-DVS_ENABLE_NATIVE_TESTS=OFF"]
    if system=="Darwin":
        # Canonical macOS qualification always observes the real native host,
        # including when a prior raw CMake build cached the C-only option.
        return ["-DVS_ENABLE_APPKIT=ON","-DVS_ENABLE_NATIVE_TESTS=ON"]
    return []

def fixture_identities(build,mode):
    """Hashes of the built fixture products shared by every mode."""
    result={}
    result["graphics_fixture_identities"]={name:{product:dict(bytes=(build/"fixtures"/name/product).stat().st_size,
        sha256=sha(build/"fixtures"/name/product)) for product in ("program.bin","program.elf","build-evidence.json")}
        for name in ("vdp1-diagnostic","original-four-cell-graphics")}
    audio_game=build/"fixtures"/"audio-four-cell-game"
    result["audio_fixture_identities"]={product:dict(bytes=(audio_game/product).stat().st_size,
        sha256=sha(audio_game/product)) for product in ("program.bin","program.elf","build-evidence.json")}
    generated=("program.bin","program.elf","program.map","program.lst","build-evidence.json")
    for key,fixture in (("tracer_fixture_identities","sh2-tracer"),("vdp2_frame_fixture_identities","vdp2-frame"),
                        ("original_game_fixture_identities","original-game")):
        directory=build/"fixtures"/fixture
        result[key]={name:dict(path=f"build/{mode}/fixtures/{fixture}/{name}",
            byte_length=(directory/name).stat().st_size,sha256=sha(directory/name)) for name in generated}
    return result

def main():
    parser=argparse.ArgumentParser(allow_abbrev=False)
    modes=parser.add_mutually_exclusive_group()
    modes.add_argument("--headless",action="store_true")
    modes.add_argument("--native",action="store_true")
    parser.add_argument("--sanitize",action="store_true")
    args=parser.parse_args()
    system=platform.system()
    cpu_count=os.cpu_count() or 1
    try:
        mode=select_mode(system,args.headless,args.native,args.sanitize)
    except ValueError as error:
        # Refusal precedes every directory, record and child process (D-05, T-19-01).
        print(str(error)+": pass --headless (no native tests) or --native (full check; needs current native authority)",
              file=sys.stderr)
        return 2
    if args.native and native_load_refused(system,load_average(),cpu_count):
        print("native_load_refused: the 1-minute load average exceeds the CPU count; run --headless or retry when idle",
              file=sys.stderr)
        return 2
    if sanitize_load_refused(args.headless,args.sanitize,load_average(),cpu_count):
        print("sanitize_load_refused: the 1-minute load average exceeds the CPU count; rerun when idle "
              "(the 300 s bound is unchanged)",
              file=sys.stderr)
        return 2
    # No child inherits a sanitizer option variable, in any mode (D-09, T-19-13). After mode selection and the
    # refusals above, before the first directory or child.
    scrubbed=scrub_sanitizer_environment(os.environ)
    headless=mode.startswith("headless")
    deadline=HEADLESS_DEADLINE if headless else CANONICAL_DEADLINE
    evidence_name="headless-evidence.json" if headless else "check-evidence.json"
    build=ROOT/"build"/mode
    build.mkdir(parents=True,exist_ok=True)
    junit=build/("headless-ctest.xml" if headless else "check-ctest.xml")
    if headless:
        # No stale headless record or report may count as this invocation.
        (build/evidence_name).unlink(missing_ok=True)
        junit.unlink(missing_ok=True)
    selected=HEADLESS if headless else REQUIRED
    parallel=parallel_level(headless,None,cpu_count) if headless else min(CTEST_PARALLEL,cpu_count)
    load_before=load_after=None
    start=time.monotonic()
    report=dict(schema_version=2,mode=mode,status="fail",stages={},tests=[],
                host=dict(system=platform.system(),release=platform.release(),architecture=platform.machine()),
                tools=dict(python=platform.python_version()),identities={},scrubbed_environment=scrubbed)
    if headless:
        report.update(canonical=False,not_run=sorted(NATIVE))
    def require(ok,code):
        if not ok:
            raise ValueError(code)
    def run(name,argv,success=True,limit=None):
        remaining=deadline-(time.monotonic()-start)
        require(remaining>0,"overall_deadline")
        then=time.monotonic()
        p=collect(argv,deadline=remaining,**({} if limit is None else {"limit":limit}))
        stage=dict(return_code=p["return_code"],timed_out=p["timed_out"],error=p["error"],
                   reaped=p["reaped"],elapsed_seconds=round(time.monotonic()-then,6))
        for s in ("stdout","stderr"):
            stage[s]=dict(excerpt=excerpt(p[s]),bytes=len(p[s]),
                          sha256=hashlib.sha256(p[s]).hexdigest(),truncated=p[s+"_truncated"])
        report["stages"][name]=stage
        failure=stage_failure_code(name,p)
        require(failure is None,failure)
        if success:
            require(p["return_code"]==0,name+"_failed")
        return p
    try:
        check_selection_sets(REQUIRED,HEADLESS,NATIVE)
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
                   "-DBUILD_TESTING=ON","-DVS_ENABLE_SANITIZERS="+("ON" if mode.endswith("sanitize") else "OFF"),
                   "-DPython3_EXECUTABLE="+sys.executable]
        configure+=appkit_configure_arguments(system,mode)
        run("configure",configure)
        cache_text=cache.read_text()
        generator=re.search(r"^CMAKE_GENERATOR:INTERNAL=(.+)$",cache_text,re.MULTILINE)
        require(generator is not None and generator.group(1)=="Unix Makefiles","generator_identity")
        if headless:
            require(re.search(r"^VS_ENABLE_APPKIT:BOOL=OFF$",cache_text,re.MULTILINE) is not None,"headless_appkit_cache")
            require(re.search(r"^VS_ENABLE_NATIVE_TESTS:BOOL=OFF$",cache_text,re.MULTILINE) is not None,"headless_native_tests_cache")
        report["generator"]=generator.group(1)
        compiler_files=list((build/"CMakeFiles").glob("*/CMakeCCompiler.cmake"))
        require(len(compiler_files)==1,"compiler_metadata")
        metadata=compiler_files[0].read_text()
        for field,label in (("CMAKE_C_COMPILER_ID","compiler"),("CMAKE_C_COMPILER_VERSION","compiler_version")):
            match=re.search(r'set\('+field+r' "([A-Za-z0-9_.+-]+)"\)',metadata)
            require(match is not None,"compiler_identity")
            report["tools"][label]=match.group(1)
        run("build",["cmake","--build",str(build)])
        junit.unlink(missing_ok=True) # No stale report may count as this invocation.
        invocation=uuid.uuid4().hex
        report["invocation_id"]=invocation
        # One bounded identity call: the gate record names the exact source commit
        # and whether tracked source differed from it at build time. Resolve from
        # ROOT so invoking the script from elsewhere still records the repository.
        commit=collect(["git","-C",str(ROOT),"rev-parse","HEAD"],deadline=5)
        require(commit["reaped"] and not commit["timed_out"] and not commit["error"] and
                commit["return_code"]==0,"commit_sha")
        report["commit_sha"]=commit["stdout"].decode("ascii").strip()
        dirty=collect(["git","-C",str(ROOT),"status","--porcelain","--untracked-files=no"],deadline=5)
        require(dirty["reaped"] and not dirty["timed_out"] and not dirty["error"] and
                dirty["return_code"]==0,"source_status")
        status_bytes=dirty["stdout"]
        report["source_dirty"]=bool(status_bytes.strip())
        report["source_status_sha256"]=hashlib.sha256(status_bytes).hexdigest()
        if headless:
            # The registry must hold exactly the classified tests, and the one -R argument that lists
            # the selection is the one that runs it (D-06).
            listing=run("registry",["ctest","--test-dir",str(build),"-N"])
            require(not listing["stdout_truncated"],"registry_listing")
            check_registry(parse_listing(listing["stdout"]),REQUIRED-APPKIT_TESTS)
            chosen=run("selection",headless_ctest_argv("ctest",build)+["--show-only=json-v1"],
                       limit=LISTING_STREAM_LIMIT)
            require(not chosen["stdout_truncated"],"selection_listing")
            check_headless_selection(decode(chosen["stdout"]),HEADLESS)
            load_before=load_average()
            parallel=parallel_level(True,load_before,cpu_count)
            try:
                result=run("ctest",headless_run_argv("ctest",build,load_before,cpu_count,junit,
                    run_id=invocation),success=False)
            finally:
                load_after=load_average()
        else:
            (build/"installed-consumer.json").unlink(missing_ok=True)
            (build/"installed-run.json").unlink(missing_ok=True)
            (build/"original-game-evidence.json").unlink(missing_ok=True)
            (build/"appkit-evidence.json").unlink(missing_ok=True)
            (build/"appkit-audio"/"appkit-audio-evidence.json").unlink(missing_ok=True)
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
        report["tests"]=[dict(name=t.get("name") if t.get("name") in selected else "unexpected_test",
                              status=t.get("status") if t.get("status") in ("run","notrun","disabled") else "unknown",
                              elapsed_seconds=float(t.get("time","0")),
                              failed=t.find("failure") is not None,
                              skipped=t.find("skipped") is not None) for t in tests]
        validate_required_tests(tests,selected)
        require(result["return_code"]==0,"ctest_failed")
        if not headless:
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
            report["audio_public"]=installed["audio_public"]
        report.update(fixture_identities(build,mode))
        tracer=build/"fixtures"/"sh2-tracer"
        vdp2=build/"fixtures"/"vdp2-frame"
        game=build/"fixtures"/"original-game"
        if not headless:
            game_record=json.loads(bounded_read(build/"original-game-evidence.json",512*1024))
            require(game_record["status"]=="pass","original_game_evidence")
            report["original_game"]=dict(artifact="original-game-evidence.json",
                sha256=sha(build/"original-game-evidence.json"),elapsed_seconds=game_record["elapsed_seconds"],
                identities=game_record["identities"])
            if system=="Darwin":
                native_record=json.loads(bounded_read(build/"appkit-evidence.json",512*1024))
                require(native_record["status"]=="pass","appkit_evidence")
                report["appkit_background"]=dict(artifact="appkit-evidence.json",sha256=sha(build/"appkit-evidence.json"),
                    elapsed_seconds=native_record["elapsed_seconds"],identities=native_record["identities"])
                audio_path=build/"appkit-audio"/"appkit-audio-evidence.json"
                audio_record=json.loads(bounded_read(audio_path,512*1024))
                require(audio_record["status"]=="pass","appkit_audio_evidence")
                require(audio_record["invocation"]==invocation,"appkit_audio_invocation")
                report["appkit_audio"]=appkit_audio_summary(audio_record,sha(audio_path))
        files=["CMakeLists.txt","cmake/VirtuaSaturnConfig.cmake.in","src/core.c","src/onchip.c",
               "src/onchip.h","src/scsp.c",
               "src/scsp.h","src/vdp2.c","src/vdp2.h","src/sh2.c","src/sh2.h","src/sh2_decode.c","src/sh2_decode.h",
               "src/scu.c","src/scu.h","src/headless.c",
               "src/smpc.c","src/smpc.h","src/cd.c","src/cd.h",
               "include/virtuasaturn/core.h","scripts/check.sh","scripts/check.py",
               "scripts/build_sh2_tracer.py","scripts/sh2_admission.py","scripts/sh2_audio_admission.py",
               "scripts/sh2_audio_game_admission.py","scripts/sh2_vdp1_admission.py",
               "src/host/macos/audio_sink.h","tests/audio_reference.h","tests/installed/audio_consumer.c",
               "tests/installed/CMakeLists.txt","tests/installed/consumer.c",
               "tests/installed_consumer.py","tests/installed/graphics_consumer.c","tests/qualification_evidence_contract.py",
               "tests/installed_copy_contract.py","tests/interaction_record.py","tests/bounded_process.py","tests/headless_record.py",
               "tests/tracer_record.py","tests/vdp2_frame_contract_runner.py",
               "tests/audio_profile_contract_runner.py","tests/audio_slot_contract_runner.py",
               "tests/original_audio_game_runner.py","tests/audio_oracle_self_check.py",
               "tests/original_tile_game_runner.py","tests/tile_oracle_self_check.py",
               "tests/original_game_record.py",
               "src/host/macos/appkit_host.h","src/host/macos/appkit_host.m",
               "src/host/macos/main.m","tests/appkit_background_smoke.m","tests/appkit_host_runner.py",
               "tests/appkit_audio_smoke.m","tests/appkit_audio_runner.py","tests/sanitizer_halt_contract.py",
               "scripts/build_sh2_kernels.py","scripts/capture_cpu_baseline.py","tests/launch_guard_scan.py",
               "tests/sh2_decode_oracle.py","tests/sh2_decode_forms.py","tests/cpu_classification_contract.py",
               "tests/illegal_slot_mutation_contract.py","tests/profile6_mutant_contract.py",
               "tests/tile_mutant_contract.py",
               "tests/indexed_mutant_contract.py",
               "tests/original_indexed_game_runner.py","tests/indexed_oracle_self_check.py",
               "tests/original_command_game_runner.py","tests/command_oracle_self_check.py",
               "tests/command_mutant_contract.py",
               "tests/original_address_error_runner.py","tests/address_error_oracle_self_check.py",
               "tests/address_error_mutant_contract.py","tests/headless_frame_record.py",
               "tests/kernels/profile6_interrupt.c",
               "tests/kernel_runner.c","tests/profile6_contract.c","tests/profile6_runner_contract.py",
               "src/sh2_run.c","tests/cpu_classify_sweep.c",
               "tests/sh2_decode_dump.c","tests/fixtures/cpu-baseline/classification.json",
               "tests/fixtures/cpu-baseline/qual01-baseline.json",
               "tests/kernels/README.md","tests/kernels/arith_logic.c","tests/kernels/call_chain.c",
               "tests/kernels/compare_test.c","tests/kernels/crt0.S","tests/kernels/dense_switch.c",
               "tests/kernels/expected-vectors.json","tests/kernels/host_main.c","tests/kernels/kernel.h",
               "tests/kernels/multiply_divide.c","tests/kernels/narrow_memory.c",
               "tests/kernels/noncontrol_results.c","tests/kernels/probe/ub_probe.c",
               "tests/kernels/provenance.json","tests/kernels/shifts_rotates.c","docs/tile-profile.md",
               "docs/address-error-contract.md","docs/nbg1-profile.md",
               "docs/vdp1-breadth-profile.md"]
        files+=sorted(str(p.relative_to(ROOT)) for p in (ROOT/"tests").glob("*.c"))
        files+=sorted(str(p.relative_to(ROOT)) for p in (ROOT/"tests/fixtures").glob("*/*") if p.is_file())
        report["identities"]={name:sha(ROOT/name) for name in files}
        require("tests/sh2_noncontrol_contract.c" in report["identities"],"noncontrol_source_identity")
        require("tests/fixtures/sh2-noncontrol/vectors.h" in report["identities"],
                "noncontrol_vectors_identity")
        require("tests/kernels/noncontrol_results.c" in report["identities"],
                "kernel_source_identity")
        require("src/smpc.c" in report["identities"],"device_model_source_identity")
        require("src/smpc.h" in report["identities"],"device_model_source_identity")
        require("src/cd.c" in report["identities"],"device_model_source_identity")
        require("src/cd.h" in report["identities"],"device_model_source_identity")
        require("src/scu.c" in report["identities"],"device_model_source_identity")
        require("src/scu.h" in report["identities"],"device_model_source_identity")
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
        proof_report=build/"profile6-proof/profile6-proof.json"
        if headless:
            require(proof_report.is_file(),"profile6_proof_report_missing")
        if proof_report.is_file():
            report["artifacts"]["profile6_proof_report"]=sha(proof_report)
        coverage=build/"sh2-kernel-oracle/oracle-coverage.json"
        if headless:
            require(coverage.is_file(),"oracle_coverage_report_missing")
        if coverage.is_file():
            report["artifacts"]["oracle_coverage_report"]=sha(coverage)
        interrupt_report=build/"profile6-interrupt/profile6-interrupt.json"
        if headless:
            require(interrupt_report.is_file(),"profile6_interrupt_report_missing")
        if interrupt_report.is_file():
            report["artifacts"]["profile6_interrupt_report"]=sha(interrupt_report)
        require(time.monotonic()-start<=deadline,"overall_deadline")
        if not headless:
            require_canonical(report)
        report["status"]="pass"
    except Exception as error:
        report["failure"]=str(error) if type(error) is ValueError and str(error).replace("_","").isalnum() else "check_exception"
    report["elapsed_seconds"]=round(time.monotonic()-start,6)
    report["costs"]=cost_record(report,parallel,cpu_count,load_before,load_after,headless)
    (build/evidence_name).write_text(json.dumps(report,indent=2)+"\n")
    summary="VirtuaSaturn "+mode+": "+report["status"]
    if headless:
        print(summary+"; non-canonical record build/"+mode+"/"+evidence_name+"; not run: "+", ".join(report["not_run"]))
    else:
        print(summary+"; evidence build/"+mode+"/"+evidence_name)
    for name,stage in report["stages"].items():
        print(name+": "+str(stage["return_code"])+" ("+str(stage["elapsed_seconds"])+"s)")
    if report["status"]!="pass":
        print("failure: "+report["failure"],file=sys.stderr)
    return 0 if report["status"]=="pass" else 1

if __name__=="__main__":
    sys.exit(main())
