"""Check the actual GLB emitted by the optional DM2 idle authoring tool."""

import json
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/bob"))
from rig_dm2_thorn_demon import SOURCE, rig


def unpack_glb(blob):
    magic, version, length, size, kind = struct.unpack_from("<4sIII4s", blob)
    if (magic, version, length, kind) != (b"glTF", 2, len(blob), b"JSON"):
        raise ValueError("Invalid GLB header")
    count, kind = struct.unpack_from("<I4s", blob, size + 20)
    if kind != b"BIN\0" or count + size + 28 != len(blob):
        raise ValueError("Invalid BIN chunk")
    return json.loads(blob[20:20 + size]), blob[28 + size:]


class ThornDemonRigTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = SOURCE.read_bytes()
        cls.original, cls.payload = unpack_glb(source)
        cls.doc, cls.binary = unpack_glb(rig(source))

    def rows(self, index, fmt):
        accessor = self.doc["accessors"][index]
        view = self.doc["bufferViews"][accessor["bufferView"]]
        start = view["byteOffset"] + accessor.get("byteOffset", 0)
        stride = view.get("byteStride", struct.calcsize("<" + fmt))
        return [struct.unpack_from("<" + fmt, self.binary, start + i * stride)
                for i in range(accessor["count"])]

    def test_preserve_source(self):
        self.assertTrue(self.binary.startswith(self.payload))
        for key in ("materials", "images", "textures", "bufferViews", "accessors"):
            self.assertEqual(self.doc[key][:len(self.original[key])], self.original[key])
        with self.assertRaises(ValueError):
            rig(b"unreviewed model")

    def test_idle(self):
        skin = self.doc["skins"][self.doc["nodes"][0]["skin"]]
        self.assertEqual(skin["joints"], [1, 2])
        self.assertEqual(self.doc["nodes"][1]["children"], [2])
        clip, = self.doc["animations"]
        channel, = clip["channels"]
        self.assertEqual(channel["target"], dict(node=2, path="translation"))
        sampler = clip["samplers"][channel["sampler"]]
        self.assertEqual(self.rows(sampler["input"], "f"), [(i / 8,) for i in range(25)])
        lifts = self.rows(sampler["output"], "3f")
        self.assertEqual(len(lifts), 25)
        self.assertEqual(lifts[0], (0, 0, 0))
        self.assertEqual(lifts[0], lifts[-1])
        self.assertTrue(all(x == z == 0 and 0 <= y <= .006001 for x, y, z in lifts))
        self.assertAlmostEqual(lifts[12][1], .006)

    def test_grounded_skin(self):
        attrs = self.doc["meshes"][0]["primitives"][0]["attributes"]
        points = self.rows(attrs["POSITION"], "3f")
        weights = self.rows(attrs["WEIGHTS_0"], "4f")
        self.assertEqual(len(points), len(weights))
        self.assertEqual(self.rows(attrs["JOINTS_0"], "4B"), [(0, 1, 0, 0)] * len(points))
        grounded = moving = 0
        for (_, y, _), (base, lift, a, b) in zip(points, weights):
            self.assertAlmostEqual(base + lift, 1)
            self.assertTrue(0 <= lift <= 1 and a == b == 0)
            if y <= .095:
                self.assertEqual(lift, 0)
                grounded += 1
            if y > .3 and lift > .9:
                moving += 1
        self.assertGreater(grounded, 100)
        self.assertGreater(moving, 100)


if __name__ == "__main__":
    unittest.main()
