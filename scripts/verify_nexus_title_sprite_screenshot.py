#!/usr/bin/env python3
"""Compare retained Nexus title sprites with a Ymir screenshot and VRAM dump.

An optional Ymir run log can establish same-capture provenance, but not exact
screenshot-frame identity.
"""

from __future__ import annotations

import argparse
import hashlib
from pathlib import Path

from analyze_nexus_title_vdp2_source import read_title_assets
from analyze_nexus_vdp1_source_join import accepted_retail_hashes, ymir_commands


def same_capture_run(bundle: Path, screenshot: Path, run_log: Path,
                     frame: int) -> str:
    """Confirm same-run evidence without claiming screenshot frame identity."""
    capture_root = run_log.resolve().parent
    if bundle.resolve().parent != capture_root:
        raise ValueError("VDP1 bundle and run log must share the same capture directory")
    screenshot_path = screenshot.resolve()
    try:
        screenshot_path.relative_to(capture_root)
    except ValueError as error:
        raise ValueError("paired screenshot must be retained beside the capture run log") from error

    logged_screenshots = []
    for line in run_log.read_text(encoding="utf-8", errors="replace").splitlines():
        marker = "Screenshot saved to "
        if marker in line:
            logged_path = Path(line.split(marker, 1)[1].strip()).expanduser()
            if not logged_path.is_absolute():
                logged_path = capture_root / logged_path
            logged_screenshots.append(logged_path.resolve())
    if logged_screenshots.count(screenshot_path) != 1:
        raise ValueError(
            "run log does not identify the supplied screenshot by its full path")

    def receipt(path: Path) -> dict[str, str]:
        result = {}
        for line in path.read_text(encoding="ascii").splitlines():
            if "=" not in line:
                continue
            key, value = line.split("=", 1)
            if key in result:
                raise ValueError(f"duplicate capture receipt field {key}")
            result[key] = value
        return result

    capture = receipt(bundle / "vdp1-capture-bundle.txt")
    registers = receipt(bundle / "vdp-register-snapshot.txt")
    if (capture.get("format") != "ymir-vdp1-capture-bundle-v1" or
            capture.get("trace_file_complete") != "1" or
            capture.get("trace_dropped_total") != "0" or
            int(capture.get("capture_frame_index", "-1")) != frame or
            int(registers.get("vdp1_frame_index", "-1")) != frame):
        raise ValueError("VDP1 capture and register receipts do not bind the same complete frame")
    return "same_capture_run"



JAPANESE_TITLE_SHA256 = "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3"
ENGLISH_TITLE_SHA256 = "a634e8daf2a581df154b454919ee2ed44e937371668219d7cdf6d0983a613e44"
ENGLISH_TITLE_MENU_PALETTE_OFFSETS = (
    0x02F6, 0x0426, 0x0556, 0x0686, 0x07B6, 0x0986, 0x1F06, 0x1486,
)
JAPANESE_TITLE_MENU_PALETTE_OFFSETS = (
    0x02F6, 0x0426, 0x0556, 0x0686, 0x07B6, 0x0986, 0x1F06,
    0x15D6, 0x1B16, 0x1726,
)
JAPANESE_NEW_GAME_DRAW_ROLES = (
    # This is one authenticated animation frame of the New Game marker.
    (0x1746, 24, 24, 192, (104, 144)),
    (0x1746, 24, 24, 192, (191, 144)),
    (0x0446, 64, 8, 313, (129, 153)),
    (0x0576, 64, 8, 293, (128, 165)),
    (0x07D6, 104, 8, 463, (109, 177)),
)
JAPANESE_NEW_GAME_15F6_DRAW_ROLES = (
    # Preserve the other authenticated New Game marker frame.
    (0x15F6, 24, 24, 213, (104, 144)),
    (0x15F6, 24, 24, 213, (191, 144)),
    (0x0446, 64, 8, 313, (129, 153)),
    (0x0576, 64, 8, 293, (128, 165)),
    (0x07D6, 104, 8, 463, (109, 177)),
)
JAPANESE_CONTINUE_DRAW_ROLES = (
    # Retail TITLE.BIN offset, dimensions, visible texels, VDP1 top-left.
    (0x0316, 64, 8, 313, (129, 153)),
    (0x1B36, 24, 24, 186, (104, 156)),
    (0x1B36, 24, 24, 186, (191, 156)),
    (0x06A6, 64, 8, 293, (128, 165)),
    (0x07D6, 104, 8, 463, (109, 177)),
)
ENGLISH_NEW_GAME_DRAW_ROLES = (
    # Retail TITLE.BIN offset, dimensions, visible texels, VDP1 top-left.
    (0x14A6, 24, 24, 191, (104, 144)),
    (0x14A6, 24, 24, 191, (191, 144)),
    (0x0446, 64, 8, 313, (129, 153)),
    (0x0576, 64, 8, 293, (128, 165)),
    (0x07D6, 104, 8, 463, (109, 177)),
)
ENGLISH_CONTINUE_DRAW_ROLES = (
    # Retail TITLE.BIN offset, dimensions, visible texels, VDP1 top-left.
    (0x0316, 64, 8, 313, (129, 153)),
    (0x14A6, 24, 24, 191, (104, 156)),
    (0x14A6, 24, 24, 191, (191, 156)),
    (0x06A6, 64, 8, 293, (128, 165)),
    (0x07D6, 104, 8, 463, (109, 177)),
)


