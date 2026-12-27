"""Small synthetic static GLBs exercise the offline converter and native ABI."""

import copy
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import import_dm1_tripo_glb as tripo


def pack(doc, binary):
    header = json.dumps(doc).encode()
    header += b" " * (-len(header) % 4)
    binary += b"\0" * (-len(binary) % 4)
    return (struct.pack("<4sIII4s", b"glTF", 2, 28 + len(header) + len(binary),
                        len(header), b"JSON") +
            header + struct.pack("<I4s", len(binary), b"BIN\0") + binary)


def fixture():
    # An interleaved triangle with U16 normalized UVs, colors and indexed faces.
    vertices = b"".join(struct.pack("<3f2H4B", x, y, 0, u, v, 255, 128, 255, 255)
                        for x, y, u, v in [(0, 0, 0, 0), (1, 0, 65535, 0), (0, 1, 0, 65535)])
    image = Image.new("RGB", (2, 2))
    image.putdata([(255, 0, 0), (0, 255, 0), (0, 0, 128), (0, 0, 0)])
    out = io.BytesIO()
    image.save(out, format="PNG")
    blob = vertices + struct.pack("<III", 0, 1, 2) + out.getvalue()
    doc = {
        "asset": {"version": "2.0"},
        "scene": 0, "scenes": [{"nodes": [0]}],
        "nodes": [{"translation": [3, 5, 0], "children": [1]},
                  {"scale": [-2, 1, 1], "mesh": 0}],
        "buffers": [{"byteLength": len(blob)}],
        "bufferViews": [
            {"buffer": 0, "byteLength": 60, "byteStride": 20},
            {"buffer": 0, "byteOffset": 60, "byteLength": 12},
            {"buffer": 0, "byteOffset": 72, "byteLength": len(blob)-72}],
        "accessors": [
            {"bufferView": 0, "count": 3, "componentType": 5126, "type": "VEC3"},
            {"bufferView": 0, "count": 3, "byteOffset": 12, "componentType": 5123,
             "type": "VEC2", "normalized": True},
            {"bufferView": 0, "count": 3, "byteOffset": 16, "componentType": 5121,
             "type": "VEC4", "normalized": True},
            {"bufferView": 1, "count": 3, "componentType": 5125, "type": "SCALAR"}],
        "meshes": [{"primitives": [{"attributes": {"POSITION": 0, "TEXCOORD_0": 1,
                                                    "COLOR_0": 2}, "indices": 3, "material": 0}]}],
        "materials": [{"pbrMetallicRoughness": {"baseColorFactor": [0.4, 1, 1, 1],
                         "baseColorTexture": {"index": 0}, "roughnessFactor": 0.6,
                         "metallicFactor": 0.25}}],
        "textures": [{"source": 0, "sampler": 0}],
        "samplers": [{"wrapS": 33071, "wrapT": 33071}],
        "images": [{"bufferView": 2, "mimeType": "image/png"}]}
    return doc, blob


