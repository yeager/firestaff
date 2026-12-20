"""Compare the source decoder with six authenticated paired Ymir captures."""
from array import array
import csv
import hashlib
import io
import os
from pathlib import Path
import struct
import subprocess
import sys
import tarfile

CAPTURES = (
    ("a-capture", "3d6872f8a8beed31602068a4d4947ce685e171235b48f71f5b6bbffd0690dcc3", 0x68d40, 273, 67),
    ("diag-up-right-a-capture", "648625e2d61f122fdbd33c35bbda096e79ce5b24074b5f60e3ab45032c348175", 0x68b80, 285, 73),
    ("right-a-capture", "b33ac894d74471b008832a6e8bf1a39a45ff2ce71e25dece41f2d5160f75c467", 0x689c0, 291, 85),
    ("diag-down-right-a-capture", "7a8e3c8423d67b2f59da3628406643236f7fa22d3157ad422f2e2bb2b337c094", 0x68800, 285, 97),
    ("down-a-capture", "c898b58eb6da2b0885e9e1d74466adb7ee89f9bc89acecffb38d9778abba16d6", 0x68640, 273, 103),
    ("diag-down-left-a-capture", "7eee3d5b680c641888f17a35ab8a50a78d0cdb96a8879f86b9864a9f61e21919", 0x68480, 261, 97),
)


