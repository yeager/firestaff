#!/usr/bin/env python3
"""Join unique MENU.BPK row fragments to the authentic Load-panel NBG0 writes.

This verifies additional source-owned pixels in a retained Japanese retail
capture. It does not claim complete NBG0 ownership or admit a renderer.
"""

from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
import hashlib
from pathlib import Path

from analyze_nexus_load_nbg0_menu_trace import (
    DM_BIN_SHA256,
    NBG0_OFFSET,
    PANEL_HEIGHT,
    PANEL_WIDTH,
    PANEL_X,
    PANEL_Y,
    SH2_BASE,
    SH2_RAM_BASE,
    SOURCE_BYTES,
    SOURCE_OFFSET,
    WRITER_CALLER,
    WRITER_FRAME,
    WRITER_PC,
    VDP2_VRAM_BASE,
    menu_surface_dimensions,
    read_receipt,
    verify_nbg0_screenshot,
)
from analyze_nexus_vdp2_bitmap_source import (
    menu_surfaces,
    read_assets,
    ymir_bundle_frame,
)


MENU_BPK_SHA256 = "740ab2a864f04b89cddb172ce2560044fcc8c6a7f98ae2fe50461aa8da886636"
LOAD_SCREENSHOT_SHA256 = (
    "77a4b83a39692c3c3e9789e411452bea82e20ed714f411cf587c0bec60e5de26"
)
VISIBLE_WIDTH = 320
VISIBLE_HEIGHT = 224
VRAM_STRIDE = 512
MIN_UNIQUE_SOURCE_RUN = 8


@dataclass(frozen=True)
class SourceRowRun:
    y: int
    x: int
    length: int
    surface: str
    source_offset: int
    nonzero_pixels: int


@dataclass(frozen=True)
class RowJoinReceipt:
    capture_frame: int
    spans: tuple[SourceRowRun, ...]
    source_bytes: int
    nonzero_pixels: int
    sh2_pixels: int
    vdp2_bus_pixels: int
    visible_nbg0_pixels: int
    screenshot_pixels: int
    screenshot_sha256: str
    per_surface_pixels: tuple[tuple[str, int], ...]


def _unique_eight_byte_index(
        surfaces: list[tuple[str, bytes]]) -> dict[bytes, tuple[int, int]]:
    """Index eight-byte patterns that occur at one decoded BPK location only."""
    unique: dict[bytes, tuple[int, int]] = {}
    ambiguous: set[bytes] = set()
    for surface_index, (_name, pixels) in enumerate(surfaces):
        for offset in range(len(pixels) - MIN_UNIQUE_SOURCE_RUN + 1):
            key = pixels[offset:offset + MIN_UNIQUE_SOURCE_RUN]
            if key in ambiguous:
                continue
            location = (surface_index, offset)
            previous = unique.get(key)
            if previous is None:
                unique[key] = location
            elif previous != location:
                unique.pop(key, None)
                ambiguous.add(key)
    return unique


def _previously_owned_pixels() -> set[int]:
    """Exclude the already-receipted BPK[55] span and BPK[60] panel base."""
    covered = set(range(NBG0_OFFSET, NBG0_OFFSET + SOURCE_BYTES))
    for y in range(PANEL_HEIGHT):
        row = (PANEL_Y + y) * VRAM_STRIDE + PANEL_X
        covered.update(range(row, row + PANEL_WIDTH))
    return covered


