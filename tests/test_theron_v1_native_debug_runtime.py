#!/usr/bin/env python3
"""Check the native CLI session and clock diagnostics with complete media."""
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def check_modern_ultrawide(binary, region, root, home):
    """Launch with persisted Theron settings. Run sequentially to bound memory."""
    home.mkdir()
    config = home / "startup-menu.toml"
    # Persisted enum indices from menu_startup_m12.h. This is the 32:9
    # oversized stored mode, which must normalize to 3840x1080.
    config.write_text('presentation_mode_index = 3\n'
                      'graphics_index = 3\n'
                      'presentation_mode = "v2.2-modern"\n'
                      'game_4_aspect_ratio = 4\n'
                      'game_4_resolution = 12\n')
    env = dict(os.environ, HOME=str(home), XDG_DATA_HOME=str(home / "data"),
               XDG_CONFIG_HOME=str(home / "config"), XDG_CACHE_HOME=str(home / "cache"),
               FIRESTAFF_CONFIG_PATH=str(config), SDL_VIDEODRIVER="dummy",
               SDL_AUDIODRIVER="dummy")
    command = [binary, "--debug", "--game", "theron", "--theron-native", region,
               "--data-dir", str(root), "--save", str(home / "probe.bram"),
               "--duration", "1"]
    try:
        run = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=60, check=False)
    except subprocess.TimeoutExpired:
        print(f"FAIL: {region} Modern 32:9 launch timed out", file=sys.stderr)
        return False
    handoff = ("presentation phase=game-handoff game=theron requested=v22 "
               "resolved=v22 framebuffer=3840x1080")
    clock = re.search(r"firestaff: theron-native-clock frame=1 master=([0-9]+)", run.stdout)
    if (run.returncode or handoff not in run.stdout or not clock or
            int(clock.group(1)) == 0 or "theron-native-session active=1" not in run.stdout or
            "native session stopped" in run.stdout):
        print(run.stdout[-8000:], file=sys.stderr)
        print(f"FAIL: {region} Modern 32:9 launch, exit={run.returncode}", file=sys.stderr)
        return False
    print(f"PASS: {region} normalized Modern 3840x1080 native launch")
    return True