class TripoGLB(unittest.TestCase):
    def setUp(self):
        self.doc, self.blob = fixture()

    def test_normal_map_bake_tangent_and_mirrored_uv(self):
        xyz = np.array([[0., 0., 0.], [1., 0., 0.], [0., 1., 0.]])
        faces = np.array([[0, 1, 2]])
        uv = xyz[:, :2].copy()
        normals = np.tile([0., 0., 1.], (3, 1))
        samples = np.tile([0.8, 0.5, 0.9], (3, 1))
        result = tripo.bake_normal_map(xyz, faces, uv, normals, samples, 1)
        np.testing.assert_allclose(result, np.tile([0.6, 0., 0.8], (3, 1)))
        uv[:, 0] *= -1
        result = tripo.bake_normal_map(xyz, faces, uv, normals, samples, 1)
        np.testing.assert_allclose(result, np.tile([-0.6, 0., 0.8], (3, 1)))
        uv[:] = 0
        np.testing.assert_allclose(
            tripo.bake_normal_map(xyz, faces, uv, normals, samples, 1), normals)
        with self.assertRaises(ValueError):
            tripo.bake_normal_map(xyz, faces, uv, normals, samples, -1)

    def test_normal_map_baking_is_opt_in(self):
        self.doc["materials"][0]["normalTexture"] = {"index": 0, "scale": 0.5}
        glb = tripo.Glb(pack(self.doc, self.blob))
        ordinary = tripo.mesh_data(glb)[0][:, 3:6]
        baked = tripo.mesh_data(glb, bake_normals=True)[0][:, 3:6]
        self.assertFalse(np.allclose(ordinary, baked))
        self.assertTrue(np.isfinite(baked).all())
        np.testing.assert_allclose(np.linalg.norm(baked, axis=1), 1)

    def test_texture_projection_and_mirrored_node(self):
        points, indices, materials, count, _ = tripo.mesh_data(tripo.Glb(pack(self.doc, self.blob)))
        self.assertEqual(indices, [0, 2, 1])
        self.assertEqual(count, 1)
        self.assertEqual(materials[0][0], 0)
        np.testing.assert_allclose(points[:, [8, 13]], [[0.6, 0.25]]*3)
        np.testing.assert_allclose(points[:, :3], [[1.8, 0, 0], [-1.8, 0, 0], [1.8, 1.8, 0]])
        np.testing.assert_allclose(points[:, 3:6], [[0, 0, 1]]*3)
        np.testing.assert_allclose(points[:, 6:8], [[0, 0], [1, 0], [0, 1]])
        np.testing.assert_allclose(points[:, 10:13], [[0.4, 0, 0], [0, 128/255, 0],
                                                    [0, 0, 0.2158605001]], rtol=1e-8)

    def test_static_item_identity(self):
        raw = pack(self.doc, self.blob)
        output = tripo.generate(raw, None, item=(5, 5))
        self.assertIn("dm1_tripo_item_5_05_import", output)
        self.assertIn("PC34 item 5/5", output)
        for item in ((4, 0), (5, 46), (9, 1), (10, -1)):
            with self.assertRaises(ValueError):
                tripo.generate(raw, None, item=item)

    def test_weld_preserves_corner_uv_and_linear_pbr(self):
        # Split the first triangle's origin across an atlas seam.
        quad = (self.blob[:60] + struct.pack("<3f2H4B", 0, 0, 0, 65535, 0, 255, 128, 255, 255)
                + struct.pack("<6I", 0, 1, 2, 3, 1, 2) + self.blob[72:])
        self.doc["buffers"][0]["byteLength"] = len(quad)
        self.doc["bufferViews"][0]["byteLength"] = 80
        self.doc["bufferViews"][1].update(byteOffset=80, byteLength=24)
        self.doc["bufferViews"][2].update(byteOffset=104)
        for a in self.doc["accessors"][:3]:
            a["count"] = 4
        self.doc["accessors"][3]["count"] = 6
        self.doc["materials"][0]["pbrMetallicRoughness"]["metallicRoughnessTexture"] = {"index": 0}
        raw = pack(self.doc, quad)
        data, ids, _, count, seams = tripo.mesh_data(tripo.Glb(raw), weld_seams=True)
        self.assertEqual((len(data), count), (3, 2))
        self.assertEqual(ids[:3], ids[3:])
        self.assertEqual(len(seams), 1)
        self.assertEqual(seams[0][0], 3)
        np.testing.assert_allclose(seams[0][1], [1, 0, 0.6, 0, 0, 128/255, 0, 0, 0, 1])
        self.assertAlmostEqual(data[ids[1], 13], 128/255*0.25)
        self.assertIn("dm1_tripo_10_corners", tripo.generate(raw, 10, weld_seams=True))

        with self.assertRaisesRegex(ValueError, "requires --weld-seams"):
            tripo.generate(raw, 10, average_seam_colors=True)
        data, ids, _, _, seams = tripo.mesh_data(
            tripo.Glb(raw), weld_seams=True, average_seam_colors=True)
        np.testing.assert_allclose(data[ids[0], 10:13], [0.2, 64/255, 0])
        np.testing.assert_allclose(seams[0][1], [1, 0, 0.6, 0, 0.2, 64/255, 0, 0, 0, 1])

    def test_smoothing_welds_positions_and_limits_displacement(self):
        points = np.array([[0., 0, 0], [1., 0, 0], [0., 1, 0], [0., 0, 1], [0., 0, 0]])
        faces = np.array([[0, 2, 1], [4, 1, 3], [0, 3, 2], [1, 2, 3]])
        xyz, normals = tripo.smooth_geometry(points, faces, 2)
        np.testing.assert_array_equal(xyz[0], xyz[4])
        np.testing.assert_array_equal(normals[0], normals[4])
        np.testing.assert_array_equal(xyz, tripo.smooth_geometry(points, faces, 2)[0])
        distance = np.linalg.norm(xyz - points, axis=1)
        self.assertTrue(np.all((distance > 0) & (distance <= 0.0300001)))
        np.testing.assert_allclose(np.linalg.norm(normals, axis=1), 1)
        # Keep tiny components from collapsing even when larger parts move.
        points = np.vstack([points, points[:4] * 0.001 + 2])
        faces = np.vstack([faces, (faces % 4) + 5])
        xyz, _ = tripo.smooth_geometry(points, faces, 9)
        def area(coords):
            a, b, c = coords[faces].transpose(1, 0, 2)
            return np.cross(b - a, c - a)
        original = area(points)
        self.assertTrue((np.sum(original * area(xyz), axis=1) >=
                         0.1 * np.sum(original * original, axis=1)).all())
        raw = pack(self.doc, self.blob)
        with self.assertRaisesRegex(ValueError, "closed"):
            tripo.generate(raw, 10, smooth=1)
        with self.assertRaisesRegex(ValueError, "smoothing passes"):
            tripo.generate(raw, 10, smooth=13)

    def test_largest_component_across_atlas_seams(self):
        points = np.array([[0, 0, 0], [1, 0, 0], [0, 1, 0],
                           [0, 0, 0], [0, 1, 0], [0, 0, 1],
                           [5, 0, 0], [6, 0, 0], [6, 1, 0]], dtype="<f4")
        # A detached triangle comes first, then two triangles sharing
        # identical positions but with different attribute indices.
        faces = np.array([[6, 7, 8], [0, 1, 2], [3, 4, 5]], dtype="<u2")
        np.testing.assert_array_equal(tripo.largest_component(points, faces), faces[1:])
        np.testing.assert_array_equal(tripo.largest_component(points, faces[:2]), faces[:1])
        xyz, ids = points.tobytes(), faces.tobytes()
        self.doc["buffers"] = [{"byteLength": len(xyz) + len(ids)}]
        self.doc["bufferViews"] = [{"buffer": 0, "byteLength": len(xyz)},
                                   {"buffer": 0, "byteOffset": len(xyz), "byteLength": len(ids)}]
        self.doc["accessors"] = [
            {"bufferView": 0, "count": 9, "componentType": 5126, "type": "VEC3"},
            {"bufferView": 1, "count": 9, "componentType": 5123, "type": "SCALAR"}]
        self.doc["meshes"] = [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 1}]}]
        for field in ("materials", "textures", "images", "samplers"):
            del self.doc[field]
        raw = pack(self.doc, xyz + ids)
        before, _, _, _, _ = tripo.mesh_data(tripo.Glb(raw))
        self.assertEqual(len(before), 9)
        data, ids, _, total, seams = tripo.mesh_data(
            tripo.Glb(raw), weld_seams=True, keep_largest=True)
        self.assertEqual((len(data), len(ids), total, len(seams)), (4, 6, 3, 2))
        self.assertLess(data[:, 0].max(), 2)
        generated = tripo.generate(raw, 2, weld_seams=True, keep_largest=True,
                                   fit_bob_depth=True)
        self.assertIn("largest component per primitive, Bob depth/height", generated)

    def test_depth_fit_preserves_front_and_transforms_all_normals(self):
        data = np.zeros((2, 14))
        data[:, :6] = [[0, 0, -0.5, 0.6, 0, 0.8], [1, 1.8, 0.5, 0, 0.8, 0.6]]
        original = data.copy()
        sample = np.zeros(10)
        sample[7:] = [0.8, 0, 0.6]
        ratio = tripo.bob_depth_ratio(2)
        self.assertGreater(ratio, 0)
        self.assertNotEqual(ratio, tripo.bob_depth_ratio(10))
        tripo.fit_depth(data, [(0, sample)], ratio)
        np.testing.assert_array_equal(data[:, :2], original[:, :2])
        self.assertAlmostEqual(np.ptp(data[:, 2]) / 1.8, ratio)
        np.testing.assert_allclose(np.linalg.norm(data[:, 3:6], axis=1), 1)
        self.assertAlmostEqual(np.linalg.norm(sample[7:]), 1)
        self.assertAlmostEqual(data[0, 5] / data[0, 3], (0.8/0.6) / (1.8 * ratio))
        self.assertAlmostEqual(sample[9] / sample[7], (0.6/0.8) / (1.8 * ratio))
        with self.assertRaisesRegex(ValueError, "zero depth"):
            tripo.generate(pack(self.doc, self.blob), 2, fit_bob_depth=True)

    def test_giggler_adjustment_rejects_unreviewed_input(self):
        with self.assertRaisesRegex(ValueError, "reviewed four-view"):
            tripo.generate(pack(self.doc, self.blob), 2, weld_seams=True,
                           correct_four_view_giggler=True)
        with self.assertRaisesRegex(ValueError, "reviewed realistic"):
            tripo.generate(pack(self.doc, self.blob), 2, weld_seams=True, realistic_giggler=True)

    def test_pain_rat_rejects_unreviewed_input(self):
        with self.assertRaisesRegex(ValueError, "reviewed Pain Rat"):
            tripo.generate(pack(self.doc, self.blob), 4, weld_seams=True,
                           bake_normals=True, pain_rat=True)

    def test_screamer_rejects_unreviewed_input_before_decoding(self):
        with self.assertRaisesRegex(ValueError, "reviewed PC34 Screamer"):
            tripo.generate(pack(self.doc, self.blob), 6, screamer=True)

    def test_golem_finish_rejects_unreviewed_input(self):
        with self.assertRaisesRegex(ValueError, "reviewed PC34 Stone Golem"):
            tripo.generate(pack(self.doc, self.blob), 9, weld_seams=True,
                           average_seam_colors=True, stone_golem=True)

    def test_ruster_rejects_unreviewed_input(self):
        with self.assertRaisesRegex(ValueError, "reviewed PC34 Ruster"):
            tripo.generate(pack(self.doc, self.blob), 5, weld_seams=True,
                           average_seam_colors=True, ruster=True)

    def test_black_flame_rejects_unreviewed_input(self):
        with self.assertRaisesRegex(ValueError, "reviewed PC34 Black Flame"):
            tripo.generate(pack(self.doc, self.blob), 11, weld_seams=True, smooth=10,
                           average_seam_colors=True, bake_normals=True, black_flame=True)

    def test_ghost_rejects_unreviewed_input(self):
        with self.assertRaisesRegex(ValueError, "reviewed PC34 Ghost"):
            tripo.generate(pack(self.doc, self.blob), 8, weld_seams=True, smooth=5,
                           average_seam_colors=True, bake_normals=True, ghost=True)

    def test_rockpile_rejects_unreviewed_input(self):
        with self.assertRaisesRegex(ValueError, "reviewed PC34 Rockpile"):
            tripo.generate(pack(self.doc, self.blob), 7, weld_seams=True, smooth=10,
                           average_seam_colors=True, keep_largest=True, bake_normals=True,
                           rockpile=True)

    def test_swamp_slime_rejects_unreviewed_input(self):
        with self.assertRaisesRegex(ValueError, "reviewed realistic Swamp Slime"):
            tripo.generate(pack(self.doc, self.blob), 1, weld_seams=True,
                           bake_normals=True, swamp_slime=True)

    def test_wizard_eye_rejects_unreviewed_input(self):
        with self.assertRaisesRegex(ValueError, "reviewed Wizard Eye"):
            tripo.generate(pack(self.doc, self.blob), 3, weld_seams=True, wizard_eye=True)

    def test_instances_and_materials(self):
        self.doc["nodes"][0]["children"].append(2)
        self.doc["nodes"].append({"mesh": 1, "translation": [0, 0, 2],
                                  "rotation": [0, 1, 0, 0]})
        mesh = copy.deepcopy(self.doc["meshes"][0])
        del mesh["primitives"][0]["indices"]
        mesh["primitives"][0]["material"] = 1
        self.doc["meshes"].append(mesh)
        self.doc["materials"].append({})
        data, ids, mats, count, _ = tripo.mesh_data(tripo.Glb(pack(self.doc, self.blob)))
        self.assertEqual((ids, count, len(mats)), ([0, 2, 1, 3, 4, 5], 2, 2))
        np.testing.assert_allclose(data[:, 2], [-1.8]*3 + [1.8]*3)
        np.testing.assert_allclose(data[:, 9], [0]*3 + [1]*3)

    def test_reject_invalid_geometry_and_unsupported_data(self):
        bad = [
            lambda d: d["bufferViews"][0].update(byteLength=46),
            lambda d: d["accessors"][0].update(count=9999),
            lambda d: d["accessors"][1].update(count=2),
            lambda d: d["nodes"][0].update(children=[0]),
            lambda d: d["nodes"][1].update(scale=[0, 1, 1]),
            lambda d: d["images"][0].update(uri="external.png"),
            lambda d: d["buffers"][0].update(uri="external.bin"),
            lambda d: d.update(animations=[{}]),
            lambda d: d.update(extensionsRequired=["KHR_draco_mesh_compression"]),
            lambda d: d["meshes"][0]["primitives"][0].update(mode=1)]
        for change in bad:
            doc = copy.deepcopy(self.doc)
            change(doc)
            with self.assertRaises(ValueError):
                tripo.generate(pack(doc, self.blob), 1)
        for blob in (self.blob[:60] + struct.pack("<I", 3) + self.blob[64:],
                     struct.pack("<f", float("nan")) + self.blob[4:]):
            with self.assertRaises(ValueError):
                tripo.generate(pack(self.doc, blob), 1)
        with self.assertRaises(ValueError):
            tripo.generate(pack(self.doc, self.blob)[:-1], 1)
        with self.assertRaises(ValueError):
            tripo.generate(pack(self.doc, self.blob), 27)

    def test_native_limits(self):
        primitive = self.doc["meshes"][0]["primitives"][0]
        self.doc["meshes"][0]["primitives"] = [primitive] * 5462
        with self.assertRaisesRegex(ValueError, "too many triangles"):
            tripo.generate(pack(self.doc, self.blob), 1)
        self.doc["materials"] = [{}] * 5
        self.doc["meshes"][0]["primitives"] = [dict(primitive, material=i) for i in range(5)]
        with self.assertRaisesRegex(ValueError, "material slots"):
            tripo.generate(pack(self.doc, self.blob), 1)

    @unittest.skipUnless(importlib.util.find_spec("fast_simplification") and
                         importlib.util.find_spec("scipy"), "optional reduction packages")
    def test_reduce_oversized_grid(self):
        n = 55
        points = [(x, y, (x+y) % 3 / 10) for y in range(n) for x in range(n)]
        faces = []
        for y in range(n - 1):
            for x in range(n - 1):
                i = x + y*n
                faces.extend((i, i+1, i+n, i+1, i+n+1, i+n))
        xyz = np.asarray(points, dtype="<f4").tobytes()
        ids = np.asarray(faces, dtype="<u2").tobytes()
        self.doc["buffers"] = [{"byteLength": len(xyz) + len(ids)}]
        self.doc["bufferViews"] = [{"buffer": 0, "byteLength": len(xyz)},
                                   {"buffer": 0, "byteOffset": len(xyz), "byteLength": len(ids)}]
        self.doc["accessors"] = [
            {"bufferView": 0, "count": n*n, "componentType": 5126, "type": "VEC3"},
            {"bufferView": 1, "count": len(faces), "componentType": 5123, "type": "SCALAR"}]
        self.doc["meshes"] = [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 1}]}]
        for field in ("materials", "textures", "images", "samplers"):
            del self.doc[field]
        raw = pack(self.doc, xyz + ids)
        with self.assertRaisesRegex(ValueError, "too many triangles"):
            tripo.generate(raw, 0)
        data, indices, _, source, _ = tripo.mesh_data(tripo.Glb(raw), 1200)
        self.assertEqual(source, len(faces)//3)
        self.assertLessEqual(len(indices), 3600)
        self.assertLess(max(indices), len(data))
        np.testing.assert_allclose(np.linalg.norm(data[:, 3:6], axis=1), 1)
        self.assertEqual(tripo.generate(raw, 0, 1200), tripo.generate(raw, 0, 1200))

    def test_realistic_mummy_tint_preserves_surface_detail(self):
        data = np.zeros((2, 14))
        data[:, 10:13] = [[.1, .05, .02], [.6, .3, .1]]
        sample = np.zeros(10)
        sample[4:7] = data[0, 10:13]
        tripo.tint_realistic_mummy(data, [0], [(0, sample)])
        np.testing.assert_allclose(sample[4:7], data[0, 10:13])
        self.assertGreater(data[1, 11], data[0, 11] * 3)
        self.assertLess(data[1, 10] - data[1, 12], .13)
        with self.assertRaisesRegex(ValueError, "reviewed realistic Mummy"):
            tripo.generate(pack(self.doc, self.blob), 10, weld_seams=True,
                           bake_normals=True, realistic_mummy=True)

    def test_compile_and_read_native_data(self):
        raw = pack(self.doc, self.blob)
        data = tripo.generate(raw, 10)
        self.assertEqual(data, tripo.generate(raw, 10))
        self.assertIn(hashlib.sha256(raw).hexdigest(), data)
        with tempfile.TemporaryDirectory(dir=ROOT) as folder:
            directory = Path(folder)
            (directory / "mesh.inc").write_text(data)
            (directory / "reader.c").write_text("""
#include "mesh.inc"
int main(void){
 const DM1ModernCreatureMesh *m=&dm1_tripo_10_mesh;
 return !(m->vertexCount==3 && m->indexCount==3 && m->indices[1]==2 &&
          m->vertices[1].u==1 && m->vertices[1].nz==1 &&
          dm1_tripo_10_import.surfaces[0].baseColor[0]==0.4f &&
          dm1_tripo_10_import.surfaces[0].metallic==0.25f && dm1_tripo_10_materials[0].metallic==0.25f);
}
""")
            subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-I", ROOT / "include", "reader.c", "-o", "reader"],
                           cwd=directory, check=True)
            subprocess.run([directory / "reader"], check=True)


if __name__ == "__main__":
    unittest.main()
