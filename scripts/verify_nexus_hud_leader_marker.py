#!/usr/bin/env python3
"""Verify the retail Nexus leader sprite against captured VDP1 and native screenshots."""
import argparse
import hashlib
from pathlib import Path
import struct

from PIL import Image
from analyze_nexus_menu_bpk_vdp1_snapshot_join import entries, RETAIL_MENU_BPK_SHA256
from analyze_nexus_vdp1_command_sequence import command_transition
from verify_nexus_stabg_native_leaders import CAPTURES

CAPTURE_HASHES = {
    "vdp1-vram.bin": "0a13d5b3c14b62ef30fe60a62cdaaa28249f2a21bad6b8b4dcaea19ca979b62a",
    "vdp1-fbs.bin": "430eb5a08a4070a16780afc139174040859474e67d32fc3529512f090afe9af3",
    "vdp2-cram.bin": "e7185cd727ece6c38ba3e711b76c180e45b52e1ab5cde2258ab95ce0bd9f42e8",
    "screenshot.png": CAPTURES[2][0],
    "retail-jp-menu.bpk": RETAIL_MENU_BPK_SHA256["Japanese"],
}


def checked(path, expected):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"Unexpected SHA-256: {path}")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("slots", type=Path)
    parser.add_argument("fourth", type=Path)
    parser.add_argument("--regions", type=Path,
                        help="Directory with English/French BPK and DM.BIN files")
    args = parser.parse_args()
    data = {name: checked(args.capture / name, digest)
            for name, digest in CAPTURE_HASHES.items()}
    menu = data["retail-jp-menu.bpk"]
    _, width, height, pixels = next(row for row in entries(menu) if row[0] == 144)
    if (width, height) != (16, 41):
        raise ValueError("Unexpected sprite dimensions")
    vram, fb, cram = (data[n] for n in ("vdp1-vram.bin", "vdp1-fbs.bin", "vdp2-cram.bin"))
    palette = [int.from_bytes(menu[-512 + i*2:len(menu)-510+i*2], "big") for i in range(256)]
    for index in set(pixels) - {0}:
        if cram[index*2:index*2+2] != palette[index].to_bytes(2, "big"):
            raise ValueError(f"Unmatched CRAM index {index}")

    offset, ret, visited, matches = 0, None, set(), []
    while offset is not None and (offset, ret) not in visited and len(visited) < 4096:
        visited.add((offset, ret))
        words = struct.unpack_from(">16H", vram, offset)
        ctrl, link, pmod, colr, src, size, x, y = words[:8]
        if not (ctrl & 0x4000) and (ctrl & 15) == 0 and size == 0x0229:
            start = src << 3
            if (vram[start:start+len(pixels)] == pixels and
                    (pmod & 0x38) == 0x20 and colr == 0x6000 and (x, y) == (192, 4)):
                matches.append(offset)
        offset, ret = command_transition(offset, ctrl, link, ret)
    if matches != [0xcd80]:
        raise ValueError(f"Unexpected sprite commands: {matches}")

    for slot, (digest, _) in enumerate(CAPTURES):
        if slot == 3:
            path = args.fourth
        else:
            paths = list((args.slots / f"slot{slot}").glob("*.png"))
            if len(paths) != 1:
                raise ValueError(f"Expected one screenshot for slot {slot}")
            path = paths[0]
        checked(path, digest)
        with Image.open(path) as image:
            if image.size != (640, 448):
                raise ValueError("Unexpected screenshot dimensions")
            image = image.convert("RGB")
            count = 0
            for i, index in enumerate(pixels):
                if not index:
                    continue
                x, y = 64 + 64*slot + i % width, 4 + i // width
                color = tuple(((palette[index] >> s) & 31) << 3 for s in (0, 5, 10))
                if image.getpixel((2*x+1, 2*y+1)) != color:
                    raise ValueError(f"Screenshot mismatch at slot {slot}, {x}, {y}")
                if slot == 2:
                    pos = 0x40000 + 2*(y*512+x)
                    if int.from_bytes(fb[pos:pos+2], "big") != (0x6000 | index):
                        raise ValueError(f"VDP1 framebuffer mismatch at {x}, {y}")
                count += 1
            if count != 431:
                raise ValueError(f"Unexpected opaque pixel count {count}")
        print(f"PASS slot {slot}: {count} source pixels")
    print("PASS VDP1 command 0xcd80, source entry 144 and CRAM")
    if args.regions:
        expected = {
            "English": ("e118b99ae895bbc8333a60da25842e20bf4f1d9b7faa0675d005cca625b3a03f", 431),
            "French": ("353b31a7261d8309c1894cbd8b48b3983a21e50b6633a39ffb8a75d11b98c67e", 302),
        }
        for region, (sprite_hash, opaque) in expected.items():
            package = checked(args.regions / f"{region}.bpk", RETAIL_MENU_BPK_SHA256[region])
            checked(args.regions / f"{region}-DM.BIN",
                    "3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124")
            _, w, h, sprite = next(row for row in entries(package) if row[0] == 144)
            if ((w, h) != (16, 41) or hashlib.sha256(sprite).hexdigest() != sprite_hash
                    or sum(index != 0 for index in sprite) != opaque):
                raise ValueError(f"Unexpected {region} marker")
            for index in set(sprite) - {0}:
                start = len(package) - 512 + 2*index
                if package[start:start+2] != cram[2*index:2*index+2]:
                    raise ValueError(f"Unexpected {region} palette index {index}")
            print(f"PASS {region} source entry 144, palette and identical DM.BIN")



if __name__ == "__main__":
    main()