def discover_source_rows(bitmap: bytes,
                         surfaces: list[tuple[str, bytes]]) -> tuple[SourceRowRun, ...]:
    """Find non-overlapping visible row runs with unique authentic BPK origins."""
    if len(bitmap) < VRAM_STRIDE * 256:
        raise ValueError("captured VDP2 VRAM is shorter than one 512x256 bitmap")
    index = _unique_eight_byte_index(surfaces)
    covered = _previously_owned_pixels()
    discovered: list[SourceRowRun] = []

    for y in range(VISIBLE_HEIGHT):
        row_offset = y * VRAM_STRIDE
        candidates: dict[int, tuple[int, int, int]] = {}
        for x in range(VISIBLE_WIDTH - MIN_UNIQUE_SOURCE_RUN + 1):
            destination = row_offset + x
            if destination in covered or bitmap[destination] == 0:
                continue
            location = index.get(bitmap[destination:
                                        destination + MIN_UNIQUE_SOURCE_RUN])
            if location is None:
                continue
            surface_index, source_offset = location
            source = surfaces[surface_index][1]
            limit = min(VISIBLE_WIDTH - x, len(source) - source_offset)
            length = MIN_UNIQUE_SOURCE_RUN
            while (length < limit and destination + length not in covered and
                   bitmap[destination + length] == source[source_offset + length]):
                length += 1
            if length >= MIN_UNIQUE_SOURCE_RUN:
                nonzero = sum(value != 0 for value in
                              source[source_offset:source_offset + length])
                candidates[x] = (length, surface_index, source_offset)

        # Select a maximum-coverage non-overlapping set. This avoids greedily
        # skipping a longer later run when two exact source matches overlap.
        best = [0] * (VISIBLE_WIDTH + 1)
        take = [False] * VISIBLE_WIDTH
        for x in range(VISIBLE_WIDTH - 1, -1, -1):
            best[x] = best[x + 1]
            candidate = candidates.get(x)
            if candidate:
                length = candidate[0]
                covered_length = length + best[min(VISIBLE_WIDTH, x + length)]
                if covered_length > best[x]:
                    best[x] = covered_length
                    take[x] = True

        x = 0
        while x < VISIBLE_WIDTH:
            candidate = candidates.get(x)
            if take[x] and candidate:
                length, surface_index, source_offset = candidate
                name, source = surfaces[surface_index]
                nonzero = sum(value != 0 for value in
                              source[source_offset:source_offset + length])
                discovered.append(SourceRowRun(
                    y, x, length, name, source_offset, nonzero))
                for offset in range(row_offset + x,
                                    row_offset + x + length):
                    covered.add(offset)
                x += length
            else:
                x += 1

    return tuple(discovered)


def _trace_bytes(value: int, width: int) -> bytes:
    if width == 1:
        return bytes((value,))
    if width in (2, 4):
        return value.to_bytes(width, "big")
    raise ValueError(f"unsupported Ymir memory-write width {width}")


def _source_pixel_map(spans: tuple[SourceRowRun, ...],
                      surfaces: list[tuple[str, bytes]]) -> dict[int, int]:
    sources = dict(surfaces)
    expected: dict[int, int] = {}
    for span in spans:
        pixels = sources[span.surface]
        source = pixels[span.source_offset:span.source_offset + span.length]
        if len(source) != span.length:
            raise ValueError("source row extends beyond its decoded BPK surface")
        destination = span.y * VRAM_STRIDE + span.x
        for index, value in enumerate(source):
            target = destination + index
            previous = expected.get(target)
            if previous is not None and previous != value:
                raise ValueError("overlapping BPK row joins disagree on NBG0 bytes")
            expected[target] = value
    return expected


