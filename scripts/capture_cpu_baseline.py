#!/usr/bin/env python3
"""Capture and compare the Phase 20 CPU baseline records (standard library only).

Subcommands: classify-public, classify-whitebox, record-classification, qual01.
Standalone tool, never registered with the project gate. It starts only the host compiler, cmake
and git (each resolved once to an absolute path) and binaries it just built, always through argv
lists, never through a shell. Every output path must resolve inside build/ or the committed
fixture directory.
"""
import argparse
import hashlib
import json
import math
import os
import subprocess
import sys
import time

sys.dont_write_bytecode = True

ROOT = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
BUILD = os.path.join(ROOT, "build")
WORK = os.path.join(BUILD, "phase20-baseline")
PRE_CHANGE = os.path.join(WORK, "pre-change")
CURRENT = os.path.join(WORK, "current")
FIXTURES = os.path.join(ROOT, "tests", "fixtures", "cpu-baseline")
CLASSIFICATION_JSON = os.path.join(FIXTURES, "classification.json")
QUAL01_JSON = os.path.join(FIXTURES, "qual01-baseline.json")
EQUALITY_STAMP = os.path.join(WORK, "equality-ok.json")

PROFILES = (1, 2, 3, 4, 5)
# Profile 6 is selectable beside 1 to 5; --all-profiles and the committed record stay 1 to 5.
SELECTABLE_PROFILES = PROFILES + (6,)
LOADERS = {1: "vs_instance_load", 2: "vs_instance_load_shared",
           3: "vs_instance_load_direct", 4: "vs_instance_load_direct",
           5: "vs_instance_load_direct"}
WORDS = 65536
PREFIX_WORDS = 1024
LIBRARY_SOURCES = ("src/core.c", "src/scsp.c", "src/sh2.c", "src/sh2_decode.c")
CFLAGS = ["-std=c17", "-O2", "-Wall", "-Wextra", "-Wpedantic", "-Werror", "-Iinclude"]
SANITIZE_FLAGS = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                  "-fno-omit-frame-pointer"]
APPROVED_TOOLS = {
    "cc": ("/usr/bin/cc",),
    "git": ("/usr/bin/git", "/bin/git"),
    "cmake": ("/usr/bin/cmake", "/bin/cmake", "/opt/homebrew/bin/cmake", "/usr/local/bin/cmake"),
}
APPROVED_TOOL_ROOTS = {
    "cc": ("/usr/bin", "/bin"),
    "git": ("/usr/bin", "/bin"),
    "cmake": ("/usr/bin", "/bin", "/opt/homebrew/Cellar/cmake", "/usr/local/Cellar/cmake"),
}


def child_environment():
    return {"LC_ALL": "C", "PATH": "/usr/bin:/bin"}


class Failure(Exception):
    pass


def tool_path(name):
    candidates = APPROVED_TOOLS.get(name)
    if candidates is None:
        raise Failure("tool_not_approved %s" % name)
    for candidate in candidates:
        if not os.path.isfile(candidate) or not os.access(candidate, os.X_OK):
            continue
        resolved = os.path.realpath(candidate)
        if any(inside(resolved, root) for root in APPROVED_TOOL_ROOTS[name]):
            return resolved
    raise Failure("tool_missing %s" % name)


def inside(path, base):
    return os.path.commonpath([base, path]) == base


def has_symlink_component(path, root=ROOT):
    candidate = os.path.abspath(path)
    boundary = os.path.abspath(root)
    if not inside(candidate, boundary):
        return True
    relative = os.path.relpath(candidate, boundary)
    current = boundary
    if relative == ".":
        return os.path.islink(current)
    for part in relative.split(os.sep):
        if part in ("", "."):
            continue
        current = os.path.join(current, part)
        if os.path.islink(current):
            return True
    return False


def safe_output(path):
    """Accept lexical paths in build or fixture roots, rejecting symlinked components."""
    candidate = os.path.abspath(path)
    bases = (os.path.abspath(BUILD), os.path.abspath(FIXTURES))
    base = next((item for item in bases if inside(candidate, item)), None)
    if base is None or has_symlink_component(candidate):
        raise Failure("output_path_refused %s" % path)
    return candidate


def ensure_dir(path):
    safe_output(path)
    os.makedirs(path, exist_ok=True)


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def git_output(*args):
    git = tool_path("git")
    argv = [git, "-C", ROOT]
    argv.extend(args)
    result = subprocess.run(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                            env=child_environment(), shell=False, check=False)
    return result.returncode, result.stdout.decode("utf-8", "replace").strip()