def title_menu_layouts(source: bytes):
    source_hash = hashlib.sha256(source).hexdigest()
    if source_hash == JAPANESE_TITLE_SHA256:
        return (("japanese-new-game", JAPANESE_NEW_GAME_15F6_DRAW_ROLES),
                ("japanese-new-game", JAPANESE_NEW_GAME_DRAW_ROLES),
                ("japanese-continue", JAPANESE_CONTINUE_DRAW_ROLES))
    if source_hash == ENGLISH_TITLE_SHA256:
        return (("english-new-game", ENGLISH_NEW_GAME_DRAW_ROLES),
                ("english-continue", ENGLISH_CONTINUE_DRAW_ROLES))
    raise ValueError("TITLE.BIN layout is not authenticated for a retained menu state")


def title_menu_draws(commands, vram: bytes, source: bytes):
    """Find and validate source-owned retail title-menu draw roles.

    The display-list address changes between cold boots. Role identity comes
    from the authenticated retail source offset, dimensions, and screen
    position, not from emulator-specific command addresses. Supported
    layouts are the Japanese and English NEW GAME / CONTINUE states.
    """
    matches = []
    for command_index, (address, words) in enumerate(commands):
        control, mode, colour, source_address, size = (
            words[0], words[2], words[3], words[4], words[5])
        if control & 0xC00F or mode != 0x80:
            continue
        width, height = ((size >> 8) & 63) * 8, size & 255
        if width <= 0 or height <= 0:
            continue
        source_offset = source_address * 8
        texture_size = width * height // 2
        texture = vram[source_offset:source_offset + texture_size]
        if (len(texture) != texture_size or not any(texture)):
            continue
        retail_offset = source.find(texture)
        if retail_offset >= 0:
            matches.append((command_index, address, words, retail_offset, texture))
    for state_name, roles in title_menu_layouts(source):
        if len(matches) < len(roles):
            continue
        selected = matches[-len(roles):]
        layout_matches = True
        for role, row in zip(roles, selected):
            retail_offset, width, height, _visible_texels, position = role
            command_index, address, words, actual_offset, _texture = row
            size = words[5]
            actual_dimensions = (((size >> 8) & 63) * 8, size & 255)
            actual_position = (words[6], words[7])
            if (actual_offset != retail_offset or
                    actual_dimensions != (width, height) or
                    actual_position != position):
                layout_matches = False
                break
        if layout_matches:
            return state_name, roles, selected
    raise ValueError("no retained source-owned retail title-menu draw layout matched")