def _verify_writer_traces(capture: Path,
                          expected: dict[int, int]) -> tuple[int, int]:
    nonzero = {offset: value for offset, value in expected.items() if value != 0}
    sh2_receipt = read_receipt(
        capture / "sh2-vdp2-write-trace-bundle.txt",
        "ymir-sh2-vdp2-write-trace-bundle-v1")
    if (sh2_receipt.get("trace_file_complete") != "1" or
            sh2_receipt.get("master_dropped") != "0" or
            sh2_receipt.get("slave_dropped") != "0"):
        raise ValueError("SH-2 VDP2 write trace is incomplete or dropped rows")
    sh2_path = capture / sh2_receipt.get(
        "trace_file", "sh2-vdp2-write-trace.csv")
    sh2_matches: set[int] = set()
    sh2_rows = 0
    with sh2_path.open(encoding="ascii", newline="") as stream:
        for row in csv.DictReader(stream):
            sh2_rows += 1
            if (row.get("sh2") != "master" or
                    int(row["vdp1_frame"]) != WRITER_FRAME or
                    int(row["pc"], 16) != WRITER_PC or
                    int(row["caller_target"], 16) != 0x060230D2):
                continue
            stack = {int(value, 16)
                     for value in row["caller_stack_targets"].split("|")}
            if WRITER_CALLER not in stack:
                continue
            address = int(row["address"], 16)
            for index, value in enumerate(_trace_bytes(
                    int(row["value"], 16), int(row["width"]))):
                offset = address + index - VDP2_VRAM_BASE
                if offset in nonzero and nonzero[offset] == value:
                    sh2_matches.add(offset)
    if sh2_rows != int(sh2_receipt.get("trace_rows", "-1")):
        raise ValueError("SH-2 trace row count differs from its capture receipt")
    if sh2_matches != set(nonzero):
        raise ValueError(
            "retail MENU.BPK blitter did not write every discovered nonzero row pixel: "
            f"{len(sh2_matches)}/{len(nonzero)}")

    bus_receipt = read_receipt(
        capture / "vdp2-memory-write-bundle.txt",
        "ymir-vdp2-memory-write-bundle-v1")
    if (bus_receipt.get("bundle_complete") != "1" or
            bus_receipt.get("trace_file_complete") != "1" or
            bus_receipt.get("trace_dropped_total") != "0" or
            bus_receipt.get("current_vdp1_frame_index") != "659"):
        raise ValueError("VDP2 memory-write trace is incomplete or dropped rows")
    bus_path = capture / bus_receipt.get(
        "trace_file", "vdp2-memory-write-trace.csv")
    bus_matches: set[int] = set()
    bus_rows = 0
    with bus_path.open(encoding="ascii", newline="") as stream:
        for row in csv.DictReader(stream):
            bus_rows += 1
            if (row.get("memory") != "VRAM" or
                    int(row["vdp1_frame"]) != WRITER_FRAME):
                continue
            address = int(row["address"], 16)
            for index, value in enumerate(_trace_bytes(
                    int(row["value"], 16), int(row["width"]))):
                offset = address + index
                if offset in nonzero and nonzero[offset] == value:
                    bus_matches.add(offset)
    if bus_rows != int(bus_receipt.get("trace_rows", "-1")):
        raise ValueError("VDP2 bus trace row count differs from its capture receipt")
    if bus_matches != set(nonzero):
        raise ValueError(
            "VDP2 bus trace misses discovered nonzero row pixels: "
            f"{len(bus_matches)}/{len(nonzero)}")
    return len(sh2_matches), len(bus_matches)


