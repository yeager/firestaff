#!/usr/bin/env python3
"""Build the native DM1 mesh tables from Bob Pipe scenes using Bob 1.3.1."""
import argparse
import json
import re
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SCENES = ROOT / "assets-v2/creatures/modern3d/bob"
OUTPUT = ROOT / "src/engine/dm1_modern_creature_bob.inc"
MATERIALS = ("body", "accent", "dark", "light")
SCALE = 8192  # 13 fractional bits at authoring scale


def simplify_parts(points, tris, budget):
    """Allocate triangles by surface area so tiny ornaments cannot starve the torso."""
    import fast_simplification
    import numpy as np

    pts, remap = np.unique(points, axis=0, return_inverse=True)
    faces = remap[tris].astype(np.int32)
    a, b, c = pts[faces].transpose(1, 0, 2)
    areas = np.linalg.norm(np.cross(b - a, c - a), axis=1)
    faces = faces[areas > 1e-12]
    areas = areas[areas > 1e-12]
    labels = np.arange(len(pts))
    while True:
        old = labels.copy()
        lowest = labels[faces].min(axis=1)
        for side in faces.T:
            np.minimum.at(labels, side, lowest)
        labels = labels[labels]
        if np.array_equal(old, labels):
            break
    groups = labels[faces[:, 0]]
    keys, counts = np.unique(groups, return_counts=True)
    weights = np.bincount(groups, weights=areas)[keys] ** 0.72
    order = np.argsort(-weights, kind="stable")[:max(1, budget // 20)]
    weights = weights[order]
    limits = np.minimum(counts[order], np.round(
        (budget - 10 * len(order)) * weights / weights.sum() + 10).astype(int))
    vertices, triangles, offset = [], [], 0
    for key, limit in zip(keys[order], limits):
        ids, local = np.unique(faces[groups == key].ravel(), return_inverse=True)
        xyz = pts[ids]
        indices = local.reshape(-1, 3).astype(np.int32)
        if len(indices) > limit:
            xyz, indices = fast_simplification.simplify(xyz, indices, target_count=int(limit), agg=7.0)
        if len(indices) > max(20, limit * 1.15):
            # Thin ornaments and open boundaries can block edge collapse.
            # Coalesce neighbouring vertices while keeping the original scale.
            span = np.maximum(np.ptp(xyz, axis=0), 1e-8)
            for cells in (24, 16, 12, 8, 6, 5, 4, 3, 2, 1):
                grid = np.round((xyz - xyz.min(axis=0)) * cells / span)
                _, keep, inverse = np.unique(grid, axis=0, return_index=True,
                                              return_inverse=True)
                reduced = inverse[indices]
                reduced = reduced[np.all(np.diff(np.sort(reduced, axis=1), axis=1), axis=1)]
                if len(reduced) <= max(limit, 16) and len(reduced) >= 4:
                    xyz, indices = xyz[keep], reduced
                    break
        vertices.append(xyz)
        triangles.append(indices + offset)
        offset += len(xyz)
    return np.concatenate(vertices), np.concatenate(triangles)


def study_lods(path, directory):
    """Bob resolves all GLB node transforms before native LOD reduction.

    The first matching #lod rule owns the part. Keep material seams and
    separately posed groups independent during quadric edge collapse.
    """
    import fast_simplification
    import numpy as np

    if fast_simplification.__version__ != "0.2.0":
        raise ValueError("Install fast-simplification==0.2.0 for the study LODs")
    name = path.stem[3:]
    glb = SCENES.parent / (name + "-blender") / (name + ".glb")
    source = path.read_text().splitlines()

    def selected(directive):
        return {key for line in source if line.startswith(directive + " ")
                for key in line.split()[1:]}

    snap = selected("#snap")
    deduplicate = selected("#deduplicate")
    rules = [line.split(maxsplit=3)[1:] for line in source
             if line.startswith("#lod ")]
    groups = {key: ([], []) for key, _, _ in rules}
    unknown = (snap | deduplicate) - groups.keys()
    if unknown:
        raise ValueError(f"{name}: unknown LOD group {sorted(unknown)}")
    with tempfile.TemporaryDirectory(dir=directory) as work:
        script = Path(work) / "study.pipe"
        obj = script.with_suffix(".obj")
        script.write_text(f'load("{glb}",parts=true)\n')
        subprocess.run(["bob", "eval", "-q", "--strict", "--scene", "--out", obj,
                        script], check=True)
        offset = 0
        with obj.open() as stream:
            for line in stream:
                if line.startswith("o "):
                    part = line[2:].strip()
                    key = next(k for k, _, regex in rules if re.search(regex, part, re.I))
                    vertices, faces = groups[key]
                    base = offset + 1 - len(vertices)
                elif line.startswith("v "):
                    vertices.append(line[2:])
                    offset += 1
                elif line.startswith("f "):
                    a, b, c = map(int, line[2:].split())
                    faces.append((a - base, b - base, c - base))
    for key, budget, _ in rules:
        if key == "omit":
            continue
        vertices, faces = groups[key]
        if not faces:
            raise ValueError(f"{name}: no GLB parts for {key}")
        points = np.fromstring(" ".join(vertices), dtype=float, sep=" ").reshape(-1, 3)
        tris = np.asarray(faces, dtype=np.int32)
        if tris.min() < 0 or tris.max() >= len(points):
            raise ValueError(f"{name}: invalid GLB part index")
        if key in snap:
            # Weld subpixel seams before reduction so tiny edges
            # do not consume the triangle budget.
            points = np.rint(points * SCALE) / SCALE
        points, tris = simplify_parts(points, tris, int(budget))
        # Retain only triangles which survive the native fixed-point export.
        a, b, c = np.round(points[tris] * SCALE).transpose(1, 0, 2)
        tris = tris[np.any(np.cross(b - a, c - a), axis=1)]
        if "#closed" in source or key in deduplicate:
            # Edge collapse can leave a zero-volume fin consisting of the
            # same triangle twice with opposite winding. Remove the pair
            # before remapping vertices. #closed also checks the volume.
            _, inverse, counts = np.unique(np.sort(tris, axis=1), axis=0,
                                           return_inverse=True, return_counts=True)
            inverse = inverse.ravel()
            for group in np.flatnonzero(counts > 1):
                pair = tris[inverse == group]
                if len(pair) != 2 or not any(np.array_equal(pair[0], np.roll(pair[1, ::-1], j))
                                             for j in range(3)):
                    raise ValueError(f"{name}: ambiguous duplicate face in {key}")
            tris = tris[counts[inverse] == 1]
        keep, indices = np.unique(tris.ravel(), return_inverse=True)
        with (directory / f"{path.stem}-{key}.obj").open("w") as stream:
            np.savetxt(stream, points[keep], fmt="v %.8f %.8f %.8f")
            np.savetxt(stream, indices.reshape(-1, 3) + 1, fmt="f %d %d %d")


def dragon_rig(path):
    """Use one parent-first joint list for Bob previews and runtime skinning."""
    joints, bindings = {}, {}
    for line in path.read_text().splitlines():
        if line.startswith("#pitch "):
            _, name, parent, *values = line.split()
            if name in joints or (parent != "root" and parent not in joints):
                raise ValueError(f"{path}: invalid parent or duplicate joint {name}")
            y, z, sy, sz, angle, strike = map(float, values)
            joints[name] = parent, y, z, sy, sz, angle, strike
        elif line.startswith("#bind "):
            _, name, *parts = line.split()
            for part in parts:
                if part in bindings or name not in joints:
                    raise ValueError(f"{path}: invalid binding for {part}")
                bindings[part] = name
    if list(joints) != ["neck", "mandible"] or joints["mandible"][0] != "neck":
        raise ValueError(f"{path}: expected a neck and its mandible")
    return joints, bindings


def assemble(path, directory):
    if "#lod " in path.read_text():
        study_lods(path, directory)
    if path.name in ("14-vexirk.pipe", "25-lord-order.pipe", "26-grey-lord.pipe"):
        parts = ("face", "hand", "curl") if path.name == "14-vexirk.pipe" else ("face", "hand")
        for part in parts:
            obj = path.with_name(f"14-vexirk-{part}.obj")
            (directory / obj.name).write_bytes(obj.read_bytes())
    lines = [(SCENES / "common.pipe").read_text()]
    joints, bindings = dragon_rig(path) if path.name.startswith("24-") else ({}, {})
    for line in path.read_text().splitlines():
        if line.startswith("#include "):
            name = line.split()[1]
            if name not in ("biped", "torso"):
                raise ValueError(f"{path}: unknown Pipe fragment {name}")
            line = (SCENES / (name + ".pipe")).read_text()
        line = line.replace('load("@', 'load("' + path.stem + '-')
        # Each bound part is a complete Pipe expression on one line.
        joint = bindings.get(line.partition(" = ")[0])
        while joint and joint != "root":
            parent, y, z, sy, sz, angle, strike = joints[joint]
            weight = "breath" if joint == "neck" else "breath**2"
            line += (f" | rot(({angle}*(1-hit)+{strike}*hit)*{weight},0,0,"
                     f"origin=(0,{y}*(1-hit)+{sy}*hit,{z}*(1-hit)+{sz}*hit))")
            joint = parent
        lines.append(line)
    return "\n".join(lines) + "\n"


def read_obj(path):
    """Bob writes scene objects sequentially, with one-based global indices."""
    parts, offset = {}, 0
    for line in path.read_text().splitlines():
        kind, *data = line.split()
        if kind == "o":
            name, = data
            if name in parts:
                raise ValueError(f"{name}: duplicate part")
            positions, triangles = [], []
            parts[name] = positions, triangles
            base = offset + 1
        elif kind == "v":
            x, y, z = map(float, data)
            point = tuple(round(v * SCALE) for v in (x, z, -y))
            if max(map(abs, point)) > 32767:
                raise ValueError(f"{name}: coordinate overflow")
            positions.append(point)
            offset += 1
        elif kind == "f":
            # Current scenes use convex caps, quads and triangles.
            face = [int(i) - base for i in data]
            if len(face) < 3 or min(face) < 0 or max(face) >= len(positions):
                raise ValueError(f"{name}: invalid face")
            for j in range(1, len(face) - 1):
                triangles.extend((face[0], face[j], face[j + 1]))
        elif kind != "#":
            raise ValueError(f"Unexpected OBJ record {line}")
    return parts


def evaluate(script, gait, hit=0):
    obj = script.with_suffix(".obj")
    output = subprocess.check_output([
        "bob", "eval", "--strict", "--scene", "--json", "--set", f"s={gait};hit={hit}",
        "--out", obj.name, script.name], text=True, cwd=script.parent)
    result = json.loads(output)
    if any("almost touch" not in msg for msg in result.get("warnings", [])):
        raise ValueError(f"{script}: {result['warnings']}")
    imported = {line.split()[1] for line in script.read_text().splitlines()
                if line.startswith("#lod ")}
    closed = "#closed" in script.read_text().splitlines()
    for name, info in result["parts"].items():
        if name in imported and not closed:
            continue
        if not info["watertight"] or info["volume"] <= 0:
            raise ValueError(f"{script}: {name} has no closed volume")
    parts = read_obj(obj)
    if parts.keys() != result["parts"].keys():
        raise ValueError(f"{script}: incomplete scene export")
    return parts


def rows(name, records, width=5):
    lines = [f"static const {name}[] = {{"]
    for i in range(0, len(records), width):
        lines.append(" " + "".join("{" + ",".join(map(str, row)) + "},"
                                   for row in records[i:i + width]))
    return lines + ["};"]


def strike_pose(script):
    """Bob applies a final whole-body lunge about the lowest contact point."""
    source = script.read_text().splitlines()
    operation, = (line.split(maxsplit=1)[1] for line in source if line.startswith("#strike "))
    parts = evaluate(script, 0, 1)
    script.with_suffix(".obj").replace(script.with_suffix(".contact.obj"))
    pose = script.with_suffix(".strike.pipe")
    obj = pose.with_suffix(".obj")
    pose.write_text(f'contact = load("{script.stem}.contact.obj")\npose = contact | {operation}\n')
    subprocess.run(["bob", "eval", "-q", "--strict", "--scene", "--out", obj.name,
                    pose.name], cwd=script.parent, check=True)
    # Bob welds shared points on OBJ import. Match positions by their
    # contact coordinates and keep the original per-part vertex indices.
    exported = read_obj(obj)
    before, after = exported["contact"][0], exported["pose"][0]
    if len(before) != len(after) or any(a[:2] != b[:2] for a, b in zip(before, after)):
        raise ValueError(f"{script}: forward shear changed point order")
    moved = dict(zip(before, after))
    result = {name: ([moved[p] for p in vertices], indices)
              for name, (vertices, indices) in parts.items()}
    return result


def dragon_scales():
    """Tile the Dragon study's jittered Voronoi shell across the native hide."""
    import numpy as np

    # Six cells per axis. Compare periodic distances so that borders wrap.
    rng = np.random.default_rng(24)
    cells = np.indices((6, 6)).reshape(2, -1).T
    centers = cells + 0.5 + rng.uniform(-0.3695, 0.3695, cells.shape)
    pixels = (np.indices((64, 64)).reshape(2, -1).T + 0.5) * (6 / 64)
    delta = np.abs(pixels[:, None, :] - centers)
    distance = np.linalg.norm(np.minimum(delta, 6 - delta), axis=2)
    nearest = np.argmin(distance, axis=1)
    first, second = np.partition(distance, 1, axis=1)[:, :2].T
    # Approximate distance to the joint. Fade the narrow seam into a
    # slightly brighter, smoother center with restrained cell variation.
    t = np.clip((0.5 * (second - first) - 0.008) / 0.086, 0, 1)
    height = 44 * t * t * (3 - 2 * t) + rng.uniform(-5, 5, len(cells))[nearest]
    return np.rint(height - height.mean() + 128).astype(np.uint8).tolist()


def vexirk_visibility(pose):
    """Approximate short-range ambient visibility from oriented triangle patches."""
    import numpy as np

    points, faces = [], []
    for name, (vertices, indices) in pose.items():
        # Keep the two eyes in vertex order. The spell has no physical
        # surface and cannot cast a shadow from inside the resting robe.
        if name == "light_cast":
            break
        if not name.startswith("light_"):
            faces.append(np.array(indices).reshape(-1, 3) + len(points))
        points.extend(vertices)
    xyz = np.asarray(points, dtype=np.float64) / SCALE
    faces = np.vstack(faces)
    if len(xyz) != 3863:
        raise ValueError("Check Vexirk vertex ranges after changing the Bob scene")
    return patch_visibility(xyz, faces)


def patch_visibility(xyz, faces):
    """Integrate nearby opaque triangle patches at each surface vertex."""
    import numpy as np

    a, b, c = xyz[faces].transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    area = np.linalg.norm(cross, axis=1)*0.5
    normal = np.zeros_like(xyz)
    for corners in faces.T:
        np.add.at(normal, corners, cross)
    normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-12)

    # Integrate the projected solid angle of nearby faces. Subdivide
    # the work into small batches and cap each patch at a hemisphere.
    centres = (a+b+c)/3
    visibility = []
    for start in range(0, len(xyz), 32):
        delta = centres - xyz[start:start+32, None, :]
        r2 = np.einsum("ijk,ijk->ij", delta, delta)
        i, j = np.nonzero((r2 > 1e-8) & (r2 < 0.25**2))
        d = delta[i, j]
        receive = np.maximum(0, np.einsum("ij,ij->i", d, normal[start+i]))
        emit = np.maximum(0, -0.5*np.einsum("ij,ij->i", d, cross[j]))
        dist = r2[i, j]
        weight = receive*emit / (dist*(np.pi*dist+area[j]))
        shadow = np.bincount(i, weight*(1-dist/0.25**2)**2, minlength=len(delta))
        visibility.extend(np.rint(255*np.exp(-1.6*shadow)).astype(int))
    return visibility


def vexirk_eye_light(pose):
    """Project the luminous front of each G630 eye onto the fitted face."""
    import numpy as np

    eyes, eye_indices = pose["light_eyes"]
    skin, skin_indices = pose["dark_face"]
    if len(eyes) != 84 or len(skin) != 1092 or list(pose)[:2] != ["light_eyes", "dark_face"]:
        raise ValueError("Check Vexirk eye and face ranges after editing the Bob scene")
    face = np.asarray(skin, dtype=np.float64) / SCALE
    triangles = np.asarray(skin_indices).reshape(-1, 3)
    a, b, c = face[triangles].transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    normal = np.zeros_like(face)
    for corners in triangles.T:
        np.add.at(normal, corners, cross)
    normal /= np.maximum(np.linalg.norm(normal, axis=1, keepdims=True), 1e-12)

    # Integrate the projected solid angle of the eye triangles. Weight
    # their forward-facing area to favour the white core over the dim rim.
    xyz = np.asarray(eyes, dtype=np.float64) / SCALE
    a, b, c = xyz[np.asarray(eye_indices).reshape(-1, 3)].transpose(1, 0, 2)
    patch = 0.5*np.cross(b-a, c-a)
    area = np.linalg.norm(patch, axis=1)
    if np.any(area == 0):
        raise ValueError("Degenerate Vexirk eye triangle after quantization")
    delta = (a+b+c)/3 - face[:, None, :]
    distance2 = np.maximum(1e-10, np.sum(delta*delta, axis=2))
    # Wrap the cosine slightly at grazing angles to approximate light
    # scattered through the thin lids, including along their edge.
    incident = np.einsum("ijk,ik->ij", delta, normal)
    receive = np.maximum(0, (incident+0.25*np.sqrt(distance2))/1.25)
    emit = np.maximum(0, -np.einsum("ijk,jk->ij", delta, patch))
    weight = receive*emit / (distance2*(np.pi*distance2+area))
    # Limit the reach of the flash to roughly one eye width.
    weight *= np.maximum(0, 1-distance2/0.1**2)**2
    light = weight @ (np.maximum(0, patch[:, 2])/area)
    return np.rint(255*np.minimum(1, light)).astype(int).tolist()


def vexirk_arc_light(pose):
    """Irradiance from the two G630 ribbons on the raised wool folds."""
    import numpy as np

    # Keep the outer blue arc separate from the inner trail because the
    # latter's hue depends on the projected PC34 cutout. Ignore the sparks.
    receivers, count = [], 0
    for name, (vertices, indices) in pose.items():
        if name == "light_cast":
            break
        if name.startswith("body_"):
            xyz = np.asarray(vertices, dtype=float)/SCALE
            triangles = np.asarray(indices).reshape(-1, 3)
            a, b, c = xyz[triangles].transpose(1, 0, 2)
            normals = np.zeros_like(xyz)
            cross = np.cross(b-a, c-a)
            for corner in triangles.T:
                np.add.at(normals, corner, cross)
            normals /= np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-12)
            receivers.append((count, xyz, normals))
        count += len(vertices)
    if count != 3863:
        raise ValueError("Check Vexirk arc receivers after changing the Bob scene")

    result = []
    for name in ("light_cast", "light_trail"):
        vertices, indices = pose[name]
        xyz = np.asarray(vertices, dtype=float)/SCALE
        a, b, c = xyz[np.asarray(indices).reshape(-1, 3)].transpose(1, 0, 2)
        patch = 0.5*np.cross(b-a, c-a)
        area = np.linalg.norm(patch, axis=1)
        centres = (a+b+c)/3
        light = np.zeros(count)
        for start, surface, normals in receivers:
            delta = centres - surface[:, None, :]
            r2 = np.maximum(1e-9, np.einsum("ijk,ijk->ij", delta, delta))
            incident = np.einsum("ijk,ik->ij", delta, normals)
            receive = np.maximum(0, incident+0.15*np.sqrt(r2))
            emit = np.maximum(0, -np.einsum("ijk,jk->ij", delta, patch))
            weight = receive*emit/(r2*(np.pi*r2+area))
            light[start:start+len(surface)] = np.sum(weight*np.maximum(0, 1-r2/1.1**2)**2, axis=1)
        result.append(np.rint(255*np.minimum(1, 18*light)).astype(int))
    return result