def require_unmoved_tree():
    """T-20-05: a baseline comes only from the unmoved, unmodified tree."""
    source_dir = os.path.join(ROOT, "src")
    if any(name.startswith("sh2") and name.endswith(".c") for name in os.listdir(source_dir)):
        raise Failure("tree_moved SH-2 source exists")
    code, status = git_output("status", "--porcelain", "--untracked-files=all", "--", "src", "include")
    if code != 0 or status:
        raise Failure("tree_modified src or include is not clean")


def library_sources():
    return [name for name in LIBRARY_SOURCES if os.path.exists(os.path.join(ROOT, name))]


def compile_driver(source, output_name, sanitize=False, with_library=True):
    ensure_dir(WORK)
    output = safe_output(os.path.join(WORK, output_name))
    argv = [tool_path("cc")] + CFLAGS + (SANITIZE_FLAGS if sanitize else [])
    argv += [os.path.join("tests", source)]
    if with_library:
        argv += library_sources()
    argv += ["-o", output]
    result = subprocess.run(argv, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            env=child_environment(), shell=False, check=False)
    if result.returncode != 0:
        raise Failure("compile_failed %s\n%s" % (source, result.stdout.decode("utf-8", "replace")))
    return output


def load_pair():
    return os.getloadavg()[0], os.cpu_count() or 1


def start_child(argv, deadline_s, out_path=None):
    """Run argv with a deadline; stdout optionally goes to a file. Returns (rc, stderr_text)."""
    stderr_path = safe_output(os.path.join(WORK, "child-stderr.txt"))
    with open(stderr_path, "wb") as err:
        if out_path is None:
            child = subprocess.Popen(argv, cwd=ROOT, stdout=subprocess.DEVNULL, stderr=err,
                                     env=child_environment(), shell=False)
        else:
            with open(safe_output(out_path), "wb") as out:
                child = subprocess.Popen(argv, cwd=ROOT, stdout=out, stderr=err,
                                         env=child_environment(), shell=False)
        try:
            child.wait(timeout=deadline_s)
        except subprocess.TimeoutExpired:
            child.kill()
            child.wait()
            raise Failure("deadline_exceeded %ss for %s" % (deadline_s, os.path.basename(argv[0])))
    with open(stderr_path, "rb") as err:
        text = err.read(4096).decode("utf-8", "replace")
    return child.returncode, text


def timed_driver(binary, profile, count, text_path, deadline_s, label):
    """Time one driver run. A run taken with load1 above cpus is labelled loaded and repeated."""
    figures = []
    for attempt in range(2):
        load1, cpus = load_pair()
        started = time.monotonic()
        code, err = start_child([binary, "--profile", str(profile), "--first", "0", "--count",
                                 str(count), "--out", text_path], deadline_s)
        elapsed = time.monotonic() - started
        if code != 0:
            raise Failure("driver_failed %s profile=%d rc=%d %s" % (label, profile, code, err))
        loaded = load1 > cpus
        figures.append((elapsed, load1, cpus, loaded))
        print("timing %s profile=%d elapsed_s=%.3f load1=%.2f cpus=%d%s"
              % (label, profile, elapsed, load1, cpus, " loaded" if loaded else ""))
        if not loaded:
            break
    return max(figures), figures


def histogram(text_path):
    counts = {}
    lines = 0
    with open(text_path, "r", encoding="ascii") as handle:
        for line in handle:
            fields = line.split()
            lines += 1
            key = "load%s_adv%s_stop%s_fault%s" % (fields[2], fields[3], fields[4], fields[7])
            counts[key] = counts.get(key, 0) + 1
    return lines, dict(sorted(counts.items()))


def prefix_digest(text_path, words=PREFIX_WORDS):
    digest = hashlib.sha256()
    with open(text_path, "rb") as handle:
        for index, line in enumerate(handle):
            if index >= words:
                break
            digest.update(line)
    return digest.hexdigest()


def first_differences(path_a, path_b, limit=3):
    found = []
    with open(path_a, "r", encoding="ascii") as left, open(path_b, "r", encoding="ascii") as right:
        number = 0
        while len(found) < limit:
            a, b = left.readline(), right.readline()
            number += 1
            if a == "" and b == "":
                break
            if a != b:
                found.append((number, a.rstrip("\n"), b.rstrip("\n")))
    return found


def read_json(path):
    with open(path, "r", encoding="utf-8") as handle:
        return json.load(handle)


