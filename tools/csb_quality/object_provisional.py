"""Report provisional object scores. These do not certify visual parity."""
import argparse
import csv
import hashlib
from pathlib import Path

from object_score import VISUAL, packets

DEFAULT = Path(__file__).with_name("object_provisional.tsv")


def reviews(path, labels):
    result = {}
    with path.open(newline="") as stream:
        rows = csv.DictReader(stream, delimiter="\t")
        if rows.fieldnames != ["packet", *VISUAL, "notes"]:
            raise ValueError("unexpected provisional review columns")
        for row in rows:
            name = row["packet"]
            if name in result or name not in labels or not (row["notes"] or "").strip():
                raise ValueError(f"duplicate, unknown or empty review {name}")
            scores = {key: int(row[key]) for key in VISUAL}
            if any(not 0 <= score <= 4 for score in scores.values()):
                raise ValueError(f"provisional scores must be 0..4: {name}")
            result[name] = scores, row["notes"]
    if set(result) != set(labels):
        raise ValueError("missing provisional reviews")
    return result


def evidence(directory, label):
    name, dot, variant = label.partition(".")
    stem = f"{name}.{variant}" if dot else f"{name}-0"
    hashes = []
    for suffix in ("original", "v0", "v1"):
        path = directory / f"{stem}-{suffix}.ppm"
        data = path.read_bytes()
        if not data.startswith(b"P6\n"):
            raise ValueError(f"invalid capture {path}")
        hashes.append(hashlib.sha256(data).hexdigest())
    if hashes[0] in hashes[1:] or hashes[1] == hashes[2]:
        raise ValueError(f"identical capture evidence for {label}")
    return hashes


def report(stream, path=DEFAULT, captures=None):
    rows = list(packets(stream))
    data = reviews(path, {r[0] for r in rows})
    lines = ["| Packet | Measured /40 | Provisional visual /60 | Provisional /100 | Notes |",
             "|---|---:|---:|---:|---|"]
    hashes = []
    for name, *_, measured in rows:
        scores, note = data[name]
        visual = sum(weight*scores[key]/5 for key, weight in VISUAL.items())
        lines.append(f"| {name} | {measured:.3f} | {visual:.1f} | "
                     f"{measured+visual:.3f} | {note} |")
        if captures:
            hashes.append(f"{name}\t" + "\t".join(evidence(captures, name)))
    return "\n".join(lines), hashes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("metrics", type=Path)
    parser.add_argument("--reviews", type=Path, default=DEFAULT)
    parser.add_argument("--captures", type=Path, help="verify private PPMs and print SHA-256 to stderr")
    args = parser.parse_args()
    with args.metrics.open() as stream:
        table, hashes = report(stream, args.reviews, args.captures)
    print(table)
    if hashes:
        import sys
        print("packet\toriginal_sha256\tmodern_a_sha256\tmodern_b_sha256", file=sys.stderr)
        print("\n".join(hashes), file=sys.stderr)