def check_default_discovery(binary, region, archive, home):
    """Discover original media under the standard user data directory."""
    if os.name == "nt":
        return True  # Creating symlinks may require elevated privileges.
    home.mkdir()
    data = home / ".firestaff" / "data" / "theron"
    data.mkdir(parents=True)
    leaf = ("Dungeon-Master-Therons-Quest_TurboGrafx-CD_JA_Rev-1.zip"
            if region == "jp" else "Dungeon-Master-Therons-Quest_TurboGrafx-CD_EN.zip")
    (data / leaf).symlink_to(Path(archive).absolute())
    env = dict(os.environ, HOME=str(home), XDG_DATA_HOME=str(home / "data"),
               XDG_CONFIG_HOME=str(home / "config"), XDG_CACHE_HOME=str(home / "cache"),
               SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    for key in ("FIRESTAFF_DATA", "FIRESTAFF_CONFIG_PATH",
                "FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON"):
        env.pop(key, None)
    try:
        run = subprocess.run([binary, "--debug", "--game", "theron", "--duration", "2"],
                             env=env, text=True, stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, timeout=60, check=False)
    except subprocess.TimeoutExpired:
        print(f"FAIL: {region} default discovery timed out", file=sys.stderr)
        return False
    clock = re.search(r"firestaff: theron-native-clock frame=1 master=([0-9]+)", run.stdout)
    if (run.returncode or "theron-native-session active=1" not in run.stdout or
            "launch phase=game-handoff mode=direct game=theron" not in run.stdout or
            not clock or int(clock.group(1)) == 0 or "native session stopped" in run.stdout):
        print(run.stdout[-8000:], file=sys.stderr)
        print(f"FAIL: {region} default discovery, exit={run.returncode}", file=sys.stderr)
        return False
    print(f"PASS: {region} default user data discovery and direct native launch")
    return True


def main():
    # This suite exercises the instruction-level native machine. The default
    # US campaign has separate playthrough and presentation coverage.
    os.environ["FIRESTAFF_THERON_MACHINE"] = "1"
    if len(sys.argv) != 2:
        return 2
    roots = []
    for region, descriptor in (("jp", "FIRESTAFF_THERON_JP_CUE"),
                               ("us", "FIRESTAFF_THERON_US_CCD")):
        path = os.environ.get(f"FIRESTAFF_THERON_{region.upper()}_ZIP") or os.environ.get(descriptor)
        if path and not Path(path).is_file():
            print(f"FAIL: configured {region} native media is unavailable: {path}", file=sys.stderr)
            return 1
        if path and Path(path).is_file():
            root = Path(path).absolute()
            roots.append((region, root if region == "us" and root.suffix.lower() == ".ccd"
                          else root.parent))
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
        ccd = os.environ.get("FIRESTAFF_THERON_US_CCD")
        if ccd and Path(ccd).is_file():
            home = Path(tmp) / "us-explicit-ccd"
            home.mkdir()
            env = dict(os.environ, HOME=str(home), XDG_DATA_HOME=str(home / "data"),
                       XDG_CONFIG_HOME=str(home / "config"), XDG_CACHE_HOME=str(home / "cache"),
                       SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
            base = [sys.argv[1], "--debug", "--game", "theron", "--save",
                    str(home / "probe.bram"), "--data-dir", str(Path(ccd).absolute()),
                    "--duration", "2"]
            for region, accepted in (("us", True), ("jp", False)):
                try:
                    run = subprocess.run(base + ["--theron-native", region], env=env,
                                         text=True, stdout=subprocess.PIPE,
                                         stderr=subprocess.STDOUT, timeout=60, check=False)
                except subprocess.TimeoutExpired:
                    print("FAIL: explicit CCD timed out", file=sys.stderr)
                    return 1
                active = "firestaff: theron-native-session active=1" in run.stdout
                if ((accepted and (run.returncode or not active or
                                   "native session stopped" in run.stdout)) or
                    (not accepted and (run.returncode != 2 or active or
                                       "hash-verified Track 02" not in run.stdout))):
                    print(run.stdout[-8000:], file=sys.stderr)
                    print(f"FAIL: explicit US CCD as {region}, exit={run.returncode}", file=sys.stderr)
                    return 1
            print("PASS: explicit US CCD native launch and regional mismatch rejection")
            # Exercise case-sensitive sidecar names without copying original media.
            if os.name != "nt":
                upper = home / "upper"
                upper.mkdir()
                descriptor = Path(ccd).absolute()
                for suffix in ("ccd", "img", "sub"):
                    (upper / ("TQUS." + suffix.upper())).symlink_to(
                        descriptor.with_suffix("." + suffix))
                upper_cmd = [str(upper / "TQUS.CCD") if arg == str(descriptor) else arg
                             for arg in base]
                run = subprocess.run(upper_cmd + ["--theron-native", "us"], env=env,
                                     text=True, stdout=subprocess.PIPE,
                                     stderr=subprocess.STDOUT, timeout=60, check=False)
                if (run.returncode or "theron-native-session active=1" not in run.stdout or
                        "native session stopped" in run.stdout):
                    print(run.stdout[-8000:], file=sys.stderr)
                    print("FAIL: uppercase CloneCD sidecars", file=sys.stderr)
                    return 1
                print("PASS: uppercase CloneCD sidecars")
            mixed = home / "mixed"
            mixed.mkdir()
            descriptor = Path(ccd).absolute()
            (mixed / "TQUS.ccd").symlink_to(descriptor)
            (mixed / "TQUS.img").symlink_to(descriptor.with_suffix(".img"))
            (mixed / "TQUS.sub").write_bytes(b"")
            archive = os.environ.get("FIRESTAFF_THERON_US_ZIP")
            if archive and Path(archive).is_file():
                (mixed / "Dungeon-Master-Therons-Quest_TurboGrafx-CD_EN.zip").symlink_to(
                    Path(archive).absolute())
            invalid = [str(mixed / "TQUS.ccd") if arg == str(descriptor) else arg
                       for arg in base]
            run = subprocess.run(invalid + ["--theron-native", "us"], env=env,
                                 text=True, stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT, timeout=60, check=False)
            if (run.returncode != 2 or "theron-native-session active=1" in run.stdout or
                    "hash-verified Track 02" not in run.stdout):
                print(run.stdout[-8000:], file=sys.stderr)
                print("FAIL: invalid explicit CCD subchannel accepted or replaced", file=sys.stderr)
                return 1
            print("PASS: invalid explicit CCD subchannel rejected")
        for region, root in roots:
            archive = os.environ.get(f"FIRESTAFF_THERON_{region.upper()}_ZIP")
            if archive and not check_default_discovery(sys.argv[1], region, archive,
                                                        Path(tmp) / (region + "-discovery")):
                return 1
            if not check_modern_ultrawide(sys.argv[1], region, root,
                                          Path(tmp) / (region + "-modern")):
                return 1
            for debug in (False, True):
                home = Path(tmp) / (region + ("-debug" if debug else "-plain"))
                home.mkdir()
                env = dict(os.environ, HOME=str(home), XDG_DATA_HOME=str(home / "data"),
                           XDG_CONFIG_HOME=str(home / "config"), XDG_CACHE_HOME=str(home / "cache"),
                           SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
                probe = home / "runtime-probe.json"
                if debug:
                    env["FIRESTAFF_AUTOTEST_RUNTIME_PROBE_JSON"] = str(probe)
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
                if debug:
                    try:
                        native = json.loads(probe.read_text())["theronNative"]
                        valid = (native["session"] == 1 and native["snapshotValid"] == 1
                                 and native["cpuValid"] == 1 and native["phaseValid"] == 1
                                 and 0 <= native["pc"] <= 0xffff
                                 and 0 <= native["sp"] <= 0xff
                                 and not native["failed"]
                                 and (not native["gameplayReady"] or native["gameStarted"]))
                    except (OSError, ValueError, KeyError, TypeError):
                        valid = False
                    if not valid:
                        print(f"FAIL: {region} native runtime snapshot", file=sys.stderr)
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
            # The ordinary game launch must enter the native owner without
            # requiring the explicit regional diagnostic option.
            media = os.environ.get(f"FIRESTAFF_THERON_{region.upper()}_ZIP")
            if not media or not Path(media).is_file():
                media = os.environ.get("FIRESTAFF_THERON_JP_CUE" if region == "jp"
                                       else "FIRESTAFF_THERON_US_CCD")
            if media and Path(media).is_file():
                default_command = [sys.argv[1], "--debug", "--game", "theron",
                                   "--data-dir", str(Path(media).absolute()),
                                   "--save", str(home / "default.bram"), "--boot-probe"]
                try:
                    run = subprocess.run(default_command, env=env, text=True,
                                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                         timeout=60, check=False)
                except subprocess.TimeoutExpired:
                    print(f"FAIL: {region} default boot timed out", file=sys.stderr)
                    return 1
                if (run.returncode or "firestaff: theron-native-session active=1" not in run.stdout
                        or "FIRESTAFF BOOT PROBE READY: gameId=theron" not in run.stdout
                        or "native session stopped" in run.stdout):
                    print(run.stdout[-8000:], file=sys.stderr)
                    print(f"FAIL: {region} default native boot exit={run.returncode}", file=sys.stderr)
                    return 1
                print(f"PASS: {region} default native boot receipt")
    return 0


if __name__ == "__main__":
    sys.exit(main())
