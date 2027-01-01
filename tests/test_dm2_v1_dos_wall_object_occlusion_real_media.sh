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
# The player's own settings decide the window otherwise.
export FIRESTAFF_CONFIG_PATH="$capture/startup-menu.toml"
mkdir "$capture/start" "$capture/forward" "$capture/far_machine" "$capture/machine"

start_output=$(FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR="$capture/start" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --presentation-mode v1 --windowed --width 320 --height 200 \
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
    --presentation-mode v1 --windowed --width 320 --height 200 \
    --game dm2 --platform pc --data-dir "$archive" \
    --boot-probe --boot-probe-frames 100 \
    --script 'key:enter,key:enter,key:enter,up' \
    --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1 \
    --duration 0 2>&1) || { printf '%s\n' "$output" >&2; exit 1; }
case "$output" in
    *'phase=dm2-runtime'*'party=1,7,0'*'dm2FrameAccepted=1'*'dm2FallbackDraws=0'*) ;;
    *) printf '%s\n' "$output" >&2; exit 1 ;;
esac

# SKWIN/SkWinCore.cpp:47489-47502 draws the front face of type-3 wall cells
# before their side faces. Two more steps reach (1,5,north), where cell 13
# shows the original DOS machine at a distance; the next step reaches cell 8.
far_output=$(FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR="$capture/far_machine" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --presentation-mode v1 --windowed --width 320 --height 200 \
    --game dm2 --platform pc --data-dir "$archive" \
    --boot-probe --boot-probe-frames 100 \
    --script 'key:enter,key:enter,key:enter,up,up,up' \
    --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1 \
    --duration 0 2>&1) || { printf '%s\n' "$far_output" >&2; exit 1; }
case "$far_output" in
    *'phase=dm2-runtime'*'party=1,5,0'*'dm2FrameAccepted=1'*'dm2FallbackDraws=0'*) ;;
    *) printf '%s\n' "$far_output" >&2; exit 1 ;;
esac
machine_output=$(FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR="$capture/machine" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --presentation-mode v1 --windowed --width 320 --height 200 \
    --game dm2 --platform pc --data-dir "$archive" \
    --boot-probe --boot-probe-frames 100 \
    --script 'key:enter,key:enter,key:enter,up,up,up,up' \
    --boot-probe-expect-runtime --boot-probe-expect-level-loaded 1 \
    --duration 0 2>&1) || { printf '%s\n' "$machine_output" >&2; exit 1; }
case "$machine_output" in
    *'phase=dm2-runtime'*'party=1,4,0'*'dm2FrameAccepted=1'*'dm2FallbackDraws=0'*) ;;
    *) printf '%s\n' "$machine_output" >&2; exit 1 ;;
esac

python3 - "$capture" <<'PY'
from hashlib import sha256
from pathlib import Path
import struct
import sys

def read_frame(directory):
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
    if (width, height, bits, compression) not in ((320, 200, 24, 0),
                                                   (640, 400, 24, 0)) or \
            offset + stride * height != len(blob):
        raise SystemExit('FAIL: invalid DOS corridor capture geometry')
    scale = width // 320
    def raw_pixel(x, y):
        row = height - 1 - y if signed_height > 0 else y
        pos = offset + row * stride + x * 3
        return blob[pos:pos + 3]
    if scale == 2:
        # SDL may save a doubled drawable on a high-DPI display. Require
        # exact 2x nearest-neighbor pixels before reducing to source size.
        for y in range(200):
            for x in range(320):
                color = raw_pixel(x * 2, y * 2)
                if any(raw_pixel(x * 2 + dx, y * 2 + dy) != color
                       for dx, dy in ((1, 0), (0, 1), (1, 1))):
                    raise SystemExit('FAIL: DOS capture is not exact 2x')
    return lambda x, y: raw_pixel(x * scale, y * scale)

def crop_digest(directory, box):
    pixel = read_frame(directory)
    rgb = bytearray()
    x0, y0, x1, y1 = box
    for y in range(y0, y1):
        for x in range(x0, x1):
            blue, green, red = pixel(x, y)
            rgb.extend((red, green, blue))
    return sha256(rgb).hexdigest()

# This crop contains the near-left wall that the distant blue object covered
# before the source-pass wall replay. Type-0 wall tiles no longer contribute
# their DB5..DB10 records to the floor static-object pass. It is an
# authentic-media Firestaff regression. The start view was compared with a
# frame of the original DOS game on 2027-01-01: no pixel differs.
expected = {
    'start': ((40, 50, 100, 115),
              '5bc4d6063dff1ebf298b56ced3a5923b2b7a6dbf9fbd78090de0b050e6e4f965'),
    'forward': ((40, 70, 100, 130),
                '859e2dafc966539baad75b16ef7b2394b42802d67a8b29237fa7eae532119241'),
}
for pose, (box, digest) in expected.items():
    actual = crop_digest(pose, box)
    if actual != digest:
        raise SystemExit(f'FAIL: DOS {pose} wall/object crop changed: {actual}')
# Also guard the whole dungeon image. The original symptom included blue
# overdraw outside the small near-left crops, and future wall/object changes
# can affect the center or right side without changing those crops.
viewport = {
    'start': '2fee5884e6737476694aed3a49a11cf21245ea97c4a66f7797f8080b04ff706a',
    'forward': 'baf1b25c57d42b076f904ba42812e7d1655032c6360a571d89b8cdff04a9e1ff',
}
for pose, digest in viewport.items():
    actual = crop_digest(pose, (0, 40, 224, 176))
    if actual != digest:
        raise SystemExit(f'FAIL: DOS {pose} dungeon viewport changed: {actual}')
for pose, minimum in [('far_machine', 70), ('machine', 150)]:
    pixel = read_frame(pose)
    blue = 0
    for y in range(55, 164):
        for x in range(160, 224):
            b, g, r = pixel(x, y)
            if b > r * 1.35 and b > g * 1.08 and b > 75:
                blue += 1
    if blue < minimum:
        raise SystemExit(f'FAIL: DOS {pose} front face missing: {blue} blue pixels')
print('PASS: authentic-media Firestaff start and forward dungeon viewports are stable')
PY
