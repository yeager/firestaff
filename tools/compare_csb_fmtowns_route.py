#!/usr/bin/env python3
"""Compare a private, pose-confirmed series of F31 viewport captures."""

import argparse
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile

from PIL import Image

sys.dont_write_bytecode = True
from csb_tsugaru_capture import validate_game_controls
from compare_csb_fmtowns_viewport import capture_origin, compare_viewport, dungeon_palette


def read_pose(path, offset):
    """Read the three little-endian source words in direction, X, Y order."""
    if type(offset) is not int or offset < 0:
        raise ValueError("memory offset must be a nonnegative integer")
    with path.open("rb") as memory:
        memory.seek(offset)
        words = memory.read(6)
    if len(words) != 6:
        raise ValueError("memory dump is too short for the pose")
    direction, x, y = struct.unpack("<HHH", words)
    if direction > 3 or x > 31 or y > 31:
        raise ValueError("memory dump contains an invalid pose")
    return x, y, direction


def read_tsugaru_palettes(path, page):
    """Read the selected 16-color page from each consecutive DUMP PALETTE."""
    if type(page) is not int or page not in (0, 1):
        raise ValueError("palette page must be 0 or 1")
    palettes = []
    # Emulator logs can be large. Validate every header while streaming so
    # a truncated dump cannot be silently skipped and shift frame alignment.
    with path.open(encoding="utf-8", errors="replace") as stream:
        for line in stream:
            if line.rstrip("\r\n") != "16-Color Palette":
                continue
            pages = []
            for index in range(2):
                line = stream.readline().rstrip("\r\n")
                prefix = f"Page{index}:"
                if not line.startswith(prefix):
                    raise ValueError("incomplete Tsugaru 16-color palette")
                colors = line[len(prefix):].split()
                if len(colors) != 16 or any(not re.fullmatch(r"[0-9A-Fa-f]{6}", c) for c in colors):
                    raise ValueError("invalid Tsugaru 16-color palette")
                pages.append([tuple(bytes.fromhex(c)) for c in colors])
            palettes.append(pages[page])
    if not palettes:
        raise ValueError("no complete Tsugaru 16-color palette dumps found")
    return palettes


def read_probe_viewport(probe, data_dir, save, edition, pose, work_dir, new_game=False,
                        route=None, observe_wall_blocks=False):
    """Render a verified pose in a private, explicitly selected work directory."""
    with tempfile.TemporaryDirectory(dir=work_dir) as directory:
        output = Path(directory) / "viewport.idx"
        language = "en" if edition == "f31e" else "ja"
        source = (("--route-observe" if observe_wall_blocks else "--route")
                  if route is not None else "--new-game") if new_game else str(save.resolve())
        command = [str(probe.resolve()), language, str(data_dir.resolve()), source, str(output)]
        if route is not None:
            command.extend([route] if new_game else ["--route", route])
        else:
            command.extend(map(str, pose))
        env = os.environ.copy()
        env["FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE"] = language
        try:
            run = subprocess.run(command, check=True, capture_output=True, env=env)
        except subprocess.CalledProcessError as exc:
            raise ValueError(f"viewport probe failed with exit {exc.returncode}") from exc
        if route is not None:
            match = re.fullmatch(rb"level=\d+ x=(\d+) y=(\d+) direction=(\d+)",
                                 run.stdout.strip())
            if not match or tuple(map(int, match.groups())) != pose:
                raise ValueError("viewport probe route did not reach the declared pose")
        return output.read_bytes()


