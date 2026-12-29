#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
python3 - "$root" "$tmp" <<'PY'
from pathlib import Path
import sys
root, tmp = map(Path, sys.argv[1:])
def function(path, signature):
    source=(root/path).read_text()
    start=source.index(signature)
    opening=source.index('{',start)
    depth=0
    for i in range(opening,len(source)):
        if source[i]=='{': depth+=1
        elif source[i]=='}':
            depth-=1
            if depth==0: return source[start:i+1]
    raise ValueError(signature)
parts=[
    function('src/engine/m11_theron_native.inc','static void m11_theron_native_present('),
    function('src/engine/m11_theron_native.inc','static bool m11_theron_native_raster_matches('),
    function('src/engine/m11_game_view.c','static int m11_theron_target_axis_to_source('),
    function('src/engine/theron_native_sdl_pointer.h','static inline int theron_native_sdl_source_axis('),
]
(tmp/'theron_presentation_functions.inc').write_text('\n'.join(parts)+'\n')
PY
${CC:-cc} -std=c11 -O2 -Wall -Wextra -Werror -I "$tmp" \
    "$root/tests/test_theron_native_presentation_geometry.c" -o "$tmp/test"
"$tmp/test"
