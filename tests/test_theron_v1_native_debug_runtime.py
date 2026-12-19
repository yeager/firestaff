#!/usr/bin/env python3
"""Check the native CLI session and clock diagnostics with complete media."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def main():
    if len(sys.argv) != 2:
        return 2
    roots = []
    for region, descriptor in (("jp", "FIRESTAFF_THERON_JP_CUE"),
                               ("us", "FIRESTAFF_THERON_US_CCD")):
        path = os.environ.get(f"FIRESTAFF_THERON_{region.upper()}_ZIP") or os.environ.get(descriptor)
        if path and Path(path).is_file():
            roots.append((region, Path(path).absolute().parent))
    if not roots:
        print("SKIP: authenticated native media descriptor or ZIP required")
        return 77
    scratch = Path(os.environ.get("FIRESTAFF_TEST_SCRATCH_ROOT",
                                  str(Path(sys.argv[1]).resolve().parent)))
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="theron-native-cli-", dir=scratch) as tmp:
        for region, root in roots:
            for debug in (False, True):
                home = Path(tmp) / (region + ("-debug" if debug else "-plain"))
                home.mkdir()
                env = dict(os.environ, HOME=str(home), XDG_DATA_HOME=str(home / "data"),
                           XDG_CONFIG_HOME=str(home / "config"), XDG_CACHE_HOME=str(home / "cache"),
                           SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
                command = [sys.argv[1], "--game", "theron", "--theron-native", region,
                           "--data-dir", str(root), "--duration", "2"]
                if debug:
                    command.append("--debug")
                try:
                    run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                                         stderr=subprocess.STDOUT, timeout=30, check=False)
                except subprocess.TimeoutExpired:
                    print(f"FAIL: {region} debug={debug} timed out", file=sys.stderr)
                    return 1
                active = "firestaff: theron-native-session active=1" in run.stdout
                clock = re.search(r"firestaff: theron-native-clock frame=1 master=([0-9]+) "
                                  r"pc=[0-9a-f]{4} game-started=[01]", run.stdout)
                if (run.returncode or (debug and "startup-cost game=theron result=1" not in run.stdout) or
                    active != debug or bool(clock) != debug or
                    (clock and int(clock.group(1)) == 0) or "native session stopped" in run.stdout):
                    print(run.stdout[-8000:], file=sys.stderr)
                    print(f"FAIL: {region} debug={debug}, exit={run.returncode}", file=sys.stderr)
                    return 1
            print(f"PASS: {region} native session and debug clock gate")
            home = Path(tmp) / (region + "-probe")
            home.mkdir()
            env = dict(os.environ, HOME=str(home), XDG_DATA_HOME=str(home / "data"),
                       XDG_CONFIG_HOME=str(home / "config"), XDG_CACHE_HOME=str(home / "cache"),
                       SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
            command = [sys.argv[1], "--debug", "--game", "theron", "--theron-native", region,
                       "--data-dir", str(root), "--save", str(home / "probe.bram"), "--boot-probe"]
            try:
                run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, timeout=30, check=False)
            except subprocess.TimeoutExpired:
                print(f"FAIL: {region} direct boot probe timed out", file=sys.stderr)
                return 1
            if (run.returncode or "firestaff: theron-native-session active=1" not in run.stdout or
                    "native session stopped" in run.stdout):
                print(run.stdout[-8000:], file=sys.stderr)
                print(f"FAIL: {region} direct boot probe exit={run.returncode}", file=sys.stderr)
                return 1
            print(f"PASS: {region} direct native boot receipt")
    return 0


if __name__ == "__main__":
    sys.exit(main())
