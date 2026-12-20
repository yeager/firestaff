"""Verify the gameplay Y press and dispatch against paired Ymir captures."""
import csv
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys

DM_SHA = "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124"
FILES = {
    "toggle/dumps/sh2-memory-write-trace.csv": "3fdc6cb8579c706b1d6d173d13fb7656f261640716c822153652db60b0aab600",
    "toggle/dumps/smpc-input-trace.csv": "7a73353ded73ea7d1246f301cf92bfeade64733e62e1ce03669c56e1149d89fc",
    "fast-control/dumps/sh2-memory-write-trace.csv": "a5dee5f06f69926e7d13209cea60fbc1ae2bdaab92d64bb7e6dc31ba319c2f34",
    "fast-control/dumps/smpc-input-trace.csv": "90df29814c7563e025c61d12629848071f099e453e92b37a4d2cb4113e771674",
    "fast-y/dumps/sh2-memory-write-trace.csv": "996345a3a3159a893c20e3377d8d37a1bb9745d8eed74953636915da5ab81e99",
    "fast-y/dumps/smpc-input-trace.csv": "19702cba91ccc84dd280d2799ee0d3b8c6f33930f1b6c5a7949ff88dccc3f57e",
    "dispatch/dumps/sh2-memory-read-trace.csv": "a7c0f41fa1cee342a7b028a2d0862949a18e292e36a1e7ed3506dce67ead7a10",
    "dispatch/dumps/sh2-memory-read-register-snapshots.csv": "21c4b4a898ab25a44672b9e7439bb894a2f1718c4a51f35b1a71196209f8a29b",
}


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_ENTRY_EVIDENCE")
    dm = os.environ.get("FIRESTAFF_NEXUS_MAGIC_COMPOSER_DM")
    if len(sys.argv) != 2 or not root or not dm or not Path(dm).is_file():
        return 77
    root = Path(root)
    if any(not (root / name).is_file() for name in FILES):
        return 77
    for name, digest in FILES.items():
        if hashlib.sha256((root / name).read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Capture identity mismatch: {name}")
    image = Path(dm).read_bytes()
    if hashlib.sha256(image).hexdigest() != DM_SHA:
        raise SystemExit("Retail DM.BIN identity mismatch")

    def rows(name):
        with (root / name).open(newline="") as stream:
            return list(csv.DictReader(stream))

    control = rows("fast-control/dumps/sh2-memory-write-trace.csv")
    writes = rows("fast-y/dumps/sh2-memory-write-trace.csv")
    assert not control
    observed = [(int(r["address"], 0), int(r["value"], 0)) for r in writes]
    assert observed[:4] == [(0x6079814, 1), (0x60797b0, 21),
                            (0x60797b4, 0), (0x60797b8, 0)]
    assert int(writes[1]["instruction_pc"], 0) == 0x60242c8
    pads = rows("fast-y/dumps/smpc-input-trace.csv")
    previous, current = (int(pads[i]["value0"]) for i in (5, 6))
    assert previous ^ current == 0x20 and previous & 0x20 and not current & 0x20
    reads = rows("dispatch/dumps/sh2-memory-read-trace.csv")
    regs = rows("dispatch/dumps/sh2-memory-read-register-snapshots.csv")
    assert len(reads) == len(regs) == 1
    assert int(reads[0]["instruction_pc"], 0) == 0x6010298
    assert int(reads[0]["address"], 0) == 0x60102da
    assert int(regs[0]["r0"], 0) == 0x60102b4
    assert 2 + int(regs[0]["r1"], 0) // 2 == 21
    pointer = struct.unpack_from(">I", image, 0x3adc4 + 4 * 21)[0]
    offset = pointer - 0x6010000
    assert image[offset:offset + 11] == b"EV_GO_SPELL"
    toggles = rows("toggle/dumps/sh2-memory-write-trace.csv")
    assert [(int(r["caller_target"], 0), int(r["value"], 0)) for r in toggles] == [
        (0x602a106, 1), (0x602a1cc, 0)]
    assert [int(r["vdp1_frame"]) for r in toggles] == [6, 12]
    before = (root / "fast-control/dumps/wram-hi.bin").read_bytes()
    after = (root / "fast-y/dumps/wram-hi.bin").read_bytes()
    assert hashlib.sha256(before).hexdigest() == "88df09e24d69acf2f4673502ae10e298e903a1e766ab78853f7d7e0467061023"
    assert hashlib.sha256(after).hexdigest() == "3588d5f64f00699ef8069c01335a3a5fb754307d016b2b8b5eb4b771f39a52a1"
    enable = struct.unpack_from(">H", before, 0x80090)[0]
    assert enable and struct.unpack_from(">I", before, 0x79ae8)[0] == 0
    active = struct.unpack_from(">I", after, 0x79ae8)[0]
    assert active
    assert struct.unpack_from(">II", image, 0x908) == (0x602a1cc, 0x602a106)
    result = subprocess.check_output(
        [sys.argv[1], dm, str(previous), str(current), str(enable), str(active)],
        text=True).strip()
    assert result == "21 0 0 1886", result
    print("Y press, queue record and retail dispatch target agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
