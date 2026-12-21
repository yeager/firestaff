#!/usr/bin/env bash
# Copy the statically linked libxmp-lite license into a release payload.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
: "${1:?destination directory required}"
mkdir -p "$1"
cp "$ROOT/third_party/libxmp-lite/LICENSE" "$1/libxmp-lite-LICENSE.txt"