def analyze(capture: Path, cue: Path, screenshot: Path) -> RowJoinReceipt:
    regions, capture_frame, byte_order = ymir_bundle_frame(capture)
    if capture_frame != 659:
        raise ValueError("capture is not the retained Japanese Load-panel frame 659")
    registers = regions["vdp2-regs"]
    if (byte_order != "big" or
            int.from_bytes(registers[0x20:0x22], "big") != 0x0007 or
            int.from_bytes(registers[0x28:0x2a], "big") != 0x0013):
        raise ValueError("capture does not contain the expected NBG0 Load-panel state")

    assets = read_assets(None, cue, {"DM.BIN", "MENU.BPK"})
    if hashlib.sha256(assets["DM.BIN"]).hexdigest() != DM_BIN_SHA256:
        raise ValueError("CUE does not contain the authenticated Japanese DM.BIN")
    menu_bpk = assets["MENU.BPK"]
    if hashlib.sha256(menu_bpk).hexdigest() != MENU_BPK_SHA256:
        raise ValueError("CUE does not contain the authenticated Japanese MENU.BPK")
    screenshot_hash = hashlib.sha256(screenshot.read_bytes()).hexdigest()
    if screenshot_hash != LOAD_SCREENSHOT_SHA256:
        raise ValueError("screenshot is not the retained frame-659 Load-panel capture")
    surfaces, palette = menu_surfaces(menu_bpk)
    dimensions = menu_surface_dimensions(menu_bpk)
    if (len(surfaces) != 162 or dimensions.get("MENU.BPK[55]") is None or
            dimensions.get("MENU.BPK[57]") is None or
            dimensions.get("MENU.BPK[58]") is None or
            dimensions.get("MENU.BPK[72]") is None):
        raise ValueError("authenticated MENU.BPK surface table is incomplete")

    wram_hi = (capture / "wram-hi.bin").read_bytes()
    code_offset = WRITER_PC - SH2_BASE
    ram_offset = WRITER_PC - SH2_RAM_BASE
    writer_code = assets["DM.BIN"][code_offset:code_offset + 32]
    if (len(writer_code) != 32 or writer_code[:2] != bytes.fromhex("2410") or
            ram_offset < 0 or ram_offset + 32 > len(wram_hi) or
            wram_hi[ram_offset:ram_offset + 32] != writer_code):
        raise ValueError("frame writer opcode is not bound to retail DM.BIN")
    dispatch_offset = 0x060292C8 - SH2_BASE
    if int.from_bytes(assets["DM.BIN"][dispatch_offset:dispatch_offset + 4],
                      "big") != 0x060230D2:
        raise ValueError("DM.BIN menu dispatch does not target the captured row writer")

    bitmap = regions["vdp2-vram"]
    spans = discover_source_rows(bitmap, surfaces)
    if not spans:
        raise ValueError("no unique source-owned MENU.BPK row fragments found")
    expected = _source_pixel_map(spans, surfaces)
    for offset, value in expected.items():
        if bitmap[offset] != value:
            raise ValueError(
                "discovered MENU.BPK row does not match captured NBG0 VRAM")
    sh2_pixels, bus_pixels = _verify_writer_traces(capture, expected)
    screenshot_receipt = verify_nbg0_screenshot(
        capture, regions, screenshot, capture_frame, palette)
    visible_pixels, screenshot_pixels, _indices, _static_palette_matches, \
        _palette_entries, screenshot_hash = screenshot_receipt
    per_surface: dict[str, int] = {}
    for span in spans:
        per_surface[span.surface] = (
            per_surface.get(span.surface, 0) + span.nonzero_pixels)
    return RowJoinReceipt(
        capture_frame=capture_frame,
        spans=spans,
        source_bytes=len(expected),
        nonzero_pixels=sum(value != 0 for value in expected.values()),
        sh2_pixels=sh2_pixels,
        vdp2_bus_pixels=bus_pixels,
        visible_nbg0_pixels=visible_pixels,
        screenshot_pixels=screenshot_pixels,
        screenshot_sha256=screenshot_hash,
        per_surface_pixels=tuple(sorted(per_surface.items())),
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path,
                        help="retained Ymir frame-659 trace and VDP bundle")
    parser.add_argument("--cue", required=True, type=Path,
                        help="authenticated Japanese Nexus retail CUE")
    parser.add_argument("--screenshot", required=True, type=Path,
                        help="same-state 640x448 Load-panel screenshot")
    args = parser.parse_args()
    try:
        receipt = analyze(args.capture, args.cue, args.screenshot)
    except (KeyError, OSError, TypeError, ValueError, UnicodeError) as error:
        print(f"NEXUS_LOAD_NBG0_MENU_ROWS_INVALID: {error}")
        return 1

    print(f"capture_frame={receipt.capture_frame}")
    print(f"unique_menu_bpk_row_spans={len(receipt.spans)}")
    print(f"unique_menu_bpk_source_bytes={receipt.source_bytes}")
    print(f"nonzero_menu_bpk_source_pixels={receipt.nonzero_pixels}")
    print(f"matched_sh2_blitter_pixels={receipt.sh2_pixels}/{receipt.nonzero_pixels}")
    print(f"matched_vdp2_bus_pixels={receipt.vdp2_bus_pixels}/{receipt.nonzero_pixels}")
    print(f"visible_nbg0_screenshot_pixels={receipt.visible_nbg0_pixels}")
    print(f"screenshot_subpixels_matched={receipt.screenshot_pixels}")
    print(f"screenshot_sha256={receipt.screenshot_sha256}")
    for surface, count in receipt.per_surface_pixels:
        print(f"{surface}_nonzero_source_pixels={count}")
    for span in receipt.spans:
        print(f"source_row={span.surface}+0x{span.source_offset:x} "
              f"destination={span.x},{span.y} bytes={span.length} "
              f"nonzero={span.nonzero_pixels}")
    print("full_screen_composition=unbound")
    print("semantic_admission=blocked")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
