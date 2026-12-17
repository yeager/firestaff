#!/usr/bin/env python3
"""Compare a bounded source-owned VDP1 subset with the authentic title capture.

Uses the existing native Ymir stepper and captured command geometry. This is
a diagnostic of material and raster agreement. It does not establish live
camera, face selection, or presentation permission.
"""
from __future__ import annotations

import argparse
import csv
import ctypes as C
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys

from analyze_nexus_vdp1_dgn_command_sequence_join import (
    command_material, dgn_match_index,
)
from analyze_nexus_vdp1_dgn_material_join import dgn_structure3_face_owners
from analyze_nexus_vdp1_source_join import ymir_commands
from analyze_nexus_vdp1_command_sequence import Record
from verify_nexus_title_sprite_screenshot import title_menu_draws

ROOT = Path(__file__).resolve().parents[1]
HASHES = {
    "vdp1-registers.bin": "9cccd75945260e2a92ec0689e790c79680633dc453d027da907548703aef7335",
    "vdp2-registers.bin": "e69d03094ef856922413e073cb9078015e52849786268d6421c7df00a655965e",
    "vdp1-fbs.bin": "2dc15ef07aaacd89a00af18fe3e0bf3677bdb626f3a852f37820eb29bc9ce1ce",
    "vdp1-vram.bin": "807d5f5eb7314e58c4c1207695e0bb5752aedeac6f58999aeb21848600cda84a",
    "vdp1-command-trace.csv": "f15eb2038f2195c7d7cc64947e5d50b679b8280073e2aadbcec4d72b9a5ccf29",
    "vdp1-capture-bundle.txt": "10e9dd1ef6bff3ca95ffb7a57265819d92ab46621ab157d19b32478af360b874",
    "vdp-register-snapshot.txt": "4181505354f1ba4f4c9615ca9a337f2dcd9fc30a4448869d06b43e5d15ee0cc6",
}
PIXELS = 320 * 224
ENTRY = "nexus_v1_vdp1_ymir_rasterize_source_words_distorted"
POLYGON_ENTRY = "nexus_v1_vdp1_ymir_capture_rasterize_polygon"
TITLE_SHA256 = "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3"


def build_stepper(directory: Path) -> Path:
    """Build existing sources in a caller-selected scratch directory."""
    directory = directory.resolve()
    if directory == ROOT or ROOT in directory.parents:
        raise ValueError("build directory must be outside the repository")
    directory.mkdir(parents=True, exist_ok=True)
    flags = ["cc", "-O1", "-fPIC", "-ffunction-sections", "-fdata-sections",
             "-I" + str(ROOT / "include"), "-I" + str(ROOT / "src")]
    objects = []
    for name in ("nexus_v1_dungeon", "nexus_v1_vdp1_ymir_stepper_capture"):
        obj = directory / (name + ".o")
        subprocess.run(flags + ["-c", str(ROOT / "src/nexus" / (name + ".c")),
                                "-o", str(obj)], check=True)
        objects.append(str(obj))
    if sys.platform == "darwin":
        output = directory / "stepper.dylib"
        link = ["-dynamiclib", "-Wl,-dead_strip", "-Wl,-exported_symbol,_" + ENTRY,
                "-Wl,-exported_symbol,_" + POLYGON_ENTRY]
    elif sys.platform.startswith("linux"):
        output = directory / "stepper.so"
        exports = directory / "stepper.exports"
        exports.write_text("{ global: " + ENTRY + "; " + POLYGON_ENTRY +
                           "; local: *; };\n")
        link = ["-shared", "-Wl,--gc-sections", "-Wl,--version-script=" + str(exports),
                "-Wl,-z,defs"]
    else:
        raise ValueError("native stepper build supports macOS and Linux")
    subprocess.run(["cc", *link, *objects, "-o", str(output)], check=True)
    return output


class Surface(C.Structure):
    _fields_ = [("words", C.c_uint16 * PIXELS), ("owner", C.c_uint16 * PIXELS)]


class RgbaSurface(C.Structure):
    _fields_ = [("rgba", C.c_uint32 * PIXELS), ("owner", C.c_uint16 * PIXELS)]


