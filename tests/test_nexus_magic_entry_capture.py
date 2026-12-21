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
    "handler-writes/dumps/sh2-memory-write-trace.csv": "a0105d667524162f38e6be4fecf94d4f1c5d4fbbf379c0fa33b7debbb82fd42a",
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
    writes = rows("handler-writes/dumps/sh2-memory-write-trace.csv")
    addresses = (0x798dc, 0x798e0, 0x79b18, 0x79afc, 0x79ae8)
    initial = [struct.unpack_from(">I", before, address)[0] for address in addresses]
    entry = [r for r in writes if int(r["caller_target"], 0) == 0x602a106]
    exit_ = [r for r in writes if int(r["caller_target"], 0) == 0x602a1cc]
    assert len(entry) == 5 and len(exit_) == 6
    entry_object = next(int(r["value"], 0) for r in entry
                        if int(r["address"], 0) == 0x6079afc)
    auxiliary = struct.unpack_from(">I", before, 0x7985c)[0]
    result = subprocess.check_output(
        [sys.argv[1], dm, str(previous), str(current), str(enable), str(active),
         *map(str, initial), str(entry_object), str(auxiliary)], text=True).splitlines()
    assert result[2] == "21 0 0 1886", result
    # The dispatcher reads/writes @(3,R8), after the handler returns.
    assert image[0x778:0x78a] == bytes.fromhex(
        "8483a005c97fd263420b00098483cb80a1fa")
    assert image[0x78a:0x78c] == bytes.fromhex("8083")
    # Entry installs the callback and clears bit 4 of the allocated object.
    assert image[0x1a136:0x1a142] == bytes.fromhex("e0600436e3ef624222392422")
    # Resolve the entry handler's allocation call and its delay slot from
    # the retail instructions. The returned object is owned by the allocator.
    def literal(offset, register):
        instruction = struct.unpack_from(">H", image, offset)[0]
        assert instruction >> 12 == 0xd and (instruction >> 8) & 15 == register
        address = ((offset + 4) & ~3) + (instruction & 255) * 4
        return struct.unpack_from(">I", image, address)[0]

    assert literal(0x1a118, 2) == 0x0608009c
    assert literal(0x1a11a, 3) == 0x06036b58
    assert image[0x1a11c:0x1a120] == bytes.fromhex("430b6422")
    assert literal(0x1a120, 4) == 0x0604b780
    assert image[0x1a122:0x1a124] == bytes.fromhex("e703")
    assert literal(0x1a124, 6) == 0x0602a242
    assert literal(0x1a128, 2) == 0x06032650
    assert image[0x1a12a:0x1a130] == bytes.fromhex("420be5006403")
    assert literal(0x1a130, 3) == 0x0602a0f4
    assert struct.unpack_from(">I", image, 0x1a1b8)[0] == 0x0602a0f4
    assert image[0x1a0f4:0x1a106] == bytes.fromhex(
        "4f22e600d327e501430be4154f26000be001")
    assert struct.unpack_from(">I", image, 0x1a198)[0] == 0x06024288
    context = int(regs[0]["r8"], 0)
    assert 0x06000000 <= context <= 0x060ffffc
    projected = subprocess.check_output(
        [sys.argv[1], "--ram", str(entry_object), str(context)], input=before)
    assert len(projected) == 2 * len(before)
    for index, line in enumerate(result[:2]):
        expected = bytearray(before)
        values = list(map(int, line.split()[1:]))
        for address, value in zip(addresses, values):
            struct.pack_into(">I", expected, address, value)
        flag = context - 0x06000000 + 3
        expected[flag] = (expected[flag] | 0x80) if index == 0 else (expected[flag] & 0x7f)
        obj = entry_object - 0x06000000
        old_flags = struct.unpack_from(">I", expected, obj)[0]
        struct.pack_into(">I", expected, obj, old_flags & ~0x10)
        struct.pack_into(">I", expected, obj + 0x60, 0x0602a0f4)
        assert projected[index * len(before):(index + 1) * len(before)] == expected
    for line, label, trace in ((result[0], "enter", entry), (result[1], "exit", exit_)):
        words = line.split()
        assert words[0] == label
        actual = list(map(int, words[1:]))
        expected = {}
        for row in trace:
            expected[int(row["address"], 0)] = int(row["value"], 0)
        assert actual == [expected[0x6000000 + address] for address in addresses], (actual, expected)
    print("Y press, queue record and retail dispatch target agree")
    return 0


if __name__ == "__main__":
    sys.exit(main())