def compare_route(manifest_path, *, probe=None, data_dir=None, save=None, work_dir=None,
                  new_game=False):
    """Return per-frame counts after checking each declared pose against RAM."""
    if type(new_game) is not bool:
        raise ValueError("new_game must be a boolean")
    if any(value is not None for value in (probe, data_dir, save, work_dir)) or new_game:
        if not all(value is not None for value in (probe, data_dir, work_dir)) or (
                (save is not None) == new_game):
            raise ValueError("probe, data_dir and work_dir require either save or new_game")
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    edition = manifest["edition"]
    if edition not in ("f31e", "f31j"):
        raise ValueError("edition must be f31e or f31j")
    scale = manifest.get("scale", 2)
    if type(scale) is not int or scale < 1:
        raise ValueError("scale must be a positive integer")
    light = manifest.get("light", 0)
    if type(light) is not int or light not in range(6):
        raise ValueError("light must be in the range 0..5")
    check_controls = manifest.get("check_edition_controls", False)
    if type(check_controls) is not bool:
        raise ValueError("check_edition_controls must be a boolean")
    frames = manifest["frames"]
    if not isinstance(frames, list) or not frames:
        raise ValueError("frames must be a nonempty list")
    root = manifest_path.parent
    palette = dungeon_palette((root / manifest["executable"]).read_bytes(), light)
    if ("palette_log" in manifest) != ("palette_page" in manifest):
        raise ValueError("palette_log and palette_page must be supplied together")
    palettes = (read_tsugaru_palettes(root / manifest["palette_log"], manifest["palette_page"])
                if "palette_log" in manifest else None)
    if palettes is not None and len(palettes) != len(frames):
        raise ValueError("palette dump count must match the frame count")
    offset = manifest["memory_offset"]
    results = []
    for index, frame in enumerate(frames):
        if not isinstance(frame, dict):
            raise ValueError("each frame must be an object")
        commands = frame.get("route")
        if commands is not None and (probe is None or not isinstance(commands, str) or
                not 1 <= len(commands) <= 32 or any(c not in "FLRBlr" for c in commands)):
            raise ValueError("frame route requires a probe and 1..32 valid commands")
        observe = frame.get("observe_wall_blocks", False)
        if type(observe) is not bool:
            raise ValueError("observe_wall_blocks must be a boolean")
        if observe and (not new_game or commands is None):
            raise ValueError("observe_wall_blocks requires a new-game route")
        pose = frame["pose"]
        if (not isinstance(pose, list) or len(pose) != 3 or
                any(type(value) is not int for value in pose)):
            raise ValueError("pose must contain integer X, Y and direction")
        actual = read_pose(root / frame["memory"], offset)
        if tuple(pose) != actual:
            raise ValueError(f"pose mismatch: declared {pose}, memory {actual}")
        with Image.open(root / frame["capture"]) as image:
            if check_controls:
                validate_game_controls(image, edition)
            indices = (read_probe_viewport(probe, data_dir, save, edition, actual, work_dir,
                                           new_game, commands, observe)
                       if probe is not None else (root / frame["indexed"]).read_bytes())
            if palettes is None and light == 3 and 7 in indices:
                raise ValueError("LIGHT3 leaves register 7 undefined")
            differences, nonuniform = compare_viewport(
                indices, palettes[index] if palettes is not None else palette,
                image, capture_origin(edition, scale), scale)
        results.append((actual, len(differences), nonuniform))
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path, help="private JSON route manifest")
    parser.add_argument("--probe", type=Path, help="native csb_fmtowns_save_viewport executable")
    parser.add_argument("--data-dir", type=Path, help="local original F31 media directory or archive")
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--save", type=Path, help="matching original F31 save")
    source.add_argument("--new-game", action="store_true", help="use the original new-game state")
    parser.add_argument("--work-dir", type=Path, help="existing private directory for temporary viewports")
    args = parser.parse_args()
    try:
        results = compare_route(args.manifest, probe=args.probe, data_dir=args.data_dir,
                                save=args.save, work_dir=args.work_dir, new_game=args.new_game)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        print(f"Invalid route: {exc}", file=sys.stderr)
        return 2
    for index, (pose, different, nonuniform) in enumerate(results):
        print(f"{index}: {pose} different={different} nonuniform={nonuniform}")
    total = sum(different for _, different, _ in results)
    print(f"Frames: {len(results)}  Different: {total}/{len(results) * 224 * 136}")
    return int(total != 0)


if __name__ == "__main__":
    sys.exit(main())
