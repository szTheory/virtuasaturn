#!/usr/bin/env python3
"""Bounded child-process collector and bounded file read (Python standard library only).

Split out of interaction_record.py so the copied installed wrappers need only this small file.
"""
import os
import selectors
import signal
import subprocess
import time

STREAM_LIMIT = 65536


def collect(argv, deadline=3):
    """Cap each pipe while draining; kill/reap the isolated group on every exit."""
    result = dict(return_code=None, timed_out=False, error=None,
                  stdout=b"", stderr=b"", stdout_truncated=False,
                  stderr_truncated=False, reaped=False)
    child = None
    streams = selectors.DefaultSelector()
    buffers = {"stdout": bytearray(), "stderr": bytearray()}
    end = time.monotonic() + deadline
    try:
        child = subprocess.Popen(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                 start_new_session=True)
        for name, pipe in (("stdout", child.stdout), ("stderr", child.stderr)):
            os.set_blocking(pipe.fileno(), False)
            streams.register(pipe, selectors.EVENT_READ, name)
        while streams.get_map() or child.poll() is None:
            remaining = end - time.monotonic()
            if remaining <= 0:
                result["timed_out"] = True
                break
            for key, _ in streams.select(min(remaining, 0.05)):
                data = os.read(key.fileobj.fileno(), 8192)
                if not data:
                    streams.unregister(key.fileobj)
                    continue
                name = key.data
                room = STREAM_LIMIT - len(buffers[name])
                buffers[name].extend(data[:room])
                if len(data) > room:
                    result[name + "_truncated"] = True
                    result["error"] = "output_limit"
            if result["error"]:
                break
    except Exception:
        result["error"] = "collector_or_launch"
    finally:
        if child is not None:
            # Also closes descendants holding pipes after the leader exits.
            try:
                os.killpg(child.pid, signal.SIGTERM)
            except OSError as error:
                if not isinstance(error, ProcessLookupError):
                    result["error"] = "cleanup_failure"
            try:
                child.wait(timeout=0.2)
            except subprocess.TimeoutExpired:
                pass
            try:
                os.killpg(child.pid, signal.SIGKILL)
            except OSError as error:
                if not isinstance(error, ProcessLookupError):
                    result["error"] = "cleanup_failure"
            try:
                child.wait(timeout=1)
                result["return_code"] = child.returncode
                result["reaped"] = True
            except (OSError, subprocess.TimeoutExpired):
                result["error"] = "cleanup_failure"
            for pipe in (child.stdout, child.stderr):
                if pipe is not None:
                    pipe.close()
        streams.close()
        for name in buffers:
            result[name] = bytes(buffers[name])
    return result


def require(condition, code):
    if not condition:
        raise ValueError(code)


def bounded_read(path, limit):
    with path.open("rb") as stream:
        data = stream.read(limit + 1)
    require(len(data) <= limit, "file_limit")
    return data
