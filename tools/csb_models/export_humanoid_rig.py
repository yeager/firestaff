#!/usr/bin/env python3
"""Export editable Bob humanoid anchors and skin weights in mesh vertex order.

The existing Bob mesh include owns positions, faces and materials. The rig
include references those arrays without changing or duplicating geometry.
"""
import argparse
import collections
import hashlib
import json
import math
import pathlib
import re
import subprocess
import sys

from export_meshes import MODELS as MESH_MODELS, export_model

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
CONFIG = HERE / "humanoid_rig.json"
MESH = ROOT / "src/csb/csb_v22_bob_meshes.inc"
OUTPUT = ROOT / "src/csb/csb_v22_humanoid_rig.inc"
POSES = ("", "_walk", "_rear", "_attack")


MODELS = {"mummy": POSES, "animated_armour": POSES, "lord_order": ("",)}


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def distance_segment(p, a, b):
    d = sub(b, a)
    t = max(0, min(1, dot(sub(p, a), d) / max(1e-12, dot(d, d))))
    return math.dist(p, tuple(x+t*y for x, y in zip(a, d)))


def components(n, faces):
    parent = list(range(n))
    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    for *indices, _ in faces:
        for i in indices[1:]:
            parent[find(i)] = find(indices[0])
    groups = collections.defaultdict(list)
    for i in range(n):
        groups[find(i)].append(i)
    return list(groups.values())


def anchors(model, pose, cfg, bob):
    a = cfg["anchors"][model]
    expr = ["(0,0,0)", a["Pelvis"], a["Spine"], a["Head"]]
    for s in (1, -1):
        arm = a["arm"]
        leg = a["leg"]
        # Bob has no local lambda syntax. Use named functions in the overlay.
        expr += [f"rig_arm({s})[{i}]" for i in range(3)]
    for s in (1, -1):
        expr += [f"rig_leg({s})[{i}]" for i in range(3)]
    # Each terminal point supplies the segment direction for its final bone.
    tips = [a["head_tip"]]
    for s in (1, -1):
        tips.append(f"rig_hand_tip({s})")
    for s in (1, -1):
        tips.append(f"rig_foot_tip({s})")
    overlay = f"""
def rig_mid(a,b) = ((a[0]+b[0])/2,(a[1]+b[1])/2,(a[2]+b[2])/2)
def rig_arm(s) = {a["arm"]}
def rig_leg(s) = {a["leg"]}
def rig_hand_tip(s) = (2*rig_arm(s)[2][0]-rig_arm(s)[1][0],2*rig_arm(s)[2][1]-rig_arm(s)[1][1],2*rig_arm(s)[2][2]-rig_arm(s)[1][2])
def rig_foot_tip(s) = (rig_leg(s)[2][0],rig_leg(s)[2][1]-0.16,rig_leg(s)[2][2]-0.035)
print([{",".join(expr + tips)}])
"""
    source = (HERE / (model + ".pipe")).read_text() + "\n" + overlay
    opts = ["--set", pose[1:] + "=1"] if pose else []
    result = subprocess.run([bob, "eval", "--strict", "--scene", "--json", *opts, "-"],
                            input=source, text=True, capture_output=True, check=True)
    data = json.loads(result.stdout)
    if not data["ok"] or len(data["log"]) != 1:
        raise ValueError(f"Invalid Bob anchor output {data}")
    values = json.loads(data["log"][0])
    if len(values) != 21:
        raise ValueError("Unexpected anchor count")
    return values[:16], values[16:]


