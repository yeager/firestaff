#!/usr/bin/env bash
# Copy the licenses of what is built into the program into a release payload:
# the libxmp-lite music player and the launcher's typefaces.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
: "${1:?destination directory required}"
mkdir -p "$1"
cp "$ROOT/third_party/libxmp-lite/LICENSE" "$1/libxmp-lite-LICENSE.txt"
cp "$ROOT/assets/fonts/OFL.txt" "$1/Alegreya-OFL.txt"