class Input(C.Structure):
    _fields_ = [
        ("command", C.c_void_p), ("command_size", C.c_int),
        ("texture", C.c_void_p), ("texture_size", C.c_int),
        ("palette", C.c_void_p), ("palette_size", C.c_int),
        ("vram", C.c_void_p), ("vram_size", C.c_int),
        ("command_capture_verified", C.c_int), ("texture_capture_verified", C.c_int),
        ("command_index", C.c_uint16),
    ] + [(name, C.c_int) for name in (
        "source_image_join_verified", "direct_source_join_verified",
        "palette_join_verified", "vdp1_vram_hash_verified", "local_origin_verified",
        "local_origin_x", "local_origin_y", "system_clip_verified", "sys_clip_h",
        "sys_clip_v", "user_clip_verified", "user_clip_x0", "user_clip_y0",
        "user_clip_x1", "user_clip_y1", "even_odd_coord_select_verified",
        "even_odd_coord_select", "single_density_verified")]


class Receipt(C.Structure):
    _fields_ = [(name, C.c_int) for name in (
        "valid", "capture_only", "renderer_permitted", "command_verified",
        "texture_capture_verified", "source_image_join_verified",
        "palette_join_verified", "local_origin_verified", "system_clip_verified",
        "user_clip_verified", "single_density_verified", "gouraud_verified",
        "gouraud_applied", "high_speed_shrink_applied", "pixels_written",
        "transparent_texels", "end_code_stops", "system_clip_prefix_steps_skipped",
        "system_or_host_clipped_pixels", "user_clipped_pixels")]


def signed13(word: int) -> int:
    word &= 0x1fff
    return word - 0x2000 if word & 0x1000 else word


def swap_words(data: bytes) -> bytes:
    if len(data) % 2:
        raise ValueError("odd word span")
    out = bytearray(len(data))
    out[0::2], out[1::2] = data[1::2], data[0::2]
    return bytes(out)


def verified_capture(root: Path) -> tuple[bytes, int, list, bytes]:
    for name, digest in HASHES.items():
        if hashlib.sha256((root / name).read_bytes()).hexdigest() != digest:
            raise ValueError("capture hash mismatch: " + name)
    vdp1_regs = (root / "vdp1-registers.bin").read_bytes()
    vdp2_regs = (root / "vdp2-registers.bin").read_bytes()
    if (len(vdp1_regs) != 32 or len(vdp2_regs) != 512 or
            struct.unpack_from(">H", vdp2_regs)[0] != 0x8000 or
            struct.unpack_from(">H", vdp1_regs, 2)[0] & 8):
        raise ValueError("capture does not establish single-density 320x224 output")
    vram, frame, commands = ymir_commands(root)
    if frame != 8037 or len(commands) != 178:
        raise ValueError("expected complete frame 8037")
    for index, (address, words) in enumerate(commands):
        stored = struct.unpack_from(">16H", vram, address)
        # The root link is patched after execution in the retained capture.
        if (stored[:1] + stored[2:] != words[:1] + words[2:]
                if index == 0 else stored != words):
            raise ValueError("command trace differs from captured VRAM")
    fbs = (root / "vdp1-fbs.bin").read_bytes()
    if len(fbs) != 0x80000 or fbs[:0x40000] != fbs[0x40000:]:
        raise ValueError("expected identical captured framebuffer banks")
    return vram, frame, commands, fbs


