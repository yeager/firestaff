#!/usr/bin/env python3
"""Check the ordered cold JP writer/gate receipt from the private probe."""
import argparse
from pathlib import Path


def fields(line):
    return dict(item.split("=", 1) for item in line.split() if "=" in item)


def verify(writes_path, gates_path):
    lines = Path(writes_path).read_text().splitlines()
    gates = Path(gates_path).read_text().splitlines()
    assert lines[0].startswith("source=mednafen-pce-fast-main-ram-target-write-v2 ")
    assert gates[0] == "source=mednafen-pce-fast-theron-stage-gate-v1"
    writes = [fields(line) for line in lines[1:]]
    reads = [fields(line) for line in gates[1:]]
    assert len(reads) == 2
    assert [(r["pc"], r["enabled"], r["busy"], r["da"], r["seed"])
            for r in reads] == [
        ("cb9a", "01", "00", "00", "4229"),
        ("cbe4", "01", "00", "00", "1a62"),
    ]
    assert all(r["bank"] == "6a" and r["frame"] == "4232" for r in reads)
    relevant = [w for w in writes if int(w["frame"]) >= 4225]
    actual = [(w["frame"], w["writer_pc"], w["logical_address"], w["value"])
              for w in relevant]
    assert actual == [
        ("4225", "4650", "28b9", "42"),
        ("4225", "465a", "28ba", "29"),
        ("4225", "465d", "28bb", "29"),
        ("4229", "421d", "00da", "00"),
        ("4232", "ddaf", "2df7", "01"),
        ("4232", "466d", "28b9", "e8"),
        ("4232", "4675", "28ba", "84"),
        ("4232", "466d", "28b9", "1a"),
        ("4232", "4675", "28ba", "62"),
        ("4232", "cbfd", "2df9", "01"),
        ("4232", "cc00", "00da", "01"),
        ("4233", "cd8c", "2df9", "00"),
    ]
    assert [int(w["sequence"]) for w in writes] == list(range(len(writes)))
    for w in relevant:
        assert int(w["physical_address"], 16) == 0x1f0000 + (
            int(w["logical_address"], 16) & 0x1fff)
        assert w["mpr1"] == "f8"
    assert relevant[4]["writer_physical_pc"] == "0dddaf"
    assert relevant[5]["writer_code_bytes"].startswith("8db928")
    assert relevant[6]["writer_code_bytes"].startswith("8dba28")
    assert relevant[9]["writer_code_bytes"].startswith("8df92d")
    return len(relevant)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("writes")
    parser.add_argument("gates")
    args = parser.parse_args()
    print(f"PASS: {verify(args.writes, args.gates)} ordered cold JP writes")