def weights(points, faces, heads, ends, cfg, model, scale):
    bones = cfg["bones"]
    radii = [b[2]*scale for b in bones]
    def choose(p, candidates=range(1, len(bones))):
        values = []
        for i in candidates:
            d = distance_segment(p, heads[i], ends[i])
            # Subtract part of the authored limb radius before evaluating
            # proximity, so vertices on the outside of a limb follow it.
            d = max(cfg["distance_floor"]*scale, d - 0.45*radii[i])
            values.append((d ** -cfg["weight_power"], i))
        return sorted(values, reverse=True)[:4]
    def pack(values):
        total = sum(v for v, _ in values)
        exact = [v/total*255 for v, _ in values]
        q = [int(x) for x in exact]
        for i in sorted(range(len(q)), key=lambda i: exact[i]-q[i], reverse=True)[:255-sum(q)]:
            q[i] += 1
        ids = [i for _, i in values]
        return tuple(ids + [0]*(4-len(ids))), tuple(q + [0]*(4-len(q)))
    result = [pack(choose(p)) for p in points]
    colors = collections.defaultdict(set)
    for *indices, color in faces:
        for i in indices:
            colors[i].add(color)
    if model == "lord_order":
        # Classify disconnected solids in Bob units. Keep the hood, beard
        # and circlet with the face, and each gold cuff with its own hand.
        for group in components(len(points), faces):
            x, height, depth = (sum(points[i][c] for i in group)/(len(group)*scale)
                                for c in range(3))
            parts = set().union(*(colors[i] for i in group))
            if parts <= {"face", "eyes"} or height > 0.85 or (
                    parts == {"robe"} and depth > 0.12 and height > 0.70):
                bone = 3
            elif parts == {"trim"} and abs(x) > 0.30:
                bone = 6 if x > 0 else 9
            else:
                # Keep the continuous skirt and its trim away from the
                # dangling sleeves. Blend both legs across the centreline.
                if abs(x) < 0.10:
                    for i in group:
                        if points[i][1] <= 0.62*scale:
                            result[i] = pack(choose(points[i], (1, 2, 10, 11, 12, 13, 14, 15)))
                continue
            for i in group:
                result[i] = ((bone, 0, 0, 0), (255, 0, 0, 0))
    if model == "mummy":
        # Eye and mouth pieces are separate from the cloth.
        for i, parts in colors.items():
            if parts == {"eyes"}:
                result[i] = ((3, 0, 0, 0), (255, 0, 0, 0))
    if model == "animated_armour" and cfg["armour_rigid_parts"]:
        # Separate Bob primitives are rigid plates, trim or weapons. A single
        # component follows one joint. Long connected tubes span two joints;
        # retain smooth weights for them instead of folding the whole tube.
        for group in components(len(points), faces):
            if len(group) < 3:
                continue
            parts = set().union(*(colors[i] for i in group))
            center = tuple(sum(points[i][c] for i in group)/len(group) for c in range(3))
            # Blades, guards and hilts must travel with the gripping hand,
            # even when the blade crosses the torso or the opposite arm.
            if parts == {"weapons"}:
                best = min((6, 9), key=lambda i: math.dist(center, heads[i]))
                for i in group:
                    result[i] = ((best, 0, 0, 0), (255, 0, 0, 0))
                continue
            if parts == {"visor"}:
                for i in group:
                    result[i] = ((3, 0, 0, 0), (255, 0, 0, 0))
                continue
            spans = [max(points[i][c] for i in group)-min(points[i][c] for i in group)
                     for c in range(3)]
            if math.sqrt(dot(spans, spans)) > 0.42*scale:
                continue
            best = choose(center)[0][1]
            rigid = ((best, 0, 0, 0), (255, 0, 0, 0))
            for i in group:
                result[i] = rigid
    return result


def segment_ends(heads, tips):
    # tips: head, hand L/R, foot L/R
    return [heads[1], heads[2], heads[3], tips[0],
            heads[5], heads[6], tips[1], heads[8], heads[9], tips[2],
            heads[11], heads[12], tips[3], heads[14], heads[15], tips[4]]


def quantize(items):
    """Return at most four normalized byte influences, summing exactly to 255."""
    items = list(items)
    if any(not math.isfinite(float(w)) or float(w) < 0 for _, w in items):
        raise ValueError("Invalid skin weights")
    if len({int(i) for i, _ in items}) != len(items):
        raise ValueError("Duplicate skin influences")
    values = sorted(((float(w), int(i)) for i, w in items if w > 0),
                    reverse=True)[:4]
    if not values or any(i < 0 or i >= 16 or not math.isfinite(w)
                         for w, i in values):
        raise ValueError("Invalid skin influences")
    total = sum(w for w, _ in values)
    exact = [w * 255 / total for w, _ in values]
    q = [int(x) for x in exact]
    for i in sorted(range(len(q)), key=lambda i: exact[i]-q[i], reverse=True)[:255-sum(q)]:
        q[i] += 1
    return (tuple([i for _, i in values] + [0]*(4-len(q))),
            tuple(q + [0]*(4-len(q))))


def mesh_points(name, text):
    match = re.search(r"static const CSB_BobVertex bob_" + name +
                      r"_vertices\[\] = \{(.*?)\n\};", text, re.S)
    if not match:
        raise ValueError(f"Missing mesh {name}")
    return [tuple(map(float, m)) for m in re.findall(
        r"\{\s*([-\d.]+)f,\s*([-\d.]+)f,\s*([-\d.]+)f\s*\}", match[1])]


