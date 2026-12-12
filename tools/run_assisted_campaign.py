#!/usr/bin/env python3
"""Run an explicit assisted profile against one existing campaign executable.

Only POSIX owned-process-group cleanup is supported. Game assertions remain
inside the executable; this runner neither replaces them nor interprets PASS
text. Original media is hashed in place and is never extracted or copied.
"""

import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import selectors
import signal
import subprocess
import sys
import tempfile
import time


def file_hash(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def write_result(directory, result):
    temporary = directory / "result.json.part"
    temporary.write_text(json.dumps(result, indent=2, ensure_ascii=True) + "\n",
                         encoding="utf-8")
    temporary.replace(directory / "result.json")


def stop_owned_group(process, grace):
    """Terminate remaining group members and reap our direct child."""
    for action in (signal.SIGTERM, signal.SIGKILL):
        try:
            os.killpg(process.pid, action)
        except ProcessLookupError:
            pass
        if action == signal.SIGTERM:
            try:
                process.wait(timeout=grace)
            except subprocess.TimeoutExpired:
                pass
    process.wait()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True)
    parser.add_argument("--profile", type=Path, required=True)
    parser.add_argument("--archive", type=Path, required=True)
    parser.add_argument("--archive-env", default="FIRESTAFF_DM1_PC34_ARCHIVE")
    parser.add_argument("--workdir", type=Path, required=True,
                        help="parent for a new owned run directory")
    parser.add_argument("--timeout", type=float, default=1800,
                        help="total seconds including reserved cleanup time")
    args = parser.parse_args()
    if not math.isfinite(args.timeout) or args.timeout <= 5:
        parser.error("--timeout must exceed the five-second cleanup reserve")
    if not re.fullmatch(r"FIRESTAFF_[A-Z0-9_]+", args.archive_env):
        parser.error("--archive-env must be a FIRESTAFF_ environment name")
    args.workdir = args.workdir.resolve()
    if args.workdir == Path("/tmp") or Path("/tmp") in args.workdir.parents:
        parser.error("--workdir must be an owned directory outside /tmp")
    # Never use the platform's default temporary directory, including /tmp.
    args.workdir.mkdir(parents=True, exist_ok=True)
    directory = Path(tempfile.mkdtemp(prefix="run-", dir=str(args.workdir)))
    temporary = directory / "tmp"
    temporary.mkdir()
    binary = args.binary.resolve()
    profile_path = args.profile.resolve()
    archive = args.archive.resolve()
    result = {
        "scope": "explicit assisted campaign; not normal-resource parity",
        "runDirectory": str(directory),
        "binary": str(binary), "profile": str(profile_path),
        "archive": str(archive), "timeoutSeconds": args.timeout,
        "cleanupReserveSeconds": 5,
        "childStarted": False, "ownedChildReaped": False,
        "logFormat": "raw child output; archive contents are never copied or dumped",
    }
    process = None
    group_stopped = False
    selector = None
    log = None
    log_hash = hashlib.sha256()
    received_signal = [None]
    old_handlers = {}
    started = time.monotonic()
    exit_code = 2

    def interrupted(number, _frame):
        received_signal[0] = number

    try:
        # A missing original archive skips before any child can be started.
        if not archive.is_file():
            result.update(status="skipped", reason="original archive missing")
            exit_code = 77
            return exit_code
        if os.name != "posix" or not hasattr(os, "killpg"):
            result.update(status="skipped", reason="POSIX process groups required")
            exit_code = 77
            return exit_code
        for number in (signal.SIGINT, signal.SIGTERM, signal.SIGHUP):
            old_handlers[number] = signal.signal(number, interrupted)
        profile = json.loads(profile_path.read_text(encoding="utf-8"))
        if (not isinstance(profile, dict) or
                any(not isinstance(key, str) or not isinstance(value, str) or
                    not re.fullmatch(r"(?:FIRESTAFF_|SDL_)[A-Z0-9_]+", key) or
                    "\0" in value for key, value in profile.items())):
            raise ValueError("profile must contain string FIRESTAFF_/SDL_ values")
        if args.archive_env in profile:
            raise ValueError("profile must not embed the personal archive path")
        if not binary.is_file() or not os.access(binary, os.X_OK):
            raise ValueError("campaign executable is missing or not executable")
        owned_environment = dict(profile)
        owned_environment[args.archive_env] = str(archive)
        owned_environment.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
                                 TMPDIR=str(temporary), TMP=str(temporary),
                                 TEMP=str(temporary))
        environment = {key: value for key, value in os.environ.items()
                       if not key.startswith("FIRESTAFF_")}
        environment.update(owned_environment)
        result.update(binarySha256=file_hash(binary),
                      profileSha256=file_hash(profile_path),
                      archiveSha256Before=file_hash(archive),
                      profileKeyCount=len(profile),
                      selectedKeyCount=len(profile) + 1,
                      environment=owned_environment)
        if received_signal[0] is not None:
            raise InterruptedError("signal received before launch")
        log = (directory / "run.log").open("wb")
        process = subprocess.Popen([str(binary)], cwd=str(directory),
                                   env=environment, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT,
                                   start_new_session=True)
        result.update(childStarted=True, pid=process.pid, status="running")
        write_result(directory, result)
        selector = selectors.DefaultSelector()
        os.set_blocking(process.stdout.fileno(), False)
        selector.register(process.stdout, selectors.EVENT_READ)
        # Reserve time for TERM/KILL/reap before CTest's outer 1800s deadline.
        deadline = started + args.timeout - 5
        next_notice = started + 60
        timed_out = False
        print("Assisted campaign log: " + str(directory / "run.log"), flush=True)
        while process.poll() is None:
            now = time.monotonic()
            if received_signal[0] is not None or now >= deadline:
                timed_out = received_signal[0] is None
                break
            for key, _events in selector.select(timeout=0.2):
                chunk = os.read(key.fd, 65536)
                if chunk:
                    log.write(chunk)
                    log.flush()
                    log_hash.update(chunk)
                else:
                    selector.unregister(key.fileobj)
            if now >= next_notice:
                print("Assisted campaign running: %.0fs" % (now - started),
                      flush=True)
                next_notice = now + 60
        child_exit = process.poll()
        stop_owned_group(process, 2)
        group_stopped = True
        result["ownedChildReaped"] = True
        # Group shutdown closes inherited pipe writers. Preserve final bytes.
        while True:
            try:
                chunk = os.read(process.stdout.fileno(), 65536)
            except BlockingIOError:
                break
            if not chunk:
                break
            log.write(chunk)
            log_hash.update(chunk)
        result["childExit"] = process.returncode
        if received_signal[0] is not None:
            result.update(status="interrupted", signal=received_signal[0])
            exit_code = 128 + received_signal[0]
        elif timed_out:
            result.update(status="timeout")
            exit_code = 124
        else:
            result.update(status="completed")
            exit_code = child_exit if child_exit is not None else process.returncode
            if exit_code < 0:
                exit_code = 128 - exit_code
        result["archiveSha256After"] = file_hash(archive)
        result["binarySha256After"] = file_hash(binary)
        result["profileSha256After"] = file_hash(profile_path)
        if (result["archiveSha256After"] != result["archiveSha256Before"] or
                result["binarySha256After"] != result["binarySha256"] or
                result["profileSha256After"] != result["profileSha256"]):
            result.update(status="error", reason="an input changed during run")
            exit_code = 2
    except Exception as error:
        result.update(status="error", reason=str(error))
        if received_signal[0] is not None:
            exit_code = 128 + received_signal[0]
    finally:
        if process is not None:
            if not group_stopped:
                stop_owned_group(process, 2)
            result["ownedChildReaped"] = process.poll() is not None
            if process.stdout is not None:
                process.stdout.close()
        if selector is not None:
            selector.close()
        if log is not None:
            log.close()
            result["logSha256"] = log_hash.hexdigest()
        if received_signal[0] is not None:
            result.update(status="interrupted", signal=received_signal[0])
            exit_code = 128 + received_signal[0]
        for number, old in old_handlers.items():
            signal.signal(number, old)
        result.update(exit=exit_code, elapsedSeconds=time.monotonic() - started)
        write_result(directory, result)
        print("Assisted campaign result: " + str(directory / "result.json"), flush=True)
    return exit_code


if __name__ == "__main__":
    sys.exit(main())