def selected_profiles(args):
    if args.all_profiles:
        return list(PROFILES)
    if args.profile is None:
        raise Failure("usage choose --profile N or --all-profiles")
    return [args.profile]


def rewritten_digest(text_path, profile_number):
    """Digest of the canonical text with the leading profile-number column set to profile_number."""
    digest = hashlib.sha256()
    with open(text_path, "r", encoding="ascii") as handle:
        for line in handle:
            _, separator, rest = line.partition(" ")
            if separator != " ":
                raise Failure("canonical_line_malformed")
            digest.update(("%d %s" % (profile_number, rest)).encode("ascii"))
    return digest.hexdigest()


def check_equals_profile(args, record, count):
    if args.equals_profile is None:
        if record is not None and not args.all_profiles and args.profile == 6:
            raise Failure("usage profile 6 has no record entry; use --equals-profile 4")
        return
    if args.all_profiles or args.profile is None or record is None or count != WORDS:
        raise Failure("usage --equals-profile needs --profile N, a json --compare and the full count")


def check_count(args):
    if args.count is None:
        return WORDS
    if not 1 <= args.count <= WORDS:
        raise Failure("usage --count out of range")
    if args.count != WORDS and args.compare and args.count != PREFIX_WORDS:
        raise Failure("usage --count with --compare must be 1024 or the full 65536")
    return args.count


def deadline_for(args):
    return args.deadline_s


def classify(args, flavor):
    """Shared body of classify-public and classify-whitebox."""
    profiles = selected_profiles(args)
    count = check_count(args)
    sweep = "cpu_classify_public.c" if flavor == "public" else "cpu_classify_sweep.c"
    compare = args.compare
    record = read_json(compare) if compare and compare.endswith(".json") else None
    if compare and record is None and not os.path.isfile(compare):
        raise Failure("compare_missing %s" % compare)
    check_equals_profile(args, record, count)
    if not compare and not args.probe and flavor == "public":
        require_unmoved_tree()
    if args.probe and (count > 4096 or compare or flavor != "public"):
        raise Failure("usage --probe needs --count of at most 4096 and no --compare")
    sanitize = bool(getattr(args, "sanitize", False))
    name = "cpu_classify_%s%s" % (flavor, "_san" if sanitize else "")
    binary = compile_driver(sweep, name, sanitize=sanitize, with_library=(flavor == "public"))
    capture_dir = PRE_CHANGE if (not compare and not args.probe and flavor == "public") else CURRENT
    ensure_dir(capture_dir)
    status = 0
    equal_results = {}
    for profile in profiles:
        if args.probe:
            text_path = safe_output(os.path.join(WORK, "probe-%d.txt" % profile))
        else:
            text_path = safe_output(os.path.join(capture_dir, "%s-p%d.txt" % (flavor, profile)))
        worst, figures = timed_driver(binary, profile, count, text_path, args.deadline_s,
                                      flavor + ("-san" if sanitize else ""))
        elapsed, load1, cpus, _ = worst
        digest = sha256_file(text_path)
        lines, hist = histogram(text_path)
        if lines != count:
            raise Failure("line_count profile=%d expected %d got %d" % (profile, count, lines))
        if args.probe:
            print("probe profile=%d words=%d elapsed_s=%.3f sha256=%s full_sweep_estimate_s=%.1f "
                  "load1=%.2f cpus=%d" % (profile, count, elapsed, digest,
                                          elapsed * WORDS / count, load1, cpus))
            continue
        verdict = "recorded"
        if getattr(args, "equal_to_public", False):
            reference = os.path.join(PRE_CHANGE, "public-p%d.txt" % profile)
            if not os.path.isfile(reference) or count != WORDS:
                raise Failure("equality_needs_full_public_capture profile=%d" % profile)
            verdict = "match" if sha256_file(reference) == digest else "mismatch"
            equal_results[profile] = (verdict == "match", digest, sha256_file(reference))
        elif record is not None and args.equals_profile is not None:
            entry = record["profiles"][str(args.equals_profile)]
            actual = rewritten_digest(text_path, args.equals_profile)
            digest = actual
            verdict = "match" if actual == entry["sha256"] else "mismatch"
        elif record is not None:
            entry = record["profiles"][str(profile)]
            expected = entry["sha256"] if count == WORDS else entry["prefix_1024_sha256"]
            actual = digest if count == WORDS else prefix_digest(text_path)
            verdict = "match" if actual == expected else "mismatch"
        elif compare:
            verdict = "match" if first_differences(text_path, compare, 1) == [] else "mismatch"
        print("profile=%d words=%d sha256=%s elapsed_s=%.3f load1=%.2f cpus=%d %s"
              % (profile, count, digest, elapsed, load1, cpus, verdict))
        if verdict == "mismatch":
            status = 1
            reference = os.path.join(PRE_CHANGE, "public-p%d.txt" % profile)
            if record is not None and os.path.isfile(reference):
                for number, got, want in first_differences(text_path, reference):
                    print("  word_line=%d got=%s want=%s" % (number, got, want))
            elif compare and record is None:
                for number, got, want in first_differences(text_path, compare):
                    print("  word_line=%d got=%s want=%s" % (number, got, want))
            if getattr(args, "equal_to_public", False):
                reference = os.path.join(PRE_CHANGE, "public-p%d.txt" % profile)
                for number, got, want in first_differences(text_path, reference):
                    print("  word_line=%d whitebox=%s public=%s" % (number, got, want))
        _ = hist
    if getattr(args, "equal_to_public", False) and status == 0 and not sanitize \
            and sorted(equal_results) == list(PROFILES):
        write_equality_stamp(equal_results)
    return status


