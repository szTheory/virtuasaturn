#!/usr/bin/env python3
"""Install once, relocate, and exercise a copied public-only C project."""
import argparse
import hashlib
import json
import os
import re
import shlex
import stat
from pathlib import Path
import shutil
import sys
import tempfile
import time
import uuid

sys.dont_write_bytecode = True
from interaction_record import bounded_read, collect, excerpt

ROOT = Path(__file__).resolve().parents[1]
FILE_CAP = 65536
TOTAL_CAP = 196608
PACKAGE_METADATA = {"package_config", "package_targets", "package_targets_configuration"}
COPY_MANIFEST = {
    "tests/installed/CMakeLists.txt": "CMakeLists.txt",
    "tests/installed/consumer.c": "consumer.c",
    **{name: name for name in (
        "tests/original_game_contract.c", "tests/original_game_record.py",
        "tests/interaction_record.py", "tests/appkit_host_integration.m",
        "tests/appkit_host_runner.py", "src/host/macos/appkit_host.h",
        "src/host/macos/appkit_host.m", "src/host/macos/main.m",
        "tests/fixtures/original-game/manifest.json")},
    "original_image": "resources/original-game.bin",
    "video_image": "resources/vdp2-frame.bin",
}


def require(ok, code):
    if not ok:
        raise ValueError(code)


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
    names = [name for name in COPY_MANIFEST if name not in ("original_image","video_image")]
    names += ["CMakeLists.txt", "cmake/VirtuaSaturnConfig.cmake.in",
              "tests/installed_consumer.py", "tests/installed_copy_contract.py",
              "scripts/check.py", "include/virtuasaturn/core.h", "src/core.c"]
    result = {name:sha(ROOT/name) for name in names}
    result.update({"build/"+name:sha(build/name) for name in (
        "fixtures/original-game/program.bin", "fixtures/vdp2-frame/program.bin", "libvirtuasaturn.a")})
    return result


