#!/usr/bin/env python3
"""Offline GLB 2.0 to static DM1ModernCreatureMesh converter for Tripo exports."""

import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import struct

import numpy as np


MAX_VERTICES = 4096
MAX_FACES = 16384 // 3
MAX_INPUT = 256 * 1024 * 1024
MAX_SAMPLES = 4_000_000


def require(condition, message):
    if not condition:
        raise ValueError(message)


def uint(value):
    require(type(value) is int and value >= 0, "expected a nonnegative integer")
    return value


def vector(values, size):
    result = np.asarray(values, dtype=float)
    require(result.shape == (size,) and np.isfinite(result).all(), "invalid vector")
    return result


def normalized(values):
    lengths = np.linalg.norm(values, axis=1)
    require(np.isfinite(lengths).all() and (lengths > 0).all(), "invalid normals")
    return values / lengths[:, None]


def transform(node):
    if "matrix" in node:
        require(not {"translation", "scale", "rotation"}.intersection(node), "mixed matrix and TRS")
        matrix = vector(node["matrix"], 16).reshape(4, 4).T
        require(np.array_equal(matrix[3], [0, 0, 0, 1]), "non-affine matrix")
        return matrix
    x, y, z, w = vector(node.get("rotation", [0, 0, 0, 1]), 4)
    require(abs(x*x + y*y + z*z + w*w - 1) < 1e-5, "invalid quaternion")
    matrix = np.eye(4)
    matrix[:3, :3] = [
        [1-2*(y*y+z*z), 2*(x*y-z*w), 2*(x*z+y*w)],
        [2*(x*y+z*w), 1-2*(x*x+z*z), 2*(y*z-x*w)],
        [2*(x*z-y*w), 2*(y*z+x*w), 1-2*(x*x+y*y)]]
    matrix[:3, :3] *= vector(node.get("scale", [1, 1, 1]), 3)
    matrix[:3, 3] = vector(node.get("translation", [0, 0, 0]), 3)
    return matrix