def source_hashes():
    return {"src/core.c": sha256_file(os.path.join(ROOT, "src", "core.c")),
            "src/scsp.c": sha256_file(os.path.join(ROOT, "src", "scsp.c"))}


def write_equality_stamp(results):
    code, commit = git_output("rev-parse", "HEAD")
    stamp = {"source_commit": commit, "source_sha256": source_hashes(),
             "profiles": {str(p): {"equal": r[0], "whitebox_sha256": r[1], "public_sha256": r[2]}
                          for p, r in sorted(results.items())}}
    with open(safe_output(EQUALITY_STAMP), "w", encoding="utf-8") as handle:
        json.dump(stamp, handle, indent=1, sort_keys=True)
        handle.write("\n")
    print("equality_stamp written profiles=5")


def record_classification():
    """The only mode that writes the committed classification record."""
    require_unmoved_tree()
    if os.path.exists(CLASSIFICATION_JSON):
        raise Failure("record_exists classification.json already committed")
    if not os.path.isfile(EQUALITY_STAMP):
        raise Failure("equality_stamp_missing run classify-whitebox --all-profiles --equal-to-public")
    stamp = read_json(EQUALITY_STAMP)
    code, commit = git_output("rev-parse", "HEAD")
    if stamp["source_commit"] != commit or stamp["source_sha256"] != source_hashes():
        raise Failure("equality_stamp_stale")
    profiles = {}
    for profile in PROFILES:
        entry = stamp["profiles"].get(str(profile))
        text_path = os.path.join(PRE_CHANGE, "public-p%d.txt" % profile)
        if not entry or not entry["equal"] or entry["public_sha256"] != entry["whitebox_sha256"]:
            raise Failure("equality_not_proven profile=%d" % profile)
        if sha256_file(text_path) != entry["public_sha256"]:
            raise Failure("pre_change_text_changed profile=%d" % profile)
        lines, hist = histogram(text_path)
        if lines != WORDS:
            raise Failure("line_count profile=%d" % profile)
        profiles[str(profile)] = {"loader": LOADERS[profile], "line_count": lines,
                                  "sha256": entry["public_sha256"], "classes": hist,
                                  "prefix_1024_sha256": prefix_digest(text_path)}
    record = {
        "schema_version": 1,
        "scope": "per-profile classification of all 65536 instruction words on the unmoved "
                 "tree; digests of canonical text only, no firmware or game data",
        "source_commit": commit,
        "source_sha256": source_hashes(),
        "image": {"words": ["w", "0x0009", "0x0009", "0x001b"], "advance_budget_ticks": 4,
                  "profile_2": "image padded with 0x0009 to 128 bytes, master entry 0, slave "
                               "entry 64 parked on the NOP padding, master word only varied",
                  "profiles_3_to_5": "vs_instance_load_direct at 0x06004000",
                  "profile_1": "vs_instance_load at address 0 entry 0"},
        "line_format": "profile word load advance stop ticks instructions fault_kind pc opcode "
                       "address pc_valid opcode_valid address_valid cpu cpu_valid",
        "public_and_whitebox_digests_equal": True,
        "statement": "The public-API and white-box sweeps produced byte-identical text for "
                     "every profile on this tree.",
        "profiles": profiles,
    }
    ensure_dir(FIXTURES)
    with open(safe_output(CLASSIFICATION_JSON), "w", encoding="utf-8") as handle:
        json.dump(record, handle, indent=1, sort_keys=True)
        handle.write("\n")
    print("record written %s bytes=%d" % ("classification.json", os.path.getsize(CLASSIFICATION_JSON)))
    return 0


