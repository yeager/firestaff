#!/usr/bin/env python3
"""Exercise route validation without distributing game data."""

import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "tools"))
import compare_csb_fmtowns_route as route


class RouteComparisonTest(unittest.TestCase):
    def test_command_route_must_reach_ram_pose(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as directory:
            root = Path(directory)
            (root / "exe").write_bytes(b"synthetic")
            (root / "memory").write_bytes(struct.pack("<HHH", 0, 13, 11))
            Image.new("RGB", (448, 374), (3, 3, 3)).save(root / "capture.png")
            manifest = dict(edition="f31j", executable="exe", memory_offset=0,
                            frames=[dict(pose=[13, 11, 0], memory="memory",
                                         capture="capture.png", route="LFF")])
            path = root / "route.json"
            path.write_text(json.dumps(manifest), encoding="utf-8")
            options = dict(probe=root / "probe", data_dir=root, save=root / "save", work_dir=root)

            def render(command, **kwargs):
                self.assertEqual(command[-2:], ["--route", "LFF"])
                Path(command[4]).write_bytes(bytes([3]) * (224 * 136))
                return subprocess.CompletedProcess(command, 0, b"level=1 x=13 y=11 direction=0\n")

            with patch.object(route, "dungeon_palette", return_value=[(i, i, i) for i in range(16)]), \
                 patch.object(route.subprocess, "run", side_effect=render):
                self.assertEqual(route.compare_route(path, **options), [((13, 11, 0), 0, 0)])
                def render_new_game(command, **kwargs):
                    self.assertEqual(command[3], "--route")
                    self.assertEqual(command[-1], "LFF")
                    Path(command[4]).write_bytes(bytes([3]) * (224 * 136))
                    return subprocess.CompletedProcess(command, 0, b"level=1 x=13 y=11 direction=0")

                with patch.object(route.subprocess, "run", side_effect=render_new_game):
                    self.assertEqual(route.compare_route(
                        path, probe=root / "probe", data_dir=root, work_dir=root,
                        new_game=True), [((13, 11, 0), 0, 0)])
                manifest["frames"][0]["observe_wall_blocks"] = True
                path.write_text(json.dumps(manifest), encoding="utf-8")
                def render_observed(command, **kwargs):
                    self.assertEqual(command[3], "--route-observe")
                    self.assertEqual(command[-1], "LFF")
                    Path(command[4]).write_bytes(bytes([3]) * (224 * 136))
                    return subprocess.CompletedProcess(command, 0, b"level=1 x=13 y=11 direction=0")

                with patch.object(route.subprocess, "run", side_effect=render_observed):
                    self.assertEqual(route.compare_route(
                        path, probe=root / "probe", data_dir=root, work_dir=root,
                        new_game=True), [((13, 11, 0), 0, 0)])
                with self.assertRaisesRegex(ValueError, "requires a new-game route"):
                    route.compare_route(path, **options)
                manifest["frames"][0]["observe_wall_blocks"] = 1
                path.write_text(json.dumps(manifest), encoding="utf-8")
                with self.assertRaisesRegex(ValueError, "must be a boolean"):
                    route.compare_route(path, **options)
                del manifest["frames"][0]["observe_wall_blocks"]
                manifest["frames"][0]["route"] = "LFX"
                path.write_text(json.dumps(manifest), encoding="utf-8")
                with self.assertRaisesRegex(ValueError, "valid commands"):
                    route.compare_route(path, **options)
                manifest["frames"][0]["route"] = "LFF"
                path.write_text(json.dumps(manifest), encoding="utf-8")
                with self.assertRaisesRegex(ValueError, "requires a probe"):
                    route.compare_route(path)
                with patch.object(route.subprocess, "run",
                                  return_value=subprocess.CompletedProcess([], 0, b"level=1 x=13 y=12 direction=0")):
                    with self.assertRaisesRegex(ValueError, "declared pose"):
                        route.compare_route(path, **options)

    def test_optional_edition_controls_checked_before_probe(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as directory:
            root = Path(directory)
            (root / "exe").write_bytes(b"synthetic")
            (root / "memory").write_bytes(struct.pack("<HHH", 2, 9, 0))
            image = Image.new("RGB", (640, 480), (3, 3, 3))
            image.paste((0, 204, 204), (470, 300, 630, 330))
            image.save(root / "capture.png")
            manifest = dict(edition="f31j", executable="exe", memory_offset=0,
                            check_edition_controls=True,
                            frames=[dict(pose=[9, 0, 2], memory="memory", capture="capture.png")])
            path = root / "route.json"
            path.write_text(json.dumps(manifest), encoding="utf-8")
            options = dict(probe=root / "probe", data_dir=root, save=root / "save", work_dir=root)
            with patch.object(route, "dungeon_palette", return_value=[(i, i, i) for i in range(16)]), \
                 patch.object(route, "read_probe_viewport", return_value=bytes([3]) * (224 * 136)) as probe:
                with self.assertRaisesRegex(ValueError, "movement controls"):
                    route.compare_route(path, **options)
                probe.assert_not_called()
                image.paste((3, 3, 3), (470, 300, 630, 330))
                image.paste((0, 204, 204), (470, 395, 630, 425))
                image.save(root / "capture.png")
                self.assertEqual(route.compare_route(path, **options), [((9, 0, 2), 0, 0)])
                probe.assert_called_once()
                manifest["check_edition_controls"] = 1
                path.write_text(json.dumps(manifest), encoding="utf-8")
                with self.assertRaisesRegex(ValueError, "boolean"):
                    route.compare_route(path, **options)

    def test_pose_and_pixel_evidence(self):
        # Keep test files in the workspace instead of the system temp area.
        with tempfile.TemporaryDirectory(dir=ROOT) as directory:
            root = Path(directory)
            (root / "exe").write_bytes(b"synthetic")
            (root / "memory").write_bytes(b"xx" + struct.pack("<HHH", 2, 9, 0))
            (root / "indices").write_bytes(bytes([3]) * (224 * 136))
            image = Image.new("RGB", (448, 374), (3, 3, 3))
            image.save(root / "capture.png")
            manifest = {
                "edition": "f31j", "executable": "exe", "memory_offset": 2,
                "frames": [{"pose": [9, 0, 2], "memory": "memory",
                            "indexed": "indices", "capture": "capture.png"}],
            }
            path = root / "route.json"
            path.write_text(json.dumps(manifest), encoding="utf-8")
            palette = [(i, i, i) for i in range(16)]
            with patch.object(route, "dungeon_palette", return_value=palette):
                self.assertEqual(route.compare_route(path), [((9, 0, 2), 0, 0)])
                image.putpixel((1, 103), (4, 4, 4))
                image.save(root / "capture.png")
                self.assertEqual(route.compare_route(path), [((9, 0, 2), 1, 1)])
                manifest["frames"][0]["pose"] = [9, 1, 2]
                path.write_text(json.dumps(manifest), encoding="utf-8")
                with self.assertRaisesRegex(ValueError, "pose mismatch"):
                    route.compare_route(path)

    def test_probe_renders_only_after_pose_validation(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as directory:
            root = Path(directory)
            (root / "exe").write_bytes(b"synthetic")
            (root / "memory").write_bytes(struct.pack("<HHH", 2, 9, 0))
            Image.new("RGB", (448, 374), (3, 3, 3)).save(root / "capture.png")
            manifest = dict(edition="f31j", executable="exe", memory_offset=0,
                            frames=[dict(pose=[9, 0, 2], memory="memory", capture="capture.png")])
            path = root / "route.json"
            path.write_text(json.dumps(manifest), encoding="utf-8")
            def render(command, **kwargs):
                self.assertEqual(command[1], "ja")
                self.assertEqual(kwargs["env"]["FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE"], "ja")
                self.assertEqual(command[-3:], ["9", "0", "2"])
                Path(command[4]).write_bytes(bytes([3]) * (224 * 136))
            options = dict(probe=root / "probe", data_dir=root, save=root / "save", work_dir=root)
            with patch.object(route, "dungeon_palette", return_value=[(i, i, i) for i in range(16)]), \
                 patch.object(route.subprocess, "run", side_effect=render) as run:
                self.assertEqual(route.compare_route(path, **options), [((9, 0, 2), 0, 0)])
                self.assertEqual(run.call_count, 1)
                def render_new_game(command, **kwargs):
                    self.assertEqual(command[3], "--new-game")
                    Path(command[4]).write_bytes(bytes([3]) * (224 * 136))
                run.side_effect = render_new_game
                new_options = {key: value for key, value in options.items() if key != "save"}
                self.assertEqual(route.compare_route(path, new_game=True, **new_options),
                                 [((9, 0, 2), 0, 0)])
                manifest["frames"][0]["pose"] = [9, 1, 2]
                path.write_text(json.dumps(manifest), encoding="utf-8")
                with self.assertRaisesRegex(ValueError, "pose mismatch"):
                    route.compare_route(path, **options)
                self.assertEqual(run.call_count, 2)
            with self.assertRaisesRegex(ValueError, "require either"):
                route.compare_route(path, probe=root / "probe")
            with self.assertRaisesRegex(ValueError, "require either"):
                route.compare_route(path, new_game=True, **options)
            self.assertFalse(any(root.glob("tmp*")))

    def test_invalid_memory_is_rejected(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as directory:
            path = Path(directory) / "memory"
            path.write_bytes(b"\x00")
            with self.assertRaises(ValueError):
                route.read_pose(path, 0)
            with self.assertRaises(ValueError):
                route.read_pose(path, -1)

    def test_tsugaru_palette_pages(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as directory:
            path = Path(directory) / "palette.log"
            page0 = " ".join(["000000"] * 16)
            page1 = " ".join(["EEAA00"] * 16)
            block = f"16-Color Palette\nPage0:{page0}\nPage1:{page1}\n"
            path.write_text(block + block, encoding="utf-8")
            self.assertEqual(route.read_tsugaru_palettes(path, 1),
                             [[(238, 170, 0)] * 16] * 2)
            self.assertEqual(route.read_tsugaru_palettes(path, 0)[0], [(0, 0, 0)] * 16)
            with self.assertRaises(ValueError):
                route.read_tsugaru_palettes(path, True)
            path.write_text(block.replace("EEAA00", "ZZAA00", 1), encoding="utf-8")
            with self.assertRaises(ValueError):
                route.read_tsugaru_palettes(path, 1)
            path.write_bytes(("unrelated log line\r\n" + block.replace("\n", "\r\n")).encode())
            self.assertEqual(route.read_tsugaru_palettes(path, 1), [[(238, 170, 0)] * 16])
            path.write_text("16-Color Palette\nPage0:" + page0 + "\n" + block,
                            encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "incomplete"):
                route.read_tsugaru_palettes(path, 1)
            path.write_text(block + "16-Color Palette\nPage0:" + page0, encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "incomplete"):
                route.read_tsugaru_palettes(path, 1)

    def test_palette_dump_count_must_match_frames(self):
        with tempfile.TemporaryDirectory(dir=ROOT) as directory:
            root = Path(directory)
            (root / "exe").write_bytes(b"synthetic")
            page = " ".join(["000000"] * 16)
            block = f"16-Color Palette\nPage0:{page}\nPage1:{page}\n"
            (root / "palette").write_text(block * 2, encoding="utf-8")
            manifest = dict(edition="f31j", executable="exe", memory_offset=0,
                            palette_log="palette", palette_page=1, frames=[{}])
            path = root / "route.json"
            path.write_text(json.dumps(manifest), encoding="utf-8")
            with patch.object(route, "dungeon_palette", return_value=[]):
                with self.assertRaisesRegex(ValueError, "count"):
                    route.compare_route(path)


if __name__ == "__main__":
    unittest.main()