class Glb:
    def __init__(self, raw):
        require(28 <= len(raw) <= MAX_INPUT, "invalid GLB size")
        require(struct.unpack_from("<4sII", raw) == (b"glTF", 2, len(raw)), "expected GLB 2.0")
        n, kind = struct.unpack_from("<I4s", raw, 12)
        require(kind == b"JSON" and n % 4 == 0 and n + 28 <= len(raw), "invalid JSON chunk")
        m, kind = struct.unpack_from("<I4s", raw, n + 20)
        require(kind == b"BIN\0" and m % 4 == 0 and n + m + 28 == len(raw), "invalid BIN chunk")
        doc = self.doc = json.loads(raw[20:20+n])
        require(doc["asset"]["version"] == "2.0", "expected glTF 2.0")
        require(not doc.get("extensionsRequired"), "required GLB extensions are unsupported")
        require(not doc.get("animations") and not doc.get("skins"), "use a static export")
        require(len(doc["buffers"]) == 1 and "uri" not in doc["buffers"][0], "expected embedded BIN")
        length = uint(doc["buffers"][0]["byteLength"])
        require(0 <= m - length <= 3, "incorrect BIN length")
        self.binary = memoryview(raw)[28+n:28+n+length]

    def view(self, index):
        view = self.doc["bufferViews"][uint(index)]
        require(uint(view["buffer"]) == 0 and not view.get("extensions"), "unsupported buffer view")
        start = uint(view.get("byteOffset", 0))
        end = start + uint(view["byteLength"])
        require(end <= len(self.binary), "buffer view exceeds BIN")
        return self.binary[start:end], view.get("byteStride")

    def read(self, index, shapes, components):
        item = self.doc["accessors"][uint(index)]
        kind = item["componentType"]
        require("sparse" not in item and item["type"] in shapes and kind in components,
                "unsupported accessor format")
        dtype = np.dtype({5121: "u1", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[kind])
        width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[item["type"]]
        data, stride = self.view(item["bufferView"])
        size = width * dtype.itemsize
        stride = size if stride is None else uint(stride)
        start = uint(item.get("byteOffset", 0))
        count = uint(item["count"])
        require(0 < count <= MAX_SAMPLES * 3 and size <= stride <= 252 and
                stride % dtype.itemsize == 0 and start % dtype.itemsize == 0 and
                start + (count - 1) * stride + size <= len(data), "accessor exceeds view or bad stride")
        result = np.ndarray((count, width), dtype, data, start, (stride, dtype.itemsize))
        require(np.isfinite(result).all(), "non-finite accessor")
        if width == 1:
            require(not item.get("normalized"), "normalized indices")
            return result.ravel()
        require(count <= MAX_SAMPLES, "too many vertices")
        if kind != 5126:
            require(item.get("normalized") is True, "integer attribute must be normalized")
            return result / np.iinfo(dtype).max
        return result.astype(float)

    def instances(self):
        scene = self.doc["scenes"][uint(self.doc.get("scene", 0))]
        stack = [(index, np.eye(4)) for index in reversed(scene["nodes"])]
        seen = set()
        while stack:
            index, parent = stack.pop()
            node = self.doc["nodes"][uint(index)]
            require(index not in seen, "repeated or cyclic node")
            seen.add(index)
            require("skin" not in node and "weights" not in node, "unsupported animated node")
            world = parent @ transform(node)
            require(np.isfinite(world).all(), "invalid world transform")
            stack.extend((child, world) for child in reversed(node.get("children", [])))
            if "mesh" in node:
                mesh = self.doc["meshes"][uint(node["mesh"])]
                for primitive in mesh["primitives"]:
                    yield primitive, world

    def sample(self, ref, uv, *, srgb=True):
        from PIL import Image

        texture = self.doc["textures"][uint(ref["index"])]
        require(ref.get("texCoord", 0) == 0 and not ref.get("extensions"), "unsupported texture mapping")
        image = self.doc["images"][uint(texture["source"])]
        require(image["mimeType"] in ("image/png", "image/jpeg") and "uri" not in image,
                "expected embedded PNG or JPEG")
        data, _ = self.view(image["bufferView"])
        sampler = self.doc["samplers"][uint(texture["sampler"])] if "sampler" in texture else {}
        with Image.open(io.BytesIO(data), formats=["PNG", "JPEG"]) as pic:
            require(pic.width * pic.height <= 4096**2, "texture exceeds 16 megapixels")
            pixels = np.asarray(pic.convert("RGB"))
        coords = []
        for v, dim, prop in zip(uv.T, pic.size, ("wrapS", "wrapT")):
            mode = sampler.get(prop, 10497)
            if mode == 10497:
                v = v % 1
            elif mode == 33648:
                v = 1 - abs(v % 2 - 1)
            else:
                require(mode == 33071, "unsupported texture wrapping")
            coords.append(np.clip(v * dim, 0, dim - 1).astype(int))
        rgb = pixels[coords[1], coords[0]] / 255.0
        if not srgb:
            return rgb
        return np.where(rgb <= 0.04045, rgb / 12.92, ((rgb + 0.055) / 1.055)**2.4)


def reduce_mesh(points, faces, budget):
    import fast_simplification
    from scipy.spatial import cKDTree

    require(fast_simplification.__version__ == "0.2.0", "expected fast-simplification 0.2.0")
    xyz, tri = fast_simplification.simplify(points, faces.astype(np.int32), target_count=budget)
    a, b, c = xyz[tri].transpose(1, 0, 2)
    tri = tri[np.any(np.cross(b - a, c - a), axis=1)]
    require(len(tri) > 0, "reduction removed a primitive")
    keep, local = np.unique(tri.ravel(), return_inverse=True)
    xyz, tri = xyz[keep], local.reshape(-1, 3)
    # Transfer only within this primitive. Separate materials cannot bleed.
    _, ids = cKDTree(points).query(xyz, workers=1)
    return xyz, tri, ids


def largest_component(points, faces):
    """Keep the most triangles connected by exactly coincident positions."""
    xyz, inverse = np.unique(points, axis=0, return_inverse=True)
    triangles = inverse.ravel()[faces]
    parent = list(range(len(xyz)))

    def root(index):
        while parent[index] != index:
            parent[index] = parent[parent[index]]
            index = parent[index]
        return index

    for a, b, c in triangles.tolist():
        first = root(a)
        parent[root(b)] = first
        parent[root(c)] = first
    labels = [root(index) for index in triangles[:, 0]]
    _, first, counts = np.unique(labels, return_index=True, return_counts=True)
    # Resolve exact ties by the original face order.
    largest = np.min(first[counts == counts.max()])
    return faces[np.asarray(labels) == labels[largest]]


def bob_table_reader():
    """Read named arrays from the checked-in rest-pose and motion bake."""
    path = Path(__file__).resolve().parents[1] / "src/engine/dm1_modern_creature_bob.inc"
    source = path.read_text(encoding="ascii")

    def table(name, width):
        match = re.search(r"\b" + name + r"\[\]\s*=\s*\{(.*?)\};", source, re.S)
        require(match, f"missing Bob table {name}")
        values = np.fromstring(re.sub(r"[{}\s]", "", match[1]).rstrip(","), dtype=np.int64, sep=",")
        return values.reshape(-1, width)

    return table


def bob_depth_ratio(creature):
    """Read the rest-pose Z/Y extent from the checked-in Bob bake."""
    table = bob_table_reader()
    models = table("bobModels", 3)
    points = table("bobPoints", 4)
    require(0 <= creature < len(models), "missing Bob creature")
    start = models[creature, 0]
    end = models[creature + 1, 0] if creature + 1 < len(models) else len(points)
    require(0 <= start < end <= len(points), "invalid Bob point range")
    height, depth = np.ptp(points[start:end, 1:3], axis=0)
    require(height > 0 and depth > 0, "missing Bob body extent")
    return float(depth) / float(height)


def fit_depth(data, seams, ratio):
    """Scale Z only, transforming both vertex and split corner normals."""
    depth = np.ptp(data[:, 2])
    require(np.isfinite(ratio) and ratio > 0 and depth > 0, "invalid target or zero depth")
    factor = np.ptp(data[:, 1]) * ratio / depth
    data[:, 2] *= factor
    data[:, 5] /= factor
    data[:, 3:6] = normalized(data[:, 3:6])
    if seams:
        normals = np.array([sample[7:10] for _, sample in seams])
        normals[:, 2] /= factor
        for (_, sample), normal in zip(seams, normalized(normals)):
            sample[7:10] = normal


def smooth_geometry(points, faces, passes):
    """Relax coincident positions together and cap drift at 3% of mesh height."""
    xyz, inverse = np.unique(points, axis=0, return_inverse=True)
    inverse = inverse.ravel()
    triangles = inverse[faces]
    edges = np.vstack((triangles[:, [0, 1]], triangles[:, [1, 2]], triangles[:, [2, 0]]))
    edges, counts = np.unique(np.sort(edges, axis=1), axis=0, return_counts=True)
    require((counts == 2).all(), "smoothing requires a closed two-manifold primitive")
    boundary = np.ptp(xyz[:, 1]) * 0.03
    require(boundary > 0, "zero-height smoothing primitive")
    start, end = edges.T
    degree = np.bincount(edges.ravel())[:, None]
    rest = xyz.copy()

    def area_vectors(coords):
        a, b, c = coords[triangles].transpose(1, 0, 2)
        return np.cross(b - a, c - a)

    original = area_vectors(rest)
    area2 = np.sum(original * original, axis=1)
    require((area2 > 0).all(), "degenerate triangle")
    for _ in range(passes):
        summed = np.zeros_like(xyz)
        np.add.at(summed, start, xyz[end])
        np.add.at(summed, end, xyz[start])
        delta = xyz + 0.4 * (summed / degree - xyz) - rest
        length = np.linalg.norm(delta, axis=1, keepdims=True)
        candidate = rest + delta * (boundary / np.maximum(length, boundary))
        # Back off locally to prevent folded or collapsed slivers, including
        # tiny detached fragments of the retopologized mesh.
        for attempt in range(32):
            unsafe = np.sum(area_vectors(candidate) * original, axis=1) < 0.1 * area2
            if not unsafe.any():
                break
            affected = np.unique(triangles[unsafe])
            if attempt >= 8:
                candidate[affected] = xyz[affected]
            else:
                candidate[affected] = (xyz[affected] + candidate[affected]) * 0.5
        else:
            raise ValueError("smoothing failed to maintain face orientation")
        xyz = candidate
    cross = area_vectors(xyz)
    normals = np.zeros_like(xyz)
    for indices in triangles.T:
        np.add.at(normals, indices, cross)
    return xyz[inverse], normalized(normals)[inverse]


def bake_normal_map(xyz, faces, uv, normals, sampled, strength):
    """Approximate tangent-space normal texels at native mesh vertices."""
    require(np.isfinite(strength) and strength >= 0, "invalid normal scale")
    a, b, c = xyz[faces].transpose(1, 0, 2)
    ta, tb, tc = uv[faces].transpose(1, 0, 2)
    e1, e2, d1, d2 = b-a, c-a, tb-ta, tc-ta
    det = d1[:, 0]*d2[:, 1] - d1[:, 1]*d2[:, 0]
    valid = np.abs(det) > 1e-12
    tangent = np.zeros_like(xyz)
    bitangent = np.zeros_like(xyz)
    # Area weighting limits the influence of tiny UV triangles.
    weight = np.linalg.norm(np.cross(e1, e2), axis=1)
    scale = np.zeros_like(det)
    scale[valid] = weight[valid] / det[valid]
    t = (e1*d2[:, 1, None] - e2*d1[:, 1, None]) * scale[:, None]
    b = (e2*d1[:, 0, None] - e1*d2[:, 0, None]) * scale[:, None]
    for column in faces.T:
        np.add.at(tangent, column, t)
        np.add.at(bitangent, column, b)
    tangent -= normals * np.sum(normals*tangent, axis=1)[:, None]
    length = np.linalg.norm(tangent, axis=1)
    valid = length > 1e-12
    tangent[valid] /= length[valid, None]
    handed = np.where(np.sum(np.cross(normals, tangent)*bitangent, axis=1) < 0, -1, 1)
    bitangent = np.cross(normals, tangent) * handed[:, None]
    mapped = sampled*2 - 1
    mapped[:, :2] *= strength
    result = (tangent*mapped[:, 0, None] + bitangent*mapped[:, 1, None] +
              normals*mapped[:, 2, None])
    valid &= np.linalg.norm(result, axis=1) > 1e-12
    output = normals.copy()
    output[valid] = normalized(result[valid]) if valid.any() else output[valid]
    return output


def mesh_data(glb, target=None, weld_seams=False, smooth=0, average_seam_colors=False,
              keep_largest=False, bake_normals=False):
    require(not average_seam_colors or weld_seams, "color averaging requires --weld-seams")
    require(type(smooth) is int and 0 <= smooth <= 12, "invalid smoothing passes")
    if target is not None:
        require(1 <= target <= MAX_FACES, "invalid triangle budget")
    instances = list(glb.instances())
    counts = []
    for primitive, _ in instances:
        require(primitive.get("mode", 4) == 4 and not primitive.get("targets") and
                not primitive.get("extensions"), "expected ordinary triangle primitives")
        index = primitive.get("indices", primitive["attributes"]["POSITION"])
        count = uint(glb.doc["accessors"][uint(index)]["count"])
        require(count > 0 and count % 3 == 0, "invalid triangle count")
        counts.append(count // 3)
    total = sum(counts)
    require(0 < total <= MAX_SAMPLES, "empty or oversized scene")
    budget = min(target or MAX_FACES, total)
    require(keep_largest or target is not None or total <= MAX_FACES, "too many triangles, specify --triangles")
    require(budget >= len(counts), "budget smaller than primitive count")
    materials, vertices, indices, seams = {}, [], [], []
    for (primitive, world), count in zip(instances, counts):
        attrs = primitive["attributes"]
        xyz = glb.read(attrs["POSITION"], ("VEC3",), (5126,))
        size = len(xyz)
        linear = world[:3, :3]
        require(abs(np.linalg.det(linear)) > 1e-15, "singular transform")
        xyz = xyz @ linear.T + world[:3, 3]
        ids = (glb.read(primitive["indices"], ("SCALAR",), (5121, 5123, 5125))
               if "indices" in primitive else np.arange(size))
        require(ids.max() < size, "bad triangle index")
        faces = ids.astype(np.int64).reshape(-1, 3)
        if np.linalg.det(linear) < 0:
            faces = faces[:, [0, 2, 1]]
        if keep_largest:
            # Work before UV welding and reduction, inside a single material.
            faces = largest_component(xyz, faces)
        used, local = np.unique(faces.ravel(), return_inverse=True)
        xyz, faces = xyz[used], local.reshape(-1, 3)
        limit = 1 + (budget - len(counts)) * count // total if budget < total else count
        changed = target is not None and limit < len(faces)
        if changed:
            xyz, faces, nearest = reduce_mesh(xyz, faces, limit)
            used = used[nearest]
        require(weld_seams or len(vertices) + len(xyz) <= MAX_VERTICES,
                "too many vertices, try --weld-seams or lower --triangles")
        require(len(indices) + faces.size <= 3 * budget, "reducer did not meet triangle budget")

        def attr(name, shapes, components=(5126, 5121, 5123)):
            values = glb.read(attrs[name], shapes, components)
            require(len(values) == size, f"{name} count differs from POSITION")
            return values[used]

        if smooth:
            xyz, normals = smooth_geometry(xyz, faces, smooth)
        a, b, c = xyz[faces].transpose(1, 0, 2)
        cross = np.cross(b - a, c - a)
        require(np.any(cross, axis=1).all(), "degenerate triangle")
        if not smooth and not changed and "NORMAL" in attrs:
            normals = attr("NORMAL", ("VEC3",), (5126,)) @ np.linalg.inv(linear)
        elif not smooth:
            normals = np.zeros_like(xyz)
            for column in faces.T:
                np.add.at(normals, column, cross)
            # A thin two-sided sheet may have exactly cancelling face normals.
            # Use its first incident triangle as a stable fallback.
            flat, first = np.unique(faces.ravel(), return_index=True)
            zero = np.all(normals[flat] == 0, axis=1)
            normals[flat[zero]] = cross[first[zero] // 3]
        normals = normalized(normals)
        uv = attr("TEXCOORD_0", ("VEC2",)) if "TEXCOORD_0" in attrs else np.zeros((len(xyz), 2))
        key = primitive.get("material")
        mat = glb.doc["materials"][uint(key)] if key is not None else {}
        require(mat.get("alphaMode", "OPAQUE") == "OPAQUE", "transparent material")
        pbr = mat.get("pbrMetallicRoughness", {})
        if bake_normals and "normalTexture" in mat:
            require("TEXCOORD_0" in attrs, "normal texture missing UV")
            ref = mat["normalTexture"]
            normals = bake_normal_map(xyz, faces, uv, normals,
                                      glb.sample(ref, uv, srgb=False), ref.get("scale", 1))
        factor = vector(pbr.get("baseColorFactor", [1]*4), 4)[:3]
        rough, metal = pbr.get("roughnessFactor", 1), pbr.get("metallicFactor", 1)
        emissive = vector(mat.get("emissiveFactor", [0]*3), 3)
        require(all(0 <= v <= 1 for v in [*factor, rough, metal, *emissive]), "invalid PBR factor")
        rgb = np.tile(factor, (len(xyz), 1))
        if "COLOR_0" in attrs:
            rgb *= attr("COLOR_0", ("VEC3", "VEC4"))[:, :3]
        if "baseColorTexture" in pbr:
            require("TEXCOORD_0" in attrs, "texture missing UV")
            rgb *= glb.sample(pbr["baseColorTexture"], uv)
        require((rgb >= 0).all() and (rgb <= 1).all(), "invalid vertex colors")
        surface = np.tile([rough, metal], (len(xyz), 1))
        if "metallicRoughnessTexture" in pbr:
            require("TEXCOORD_0" in attrs, "PBR texture missing UV")
            # Metallic-roughness data is linear, green = roughness, blue = metallic.
            surface = surface * glb.sample(pbr["metallicRoughnessTexture"], uv, srgb=False)[:, 1:3]
        slot = materials.setdefault(key, (len(materials), emissive))[0]
        require(slot < 4, "more than four material slots")
        data = np.column_stack((xyz, normals, uv, surface[:, 0], np.full(len(xyz), slot),
                                rgb, surface[:, 1]))
        if weld_seams:
            # Merge only identical positions inside the same primitive.
            # Split normals, UVs and colors remain available per corner.
            _, keep, remap = np.unique(data[:, :3], axis=0, return_index=True, return_inverse=True)
            remap = remap.ravel()
            if average_seam_colors:
                # A heavily fragmented atlas can sample conflicting edge colors
                # at the same point. Keep normals, PBR values and UVs separate.
                sums = np.zeros((len(keep), 3))
                np.add.at(sums, remap, data[:, 10:13])
                data[:, 10:13] = (sums / np.bincount(remap)[:, None])[remap]
            old_indices = faces.ravel()
            for corner in np.flatnonzero(old_indices != keep[remap[old_indices]]):
                row = data[old_indices[corner]]
                seams.append((len(indices) + int(corner), row[[6, 7, 8, 13, 10, 11, 12, 3, 4, 5]]))
            faces = remap[faces]
            data = data[keep]
        require(len(vertices) + len(data) <= MAX_VERTICES, "too many vertices, lower --triangles")
        indices.extend((faces.ravel() + len(vertices)).tolist())
        vertices.extend(data)
    data = np.asarray(vertices)
    low, high = data[:, :3].min(axis=0), data[:, :3].max(axis=0)
    require(high[1] > low[1] and np.isfinite(data).all(), "invalid mesh bounds")
    data[:, :3] -= [(high[0]+low[0])/2, low[1], (high[2]+low[2])/2]
    data[:, :3] *= 1.8 / (high[1] - low[1])
    require(np.isfinite(data.astype(np.float32)).all(), "mesh exceeds native precision")
    return data, indices, materials, total, seams


def correct_giggler(data, indices, seams):
    """Round the duplicate rear face and recover PC34 G590/G592 accents."""
    x, y, z = data[:, :3].T
    # Fit the back to the rounded head. Retain 3% of the original Z relief.
    # Semi-axes and center measured in the normalized four-view rest mesh.
    # Preserve the XY silhouette and blend matching ellipsoid normals.
    u = (x + .035)/.405
    v = (y - 1.055)/.355
    depth = np.sqrt(np.maximum(.001, 1 - u**2 - v**2))
    t = np.clip((-z - .085) / .14, 0, 1)
    amount = t*t*(3 - 2*t)
    z += amount * .97 * (.02 - .34*depth - z)
    normals = normalized(np.column_stack((u/.405, v/.355, -depth/.34)))

    def paint(ids, colors, n):
        w = amount[ids, None]
        n[:] = normalized(n*(1-w) + normals[ids]*w)
        colors[:] = colors*(1-w) + np.array([.31,.088,.021])*w
        blue = colors[:,2] > colors[:,0]*1.3
        face = (z[ids]>.28) & (abs(x[ids]) < .3)
        colors[face & blue & (y[ids] > 1.07)] = [.96,.94,.87]
        colors[face & blue & (y[ids] <= 1.07)] = [.023,.008,.003]
        tongue = (z[ids]>.36) & (y[ids]<.97) & ~blue & (abs(x[ids])<.17)
        colors[tongue] = [.81,.027,.009]

    paint(np.arange(len(data)), data[:, 10:13], data[:, 3:6])
    if seams:
        samples = np.stack([sample for _, sample in seams])
        paint(np.array([indices[corner] for corner,_ in seams]), samples[:,4:7], samples[:,7:10])
        for (_, sample), adjusted in zip(seams, samples):
            sample[:] = adjusted


def tint_realistic_giggler(data, indices, seams):
    """Match PC34 G590–592 limb colors and the bright whites of the eyes."""
    x, y, z = data[:, :3].T

    def smooth(low, high, value):
        t = np.clip((value-low)/(high-low), 0, 1)
        return t*t*(3-2*t)

    # Smooth masks follow this particular crouched pose, in normalized units.
    # Exclude the waistcloth and the large ears from the limb tint.
    hand = smooth(.52, .63, abs(x)) * (1-smooth(.61, .74, y))
    upper = smooth(.26, .41, abs(x)) * (1-smooth(.94, 1.28, y)) * smooth(.55, .79, y)
    arms = 1 - (1-hand)*(1-upper)
    legs = (1-smooth(.59, .82, y)) * smooth(.1, .24, abs(x)) * (1-arms) * smooth(-.56, -.27, z)

    def paint(ids, colors, roughness):
        # Modulate the accents with linear luminance to keep skin detail.
        tone = np.clip(colors @ np.array([.2126, .7152, .0722]) / .055, .15, 3)[:, None]
        for mask, color in [(arms, [.009, .12, .31]), (legs, [.027, .16, .012])]:
            amount = .90 * mask[ids, None]
            colors[:] = colors*(1-amount) + amount*np.array(color)*tone
        eyes = ((z[ids] > .5) & (abs(x[ids]) < .25) & (abs(y[ids]-1.405) < .064) &
                (colors[:, 1] > .17))
        colors[eyes] = colors[eyes, 0:1] * np.array([2.21, 2.16, 1.97])
        roughness[eyes] = .182+.16*roughness[eyes]
        np.clip(colors, 0, 1, out=colors)

    paint(np.arange(len(data)), data[:, 10:13], data[:, 8])
    if seams:
        samples = np.stack([sample for _, sample in seams])
        paint(np.array([indices[corner] for corner, _ in seams]), samples[:, 4:7], samples[:, 2])
        for (_, sample), adjusted in zip(seams, samples):
            sample[:] = adjusted


def tint_realistic_mummy(data, indices, seams):
    """Retain bandage luminance while matching the pale PC34 wrapping."""
    def paint(colors):
        luminance = colors @ np.array([.2126, .7152, .0722])
        ivory = np.minimum(luminance * 1.6, 1)[:, None] * np.array([1, .97, .88])
        colors[:] = np.clip(.9 * ivory + .1 * colors, 0, 1)

    paint(data[:, 10:13])
    if seams:
        samples = np.stack([sample for _, sample in seams])
        paint(samples[:, 4:7])
        for (_, sample), adjusted in zip(seams, samples):
            sample[:] = adjusted


def area_normals(xyz, triangles):
    faces = np.array(triangles).reshape(-1, 3)
    a, b, c = xyz[faces].transpose(1, 0, 2)
    normals = np.zeros_like(xyz)
    cross = np.cross(b-a, c-a)
    for column in faces.T:
        np.add.at(normals, column, cross)
    return normalized(normals)


def bob_detail_parts(name, pose=(0, 1), *, hull=None):
    """Evaluate the same watertight Bob parts in two poses and emit native blocks."""
    import subprocess
    import tempfile
    if __package__:
        from .bake_dm1_bob_creatures import SCENES, ROOT, SCALE, evaluate
    else:
        from bake_dm1_bob_creatures import SCENES, ROOT, SCALE, evaluate

    try:
        version = subprocess.check_output(["bob", "version"], text=True).splitlines()[0]
        require(version == "bob 1.3.1", f"{name} requires Bob 1.3.1")
        with tempfile.TemporaryDirectory(dir=ROOT) as work:
            script = Path(work) / name
            script.write_bytes((SCENES / "details" / name).read_bytes())
            if hull is not None:
                # Supply the reviewed Tripo body to the Pipe scene's core()
                # function in Bob's right-handed Z-up coordinate system.
                xyz, faces = hull
                with (Path(work) / "source.obj").open("w") as stream:
                    np.savetxt(stream, xyz[:, [0, 2, 1]]*[1, -1, 1], fmt="v %.10g %.10g %.10g")
                    np.savetxt(stream, faces+1, fmt="f %d %d %d")
                with script.open("a") as stream:
                    stream.write('\nsource_hull = core(load("source.obj"))\n')
            rest, strike = evaluate(script, 0, 0), evaluate(script, *pose)
    except subprocess.CalledProcessError as error:
        raise ValueError(f"Bob failed to evaluate {name}") from error
    require(rest.keys() == strike.keys(), f"incomplete pose in {name}")
    for part, (points, triangles) in rest.items():
        hit, alt = strike[part]
        require(alt == triangles and len(points) == len(hit), "unstable pose for " + part)
        require(all(0 <= y <= 1.8*SCALE for _, y, _ in points + hit),
                "Bob part outside frame: " + part)
        block = np.zeros((len(points), 14))
        block[:, :3] = np.array(points)/SCALE
        block[:, 3:6] = area_normals(block[:, :3], triangles)
        block[:, 6] = .5 + np.arctan2(block[:, 0], block[:, 2])/(2*np.pi)
        block[:, 7] = block[:, 1]/1.8
        yield part, block, np.array(triangles), (np.array(hit)-points)/SCALE


def connected_vertices(faces, seeds, allowed):
    """Grow a selection along mesh edges without crossing an anatomical cutoff."""
    selected = seeds.copy()
    while True:
        reach = np.unique(faces[selected[faces].any(1)])
        old = selected.sum()
        selected[reach[allowed[reach]]] = True
        if selected.sum() == old:
            return selected


def repair_reduction(data, indices, seams, before, after):
    """Remove paired faces and collapse short pinched edges in reviewed LODs."""
    faces = np.array(indices).reshape(-1, 3)
    _, inverse, count = np.unique(np.sort(faces, axis=1), axis=0, return_inverse=True,
                                  return_counts=True)
    keep = np.flatnonzero(count[inverse.ravel()] == 1)
    tris = faces[keep]
    edges = np.vstack([tris[:, [i, (i+1) % 3]] for i in range(3)])
    edges, degree = np.unique(np.sort(edges, axis=1), axis=0, return_counts=True)
    pinches = edges[degree == 4]
    require((len(keep), len(pinches)) == before, "unexpected reduction topology")
    for a, b in pinches:
        data[a, :3] = (data[a, :3]+data[b, :3])*.5
        tris[tris == b] = a
    valid = (tris != np.roll(tris, 1, 1)).all(axis=1)
    # A collapse can expose another pair of opposed faces on the rat.
    tris, keep = tris[valid], keep[valid]
    _, inverse, count = np.unique(np.sort(tris, axis=1), axis=0, return_inverse=True,
                                  return_counts=True)
    valid = count[inverse.ravel()] == 1
    used, remap = np.unique(tris[valid], return_inverse=True)
    # Keep the old corner mapping, including UVs of the merged positions.
    old = dict(seams)
    live = (keep[valid, None]*3 + np.arange(3)).ravel()
    seams.clear()
    for i, corner in enumerate(live):
        vertex = indices[corner]
        if corner in old:
            seams.append((i, old[corner]))
        elif vertex != used[remap.ravel()[i]]:
            seams.append((i, data[vertex, [6, 7, 8, 13, 10, 11, 12, 3, 4, 5]]))
    indices[:] = remap.ravel().tolist()
    require((len(used), len(indices)//3) == after, "unexpected reduction repair")
    return data[used]


def pose_giggler(data, indices, seams):
    """Adapt the reviewed Tripo hands and gait to Bob's G590-G592 guides."""
    xyz = data[:, :3].copy()
    x, y, z = xyz.T
    faces = np.array(indices).reshape(-1, 3)
    # The hands hang very close to the knees in the supplied crouch.
    # Trace the connected arm surface from the fingers to the shoulders.
    arms = (abs(x) > .61) & (y < 1.01)
    viable = (abs(x) > .30) & (y < 1.285)
    arms = connected_vertices(faces, arms, viable)
    legs = (abs(x) > .15) & (y < .615) & (z > -.5) & ~arms

    def ramp(a, b, t):
        u = np.clip((t-a)/(b-a), 0, 1)
        return u*u*(3-2*u)

    guides = {}
    feet = []
    for phase in (-1, 1):
        steps = {}
        for name, part, _, motion in bob_detail_parts("02-giggler.pipe", (phase, 0)):
            guides[name] = part[:, :3].mean(axis=0)
            if name.endswith(("_ankle", "_knee")):
                steps[name] = motion.mean(axis=0)
        feet.append(steps)

    def lift(side, prefix):
        mirror = np.array([side, 1, 1])
        p = xyz*mirror
        shoulder, elbow, wrist, hand = (guides[k] for k in
                                          ("shoulder", "bind_elbow", "bind_wrist", "bind_hand"))
        q, w, h = (guides[prefix+k]*mirror for k in ("elbow", "wrist", "hand"))

        def bone(a, b, c, d):
            # Rotate about the shortest arc. Scale only the length along
            # the guide, preserving the local cross-section of each limb.
            u, v = (b-a)/np.linalg.norm(b-a), (d-c)/np.linalg.norm(d-c)
            i, j, k = np.cross(u, v)
            skew = np.array([[0, -k, j], [k, 0, -i], [-j, i, 0]])
            rotation = (np.eye(3) + skew + skew@skew/(1+np.dot(u, v))).T
            t = np.clip((p-a)@(b-a)/np.dot(b-a, b-a), 0, 1)
            return c + (p-a)@rotation + t[:, None]*(d-c-(b-a)@rotation)

        upper = bone(shoulder, elbow, guides[prefix+"shoulder"]*mirror, q)
        forearm = bone(elbow, wrist, q, w)
        palm = bone(wrist, hand, w, h)
        f = ramp(.955, .788, y)[:, None]
        g = ramp(.62, .44, y)[:, None]
        limb = upper*(1-f) + forearm*f*(1-g) + palm*g
        weight = (arms*ramp(.28, .481, p[:, 0]))[:, None]
        return (p + weight*(limb-p))*mirror

    rest = np.where((x > 0)[:, None], lift(1, "right_"), lift(-1, "left_"))
    # G590's brow lies below the raised wrist. Give the head and
    # shoulders more of the frame without stretching the ears.
    chest = ramp(.59, 1.184, y)*(1-arms*ramp(.28, .51, abs(x)))
    rest[:, 1] -= .147*chest + .124*ramp(1.09, 1.78, y)*~arms
    rest[:, 0] += .092*x*chest*ramp(.45, .2, abs(x))
    rest[:, 2] -= .061*ramp(.69, 1.15, y)*chest
    rest[:, 0] *= 1-.22*ramp(.64, .37, y)*legs

    rest[:, 1] *= 1.8/rest[:, 1].max()
    # Relax the repaired knuckles and elbow transitions without softening
    # the face, clothing, or tips of the ears.
    relaxed, _ = smooth_geometry(rest, faces, 2)
    rest[arms] = .55*rest[arms] + .45*relaxed[arms]
    rest[:, 1] *= 1.8/rest[:, 1].max()
    # Ground both feet before interpolating between the two strides.
    # The supplied left and right toe heights differ slightly.
    for side in (-1, 1):
        foot = legs & (side*x > 0)
        rest[foot, 1] -= ramp(.35, .08, y[foot])*rest[foot, 1].min()
    data[:, :3] = rest
    normal = area_normals(rest, faces)
    # The left and right guides share one rest profile in the YZ
    # plane. Blend along the shin as well as by height so the bent
    # calf keeps its cross section, with the toes following the heel.
    knee = guides["left_knee"][1:]
    ankle = guides["left_ankle"][1:]
    shin = ankle-knee
    u = (rest[:, 1:]-knee)@shin/(shin@shin)
    w = np.maximum(ramp(.369, .144, y), ramp(0, 1, u)*ramp(.44, .31, y))
    dy, dz = (rest[:, 1:]-ankle).T
    motion = []
    for step in feet:
        offset = np.where((x > 0)[:, None], step["right_ankle"], step["left_ankle"])
        bend = np.where((x > 0)[:, None], step["right_knee"], step["left_knee"])
        # Follow part of the shin rotation at the ankle to keep the heel
        # above the toes when the foot kicks back in G591.
        aim = shin+(offset-bend)[:, 1:]
        angle = .635*np.arctan2(shin[0]*aim[:, 1]-shin[1]*aim[:, 0], aim@shin)
        c, s = np.cos(angle), np.sin(angle)
        turn = np.column_stack(((c-1)*dy-s*dz, s*dy+(c-1)*dz))
        offset[:, 1:] += turn*(offset[:, 2]<0)[:, None]
        offset = (bend+w[:, None]*(offset-bend))*(legs*ramp(.615, .396, y))[:, None]
        delta = np.rint(offset*8192).astype(int)
        require(abs((rest[:, 1]+delta[:, 1]/8192).min()) < 1e-4, "Giggler stride lost floor contact")
        posed = area_normals(rest + delta/8192, faces)
        motion.extend((delta, np.rint((posed-normal)*8192).astype(int)))
    deltas = np.column_stack(motion)
    require(np.max(np.abs(deltas)) <= 32767, "Giggler gait delta overflow")

    def paint(ids, colors, normals):
        gain = 1 + arms[ids, None]*[0, .62, .68] + legs[ids, None]*[.18, .77, .1]
        colors[:] = np.minimum(colors*gain, 1)
        weight = np.where((arms | legs)[ids, None], 1, .52)
        normals[:] = normalized(weight*normal[ids] + (1-weight)*normals)

    paint(np.arange(len(data)), data[:, 10:13], data[:, 3:6])
    samples = np.stack([sample for _, sample in seams])
    corners = np.array([indices[c] for c, _ in seams])
    paint(corners, samples[:, 4:7], samples[:, 7:10])
    for (_, sample), adjusted in zip(seams, samples):
        sample[:] = adjusted
    return [(i, row) for i, row in enumerate(deltas) if row.any()]


def surface_contrast(glb, median, exponent):
    """Bake a single-channel luminance multiplier, independent of the scene palette."""
    from PIL import Image

    ref = glb.doc["materials"][0]["pbrMetallicRoughness"]["baseColorTexture"]
    source = glb.doc["textures"][ref["index"]]["source"]
    raw, _ = glb.view(glb.doc["images"][source]["bufferView"])
    with Image.open(io.BytesIO(raw)) as image:
        luma = image.convert("L").resize((256, 256), Image.Resampling.LANCZOS)
    # Cap contrast on seams and in the eye sockets under point lights.
    value = np.clip((np.asarray(luma, dtype=float)/median)**exponent, .28, 1.68)
    return np.rint(value*128).astype(np.uint8)


def pose_mummy(data, indices, seams):
    """Fit the Tripo arms to Bob's G614 reach and G616 raised hands."""
    xyz = data[:, :3].copy()
    faces = np.array(indices).reshape(-1, 3)
    x, y, z = xyz.T
    relaxed, _ = smooth_geometry(xyz, faces, 3)
    body = .31*xyz + .69*relaxed
    body[:, 1] -= body[:, 1].min()
    body *= 1.8 / body[:, 1].max()
    # Follow the connected forearms up to the armpits. A positional mask
    # alone also picks up the adjacent hip and the tips of the wraps.
    valid = (y > .67) & (y < 1.26)
    arms = (abs(x) > .278) & (y > .75) & (y < 1.09)
    arms = connected_vertices(faces, arms, valid)
    require(arms.sum() == 437, "unexpected Mummy arm topology")

    def ramp(lo, hi, value):
        f = np.clip((value-lo)/(hi-lo), 0, 1)
        return f*f*(3-2*f)

    def rotate(points, src, dst):
        # Sagittal rotation, preserving bone length and the forearm radius.
        a = np.arctan2(src[0], src[1]) - np.arctan2(dst[0], dst[1])
        c, s = np.cos(a), np.sin(a)
        return points @ np.array([[c, s], [-s, c]])

    def advance(points, distance):
        # PC34 G613/G616: one sole moves from row 76 to 81. Keep the
        # foot rigid and blend the step through the calf into the thigh.
        # Apply the same depth shear to the body and its separate linen.
        u = np.clip((points[:, 1]-.15)/.60, 0, 1)
        reach = np.where(points[:, 0] > 0, distance, 0.)
        return reach*(1-u*u*(3-2*u)), -reach*6*u*(1-u)/.60

    def pose(guides):
        p = guides["shoulder"]
        e, wrist = guides["bind_elbow"], guides["bind_wrist"]
        elbow = guides["elbow"]
        top = p + rotate(body[:, 1:]-p, e-p, elbow-p)
        # Pad the thin radius/ulna along the transverse axis. Blend out
        # at both joints so the fingers and shoulder keep their proportions.
        bone = wrist-e
        along = (body[:, 1:]-e) @ bone / (bone @ bone)
        pad = .30*ramp(.04, .37, along)*ramp(1.02, .72, along)
        forearm = body[:, 1:]-e
        forearm += pad[:, None]*(forearm-along[:, None]*bone)
        high = rotate(forearm, bone, guides["wrist_high"]-elbow)
        low = rotate(forearm, bone, guides["wrist_low"]-elbow)
        fore = elbow + np.where(x[:, None] < 0, high, low)
        weight = ramp(.972, 1.128, y)[:, None]
        arm = np.where(arms, 1., ramp(.14, .226, abs(x))*ramp(1.40, 1.26, y)*ramp(1.20, 1.265, y))
        out = body.copy()
        out[:, 1:] += arm[:, None]*(weight*top + (1-weight)*fore - out[:, 1:])
        out[:, 0] += arm*pad*(out[:, 0]-.289*np.sign(x))
        # Keep the trailing knee visible without moving the soles away
        # from their floor contacts.
        leg = 1-ramp(.08, .78, y)
        knee = ramp(.10, .49, y)*ramp(.82, .51, y)
        out[:, 2] += np.sign(x)*(leg*guides["ankle"][1]+knee*guides["knee"][1])
        out[:, 0] *= 1 + .085*(1-arm)*ramp(.18, .64, y)*ramp(1.50, 1.32, y)
        # G613 has a broad wrapped skull above a tapering jaw. Keep
        # the neck anchored and the crown at its original height.
        out[:, 0] *= 1 + .24*ramp(1.53, 1.63, y)
        out[:, 2] += ramp(1.09, 1.78, y)*guides["crown"][1]
        out[:, 2] += advance(out, guides["far_step"][1])[0]
        return out

    rest, strike, wraps, openings = {}, {}, [], []
    for part, block, triangles, offset in bob_detail_parts("10-mummy.pipe"):
        if part.startswith("face_"):
            openings.append((block, triangles, offset))
            continue
        if part.startswith("wrap_"):
            require(not offset.any() and len(block) % 4 == 0, "expected four static rings in " + part)
            wraps.append((block, triangles))
            continue
        rest[part] = block[:, 1:3].mean(axis=0)
        strike[part] = rest[part] + offset[:, 1:3].mean(axis=0)
    data[:, :3] = pose(rest)
    _, delta = pack_strike(data, indices, [pose(strike)-data[:, :3]], "Mummy")
    # Keep a fraction of the sampled normal relief on the torso, but use
    # the rotated arm normals in both poses. Weld across UV splits.
    def normals(points):
        n = area_normals(points, faces)
        neighbor = np.zeros_like(n)
        for i in range(3):
            np.add.at(neighbor, faces[:, i], n[faces[:, i-1]] + n[faces[:, i-2]])
        detail = np.where(arms[:, None], n, data[:, 3:6])
        return normalized(.56*n + .18*normalized(neighbor) + .26*detail)

    normal = normals(data[:, :3])
    hit = normals(data[:, :3] + delta/8192)
    data[:, 3:6] = normal
    motion = np.column_stack((delta, np.rint((hit-normal)*8192).astype(int)))
    require(np.max(np.abs(motion)) <= 32767, "Mummy pose delta overflow")
    tint_realistic_mummy(data, indices, seams)
    eye = ramp(1.622, 1.649, y)*ramp(1.689, 1.661, y)*ramp(.061, .108, z)
    eye *= ramp(.083, .059, abs(x))*ramp(.005, .029, abs(x))

    def linen(colors, mask):
        light = colors @ np.array([.2126, .7152, .0722])
        ivory = np.minimum(.115 + 1.21*light**.64, 1)*(1-.80*mask)
        colors[:] = ivory[:, None]*[.88, .97, 1]

    linen(data[:, 10:13], eye)
    # Desiccated linen is a rough dielectric, including on UV boundaries.
    data[:, 8] = .49 + .50*data[:, 8]
    data[:, 13] = 0
    samples = np.stack([sample for _, sample in seams])
    corners = np.array([indices[c] for c, _ in seams])
    linen(samples[:, 4:7], eye[corners])
    samples[:, 2] = .49 + .50*samples[:, 2]
    samples[:, 3] = 0
    samples[:, 7:10] = normal[corners]
    for (_, sample), adjusted in zip(seams, samples):
        sample[:] = adjusted
    for block, triangles, offset in openings:
        # Black recesses remain distinct from the grey linen edges.
        # Follow the bobbed jaw in the strike, including its normals.
        hit = area_normals(block[:, :3] + offset, triangles)
        change = np.column_stack((offset, hit-block[:, 3:6]))
        motion = np.vstack((motion, np.rint(change*8192).astype(int)))
        block[:, 8] = .98
        block[:, 10:13] = [.006, .005, .004]
        indices.extend((triangles+len(data)).tolist())
        data = np.vstack((data, block))
    for block, triangles in wraps:
        # Keep the inset rims darker than the rolled edges.
        n = len(block)//4
        # Prevent the hidden end caps from flattening the fold normals.
        rim = block[:, :3].reshape(4, n, 3)
        radial = rim-rim.mean(axis=1, keepdims=True)
        radial[:, :, 1] = 0
        block[:, 3:6] = normalized(.48*block[:, 3:6] + .52*normalized(radial.reshape(-1, 3)))
        # Inverse transpose of z += advance(y) for the rolled edges.
        dz, slope = advance(block, strike["far_step"][1])
        turned = block[:, 3:6].copy()
        turned[:, 1] -= slope*turned[:, 2]
        turned = normalized(turned)
        change = np.zeros((len(block), 6))
        change[:, 2] = dz
        change[:, 3:] = turned-block[:, 3:6]
        motion = np.vstack((motion, np.rint(change*8192).astype(int)))
        block[:, 8] = .95
        block[:, 10:13] = np.repeat([.49, .92, .78, .54], n)[:, None]*[.88, .97, 1]
        indices.extend((triangles+len(data)).tolist())
        data = np.vstack((data, block))
    # G613 and G615 show a thicker wrapped figure. G614 separates the
    # knees in depth. Use the multiview study for proportions only,
    # retaining the earlier fingers, cheek openings and Bob sole contacts.
    def fit(points, step=0):
        x, y, z = points.T
        legs = ramp(.76, .52, y)
        trunk = ramp(.16, .44, y)*ramp(1.57, 1.36, y)
        knee = ramp(.16, .49, y)*ramp(.82, .52, y)
        side = 2*ramp(-.065, .065, x)-1
        raised = ramp(1.31, 1.68, y)*ramp(.17, .24, abs(x))
        width = .16*x*trunk + .39*legs*(x-.13*side) + .09*side*raised
        depth = .17*trunk*ramp(.78, .96, y)*(z-.11)-.105*knee*side
        # Pad the calf around the two resting ankles. The toe separation
        # is the Bob step length. Undo the strike translation only in the
        # thickness term so the same rigid step still reaches the floor.
        depth += .30*legs*(z+.5*strike["far_step"][1]*side-advance(points, step)[0])
        return np.column_stack((x+width, y, z+depth))

    def fitted_normals(points, normals, step=0):
        # Inverse transpose of the same smooth map for body and wraps.
        eps = 1.e-5
        jac = np.stack([(fit(points+h, step)-fit(points-h, step))/(2*eps) for h in np.eye(3)*eps], axis=1)
        return normalized(np.linalg.solve(jac, normals[..., None])[..., 0])

    base = data[:, :3].copy()
    end = base+motion[:, :3]/8192
    normal = fitted_normals(base, data[:, 3:6])
    hit = fitted_normals(end, data[:, 3:6]+motion[:, 3:]/8192, strike["far_step"][1])
    data[:, :3] = fit(base)
    data[:, 3:6] = normal
    for (_, sample), index in zip(seams, corners):
        sample[7:10] = normal[index]
    motion = np.rint(np.column_stack((fit(end, strike["far_step"][1])-fit(base), hit-normal))*8192).astype(int)
    require(np.max(np.abs(motion)) <= 32767, "Mummy fitted motion overflow")
    require(len(indices) <= MAX_FACES*3 and len(data) <= MAX_VERTICES, "Mummy exceeds native limits")
    return data, [(i, row) for i, row in enumerate(motion) if row.any()]


def combine_ruster(data, indices, materials, seams):
    """Retopologize the G600 shell over the volume visible in G601 and G602."""
    # The Tripo study includes a fused floor shadow, an open silhouette
    # and a flattened tail. Isolate the raised cyan/grey carapace samples
    # and transfer their relief and atlas values onto the curved plates.
    x, y, z = data[:, :3].T
    patch = data[(abs(x) < .49) & (y > .52) & (y < 1.10) & (z > .094) &
                 (data[:, 11] > .58*data[:, 10])]
    require(len(patch) == 403 and len(indices) == 4490*3, "unexpected G600 carapace")
    indices.clear()
    seams.clear()
    materials.clear()
    materials.update({
        "shell": (0, np.zeros(3)), "rust": (1, np.zeros(3)),
        "green": (2, np.array([.001, .136, .0005])), "gold": (3, np.array([.2, .113, .013])),
    })
    styles = {
        "rust": (1, [.195, .039, .003], .74, .024), "green": (2, [.012, .532, .003], .33, .16),
        "pearl": (3, [.924, .981, .936], .23, .04), "black": (1, [.002, .003, .008], .18, .01),
        "gold": (3, [.88, .595, .014], .402, .48), "blue": (0, [.014, .088, .767], .3, .49),
    }
    # G600 repeats on attack. Bake the alternating tripods, tail and
    # feelers at the two limits of the walk cycle instead.
    data = np.zeros((0, 14))
    motion = []
    left = bob_detail_parts("05-ruster.pipe", (-1, 0))
    right = bob_detail_parts("05-ruster.pipe", (1, 0))
    for (part, block, triangles, low), (other, _, _, high) in zip(left, right, strict=True):
        require(part == other, "unstable Ruster part order")
        kind = part.split("_")[0]
        x, y, z = block[:, :3].T
        if kind in ("shell", "plate", "scale"):
            # Wrap the source patch down the front and back of the dome.
            coords = np.column_stack((x*.691+z*.117, .81+.28*np.sin(4.65*z+1.32*y)))
            distances = np.sum((coords[:, None]-patch[None, :, :2])**2, axis=2)
            sample = patch[np.argmin(distances, axis=1)]
            # G600–602 on map 8 use indices 9 and 10 for ochre
            # and 1, 2 and 13 for grey. Keep the 403 Tripo samples
            # for variation in relief, roughness and albedo.
            block[:, 8] = .5 + .52*sample[:, 8]
            block[:, 13] = .025 + .18*sample[:, 13]
            tone = np.clip(.68 + .93*sample[:, 11:12], .65, 1.24)
            block[:, 10:13] = tone*[.145, .058, .004]
            if kind == "scale":
                # Nine staggered rows. Each closed plate has one
                # underside, two eight-point rings and a crown.
                require(len(block) == 90*18, "unexpected G600 plate topology")
                ring = np.arange(len(block)) % 18
                lip = (ring >= 1) & (ring <= 8)
                # Mottle the crowns with the sampled relief and vary the
                # density of the keratin across adjacent plates.
                crown = np.arange(len(block))//18
                wear = .12*np.sin(7.5*crown) + .11*np.sin(21*x+13*y+19*z)
                tone *= 1 + wear[:, None]
                block[:, 10:13] = tone*[.148, .076, .004]
                block[lip, 10:13] = tone[lip]*[.435, .417, .385]
                block[ring == 0, 10:13] *= .23
                block[:, 8] = np.clip(.47+.57*sample[:, 8]-.38*wear, .49, .91)
                block[:, 13] = .025+.11*sample[:, 13]
            elif part in ("shell_cap", "shell_face"):
                block[:, 10:13] = tone*[.068, .025, .003]
            elif part.startswith("plate_tail") or part in ("plate_knees", "plate_spurs"):
                block[:, 10:13] = tone*[.15, .043, .005]
            elif part in ("plate_visor", "plate_haunch"):
                block[:, 10:13] = tone*[.222, .175, .104]
            block[:, 10:13] = np.clip(block[:, 10:13], 0, 1)
            depth = {"shell_cap": .085, "plate_tail": .002,
                     "plate_tail_ridge": .002, "scale_rows": .13}.get(part, .071)
            block[:, :3] += block[:, 3:6]*(sample[:, 2:3]-.167)*depth
            block[:, 3:6] = area_normals(block[:, :3], triangles)
        else:
            block[:, 9], block[:, 10:13], block[:, 8], block[:, 13] = styles[kind]
            if kind == "blue":
                # Each branch ends in a cyan tip on a cobalt root.
                require(len(block) == 24, "unexpected G600 fork")
                block[12:, 10:13] = [.001, .71, .72]
            if kind == "rust":
                tint = .76 + .431*np.sin(24*y+7*x+16*z) + .14*np.cos(33*x-17*z)
                block[:, 10:13] *= np.clip(tint, .26, 1.31)[:, None]
                block[:, 8] -= .115*(tint-.76)
        if kind in ("scale", "rust", "shell", "plate"):
            # Oblique rest-space projection for the CPU and GL chitin
            # ridges. Nearby samples can come from unrelated UV islands.
            block[:, 6] = 36*x + 20*y - 15*z + 1.5*np.sin(17*z+9*x)
            block[:, 7] = .54*x + 1.32*y + 1.5*z + .095*np.cos(14*x+12*y)
            if kind == "scale":
                # Vary the angle and start of each row's growth marks.
                block[:, 6] += 11*np.sin(5.1*crown)*y + .7*crown
                block[:, 7] += .4*np.cos(4.2*crown)*x
        delta = np.rint(np.column_stack((low, high))*8192)
        require(np.max(np.abs(delta)) <= 32767, "Ruster stride outside native range")
        for i in np.flatnonzero(delta.any(axis=1)):
            motion.append((len(data)+i, delta[i].astype(int)))
        indices.extend((triangles+len(data)).tolist())
        data = np.vstack((data, block))
    require(len(indices) <= 24000 and len(data) <= MAX_VERTICES, "Ruster exceeds native limits")
    return data, motion


def combine_ghost(data, indices, materials, seams):
    """Keep both Tripo eyes inside the open, articulated G607/G608 shroud."""
    x, y, z = data[:, :3].T
    eyes = (data[:, 10] > .3) & (y > 1.5) & (np.abs(x) < .255)
    require(eyes.sum() == 193 and len(indices) == 4496*3 and list(materials) == [0],
            "unexpected Ghost geometry")
    # The long Tripo trails cut across the Bob arms and double the outline.
    # Retain both complete eye shells. Bob owns the silhouette in both poses.
    faces = np.array(indices).reshape(-1, 3)
    require(np.array_equal(eyes[faces].any(axis=1), eyes[faces].all(axis=1)),
            "Ghost eyes joined to shroud")
    used, remap = np.unique(faces[eyes[faces].all(axis=1)], return_inverse=True)
    require(len(used) == 193, "incomplete G607 eyes")
    data = data[used]
    indices[:] = remap.ravel().tolist()
    seams.clear()
    materials[0] = (0, np.array([.008, .40, .006]))
    materials["eyes"] = (1, np.array([1.51, .008, .001]))
    materials["shroud"] = (2, np.array([.0004, .076, .002]))
    materials["mouth"] = (3, np.array([.031, .57, .009]))
    x, y, z = data[:, :3].T.copy()
    data[:, 9] = 1
    data[:, 10:13] *= [1, .13, .8]
    glint = (z > .057) & (abs(y-1.642) < .012) & (abs(abs(x-.053)-.133) < .015)
    data[glint, 9] = 3
    data[glint, 10:13] = [1, .53, .27]
    data[:, 8] = .2 + .65*data[:, 8]
    data[:, 13] *= .14
    # Round off the long triangular tips of the single-view eye sockets.
    side = np.sign(x-.053)
    radial = normalized(np.column_stack((x-.053-side*.132, y-1.634, z*.69)))
    data[:, :3] = radial*[.050, .052, .048] + [.028, 1.605, .151]
    data[:, 0] += .127*side
    data[:, 3:6] = normalized(.79*area_normals(data[:, :3], indices) + .21*data[:, 3:6])
    # G608 raises the hands, keeping the eyes at the same screen height
    # within a taller frame. They close in by one column on each side.
    motion = [np.column_stack((-.034-.014*side, np.full(len(data), -.19),
                               np.full(len(data), -.098)))]
    for part, block, triangles, delta in bob_detail_parts("08-ghost.pipe"):
        block[:, 8] = .25
        block[:, 9] = 3 if part == "mouth" else 2
        block[:, 10:13] = [.002, .117, .018]
        if part.startswith(("finger", "arc", "rim", "rib")):
            # Alternating bright and dim strips follow G607's broken outline.
            x0, y0, z0 = block[:, :3].T
            edge = np.sin(28*y0+37*x0-19*z0)
            # Even the distant G808 fingers must remain visible overhead.
            if part.startswith("finger"):
                block[:, 9] = 0
            else:
                block[edge > -.14, 9] = 0
            block[:, 10:13] *= (.79+.42*edge[:, None])
        elif part.startswith("wisp"):
            block[block[:, 1] < .69, 9] = 0
        indices.extend((triangles+len(data)).tolist())
        data = np.vstack((data, block))
        motion.append(delta)
    return pack_strike(data, indices, motion, "Ghost")


def pack_strike(data, indices, motion, name):
    """Quantize one offset per posed vertex at the native Bob scale."""
    require(len(indices) <= MAX_FACES*3 and len(data) <= MAX_VERTICES,
            f"{name} exceeds native limits")
    delta = np.rint(np.vstack(motion)*8192)
    require(delta.shape == (len(data), 3), f"incomplete {name} attack")
    height = data[:, 1] + delta[:, 1]/8192
    require(np.max(np.abs(delta)) <= 32767 and height.min() >= 0 and height.max() <= 1.8,
            f"{name} attack outside frame")
    return data, delta.astype(int)


def combine_pain_rat(data, indices, materials, seams):
    """Align the curled Tripo muzzle with G596 and articulate the G599 bite."""
    data = repair_reduction(data, indices, seams, (4946, 3), (2470, 4930))
    faces = np.array(indices).reshape(-1, 3)
    # The reviewed LOD looks along glTF -X. Turn it to native +Z.
    xyz = data[:, [2, 1, 0]]*[1, 1, -1]
    relaxed, _ = smooth_geometry(xyz, faces, 2)
    xyz += .55*(relaxed-xyz)
    x, y, z = xyz.T
    y[:] = (y-y.min())*(1.8/np.ptp(y))

    def ramp(a, b, t):
        k = np.clip((t-a)/(b-a), 0, 1)
        return k*k*(3-2*k)

    x += .09*ramp(-1.3, -.93, z)-.33*ramp(.78, 1.83, z)
    data[:, :3] = xyz
    data[:, 3:6] = normalized(.64*area_normals(xyz, indices) +
                               .36*data[:, [5, 4, 3]]*[1, 1, -1])
    # Cool underfur and warm hackles, keeping the pink Tripo ears and tail.
    # Narrow red cuts cross the shoulder and flank in G597.
    shoulder = ramp(.083, .009, abs(y-1.189+.36*(z-.55)))*ramp(.226, .12, abs(z-.55))
    flank = ramp(.068, .013, abs(z+.47+.16*(y-.74)))*ramp(.175, .09, abs(y-.74))
    cuts = np.maximum(shoulder, flank)*ramp(.14, .3, abs(x))

    def coat(colors, heights, marks):
        light = (colors @ [.2126, .7152, .0722])**.72
        warm = ramp(.59, 1.55, heights)[:, None]
        shade = (1-warm)*[.79, 1, 1.11]+warm*[1.31, .76, .42]
        pink = ramp(.095, .245, colors[:, 0]-colors[:, 1])[:, None]
        colors[:] = np.clip((1-pink)*light[:, None]*shade + pink*colors, 0, 1)
        colors[:] += marks[:, None]*([.295, .012, .008]-colors)

    coat(data[:, 10:13], y, cuts)
    samples = np.stack([sample for _, sample in seams])
    corners = np.array([indices[c] for c, _ in seams])
    coat(samples[:, 4:7], y[corners], cuts[corners])
    samples[:, 7:10] = data[corners, 3:6]
    for (_, sample), adjusted in zip(seams, samples):
        sample[:] = adjusted

    # Use the same Bob pose for the Tripo head and its attachments. Blend
    # through the neck, leaving the forelegs and tail grounded.
    parts = list(bob_detail_parts("04-pain-rat.pipe"))
    controls = [(block[:, :3].mean(0), motion.mean(0)) for name, block, _, motion in parts
                if name.startswith("bind_")]
    rest, movement = map(np.array, zip(*controls))
    pose = np.linalg.solve(np.column_stack((rest, np.ones(4))), movement)
    weight = ramp(.34, 1.18, z)*ramp(.12, .43, y)
    motion = [weight[:, None]*(xyz @ pose[:3]+pose[3])]
    for slot in (1, 2, 3):
        materials[slot] = (slot, np.zeros(3))
    finish = {
        "eye": (1, .17, [.011, .004, .003]), "nose": (1, .31, [.037, .017, .014]),
        "whisker": (1, .61, [.16, .08, .03]), "chin": (1, .75, [.113, .115, .114]),
        "glint": (2, .13, [.98, .97, .94]), "claw": (2, .56, [.76, .65, .49]),
        "upper": (2, .37, [.96, .88, .70]), "lower": (2, .37, [.89, .78, .61]),
        "tongue": (3, .34, [.73, .049, .036]), "throat": (3, .47, [.025, .003, .002]),
    }
    for name, block, tris, shift in parts:
        if name.startswith("bind_"):
            continue
        slot, roughness, color = finish[name.split("_")[0]]
        block[:, 8:10], block[:, 10:13] = (roughness, slot), color
        indices.extend((tris+len(data)).tolist())
        data = np.vstack((data, block))
        motion.append(shift)

    data, delta = pack_strike(data, indices, motion, "Pain Rat")
    # Keep baked fur normals while the skull moves. The articulated
    # additions use the geometry normals of each endpoint directly.
    normals = area_normals(data[:, :3]+delta/8192, indices)
    offset = normals-area_normals(data[:, :3], indices)
    hit = normalized(data[:, 3:6]+offset)
    packed = np.column_stack((delta, np.rint((hit-data[:, 3:6])*8192).astype(int)))
    return data, [(i, row) for i, row in enumerate(packed) if row.any()]


def combine_black_flame(data, indices, materials, seams):
    """Fold G617 around the Bob tongues and lift their forks in G618."""
    require(len(indices) == 4488*3 and list(materials) == [0], "unexpected Black Flame shell")
    # Keep both detached tips intact. Bob reduces the larger closed shell
    # to leave room for curved, forked tongues and individual coals.
    faces = np.array(indices).reshape(-1, 3)
    body = connected_vertices(faces, data[:, 1] < .5, np.ones(len(data), bool))
    main, tri = np.unique(faces[body[faces].all(axis=1)], return_inverse=True)
    tips, loose = np.unique(faces[(~body)[faces].all(axis=1)], return_inverse=True)
    require(len(main) == 2150 and len(tips) == 74 and loose.size == 140*3,
            "unexpected G617 detached tips")
    hull = data[main, :3], tri.reshape(-1, 3)
    parts = list(bob_detail_parts("11-black-flame.pipe", hull=hull))
    name, reduced, triangles, motion = parts.pop()
    require(name == "source_hull" and len(triangles) == 2520*3 and not motion.any(),
            "unexpected G617 core reduction")
    # Retain nearest source UV and PBR samples without crossing from the
    # shell to the two tips. Bound working memory during the search.
    points = reduced[:, :3]
    for start in range(0, len(points), 128):
        chunk = points[start:start+128]
        distance = np.sum((chunk[:, None]-hull[0])**2, axis=2)
        reduced[start:start+128, 3:] = data[main[distance.argmin(axis=1)], 3:]
    data = np.vstack((reduced, data[tips]))
    indices[:] = triangles.tolist() + (loose.ravel()+len(reduced)).tolist()
    x, y, z = data[:, :3].T.copy()
    t = y/1.8
    width = np.clip(1 - .8*(x/.665)**2, .16, 1)
    bend = .097*np.sin(9*x+3*y) + .077*np.cos(5*y-4*x)
    data[:, 2] = z*(3.34+2.01*t)*width + bend
    data[:, 0] += .018*np.sin(6*y+8*x)*np.sin(z*30)
    normals = area_normals(data[:, :3], indices)
    data[:, 3:6] = normalized(.84*normals + .16*data[:, 3:6])

    # The upper amber streaks turn red in G618. The coals stay red in
    # both frames. Keep one posed normal and averaged color per point.
    materials[0] = (0, np.zeros(3))
    materials["coals"] = (1, np.array([1.54, .007, .002]))
    materials["tongues"] = (2, np.array([.128, .039, .001]))
    materials["smoke"] = (3, np.array([.024, .019, .016]))
    rgb = data[:, 10:13]
    ash = .009 + .47*rgb @ np.array([.21, .72, .07])
    high = (rgb[:, 0] > .044) & (rgb[:, 0] > rgb[:, 1]*1.45)
    base = (y < .342) & high
    data[ash > .071, 9] = 3
    data[high, 9] = 2
    data[base, 9] = 1
    rgb[:] = ash[:, None]*[.76, .81, .89]
    rgb[high] = [.14, .052, .003]
    rgb[base] = [.52, .007, .001]
    data[:, 8] = .48 + .38*data[:, 8]
    data[:, 13] *= .08
    seams.clear()

    # The source rectangle grows from 80 to 99 rows during the strike.
    # Let that lift the central shape and spread its upper branches.
    ripple = np.zeros_like(data[:, :3])
    ripple[:, 0] = .131*np.sin(7*y+7*x)*t + x*.069*t
    ripple[:, 2] = .084*np.sin(6*x+8*y)*t
    motion = [ripple]
    for part, block, triangles, delta in parts:
        block[:, 10:13] = [.006, .007, .009]
        block[:, 8] = .65
        if part == "sparks":
            block[:, 9] = 2
        elif part == "coals":
            # The ash crust occludes the red undercut at the base.
            ember = block[:, 4] < .30
            block[ember, 9] = 1
            block[ember, 10:13] = [.29, .003, .001]
            block[:, 8] = .82
        else:
            # Thin luminous seams travel up one side of each branch.
            height = block[:, 1]
            x0, z0 = block[:, 0], block[:, 2]
            band = np.sin(15*x0+19*height-17*z0)
            side = x0*block[:, 3]+z0*block[:, 5]
            threshold = .229 if part == "tongues" else .049
            lit = (side > threshold) & (band > -.39) & (height > .43) & (block[:, 4] > -.22)
            block[lit, 9] = 2
            block[(side < -.25) & (band < -.6), 9] = 3
        indices.extend((triangles+len(data)).tolist())
        data = np.vstack((data, block))
        motion.append(delta)
    return pack_strike(data, indices, motion, "Black Flame")


def combine_rockpile(data, indices, materials, seams):
    """Fit the Tripo shell behind the G605 boulders and turning G606 stake."""
    from scipy.spatial import cKDTree

    require(len(materials) == 1 and len(indices) == 4486*3, "unexpected Rockpile hull")
    source = data
    # Reserve room for separate stones without flattening the private
    # single-view study. Keep only the welded, averaged corner samples.
    xyz, faces, nearest = reduce_mesh(data[:, :3], np.array(indices).reshape(-1, 3), 2250)
    data = source[nearest].copy()
    data[:, :3] = xyz
    indices[:] = faces.ravel().tolist()
    seams.clear()
    data = repair_reduction(data, indices, seams, (2232, 2), (1114, 2224))
    seams.clear()
    # Pinch the squared-off rear of the single-view shell. The top and
    # bottom ends of the old Tripo stake recede behind the moving one.
    x, y, z = data[:, :3].T.copy()
    radius = np.sqrt(np.clip(1-.76*(x/1.38)**2-.31*(y/1.8)**2, .09, 1))
    data[:, 2] = .815*radius*np.tanh((z+.15)*3.1)
    data[:, 0] = .888*x*np.exp(-.32*((z+.15)/.52)**2)
    data[:, 1] = y*np.exp(-.38*((z+.15)/.52)**2)
    data[:, 1] -= data[:, 1].min()
    data[:, 1] *= 1.49/data[:, 1].max()
    data[:, 3:6] = normalized(.82*area_normals(data[:, :3], indices)+.18*data[:, 3:6])
    grey = np.clip(.027 + .38*(data[:, 10:13] @ [.213, .715, .072]), .037, .29)
    data[:, 10:13] = grey[:, None]*[.83, .91, 1]
    data[:, 8] = .54+.45*data[:, 8]
    data[:, 13] *= .35

    # Transfer patches from the source boulders onto the articulated
    # courses. Exclude the amber stake from the gray stone finish.
    rock = source[source[:, 10] < 1.65*source[:, 11]]
    tree = cKDTree(rock[:, :3])
    materials["bark"] = (1, np.zeros(3))
    materials["eye"] = (2, np.array([.58, .48, .32]))
    materials["sparks"] = (3, np.array([1.3, .014, .003]))
    styles = {
        "stone": (0, [.22, .25, .29], .72), "wood": (1, [.32, .105, .021], .66),
        "pupil": (1, [.004, .003, .008], .48), "iris": (2, [.87, .9, .82], .28),
        "spark": (3, [.89, .004, .003], .18),
    }
    moving = []
    parts = list(bob_detail_parts("07-rockpile.pipe"))
    # Approximate each neighbor by its inscribed volume for static contact
    # shading. The boulders part on attack, so keep the falloff short.
    stones = {part: (block[:, :3].mean(axis=0), np.ptp(block[:, :3], axis=0)*.43)
              for part, block, _, _ in parts if part.startswith("stone_")}
    for part, block, triangles, delta in parts:
        kind = part.split("_")[0]
        block[:, 9], block[:, 10:13], block[:, 8] = styles[kind]
        if kind == "stone":
            query = block[:, :3]*[.96, 1, .53]
            _, ids = tree.query(query, workers=1)
            surface = rock[ids]
            tone = surface[:, 10:13] @ [.213, .715, .072]
            occlusion = np.zeros(len(block))
            for name, (center, radii) in stones.items():
                if part != name:
                    offset = (center-block[:, :3])/radii
                    d = np.linalg.norm(offset, axis=1)
                    occlusion += np.clip(1.59-d, 0, 1)
            up = block[:, 4]
            light = (.109+.85*tone)*np.clip(.77+.51*up, .27, 1.12)
            light *= np.clip(1-.93*occlusion, .16, 1)
            block[:, 10:13] = light[:, None]*[.76, .86, 1]
            # Orient the mineral grain per boulder in its rest frame.
            center, _ = stones[part]
            direction = center-[0, .35, 0]
            direction[0] *= .58
            direction[1] *= .19
            direction[2] = np.copysign(max(.41, abs(direction[2])), direction[2])
            tangent = np.cross([0, 1, 0], direction)
            tangent /= np.linalg.norm(tangent)
            bitangent = np.cross(direction, tangent)
            bitangent /= np.linalg.norm(bitangent)
            block[:, 6:8] = .5+.68*((block[:, :3]-center)@np.column_stack((tangent, bitangent)))
            block[:, 8] = .54+.45*surface[:, 8]
            block[:, 13] = .35*surface[:, 13]
        elif kind == "wood":
            x, y, z = block[:, :3].T
            grain = .85+.37*np.sin(31*x+36*y+19*z)+.21*np.cos(49*y+25*z)
            if part in ("wood_bark", "wood_fiber"):
                grain *= .36
            if part in ("wood_rind", "wood_shard"):
                grain *= 1.35
            block[:, 10:13] *= grain[:, None]
        elif kind == "spark":
            block[block[:, 1] > .625, 11] = .29
        indices.extend((triangles+len(data)).tolist())
        normal = area_normals(block[:, :3]+delta, triangles)
        motion = np.column_stack((delta, normal-block[:, 3:6]))
        moving.extend(np.rint(motion*8192).astype(int))
        data = np.vstack((data, block))
    require(len(indices) <= MAX_FACES*3 and len(data) <= MAX_VERTICES and
            moving and np.max(np.abs(moving)) <= 32767, "Rockpile exceeds native limits or has no strike")
    return data, moving


def combine_swamp_slime(data, indices, materials, seams):
    """Fit the Tripo mantle to Bob's flared base and keep the curled siphons."""
    # The reviewed LOD has one doubled, oppositely wound triangle sticking
    # out of its right shoulder. Drop the pair and the sole orphan vertex.
    faces = np.array(indices).reshape(-1, 3)
    _, group, counts = np.unique(np.sort(faces, axis=1), axis=0,
                                 return_inverse=True, return_counts=True)
    keep = counts[group.ravel()] == 1
    require(keep.sum() == 2998, "unexpected Swamp Slime topology")
    retained = np.repeat(keep, 3)
    remap = retained.cumsum()-1
    seams[:] = [(remap[i], sample) for i, sample in seams if retained[i]]
    used, compact = np.unique(faces[keep].ravel(), return_inverse=True)
    indices[:] = compact.ravel().tolist()
    data = data[used]
    # Relax the reduced hull, keeping the sampled normals for fine detail.
    data[:, :3], relaxed = smooth_geometry(data[:, :3], compact.reshape(-1, 3), 4)
    data[:, 1] = (data[:, 1]-data[:, 1].min()) * (1.8/np.ptp(data[:, 1]))
    table = bob_table_reader()
    start, first, count = table("bobModels", 3)[1]
    parts = table("bobParts", 4)[first:first+count]
    points = table("bobPoints", 4)[start:start+parts[:, 1].sum()]
    require(parts[:, 0].tolist() == [0, 1, 3] and len(materials) == 1,
            "unexpected Swamp Slime part layout")
    scale = 1.8 / np.ptp(points[:, 1])
    bob = points[:, :3].astype(float)
    bob[:, 1] -= bob[:, 1].min()
    bob *= scale
    body = bob[:parts[0, 1]]
    # Match the width, depth and center of the mantle in overlapping bands.
    # Preserve the Tripo folds inside each band and smooth the transitions.
    heights = np.linspace(0, 1.8, 13)
    profile = []
    for h in heights:
        a = data[abs(data[:, 1]-h) < .14][:, [0, 2]]
        b = body[abs(body[:, 1]-h) < .14][:, [0, 2]]
        require(len(a) > 2 and len(b) > 2, "incomplete Swamp Slime profile")
        stretch = np.ptp(b, axis=0)/np.ptp(a, axis=0)
        profile.append([*stretch, *(b.min(0)-a.min(0)*stretch)])
    profile = np.array(profile)
    profile[1:-1] = (profile[:-2]+2*profile[1:-1]+profile[2:])*.25
    y = data[:, 1]
    sx, sz, tx, tz = [np.interp(y, heights, p) for p in profile.T]
    ax, az, bx, bz = [np.interp(y, heights, np.gradient(p, heights)) for p in profile.T]
    dx = data[:, 0]*ax+bx
    dz = data[:, 2]*az+bz
    data[:, 0] = sx*data[:, 0]+tx
    data[:, 2] = sz*data[:, 2]+tz

    def finish(ids, normals, rgb, rough):
        # Inverse transpose of the local mantle fit, including its taper.
        normals[:] = normalized(.55*relaxed[ids]+.45*normals)
        normals[:, 0] /= sx[ids]
        normals[:, 2] /= sz[ids]
        normals[:, 1] -= normals[:, 0]*dx[ids]+normals[:, 2]*dz[ids]
        normals[:] = normalized(normals)
        # Match the green trunk, blue recesses and warm foot of the PC34
        # sprite. Preserve luminance variation in the original Tripo atlas.
        light = rgb @ [.213, .715, .072]
        shade = np.clip((.09-light)/.055, 0, 1)
        foot = np.clip((.14-y[ids])/.085, 0, 1)
        rgb[:] = rgb*[.37, 2.87, 1.31] + shade[:, None]*[0, 0, .28]
        rgb[:] += foot[:, None]*([.99, .61, .069]-rgb)
        np.clip(rgb, 0, 1, out=rgb)
        rough[:] = np.clip(.292+rough, .32, .53)

    finish(np.arange(len(data)), data[:, 3:6], data[:, 10:13], data[:, 8])
    if seams:
        samples = np.stack([sample for _, sample in seams])
        ids = np.array([indices[corner] for corner, _ in seams])
        finish(ids, samples[:, 7:10], samples[:, 4:7], samples[:, 2])
        for (_, sample), adjusted in zip(seams, samples):
            sample[:] = adjusted

    # G588 has five filaments and four dark recesses under a shared hood.
    # G589 raises the far right tip above it, adding three source rows.
    materials["filaments"] = (1, np.zeros(3))
    materials["glands"] = (2, np.array([.14, .034, .005]))
    materials["recesses"] = (3, np.zeros(3))
    styles = {"lash": (1, [.012, .54, .57], .32), "hood": (0, [.028, .52, .073], .35),
              "pit": (3, [.002, .008, .041], .42), "glint": (2, [.89, .93, .95], .18),
              "spore": (2, [.71, .041, .004], .26), "seed": (2, [.63, .028, .003], .24)}
    source = "01-swamp-slime.pipe"
    gait = {part: delta for part, _, _, delta in bob_detail_parts(source, (1, 0))}
    moving = []
    mantle = data[:, :3].copy()
    hood = None
    for part, block, tris, delta in bob_detail_parts(source):
        kind = part.split("_")[0]
        block[:, 9], block[:, 10:13], block[:, 8] = styles[kind]
        if kind in ("spore", "seed"):
            center = block[:, :3].mean(0)
            hull = mantle if kind == "spore" else hood
            anchor = np.argmin(np.sum((hull-center)**2, axis=1))
            block[:, :3] += hull[anchor]-center
        if kind == "lash":
            # Broad roots share the mantle's green. The curling tips
            # brighten toward cyan, with deep blue-green on the underside.
            root = np.clip((block[:, 1]-1.29)/.17, 0, 1)
            block[:, 10:13] += root[:, None]*([.031, .53, .063]-block[:, 10:13])
            # Darken the folds with a cool cast beneath the cyan skin.
            groove = np.sin(29*block[:, 1]+12*block[:, 2]+17*block[:, 0])
            block[:, 11] *= .79+.23*block[:, 4]+.08*groove
            block[:, 12] += .12*(1-root)+.035*groove
            block[:, 8] -= .046*groove
            if part == "lash_r":
                # Author the extra height before the runtime's common
                # 66/69 compression. Only the raised tip escapes the hood.
                h = block[:, 1]+delta[:, 1]
                delta[:, 1] += h*(3/66)*np.clip((h-1.49)/.29, 0, 1)
        if kind == "hood":
            hood = block[:, :3].copy()
            ripple = np.sin(32*hood[:, 0]+17*hood[:, 1]+14*hood[:, 2])
            block[:, 11] *= .81+.22*block[:, 4]+.19*ripple
            block[:, 12] += .091*(1-block[:, 4])
        indices.extend((tris+len(data)).tolist())
        moving.extend(articulate_part(part, block, tris, gait[part], delta, len(data)))
        data = np.vstack((data, block))
    require(np.isfinite(data).all() and len(data) <= MAX_VERTICES and
            len(indices) <= MAX_FACES*3, "invalid Swamp Slime fit")
    return data, moving


def articulate_part(name, block, triangles, gait, delta, start):
    """Pack a Bob part's lateral sway and its strike position and normal."""
    normals = area_normals(block[:, :3], triangles)
    block[:, 3:6] = normals
    hit = area_normals(block[:, :3]+delta, triangles)
    require(not gait[:, 1:].any(), f"expected lateral gait for {name}")
    offsets = np.column_stack((gait[:, 0], delta, hit-normals))
    packed = np.rint(offsets*8192).astype(int)
    require(np.max(np.abs(packed)) <= 32767, f"{name} motion overflow")
    return [(start+i, row) for i, row in enumerate(packed) if row.any()]


def wizard_iris_contrast():
    """Polar fibres and limbal shading for the G594/G595 Tripo cornea."""
    y, x = np.indices((256, 256), dtype=float)
    x, y = ((v+.5)/256-.5 for v in (x, y))
    r, a = np.hypot(x, y)*2.8, np.arctan2(y, x)
    ray = a+.017*np.sin(8*a+7*r)+.015*np.cos(13*r-3*a)+.007*np.cos(27*r+11*a)
    strands = (.18*np.sin(39*ray+2*r) + .13*np.sin(73*ray-5*r) +
               .14*np.sin(117*ray+np.sin(5*r)) + .07*np.sin(197*ray))
    # Ease the fine structures out under the pupil and dark outer ring.
    fibres = np.clip((r-.035)*4, 0, 1)*np.clip((1-r)*9, 0, 1)
    value = 1+.72*strands*fibres-.43*np.exp(-((r-.96)/.068)**2)
    value += .22*np.exp(-((r-.63-.031*np.cos(11*a))/.067)**2)
    return np.rint(np.clip(value, .28, 1.68)*128).astype(np.uint8)


def combine_wizard_eye(data, indices, materials, seams):
    """Fit the Tripo globe and animate Bob's asymmetric G594/G595 crown."""
    require(len(data) == 1652 and len(indices) == 3300*3, "unexpected Wizard Eye reduction")
    # Rotate the Tripo iris to +Z and center it on Bob's aperture.
    angle = -.205
    c, s = np.cos(angle), np.sin(angle)
    rotation = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
    aligned = data[:, :3] @ rotation.T
    # G594 covers 53 columns at the iris centre. The thin outer stalks
    # set the overall width, so widen the globe under them independently.
    span = np.array([1.551, 1.273, 1.172])
    stretch = span / np.ptp(aligned, axis=0)
    xyz = (aligned-aligned.min(axis=0))*stretch - [span[0]/2, 0, span[2]/2]
    faces = np.array(indices).reshape(-1, 3)
    relaxed, _ = smooth_geometry(xyz, faces, 2)
    xyz += .5*(relaxed-xyz)
    x, y, z = xyz.T
    y -= y.min()
    radius = np.hypot(x/.35, (y-.61)/.264)
    angle = np.arctan2((y-.61)/.264, x/.35)
    # A shallow polished lens sits inside the original scaly brow.
    front = z > .29
    iris = front*np.clip((1.04-radius)/.18, 0, 1)
    z += iris*(.59-.064*radius**2-z)
    data[:, :3] = xyz
    radial = normalized(xyz-[0, .624, 0])
    skin = normalized(.39*normalized((data[:, 3:6] @ rotation.T) / stretch)+.61*radial)
    cornea = normalized(np.column_stack((x, 1.65*(y-.61), np.full(len(x), .94))))
    data[:, 3:6] = normalized(skin+(cornea-skin)*iris[:, None])
    data[:, 8] = .49-.29*iris
    # Map the cornea linearly. Project the rear onto the neutral outer
    # margin. The seam guard rejects triangles spanning the back pole.
    distance = np.where(front, np.maximum(1.4, radius/.96), np.maximum(radius/.96, 1e-8))
    data[:, 6:8] = .5 + np.column_stack((x/.35, (y-.61)/.264)) / (2*distance[:, None])
    rim = front * np.clip(1-abs(radius-1.026)/.135, 0, 1)
    # Gold warts interrupt the turquoise skin around the copper rim.
    fleck = np.clip((np.cos(angle*13+2*radius)-.045)*1.87, 0, 1)
    scales = front * fleck * np.clip(1-abs(radius-1.286)/.268, 0, 1)

    def accent(ids, rgb):
        rgb[:] += scales[ids, None]*([.97, .765, .071]-rgb)
        rgb[:] += iris[ids, None]*([.408, .436, .47]-rgb)
        rgb[:] += rim[ids, None]*([.29, .094, .011]-rgb)

    accent(np.arange(len(data)), data[:, 10:13])
    for corner, sample in seams:
        index = indices[corner]
        sample[:3], sample[7:10] = data[index, 6:9], data[index, 3:6]
        accent([index], sample[None, 4:7])

    materials["dark"] = (1, np.zeros(3))
    materials["glow"] = (2, np.array([.15, .12, .07]))
    materials["stalk"] = (3, np.zeros(3))
    styles = {"stalk": (3, [.023, .36, .39], .4), "eye": (2, [.89, .93, .93], .24),
              "glint": (2, [.95, .97, .99], .2), "pupil": (1, [.005, .006, .006], .28),
              "slit": (1, [.003, .002, .004], .39)}
    source = "03-wizard-eye.pipe"
    gait = {part: delta for part, _, _, delta in bob_detail_parts(source, (1, 0))}
    moving = []
    for part, block, tris, delta in bob_detail_parts(source):
        kind = part.split("_")[0]
        block[:, 9], block[:, 10:13], block[:, 8] = styles[kind]
        if kind == "stalk":
            # A narrow gold band below each socket echoes G594.
            tip = block[-6:, :3].mean(axis=0)
            band = np.clip(1-abs(np.linalg.norm(block[:, :3]-tip, axis=1)-.116)/.056, 0, 1)
            block[:, 10:13] += band[:, None]*([.65, .465, .015]-block[:, 10:13])
        if kind == "eye":
            # Gold joins the stalk at the back of each satellite eye.
            band = np.clip((.51-block[:, 5])*1.9, 0, 1)
            block[:, 10:13] += band[:, None]*([.86, .73, .087]-block[:, 10:13])
            base = np.clip(-block[:, 5]*1.6, 0, 1)
            block[:, 10:13] += base[:, None]*([.035, .29, .306]-block[:, 10:13])
        if kind in ("slit", "glint"):
            # Fit both endpoint poses to the convex cornea.
            def seat(points):
                r2 = (points[:, 0]/.35)**2 + ((points[:, 1]-.61)/.264)**2
                return points[:, 2]+.013-.064*r2
            depth = seat(block)
            delta[:, 2] = seat(block[:, :3]+delta)-depth
            block[:, 2] = depth
        moving.extend(articulate_part(part, block, tris, gait[part], delta, len(data)))
        indices.extend((tris+len(data)).tolist())
        data = np.vstack((data, block))
    require(moving and np.isfinite(data).all(), "invalid Wizard Eye bake")
    require(len(data) <= MAX_VERTICES and len(indices) <= MAX_FACES*3, "Wizard Eye exceeds native limits")
    return data, moving


def floats(values):
    return ",".join(f"{float(value):.8e}f" for value in values)


def screamer_finish(raw, digest):
    """Transfer the reviewed Tripo G603 study onto the articulated Bob fan."""
    import subprocess
    from PIL import Image

    # The pinned GLB has a single primitive. Decode neither its five million
    # triangles nor the tangent streams. Keep every 29th position and UV.
    decoder = Path(__file__).with_name("dm1-tripo-lod") / "sample-screamer.mjs"
    sample = subprocess.run(["node", str(decoder)], input=raw, stdout=subprocess.PIPE)
    require(sample.returncode == 0 and len(sample.stdout) == 90116*20,
            "Screamer sampling failed, check tools/dm1-tripo-lod dependencies")
    data = np.frombuffer(sample.stdout, dtype="<f4")
    xyz = data[:90116*3].reshape(-1, 3)
    uv = data[90116*3:].reshape(-1, 2)
    size = struct.unpack_from("<I", raw, 12)[0]
    doc = json.loads(raw[20:20+size])

    def texture(index):
        view = doc["bufferViews"][doc["images"][index]["bufferView"]]
        start = size + 28 + view["byteOffset"]
        with Image.open(io.BytesIO(raw[start:start+view["byteLength"]])) as image:
            image.draft("RGB", (1024, 1024))
            x, y = (uv * image.size).astype(int).T
            return np.asarray(image.convert("RGB"))[y % image.height, x % image.width]

    rgb, mr = texture(0), texture(1)
    table = bob_table_reader()
    models = table("bobModels", 3)
    start, first, count = models[6]
    points = table("bobPoints", 4)[start:models[7, 0], :3]
    pose_hash = hashlib.sha256(points.astype("<i2").tobytes()).hexdigest()
    require(pose_hash == "1e0621c26d7613a7c5b88ff4f4d9d330d1b8c4582f2938f4f92795a19ac7fea6",
            "expected the reviewed G603 Bob pose")
    parts = table("bobParts", 4)[first:first+count]
    slots = np.repeat(parts[:, 0], parts[:, 1])
    require(len(points) == len(slots) == 2987, "unexpected Screamer topology")
    bob = points / 8192.0
    # The sculpt faces -X. Restore the compressed front-to-back dimension
    # before matching samples. Do not mix the yellow collar into the bark.
    source = np.column_stack((xyz[:, 2]*1.8, (xyz[:, 1]+.488)*1.84, -xyz[:, 0]*3.0))
    r, g, b = rgb.T
    green = (g > r) & (g > 80) & (source[:, 1] > 1.03)
    yellow = (r > 165) & (g > 145) & (b < 90)
    bark = (r > g) & (g < 125) & (source[:, 1] < 1.14)
    require(min(green.sum(), yellow.sum(), bark.sum()) > 1000, "missing Screamer palette")
    nearest = np.zeros((len(slots), 4), dtype=int)
    for target, mask in ((slots == 0, bark), (slots == 3, yellow),
                         ((slots == 1) | (slots == 2), green)):
        rows = np.flatnonzero(mask)
        rows = rows[np.argsort(source[rows, 1], kind="stable")]
        heights = source[rows, 1]
        for i in np.flatnonzero(target):
            y = np.clip(bob[i, 1], heights[0], heights[-1])
            lo, hi = heights.searchsorted((y-.06, y+.06))
            candidates = rows[lo:hi]
            delta = source[candidates] - bob[i]
            distance = np.einsum("ij,ij->i", delta, delta)
            nearest[i] = candidates[np.argpartition(distance, 3)[:4]]

    # Translate each complete rosette towards its local Tripo surface.
    # Preserve the shared rim and all Bob gait, root and strike deltas.
    shifts = np.zeros((len(points), 2), dtype=int)
    for group in np.flatnonzero(slots == 1).reshape(-1, 12):
        delta = source[nearest[group]].mean(axis=(0, 1)) - bob[group].mean(axis=0)
        shifts[group] = np.rint(np.clip(delta[[0, 2]]*.32, -.018, .018)*4096)
    # Anchor the sampled sRGB colours to G603's two greens and brown
    # trunk, retaining the Tripo cyan islands and matte yellow stalks.
    palette = np.array([[111, 65, 21], [32, 158, 51], [13, 116, 31], [255, 214, 52]])
    color = rgb[nearest].mean(axis=1)*.70 + palette[slots]*.30
    color[slots == 2] *= .83
    linear = np.where(color <= 10.31475, color/3294.6, ((color/255+.055)/1.055)**2.4)
    rough, metal = mr[nearest].mean(axis=1)[:, 1:3].T
    rough = np.clip(rough + np.choose(slots, [89, 61, 69, 54]), 100, 243)
    values = np.rint(np.column_stack((linear*65535, rough, metal, shifts))).astype(int)
    lines = ["/* Generated by tools/import_dm1_tripo_glb.py for the Bob Screamer.",
             f" * G603 Tripo SHA256 {digest}", f" * Bob rest coordinates SHA256 {pose_hash} */",
             "static const ScreamerSample dm1_screamer_samples[] = {"]
    for i in range(0, len(values), 4):
        lines.append(" " + "".join("{" + ",".join(map(str, row)) + "}," for row in values[i:i+4]))
    return "\n".join(lines + ["};", ""])


def stone_golem_finish(data, digest):
    """Sample G609 stone onto the existing articulated Bob study in rest order."""
    table = bob_table_reader()
    models = table("bobModels", 3)
    start, first, count = models[9]
    end = models[10, 0]
    points = table("bobPoints", 4)[start:end, :3]
    parts = table("bobParts", 4)[first:first+count]
    slots = np.repeat(parts[:, 0], parts[:, 1])
    require(len(points) == len(slots) and 0 < len(points) <= MAX_VERTICES, "invalid Golem mesh")
    # Ignore the fused ground shadow and the blown highlights of the
    # single-view study. The existing Golem retains its volume, normal
    # field and grip. Carry the grain around to the sides and the rear.
    tone = data[:, 10:13] @ [.213, .715, .072]
    stone = (data[:, 2] > -.02) & (tone > .037) & (tone < .62)
    require(stone.any(), "missing Golem stone samples")
    patch = np.column_stack((data[stone, :2], tone[stone], data[stone, 8], data[stone, 13]))
    x, y, z = points.T * (1.8 / np.ptp(points[:, 1]))
    coords = np.column_stack((.71*x+.14*z, y-y.min()))
    values = np.zeros((len(slots), 3), dtype=int)
    for first in range(0, len(coords), 128):
        chunk = coords[first:first+128]
        distance = np.sum((chunk[:, None]-patch[None, :, :2])**2, axis=2)
        sample = patch[np.argmin(distance, axis=1)]
        # Stone has softer highlights than the glossy Tripo preview.
        values[first:first+len(chunk)] = np.rint(np.column_stack((
            np.clip(62 + 390*sample[:, 2], 67, 210),
            np.clip(142 + 262*sample[:, 3], 142, 241),
            np.clip(10 + 147*sample[:, 4], 10, 69))))
    # Retain short-range self-shadow only in crevices that stay occluded
    # through G609–G612. A temporary hand or club shadow must not follow
    # the body when the clasp drops. Exclude the luminous eyes as casters.
    if __package__:
        from .bake_dm1_bob_creatures import SCALE, patch_visibility
    else:
        from bake_dm1_bob_creatures import SCALE, patch_visibility
    elements = table("bobElements", 1).ravel()
    faces, base = [], 0
    for slot, size, offset, length in parts:
        if slot != 3:
            faces.append(base + elements[offset:offset+length].reshape(-1, 3))
        base += size
    triangles = np.vstack(faces)
    motion = table("bobMotions", 9)[table("bobPoints", 4)[start:end, 3]]
    poses = [points] + [points + motion[:, k:k+3] for k in (0, 3, 6)]
    visible = np.max([patch_visibility(p/SCALE, triangles) for p in poses], axis=0)
    values[:, 0] = np.rint(values[:, 0]*(.26 + .74*visible/255))
    values[slots >= 2] = 0  # keep the deep sockets and white eyes
    lines = ["/* Generated by tools/import_dm1_tripo_glb.py for the Bob Golem.",
             f" * G609 Tripo SHA256 {digest}",
             f" * Bob rest coordinates SHA256 {hashlib.sha256(points.astype('<i2').tobytes()).hexdigest()} */",
             "static const DM1ModernCreatureFinish dm1_stone_golem_finish[] = {"]
    for i in range(0, len(values), 8):
        lines.append(" " + "".join("{" + ",".join(map(str, row)) + "}," for row in values[i:i+8]))
    return "\n".join(lines + ["};", ""])


def generate(raw, creature, target=None, weld_seams=False, smooth=0, average_seam_colors=False,
             keep_largest=False, fit_bob_depth=False, item=None, correct_four_view_giggler=False,
             bake_normals=False, realistic_giggler=False, realistic_mummy=False, wizard_eye=False,
             swamp_slime=False, rockpile=False, ghost=False, black_flame=False, ruster=False,
             stone_golem=False, pain_rat=False, screamer=False):
    if item is None:
        require(type(creature) is int and 0 <= creature < 27, "invalid PC34 ID")
    else:
        limits = {5: 45, 6: 57, 7: 0, 8: 20, 9: 0, 10: 52}
        require(len(item) == 2 and item[0] in limits and
                0 <= item[1] <= limits[item[0]], "invalid PC34 item identity")
        require(not fit_bob_depth, "Bob creature depth requires a creature ID")
    digest = hashlib.sha256(raw).hexdigest()
    if screamer:
        require(item is None and creature == 6 and digest ==
                "6ef3234a7532627b946b01c589796c2409dfb56be4f219b824b950bfdfe75b72",
                "expected the reviewed PC34 Screamer")
        require(not any((target, weld_seams, smooth, average_seam_colors, keep_largest,
                         fit_bob_depth, correct_four_view_giggler, bake_normals, realistic_giggler,
                         realistic_mummy, wizard_eye, swamp_slime, rockpile, ghost, black_flame,
                         ruster, stone_golem, pain_rat)), "Screamer requires its own transfer")
        return screamer_finish(raw, digest)
    if pain_rat:
        require(item is None and creature == 4 and digest ==
                "16361d247be671954d27087e999a701b631f542e6836f3a053bae644bf1ad082",
                "expected the reviewed Pain Rat LOD")
        require(weld_seams and bake_normals and not any((target, smooth, average_seam_colors,
                keep_largest, fit_bob_depth, correct_four_view_giggler, realistic_giggler,
                realistic_mummy, wizard_eye, swamp_slime, rockpile, ghost, black_flame, ruster,
                stone_golem)), "Pain Rat requires seam welding and normal baking alone")
    if stone_golem:
        require(item is None and creature == 9 and digest ==
                "becbbd5e1f612971d1f2bd18bc66f40868827743194c476d2d6f9e9ae4f2ec44",
                "expected the reviewed PC34 Stone Golem")
        require(weld_seams and average_seam_colors and
                not any((target, smooth, keep_largest, fit_bob_depth, correct_four_view_giggler,
                         realistic_giggler, realistic_mummy, wizard_eye, swamp_slime, rockpile,
                         ghost, black_flame, ruster, bake_normals)),
                "Stone Golem requires welded seams and averaged colors alone")
    if ruster:
        require(item is None and creature == 5 and digest ==
                "7cdc16529ad1a5f2c891860cb93de1b2b133b75ba40f1a09723da58a249a3cf7",
                "expected the reviewed PC34 Ruster")
        require(weld_seams and not bake_normals and average_seam_colors and
                not any((target, smooth, keep_largest, fit_bob_depth, correct_four_view_giggler,
                         realistic_giggler, realistic_mummy, wizard_eye, swamp_slime, rockpile,
                         ghost, black_flame)),
                "Ruster requires welded seams and averaged colors alone")
    if black_flame:
        require(item is None and creature == 11 and digest ==
                "1d61f32973e8dc01058054579fc3c22f485f0354785149cf65991543e2b51229",
                "expected the reviewed PC34 Black Flame")
        require(weld_seams and bake_normals and smooth == 10 and average_seam_colors and
                not any((target, keep_largest, fit_bob_depth, correct_four_view_giggler,
                         realistic_giggler, realistic_mummy, wizard_eye, swamp_slime, rockpile, ghost)),
                "Black Flame requires all components, welded and averaged, with ten smoothing passes and normal baking")
    if ghost:
        require(item is None and creature == 8 and digest ==
                "3cbc8ba36f25ce0a24283dca771de10130f6f052c1b3243d6f40452d4f78b9da",
                "expected the reviewed PC34 Ghost")
        require(weld_seams and bake_normals and smooth == 5 and average_seam_colors and
                not any((target, keep_largest, fit_bob_depth, correct_four_view_giggler,
                         realistic_giggler, realistic_mummy, wizard_eye, swamp_slime, rockpile)),
                "Ghost requires all welded trails with averaged colors, five smoothing passes and normal baking")
    if rockpile:
        require(item is None and creature == 7 and digest ==
                "1df2fad58d4d6c01d55d9b5afba3e017255216e2209c8d171688832703536ae5",
                "expected the reviewed PC34 Rockpile")
        require(weld_seams and bake_normals and smooth == 10 and average_seam_colors and
                keep_largest and not any((target, fit_bob_depth, correct_four_view_giggler,
                realistic_giggler, realistic_mummy, wizard_eye, swamp_slime)),
                "Rockpile requires the welded, averaged largest component with ten smoothing passes and normal baking")
    if swamp_slime:
        require(item is None and creature == 1 and digest ==
                "b6ac2ca44cae88461f5c75f2f1875e581a28f0891a374177e82401416a127148",
                "expected the reviewed realistic Swamp Slime")
        require(weld_seams and bake_normals and not any((target, smooth, average_seam_colors,
                keep_largest, fit_bob_depth, correct_four_view_giggler, realistic_giggler,
                realistic_mummy, wizard_eye)),
                "Swamp Slime requires seam welding and normal baking alone")
    if realistic_mummy:
        require(item is None and creature == 10 and digest ==
                "78cf5c5026cfebba7349cca8b5ef0abf8ef29ee529309b54c443c295c77fbec2",
                "expected the reviewed realistic Mummy")
        require(weld_seams and bake_normals and not any((target, smooth, average_seam_colors,
                keep_largest, fit_bob_depth, correct_four_view_giggler, realistic_giggler)),
                "realistic Mummy requires seam welding and normal baking alone")
    if wizard_eye:
        require(item is None and creature == 3 and digest ==
                "e04ada73fb7fd414729368323192ddb0dc7e964f3e1c748f1406d6ac823e0e8a",
                "expected the reviewed Wizard Eye globe")
        require(weld_seams and bake_normals and not any((target, smooth, average_seam_colors,
                keep_largest, fit_bob_depth)), "Wizard Eye requires seam welding and normal baking")
    if realistic_giggler:
        require(item is None and creature == 2 and digest ==
                "5515f1f8f23db09e1fb8aac97c3c9796a9a424bcefe2c9fa165b5c56b98488e4",
                "expected the reviewed realistic Giggler LOD")
        require(weld_seams and not any((target, smooth, average_seam_colors,
                                        keep_largest, fit_bob_depth, correct_four_view_giggler)),
                "realistic Giggler requires seam welding without geometry changes")
    if correct_four_view_giggler:
        require(item is None and creature == 2 and digest ==
                "15c4a8286c980c4d0c666c0a797ab53b37667d07071a9440eee03ac32d9a1e1c",
                "expected the reviewed four-view Giggler LOD")
        require(weld_seams and not any((target, smooth, average_seam_colors,
                                        keep_largest, fit_bob_depth, bake_normals)),
                "Giggler correction requires --weld-seams alone")
    data, indices, materials, total, seams = mesh_data(
        Glb(raw), target, weld_seams, smooth, average_seam_colors, keep_largest, bake_normals)
    if stone_golem:
        return stone_golem_finish(data, digest)
    options = []
    if pain_rat:
        data, moving = combine_pain_rat(data, indices, materials, seams)
        contrast = surface_contrast(Glb(raw), 50, 1.25)
        options.append("G596-G599 Pain Rat with partial relaxation, Bob bite and Tripo fur")
    if ruster:
        data, moving = combine_ruster(data, indices, materials, seams)
        options.append("G600-G602 Ruster with Tripo relief on 90 overlapping Bob scales and jointed legs")
    if black_flame:
        data, moving = combine_black_flame(data, indices, materials, seams)
        options.append("Black Flame with Bob tongues, coals and sparks")
    if ghost:
        data, moving = combine_ghost(data, indices, materials, seams)
        options.append("G607-G608 Ghost with Tripo eyes and articulated Bob shroud")
    if rockpile:
        data, moving = combine_rockpile(data, indices, materials, seams)
        options.append("G605-G606 Rockpile with reduced 2224-triangle core, articulated Bob stones, "
                       "turning timber, eye and lightning")
    if swamp_slime:
        data, moving = combine_swamp_slime(data, indices, materials, seams)
        options.append("G588-G589 Swamp Slime with four-pass hull relaxation, Bob hood and five curling siphons")
    if realistic_mummy:
        data, moving = pose_mummy(data, indices, seams)
        contrast = surface_contrast(Glb(raw), 138, 1.72)
        options.append("Mummy with three-pass partial relaxation, Bob wrist poses and rolled G613-G616 wraps")
    if wizard_eye:
        data, moving = combine_wizard_eye(data, indices, materials, seams)
        contrast = wizard_iris_contrast()
        options.append("G594-G595 Wizard Eye with ten articulated Bob eyes and a fibrous iris")
    if realistic_giggler:
        data = repair_reduction(data, indices, seams, (5362, 4), (2667, 5346))
        tint_realistic_giggler(data, indices, seams)
        moving = pose_giggler(data, indices, seams)
        contrast = surface_contrast(Glb(raw), 62, 1.25)
        options.append("G590-G592 Giggler with Bob arm and stride guides, Tripo surface detail")
    if bake_normals:
        options.append("sampled tangent-space normal maps")
    if correct_four_view_giggler:
        correct_giggler(data, indices, seams)
        options.append("four-view Giggler rear relief and PC34 accents")
    if keep_largest:
        options.append("largest component per primitive")
    if fit_bob_depth:
        ratio = bob_depth_ratio(creature)
        fit_depth(data, seams, ratio)
        options.append(f"Bob depth/height {ratio:.9g}")
    name = (f"dm1_tripo_{creature:02d}" if item is None else
            f"dm1_tripo_item_{item[0]}_{item[1]:02d}")
    identity = f"ID {creature}" if item is None else f"item {item[0]}/{item[1]}"
    lines = ["/* Generated by tools/import_dm1_tripo_glb.py from a supplied GLB.",
             f" * SHA256 {digest}",
             f" * PC34 {identity}, input triangles {total}, target {target or 'unchanged'}, weld seams {weld_seams}.",
             f" * Smoothing passes {smooth}, average seam colors {average_seam_colors}. */",
             '#include "dm1_modern_creature_mesh.h"',
             f"static const DM1ModernCreatureMesh {name}_mesh = {{",
             f" {len(data)}, {len(indices)}, {{"]
    if options:
        lines.insert(4, "/* " + ", ".join(options) + ". */")
    lines += ["  {" + floats(row[:9]) + f",{int(row[9])}}}," for row in data]
    lines += [" }, {"]
    for i in range(0, len(indices), 24):
        lines.append("  " + ",".join(map(str, indices[i:i+24])) + ",")
    surfaces = [row[[6, 7, 8, 13, 10, 11, 12, 3, 4, 5]] for row in data]
    corners = list(indices)
    if seams:
        extra = {}
        for corner, sample in seams:
            key = tuple(sample)
            if key not in extra:
                extra[key] = len(surfaces)
                surfaces.append(sample)
            corners[corner] = extra[key]
    require(len(surfaces) <= 65535, "surface index overflow")
    lines += [" },0,0", "};", f"static const DM1ModernCreatureSurface {name}_surfaces[] = {{"]
    lines += [" {" + floats(row[:4]) + ",{" + floats(row[4:7]) + "},{" + floats(row[7:]) + "}}," for row in surfaces]
    mapping = f"{name}_mesh.indices"
    if seams:
        mapping = f"{name}_corners"
        lines += ["};", f"static const uint16_t {mapping}[] = {{"]
        for i in range(0, len(corners), 24):
            lines.append(" " + ",".join(map(str, corners[i:i+24])) + ",")
    lines += ["};", f"static const DM1ModernCreatureMaterial {name}_materials[4] = {{"]
    for slot, emissive in materials.values():
        values = data[data[:, 9] == slot]
        rough, metal = values[:, [8, 13]].mean(axis=0)
        mean = values[:, 10:13].mean(axis=0)
        lines.append(" {{" + floats(mean) + "}," + floats((rough, metal)) +
                     ",{" + floats(emissive) + "}},")
    lines += ["};", f"static const DM1ModernCreatureImport {name}_import = {{",
              f" &{name}_mesh,{name}_materials,{name}_surfaces,{mapping},",
              f" {len(materials)},{len(surfaces)}", "};", ""]
    if swamp_slime or wizard_eye:
        lines.append("static const struct { uint16_t vertex; int16_t delta[7]; } " + name + "_motion[] = {")
        for vertex, row in moving:
            lines.append(" {" + str(vertex) + ",{" + ",".join(map(str, row)) + "}},")
        lines += ["};", ""]
    if rockpile:
        lines.append("static const int16_t dm1_tripo_07_motion[][6] = {")
        lines.extend(" {" + ",".join(map(str, row)) + "}," for row in moving)
        lines += ["};", ""]
    if ruster:
        lines.append("static const struct { uint16_t vertex; int16_t gait[6]; } dm1_tripo_05_motion[] = {")
        for vertex, row in moving:
            lines.append(" {" + str(vertex) + ",{" + ",".join(map(str, row)) + "}},")
        lines += ["};", ""]
    if realistic_mummy or pain_rat:
        lines.append("static const struct { uint16_t vertex; int16_t delta[6]; } " + name + "_motion[] = {")
        for vertex, row in moving:
            lines.append(" {" + str(vertex) + ",{" + ",".join(map(str, row)) + "}},")
        lines += ["};", ""]
    if realistic_giggler:
        lines.append("static const struct { uint16_t vertex; int16_t gait[12]; } dm1_tripo_02_motion[] = {")
        for vertex, row in moving:
            lines.append(" {" + str(vertex) + ",{" + ",".join(map(str, row)) + "}},")
        lines += ["};", ""]
    if realistic_mummy or realistic_giggler or pain_rat or wizard_eye:
        atlas = {2: "giggler_detail", 3: "wizard_iris", 4: "pain_rat_detail", 10: "mummy_cloth"}[creature]
        lines.append(f"const uint8_t dm1_modern_{atlas}[256*256] = {{")
        for row in contrast.reshape(-1, 32):
            lines.append(" " + ",".join(map(str, row)) + ",")
        lines += ["};", ""]
    if ghost or black_flame:
        lines.append(f"static const int16_t {name}_motion[][3] = {{")
        lines.extend(" {" + ",".join(map(str, row)) + "}," for row in moving)
        lines += ["};", ""]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    identity = parser.add_mutually_exclusive_group(required=True)
    identity.add_argument("--creature", type=int, help="PC34 creature ID 0..26")
    identity.add_argument("--item-type", type=int, help="PC34 Thing type 5..10")
    parser.add_argument("--item-subtype", type=int, help="PC34 item subtype")
    parser.add_argument("--triangles", type=int, help="opt into lossy reduction")
    parser.add_argument("--weld-seams", action="store_true",
                        help="join identical positions and preserve split normals and UVs per corner")
    parser.add_argument("--average-seam-colors", action="store_true",
                        help="average linear RGB samples at welded positions")
    parser.add_argument("--smooth", type=int, default=0,
                        help="Laplacian passes on a closed mesh (0..12, default 0)")
    parser.add_argument("--keep-largest", action="store_true",
                        help="keep the largest connected triangle group of each primitive")
    parser.add_argument("--fit-bob-depth", action="store_true",
                        help="fit depth to the corresponding Bob rest pose, preserving front shape")
    parser.add_argument("--correct-four-view-giggler", action="store_true",
                        help="correct the reviewed four-view Giggler rear and facial colors")
    parser.add_argument("--realistic-giggler", action="store_true",
                        help="bake Bob stride, reach and material detail for the reviewed realistic Giggler")
    parser.add_argument("--realistic-mummy", action="store_true",
                        help="bake Bob poses and PC34 linen contrast for the reviewed realistic Mummy")
    parser.add_argument("--screamer", action="store_true",
                        help="transfer the reviewed G603 Tripo surface to the Bob Screamer")
    parser.add_argument("--stone-golem", action="store_true",
                        help="sample the reviewed G609 mineral finish onto the existing Bob Golem")
    parser.add_argument("--ruster", action="store_true",
                        help="transfer the reviewed Ruster shell to an animated Bob volume")
    parser.add_argument("--black-flame", action="store_true",
                        help="combine the reviewed Black Flame with Bob tongues and sparks")
    parser.add_argument("--ghost", action="store_true",
                        help="fit the reviewed Ghost eyes to the animated Bob shroud")
    parser.add_argument("--rockpile", action="store_true",
                        help="combine the reviewed Rockpile with Bob's modeled rubble and lightning")
    parser.add_argument("--swamp-slime", action="store_true",
                        help="fit the reviewed Tripo slime to Bob's mantle and moving siphons")
    parser.add_argument("--pain-rat", action="store_true",
                        help="combine the reviewed Tripo rat with Bob's G599 bite")
    parser.add_argument("--wizard-eye", action="store_true",
                        help="combine the reviewed Tripo globe with Bob's animated Wizard Eye")
    parser.add_argument("--bake-normal-maps", action="store_true",
                        help="sample tangent-space normal maps into vertex and corner normals")
    parser.add_argument("--check", action="store_true", help="compare with existing output")
    args = parser.parse_args()
    try:
        require(args.source.resolve() != args.output.resolve(), "use a separate output file")
        require(args.source.stat().st_size <= MAX_INPUT, "GLB exceeds 256 MiB")
        require((args.item_type is None) == (args.item_subtype is None),
                "--item-type and --item-subtype must be supplied together")
        item = None if args.item_type is None else (args.item_type, args.item_subtype)
        output = generate(args.source.read_bytes(), args.creature, args.triangles, args.weld_seams,
                          args.smooth, args.average_seam_colors, args.keep_largest,
                          args.fit_bob_depth, item, args.correct_four_view_giggler,
                          args.bake_normal_maps, args.realistic_giggler, args.realistic_mummy, args.wizard_eye,
                          args.swamp_slime, args.rockpile, args.ghost, args.black_flame, args.ruster,
                          args.stone_golem, args.pain_rat, args.screamer)
        if args.check:
            require(args.output.read_bytes() == output.encode("ascii"), "stale output")
        else:
            args.output.write_bytes(output.encode("ascii"))
    except (OSError, ValueError, IndexError, KeyError, TypeError, struct.error,
            ImportError, np.linalg.LinAlgError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
