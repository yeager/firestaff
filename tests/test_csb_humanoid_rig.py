#!/usr/bin/env python3
"""Check the committed rig against the existing Bob mesh tables without Bob."""
import json
import pathlib
import re
import sys
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/csb_models"))
import export_humanoid_rig as rig


class HumanoidRigTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cfg = json.loads(rig.CONFIG.read_text())
        cls.mesh = rig.MESH.read_text()
        cls.output = rig.OUTPUT.read_text()

    def test_hierarchy(self):
        bones = self.cfg["bones"]
        self.assertEqual(len(bones), 16)
        self.assertEqual(len(set(b[0] for b in bones)), 16)
        self.assertEqual(bones[0][1], -1)
        for i, (_, parent, radius) in enumerate(bones[1:], 1):
            self.assertTrue(0 <= parent < i)
            self.assertGreater(radius, 0)
        self.assertIn("csb_rig_parent[16]", self.output)

    def test_all_poses_bind_and_influences(self):
        all_counts = set()
        for model in rig.MODELS:
            for pose in rig.MODELS[model]:
                name = model + pose
                with self.subTest(name=name):
                    points = rig.mesh_points(name, self.mesh)
                    match = re.search(
                        r"static const CSB_RigWeight csb_rig_" + name +
                        r"_weights\[\] = \{(.*?)\n\};", self.output, re.S)
                    self.assertIsNotNone(match)
                    pairs = re.findall(r"\{\{([\d,]+)\},\{([\d,]+)\}\}", match[1])
                    self.assertEqual(len(pairs), len(points))
                    influences = set()
                    for ids, weights in pairs:
                        ids, weights = list(map(int, ids.split(","))), list(map(int, weights.split(",")))
                        self.assertEqual(len(ids), 4)
                        self.assertEqual(len(weights), 4)
                        self.assertEqual(sum(weights), 255)
                        self.assertTrue(all(0 <= i < 16 for i in ids))
                        self.assertTrue(all(0 <= w <= 255 for w in weights))
                        influences.update(i for i, w in zip(ids, weights) if w)
                    self.assertTrue({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15} <= influences)
                    self.assertIn(f"bob_{name}_vertices, bob_{name}_faces", self.output)
                    all_counts.add(len(points))
        self.assertGreater(len(all_counts), 1)

    def test_armour_weapons_and_visors_are_rigid(self):
        for pose in rig.POSES:
            name = "animated_armour" + pose
            with self.subTest(name=name):
                weights = re.search(
                    r"static const CSB_RigWeight csb_rig_" + name +
                    r"_weights\[\] = \{(.*?)\n\};", self.output, re.S)[1]
                pairs = [(list(map(int, a.split(","))), list(map(int, b.split(","))))
                         for a, b in re.findall(r"\{\{([\d,]+)\},\{([\d,]+)\}\}", weights)]
                faces = re.search(r"static const CSB_BobFace bob_" + name +
                                  r"_faces\[\] = \{(.*?)\n\};", self.mesh, re.S)[1]
                seen = set()
                for corners, color in re.findall(r"\{\{([\d, ]+)\}, (\d+)\}", faces):
                    color = int(color)
                    if color not in (2, 3):
                        continue
                    seen.add(color)
                    for vertex in map(int, corners.split(",")):
                        ids, ws = pairs[vertex]
                        self.assertEqual(ws[0], 255)
                        self.assertIn(ids[0], (6, 9) if color == 2 else (3,))
                self.assertEqual(seen, {2, 3})

    def test_order_face_and_eyes_follow_head(self):
        weights = self.output.split("csb_rig_lord_order_weights[] = {")[1].split("};")[0]
        pairs = re.findall(r"\{\{([\d,]+)\},\{([\d,]+)\}\}", weights)
        faces = self.mesh.split("bob_lord_order_faces[] = {")[1].split("};")[0]
        seen = set()
        for corners, color in re.findall(r"\{\{([\d, ]+)\}, ([13])\}", faces):
            seen.add(color)
            for vertex in map(int, corners.split(",")):
                self.assertEqual(pairs[vertex], ("3,0,0,0", "255,0,0,0"))
        self.assertEqual(seen, {"1", "3"})

    def test_quantization(self):
        ids, weights = rig.quantize([(3, 0.6), (5, 0.3), (6, 0.1)])
        self.assertEqual(ids[:3], (3, 5, 6))
        self.assertEqual(sum(weights), 255)
        with self.assertRaises(ValueError):
            rig.quantize([])
        with self.assertRaises(ValueError):
            rig.quantize([(16, 1)])


if __name__ == "__main__":
    unittest.main()
