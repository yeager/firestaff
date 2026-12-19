"""Verify the cold-boot elapsed clock and the empty-party guard in retail SH-2."""
import csv
import hashlib
import io
import os
from pathlib import Path
import sys

FILES = {
    "sh2-memory-write-trace.csv": "703852062de7fe5aac765b14a1d24d4e28010d1a50186637092fcc66367b7983",
    "sh2-memory-write-trace-bundle.txt": "e48c57c77d862c0fc1ed07b3efa68beb29214b239d8c95bd908d7a1ba219233c",
    "wram-hi.bin": "6ab23799fefd12f1eacf7f81e7fbd70463a93705e806c645ec93fee9fb717dd4",
}
DM_SHA = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"


def main():
    capture = os.environ.get("FIRESTAFF_NEXUS_COLD_CLOCK_DUMP_DIR")
    data = os.environ.get("FIRESTAFF_NEXUS_DATA_DIR")
    if not capture or not data:
        print("SKIP: cold clock capture and retail data are required")
        return 77
    paths = {name: Path(capture) / name for name in FILES}
    paths["DM.BIN"] = Path(data) / "DM.BIN"
    if not all(path.is_file() for path in paths.values()):
        print("SKIP: cold clock evidence unavailable")
        return 77
    contents = {name: path.read_bytes() for name, path in paths.items()}
    for name, digest in {**FILES, "DM.BIN": DM_SHA}.items():
        if hashlib.sha256(contents[name]).hexdigest() != digest:
            raise ValueError(f"Unexpected evidence hash: {name}")
    receipt = dict(line.split("=", 1) for line in
                   contents["sh2-memory-write-trace-bundle.txt"].decode().splitlines()
                   if "=" in line)
    for key, value in {"bundle_complete": "1", "trace_file_complete": "1",
                       "master_dropped": "0", "slave_dropped": "0",
                       "trace_rows": "2200"}.items():
        if receipt.get(key) != value:
            raise ValueError(f"Incomplete clock trace: {key}")
    dm = contents["DM.BIN"]
    # The caller loads the elapsed delta and calls 060366b8. Its first
    # write adds that delta to 06080958. A zero party count skips the
    # subsequent party-stat branch at 060366f8..06036702.
    for offset, code in {
        0xd78: "54f1d24a420b0009a0360009",
        0xea0: "06080098060366b8",
        0x267cc: "0608095806080090",
        0x266b8: "2fe6e0442fd66d43de432fc62fb62fa62f962f864f224f12d43e634233dc2432",
    }.items():
        expected = bytes.fromhex(code)
        if dm[offset:offset + len(expected)] != expected:
            raise ValueError(f"Unexpected retail code at {offset:#x}")
    if dm[0x266f8:0x26702] != bytes.fromhex("62e122288b01a1450009"):
        raise ValueError("Unexpected party-count guard")
    rows = list(csv.DictReader(io.StringIO(contents["sh2-memory-write-trace.csv"].decode())))
    if len(rows) != 2200:
        raise ValueError("Unexpected trace length")
    for frame, row in enumerate(rows):
        if (row["sh2"] != "master" or row["origin"] != "cpu" or row["width"] != "4" or
            int(row["vdp1_frame"]) != frame or int(row["instruction_pc"], 0) != 0x60366d6 or
            int(row["caller_return_address"], 0) != 0x6010d80 or
            int(row["caller_target"], 0) != 0x60366b8 or int(row["address"], 0) != 0x6080958 or
            int(row["value"], 0) != 0x8c5 + frame):
            raise ValueError(f"Unexpected elapsed clock write at frame {frame}")
    ram = contents["wram-hi.bin"]
    word = lambda offset: int.from_bytes(ram[offset:offset + 2], "big")
    longword = lambda offset: int.from_bytes(ram[offset:offset + 4], "big")
    if (word(0x80090), longword(0x80994), longword(0x4b8f0), longword(0x80958)) != (
            0, 0, 0, 0x115c):
        raise ValueError("Unexpected empty-party clock state")
    print("PASS: 2200 elapsed-clock increments with empty-party stat state unchanged")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
