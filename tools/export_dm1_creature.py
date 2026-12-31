"""Joint and animate a prepared creature, then write its body file and maps.

export_dm1_creature.py CREATURE PREPARED_DIR SKIN_DIR
PREPARED_DIR comes from prepare_dm1_creature.py. The rigs are in dm1_creature_rigs.py and the
file layout in include/dm1_modern_creature_sculpt.h."""

import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image

from dm1_creature_maps import save_maps
from dm1_creature_rigs import RIGS
from dm1_joints import Sculpt, normals

WALK, STRIKE = 24, 12


def frames(rig, poses, scale, planted, offset):
    """3x4 matrices from the resting mesh to each pose, standing on y=0."""
    out = []
    for pose in poses:
        _, centre, turn = rig.solve(pose)
        move = centre - np.einsum("jkl,jl->jk", turn, rig.head)
        points = np.einsum("ij,ijk->ik", rig.W, np.einsum("jkl,il->ijk", turn, rig.P) + move[None])
        floor = points[:, 1].min() if planted else 0
        m = np.concatenate([turn, (move - [0, floor, 0] + offset)[..., None]], 2) * scale
        out.append(m)
    return np.array(out, "<f4")


def corners(points, normal, faces, uv, joint, weight):
    """Split vertices only where the map layout does."""
    key = np.concatenate([faces.reshape(-1, 1), np.round(uv * 16384)], 1).astype(int)
    _, first, index = np.unique(key, axis=0, return_index=True, return_inverse=True)
    own = faces.ravel()[first]
    vertex = np.zeros(
        len(own), [("p", "<f4", 3), ("n", "<f4", 3), ("uv", "<f4", 2), ("j", "u1", 4), ("w", "u1", 4)]
    )
    vertex["p"], vertex["n"], vertex["uv"] = points[own], normal[own], uv[first]
    vertex["j"], vertex["w"] = joint[own], weight[own]
    return vertex, index.ravel().astype("<u2")


def main():
    creature, source, skins = int(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
    spec = RIGS[creature]
    z = np.load(source / "body.npz")
    if spec["sha256"] and spec["sha256"] != str(z["sha256"]):
        raise SystemExit("not the reviewed sculpt")
    points, faces, uv = z["p"], z["f"], z["uv"]
    rig = Sculpt(spec, points, faces, len(points), None)
    order = np.argsort(-rig.W, 1)[:, :4]
    share = np.take_along_axis(rig.W, order, 1)
    spare = [(0, 0), (0, 4 - order.shape[1])]
    order, share = np.pad(order, spare), np.pad(share, spare)
    weight = np.floor(share * 255).astype(int)
    weight[:, 0] += 255 - weight.sum(1)
    order[weight == 0] = 0
    # Thin surfaces come last, so that the renderer can blend them over the rest.
    thin, opacity = spec.get("thin", ((), 1.0))
    if thin:
        part = np.isin(rig.W.argmax(1), [rig.names.index(n) for n in (rig.names if thin == "all" else thin)])[faces].all(1)
        ordered = np.argsort(part, kind="stable")
        faces, uv = faces[ordered], uv.reshape(-1, 3, 2)[ordered].reshape(-1, 2)
    # hem, then the swell of a liquid: amplitude, waves per unit of height and beats per loop.
    hem, swell = spec.get("hem", 0.0), spec.get("swell", (0.0, 0.0, 0))
    form = 3 if hem or swell[0] else 2 if thin else 1
    beats = spec.get("frames", WALK)
    walk = [spec["walk"](i / beats) for i in range(beats)]
    strike = [spec["strike"](i / (STRIKE - 1)) for i in range(STRIKE)]
    m = frames(rig, walk + strike, spec.get("scale", 1.0), spec.get("planted", True), spec.get("offset", (0, 0, 0)))
    if spec.get("unit"):
        still = np.einsum("kl,il->ik", m[0, 0, :, :3], points) + m[0, 0, :, 3]
        low, high = still.min(0), still.max(0)
        m[..., 3] -= [(low[0] + high[0]) / 2, 0, (low[2] + high[2]) / 2]
        m /= high[0] - low[0]
    # A stouter or flatter body: the same poses in a room stretched about the origin.
    stretch = np.asarray(spec.get("stretch", (1, 1, 1)), float)
    points = points * stretch
    m[..., :3] *= stretch[:, None] / stretch
    m[..., 3] *= stretch
    vertex, index = corners(points, normals(points, faces), faces, uv, order, weight)
    head = struct.pack(
        "<4s6I2f", b"DMSC", form, len(vertex), len(index), len(rig.names), beats, STRIKE, spec["span"],
        spec.get("frame", 0)
    )
    if form > 1:
        head += struct.pack("<If", 3 * int((~part).sum() if thin else len(faces)), opacity)
    if form > 2:
        head += struct.pack("<3fI", hem, *swell)
    body = head + vertex.tobytes() + index.tobytes() + m.tobytes()
    (skins / f"{creature:02d}_body.mesh").write_bytes(body)
    print(spec["name"], len(vertex), "vertices", len(index) // 3, "triangles", len(body), "bytes")
    read = lambda n: np.asarray(Image.open(source / (n + ".png")).convert("RGB")).astype(np.float32) / 255
    colour, surface, slope = read("colour"), read("surface"), read("normal") * 2 - 1
    side = colour.shape[0]
    cover = np.asarray(Image.open(source / "ao.png").convert("L").resize((side, side), Image.BILINEAR)) / 255
    cover = cover ** spec.get("shade", 1.0)
    colour = np.clip(spec["grade"](colour), 0, 1) if "grade" in spec else colour
    rough = np.clip(np.interp(surface[..., 1], [0, 1], spec.get("rough", (0.05, 1))), 0.05, 1)
    glow = spec["glow"](colour) if "glow" in spec else np.zeros_like(cover)
    slope[slope[..., 2] < 0.12] = [0, 0, 1]
    slope /= np.linalg.norm(slope, axis=-1, keepdims=True)
    slope[..., :2] *= spec.get("relief", 1.0)
    byte = lambda *a: (np.clip(np.dstack(a), 0, 1) * 255 + 0.5).astype(np.uint8)
    detail = byte(slope[..., 0] * 0.5 + 0.5, 0.5 - slope[..., 1] * 0.5, cover, glow)
    print("  map bytes", save_maps(skins, creature, byte(colour, rough), detail))


if __name__ == "__main__":
    main()
