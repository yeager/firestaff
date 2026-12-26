"""Validate the shipped static Treant export without external dependencies."""

import hashlib
import json
from pathlib import Path
import struct
import unittest

ASSET = Path(__file__).resolve().parents[1] / "assets-v2/creatures/dm2/treant"
SHA256 = "6155d5665bb3dfde0744561acbd7d6c80fe76433ab27d708fadc9ef5ad3f4b2b"


class TreantAssetTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = (ASSET / "model.glb").read_bytes()
        magic, version, length = struct.unpack_from("<4sII", cls.data)
        if (magic, version, length) != (b"glTF", 2, len(cls.data)):
            raise ValueError("Invalid GLB header")
        json_size, json_type = struct.unpack_from("<II", cls.data, 12)
        if json_type != 0x4E4F534A:
            raise ValueError("Missing JSON chunk")
        cls.doc = json.loads(cls.data[20:20 + json_size])
        offset = 20 + json_size
        size, kind = struct.unpack_from("<II", cls.data, offset)
        if kind != 0x004E4942 or offset + 8 + size != length:
            raise ValueError("Invalid binary chunk")
        cls.binary = cls.data[offset + 8:]

    def test_identity_and_geometry(self):
        self.assertEqual(hashlib.sha256(self.data).hexdigest(), SHA256)
        self.assertEqual(len(self.doc["meshes"]), 1)
        primitive, = self.doc["meshes"][0]["primitives"]
        self.assertEqual(primitive.get("mode", 4), 4)
        attrs = primitive["attributes"]
        counts = [self.doc["accessors"][attrs[key]]["count"]
                  for key in ("POSITION", "NORMAL", "TEXCOORD_0")]
        self.assertEqual(len(set(counts)), 1)
        accessor = self.doc["accessors"][primitive["indices"]]
        self.assertEqual(accessor["count"], 29982 * 3)
        self.assertIn(accessor["componentType"], (5123, 5125))
        view = self.doc["bufferViews"][accessor["bufferView"]]
        fmt, width = ("H", 2) if accessor["componentType"] == 5123 else ("I", 4)
        start = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
        end = start + accessor["count"] * width
        self.assertLessEqual(end, len(self.binary))
        indices = struct.unpack_from("<" + fmt * accessor["count"], self.binary, start)
        self.assertLess(max(indices), counts[0])

    def test_pbr_images_are_embedded(self):
        material, = self.doc["materials"]
        pbr = material["pbrMetallicRoughness"]
        self.assertAlmostEqual(pbr["roughnessFactor"], 0.78, places=5)
        for texture in (pbr["baseColorTexture"], material["normalTexture"]):
            image = self.doc["images"][self.doc["textures"][texture["index"]]["source"]]
            self.assertIn("bufferView", image)
            view = self.doc["bufferViews"][image["bufferView"]]
            start = view.get("byteOffset", 0)
            end = start + view["byteLength"]
            self.assertLessEqual(end, len(self.binary))
            self.assertTrue(self.binary[start:end].startswith(
                (b"\x89PNG\r\n\x1a\n", b"\xff\xd8")))

    def test_preview_is_png(self):
        self.assertEqual((ASSET / "preview.png").read_bytes()[:8],
                         b"\x89PNG\r\n\x1a\n")


if __name__ == "__main__":
    unittest.main()
