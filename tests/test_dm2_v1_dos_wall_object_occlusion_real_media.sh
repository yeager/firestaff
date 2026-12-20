#!/usr/bin/env sh
set -eu

app=${1:?usage: test_dm2_v1_dos_wall_object_occlusion_real_media.sh <firestaff>}
archive=${FIRESTAFF_DM2_DOS_ARCHIVE:-"$HOME/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_DOS_EN.zip"}
if [ ! -x "$app" ] || [ ! -f "$archive" ]; then
    echo 'SKIP: authentic DM2 DOS archive is not staged'
    exit 77
fi

scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch_root"
capture=$(mktemp -d "$scratch_root/dm2-wall-object.XXXXXX")
trap 'find "$capture" -depth -delete' EXIT HUP INT TERM
mkdir "$capture/start" "$capture/forward"

start_output=$(FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR="$capture/start" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --presentation-mode v1 --width 320 --height 200 \
    --game dm2 --platform pc --data-dir "$archive" \
    --boot-probe --boot-probe-frames 100 \
    --script 'key:enter,key:enter,key:enter' \
    --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1 \
    --duration 0 2>&1) || { printf '%s\n' "$start_output" >&2; exit 1; }
case "$start_output" in
    *'phase=dm2-runtime'*'party=1,8,0'*'dm2FrameAccepted=1'*'dm2FallbackDraws=0'*) ;;
    *) printf '%s\n' "$start_output" >&2; exit 1 ;;
esac

# The original start pose is (1,8,north). One source move reaches (1,7),
# where source-keyed objects at tile passes 11-13 overlap nearer wall panels
# at passes 15, 18 and 19. Capture the actual presented RGB page.
output=$(FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR="$capture/forward" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --presentation-mode v1 --width 320 --height 200 \
    --game dm2 --platform pc --data-dir "$archive" \
    --boot-probe --boot-probe-frames 100 \
    --script 'key:enter,key:enter,key:enter,up' \
    --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1 \
    --duration 0 2>&1) || { printf '%s\n' "$output" >&2; exit 1; }
case "$output" in
    *'phase=dm2-runtime'*'party=1,7,0'*'dm2FrameAccepted=1'*'dm2FallbackDraws=0'*) ;;
    *) printf '%s\n' "$output" >&2; exit 1 ;;
esac

python3 - "$capture" <<'PY'
from hashlib import sha256
from pathlib import Path
import struct
import sys

def crop_digest(directory, box):
    frames = list((Path(sys.argv[1]) / directory).glob('*.bmp'))
    if len(frames) != 1:
        raise SystemExit(f'FAIL: expected one presented DOS {directory} frame')
    blob = frames[0].read_bytes()
    if len(blob) < 54 or blob[:2] != b'BM':
        raise SystemExit('FAIL: invalid DOS corridor BMP')
    offset = struct.unpack_from('<I', blob, 10)[0]
    width, signed_height = struct.unpack_from('<Ii', blob, 18)
    bits = struct.unpack_from('<H', blob, 28)[0]
    compression = struct.unpack_from('<I', blob, 30)[0]
    height = abs(signed_height)
    stride = ((width * bits + 31) // 32) * 4
    if (width, height, bits, compression) != (320, 200, 24, 0) or \
            offset + stride * height != len(blob):
        raise SystemExit('FAIL: invalid DOS corridor capture geometry')
    rgb = bytearray()
    x0, y0, x1, y1 = box
    for y in range(y0, y1):
        row = height - 1 - y if signed_height > 0 else y
        for x in range(x0, x1):
            pos = offset + row * stride + x * 3
            blue, green, red = blob[pos:pos + 3]
            rgb.extend((red, green, blue))
    return sha256(rgb).hexdigest()

# This crop contains the near-left wall that the distant blue object covered
# before the source-pass wall replay. Type-0 wall tiles no longer contribute
# their DB5..DB10 records to the floor static-object pass. It is an
# authentic-media Firestaff regression, not original-executable pixel parity.
expected = {
    'start': ((40, 50, 100, 115),
              'e480b8bfeaa25e4df56c42c91f1ab5945e9f1b95317b2ad7cfdec80a8120f872'),
    'forward': ((40, 70, 100, 130),
                '52ef98220e26ae302d216248047a625ba94a6cce0a8ed129f8c32cb68098d89a'),
}
for pose, (box, digest) in expected.items():
    actual = crop_digest(pose, box)
    if actual != digest:
        raise SystemExit(f'FAIL: DOS {pose} wall/object crop changed: {actual}')
# Also guard the whole dungeon image. The original symptom included blue
# overdraw outside the small near-left crops, and future wall/object changes
# can affect the center or right side without changing those crops.
viewport = {
    'start': 'a41bbf2a89a364e1ab9ba6116b0dde90a1ddb72cf8e50926258cc44628f78c96',
    'forward': '9a2efe46579d128e69387faf9997eab69ad97cccb7a67e651e1ca898b657b451',
}
for pose, digest in viewport.items():
    actual = crop_digest(pose, (0, 40, 224, 176))
    if actual != digest:
        raise SystemExit(f'FAIL: DOS {pose} dungeon viewport changed: {actual}')
print('PASS: authentic-media Firestaff start and forward dungeon viewports are stable')
PY
