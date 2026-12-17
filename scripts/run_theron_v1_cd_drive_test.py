#!/usr/bin/env python3
"""Run the native CD drive test against the original JP disc layout."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import subprocess
import tempfile
import wave

def frames(text):
    m, s, f = map(int, text.split(":"))
    if s >= 60 or f >= 75:
        raise ValueError("Invalid CUE time")
    return (m * 60 + s) * 75 + f

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--test", required=True, type=Path)
    parser.add_argument("--scratch", required=True, type=Path)
    parser.add_argument("--kind", choices=("drive", "host", "launch", "toc"), default="drive")
    args = parser.parse_args()
    cue = Path(os.environ.get("FIRESTAFF_THERON_JP_CUE", ""))
    track = Path(os.environ.get("FIRESTAFF_THERON_TRACK02_JP_RAW", ""))
    if not cue.is_file() or not track.is_file():
        return 77
    if hashlib.md5(cue.read_bytes()).hexdigest() != "72aeb5deb8410c34af802ea73aa88f38":
        raise ValueError("Unrecognized JP CUE")
    track_md5 = hashlib.md5(track.read_bytes()).hexdigest()
    if track_md5 != "b7afb338ad31be1025b53f9aff12d73a":
        raise ValueError("Unrecognized JP Track 02 BIN")
    entries = []
    for line in cue.read_text().splitlines():
        fields = line.strip().split()
        if not fields:
            continue
        if fields[0] == "FILE":
            name = fields[1].strip('"')
        elif fields[0] == "TRACK":
            entries.append([int(fields[1]), fields[2], name, 0, None])
        elif fields[0] == "PREGAP":
            entries[-1][3] = frames(fields[1])
        elif fields[:2] == ["INDEX", "01"]:
            entries[-1][4] = frames(fields[2])
    if len(entries) != 19:
        raise ValueError("Unexpected track count")
    rows, position = [], 0
    for number, mode, name, pregap, index in entries:
        path = cue.parent / name
        if not path.is_file():
            return 77
        if index != 0:
            raise ValueError("Unsupported CUE index")
        position += pregap
        rows.append((number, 0 if mode == "AUDIO" else 4, position))
        if mode == "AUDIO":
            with wave.open(str(path), "rb") as audio:
                if (audio.getnchannels(), audio.getsampwidth(), audio.getframerate()) != (2, 2, 44100):
                    raise ValueError("Unexpected CD audio format")
                position += audio.getnframes() // 588
        elif mode == "MODE1/2048":
            if path.stat().st_size % 2048:
                raise ValueError("Incomplete data sector")
            position += path.stat().st_size // 2048
        else:
            raise ValueError("Unsupported CUE track mode")
    track19 = cue.parent / entries[-1][2]
    args.scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.scratch) as temporary:
        toc_path = Path(temporary) / "disc.toc"
        toc = toc_path.open("w")
        toc.write(f"{len(rows)} {position}\n")
        for row in rows:
            toc.write("%d %d %d\n" % row)
        toc.close()
        command = [str(args.test), str(track), track_md5]
        if args.kind == "toc":
            command += [str(track19), "f9f069a5e489b91207f3156059b756f1", str(cue), str(toc_path)]
            result = subprocess.run(command).returncode
            if result:
                return result
            original = cue.read_bytes()
            cases = [
                original.replace(b"FILE TQJP01.wav", b"FILE ../media/TQJP01.wav", 1),
                original.replace(b"FILE TQJP01.wav", b"FILE /etc/passwd", 1),
                original.replace(b"TRACK 01 AUDIO", b"TRACK 01 AUDIO\n    PREGAP 00:00:00\n    PREGAP 00:00:00", 1),
                original.replace(b"TRACK 01 AUDIO", b"TRACK 01 MODE1/2048", 1),
                original.replace(b"INDEX 01 00:00:00", b"INDEX 00 00:00:00", 1),
                original.replace(b"TRACK 01 AUDIO", b"TRACK 01 AUDIO\n    FLAGS PRE", 1),
                original.replace(b"FILE TQJP01.wav WAVE", b'FILE "TQJP01.wav WAVE', 1),
                original + b"\0", original + b" " * 65536,
            ]
            with tempfile.TemporaryDirectory(dir=args.scratch) as directory:
                for i, bad in enumerate(cases):
                    if bad == original:
                        raise ValueError("Invalid negative CUE test")
                    path = Path(directory) / f"invalid-{i}.cue"
                    path.write_bytes(bad)
                    result = subprocess.run(command[:5] + ["--reject", str(path), str(cue.parent)]).returncode
                    if result:
                        return result
            return 0
        if args.kind == "launch":
            command += [str(track19), "f9f069a5e489b91207f3156059b756f1", str(toc_path)]
        else:
            command.append(str(toc_path))
            if args.kind == "drive":
                command.append(str(track19))
        return subprocess.run(command).returncode

if __name__ == "__main__":
    raise SystemExit(main())
