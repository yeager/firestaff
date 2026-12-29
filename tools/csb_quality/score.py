#!/usr/bin/env python3
"""Score measured CSB figures and explicitly documented visual reviews."""
import argparse
from datetime import date
import hashlib
import json
import math
from pathlib import Path

WEIGHTS = {
    "geometry": 15, "uv": 10, "normals": 10, "motion": 5,
    "detail": 15, "reference": 20, "material": 15, "photoreal": 10,
}
VISUAL = ("detail", "reference", "material", "photoreal")
COUNTS = ("poses", "triangles", "solid_triangles", "vertices", "valid_uv",
          "unit_normals", "aligned_normals", "uv_triangles", "motion_samples",
          "valid_motion", "moved_motion")


def measured_scores(row):
    """Return fractions in [0,1]. Malformed measurements are errors."""
    if any(type(row.get(k)) is not int or row[k] < 0 for k in COUNTS):
        raise ValueError("invalid measurement counts")
    expected = 5 if row["type"] == 12 else 8
    if row["poses"] != expected or row["motion_samples"] != expected * 3:
        raise ValueError("unexpected direction, pose or motion sample count")
    for numerator, denominator in (
        ("solid_triangles", "triangles"), ("uv_triangles", "triangles"),
        ("aligned_normals", "solid_triangles"), ("valid_uv", "vertices"),
        ("unit_normals", "vertices"), ("valid_motion", "motion_samples"),
        ("moved_motion", "valid_motion"),
    ):
        if row[numerator] > row[denominator]:
            raise ValueError("inconsistent " + numerator)
    if not row["triangles"] or row["vertices"] != 3 * row["triangles"]:
        raise ValueError("invalid triangle stream")
    return {
        "geometry": row["solid_triangles"] / row["triangles"],
        "uv": row["valid_uv"] / row["vertices"],
        "normals": (row["unit_normals"] / row["vertices"] *
                    (row["aligned_normals"] / row["solid_triangles"]
                     if row["solid_triangles"] else 0)),
        "motion": row["moved_motion"] / row["motion_samples"],
    }


def evidence_digest(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def score_figure(row, review, base):
    fractions = measured_scores(row)
    availability = review.get("reference_availability", "unknown")
    if availability not in ("available", "partial", "unillustrated", "unknown"):
        raise ValueError("invalid reference availability")
    hashes = review.get("evidence_sha256", {})
    if not isinstance(hashes, dict):
        raise ValueError("evidence_sha256 must be an object")
    for name, digest in hashes.items():
        if (not isinstance(name, str) or not name or not isinstance(digest, str)
                or len(digest) != 64 or any(c not in "0123456789abcdef" for c in digest)):
            raise ValueError("invalid evidence hash")
        if not (base / name).is_file() or evidence_digest(base / name) != digest:
            raise ValueError("evidence hash mismatch: " + name)
    for key in VISUAL:
        item = review.get(key)
        if item is None:
            continue
        if not isinstance(item, dict):
            raise ValueError("invalid review for " + key)
        value = item.get("score")
        if type(value) is not int or not 0 <= value <= 5:
            raise ValueError("invalid visual score for " + key)
        if not isinstance(review.get("reviewer"), str) or not review["reviewer"].strip():
            raise ValueError("reviewer required")
        if not isinstance(review.get("date"), str) or not review["date"].strip():
            raise ValueError("review date required")
        try:
            date.fromisoformat(review["date"])
        except ValueError as exc:
            raise ValueError("review date must be ISO YYYY-MM-DD") from exc
        paths = item.get("evidence")
        if not isinstance(paths, list) or not paths or any(
                not isinstance(p, str) or not p.strip() for p in paths):
            raise ValueError("evidence required for " + key)
        for name in paths:
            if not (base / name).is_file() or (base / name).stat().st_size == 0:
                raise ValueError("missing or empty evidence: " + name)
        if key == "reference" and (availability not in ("available", "partial") or
                                    (availability == "partial" and value == 5)):
            raise ValueError("reference score exceeds available evidence")
        if value == 5 and (not isinstance(item.get("notes"), str) or
                           not item["notes"].strip()):
            raise ValueError("maximum visual scores require review notes")
        if key == "reference" and value == 5 and len(set(paths)) < 2:
            raise ValueError("maximum reference score needs source and Modern evidence")
        fractions[key] = value / 5
    earned = sum(WEIGHTS[k] * v for k, v in fractions.items())
    provisional = review.get("provisional", False)
    if type(provisional) is not bool:
        raise ValueError("provisional must be a boolean")
    complete = all(k in fractions for k in WEIGHTS) and not provisional
    # A perfect score requires every criterion, with no rounding up.
    perfect = complete and all(v == 1 for v in fractions.values())
    return {"type": row["type"], "earned": earned, "complete": complete,
            "perfect": perfect, "availability": availability, "fractions": fractions}


def score_all(rows, reviews, base):
    by_type = {}
    for row in rows:
        t = row.get("type")
        if type(t) is not int or not 0 <= t < 27 or t in by_type:
            raise ValueError("invalid or duplicate creature type")
        by_type[t] = row
    if set(by_type) != set(range(27)):
        raise ValueError("measurements must cover C00 through C26")
    if not isinstance(reviews, dict) or any(
            key not in {str(t) for t in range(27)} for key in reviews):
        raise ValueError("reviews must use decimal type keys 0 through 26")
    result = []
    for t in range(27):
        review = reviews.get(str(t), {})
        if not isinstance(review, dict):
            raise ValueError("invalid review record")
        result.append(score_figure(by_type[t], review, base))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("metrics", nargs="?", type=Path)
    parser.add_argument("--reviews", type=Path)
    parser.add_argument("--template", action="store_true")
    parser.add_argument("--evidence-dir", type=Path,
                        help="Directory containing private review evidence")
    args = parser.parse_args()
    if args.template:
        print(json.dumps({str(t): {"reference_availability": "unknown",
            "reviewer": "", "date": "", **{k: None for k in VISUAL}}
            for t in range(27)}, indent=2))
        return
    if not args.metrics:
        parser.error("metrics JSONL is required")
    try:
        rows = [json.loads(line) for line in args.metrics.read_text().splitlines() if line.strip()]
        reviews = json.loads(args.reviews.read_text()) if args.reviews else {}
        base = args.evidence_dir or (args.reviews.parent if args.reviews else Path.cwd())
        results = score_all(rows, reviews, base)
        print("| Type | Geometry | UV | Normals | Motion | Earned | Review | Reference |")
        print("|---|---:|---:|---:|---:|---:|---|---|")
        for r in results:
            f = r["fractions"]
            earned = "100" if r["perfect"] else f'{min(99.9, math.floor(r["earned"] * 10) / 10):.1f}'
            status = "complete" if r["complete"] else "incomplete"
            print(f'| C{r["type"]:02} | ' + " | ".join(
                f"{100*f[k]:.1f}%" for k in ("geometry", "uv", "normals", "motion")) +
                f' | {earned}/100 | {status} | {r["availability"]} |')
        # Evidence hashes can be archived with the generated report.
        for t, review in reviews.items():
            for key in VISUAL:
                item = review.get(key)
                if item:
                    for name in item["evidence"]:
                        print(f'\nC{int(t):02} {key} {name} sha256={evidence_digest(base / name)}')
    except (ValueError, KeyError, TypeError, OSError) as exc:
        parser.exit(1, f"scorecard: {exc}\n")


if __name__ == "__main__":
    main()
