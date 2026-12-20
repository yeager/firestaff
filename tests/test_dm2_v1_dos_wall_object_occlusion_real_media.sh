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

# The original start pose is (1,8,north). One source move reaches (1,7),
# where source-keyed objects at tile passes 11-13 overlap nearer wall panels
# at passes 15, 18 and 19. Capture the actual presented RGB page.
output=$(FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR="$capture" \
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

frames = list(Path(sys.argv[1]).glob('*.bmp'))
if len(frames) != 1:
    raise SystemExit('FAIL: expected one presented DOS corridor frame')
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

# This crop contains the near-left wall that the distant blue object covered
# before the source-pass wall replay. It is an authentic-media Firestaff
# regression, not a claim of whole-frame original-executable pixel parity.
rgb = bytearray()
for y in range(70, 130):
    row = height - 1 - y if signed_height > 0 else y
    for x in range(40, 100):
        pos = offset + row * stride + x * 3
        blue, green, red = blob[pos:pos + 3]
        rgb.extend((red, green, blue))
digest = sha256(rgb).hexdigest()
expected = '0dc3dc27d73ef6c02bd3019d92acd5e350f9fa73efff700fe6a27a954d429322'
if digest != expected:
    raise SystemExit(f'FAIL: DOS wall/object occlusion crop changed: {digest}')
print('PASS: authentic DOS near wall covers distant source objects')
PY