GUESTS = (("sh2-tracer", 3), ("vdp2-frame", 3), ("original-game", 3),
          ("original-four-cell-graphics", 4), ("audio-four-cell-game", 5))
DEFAULT_TREE = os.path.join(BUILD, "phase20-baseline-tree")
CALIBRATION_START = 1000000
CALIBRATION_MAX_STEPS = 8
TICKS_CEILING = 4000000000
RUNS_WRITE = 5


def run_throughput(binary, profile, image, ticks, outdir, deadline_s):
    ensure_dir(outdir)
    stdout_path = safe_output(os.path.join(outdir, "stdout.json"))
    code, err = start_child([binary, "--profile", str(profile), "--image", image, "--ticks",
                             str(ticks), "--outdir", outdir], deadline_s, out_path=stdout_path)
    if code != 0:
        raise Failure("throughput_failed profile=%d rc=%d %s" % (profile, code, err))
    with open(stdout_path, "r", encoding="utf-8") as handle:
        info = json.loads(handle.readline())
    info["video_sha256"] = sha256_file(os.path.join(outdir, "video.bin"))
    info["pcm_sha256"] = sha256_file(os.path.join(outdir, "pcm.bin"))
    info["wram_sha256"] = sha256_file(os.path.join(outdir, "wram.bin"))
    return info


def calibrate(binary, profile, image, outdir, deadline_s):
    """Pick the tick budget by measurement: x4 under 0.5 s, /4 over 5 s, stop when the guest ends."""
    ticks = CALIBRATION_START
    steps = []
    for _ in range(CALIBRATION_MAX_STEPS):
        info = run_throughput(binary, profile, image, ticks, outdir, deadline_s)
        seconds = info["advance_ns"] / 1e9
        steps.append({"ticks": ticks, "advance_s": round(seconds, 4),
                      "stop_reason": info["stop_reason"]})
        if info["stop_reason"] != "budget_exhausted":
            return ticks, steps
        if seconds < 0.5 and ticks * 4 <= TICKS_CEILING:
            ticks *= 4
        elif seconds > 5.0 and ticks >= 4:
            ticks //= 4
        else:
            return ticks, steps
    return ticks, steps


def guest_image(tree, name):
    path = os.path.realpath(os.path.join(tree, "fixtures", name, "program.bin"))
    if not inside(path, os.path.realpath(BUILD)) or not os.path.isfile(path):
        raise Failure("guest_image_missing %s" % name)
    return path