def replay(root: Path, data: Path, library: Path, title: Path | None = None) -> dict:
    vram, frame, commands, fbs = verified_capture(root)
    images, palettes = dgn_match_index(data, ymir_byte_order=True)
    owners = {}
    lib = C.CDLL(str(library.resolve()))
    step = getattr(lib, ENTRY)
    step.argtypes = [C.POINTER(Surface), C.POINTER(Input), C.POINTER(Receipt), C.c_uint]
    step.restype = C.c_int
    surface = Surface()
    surface.owner[:] = [65535] * PIXELS
    vram_le = C.create_string_buffer(swap_words(vram))
    local = (0, 0)
    # System clip persists across frames. The retained trace last programs
    # it before frame 8037; do not infer it from the host dimensions.
    system = None
    with (root / "vdp1-command-trace.csv").open(newline="", encoding="ascii") as stream:
        for row in csv.DictReader(stream):
            if int(row["frame"]) >= frame:
                break
            control = int(row["word0"], 0)
            if not (control & 0x4000) and control & 15 == 9:
                system = (signed13(int(row["word10"], 0)),
                          signed13(int(row["word11"], 0)))
    if system != (319, 223):
        raise ValueError("unexpected inherited system clip")
    user = None
    counts = {"replayed": 0, "unowned": 0, "transparent": 0, "unmatched": 0,
              "unsupported": 0}
    for index, (address, words) in enumerate(commands):
        ctrl = words[0]
        if ctrl & 0xc000:
            # Jump bits do not suppress a command. Bit 14 alone skips drawing.
            if ctrl & 0xc000 == 0x4000:
                continue
        kind = ctrl & 15
        if kind == 8:
            user = tuple(signed13(words[i]) for i in (6, 7, 10, 11))
            continue
        if kind == 9:
            system = tuple(signed13(words[i]) for i in (10, 11))
            continue
        if kind == 10:
            local = tuple(signed13(words[i]) for i in (6, 7))
            continue
        material = command_material(vram, Record(address, words))
        if material is None:
            continue
        if not material["bounded"]:
            counts["unsupported"] += 1
            continue
        mode = material["mode"]
        image = material["source"]
        if mode == 1 and not (words[2] & 0x40) and not any(image):
            counts["transparent"] += 1
            continue
        names = images.get((mode, image), [])
        if not names:
            counts["unmatched"] += 1
            continue
        if mode == 1 and not palettes.get(material["palette"]):
            counts["unmatched"] += 1
            continue
        face_owned = False
        for name in names:
            level = name.split("[", 1)[0]
            image_id = int(name.split("Structure2=", 1)[1].split(" ", 1)[0])
            key = (level, image_id)
            if key not in owners:
                owners[key] = bool(dgn_structure3_face_owners(data, level, image_id))
            face_owned |= owners[key]
        if not face_owned:
            counts["unowned"] += 1
            continue
        if system is None or index >= 65535:
            counts["unsupported"] += 1
            continue
        # The byte keys are equal to the canonical DGN payloads above.
        command = C.create_string_buffer(struct.pack("<16H", *words))
        texture = C.create_string_buffer(image)
        palette = (C.create_string_buffer(swap_words(material["palette"]))
                   if mode == 1 else None)
        inp = Input()
        inp.command = C.addressof(command)
        inp.command_size = 32
        inp.texture = C.addressof(texture)
        inp.texture_size = len(image)
        inp.palette = C.addressof(palette) if palette else None
        inp.palette_size = 32 if palette else 0
        inp.vram = C.addressof(vram_le)
        inp.vram_size = len(vram)
        inp.command_index = index
        inp.source_image_join_verified = 1
        inp.direct_source_join_verified = 1
        inp.palette_join_verified = int(mode == 1)
        inp.vdp1_vram_hash_verified = 1
        inp.local_origin_verified = 1
        inp.local_origin_x, inp.local_origin_y = local
        inp.system_clip_verified = 1
        inp.sys_clip_h, inp.sys_clip_v = system
        inp.user_clip_verified = int(user is not None)
        if user:
            inp.user_clip_x0, inp.user_clip_y0, inp.user_clip_x1, inp.user_clip_y1 = user
        inp.even_odd_coord_select_verified = 1
        inp.even_odd_coord_select = (struct.unpack_from(">H",
            (root / "vdp1-registers.bin").read_bytes(), 2)[0] >> 4) & 1
        inp.single_density_verified = 1
        receipt = Receipt()
        if not step(C.byref(surface), C.byref(inp), C.byref(receipt), mode) or not receipt.valid:
            counts["unsupported"] += 1
            continue
        counts["replayed"] += 1
    differences = {}
    compared = matches = 0
    for y in range(224):
        for x in range(320):
            p = y * 320 + x
            if surface.owner[p] == 65535:
                continue
            compared += 1
            expected = struct.unpack_from(">H", fbs, (y * 512 + x) * 2)[0]
            matches += surface.words[p] == expected
            if surface.words[p] != expected and title is not None:
                differences[(x, y)] = (surface.owner[p], expected)
    result = {"frame": frame, "commands": counts, "owned_pixels": compared,
              "matching_pixels": matches, "different_pixels": compared - matches,
              "presentation_permitted": False}
    if title is not None:
        result["later_overwrites"] = attribute_overwrites(
            vram, commands, differences, title, lib)
    return result


