#!/usr/bin/env python3
"""Verify the authentic Nexus MENU.BPK PALT load and CRAM transfer."""

from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
import hashlib
from pathlib import Path
import re

from analyze_nexus_vdp2_bitmap_source import read_assets


JP_CUE_SHA256 = "878b3bc223bb56e99626dbaa2946d17fb349a2a67a10cd4423742d8ab30b8699"
MENU_BPK_SHA256 = "740ab2a864f04b89cddb172ce2560044fcc8c6a7f98ae2fe50461aa8da886636"
PALT_SHA256 = "8d0ba5e1a88c2ea9c9d546c38f540ab984212393132d4f778281cb2f6c192f92"
WRAM_LO_SHA256 = "af206e44b6270d1aebb104e5e67e78930012a8f2a7e0d26514b0ac1ffe84c8cb"
CLEAR_DISASSEMBLY_SHA256 = "6028ba2a4fc8c84152fa1457b71e8e9d8ad809e6c7b84be432d261f12cd48f2f"

PALT_HEADER_ADDRESS = 0x00242358
PALT_SOURCE_ADDRESS = 0x00242364
PALT_BYTES = 512
PALT_WORDS = PALT_BYTES // 2
CRAM_ADDRESS = 0x05F00000
CRAM_FRAME = 535


@dataclass(frozen=True)
class CaptureBundle:
    rows: list[dict[str, str]]
    metadata: dict[str, str]


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def read_bundle(capture: Path, bundle_name: str, trace_name: str,
                expected_format: str) -> CaptureBundle:
    bundle_path = capture / bundle_name
    trace_path = capture / trace_name
    if not bundle_path.is_file() or not trace_path.is_file():
        raise ValueError(f"missing {bundle_name} or {trace_name} in {capture}")
    metadata: dict[str, str] = {}
    for line in bundle_path.read_text(encoding="utf-8").splitlines():
        if "=" in line:
            key, value = line.split("=", 1)
            metadata[key] = value
    if metadata.get("format") != expected_format:
        raise ValueError(f"unexpected trace format in {bundle_name}")
    if (metadata.get("bundle_complete") != "1" or
            metadata.get("trace_file_complete") != "1" or
            metadata.get("master_dropped") != "0" or
            metadata.get("slave_dropped") != "0"):
        raise ValueError(f"{bundle_name} is incomplete or reports dropped rows")
    with trace_path.open(newline="", encoding="utf-8") as source:
        rows = list(csv.DictReader(source))
    if int(metadata.get("trace_rows", "-1")) != len(rows):
        raise ValueError(f"{trace_name} row count does not match its receipt")
    return CaptureBundle(rows, metadata)


def number(row: dict[str, str], key: str) -> int:
    value = row[key]
    return int(value, 16) if value.startswith("0x") else int(value)


def require_range(bundle: CaptureBundle, begin: int, end: int) -> None:
    actual_begin = int(bundle.metadata["address_begin"], 16)
    actual_end = int(bundle.metadata["address_end_exclusive"], 16)
    if (actual_begin, actual_end) != (begin, end):
        raise ValueError(
            f"unexpected trace address range {actual_begin:#x}..{actual_end:#x}")


def require_two_pass_addresses(rows: list[dict[str, str]], address_key: str,
                               base: int, width: int,
                               items_per_pass: int = PALT_WORDS) -> None:
    expected = [base + index * width
                for _ in range(2) for index in range(items_per_pass)]
    actual = [number(row, address_key) for row in rows]
    if actual != expected:
        raise ValueError(
            f"expected two ordered complete passes from {base:#x}; "
            f"found {len(actual)} rows")


def _read_palt(menu_bpk: bytes) -> bytes:
    chunk = menu_bpk[-524:]
    if len(chunk) != 524 or chunk[:4] != b"PALT":
        raise ValueError("authenticated MENU.BPK does not end in a PALT chunk")
    if int.from_bytes(chunk[4:8], "big") != 524:
        raise ValueError("MENU.BPK PALT chunk size changed")
    if int.from_bytes(chunk[8:12], "big") != PALT_WORDS:
        raise ValueError("MENU.BPK PALT word count changed")
    return chunk[12:]