def make(work, bob, overrides=None):
    cfg = json.loads(CONFIG.read_text())
    expected_names = ["Root", "Pelvis", "Spine", "Head", "UpperArm.L",
                      "Forearm.L", "Hand.L", "UpperArm.R", "Forearm.R", "Hand.R",
                      "Thigh.L", "Shin.L", "Foot.L", "Thigh.R", "Shin.R", "Foot.R"]
    if [b[0] for b in cfg["bones"]] != expected_names:
        raise ValueError("Bone order is part of the runtime ABI")
    if any(not (-1 <= b[1] < i) for i, b in enumerate(cfg["bones"])):
        raise ValueError("Invalid bone hierarchy")
    mesh = MESH.read_text()
    bone_symbols = ["ROOT", "PELVIS", "SPINE", "HEAD",
                    "UPPER_ARM_L", "FOREARM_L", "HAND_L",
                    "UPPER_ARM_R", "FOREARM_R", "HAND_R",
                    "THIGH_L", "SHIN_L", "FOOT_L", "THIGH_R", "SHIN_R", "FOOT_R"]
    out = ["/* Generated by tools/csb_models/export_humanoid_rig.py. */",
           "enum { " + ", ".join("CSB_RIG_" + b for b in bone_symbols) +
           ", CSB_RIG_BONE_COUNT };",
           "typedef struct { unsigned char bone[4], weight[4]; } CSB_RigWeight;",
           "typedef struct { const float (*pivots)[3]; const CSB_RigWeight *weights;",
           "    size_t vertex_count; const CSB_BobVertex *bind;",
           "    const CSB_BobFace *faces; size_t face_count; } CSB_RigPose;",
           "static const signed char csb_rig_parent[16] = {" +
           ",".join(str(b[1]) for b in cfg["bones"]) + "};"]
    authoring = {"version": 1, "bones": cfg["bones"], "poses": {}}
    for model in MODELS:
        for pose in MODELS[model]:
            name = model + pose
            height, colors = MESH_MODELS[name]
            points, faces = export_model(name, height, colors, work, bob)
            existing = mesh_points(name, mesh)
            if len(existing) != len(points) or any(math.dist(a, b) > 1e-7
                                                    for a, b in zip(existing, points)):
                raise ValueError(f"Bob mesh changed or vertex order differs: {name}")
            raw = [(float(f[1]), float(f[2]), float(f[3]))
                   for line in (work / (name+".obj")).read_text().splitlines()
                   if (f := line.split()) and f[0] == "v"]
            scale = height / (1.80 if model == "animated_armour" else max(p[2] for p in raw))
            heads, tips = anchors(model, pose, cfg, bob)
            convert = lambda p: (p[0]*scale, p[2]*scale, -p[1]*scale)
            heads, tips = list(map(convert, heads)), list(map(convert, tips))
            ends = segment_ends(heads, tips)
            packed = weights(points, faces, heads, ends, cfg, model, scale)
            # The digest binds edits to the exact existing mesh and face order.
            digest = hashlib.sha256(json.dumps(
                [existing, faces], separators=(",", ":")).encode()).hexdigest()
            if overrides is not None:
                edit = overrides["poses"][name]
                if edit["mesh_sha256"] != digest or len(edit["weights"]) != len(points):
                    raise ValueError(f"Stale rig override: {name}")
                heads = edit["pivots"]
                if (len(heads) != 16 or any(len(p) != 3 or
                    not all(map(math.isfinite, p)) for p in heads)):
                    raise ValueError(f"Invalid pivots: {name}")
                packed = [quantize(w) for w in edit["weights"]]
            authoring["poses"][name] = {
                "mesh_sha256": digest, "bind": existing,
                "faces": [[a, b, c, d] for a, b, c, d, _ in faces],
                "pivots": heads,
                "weights": [[[i, w / 255] for i, w in zip(ids, ws) if w]
                            for ids, ws in packed]}
            assert all(sum(w) == 255 and max(b) < 16 for b, w in packed)
            out.append(f"static const float csb_rig_{name}_pivots[16][3] = {{")
            out += ["    {"+",".join(f"{v:.8f}f" for v in p)+"}," for p in heads]
            out.append("};")
            out.append(f"static const CSB_RigWeight csb_rig_{name}_weights[] = {{")
            out += ["    {{"+",".join(map(str, b))+"},{"+",".join(map(str, w))+"}},"
                    for b, w in packed]
            out += ["};", f"static const CSB_RigPose csb_rig_{name} = {{",
                    f"    csb_rig_{name}_pivots, csb_rig_{name}_weights,",
                    f"    sizeof(bob_{name}_vertices)/sizeof(bob_{name}_vertices[0]),",
                    f"    bob_{name}_vertices, bob_{name}_faces,",
                    f"    sizeof(bob_{name}_faces)/sizeof(bob_{name}_faces[0])", "};"]
            print(f"{name}: {len(points)} vertices, {len(faces)} faces, "
                  f"{sum(w[0] == 255 for _, w in packed)} rigid vertices")
    return "\n".join(out) + "\n", authoring


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--work-dir", required=True, type=pathlib.Path)
    parser.add_argument("--bob", default="bob")
    parser.add_argument("--output", default=OUTPUT, type=pathlib.Path)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--authoring-output", type=pathlib.Path,
                        help="Write editable Blender interchange JSON")
    parser.add_argument("--overrides", type=pathlib.Path,
                        help="Use edited pivots and weights exported from Blender")
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    overrides = json.loads(args.overrides.read_text()) if args.overrides else None
    content, authoring = make(args.work_dir, args.bob, overrides)
    if args.authoring_output:
        args.authoring_output.write_text(json.dumps(authoring, separators=(",", ":")) + "\n")
    if args.check:
        if args.output.read_text() != content:
            sys.exit("Rig output is stale")
    else:
        args.output.write_text(content)


if __name__ == "__main__":
    main()
