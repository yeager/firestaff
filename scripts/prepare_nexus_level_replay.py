#!/usr/bin/env python3
"""Prepare an isolated Saturn disc replay that routes LEV01 to retail LEV08."""
import argparse
import hashlib
from pathlib import Path
import re
import shutil
import struct

LEV08_SHA256 = "21a06d258a2ab5a0a32336599fd190217775cff0c94d94ade31c918fd4d86db7"


def sector(stream, number):
    stream.seek(number * 2352 + 16)
    data = stream.read(2048)
    if len(data) != 2048:
        raise ValueError("Truncated Mode 1 sector")
    return data


def prepare(cue, output):
    text = cue.read_text(encoding="ascii")
    tracks = re.findall(r'^FILE "([^"]+)" BINARY\s*$', text, re.MULTILINE)
    if not tracks or any(Path(name).name != name for name in tracks):
        raise ValueError("Expected local binary tracks in the cue")
    if len(set(tracks)) != len(tracks) or not re.search(r'TRACK 01 MODE1/2352', text):
        raise ValueError("Expected a Mode 1 first track")
    track = cue.parent / tracks[0]
    with track.open("rb") as stream:
        pvd = sector(stream, 16)
        if pvd[:7] != b"\x01CD001\x01":
            raise ValueError("Invalid ISO primary volume descriptor")
        root = int.from_bytes(pvd[158:162], "little")
        size = int.from_bytes(pvd[166:170], "little")
        directory = b"".join(sector(stream, n) for n in range(root, root + (size + 2047) // 2048))
        records = {}
        pos = 0
        while pos < size:
            length = directory[pos]
            if not length:
                pos = (pos // 2048 + 1) * 2048
                continue
            if length < 34 or pos % 2048 + length > 2048 or pos + length > size:
                raise ValueError("Invalid ISO directory record")
            record = directory[pos:pos + length]
            name = record[33:33 + record[32]]
            records[name] = (pos, int.from_bytes(record[2:6], "little"),
                             int.from_bytes(record[10:14], "little"))
            pos += length
        original = records[b"LEV01.DGN;1"]
        target = records[b"LEV08.DGN;1"]
        if original[0] % 2048 + 18 > 2048:
            raise ValueError("Directory fields cross a sector boundary")
        data = b"".join(sector(stream, n) for n in
                        range(target[1], target[1] + (target[2] + 2047) // 2048))[:target[2]]
        if hashlib.sha256(data).hexdigest() != LEV08_SHA256:
            raise ValueError("LEV08 retail identity differs")
    for name in tracks:
        if not (cue.parent / name).is_file():
            raise ValueError("Missing track " + name)
    output.mkdir(parents=True, exist_ok=False)
    shutil.copyfile(track, output / track.name)
    offset = (root + original[0] // 2048) * 2352 + 16 + original[0] % 2048 + 2
    with (output / track.name).open("r+b") as stream:
        stream.seek(offset)
        stream.write(struct.pack("<I", target[1]) + struct.pack(">I", target[1]) +
                     struct.pack("<I", target[2]) + struct.pack(">I", target[2]))
    for name in tracks[1:]:
        (output / name).symlink_to((cue.parent / name).resolve())
    shutil.copyfile(cue, output / cue.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cue", type=Path)
    parser.add_argument("output", type=Path, help="new directory for the diagnostic copy")
    args = parser.parse_args()
    prepare(args.cue.resolve(), args.output.resolve())