def bake(directory):
    sources = sorted(SCENES.glob("[0-9][0-9]-*.pipe"))
    if [int(p.name[:2]) for p in sources] != list(range(27)):
        raise ValueError("Expected one scene for each PC34 ID 00..26")
    points, elements, parts, models = [], [], [], []
    motions, topology = {}, {}
    for path in sources:
        script = directory / path.name
        script.write_text(assemble(path, directory))
        strike = strike_pose(script)
        low, high, rest = (evaluate(script, s) for s in (-1, 1, 0))
        if not rest or rest.keys() != low.keys() or rest.keys() != high.keys() or rest.keys() != strike.keys():
            raise ValueError(f"{path}: mismatched gait parts")
        if path.name.startswith("14-"):
            if list(rest)[0] != "light_eyes" or len(rest["light_eyes"][0]) != 84:
                raise ValueError(f"{path}: check the Vexirk eye focus range")
            visibility = [vexirk_visibility(pose) for pose in (rest, strike)]
            eye_light = vexirk_eye_light(strike)
            arc_light = vexirk_arc_light(strike)
        eye_ranges = {16: (544, 628), 22: (1104, 1188), 23: (2698, 2782),
                      25: (1435, 1519), 26: (1778, 1862)}
        creature = int(path.name[:2])
        if creature in eye_ranges:
            offset = 0
            for name, (vertices, _) in rest.items():
                if name == "light_eyes" and (offset, offset + len(vertices)) != eye_ranges[creature]:
                    raise ValueError(f"{path}: check the eye focus range")
                offset += len(vertices)
            if "light_eyes" not in rest:
                raise ValueError(f"{path}: missing eye focus part")
        if path.name.startswith(("09-", "12-", "13-", "16-", "18-", "24-", "25-", "26-")):
            # dm1_creature_vertex_material uses these boundaries for
            # scales, leg streaks, exposed skin, lips and embroidered borders.
            ranges = {}
            offset = 0
            for name, (vertices, _) in rest.items():
                ranges[name] = offset, offset + len(vertices)
                offset += len(vertices)
            if path.name.startswith("09-"):
                expected = {"body_rock": (0, 773), "body_left_thigh": (952, 1045),
                            "body_left_foot": (1417, 1520), "body_head": (1625, 1818),
                            "light_eye": (1902, 1986), "body_left_arm": (2375, 2540),
                            "accent_club": (2827, 3100)}
            elif path.name.startswith("12-"):
                expected = {"dark_orbit": (145, 229), "dark_nose": (229, 277),
                            "body_rib_a": (1097, 1153), "body_condyle_l": (1825, 1911),
                            "body_condyle_r": (1911, 1997), "accent_blade": (3189, 3238),
                            "light_board": (3470, 3590)}
            elif path.name.startswith("13-"):
                expected = {"body_serpent": (0, 1040), "dark_fork": (1082, 1127),
                            "light_tooth": (1307, 1339), "dark_throat": (2057, 2099),
                            "dark_floor": (2141, 2183), "accent_wing_l": (2183, 2243),
                            "accent_wing_r": (2243, 2303), "accent_vane_la": (2383, 2407),
                            "accent_fin": (2623, 2674), "light_cusps": (2674, 2722),
                            "accent_coverts": (2782, 3258)}
            elif path.name.startswith("16-"):
                expected = {"dark_mouth": (0, 42), "body_head": (42, 544),
                            "body_leg_l": (1490, 1798), "body_leg_r": (1798, 2106),
                            "accent_club": (3403, 3481)}
            elif path.name.startswith("18-"):
                expected = {"body_waist": (436, 577), "body_helm": (577, 855),
                            "accent_blade_l": (2636, 2709), "accent_blade_r": (2709, 2782),
                            "dark_hilt_l": (2908, 2968), "dark_hilt_r": (2968, 3028),
                            "body_thigh_l": (3028, 3196), "body_foot_r": (3819, 3935)}
            elif path.name.startswith("24-"):
                joints, bindings = dragon_rig(path)
                if not bindings.keys() <= rest.keys():
                    raise ValueError(f"{path}: joint refers to a missing part")
                joint_ids = {"root": 0, "neck": 1, "mandible": 2}
                dragon_parts = [joint_ids[bindings.get(name, "root")] for name in rest]
                # Y-up conversion and the #strike translation applied by strike_pose.
                if "#strike move(0,-0.018,0)" not in path.read_text():
                    raise ValueError(f"{path}: check the strike joint offsets")
                dragon_joints = [(joint_ids[parent], z, -y, sz, round(0.018-sy, 6), a, b)
                                 for parent, y, z, sy, sz, a, b in joints.values()]
                expected = {"dark_tongue": (0, 90), "body_gorget": (342, 477),
                            "body_brow": (1528, 1727), "body_snout": (1727, 1901),
                            "body_shield_left": (3020, 3126), "body_shield_right": (3126, 3232),
                            "body_plates_left": (3232, 3323), "body_plates_right": (3323, 3414),
                            "body_tail": (3762, 4038)}
            elif path.name.startswith("25-"):
                expected = {"dark_face": (0, 1092), "dark_hand": (1092, 1435),
                            "dark_brows": (1519, 1567), "dark_lips": (1567, 1609),
                            "dark_throat": (1609, 1643), "dark_lining": (1643, 1715),
                            "dark_boots": (1715, 1831), "accent_wings": (1831, 1931),
                            "accent_gold": (1931, 2123), "accent_clasps": (2123, 2207)}
            else:
                expected = {"dark_face": (0, 1092), "dark_hands": (1092, 1778),
                            "dark_lips": (2323, 2365), "accent_edge": (3205, 3397),
                            "accent_border": (3397, 3541), "accent_lapel": (3541, 3613),
                            "accent_neck": (3613, 3653)}
            if any(ranges.get(part) != span for part, span in expected.items()):
                raise ValueError(f"{path}: check the material ranges after editing the Bob scene")
        first, start = len(points), len(parts)
        count = 0
        for name, (vertices, indices) in rest.items():
            material = MATERIALS.index(name.split("_")[0])
            if not vertices or not indices:
                raise ValueError(f"{path}: empty {name}")
            for sample in (low, high, strike):
                xyz, faces = sample[name]
                if faces != indices or len(xyz) != len(vertices):
                    raise ValueError(f"{path}: {name} changes topology")
            key = tuple(indices)
            if key not in topology:
                topology[key] = len(elements)
                elements.extend(indices)
            parts.append((material, len(vertices), topology[key], len(indices)))
            count += len(indices)
            for i, point in enumerate(vertices):
                delta = tuple(sample[name][0][i][k] - point[k]
                              for sample in (low, high, strike) for k in range(3))
                if max(map(abs, delta)) > 32767:
                    raise ValueError(f"{path}: {name} motion overflow")
                points.append((*point, motions.setdefault(delta, len(motions))))
        size = len(points) - first
        if size > 4096 or count > (24000 if path.name.startswith(("09-", "12-", "13-", "14-", "16-", "18-", "24-", "25-", "26-")) else 16384):
            raise ValueError(f"{path}: mesh exceeds native capacity ({size}, {count//3})")
        models.append((first, start, len(parts) - start))
        print(f"{path.stem}: {size} vertices, {count // 3} triangles")
    # The aggregate point and index arrays now use 32-bit base offsets.
    # Per-model triangle indices, part and motion indices remain 16-bit.
    if max(len(points), len(elements)) > 0xffffffff or max(len(parts), len(motions)) > 65535:
        raise ValueError("Native table index overflow")
    lines = ["/* Generated by tools/bake_dm1_bob_creatures.py using Bob 1.3.1. */",
             f"#define BOB_SCALE {SCALE}.0f"]
    lines += rows("BobModel bobModels", models)
    lines += rows("BobPart bobParts", parts)
    lines += ["static const uint16_t bobElements[] = {"]
    for i in range(0, len(elements), 30):
        lines.append(" " + ",".join(map(str, elements[i:i + 30])) + ",")
    lines += ["};"]
    lines += rows("BobPoint bobPoints", points)
    lines += rows("BobMotion bobMotions", list(motions), 4)
    lines += rows("BobPitch dragonJoints", dragon_joints, 1)
    lines += ["static const uint8_t dragonBones[] = {" + ",".join(map(str, dragon_parts)) + "};"]
    scales = dragon_scales()
    lines += ["const uint8_t dm1_modern_dragon_scales[] = {"]
    for i in range(0, len(scales), 32):
        lines.append(" " + ",".join(map(str, scales[i:i + 32])) + ",")
    lines += ["};"]
    lines += ["const uint8_t dm1_modern_vexirk_eye_light[1092] = {"]
    for i in range(0, len(eye_light), 32):
        lines.append(" " + ",".join(map(str, eye_light[i:i + 32])) + ",")
    lines += ["};"]
    for name, fields in (("visibility", visibility), ("arc_light", arc_light)):
        lines += [f"const uint8_t dm1_modern_vexirk_{name}[2][3863] = {{"]
        for field in fields:
            lines.append(" {")
            for i in range(0, len(field), 32):
                lines.append("  " + ",".join(map(str, field[i:i + 32])) + ",")
            lines.append(" },")
        lines += ["};"]
    return "\n".join(lines) + "\n"


