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
        cue = os.environ.get("FIRESTAFF_THERON_JP_CUE")
        if cue and Path(cue).is_file():
            home = Path(tmp) / "jp-explicit-cue"
            home.mkdir()
            env = dict(os.environ, HOME=str(home), XDG_DATA_HOME=str(home / "data"),
                       XDG_CONFIG_HOME=str(home / "config"), XDG_CACHE_HOME=str(home / "cache"),
                       SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
            base = [sys.argv[1], "--debug", "--game", "theron", "--save",
                    str(home / "probe.bram"), "--data-dir", str(Path(cue).absolute()),
                    "--duration", "2"]
            for region, accepted in (("jp", True), ("us", False)):
                try:
                    run = subprocess.run(base + ["--theron-native", region], env=env,
                                         text=True, stdout=subprocess.PIPE,
                                         stderr=subprocess.STDOUT, timeout=30, check=False)
                except subprocess.TimeoutExpired:
                    print("FAIL: explicit CUE timed out", file=sys.stderr)
                    return 1
                active = "firestaff: theron-native-session active=1" in run.stdout
                if ((accepted and (run.returncode or not active or
                                   "native session stopped" in run.stdout)) or
                    (not accepted and (run.returncode != 2 or active or
                                       "hash-verified Track 02" not in run.stdout))):
                    print(run.stdout[-8000:], file=sys.stderr)
                    print(f"FAIL: explicit JP CUE as {region}, exit={run.returncode}", file=sys.stderr)
                    return 1
            print("PASS: explicit JP CUE native launch and regional mismatch rejection")
            archive = os.environ.get("FIRESTAFF_THERON_JP_ZIP")
            if archive and Path(archive).is_file():
                mixed = home / "mixed"
                mixed.mkdir()
                (mixed / "Dungeon-Master-Therons-Quest_TurboGrafx-CD_JA_Rev-1.zip").symlink_to(
                    Path(archive).absolute())
                bad = mixed / "invalid.cue"
                bad.write_bytes(b"")
                selected = [str(bad) if arg == str(Path(cue).absolute()) else arg for arg in base]
                run = subprocess.run(selected + ["--theron-native", "jp"], env=env,
                                     text=True, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, timeout=30, check=False)
                if (run.returncode != 2 or "theron-native-session active=1" in run.stdout or
                        "hash-verified Track 02" not in run.stdout):
                    print(run.stdout[-8000:], file=sys.stderr)
                    print("FAIL: invalid explicit CUE fell back to sibling ZIP", file=sys.stderr)
                    return 1
                print("PASS: invalid explicit CUE cannot fall back to sibling ZIP")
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