def median(values):
    ordered = sorted(values)
    return ordered[len(ordered) // 2]


def qual01(args):
    if bool(args.write) == bool(args.compare):
        raise Failure("usage qual01 needs exactly one of --write or --compare")
    if args.write:
        require_unmoved_tree()
        if os.path.exists(args.write):
            raise Failure("record_exists %s" % args.write)
        safe_output(args.write)
    record = read_json(args.compare) if args.compare else None
    tree = os.path.realpath(args.tree)
    binary = compile_driver("cpu_throughput_public.c", "cpu_throughput_public")
    runs = RUNS_WRITE if args.write else args.runs
    guests = {}
    status = 0
    for name, profile in GUESTS:
        image = guest_image(tree, name)
        outdir = os.path.join(WORK, "qual01", name)
        entry_old = record["guests"][name] if record else None
        if entry_old:
            ticks, steps = entry_old["ticks_budget"], []
        else:
            ticks, steps = calibrate(binary, profile, image, outdir, args.deadline_s)
        batches = []
        for _ in range(2):
            load1, cpus = load_pair()
            infos = [run_throughput(binary, profile, image, ticks, outdir, args.deadline_s)
                     for _ in range(runs)]
            walls = [info["advance_ns"] for info in infos]
            loaded = load1 > cpus
            print("timing qual01 guest=%s runs=%d wall_ns_median=%d load1=%.2f cpus=%d%s"
                  % (name, runs, median(walls), load1, cpus, " loaded" if loaded else ""))
            batches.append((median(walls), walls, load1, cpus, infos))
            if not loaded:
                break
        best = max(batches, key=lambda item: item[0])
        infos = best[4]
        digest_keys = ("video_sha256", "pcm_sha256", "wram_sha256", "total_ticks",
                       "total_instructions", "stop_reason", "fault_kind", "pcm_frames")
        for info in infos:
            if any(info[key] != infos[0][key] for key in digest_keys):
                raise Failure("digests_differ_across_runs guest=%s" % name)
        first = infos[0]
        entry = {"profile": profile, "image_sha256": sha256_file(image), "ticks_budget": ticks,
                 "stop_reason": first["stop_reason"], "fault_kind": first["fault_kind"],
                 "total_ticks": first["total_ticks"],
                 "total_instructions": first["total_instructions"],
                 "frame_available": first["frame_available"], "pcm_frames": first["pcm_frames"],
                 "video_sha256": first["video_sha256"], "pcm_sha256": first["pcm_sha256"],
                 "wram_sha256": first["wram_sha256"], "wall_ns_all": best[1],
                 "wall_ns_median": best[0], "host_cpus": best[3], "load1": round(best[2], 2),
                 "load_repeated": len(batches) > 1}
        if steps:
            entry["calibration"] = steps
        guests[name] = entry
        verdict = "recorded"
        if entry_old:
            same = all(entry[key] == entry_old[key] for key in
                       ("image_sha256", "stop_reason", "fault_kind", "total_ticks",
                        "total_instructions", "video_sha256", "pcm_sha256", "wram_sha256"))
            verdict = "match" if same else "digest mismatch"
            status = status if same else 1
        print("guest=%s profile=%d ticks=%d stop=%s total_ticks=%d instructions=%d video=%s pcm=%s "
              "wram=%s wall_ns_median=%d load1=%.2f cpus=%d %s"
              % (name, profile, ticks, first["stop_reason"], first["total_ticks"],
                 first["total_instructions"], first["video_sha256"][:16], first["pcm_sha256"][:16],
                 first["wram_sha256"][:16], best[0], best[2], best[3], verdict))
    if args.write:
        code, commit = git_output("rev-parse", "HEAD")
        document = {"schema_version": 1,
                    "statement": "measurement only, no speed claim",
                    "limits": "idle runs: no input is scheduled and the scripted inputs of the "
                              "existing contracts are not replayed; fixed tick budget per guest; "
                              "wall time is the sum of time inside vs_instance_advance on a shared "
                              "development host, not canonical or native timing",
                    "source_commit": commit, "source_sha256": source_hashes(),
                    "work_ram_region": "0x06020000 length 0x1000", "guests": guests}
        with open(safe_output(args.write), "w", encoding="utf-8") as handle:
            json.dump(document, handle, indent=1, sort_keys=True)
            handle.write("\n")
        print("record written bytes=%d" % os.path.getsize(args.write))
    return status


def build_parser():
    parser = argparse.ArgumentParser(description="Phase 20 CPU baseline capture and compare")
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("classify-public", "classify-whitebox"):
        item = sub.add_parser(name)
        item.add_argument("--profile", type=int, choices=SELECTABLE_PROFILES)
        item.add_argument("--all-profiles", action="store_true")
        item.add_argument("--count", type=int)
        item.add_argument("--compare")
        item.add_argument("--deadline-s", type=float, default=1800.0)
        if name == "classify-public":
            item.add_argument("--probe", action="store_true")
        else:
            item.add_argument("--sanitize", action="store_true")
            item.add_argument("--equal-to-public", action="store_true")
            item.add_argument("--equals-profile", type=int, choices=PROFILES)
    sub.add_parser("record-classification")
    item = sub.add_parser("qual01")
    item.add_argument("--write")
    item.add_argument("--compare")
    item.add_argument("--deadline-s", type=float, default=120.0)
    item.add_argument("--runs", type=int, default=1)
    item.add_argument("--tree", default=DEFAULT_TREE)
    return parser


def main(argv):
    args = build_parser().parse_args(argv)
    if hasattr(args, "deadline_s"):
        if not math.isfinite(args.deadline_s) or args.deadline_s <= 0.0 or args.deadline_s > 1800.0:
            raise Failure("deadline_out_of_range")
    if args.command == "classify-public":
        args.equals_profile = None
        return classify(args, "public")
    if args.command == "classify-whitebox":
        args.probe = False
        return classify(args, "whitebox")
    if args.command == "qual01":
        return qual01(args)
    if args.command == "record-classification":
        return record_classification()
    raise Failure("usage unknown command")


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except Failure as failure:
        print("capture_cpu_baseline: %s" % failure, file=sys.stderr)
        sys.exit(1)
