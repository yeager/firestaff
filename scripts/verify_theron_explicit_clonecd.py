#!/usr/bin/env python3
"""Exercise explicit Theron US CloneCD selection with original ZIP members in memfd."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import zipfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", type=Path, required=True)
    parser.add_argument("--zip", type=Path, required=True)
    parser.add_argument("--scratch", type=Path, required=True)
    args = parser.parse_args()
    if not hasattr(os, "memfd_create") or not Path("/proc/self/fd").is_dir():
        parser.error("Linux memfd and procfs are required")
    args.scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="theron-ccd-", dir=args.scratch) as tmp:
        root = Path(tmp)
        fds = []
        try:
            with zipfile.ZipFile(args.zip) as archive:
                sizes = {"ccd": 3611, "img": 417971568, "sub": 17060064}
                for extension, size in sizes.items():
                    member = "Dungeon Master - Theron's Quest (USA)." + extension
                    if archive.getinfo(member).file_size != size:
                        raise ValueError(f"Unexpected original member size for {extension}")
                    fd = os.memfd_create("theron-us-" + extension, os.MFD_CLOEXEC)
                    fds.append(fd)
                    with archive.open(member) as src:
                        with os.fdopen(os.dup(fd), "wb") as dst:
                            shutil.copyfileobj(src, dst, 1024 * 1024)
                    (root / ("TQUS." + extension)).symlink_to(
                        f"/proc/{os.getpid()}/fd/{fd}")
            env = dict(os.environ, HOME=str(root), XDG_DATA_HOME=str(root / "data"),
                       XDG_CONFIG_HOME=str(root / "config"), XDG_CACHE_HOME=str(root / "cache"),
                       SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
            def launch(ccd, region, accepted, mouse=False):
                command = [str(args.executable.resolve()), "--debug", "--game", "theron",
                           "--save", str(root / "probe.bram"), "--data-dir", str(ccd),
                           "--duration", "2", "--theron-native", region]
                if mouse:
                    command.append("--theron-native-mouse")
                result = subprocess.run(command, env=env, text=True, stdout=subprocess.PIPE,
                                        stderr=subprocess.STDOUT, timeout=90)
                active = "theron-native-session active=1" in result.stdout
                ok = (result.returncode == 0 and active and
                      "native session stopped" not in result.stdout) if accepted else (
                      result.returncode == 2 and not active and
                      "hash-verified Track 02" in result.stdout)
                if not ok:
                    raise RuntimeError(f"{ccd.name} as {region}: exit {result.returncode}\n"
                                       + result.stdout[-8000:])
            missing = subprocess.run(
                [str(args.executable.resolve()), "--theron-native-mouse"], env=env,
                text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=30)
            if missing.returncode != 2 or "--theron-native-mouse requires" not in missing.stdout:
                raise RuntimeError("Physical mouse option accepted without a native edition")
            launch(root / "TQUS.ccd", "us", True)
            launch(root / "TQUS.ccd", "us", True, mouse=True)
            launch(root / "TQUS.ccd", "jp", False)
            upper = root / "upper"
            upper.mkdir()
            for extension in ("ccd", "img", "sub"):
                (upper / ("TQUS." + extension.upper())).symlink_to(root / ("TQUS." + extension))
            launch(upper / "TQUS.CCD", "us", True)
            invalid = root / "invalid"
            invalid.mkdir()
            for extension in ("ccd", "img"):
                (invalid / ("TQUS." + extension)).symlink_to(root / ("TQUS." + extension))
            (invalid / "TQUS.sub").write_bytes(b"")
            (invalid / "Dungeon-Master-Therons-Quest_TurboGrafx-CD_EN.zip").symlink_to(
                args.zip.resolve())
            launch(invalid / "TQUS.ccd", "us", False)
            print("PASS: explicit US CloneCD, mouse option, region rejection, uppercase sidecars, invalid SUB with sibling ZIP")
        finally:
            for fd in fds:
                os.close(fd)


if __name__ == "__main__":
    main()
