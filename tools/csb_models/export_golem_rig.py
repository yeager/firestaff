#!/usr/bin/env python3
"""Export C09 joint weights and pose pivots without changing the Tripo mesh."""
import argparse
import hashlib
import json
import math
import pathlib
import re
import subprocess

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SRC = ROOT / "src/csb"
POSE_FILES = ("", "_front", "_side", "_rear", "_balance", "_attack")


def read_tables():
    files = [SRC / ("csb_v22_tripo_golem" + s + ".inc") for s in POSE_FILES]
    texts = [p.read_text() for p in files]
    def body(text, name):
        m = re.search(r"\b" + name + r"(?:\[\d*\])+ = \{(.*?)\n\};", text, re.S)
        if not m:
            raise ValueError("Missing table " + name)
        return m[1]
    vertex_pattern = r"\{([-\d.]+)f, ([-\d.]+)f, ([-\d.]+)f\}"
    vertices = [tuple(map(float, p)) for p in re.findall(
        vertex_pattern, body(texts[0], "tripo_golem_vertices"))]
    faces = [tuple(map(int, f)) for f in re.findall(
        r"\{\{(\d+), (\d+), (\d+)\}\}", body(texts[0], "tripo_golem_faces"))]
    def numbers(text, name):
        return list(map(int, re.findall(r"-?\d+", body(text, name))))
    front = numbers(texts[1], "tripo_golem_front")
    side = numbers(texts[2], "tripo_golem_side")
    balance = numbers(texts[4], "tripo_golem_balance")
    def sparse(text, name):
        result = {}
        for i, *p in re.findall(
                r"\{(\d+), \{([-\d.]+)f, ([-\d.]+)f, ([-\d.]+)f\}\}",
                body(text, name)):
            result[int(i)] = tuple(map(float, p))
        return result
    rear = sparse(texts[3], "tripo_golem_rear")
    attack = sparse(texts[5], "tripo_golem_attack")
    n = len(vertices)
    if n != 4002 or len(faces) != 7999 or len(front) != n or len(side) != 2*n or len(balance) != n:
        raise ValueError("Unexpected C09 source topology or pose tables")
    if any(max(f) >= n for f in faces) or any(i >= n for i in (*rear, *attack)):
        raise ValueError("Out-of-range source vertex")
    digest = hashlib.sha256(b"".join(p.read_bytes() for p in files)).hexdigest()
    return vertices, front, list(zip(side[::2], side[1::2])), rear, balance, attack, digest


def posed_vertices(tables, direction, attacking):
    vertices, front, side, rear, balance, attack, _ = tables
    result = []
    for i, (x, y, z) in enumerate(vertices):
        if direction == 2 and not attacking:
            x += front[i]*0.00001
        if direction & 1 and not attacking:
            y += side[i][0]*0.00001
            z += side[i][1]*0.00001
        if direction == 0 and not attacking:
            x, y, z = rear.get(i, (x, y, z))
            x += balance[i]*0.00001
        if attacking:
            x, y, z = attack.get(i, (x, y, z)) if direction == 2 else (x, y, z)
            w = max(0, min(1, (y-0.40)/0.15))
            angle = (0.20 if direction == 2 else 0.55)*w*w*(3-2*w)
            dy = y-0.45
            y, z = 0.45+math.cos(angle)*dy-math.sin(angle)*z, math.sin(angle)*dy+math.cos(angle)*z
        result.append((x, y, z))
    return result


def distance(p, a, b):
    d = [y-x for x, y in zip(a, b)]
    t = max(0, min(1, sum((x-y)*z for x, y, z in zip(p, a, d)) /
                   max(1e-12, sum(x*x for x in d))))
    return math.dist(p, [x+t*y for x, y in zip(a, d)])


def smooth(a, b, x):
    t = max(0, min(1, (x-a)/(b-a)))
    return t*t*(3-2*t)


