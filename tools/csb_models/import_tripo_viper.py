"""Bake the privately held G657 GLB into CSB geometry and palette materials.

Requires Blender 5.3.1, Bob, NumPy, Pillow and SciPy. All intermediates go
to --work-dir. No access to game data or a network service is required.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import struct
import subprocess

import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt, gaussian_filter
from scipy.sparse import coo_array
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

SOURCE = "263a1d71f445e111bba3535766326390117facb07c76e93600ab2c32cfeee5e5"
TOOLS = Path(__file__).parent
INKS = np.array([5, 3, 12, 0, 9, 10, 8, 11, 15, 13, 1])
SPAN = np.array([64, 87, 60])


def read_glb(path):
    # This specific GLB has one identity node, one indexed primitive
    # and embedded maps. The digest also pins the unstrided layout.
    with path.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != SOURCE:
            raise ValueError("Expected the original CSB G657 export")
        stream.seek(12)
        length, = struct.unpack("<I", stream.read(4))
        stream.seek(20)
        doc = json.loads(stream.read(length))
        offset = 28 + length

        def read(index, dtype, columns):
            accessor = doc["accessors"][index]
            view = doc["bufferViews"][accessor["bufferView"]]
            return np.memmap(path, dtype=dtype, mode="r", shape=(accessor["count"], columns),
                             offset=offset+view["byteOffset"]+accessor["byteOffset"])

        points = read(0, "<f4", 3)
        normals = read(1, "<f4", 3)
        uv = read(3, "<f4", 2)
        faces = read(4, "<u4", 1).reshape(-1, 3)

        def sample(index):
            view = doc["bufferViews"][doc["images"][index]["bufferView"]]
            stream.seek(offset + view["byteOffset"])
            image = Image.open(io.BytesIO(stream.read(view["byteLength"]))).convert("RGB")
            xy = (uv*image.size).astype(int) % image.size
            return np.asarray(image)[xy[:, 1], xy[:, 0]]

        return points, faces, normals, sample(0), sample(1)[:, 1]


def components(points, faces):
    start = faces.ravel()
    end = faces[:, [1, 2, 0]].ravel()
    edges = coo_array((np.ones(len(start), bool), (start, end)), shape=(len(points),)*2)
    return connected_components(edges, directed=False)


def body(vertices, indices):
    # Weld the seams before removing the two floating pieces of the
    # rattle. G658 and G659 place the tip directly on the coil.
    xyz = np.ascontiguousarray(vertices).copy()
    xyz[xyz == 0] = 0  # Canonicalize signed zero in the binary keys.
    _, ids, back = np.unique(xyz.view("V12").ravel(), return_index=True, return_inverse=True)
    points, faces = xyz[ids].astype(float), back[indices].astype(np.int32)
    count, labels = components(points, faces)
    if count != 3:
        raise ValueError("Unexpected GLB components")
    main = np.argmax(np.bincount(labels[faces[:, 0]]))
    ids, faces = np.unique(faces[labels[faces[:, 0]] == main], return_inverse=True)
    points = points[ids]
    # The generated GLB extruded two lobes of the painted floor shadow.
    # Trim only the left edge below the rattle, before closing the hull.
    x = 64*(points[:, 0]-points[:, 0].min())/np.ptp(points[:, 0])
    row = 87*(points[:, 1].max()-points[:, 1])/np.ptp(points[:, 1])
    edge = np.interp(row, [42, 43, 52, 55, 57, 60, 62, 64, 69, 76, 80],
                     [0, 6, 6, 7, 8, 10, 12, 13, 14, 15, 12])
    trim = x < edge
    points[trim, 0] = points[:, 0].min() + edge[trim]*np.ptp(points[:, 0])/64
    return points, faces.reshape(-1, 3)


def add_tip(points, faces, work):
    obj = work / "rattle.obj"
    subprocess.run(["bob", "eval", "--strict", "-q", "--scene", "--out", obj,
                    TOOLS / "viper_demon_tip.pipe"], check=True)
    tip, spikes = [], []
    for line in obj.read_text().splitlines():
        fields = line.split()
        if fields and fields[0] == "v":
            tip.append(list(map(float, fields[1:4])))
        if fields and fields[0] == "f":
            ids = [int(f.split("/")[0])-1 for f in fields[1:]]
            spikes.extend((ids[0], a, b) for a, b in zip(ids[1:], ids[2:]))
    rattle = np.array(tip)[:, [0, 2, 1]]*[1, 1, -1]
    rattle = (rattle+[0, 0, 30])*np.ptp(points, axis=0)/SPAN + points.min(0)
    np.savez(work/"body.npz", points=np.vstack((points, rattle)),
             faces=np.vstack((faces, np.array(spikes)+len(points))))


def normals(points, faces):
    a, b, c = points[faces].transpose(1, 0, 2)
    return np.cross(b-a, c-a)


def unit(x):
    return x / np.maximum(np.linalg.norm(x, axis=-1, keepdims=True), 1e-8)


def smooth(points, faces, weight):
    src, dst = faces.ravel(), np.roll(faces, -1, 1).ravel()
    sums = [np.bincount(src, weights=points[dst, i]) for i in range(3)]
    return points*(1-weight) + weight*np.stack(sums, axis=1)/np.bincount(src)[:, None]


def reduce_mesh(work):
    output = work / "lod.npz"
    subprocess.run(["blender", "-b", "-t", "1", "--factory-startup", "--python-exit-code",
                    "1", "--python", TOOLS/"reduce_viper_demon.py", "--", work/"body.npz",
                    output], check=True)
    data = np.load(output)
    points, faces = data["points"], data["faces"]
    if len(faces) > 8100 or components(points, faces)[0] != 1:
        raise ValueError("Expected one model inside the extended packet limit")
    edges = np.stack((faces, np.roll(faces, -1, 1)), axis=2).reshape(-1, 2)
    if not np.all(np.unique(np.sort(edges), axis=0, return_counts=True)[1] == 2):
        raise ValueError("Open or nonmanifold edges")
    # Relax decimation creases locally. Back off wherever a narrow
    # triangle would lose more than 80% of its signed projected area.
    n = normals(points, faces)
    step = smooth(points, faces, 0.17) - points
    for _ in range(20):
        fitted = points + step
        small = (normals(fitted, faces)*n).sum(1) < 0.20*(n*n).sum(1)
        if not small.any():
            return fitted, faces
        step[np.unique(faces[small])] *= 0.5
    raise ValueError("Unable to keep triangle orientations")


def surface_normals(points, faces):
    # Square-root area weighting keeps large flat chest facets from
    # dominating the small bevels and the face.
    n = normals(points, faces)
    n /= np.sqrt(np.linalg.norm(n, axis=1))[:, None]
    result = np.zeros_like(points)
    for i in range(3):
        np.add.at(result, faces[:, i], n)
    result = unit(result)
    for _ in range(3):
        result = unit(smooth(result, faces, 0.6))
    return result


def project(pixels, points, faces, shading, sign):
    """Find the visible low-resolution surface in each 192 by 261 tile."""
    pos = np.zeros((261, 192, 3))
    normal = np.zeros_like(pos)
    depth = np.full(pos.shape[:2], -100.)
    for face in faces:
        a = pixels[face, :2]*3
        basis = a[1:] - a[0]
        if sign*np.linalg.det(basis) >= 0:
            continue
        x0, y0 = np.maximum(0, (a.min(0) - 0.5).astype(int))
        x1, y1 = np.minimum([192, 261], (a.max(0) + 0.5).astype(int))
        if x1 <= x0 or y1 <= y0:
            continue
        y, x = np.mgrid[y0:y1, x0:x1]
        i, j = y.ravel(), x.ravel()
        uv = (np.stack((j+0.5, i+0.5), axis=1) - a[0]) @ np.linalg.inv(basis)
        weights = np.column_stack((1-uv.sum(1), uv))
        z = weights @ (sign*pixels[face, 2])
        visible = (weights.min(1) >= -1e-5) & (z > depth[i, j])
        i, j = i[visible], j[visible]
        pos[i, j] = weights[visible] @ points[face]
        normal[i, j] = weights[visible] @ shading[face]
        depth[i, j] = z[visible]
    seen = depth > -99
    return seen, pos[seen], unit(normal[seen])


def materials(tex, seen, sign):
    # Match the source material families in sRGB. Absolute brightness
    # and both lower scute colours come from the live F31 palette.
    r, g, b = tex.T
    slot = np.select([
        (r < 40) & (g < 31),                             # iron and dark markings
        (g > 83) & (g > .55*r) & (b < g*.6) & (r > 105), # eyes and pendant
        (g > 158) & (b > 135),                          # ivory
        (g > 103) & (b > g*.72) & (r < 1.6*g),         # horn rims
        (g > 86) & (b > g*.8) & (r < g*1.25),          # trim
        (b > g*.6) & (g > r*.57),                       # breastplate
        (g < r*.23) & (r > 160), (g < r*.23) & (r > 119), g < r*.23,
        g < 54,
    ], [3, 7, 8, 9, 10, 2, 6, 4, 5, 1], default=0)
    y, x = np.nonzero(seen)
    tip = (x < 42) & (y > 129) & (y < 165.6)
    slot[tip] = 3
    col, row = (x+.5)/3, (y+.5)/3
    if sign > 0:
        # G657: two narrow eyes on either side of column 37 and a
        # pale bevel at the right shoulder, below the mantle.
        span = np.abs(col-37)
        eyes = ((span-4.9)/2.15)**2 + ((row-9.5+.34*(span-4.9))/1.20)**2 < 1
        slot[eyes] = 7
        slot[eyes & (np.abs(span-5.3) < .39) & (row < 9.5)] = 3
        rim = (slot == 2) & (col > 46) & (col < 57) & (np.abs(row+.79*(col-47)-28.4) < .58)
        slot[rim] = 10
    blends = np.eye(len(INKS))[slot]
    for i, j, ramp in [(0, 1, (g-34)/40), (4, 5, (r-93)/50)]:
        pick = (slot == i) | (slot == j)
        ramp = np.clip(ramp, 0, 1)
        blends[pick, i] = ramp[pick]
        blends[pick, j] = 1-ramp[pick]
    bright = (slot == 6) & (row > 43)
    blends[bright, 6] = np.clip((r[bright]-140)/116, .54, 1)
    blends[bright, 4] = 1-blends[bright, 6]
    return slot, blends, tip


def bake(sculpt, tree, sign, *mesh):
    """Sample the high-poly normals, 4K base colour and roughness."""
    seen, centers, n = project(*mesh, sign)
    distance, idx = tree.query(centers, k=10)
    fine = sculpt[2][idx]
    weights = np.exp(-distance*140)*np.maximum(.05, (fine*n[:, None]).sum(2))**2
    weights /= weights.sum(1, keepdims=True)
    tex = (sculpt[3][idx]*weights[:, :, None]).sum(1)
    rough = (sculpt[4][idx]*weights).sum(1)
    high = unit((fine*weights[:, :, None]).sum(1))
    slot, blends, tip = materials(tex, seen, sign)

    # Pad the outer colour before filtering, including gaps between claws.
    indices = distance_transform_edt(~seen, return_distances=False, return_indices=True)

    def padded(field):
        image = np.zeros(seen.shape + field.shape[1:])
        image[seen] = field
        return image[tuple(indices)]

    fields = gaussian_filter(padded(blends), (.84, .84, 0))
    first, second = np.moveaxis(np.argsort(fields, axis=2)[:, :, [-1, -2]], -1, 0)
    u, v = np.indices(seen.shape)
    mix = fields[u, v, second] / (fields[u, v, first] + fields[u, v, second])
    # U points right and V points down. Bake only the high-resolution
    # normal residual so the vertex normals can still turn with the mesh.
    tangent = unit(np.cross([0, 1, 0], n))*sign
    bitangent = np.cross(tangent, n)*sign
    residual = .58*np.stack(((high*tangent).sum(1), (high*bitangent).sum(1)), axis=1)
    residual[tip] = 0
    detail = gaussian_filter(padded(residual), (.85, .85, 0))
    base = np.array([144, 150, 119, 166, 145, 151, 126, 78, 101, 109, 119])[slot]
    surface = gaussian_filter(padded((.95*base+.18*rough).clip(70, 206)), 1.3)
    return np.stack((INKS[first], INKS[second], np.rint(mix*255),
                     np.rint(128+127*detail[:, :, 0]), np.rint(128+127*detail[:, :, 1]),
                     np.rint(surface)), axis=-1).astype(np.uint8)


def write(target, points, faces, shading, maps):
    if not np.all(np.isfinite(points)) or not np.allclose(np.linalg.norm(shading, axis=1), 1):
        raise ValueError("Invalid reduced geometry")
    lines = ["/* G657. Generated by tools/csb_models/import_tripo_viper.py.",
             f" * Private Tripo GLB SHA-256 {SOURCE}. */",
             "static const float viper_demon_points[][6] = {"]
    for point, normal in zip(points, shading):
        lines.append("    {" + ",".join(f"{a:.8f}f" for a in (*point, *normal)) + "},")
    lines += ["};", "static const unsigned short viper_demon_faces[][4] = {"]
    for face, direction in zip(faces, normals(points, faces)):
        lines.append("    {%d,%d,%d,%d}," % (*face, int(direction[2] < 0)))
    lines += ["};", "static const unsigned char viper_map[261*384][6] = {"]
    for block in maps.reshape(-1, 8, 6):
        lines.append("    " + "".join("{%d,%d,%d,%d,%d,%d}," % tuple(t) for t in block))
    target.write_text("\n".join(lines + ["};", ""]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--work-dir", type=Path, required=True)
    args = parser.parse_args()
    args.work_dir.mkdir(exist_ok=True, parents=True)
    sculpt = read_glb(args.input)
    add_tip(*body(*sculpt[:2]), args.work_dir)
    points, faces = reduce_mesh(args.work_dir)
    coords = (points-points.min(0))*SPAN/np.ptp(points, axis=0)
    pixels = coords*[1, -1, 1] + [0, 87, -30]
    world = (pixels-[32, 87, 0])*[1, -1, 1]*.9/82
    shading = surface_normals(world, faces)
    tree = cKDTree(sculpt[0])
    maps = [bake(sculpt, tree, sign, pixels, points, faces, shading) for sign in [1, -1]]
    write(args.output, world, faces, shading, np.concatenate(maps, axis=1))
    print("G657:", len(points), "vertices,", len(faces), "triangles")


if __name__ == "__main__":
    main()