def main():
    menu = os.environ.get("FIRESTAFF_NEXUS_MAGIC_MENU_BPK")
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_SURFACE_EVIDENCE")
    if len(sys.argv) != 2 or not menu or not root:
        return 77
    if not Path(menu).is_file() or not Path(root).is_dir():
        return 77
    menu_bytes = Path(menu).read_bytes()
    if hashlib.sha256(menu_bytes).hexdigest() != (
        "740ab2a864f04b89cddb172ce2560044fcc8c6a7f98ae2fe50461aa8da886636"
    ):
        raise SystemExit("Expected the Japanese retail MENU.BPK")
    for selection, (name, digest, address, x, y) in enumerate(CAPTURES):
        archive = Path(root) / (name + ".tar.gz")
        if not archive.is_file():
            raise SystemExit(f"Missing capture: {name}")
        if hashlib.sha256(archive.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Capture identity mismatch: {name}")
        with tarfile.open(archive, "r:gz") as capture:
            def read_dump(filename):
                matches = [p for p in capture.getnames() if p.endswith("/dumps/" + filename)]
                if len(matches) != 1:
                    raise SystemExit(f"Missing or ambiguous dump: {filename}")
                return capture.extractfile(matches[0]).read()

            vram = read_dump("vdp1-vram.bin")
            vdp2_vram = read_dump("vdp2-vram.bin")
            ram = read_dump("wram-hi.bin")
            framebuffer = read_dump("vdp1-fbs.bin")
            cram = read_dump("vdp2-cram.bin")
            registers = read_dump("vdp2-registers.bin")
            trace = list(csv.DictReader(io.StringIO(read_dump("vdp1-command-trace.csv").decode())))
        commands = [r for r in trace if r["index"] == "88"]
        if not commands:
            raise SystemExit(f"No selected command: {name}")
        command = commands[-1]
        word = lambda i: int(command["word" + str(i)], 0)
        if (word(0) != 0x1501 or word(4) * 8 != address
                or (word(6), word(7)) != (x, y)
                or (word(8), word(9)) != (0x18, 0x18)
                or ram[0x7fba0 + 0x3e] != 0xda + selection):
            raise SystemExit(f"Unexpected selected command or composer: {name}")
        decoded = subprocess.check_output([sys.argv[1], menu, str(selection)])
        if len(decoded) != 224 or decoded != vram[address:address + 224]:
            raise SystemExit(f"Decoded source differs from VDP1 VRAM: {name}")
        joined = subprocess.check_output(
            [sys.argv[1], "--palette", menu, str(selection)],
            input=cram + registers[:0x120])
        palette = struct.unpack(">256H", joined)
        used = set(decoded) - {0}
        for index, value in enumerate(palette):
            expected = struct.unpack_from(">H", menu_bytes, len(menu_bytes) - 512 + 2 * index)[0]
            actual = struct.unpack_from(">H", cram, 2 * index)[0]
            if value != (expected if index in used else 0) or (index in used and value != actual):
                raise SystemExit(f"Palette join mismatch: {name}, index {index}")
        def hit(x, y):
            return subprocess.check_output(
                [sys.argv[1], "--hit", str(x), str(y)], text=True).split()

        # The selected 24x24 sprite and the two control sprites establish
        # the same centers as the unselected 16x14 ring sprites.
        if hit(x + 12, y + 12) != ["1", str(selection)]:
            raise SystemExit(f"Selected sprite center did not hit: {name}")
        for slot in (6, 7):
            control = next(r for r in trace if r["frame"] == commands[-1]["frame"]
                           and r["index"] == str(78 + slot))
            cx = int(control["word6"], 0) + 8
            cy = int(control["word7"], 0) + 8
            if hit(cx, cy) != ["1", str(slot)]:
                raise SystemExit(f"Control sprite center did not hit: {name}")
        for px, py in ((-1, 0), (320, 224), (285, 97), (291, 82)):
            if hit(px, py) != ["0", "99"]:
                raise SystemExit("Outside or ambiguous pointer should be rejected")
        if hit(285, 71) != ["1", "0"]:
            raise SystemExit("Pointer radius boundary should be accepted")
        # Command 88 is a scaled sprite with zoom point 5. The word
        # framebuffer is 512 pixels wide even in the 320-pixel display mode.
        command = struct.pack(">16H", *(word(i) for i in range(16))).hex()
        raster = subprocess.check_output(
            [sys.argv[1], "--raster", menu, str(selection), command], input=vram)
        words_and_owners = array("H")
        words_and_owners.frombytes(raster)
        count = 320 * 224
        if len(words_and_owners) != count * 2:
            raise SystemExit("Invalid raster output size")
        words, owners = words_and_owners[:count], words_and_owners[count:]
        if not any(owner == 88 for owner in owners):
            raise SystemExit(f"Empty scaled sprite: {name}")
        mismatches = []
        for pos, owner in enumerate(owners):
            if owner != 88:
                continue
            x, y = pos % 320, pos // 320
            expected = struct.unpack_from(">H", framebuffer, (y * 512 + x) * 2)[0]
            if words[pos] != expected:
                mismatches.append((x, y, words[pos], expected))
        if mismatches:
            raise SystemExit(f"Scaled VDP1 word mismatch: {name}: "
                             f"{len(mismatches)} pixels, first {mismatches[:4]}")
        ring_commands = []
        for command_index in (*range(79, 86), 88):
            row = next(r for r in trace if r["frame"] == commands[-1]["frame"]
                       and r["index"] == str(command_index))
            ring_commands.append(struct.pack(">16H", *(int(row["word" + str(i)], 0)
                                                       for i in range(16))))
        ring = subprocess.check_output(
            [sys.argv[1], "--ring", menu, str(selection)],
            input=vram + b"".join(ring_commands) + cram + registers[:0x120])
        ring_words = array("H")
        ring_words.frombytes(ring)
        if len(ring_words) != count * 2:
            raise SystemExit("Invalid ring output size")
        composed = subprocess.check_output(
            [sys.argv[1], "--compose", menu, str(selection)])
        if composed != ring:
            raise SystemExit(f"Source-composed ring differs from command replay: {name}")
        owners = ring_words[count:]
        if len(set(owners) - {65535}) != 8:
            raise SystemExit(f"Missing ring draw: {name}")
        mismatches = []
        for pos, owner in enumerate(owners):
            if owner == 65535:
                continue
            x, y = pos % 320, pos // 320
            expected = struct.unpack_from(">H", framebuffer, (y * 512 + x) * 2)[0]
            if ring_words[pos] != expected:
                mismatches.append((x, y, ring_words[pos], expected))
        if mismatches:
            raise SystemExit(f"Ring VDP1 word mismatch: {name}: "
                             f"{len(mismatches)} pixels, first {mismatches[:4]}")
        subprocess.run([sys.argv[1], "--scene", menu, str(selection)],
                       input=vdp2_vram + cram + registers[:0x120] + framebuffer,
                       stdout=subprocess.PIPE, check=True)
    rejected = subprocess.run([sys.argv[1], menu, "6"], check=False)
    if rejected.returncode != 1:
        raise SystemExit("Invalid selection was not rejected cleanly")
    print("Six retail Magic surfaces match paired Ymir VDP1 source bytes")


if __name__ == "__main__":
    sys.exit(main())