def influence(p, bones):
    x, y, z = p
    values = []
    for i, (_, head, end, radius, *_) in enumerate(bones[1:], 1):
        if i == 10:
            continue
        d = max(0.014, distance(p, head, end)-0.30*radius)
        w = d**-6
        if i >= 11:
            # Keep each planted leg on its own side below the pelvis.
            side = x if i <= 13 else -x
            w *= 1-(1-smooth(-0.035, 0.035, side))*(1-smooth(0.35, 0.47, y))
        values.append((w, i))
    values.sort(reverse=True)
    club = smooth(-0.08, -0.16, x)*smooth(0.70, 0.79, y)*smooth(-0.13, -0.04, z)
    values = values[:3 if club > 0 else 4]
    total = sum(w for w, _ in values)
    values = [(w/total*(1-club), i) for w, i in values]
    if club > 0:
        values.append((club, 10))
    values.sort(reverse=True)
    exact = [w*255 for w, _ in values]
    q = [int(w) for w in exact]
    for i in sorted(range(len(q)), key=lambda k: exact[k]-q[k], reverse=True)[:255-sum(q)]:
        q[i] += 1
    return [i for _, i in values]+[0]*(4-len(q)), q+[0]*(4-len(q))


def pose_pivot(pivot, source, posed):
    # Transport each authored joint by the local displacement of the nearest
    # surface samples. This preserves the existing Bob pose adjustments.
    nearest = sorted(range(len(source)), key=lambda i: math.dist(pivot, source[i]))[:16]
    weights = [1/(0.008**2+math.dist(pivot, source[i])**2)**2 for i in nearest]
    total = sum(weights)
    return [pivot[c]+sum(w*(posed[i][c]-source[i][c]) for i, w in zip(nearest, weights))/total
            for c in range(3)]


def generate(bob):
    tables = read_tables()
    vertices, *_, digest = tables
    data = json.loads(subprocess.check_output(
        [bob, "eval", "--strict", "--scene", "--json", str(HERE / "golem_rig.pipe")],
        text=True))
    bones = json.loads(data["log"][0])
    if len(bones) != 17 or any(not -1 <= b[0] < i for i, b in enumerate(bones)):
        raise ValueError("Invalid C09 hierarchy")
    lines = ["/* Generated by tools/csb_models/export_golem_rig.py.",
             f" * Source mesh and pose tables SHA-256 {digest}.",
             " * Joints and motion are authored Modern interpretations. */",
             "static const signed char golem_rig_parent[17] = {" +
             ",".join(str(b[0]) for b in bones) + "};",
             "static const short golem_rig_angles[3][17][3] = {"]
    for state in range(3):
        lines.append("    {"+",".join("{"+",".join(map(str, b[4+state]))+"}" for b in bones)+"},")
    lines += ["};", "static const float golem_rig_pivots[4][2][17][3] = {"]
    for direction in range(4):
        lines.append("    {")
        for attack in range(2):
            posed = posed_vertices(tables, direction, attack)
            pivots = [pose_pivot(b[1], vertices, posed) if i else [0, 0, 0]
                      for i, b in enumerate(bones)]
            lines.append("      {"+",".join(
                "{"+",".join(f"{v:.8f}f" for v in p)+"}" for p in pivots)+"},")
        lines.append("    },")
    lines += ["};", "typedef struct { unsigned char bone[4], weight[4]; } GolemRigWeight;",
              "static const GolemRigWeight golem_rig_weights[] = {"]
    for p in vertices:
        ids, ws = influence(p, bones)
        if sum(ws) != 255 or max(ids) >= len(bones):
            raise ValueError("Invalid skin weights")
        lines.append("    {{"+",".join(map(str, ids))+"},{"+",".join(map(str, ws))+"}},")
    lines += ["};", ""]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bob", default="bob")
    parser.add_argument("--output", type=pathlib.Path, default=SRC / "csb_v22_golem_rig.inc")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    text = generate(args.bob)
    if args.check:
        if args.output.read_text() != text:
            raise SystemExit("C09 rig output is stale")
    else:
        args.output.write_text(text)


if __name__ == "__main__":
    main()
