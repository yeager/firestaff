#!/usr/bin/env sh
set -eu

app=${1:?usage: test_dm2_v1_dos_resume_inventory_portrait_real_media.sh <firestaff>}
archive=${FIRESTAFF_DM2_DOS_ARCHIVE:-"$HOME/.firestaff/data/dm2/Dungeon-Master-II-Skullkeep_DOS_EN.zip"}
[ -x "$app" ] && [ -f "$archive" ] || exit 77

scratch_root=${FIRESTAFF_TEST_SCRATCH:-"$PWD/.codex-scratch"}
mkdir -p "$scratch_root"
capture=$(mktemp -d "$scratch_root/dm2-dos-resume-hud.XXXXXX")
trap 'find "$capture" -depth -delete' EXIT HUP INT TERM

# SKSAVE1 is the retail TREV 1 slot. M12 Quick Resume reaches the ordinary
# DOS M11 dungeon frame, with source V1E0976=0 (no open inventory).
# The size is given explicitly: without it the capture has the window size
# from the user's launcher settings.
export FIRESTAFF_CONFIG_PATH="$capture/startup-menu.toml"
FIRESTAFF_AUTOTEST_PRESENTED_SCREENSHOT_DIR="$capture" \
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "$app" \
    --presentation-mode v1 --windowed --width 320 --height 200 \
    --menu --game dm2 --platform pc --data-dir "$archive" \
    --save "$archive::data/sksave1.dat" --script enter \
    --duration 3000 >/dev/null 2>&1

python3 - "$capture" <<'PY'
from pathlib import Path
import struct
import sys

frames = list(Path(sys.argv[1]).glob("*.bmp"))
if len(frames) != 1:
    raise SystemExit("FAIL: expected one presented DOS SKSAVE1 frame")
blob = frames[0].read_bytes()
if len(blob) < 54 or blob[:2] != b"BM":
    raise SystemExit("FAIL: invalid DOS SKSAVE1 BMP")
offset = struct.unpack_from("<I", blob, 10)[0]
width, signed_height = struct.unpack_from("<Ii", blob, 18)
bits = struct.unpack_from("<H", blob, 28)[0]
height = abs(signed_height)
stride = ((width * bits + 31) // 32) * 4
if (width, height, bits) != (320, 200, 24) or offset + stride * height != len(blob):
    raise SystemExit("FAIL: invalid DOS SKSAVE1 frame geometry")

def rgb(x, y):
    row = y if signed_height < 0 else height - 1 - y
    b, g, r = blob[offset + row * stride + x * 3:
                   offset + row * stride + x * 3 + 3]
    return r, g, b

# The old unconditional CHAMPIONS/255 fallback left 1,092 bright-green
# pixels here on the same retail save. The regular DOS status bars still
# appear elsewhere; this region covers only the other three hero slots.
# The champions' hands now show what they carry, as in the original. The
# fourth champion's sword has a green pommel: eight pixels inside that hand's
# icon box, the only green allowed here.
green = 0
pommel = 0
visible = 0
for y in range(0, 40):
    for x in range(80, 320):
        r, g, b = rgb(x, y)
        if g > 100 and g > r * 1.35 and g > b * 1.2:
            if 269 <= x <= 271 and 27 <= y <= 30:
                pommel += 1
            else:
                green += 1
        visible += max(r, g, b) > 30
if green or pommel != 8 or visible < 3000:
    raise SystemExit(
        f"FAIL: DOS normal HUD contains {green} generic-green pixels, "
        f"{pommel} pommel pixels and {visible} visible pixels")
print("PASS: original DOS SKSAVE1 normal HUD has no generic portraits")
PY
