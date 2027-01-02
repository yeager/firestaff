#!/usr/bin/env bash
# Copy the files that Modern mode's 3D view and V2.1's upscaler load into a release payload.
# Usage: package_modern_assets.sh SHARE_DIR LICENSE_DIR
# SHARE_DIR is the share/ directory beside bin/ or beside the program. The
# lists follow the install rules in CMakeLists.txt. A missing file stops the
# packaging, because the game would silently draw simpler models without it.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
: "${1:?share directory required}" "${2:?license directory required}"
SHARE="$1/firestaff"
SKINS="$ROOT/assets-v2/creatures/skins"
ITEMS="$ROOT/assets-v2/items/skins"
ENVIRONMENT="$ROOT/assets-v2/environment"

mkdir -p "$SHARE/creatures/skins" "$SHARE/items/skins" "$SHARE/items/pictures" "$SHARE/csb/shared-dungeon-pbr-v1/maps" \
  "$SHARE/csb/shared-dungeon-hdri-v1" "$SHARE/upscale" "$2"
bodies=0
# A skin without a body of its own lies over the body of another creature.
for surface in "$SKINS"/*_surface.jpg; do
  prefix="${surface%_surface.jpg}"
  cp "$surface" "${prefix}_slope.jpg" "${prefix}_masks.jpg" "$SHARE/creatures/skins/"
done
for body in "$SKINS"/*_body.mesh; do
  cp "$body" "$SHARE/creatures/skins/"
  [ -e "${body%_body.mesh}_surface.jpg" ]
  bodies=$((bodies + 1))
done
items=0
for corners in "$ITEMS"/*_corners.uv; do
  prefix="${corners%_corners.uv}"
  cp "$corners" "${prefix}_color.jpg" "${prefix}_relief.jpg" "$SHARE/items/skins/"
  items=$((items + 1))
done
cp "$ROOT"/assets-v2/items/pictures/*.png "$SHARE/items/pictures/"
if [ "$bodies" -eq 0 ] || [ "$items" -eq 0 ]; then
  echo "Modern creatures or items are missing" >&2
  exit 1
fi
for surface in floor iron-door; do
  for channel in basecolor normal_opengl orm; do
    cp "$ENVIRONMENT/shared-dungeon-pbr-v1/maps/${surface}_${channel}.png" \
      "$SHARE/csb/shared-dungeon-pbr-v1/maps/"
  done
done
cp "$ENVIRONMENT/shared-dungeon-hdri-v1/dungeon-light.pfm" \
  "$SHARE/csb/shared-dungeon-hdri-v1/"
cp "$ROOT/assets-v2/upscale/realesr-general-x4v3.weights" "$SHARE/upscale/"
cp "$ROOT/assets-v2/upscale/LICENSE" "$SHARE/upscale/"
cp "$ROOT/assets-v2/upscale/LICENSE" "$2/Real-ESRGAN-LICENSE.txt"
cp "$ROOT/LICENSE" "$2/Firestaff-LICENSE.txt"
cp "$ROOT/docs/MODERN_ASSETS_NOTICE.md" "$2/modern-assets-NOTICE.md"
find "$SHARE/creatures" "$SHARE/items" "$SHARE/csb" "$SHARE/upscale" -type f -exec chmod 0644 {} +
echo "Modern assets: $bodies creatures, $items items, 6 dungeon maps, 1 light map, 1 upscaler"
