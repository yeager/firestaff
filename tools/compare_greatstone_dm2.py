#!/usr/bin/env python3
"""Compare DM2 catalogue labels without downloading any image or audio files."""

import argparse
import collections
import html
import re
import urllib.request

BASE = "http://greatstone.free.fr/dm/db_data/"
CATALOGUES = {
    "dos": "dm2_pc10_en",
    "amiga": "dm2_amiga_10_enfrge",
    "mac": "dm2_mac_en",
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


def fetch_catalogue(platform):
    url = BASE + CATALOGUES[platform] + "/graphics.dat/graphics.dat.html"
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
    args = parser.parse_args()
    matches, same = compare(fetch_catalogue(args.left), fetch_catalogue(args.right))
    print(f"Unique shared labels: {len(matches)}; same index: {same}")
    if args.label:
        for label, (a, b) in matches.items():
            if args.label.casefold() in label.casefold():
                print(f"{args.left} {a} | {args.right} {b} | {label}")


if __name__ == "__main__":
    main()