def verify(bundle: Path, screenshot: Path, title_source: Path,
           run_log: Path | None = None) -> None:
    from PIL import Image

    # A CUE reads the authentic resource from the disc image in memory. A
    # loose TITLE.BIN remains useful when it is already an authenticated file.
    source = (read_title_assets(None, title_source)[0]
              if title_source.suffix.lower() == ".cue"
              else title_source.read_bytes())
    source_hash = hashlib.sha256(source).hexdigest()
    if source_hash not in accepted_retail_hashes("TITLE.BIN"):
        raise ValueError("TITLE.BIN is not an authenticated retail resource")
    vram, frame, commands = ymir_commands(bundle)
    vdp2_vram = (bundle / "vdp2-vram.bin").read_bytes()
    cram = (bundle / "vdp2-cram.bin").read_bytes()
    regs = (bundle / "vdp2-registers.bin").read_bytes()
    if len(vdp2_vram) != 512 * 1024 or len(cram) != 4096 or len(regs) < 0x108:
        raise ValueError("incomplete VDP2 snapshot")
    if int.from_bytes(regs[0xE0:0xE2], "big") != 0x1536 or \
       int.from_bytes(regs[0x0E:0x10], "big") != 0x0300 or \
       int.from_bytes(regs[0xE6:0xE8], "big") != 0:
        raise ValueError("unexpected sprite or colour RAM configuration")
    ccctl = int.from_bytes(regs[0xEC:0xEE], "big")
    spctl = int.from_bytes(regs[0xE0:0xE2], "big")
    if (ccctl & 0x740) != 0x40 or ((spctl >> 12) & 3) != 1:
        raise ValueError("unexpected sprite colour calculation mode")
    reg = lambda offset: int.from_bytes(regs[offset:offset + 2], "big")
    if (reg(0x20), reg(0x28), reg(0x2C), reg(0x3C), reg(0xE4)) != (1, 0x13, 0, 0, 0):
        raise ValueError("unexpected NBG0 configuration")
    if reg(0xE8) != 0 or (reg(0xF8) & 7) != 4:
        raise ValueError("unexpected line-screen or NBG0 priority")
    if any(reg(offset) for offset in (0x70, 0x72, 0x74, 0x76)) or \
       (reg(0x78), reg(0x7A), reg(0x7C), reg(0x7E)) != (1, 0, 1, 0):
        raise ValueError("unexpected NBG0 scroll or scale")
    back_upper, back_lower = reg(0xAC), reg(0xAE)
    back_address = ((back_upper & 7) << 17) | (back_lower << 1)
    image = Image.open(screenshot).convert("RGB")
    if image.size != (640, 448):
        raise ValueError("expected the retained 2x screenshot")
    state_name, roles, selected_draws = title_menu_draws(commands, vram, source)
    checked = set()
    for role, (command_index, address, words, retail_offset, texture) in zip(
            roles, selected_draws):
        ctrl, mode, colr, src, size = words[0], words[2], words[3], words[4], words[5]
        palette_source_offsets = ()
        if source_hash in (ENGLISH_TITLE_SHA256, JAPANESE_TITLE_SHA256):
            palette_start = (colr & 0x3F0) * 2
            palette = cram[palette_start:palette_start + 32]
            if len(palette) != 32:
                raise ValueError("truncated captured CRAM palette")
            matches = []
            search_from = 0
            while True:
                offset = source.find(palette, search_from)
                if offset < 0:
                    break
                matches.append(offset)
                search_from = offset + 1
            if source_hash == JAPANESE_TITLE_SHA256:
                allowed_offsets = JAPANESE_TITLE_MENU_PALETTE_OFFSETS
                icon_palette_offsets = {
                    0x15F6: (0x15D6,),
                    0x1746: (0x1726,),
                    0x1B36: (0x1B16,),
                }
                expected_offsets = icon_palette_offsets.get(
                    role[0], JAPANESE_TITLE_MENU_PALETTE_OFFSETS[:7])
            else:
                allowed_offsets = ENGLISH_TITLE_MENU_PALETTE_OFFSETS
                expected_offsets = ((0x1486,) if role[0] == 0x14A6
                                    else ENGLISH_TITLE_MENU_PALETTE_OFFSETS[:-1])
            if (not matches or
                    any(offset not in allowed_offsets for offset in matches) or
                    not set(matches).issubset(expected_offsets)):
                raise ValueError(
                    f"command {command_index} ({address:#x}) CRAM palette "
                    "does not match an authenticated TITLE.BIN palette span")
            palette_source_offsets = tuple(matches)
        priority_index = (colr >> 12) & 7
        priority_reg = int.from_bytes(regs[0xF0 + (priority_index // 2) * 2:
                                           0xF2 + (priority_index // 2) * 2], "big")
        priority = (priority_reg >> (8 if priority_index & 1 else 0)) & 7
        if priority != ((spctl >> 8) & 7):
            raise ValueError("sprite priority does not enable colour calculation")
        ratio_index = (colr >> 10) & 3
        ratio_reg = int.from_bytes(regs[0x100 + (ratio_index // 2) * 2:
                                        0x102 + (ratio_index // 2) * 2], "big")
        ratio = 31 - ((ratio_reg >> (8 if ratio_index & 1 else 0)) & 31)
        if ratio != 31:
            raise ValueError("unexpected title sprite colour ratio")
        width, height = ((size >> 8) & 63) * 8, size & 255
        count = matches = 0
        for y in range(height):
            for x in range(width):
                u = width - 1 - x if ctrl & 0x10 else x
                v = height - 1 - y if ctrl & 0x20 else y
                index = v * width + u
                packed = texture[index // 2]
                texel = packed & 15 if index & 1 else packed >> 4
                if texel == 0:
                    continue
                colour_index = (colr & 0x3F0) | texel
                word = int.from_bytes(cram[colour_index * 2:colour_index * 2 + 2], "big")
                screen_x, screen_y = (words[6] + x) * 2, (words[7] + y) * 2
                if not (0 <= screen_x < 640 and 0 <= screen_y < 448):
                    raise ValueError("sprite is outside the retained screenshot")
                bg_x, bg_y = screen_x // 2, screen_y // 2
                if vdp2_vram[bg_y * 512 + bg_x] != 0:
                    raise ValueError("NBG0 is not transparent under the title sprite")
                back_offset = back_address + (2 * bg_y if back_upper & 0x8000 else 0)
                if back_offset + 2 > len(vdp2_vram):
                    raise ValueError("back-screen table is outside VDP2 VRAM")
                back = int.from_bytes(vdp2_vram[back_offset:back_offset + 2], "big")
                rgb = tuple((((((word >> shift) & 31) << 3) * ratio) +
                             ((((back >> shift) & 31) << 3) * (32 - ratio))) // 32
                            for shift in (0, 5, 10))
                count += 1
                matches += image.getpixel((screen_x, screen_y)) == rgb
        expected_visible_texels = role[3]
        if count != expected_visible_texels or matches != count:
            raise ValueError(
                f"command {command_index} ({address:#x}): "
                f"{matches}/{count} screenshot matches, "
                f"expected {expected_visible_texels} visible texels")
        checked.add(command_index)
        palette_receipt = (
            " palette_title_bin_offsets=" + ",".join(
                f"{offset:#x}" for offset in palette_source_offsets)
            if palette_source_offsets else "")
        print(
            f"frame={frame} command_index={command_index} command={address:#x} "
            f"title_bin_offset={retail_offset:#x} "
            f"{palette_receipt} screenshot_matches={matches}/{count}")
    if len(checked) != len(roles):
        raise ValueError("one or more source-bound title-menu sprites are missing")
    print(f"menu_state={state_name}")
    timing = "unproven"
    if run_log is not None:
        timing = same_capture_run(bundle, screenshot, run_log, frame)
    print(f"sprite_priority=5 ratio=31/32 lower_layer=VDP2_back_screen timing={timing}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bundle", type=Path)
    parser.add_argument("screenshot", type=Path)
    parser.add_argument("title_source", type=Path,
                        help="authenticated TITLE.BIN or CUE whose disc is read in memory")
    parser.add_argument("--run-log", type=Path,
                        help="Ymir run log from the same capture directory as the screenshot")
    args = parser.parse_args()
    verify(args.bundle, args.screenshot, args.title_source, args.run_log)
