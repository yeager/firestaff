"""Score CSB viewport object packets separately from documented visual reviews."""
import argparse
import csv
from datetime import date
import hashlib
import json
from pathlib import Path
import re

VIEWPORT = Path(__file__).resolve().parents[2] / "src/csb_gpu/csb_v22_gl_viewport.c"
RANGES = {"shared_chest": range(2), "distant_chest": range(2),
          "shared_food": range(29, 37), "distant_food": range(29, 37),
          "shared_gem": range(26, 29), "f31_coin": range(6, 9)}
VISUAL = {"detail": 15, "reference": 20, "material": 15, "photoreal": 10}
COLUMNS = "builder variant triangles solid uv unit aligned paired".split()


def inventory():
    """Flag new viewport build calls until classified, including function pointers."""
    names = set(re.findall(r"\bcsb_v22_(\w+)_build\b", VIEWPORT.read_text()))
    names -= {"bob_creature", "creature_volume_mesh", "shared_creature",
              "shared_skeleton", "sculpt", "mummy_mesh", "tripo_golem", "draw_packet",
              "source_environment", "wide_alcove_object", "wide_door_decor",
              "wide_fields", "wide_floor_footprints", "wide_floor_ornament",
              "floor_footprints_world", "floor_ornament_world", "inscription_world",
              "inscription_face",
              "wall_ornament_world"}
    # FMTowns helpers select original graphics, not object triangle streams.
    return {(name, variant) for name in names if not name.startswith("fmtowns_")
            for variant in RANGES.get(name, [-1])}


def packets(stream):
    reader = csv.DictReader(stream, delimiter="\t")
    if reader.fieldnames != COLUMNS:
        raise ValueError("unexpected object measurement columns")
    missing = inventory()
    for row in reader:
        if None in row or None in row.values():
            raise ValueError("malformed measurement row")
        name, variant = row["builder"], int(row["variant"])
        if (name, variant) not in missing:
            raise ValueError(f"duplicate or unknown packet {name} {variant}")
        missing.remove((name, variant))
        label = name if variant < 0 else f"{name}.{variant}"
        t, solid, uv, unit, aligned, paired = (int(row[k]) for k in COLUMNS[2:])
        n = 3*t
        if not (t > 0 and 0 <= aligned <= solid <= t and 0 <= uv <= n
                and 0 <= unit <= n and 0 <= paired <= n and paired % 2 == 0):
            raise ValueError("invalid counts for " + label)
        points = (15*solid/t + 10*uv/n +
                  (10*unit/n*aligned/solid if solid else 0) + 5*paired/n)
        yield label, t, t-solid, n-uv, n-unit, solid-aligned, n-paired, points
    if missing:
        raise ValueError(f"unmeasured packets {sorted(missing)}")


def visual(review, base):
    """Only complete reviews with original and Modern evidence receive a total."""
    if (not isinstance(review, dict) or not isinstance(review.get("reviewer"), str)
            or not review["reviewer"].strip()):
        raise ValueError("named reviewer required")
    date.fromisoformat(review.get("date", ""))
    if not isinstance(review.get("notes"), str) or not review["notes"].strip():
        raise ValueError("visual review notes required")
    hashes = []
    for field in ("original", "modern"):
        path = base / review.get(field, "")
        if not path.is_file() or not path.stat().st_size:
            raise ValueError("missing evidence for " + field)
        digest = hashlib.sha256()
        with path.open("rb") as source:
            for chunk in iter(lambda: source.read(1024 * 1024), b""):
                digest.update(chunk)
        hashes.append(digest.hexdigest())
    if hashes[0] == hashes[1]:
        raise ValueError("distinct original and Modern evidence required")
    if any(type(review.get(key)) is not int or not 0 <= review[key] <= 5 for key in VISUAL):
        raise ValueError("four integer visual scores in 0..5 required")
    return sum(weight * review[key]/5 for key, weight in VISUAL.items()), hashes


def report(stream, reviews, base):
    rows = list(packets(stream))
    if not isinstance(reviews, dict) or set(reviews) - {r[0] for r in rows}:
        raise ValueError("unknown object review")
    lines = ["| Packet | Triangles | Flat or degenerate | UV outside | Nonunit | Misaligned | Unpaired uses | Measured /40 | Visual /60 | Total /100 |",
             "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    evidence = []
    for name, *counts, measured in sorted(rows, key=lambda row: (row[-1], row[0])):
        status, total = "Pending", "—"
        if name in reviews:
            points, hashes = visual(reviews[name], base)
            status = f"{points:g}"
            value = measured + points
            total = "<100" if value < 100 and round(value, 3) == 100 else f"{value:.3f}"
            breakdown = ", ".join(f"{key} {reviews[name][key]}/5" for key in VISUAL)
            evidence.append(f"- {name}, {breakdown}, original `{hashes[0]}`, Modern `{hashes[1]}`")
        fields = [name, *map(str, counts), f"{measured:.3f}", status, total]
        lines.append("| " + " | ".join(fields) + " |")
    if evidence:
        lines.extend(["", "### Reviewed evidence SHA-256", "", *evidence])
    return "\n".join(lines)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("metrics", type=Path)
    parser.add_argument("--reviews", type=Path)
    args = parser.parse_args()
    with args.metrics.open() as stream:
        print(report(stream, json.loads(args.reviews.read_text()) if args.reviews else {},
                     args.reviews.parent if args.reviews else Path.cwd()))