def attribute_overwrites(vram: bytes, commands: list, differences: dict,
                         title: Path, lib: C.CDLL) -> dict:
    """Identify later captured polygons and source-owned menu writes.

    A matching later word is evidence of an overwrite at that pixel. This
    remains a capture diagnostic and grants no live scene admission.
    """
    source = title.read_bytes()
    if hashlib.sha256(source).hexdigest() != TITLE_SHA256:
        raise ValueError("TITLE.BIN does not match the authenticated Japanese source")
    _, roles, menu_draws = title_menu_draws(commands, vram, source)
    menu = {}
    for _, (index, _, words, offset, texture) in zip(roles, menu_draws):
        if source[offset:offset + len(texture)] != texture:
            raise ValueError("menu texture does not match its retail span")
        width, height = ((words[5] >> 8) & 63) * 8, words[5] & 255
        for y in range(height):
            for x in range(width):
                u = width - 1 - x if words[0] & 16 else x
                v = height - 1 - y if words[0] & 32 else y
                texel_index = v * width + u
                packed = source[offset + texel_index // 2]
                texel = (packed >> (0 if texel_index & 1 else 4)) & 15
                if texel:
                    menu[(words[6] + x, words[7] + y)] = (
                        index, (words[3] & 0xfff0) | texel)

    polygon = getattr(lib, POLYGON_ENTRY)
    polygon.argtypes = [C.POINTER(RgbaSurface), C.POINTER(Input), C.POINTER(Receipt)]
    polygon.restype = C.c_int
    surface = RgbaSurface()
    surface.owner[:] = [65535] * PIXELS
    local, system, user = (0, 0), (319, 223), None
    polygon_count = 0
    for index, (_, words) in enumerate(commands):
        control = words[0]
        if control & 0xc000 == 0x4000:
            continue
        kind = control & 15
        if kind == 8:
            user = tuple(signed13(words[i]) for i in (6, 7, 10, 11))
            continue
        if kind == 9:
            system = tuple(signed13(words[i]) for i in (10, 11))
            continue
        if kind == 10:
            local = tuple(signed13(words[i]) for i in (6, 7))
            continue
        if kind != 4:
            continue
        command = C.create_string_buffer(struct.pack("<16H", *words))
        inp = Input()
        inp.command = C.addressof(command)
        inp.command_size = 32
        inp.command_capture_verified = 1
        inp.command_index = index
        inp.local_origin_verified = inp.system_clip_verified = 1
        inp.single_density_verified = 1
        inp.local_origin_x, inp.local_origin_y = local
        inp.sys_clip_h, inp.sys_clip_v = system
        inp.user_clip_verified = int(user is not None)
        if user:
            inp.user_clip_x0, inp.user_clip_y0, inp.user_clip_x1, inp.user_clip_y1 = user
        receipt = Receipt()
        if not polygon(C.byref(surface), C.byref(inp), C.byref(receipt)) or not receipt.valid:
            raise ValueError(f"captured polygon {index} rejected by native stepper")
        polygon_count += 1
    counts = {"menu_exact_later": 0, "polygon_exact_later": 0, "unexplained": 0}
    for (x, y), (source_owner, expected) in differences.items():
        menu_write = menu.get((x, y))
        if menu_write and menu_write[0] > source_owner and menu_write[1] == expected:
            counts["menu_exact_later"] += 1
            continue
        owner = surface.owner[y * 320 + x]
        if owner != 65535 and owner > source_owner and commands[owner][1][3] == expected:
            counts["polygon_exact_later"] += 1
        else:
            counts["unexplained"] += 1
    return {"polygons_replayed": polygon_count, **counts}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path, help="authenticated dumps directory")
    parser.add_argument("--data-dir", type=Path, required=True)
    parser.add_argument("--build-dir", type=Path, required=True, help="external scratch directory")
    parser.add_argument("--title-bin", type=Path,
                        help="authenticated Japanese TITLE.BIN for overwrite attribution")
    args = parser.parse_args()
    library = build_stepper(args.build_dir.resolve())
    print(json.dumps(replay(args.capture, args.data_dir, library, args.title_bin), indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
