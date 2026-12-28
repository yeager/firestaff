#!/usr/bin/env python3
"""Compare DM2 catalogue labels without downloading any image or audio files."""

import argparse
import collections
import html
import json
from pathlib import Path
import re
import urllib.request

BASE = "http://greatstone.free.fr/dm/db_data/"
CATALOGUES = {
    "dos": "dm2_pc10_en",
    "amiga": "dm2_amiga_10_enfrge",
    "mac": "dm2_mac_en",
    "mac-jp": "dm2_mac_jp",
    "fmtowns": "dm2_fmtowns_10",
    "pc98": "dm2_pc9801_10",
    "pc9821": "dm2_pc9821_10",
    "mega-cd": "dm2_megacd_10_jp",
    "sega-cd": "dm2_segacd_10_en",
    "ibm-psv": "dm2_ibm_psv",
    "pc09": "dm2_pc09",
    "dos-fr": "dm2_pc10_fr",
    "dos-de": "dm2_pc10_ge",
}
LEGEND = re.compile(
    r'<span class="legend_cat">\[(\d+)\]</span>\s*'
    r'<span class="legend">([^<]*)</span>',
    re.IGNORECASE,
)


def parse_catalogue(page):
    """Retain all IDs for each exact label so ambiguous matches stay visible."""
    labels = collections.defaultdict(list)
    for index, label in LEGEND.findall(page):
        label = " ".join(html.unescape(label).split())
        if label:
            labels[label].append(int(index))
    return dict(labels)


def compare(left, right):
    """Return unique exact-label matches and the subset sharing an ID."""
    matches = {
        label: (left[label][0], right[label][0])
        for label in sorted(left.keys() & right.keys())
        if len(left[label]) == len(right[label]) == 1
    }
    return matches, sum(a == b for a, b in matches.values())


def candidate_report(left_name, right_name, left, right, label_filter=None):
    """Build a metadata-only report. Label matches do not establish pixel identity."""
    matches, same = compare(left, right)
    candidates = [
        {"label": label, "indices": {left_name: a, right_name: b}}
        for label, (a, b) in matches.items()
        if not label_filter or label_filter.casefold() in label.casefold()
    ]
    return {
        "left": left_name,
        "right": right_name,
        "unique_shared_labels": len(matches),
        "same_index": same,
        "identity_verified": False,
        "candidates": candidates,
    }


def fetch_catalogue(platform, catalogue_dir=None):
    """Read catalogue HTML only, from a local snapshot or the HTTP index."""
    url = BASE + CATALOGUES[platform] + "/graphics.dat/graphics.dat.html"
    if catalogue_dir is not None:
        path = Path(catalogue_dir) / (CATALOGUES[platform] + ".html")
        with path.open("rb") as source:
            data = source.read(32 * 1024 * 1024 + 1)
    else:
        with urllib.request.urlopen(url, timeout=30) as response:
            data = response.read(32 * 1024 * 1024 + 1)
    if len(data) > 32 * 1024 * 1024:
        raise ValueError("Catalogue exceeds the size limit")
    labels = parse_catalogue(data.decode("utf-8", errors="replace"))
    if not labels:
        raise ValueError("Catalogue contains no recognized legends")
    return labels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("left", choices=CATALOGUES)
    parser.add_argument("right", choices=CATALOGUES)
    parser.add_argument("--label", help="Print matching labels containing this text")
    parser.add_argument("--json", action="store_true",
                        help="Output candidate mappings as JSON")
    parser.add_argument("--catalogue-dir", type=Path,
                        help="Read local HTML snapshots named after catalogue IDs")
    args = parser.parse_args()
    if args.left == args.right:
        parser.error("Choose two different platforms")
    report = candidate_report(args.left, args.right,
                              fetch_catalogue(args.left, args.catalogue_dir),
                              fetch_catalogue(args.right, args.catalogue_dir), args.label)
    if args.json:
        print(json.dumps(report, ensure_ascii=False, indent=2))
        return
    print(f"Unique shared labels: {report['unique_shared_labels']}; "
          f"same index: {report['same_index']}")
    if args.label:
        for candidate in report["candidates"]:
            indices = candidate["indices"]
            print(f"{args.left} {indices[args.left]} | "
                  f"{args.right} {indices[args.right]} | {candidate['label']}")


if __name__ == "__main__":
    main()
