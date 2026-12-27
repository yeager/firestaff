"""Measure a source view-square RGBA handoff against paired 640x400 frames.

This diagnostic uses final source pixels as a proxy for in-memory GRAPHICS.DAT
layers. It does not prove individual bitmap ownership or material admission.
"""

import argparse
from PIL import Image


# C709/C711/C706/C712 PC34 zones expanded 2x, then offset by HUD y=66.
# Item rectangles come from the original F0115 receipts at each pose.
LAYERS = {
    "front": (("D2C", (118, 104, 330, 252)),
              ("item", (144, 238, 182, 252))),
    "d1_side": (("D2R", (298, 104, 448, 252)),
                ("D1C", (64, 84, 384, 306)),
                ("item", (402, 250, 418, 260))),
    "d2_side": (("D3R", (268, 116, 434, 214)),
                ("D2C", (118, 104, 330, 252)),
                ("item", (344, 212, 356, 220))),
}


def mean(values):
    return sum(values) / len(values) if values else 0.0


def channel_gap(a, b):
    return sum(abs(x - y) for x, y in zip(a, b)) / 3.0


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("pose", choices=LAYERS)
    parser.add_argument("source")
    parser.add_argument("modern")
    args = parser.parse_args()
    source = Image.open(args.source).convert("RGB")
    modern = Image.open(args.modern).convert("RGB")
    if source.size != (640, 400) or modern.size != source.size:
        raise SystemExit("expected paired 640x400 presented frames")
    # This array is a fixture candidate, not an output image or host path.
    candidate = [list(row) for row in modern.getdata()]
    oracle = list(source.getdata())
    changed = set()
    for name, (left, top, right, bottom) in LAYERS[args.pose]:
        for y in range(top, bottom):
            for x in range(left, right):
                index = y * 640 + x
                candidate[index] = list(oracle[index])
                changed.add(index)
        print(f"layer {name}: ({left},{top})..({right-1},{bottom-1})")
    edge_gap = []
    source_gap = []
    seam_error = []
    for index in changed:
        x, y = index % 640, index // 640
        for neighbor in (index - 1 if x else -1, index + 1 if x < 639 else -1,
                         index - 640 if y else -1,
                         index + 640 if y < 399 else -1):
            if neighbor < 0 or neighbor in changed:
                continue
            edge_gap.append(channel_gap(candidate[index], candidate[neighbor]))
            source_gap.append(channel_gap(oracle[index], oracle[neighbor]))
            seam_error.append(channel_gap(candidate[neighbor], oracle[neighbor]))
    hud_changed = sum(candidate[i] != list(modern.getpixel((i % 640, i // 640)))
                      for i in range(640 * 400)
                      if i // 640 < 66 or i % 640 >= 448)
    print(f"covered={len(changed)} exact-source={sum(candidate[i] == list(oracle[i]) for i in changed)} "
          f"HUD-changed={hud_changed} boundary-gap={mean(edge_gap):.3f}/255 "
          f"source-boundary-gap={mean(source_gap):.3f}/255 "
          f"outside-seam-MAE={mean(seam_error):.3f}/255")


if __name__ == "__main__":
    main()
