#!/usr/bin/env python3
"""Generate synthetic linear PFM environment; no source game media."""
import argparse
import hashlib
import json
import math
import pathlib
import struct

ROOT = pathlib.Path(__file__).resolve().parents[1] / "assets-v2/dm1/modern-hdri-preview"
WIDTH, HEIGHT = 128, 64

def make_image():
    body = bytearray()
    for y in range(HEIGHT - 1, -1, -1):
        latitude = (y + .5) / HEIGHT
        for x in range(WIDTH):
            longitude = (x + .5) / WIDTH
            sky = max(0.0, 1.0 - latitude * 1.7)
            angle = min(abs(longitude - .19), 1.0 - abs(longitude - .19))
            lamp = 5.0 * math.exp(-((angle / .047) ** 2 + ((latitude - .38) / .11) ** 2))
            values = (.13 + .20 * sky + lamp, .12 + .26 * sky + lamp * .72,
                      .11 + .39 * sky + lamp * .38)
            body.extend(struct.pack('<fff', *values))
    return f'PF\n{WIDTH} {HEIGHT}\n-1.0\n'.encode() + body

def fnv64(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return f'{value:016x}'

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    content = make_image()
    manifest = json.dumps({"provenance": "authored_synthetic", "explicitOptIn": False,
        "format": "PFM_RGB32F_LE", "width": WIDTH, "height": HEIGHT,
        "file": "synthetic_atrium.pfm", "fnv1a64": fnv64(content),
        "sha256": hashlib.sha256(content).hexdigest()}, indent=2) + '\n'
    if args.verify:
        assert (ROOT / 'synthetic_atrium.pfm').read_bytes() == content
        assert (ROOT / 'manifest.json').read_text() == manifest
    else:
        ROOT.mkdir(parents=True, exist_ok=True)
        (ROOT / 'synthetic_atrium.pfm').write_bytes(content)
        (ROOT / 'manifest.json').write_text(manifest)
if __name__ == '__main__':
    main()
