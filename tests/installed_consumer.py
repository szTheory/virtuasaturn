#!/usr/bin/env python3
"""Install once, relocate, and exercise a copied public-only C project."""
import argparse
import hashlib
import json
import re
from pathlib import Path
import shutil
import sys
import tempfile
import time

sys.dont_write_bytecode = True
from interaction_record import collect, excerpt

ROOT = Path(__file__).resolve().parents[1]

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
    parser.add_argument("--consumer-source",type=Path,required=True)
    parser.add_argument("--fixture",type=Path,required=True)
    parser.add_argument("--sanitize",action="store_true")
    args=parser.parse_args()
    build=args.build_dir.resolve()
    start=time.monotonic()
    report=dict(schema_version=1, mode="sanitize" if args.sanitize else "native",
                status="fail", stages={}, identities={}, isolation={})
    def require(ok, code):
        if not ok:
            raise ValueError(code)
    def run(label, command, success=True):
        remaining=40-(time.monotonic()-start)
        require(remaining>0,"overall_deadline")
        then=time.monotonic()
        p=collect(command,deadline=min(10,remaining))
        report["stages"][label]=process_record(p,time.monotonic()-then)
        require(healthy(p),label+"_collection")
        if success:
            require(p["return_code"]==0,label+"_failed")
        return p
    try:
        with tempfile.TemporaryDirectory(prefix="vs-installed-") as tmp:
            home=Path(tmp).resolve()
            require(not within(home,ROOT) and not within(home,build),"temporary_root")
            old=home/"old-prefix"; prefix=home/"relocated-prefix"
            source=home/"consumer-src"; target=home/"consumer-build"
            source.mkdir()
            with args.fixture.open("rb") as stream:
                fixture_bytes=stream.read(65537)
            require(len(fixture_bytes)==308 and hashlib.sha256(fixture_bytes).hexdigest()==
                    "4be6123e77e1be957a0d383820275c948fe3f74b4f4eb84471a171f7218c7719","fixture_identity")
            fixture=home/"vdp2-frame.bin"
            fixture.write_bytes(fixture_bytes)
            for name in ("consumer.c","CMakeLists.txt"):
                shutil.copyfile(args.consumer_source/name,source/name)
            run("install",["cmake","--install",str(build),"--prefix",str(old)])
            old.rename(prefix)
            require(not old.exists(),"old_prefix_present")
            def configure(label, dest):
                return run(label,["cmake","-G","Unix Makefiles","-S",str(source),"-B",str(dest),
                    "-DCMAKE_BUILD_TYPE=Release","-DCMAKE_EXPORT_COMPILE_COMMANDS=ON",
                    "-DVS_RELOCATED_PREFIX="+str(prefix),
                    "-DVirtuaSaturn_DIR="+str(prefix/"lib/cmake/VirtuaSaturn"),
                    "-DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF",
                    "-DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF"],success=False)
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
            require(len(commands)==1 and Path(commands[0]["file"]).resolve()==source/"consumer.c","compile_inputs")
            link=(target/"CMakeFiles/installed-consumer.dir/link.txt").read_text()
            inputs=json.dumps(commands)+link+(target/"package-inputs.txt").read_text()
            require(all(str(p) not in inputs for p in (ROOT,build,old)),"forbidden_input_path")
            require(str(archive) in link and str(header.parent.parent) in inputs,"actual_installed_inputs")
            require(("-fsanitize=address,undefined" in options)==args.sanitize,"sanitizer_interface")
            require(("-fsanitize=address,undefined" in link)==args.sanitize,"sanitizer_link")
            report["isolation"]=dict(outside_roots=True,old_prefix_absent=True,
                installed_archive=True,installed_header=True,build_inputs_checked=True,
                runtime_cwd_outside_roots=True,sanitizer_interface_checked=True)
            report["identities"]={"archive":sha(archive),"header":sha(header),
                "video_fixture":sha(fixture),
                "consumer_source":sha(source/"consumer.c"),"consumer_cmake":sha(source/"CMakeLists.txt"),
                "consumer_executable":sha(target/"installed-consumer")}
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
                        p=run("missing_header_build",["cmake","--build",str(dest)],success=False)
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
                                    wrong_diagnostic_expectation=True,fixture_inputs=fixture_controls,
                                    private_output_omitted=True,failed_child=True,missing_child=True)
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