def color_scene(script, creature):
    """Apply the native palette to standalone studio exports."""
    source = (ROOT / "src/engine/dm1_modern_creature_mesh.c").read_text()
    table = source.split("colors[27][6]={", 1)[1].split("};", 1)[0]
    rows = re.findall(r"\{([0-9,]+)\}", table)
    swatch = bytes(map(int, rows[creature].split(",")))
    light = {8: "f42750", 9: "f5f5f5", 12: "893a14", 15: "f0ecdd", 19: "239fe2", 24: "ffe63c"}.get(creature, "f3b14f")
    palette = dict(body=swatch[:3].hex(), accent=swatch[3:].hex(),
                   dark="2589ca" if creature == 2 else "2c221d", light=light)
    if creature == 0:
        palette["light"] = "e6e2d3"
    if creature == 6:
        palette.update(dark="0d741f", light="ffd634")
    if creature == 12:
        palette.update(socket="000000")
    if creature == 13:
        palette.update(dark="101609", light="ffdb24", red="fa1714", ivory="fff9ef", blue="1233ff")
    if creature == 14:
        palette.update(dark="100a0d", light="193bff", face="714539", palm="895b3e", sclera="919abd")
    if creature == 15:
        palette["dark"] = "350713"
    if creature == 16:
        palette.update(dark="100a0d", light="f5f8ff", red="ea0a0d", foot="309356")
    if creature == 17:
        palette.update(dark="1b1816", light="e6f0f5", red="dc200f", feeler="4a9f2d")
    if creature == 18:
        palette.update(light="ffda34", hilt="6e4222")
    if creature == 20:
        palette.update(dark="000082", light="f2f8ff")
    if creature == 21:
        palette.update(dark="100a0d", light="f5f8ff")
    if creature == 22:
        palette.update(dark="262134", light="ffe630")
    if creature == 23:
        palette.update(dark="070707", light="ff210b")
    if creature == 25:
        palette.update(dark="101010", light="070707", skin="924903", red="6d0606",
                       blue="0000ff", gold="fff000", scarlet="ff0000")
    if creature == 26:
        palette.update(dark="923c00", light="0404ff", rope="703000", lips="ae0c04", gold="fff018")
    lines = []
    source_lines = iter(script.read_text().splitlines())
    for line in source_lines:
        instance = re.search(r'name="(body|accent|dark|light)_', line)
        part = instance or re.match(r"(body|accent|dark|light)_", line)
        if part:
            slot = part[1]
            metal = 0.0
            if creature == 0:
                rough = {"body": 0.41, "accent": 0.41, "dark": 0.28, "light": 0.35}[slot]
            elif creature == 13:
                rough = {"body": 0.52, "accent": 0.62, "dark": 0.36, "light": 0.51}[slot]
                if line.startswith(("dark_tongue ", "dark_fork ")):
                    slot = "red"
                elif line.startswith(("light_eyes ", "light_fang", "light_tooth ", "light_cusps ")):
                    slot, rough = "ivory", 0.23
                elif line.startswith("accent_vane_"):
                    slot = "blue"
            elif creature == 14:
                rough = {"body": 0.89, "accent": 0.57, "dark": 0.96, "light": 0.21}[slot]
                if line.startswith("dark_face "):
                    slot, rough = "face", 0.52
                elif line.startswith("accent_hand_"):
                    slot, rough = "palm", 0.59
                elif line.startswith("light_eyes "):
                    slot = "sclera"
                elif line.startswith("dark_iris "):
                    slot, rough = "light", 0.16
            elif creature == 15:
                rough = {"body": 0.46, "accent": 0.68, "dark": 0.92, "light": 0.33}[slot]
            elif creature == 16:
                rough = {"body": 0.71, "accent": 0.81, "dark": 0.23, "light": 0.23}[slot]
                if line.startswith("dark_mouth "):
                    slot = "red"
                elif line.startswith(("body_instep_", "body_toe_")):
                    slot = "foot"
            elif creature == 17:
                rough = {"body": 0.46, "accent": 0.46, "dark": 0.235, "light": 0.35}[slot]
                if line.startswith(("dark_sting ", "dark_jaw_")):
                    slot, rough = "red", 0.32
                elif line.startswith("dark_feeler_"):
                    slot, rough = "feeler", 0.51
            elif creature == 6:
                rough = {"body": 0.86, "accent": 0.64, "dark": 0.64, "light": 0.67}[slot]
            elif creature == 18:
                metal = {"body": 0.58, "accent": 0.8, "dark": 0, "light": 0.78}[slot]
                rough = {"body": 0.36, "accent": 0.32, "dark": 0.74, "light": 0.33}[slot]
                if line.startswith("dark_hilt_"):
                    slot = "hilt"
            elif creature == 19:
                rough = {"body": 0.34, "accent": 0.24, "dark": 0.62, "light": 0.23}[slot]
            elif creature == 20:
                rough = {"body": 0.26, "accent": 0.17, "dark": 0.26, "light": 0.21}[slot]
            elif creature == 21:
                rough = {"body": 0.36, "accent": 0.51, "dark": 0.21, "light": 0.19}[slot]
            elif creature == 22:
                rough = {"body": 0.57, "accent": 0.43, "dark": 0.34, "light": 0.23}[slot]
            elif creature == 23:
                rough = {"body": 0.94, "accent": 0.47, "dark": 0.98, "light": 0.31}[slot]
            elif creature == 24 and line.startswith("dark_tongue "):
                slot, rough = "tongue", 0.49
                palette[slot] = "605254"
            elif creature == 24 and line.startswith("body_gorget "):
                slot, rough = "gorget", 0.66
                palette[slot] = "d06f3d"
            elif creature == 24 and line.startswith(("body_brow ", "body_snout ", "body_shield_", "body_plates_")):
                slot, rough = "scute", 0.39
                palette[slot] = "d15431"
            elif creature == 24 and slot in ("body", "accent"):
                rough = 0.54 if slot == "body" else 0.34
            elif creature == 25:
                rough = {"body": 0.93, "accent": 0.84, "dark": 0.63, "light": 0.23}[slot]
                if line.startswith(("dark_face ", "dark_hand ")):
                    slot = "skin"
                elif line.startswith(("dark_lips ", "dark_throat ", "dark_lining ")):
                    slot, rough = "red", 0.45 if line.startswith("dark_lips ") else 0.86
                elif line.startswith("accent_wings "):
                    slot, rough = "blue", 0.64
                elif line.startswith("accent_gold "):
                    slot, rough, metal = "gold", 0.35, 0.35
                elif line.startswith("accent_clasps "):
                    slot, rough = "scarlet", 0.35
            elif creature == 26:
                rough = {"body": 0.93, "accent": 0.84, "dark": 0.63, "light": 0.23}[slot]
                if line.startswith(("accent_edge ", "accent_border ", "accent_lapel ", "accent_neck ")):
                    slot, rough, metal = "gold", 0.39, 0.22
                elif line.startswith(("dark_belt ", "dark_knot ", "dark_cord ", "dark_tie ", "dark_loop ")):
                    slot, rough = "rope", 0.86
                elif line.startswith("dark_lips "):
                    slot, rough = "lips", 0.45
            elif creature == 9 and slot in ("body", "accent"):
                metal, rough = 0.18, 0.88
            elif creature == 12 and slot == "accent":
                metal, rough = 0.71, 0.39
            elif creature == 12 and line.startswith(("dark_orbit ", "dark_nose ")):
                slot, rough = "socket", 1.0
            elif slot in ("body", "accent"):
                metal = {7: 0.18, 18: 0.8}.get(creature, 0)
                rough = 0.28 if creature in (1, 3) else 0.78
            elif slot == "light" and creature == 12:
                rough = 0.75
            else:
                rough = 0.23 if slot == "light" else 0.62
            mat = (f' | mat("{slot}",color="#{palette[slot]}",'
                   f'metallic={metal},roughness={rough})')
            if instance:
                line = line.replace(",at=", mat + ",at=", 1)
            else:
                # A loft or tube may span several lines. Append the finish
                # only after the outer operation closes.
                while line.count("(") > line.count(")"):
                    line += "\n" + next(source_lines)
                line += mat
        lines.append(line)
    script.write_text("\n".join(lines) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="reject stale tables")
    parser.add_argument("--export", type=Path, help="directory for assembled Pipe and OBJ files")
    args = parser.parse_args()
    version = subprocess.check_output(["bob", "version"], text=True).splitlines()[0]
    if version != "bob 1.3.1":
        parser.error(f"Expected bob 1.3.1, got {version}")
    if args.export:
        args.export.mkdir(parents=True, exist_ok=True)
        result = bake(args.export)
        for source in sorted(SCENES.glob("[0-9][0-9]-*.pipe")):
            color_scene(args.export / source.name, int(source.stem[:2]))
    else:
        with tempfile.TemporaryDirectory(dir=ROOT) as temp:
            result = bake(Path(temp))
    if args.check:
        if result != OUTPUT.read_text():
            parser.error(f"{OUTPUT.name} is stale")
    else:
        OUTPUT.write_text(result)


if __name__ == "__main__":
    main()