def _trace_rows(rows: list[dict[str, str]], *, pc: int,
                caller_return: int, caller_target: int,
                address_key: str, address_begin: int,
                address_end: int) -> list[dict[str, str]]:
    return [row for row in rows
            if number(row, "pc") == pc
            and number(row, "caller_return_address") == caller_return
            and number(row, "caller_target") == caller_target
            and address_begin <= number(row, address_key) < address_end]


def analyze(cue: Path, source_capture: Path, transfer_capture: Path,
            frame_capture: Path) -> dict[str, str]:
    cue_bytes = cue.read_bytes()
    cue_sha = sha256(cue_bytes)
    if cue_sha != JP_CUE_SHA256:
        raise ValueError("CUE is not the authenticated Japanese retail disc")
    assets = read_assets(None, cue, {"MENU.BPK"})
    menu_bpk = assets["MENU.BPK"]
    if sha256(menu_bpk) != MENU_BPK_SHA256:
        raise ValueError("CUE MENU.BPK does not match the authenticated retail member")
    palt = _read_palt(menu_bpk)
    if sha256(palt) != PALT_SHA256:
        raise ValueError("MENU.BPK PALT payload hash changed")

    source_wram_path = source_capture / "wram-lo.bin"
    transfer_wram_path = transfer_capture / "wram-lo.bin"
    frame_wram_path = frame_capture / "wram-lo.bin"
    source_wram = source_wram_path.read_bytes()
    transfer_wram = transfer_wram_path.read_bytes()
    frame_wram = frame_wram_path.read_bytes()
    if (sha256(source_wram) != WRAM_LO_SHA256 or
            sha256(transfer_wram) != WRAM_LO_SHA256 or
            sha256(frame_wram) != WRAM_LO_SHA256 or
            source_wram != transfer_wram or source_wram != frame_wram):
        raise ValueError("coldboot captures do not share the authenticated WRAM-L image")
    if len(source_wram) != 0x100000:
        raise ValueError("WRAM-L snapshot has an unexpected size")
    header_offset = PALT_HEADER_ADDRESS - 0x00200000
    payload_offset = PALT_SOURCE_ADDRESS - 0x00200000
    header = source_wram[header_offset:payload_offset]
    if header != b"PALT\x00\x00\x02\x0c\x00\x00\x01\x00":
        raise ValueError("WRAM-L PALT record header or payload size changed")
    source_palt = source_wram[payload_offset:payload_offset + PALT_BYTES]
    if len(source_palt) != PALT_BYTES:
        raise ValueError("WRAM-L PALT payload is truncated")

    source_writes = read_bundle(
        source_capture, "sh2-memory-write-trace-bundle.txt",
        "sh2-memory-write-trace.csv", "ymir-sh2-memory-write-trace-bundle-v1")
    require_range(source_writes, PALT_HEADER_ADDRESS, 0x00242564)
    source_copy = _trace_rows(
        source_writes.rows, pc=0x0601E2AE,
        caller_return=0x06028700, caller_target=0x0601E1B2,
        address_key="address", address_begin=PALT_SOURCE_ADDRESS,
        address_end=PALT_SOURCE_ADDRESS + PALT_BYTES)
    if len(source_copy) != PALT_BYTES * 2:
        raise ValueError("retail CD transfer did not write the full PALT payload twice")
    if any(number(row, "width") != 1 for row in source_copy):
        raise ValueError("retail PALT CD transfer contains a non-byte write")
    require_two_pass_addresses(source_copy, "address", PALT_SOURCE_ADDRESS, 1,
                               PALT_BYTES)
    if bytes(number(row, "value") for row in source_copy[:PALT_BYTES]) != palt:
        raise ValueError("first WRAM copy pass does not equal authentic MENU.BPK PALT")
    if bytes(number(row, "value") for row in source_copy[PALT_BYTES:]) != palt:
        raise ValueError("second WRAM copy pass does not equal authentic MENU.BPK PALT")

    clears = [row for row in source_writes.rows
              if number(row, "pc") == 0x06028744
              and number(row, "caller_return_address") == 0x06010F80
              and number(row, "caller_target") == 0x060286A4
              and number(row, "address") == PALT_SOURCE_ADDRESS + 26
              and number(row, "width") == 2
              and number(row, "value") == 0]
    if len(clears) != 2:
        raise ValueError("retail loader no longer clears PALT word 0x0d twice")
    copy_indexes = [i for i, row in enumerate(source_writes.rows)
                    if number(row, "pc") == 0x0601E2AE
                    and number(row, "caller_return_address") == 0x06028700
                    and number(row, "caller_target") == 0x0601E1B2
                    and PALT_SOURCE_ADDRESS <= number(row, "address")
                    < PALT_SOURCE_ADDRESS + PALT_BYTES]
    clear_indexes = [i for i, row in enumerate(source_writes.rows)
                     if number(row, "pc") == 0x06028744
                     and number(row, "address") == PALT_SOURCE_ADDRESS + 26]
    if not (copy_indexes[PALT_BYTES - 1] < clear_indexes[0]
            < copy_indexes[PALT_BYTES] and
            copy_indexes[-1] < clear_indexes[1]):
        raise ValueError("PALT zero-word stores are not ordered after each CD copy")
    disassembly_path = source_capture / "palt-clear-disassembly.txt"
    disassembly = disassembly_path.read_text(encoding="utf-8")
    if sha256(disassembly.encode()) != CLEAR_DISASSEMBLY_SHA256:
        raise ValueError("PALT loader disassembly is not the retained verified file")
    if (not re.search(r"^\s*602873e:\s+73 1a\s+add\s+#26,r3\s*$",
                      disassembly, re.MULTILINE) or
            not re.search(r"^\s*6028744:\s+23 d1\s+mov\.w\s+r13,@r3\s*$",
                          disassembly, re.MULTILINE)):
        raise ValueError("disassembly no longer binds the 26-byte PALT word clear")

    reads = read_bundle(
        transfer_capture, "sh2-memory-read-trace-bundle.txt",
        "sh2-memory-read-trace.csv", "ymir-sh2-memory-read-trace-bundle-v1")
    writes = read_bundle(
        transfer_capture, "sh2-memory-write-trace-bundle.txt",
        "sh2-memory-write-trace.csv", "ymir-sh2-memory-write-trace-bundle-v1")
    require_range(reads, PALT_HEADER_ADDRESS, 0x00242564)
    require_range(writes, CRAM_ADDRESS, 0x05F01000)
    palt_reads = _trace_rows(
        reads.rows, pc=0x060856E8,
        caller_return=0x06028A40, caller_target=0x0603893A,
        address_key="address", address_begin=PALT_SOURCE_ADDRESS,
        address_end=PALT_SOURCE_ADDRESS + PALT_BYTES)
    if len(palt_reads) != PALT_WORDS * 2:
        raise ValueError("SH-2 source-read trace does not contain two complete copy passes")
    if any(number(row, "width") != 2 for row in palt_reads):
        raise ValueError("PALT source-read trace contains a non-word read")
    require_two_pass_addresses(palt_reads, "address", PALT_SOURCE_ADDRESS, 2)

    cram_writes = _trace_rows(
        writes.rows, pc=0x060856EC,
        caller_return=0x06028A40, caller_target=0x0603893A,
        address_key="address", address_begin=CRAM_ADDRESS,
        address_end=CRAM_ADDRESS + PALT_BYTES)
    if len(cram_writes) != PALT_WORDS * 2:
        raise ValueError("SH-2 trace does not contain two complete PALT-to-CRAM writes")
    if any(number(row, "width") != 2 for row in cram_writes):
        raise ValueError("PALT-to-CRAM trace contains a non-word write")
    require_two_pass_addresses(cram_writes, "address", CRAM_ADDRESS, 2)
    source_words = [int.from_bytes(source_palt[i:i + 2], "big")
                    for i in range(0, PALT_BYTES, 2)]
    cram_values = [number(row, "value") for row in cram_writes]
    if cram_values[:PALT_WORDS] != source_words or cram_values[PALT_WORDS:] != source_words:
        raise ValueError("CRAM values do not copy the final WRAM-L PALT payload")

    frame_writes = read_bundle(
        frame_capture, "sh2-vdp2-write-trace-bundle.txt",
        "sh2-vdp2-write-trace.csv", "ymir-sh2-vdp2-write-trace-bundle-v1")
    require_range(frame_writes, 0x05E00000, 0x05F01000)
    # Keep the address predicate explicit to avoid admitting adjacent CRAM tables.
    frame_535 = [row for row in frame_writes.rows
                 if number(row, "vdp1_frame") == CRAM_FRAME
                 and number(row, "pc") == 0x060856EC
                 and number(row, "caller_return_address") == 0x06028A40
                 and number(row, "caller_target") == 0x0603893A
                 and CRAM_ADDRESS <= number(row, "address") < CRAM_ADDRESS + PALT_BYTES]
    if len(frame_535) != PALT_WORDS:
        raise ValueError("frame 535 does not contain the complete 256-word CRAM upload")
    expected_addresses = [CRAM_ADDRESS + 2 * index for index in range(PALT_WORDS)]
    if [number(row, "address") for row in frame_535] != expected_addresses:
        raise ValueError("frame-535 CRAM destinations are not one ordered PALT table")
    expected_values = source_words
    if [number(row, "value") for row in frame_535] != expected_values:
        raise ValueError("frame-535 CRAM values differ from the authentic WRAM PALT")

    retail_words = [int.from_bytes(palt[i:i + 2], "big")
                    for i in range(0, PALT_BYTES, 2)]
    mismatches = [i for i, (retail, loaded) in
                  enumerate(zip(retail_words, source_words)) if retail != loaded]
    if mismatches != [13] or retail_words[13] != 0xFC00 or source_words[13] != 0:
        raise ValueError("retail PALT-to-runtime difference changed from cleared word 0x0d")

    return {
        "cue_sha256": cue_sha,
        "menu_bpk_sha256": sha256(menu_bpk),
        "palt_sha256": sha256(palt),
        "wram_lo_sha256": sha256(source_wram),
        "source_copy_passes": "2",
        "source_copy_bytes_per_pass": str(PALT_BYTES),
        "source_copy_matches_retail": "512/512 bytes per pass",
        "loader_clear": "PALT word 0x0d at 0x0024237e; two traced zero stores",
        "loader_clear_disassembly": "add #26,r3; mov.w r13,@r3",
        "palt_reads": "2 complete ordered 256-word passes at 0x060856e8",
        "cram_writes": "2 complete ordered 256-word passes at 0x060856ec",
        "frame_535_cram_upload": "256/256 ordered words match final WRAM-L PALT",
        "retail_palette_match": "255/256 words; only word 0x0d is intentionally cleared",
        "renderer_permitted": "0",
        "scope": "source and CRAM upload verified; menu composition and renderer admission remain open",
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--japanese-cue", type=Path, required=True)
    parser.add_argument("--source-capture", type=Path, required=True,
                        help="Authentic CD-to-WRAM PALT trace package")
    parser.add_argument("--transfer-capture", type=Path, required=True,
                        help="Authentic SH-2 PALT read and CRAM write package")
    parser.add_argument("--frame-capture", type=Path, required=True,
                        help="Frame-tagged authentic SH-2/VDP2 write package")
    parser.add_argument("--receipt", type=Path,
                        help="Optional path for a plain-text verification receipt")
    args = parser.parse_args()
    try:
        result = analyze(args.japanese_cue, args.source_capture,
                         args.transfer_capture, args.frame_capture)
    except (OSError, KeyError, ValueError, csv.Error) as exc:
        parser.error(str(exc))
    rendered = "\n".join(f"{key}={value}" for key, value in result.items()) + "\n"
    if args.receipt:
        args.receipt.parent.mkdir(parents=True, exist_ok=True)
        args.receipt.write_text(rendered, encoding="utf-8")
    print(rendered, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