def validate_evidence(build, mode, component, owner=None, invocation=None):
    """Only this CTest parent's fresh setup and unchanged artifacts can pass."""
    owner = os.getppid() if owner is None else owner
    marker = json.loads(bounded_read(build/"installed-run.json",4096))
    report = json.loads(bounded_read(build/"installed-consumer.json",128*1024))
    require(marker["owner_pid"] == owner and report["owner_pid"] == owner and
            marker["run_id"] == report["run_id"] and marker["mode"] == report["mode"] == mode and
            report["status"] == "pass", "evidence_invocation")
    if invocation is not None:
        require(marker["invocation_id"] == report["invocation_id"] == invocation,"evidence_invocation")
    require(report["sources"] == source_identities(build), "evidence_sources")
    require(set(report["copied_inputs"]) == set(COPY_MANIFEST.values()),"evidence_copy_closure")
    for origin, destination in COPY_MANIFEST.items():
        source={"original_image":"build/fixtures/original-game/program.bin",
                "video_image":"build/fixtures/vdp2-frame/program.bin"}.get(origin,origin)
        identity=report["copied_inputs"][destination]
        require(identity["sha256"] == report["sources"][source] and
                0 <= identity["bytes"] <= FILE_CAP,"evidence_copy_identity")
    require(sum(i["bytes"] for i in report["copied_inputs"].values()) <= TOTAL_CAP,"evidence_copy_bounds")
    contract = report["build_contract"]
    require(contract["consumer_configuration"] == "Release" and contract["ndebug"] is True and
            contract["consumer_instrumented"] == contract["core_instrumented"] == (mode=="sanitize"),
            "evidence_instrumentation")
    expected_targets = {"installed-consumer","original_game_contract"}
    if sys.platform == "darwin":
        expected_targets.update(("virtuasaturn-appkit","appkit_host_integration"))
    require(set(contract["executable_targets"]) == expected_targets, "evidence_targets")
    require(set(report["artifacts"]) == expected_targets | {"archive","header"} | PACKAGE_METADATA,
            "evidence_artifacts")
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
        components["appkit"] = "appkit-evidence.json"
    require(component in components or component == "all", "evidence_component")
    for name, artifact in components.items():
        reference = report[name]
        require(reference["artifact"] == artifact and reference["run_id"] == marker["run_id"] and
                reference["mode"] == mode, "evidence_reference")
        data = bounded_read(build/artifact,512*1024)
        require(hashlib.sha256(data).hexdigest() == reference["sha256"], "evidence_report_digest")
        observation = json.loads(data)
        require(observation["status"] == "pass" and observation["component"] ==
                ("original-game-evidence" if name == "original_game" else "appkit-evidence"),
                "evidence_observation")
        require(observation["identities"] == reference["identities"] and
                observation["identities"]["runner_sha256"] == report["identities"][
                    "original_game_contract" if name == "original_game" else "appkit_host_integration"] and
                observation["identities"]["image_sha256"] == report["copied_inputs"]["resources/original-game.bin"]["sha256"] and
                observation["identities"]["manifest_sha256"] == report["copied_inputs"]["tests/fixtures/original-game/manifest.json"]["sha256"],
                "evidence_observation_identity")
        if name == "original_game":
            require(len(observation["runs"]) == 1 and observation["runs"][0]["classification"] == "pass" and
                    observation["runs"][0]["record"]["completed_checkpoints"] == 49,
                    "evidence_public_pass")
        else:
            require(observation["identities"]["app_sha256"] == report["identities"]["virtuasaturn-appkit"] and
                    observation["runs"]["success"]["classification"] == "pass" and
                    observation["runs"]["success"]["record"]["actual_window_responder_capture"] == 1,
                    "evidence_native_pass")
            expected = {f"{state}-{variant}.png" for state in ("play","win","large","fault") for variant in (0,1)}
            require(set(observation["captures"]) == expected, "evidence_capture_set")
            for capture, identity in observation["captures"].items():
                data = read_regular(build/"appkit-captures"/capture,2*1024*1024)
                require(len(data) == identity["bytes"] and hashlib.sha256(data).hexdigest() == identity["sha256"],
                        "evidence_capture_digest")
        require(all(item["classification"] == item["expected"] and item["reaped"] or
                    item["classification"] in ("harness_failure","cleanup_failure") and
                    item["classification"] == item["expected"]
                    for item in observation["controls"].values()), "evidence_controls")
    return report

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

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--build-dir",type=Path,required=True)
    parser.add_argument("--consumer-source",type=Path)
    parser.add_argument("--fixture",type=Path)
    parser.add_argument("--original-image",type=Path)
    parser.add_argument("--original-manifest",type=Path)
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--validate",choices=("original_game","appkit","all"))
    args=parser.parse_args()
    build=args.build_dir.resolve()
    mode="sanitize" if args.sanitize else "native"
    if args.validate:
        try:
            validate_evidence(build,mode,args.validate)
            print("installed "+args.validate+": pass")
            return 0
        except Exception:
            print("installed evidence validation: fail")
            return 1
    start=time.monotonic()
    report=dict(schema_version=1, mode=mode, run_id=uuid.uuid4().hex,owner_pid=os.getppid(),
                invocation_id=os.environ.get("VS_CHECK_RUN_ID"),
                status="fail", stages={}, identities={}, isolation={})
    for name in ("installed-consumer.json","original-game-evidence.json","appkit-evidence.json"):
        (build/name).unlink(missing_ok=True)
    (build/"installed-run.json").write_text(json.dumps({k:report[k] for k in ("mode","run_id","owner_pid","invocation_id")}))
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
        with tempfile.TemporaryDirectory(prefix="vs-installed-") as tmp:
            home=Path(tmp).resolve()
            require(not within(home,ROOT) and not within(home,build),"temporary_root")
            old=home/"old-prefix"; prefix=home/"relocated-prefix"
            source=home/"consumer-src"; target=home/"consumer-build"
            source.mkdir()
            origins={name:ROOT/name for name in COPY_MANIFEST}
            origins.update(original_image=args.original_image, video_image=args.fixture)
            origins["tests/installed/consumer.c"]=args.consumer_source/"consumer.c"
            origins["tests/installed/CMakeLists.txt"]=args.consumer_source/"CMakeLists.txt"
            origins["tests/fixtures/original-game/manifest.json"]=args.original_manifest
            report["copied_inputs"]=admit_copy(
                [(dest,origins[name]) for name,dest in COPY_MANIFEST.items()],source)
            report["copy_bounds"]=dict(per_file=FILE_CAP, aggregate=TOTAL_CAP,
                                       actual=sum(i["bytes"] for i in report["copied_inputs"].values()))
            fixture=source/"resources/vdp2-frame.bin"
            fixture_bytes=read_regular(fixture)
            require(len(fixture_bytes)==308 and hashlib.sha256(fixture_bytes).hexdigest()==
                    "4be6123e77e1be957a0d383820275c948fe3f74b4f4eb84471a171f7218c7719","fixture_identity")
            run("install",["cmake","--install",str(build),"--prefix",str(old)])
            old.rename(prefix)
            require(not old.exists(),"old_prefix_present")
            package_dir=prefix/"lib/cmake/VirtuaSaturn"
            configurations=list(package_dir.glob("VirtuaSaturnTargets-*.cmake"))
            require(len(configurations)==1,"package_metadata_closure")
            metadata={"package_config":package_dir/"VirtuaSaturnConfig.cmake",
                      "package_targets":package_dir/"VirtuaSaturnTargets.cmake",
                      "package_targets_configuration":configurations[0]}
            metadata_bytes={name:read_regular(path) for name,path in metadata.items()}
            def configure(label, dest):
                return run(label,["cmake","-G","Unix Makefiles","-S",str(source),"-B",str(dest),
                    "-DCMAKE_BUILD_TYPE=Release","-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
                    "-DVS_CONSUMER_SANITIZERS="+("ON" if args.sanitize else "OFF"),
                    "-DVS_RELOCATED_PREFIX="+str(prefix),
                    "-DVirtuaSaturn_DIR="+str(prefix/"lib/cmake/VirtuaSaturn"),
                    "-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF",
                    "-DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF"],success=False)
            copy_controls={}
            if sys.platform=="darwin":
                for name in ("appkit_host.h","appkit_host.m"):
                    artifact=source/"src/host/macos"/name
                    hidden=artifact.with_suffix(artifact.suffix+".hidden")
                    artifact.rename(hidden)
                    try:
                        dest=home/("missing-copy-"+name)
                        p=configure("missing_copy_"+name.replace(".","_")+"_configure",dest)
                        if p["return_code"]==0:
                            p=run("missing_copy_"+name.replace(".","_")+"_build",
                                  ["cmake","--build",str(dest),"--target","appkit_host_integration"],success=False)
                        require(p["return_code"] is not None and p["return_code"]>0 and
                                name.encode() in p["stdout"]+p["stderr"],"missing_copy_source_control")
                        copy_controls[name]=True
                    finally:
                        hidden.rename(artifact)
            for name in ("resources/original-game.bin","tests/fixtures/original-game/manifest.json"):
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
            run("build",["cmake","--build",str(target)])
            archive, includes, options=(target/"package-inputs.txt").read_text().splitlines()
            archive=Path(archive)
            header=Path(includes)/"virtuasaturn/core.h"
            require(within(archive,prefix) and archive.is_file(),"archive_path")
            require(within(header,prefix) and header.is_file(),"header_path")
            commands=json.loads((target/"compile_commands.json").read_text())
            expected={"consumer.c","tests/original_game_contract.c"}
            executables=["installed-consumer","original_game_contract"]
            if sys.platform=="darwin":
                expected.update(("src/host/macos/appkit_host.m","src/host/macos/main.m",
                                 "tests/appkit_host_integration.m"))
                executables.extend(("virtuasaturn-appkit","appkit_host_integration"))
            require({str(Path(c["file"]).relative_to(source)) for c in commands}==expected and
                    len(commands)==len(expected),"compile_inputs")
            for c in commands:
                require("-DNDEBUG" in c["command"] and
                        ("-fsanitize=address,undefined" in c["command"])==args.sanitize and
                        (not args.sanitize or "-fno-omit-frame-pointer" in c["command"]),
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
                if name in ("virtuasaturn-appkit","appkit_host_integration"):
                    require("AppKit.framework" in actual or "-framework AppKit" in actual,
                            "target_framework")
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
            artifacts=build/"installed-artifacts"
            artifacts.mkdir(exist_ok=True)
            report["artifacts"]={}
            for name, origin in [(name,target/name) for name in executables]+[("archive",archive),("header",header)]:
                shutil.copyfile(origin,artifacts/name)
                report["artifacts"][name]=dict(artifact="installed-artifacts/"+name,
                    bytes=(artifacts/name).stat().st_size,sha256=sha(artifacts/name))
            for name,data in metadata_bytes.items():
                (artifacts/name).unlink(missing_ok=True)
                publish_regular(artifacts,name,data)
                report["artifacts"][name]=dict(artifact="installed-artifacts/"+name,
                    installed_name=metadata[name].name,
                    bytes=len(data),sha256=hashlib.sha256(data).hexdigest())
            image=source/"resources/original-game.bin"
            manifest=source/"tests/fixtures/original-game/manifest.json"
            for label, wrapper, executable, output in (
                    ("original_game","original_game_record.py","original_game_contract","original-game-evidence.json"),
                    *(([("appkit","appkit_host_runner.py","appkit_host_integration","appkit-evidence.json")])
                      if sys.platform=="darwin" else [])):
                argv=[sys.executable,str(source/"tests"/wrapper),"--runner",str(target/executable),
                      "--fixture",str(image),"--manifest",str(manifest),"--output",str(source/output)]
                if label=="appkit":
                    argv += ["--app",str(target/"virtuasaturn-appkit")]
                p=run(label,["cmake","-E","chdir",str(source)]+argv,deadline=15,success=False)
                observation=json.loads(bounded_read(source/output,512*1024))
                shutil.copyfile(source/output,build/output)
                if label=="appkit":
                    captures=build/"appkit-captures"
                    captures.mkdir(exist_ok=True)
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
            report["status"]="pass"
    except Exception as error:
        # Only our fixed error labels are publishable; never serialize exception text.
        report["failure"]=str(error) if type(error) is ValueError and str(error).replace("_","").isalnum() else "harness_exception"
    report["elapsed_seconds"]=round(time.monotonic()-start,6)
    (build/"installed-consumer.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report))
    return 0 if report["status"]=="pass" else 1

if __name__=="__main__":
    sys.exit(main())
