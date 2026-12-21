#!/usr/bin/env python3
"""Compare staged Nexus portraits and NBG2 pattern references in a Ymir dump.

This checks raw name-table references only. Scroll, layer enable, priority and
window state must be verified separately before treating a reference as visible.
"""

import argparse
import hashlib
import json
from pathlib import Path

from analyze_nexus_menu_bpk_vdp1_snapshot_join import decode_prs3

FACE_SHA256 = "d733f50096098b5a2d15f2d355a89decd7b3777f82e515f60fee2e9ca4921e22"
TILE_BASE = 0x23C80
SLOT_BYTES = 56 * 56
PALETTE_BASE = 0x400


def analyze(face: bytes, vram: bytes, cram: bytes, page: int) -> dict:
    if hashlib.sha256(face).hexdigest() != FACE_SHA256:
        raise ValueError("FACE.BIN is not the verified Japanese retail revision")
    if len(vram) != 0x80000 or len(cram) != 4096:
        raise ValueError("expected complete VDP2 VRAM and CRAM dumps")
    if page < 0 or page % 0x4000 or page > len(vram) - 0x4000:
        raise ValueError("expected an aligned 16 KiB name page")
    count = int.from_bytes(face[8:10], "big")
    offsets = [int.from_bytes(face[16 + i * 2:18 + i * 2], "big") for i in range(count)]
    portraits = []
    for index, offset in enumerate(offsets):
        start = offset + 128
        if face[start:start + 4] != b"PRS3":
            raise ValueError("missing portrait PRS3 header")
        if int.from_bytes(face[start + 8:start + 12], "big") != SLOT_BYTES:
            raise ValueError("unexpected portrait size")
        size = int.from_bytes(face[start + 12:start + 16], "big")
        body = face[start + 16:start + 16 + size]
        pixels = decode_prs3(body, size, SLOT_BYTES)
        if max(pixels) >= 64:
            raise ValueError("portrait index exceeds its palette")
        portraits.append((pixels, face[offset:offset + 128]))

    slots = []
    for slot in range(4):
        base = TILE_BASE + slot * SLOT_BYTES
        staged = vram[base:base + SLOT_BYTES]
        indices = bytes(value & 63 for value in staged)
        matches = [i for i, (pixels, palette) in enumerate(portraits)
                   if pixels == indices and
                   palette == cram[PALETTE_BASE + slot * 128:PALETTE_BASE + (slot + 1) * 128]
                   and all(value >> 6 == slot for value in staged)]
        refs = []
        for name_offset in range(page, page + 0x4000, 4):
            attr = int.from_bytes(vram[name_offset:name_offset + 2], "big")
            address = (int.from_bytes(vram[name_offset + 2:name_offset + 4], "big") & 0x7FFF) * 32
            if address < base + SLOT_BYTES and address + 64 > base:
                cell = (name_offset - page) // 4
                refs.append({"column": cell % 64, "row": cell // 64,
                             "byte_offset": address - base, "tile_aligned": (address - base) % 64 == 0,
                             "attributes": attr})
        slots.append({"slot": slot, "matching_portraits": matches, "references": refs})
    return {"name_page": page, "slots": slots}


def visible_name_references(vram: bytes, registers: bytes) -> dict:
    """Find portrait CG references inside the bounded NBG2 viewport.

    Coordinates follow normal_map_bases/normal_name_address in the native
    decoder. This does not resolve priority, windows or final visibility.
    """
    if len(vram) != 0x80000 or len(registers) < 0x100:
        raise ValueError("expected complete VDP2 VRAM and registers")

    def reg(offset: int) -> int:
        return int.from_bytes(registers[offset:offset + 2], "big")

    pncn, chctl, plsz = reg(0x34), reg(0x2a), (reg(0x3a) >> 4) & 3
    if (reg(0) != 0x8000 or not reg(0x20) & 4 or reg(0x22) & 4 or
            chctl & ~1 != 2 or pncn != 0 or plsz == 2):
        raise ValueError("NBG2 is not a supported enabled two-word 8bpp tilemap")
    shift = chctl & 1
    offset = (reg(0x3c) >> 8) & 7
    mask = 0xff if shift else 0x3f
    if plsz == 1:
        mask &= ~1
    elif plsz == 3:
        mask &= ~3
    bases = []
    for plane in range(4):
        pair = reg(0x48 + (plane & 2))
        number = (pair >> (8 if plane & 1 else 0)) & 0x3f
        bases.append((((offset << 6) | number) & mask) << ((11 if shift else 13) + 1))
    scroll_x, scroll_y = reg(0x90) & 0x7ff, reg(0x92) & 0x7ff
    cells = {}
    for y in range(224):
        for x in range(320):
            sx, sy = x + scroll_x, y + scroll_y
            plane = ((sx >> (9 + (plsz & 1))) & 1) | (((sy >> (9 + (plsz >> 1))) & 1) << 1)
            page = ((sx >> 9) & (plsz & 1)) | (((sy >> 9) & (plsz >> 1)) << 1)
            bits = 6 - shift
            tile = (((sy >> (3 + shift)) & ((1 << bits) - 1)) << bits) | ((sx >> (3 + shift)) & ((1 << bits) - 1))
            address = (bases[plane] + (page << ((11 if shift else 13) + 1)) + tile * 4) & 0x7ffff
            attr = int.from_bytes(vram[address:address + 2], "big")
            char = int.from_bytes(vram[(address + 2) & 0x7ffff:((address + 2) & 0x7ffff) + 2], "big") & 0x7fff
            px, py = sx & ((8 << shift) - 1), sy & ((8 << shift) - 1)
            if attr & 0x4000:
                px = (8 << shift) - 1 - px
            if attr & 0x8000:
                py = (8 << shift) - 1 - py
            cell = (px >> 3) + 2 * (py >> 3)
            cg = (((char + cell * 2) << 5) + (py & 7) * 8 + (px & 7)) & 0x7ffff
            for slot in range(4):
                start = TILE_BASE + slot * SLOT_BYTES
                if start <= cg < start + SLOT_BYTES:
                    key = (slot, address)
                    entry = cells.setdefault(key, {"slot": slot, "name_address": address,
                        "character": char, "screen_bounds": [x, y, x + 1, y + 1],
                        "pixels": 0, "nonzero_pixels": 0})
                    bounds = entry["screen_bounds"]
                    bounds[:] = [min(bounds[0], x), min(bounds[1], y),
                                 max(bounds[2], x + 1), max(bounds[3], y + 1)]
                    entry["pixels"] += 1
                    entry["nonzero_pixels"] += bool(vram[cg])
                    break
    return {"scroll": [scroll_x, scroll_y], "cell_size": 8 << shift,
            "references": list(cells.values()), "final_visibility_verified": False}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("face", type=Path)
    parser.add_argument("dump", type=Path, help="directory containing vdp2-vram.bin and vdp2-cram.bin")
    parser.add_argument("--page", type=lambda value: int(value, 0), default=0x60000)
    parser.add_argument("--viewport", action="store_true", help="also inspect the scrolled NBG2 viewport")
    args = parser.parse_args()
    try:
        result = analyze(args.face.read_bytes(), (args.dump / "vdp2-vram.bin").read_bytes(),
                         (args.dump / "vdp2-cram.bin").read_bytes(), args.page)
        if args.viewport:
            result["viewport"] = visible_name_references(
                (args.dump / "vdp2-vram.bin").read_bytes(),
                (args.dump / "vdp2-registers.bin").read_bytes())
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
