"""Compare CSB CDDA ZIP ranges with independent streaming ZIP hashes."""

import hashlib
import os
import re
import subprocess
import sys
import zipfile

SECTOR = 2352
CHUNK = 1024 * 1024


def cue_ranges(cue, image_size):
    image = re.search(r'^\s*FILE\s+"([^"]+)"\s+BINARY\s*$', cue, re.M | re.I)
    if not image or image_size % SECTOR:
        raise ValueError("Invalid image reference or raw sector alignment")
    tracks = []
    current = None
    for line in cue.splitlines():
        track = re.fullmatch(r'\s*TRACK\s+(\d+)\s+(\S+)\s*', line, re.I)
        index = re.fullmatch(r'\s*INDEX\s+(\d+)\s+(\d+):(\d+):(\d+)\s*', line, re.I)
        if track:
            current = int(track[1]) if track[2].upper() == "AUDIO" else None
        elif index and int(index[1]) == 1 and current is not None:
            minute, second, frame = map(int, index.groups()[1:])
            if second >= 60 or frame >= 75:
                raise ValueError("Invalid CUE time")
            tracks.append((current, ((minute * 60 + second) * 75 + frame) * SECTOR))
            current = None
    if [n for n, _ in tracks] != list(range(2, 32)):
        raise ValueError("Expected audio tracks 2 through 31")
    starts = [offset for _, offset in tracks] + [image_size]
    if any(a >= b for a, b in zip(starts, starts[1:])):
        raise ValueError("Invalid track boundaries")
    return image[1], {n: (starts[i], starts[i + 1]) for i, (n, _) in enumerate(tracks)}


def main():
    archive = os.environ.get("FIRESTAFF_CSB_FMTOWNS_ARCHIVE") or (
        sys.argv[2] if len(sys.argv) > 2 else ""
    )
    if not archive or not os.path.isfile(archive):
        print("SKIP: CSB FM Towns archive unavailable")
        return 77
    with zipfile.ZipFile(archive) as source:
        cues = [n for n in source.namelist() if n.lower().endswith(".cue")]
        if len(cues) != 1 or source.getinfo(cues[0]).file_size > 65536:
            raise ValueError("Expected one bounded CUE")
        cue = source.read(cues[0]).decode("ascii")
        image_match = re.search(r'^\s*FILE\s+"([^"]+)"\s+BINARY\s*$', cue, re.M | re.I)
        if not image_match:
            raise ValueError("Missing CUE image")
        image = image_match[1]
        images = [n for n in source.namelist() if n.rsplit("/", 1)[-1].lower() == image.lower()]
        if len(images) != 1:
            raise ValueError("Expected one matching image")
        size = source.getinfo(images[0]).file_size
        _, ranges = cue_ranges(cue, size)
        selected = {n: ranges[n] for n in (2, 31)}
        hashes = {n: hashlib.sha256() for n in selected}
        position = 0
        with source.open(images[0]) as stream:
            while chunk := stream.read(CHUNK):
                for n, (start, end) in selected.items():
                    lo, hi = max(start, position), min(end, position + len(chunk))
                    if lo < hi:
                        hashes[n].update(chunk[lo - position:hi - position])
                position += len(chunk)
        if position != size:
            raise ValueError("Incomplete image")
    for number, (start, end) in selected.items():
        digest = hashlib.sha256()
        length = 0
        with subprocess.Popen([sys.argv[1], archive, image, str(number)],
                              stdout=subprocess.PIPE) as probe:
            while chunk := probe.stdout.read(CHUNK):
                digest.update(chunk)
                length += len(chunk)
            status = probe.wait()
        if status or length != end - start or digest.digest() != hashes[number].digest():
            raise AssertionError(f"Track {number} range mismatch, status={status}, bytes={length}")
        print(f"PASS: track {number}, {length} bytes, SHA-256 {digest.hexdigest()}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
