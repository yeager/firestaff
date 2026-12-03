#!/usr/bin/env python3
"""Classify observed JP map-reader addresses against authenticated Akutuba data.

This diagnostic reports candidate byte/cell locations only. It never selects
an active map or assigns gameplay, collision, or rendering semantics.
"""

from __future__ import annotations

import argparse
import hashlib
import re
from pathlib import Path


TRACK02_MD5 = "b7afb338ad31be1025b53f9aff12d73a"
TRACK02_BYTES = 8_102_640
RAW_SECTOR_BYTES = 2352
USER_BYTES = 2048
USER_DATA_OFFSET = 16
USER_PREFIX_SECTORS = 225
DESCRIPTOR_OFFSET = 0x2991D
MAP_DATA_OFFSET = 0x29B03
MAP_ARRAY_LOGICAL_BASES = (0x6B03, 0x6B33, 0x6C2A, 0x6D6D)


def load_authentic_track02(path: Path) -> bytes:
    raw = path.read_bytes()
    if len(raw) != TRACK02_BYTES:
        raise ValueError("JP Track 02 size does not match the authenticated BIN")
    if hashlib.md5(raw).hexdigest() != TRACK02_MD5:
        raise ValueError("input is not the authenticated Japanese Rev. 1 Track 02 BIN")
    if len(raw) % RAW_SECTOR_BYTES:
        raise ValueError("Track 02 is not aligned to MODE1/2352 sectors")
    return raw


def user_data(raw: bytes) -> bytes:
    sectors = len(raw) // RAW_SECTOR_BYTES
    return b"".join(
        raw[index * RAW_SECTOR_BYTES + USER_DATA_OFFSET:
            index * RAW_SECTOR_BYTES + USER_DATA_OFFSET + USER_BYTES]
        for index in range(sectors)
    )


def parse_map_spans(raw: bytes) -> list[dict[str, int]]:
    projection = user_data(raw)
    base = USER_PREFIX_SECTORS * USER_BYTES
    descriptor = base + DESCRIPTOR_OFFSET
    if descriptor + 68 > len(projection):
        raise ValueError("Akutuba descriptor is outside authentic Track 02")
    dims = projection[descriptor:descriptor + 68]
    widths = [dims[i] + 1 for i in range(4)]
    heights = [dims[4 + i] + 1 for i in range(4)]
    cursor = base + MAP_DATA_OFFSET
    spans = []
    for map_index, (width, height) in enumerate(zip(widths, heights)):
        size = width * height
        spans.append({
            "map": map_index,
            "width": width,
            "height": height,
            "projection_start": cursor,
            "projection_end": cursor + size,
            "logical_start": MAP_ARRAY_LOGICAL_BASES[map_index],
            "logical_end": MAP_ARRAY_LOGICAL_BASES[map_index] + size,
        })
        cursor += size
    return spans


def classify_address(address: int, spans: list[dict[str, int]]) -> list[dict[str, int]]:
    found = []
    for span in spans:
        if span["logical_start"] <= address < span["logical_end"]:
            offset = address - span["logical_start"]
            height = span["height"]
            found.append({
                **span,
                "offset": offset,
                "x": offset // height,
                "y": offset % height,
            })
    return found


def analyze_trace(path: Path, spans: list[dict[str, int]]) -> dict[str, object]:
    counts = {span["map"]: 0 for span in spans}
    unmatched = 0
    ae66_rows = 0
    map0_rows = 0
    read_count = 0
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.startswith("map_array_read "):
            continue
        fields = dict(re.findall(r"([a-z0-9_]+)=([0-9a-fA-F]+)", line))
        try:
            address = int(fields["logical_address"], 16)
            pc = int(fields["pc"], 16)
        except (KeyError, ValueError):
            raise ValueError(f"malformed map_array_read row: {line[:160]}")
        read_count += 1
        if pc == 0xAE66:
            ae66_rows += 1
        candidates = classify_address(address, spans)
        if not candidates:
            unmatched += 1
            continue
        for candidate in candidates:
            counts[candidate["map"]] += 1
            if candidate["map"] == 0:
                map0_rows += 1
    return {
        "reads": read_count,
        "per_map": counts,
        "unmatched": unmatched,
        "ae66_reads": ae66_rows,
        "map0_reads": map0_rows,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("track02", type=Path, help="authenticated JP Rev. 1 Track 02 BIN")
    parser.add_argument("trace", nargs="*", type=Path, help="state-only movement context traces")
    args = parser.parse_args()
    try:
        raw = load_authentic_track02(args.track02)
        spans = parse_map_spans(raw)
        print(f"source=authentic-jp-track02 md5={TRACK02_MD5}")
        for span in spans:
            print(
                f"map_candidate={span['map']} dimensions={span['width']}x{span['height']} "
                f"logical=[{span['logical_start']:04x},{span['logical_end']:04x}) "
                f"projection=[{span['projection_start']:x},{span['projection_end']:x})"
            )
        for trace in args.trace:
            result = analyze_trace(trace, spans)
            print(
                f"trace={trace.name} reads={result['reads']} "
                f"map0={result['per_map'][0]} map1={result['per_map'][1]} "
                f"map2={result['per_map'][2]} map3={result['per_map'][3]} "
                f"ae66_reads={result['ae66_reads']} map0_reads={result['map0_reads']} "
                f"unmatched={result['unmatched']}"
            )
        print("boundary=static byte/cell candidates only; active map, pose, and tile semantics unproven")
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
