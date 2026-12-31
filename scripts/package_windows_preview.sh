#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
VERSION="${VERSION:-0.2.5-preview}"
STAGE_DIR="$ROOT/release/windows-stage/Firestaff-${VERSION}-windows"
ZIP_PATH="$ROOT/release/Firestaff-${VERSION}-windows.zip"
README_SRC="$ROOT/README.md"
RELEASE_NOTES_SRC="${RELEASE_NOTES_SRC:-$ROOT/README.md}"
RELEASE_NOTES_VERSION="${RELEASE_NOTES_VERSION:-}"
BIN_SRC="$BUILD_DIR/firestaff.exe"
ARTPACK_STUDIO_BIN_SRC="${ARTPACK_STUDIO_BIN_SRC:-$BUILD_DIR/artpack-studio-bundle/dist/firestaff_artpack_studio.exe}"
DUNGEON_STUDIO_BIN_SRC="${DUNGEON_STUDIO_BIN_SRC:-$BUILD_DIR/dungeon-studio-bundle/dist/firestaff_dungeon_studio.exe}"
SAVEGAME_EDITOR_BIN_SRC="${SAVEGAME_EDITOR_BIN_SRC:-$BUILD_DIR/savegame-editor-bundle/dist/firestaff_savegame_editor.exe}"

if [[ ! -x "$BIN_SRC" ]]; then
  echo "Missing built binary: $BIN_SRC" >&2
  exit 1
fi
if [[ ! -x "$ARTPACK_STUDIO_BIN_SRC" ]]; then
  echo "Missing built Artpack Studio launcher: $ARTPACK_STUDIO_BIN_SRC" >&2
  exit 1
fi
if [[ ! -x "$DUNGEON_STUDIO_BIN_SRC" ]]; then
  echo "Missing built Dungeon Studio launcher: $DUNGEON_STUDIO_BIN_SRC" >&2
  exit 1
fi
if [[ ! -x "$SAVEGAME_EDITOR_BIN_SRC" ]]; then
  echo "Missing built Savegame Editor launcher: $SAVEGAME_EDITOR_BIN_SRC" >&2
  exit 1
fi

rm -rf "$STAGE_DIR"
mkdir -p "$STAGE_DIR" "$ROOT/release"
bash "$ROOT/scripts/package_license_notice.sh" "$STAGE_DIR/licenses"
bash "$ROOT/scripts/package_modern_assets.sh" "$STAGE_DIR/share" "$STAGE_DIR/licenses"
cp "$BIN_SRC" "$STAGE_DIR/firestaff.exe"
cp "$ARTPACK_STUDIO_BIN_SRC" "$STAGE_DIR/firestaff_artpack_studio.exe"
cp "$DUNGEON_STUDIO_BIN_SRC" "$STAGE_DIR/firestaff_dungeon_studio.exe"
cp "$SAVEGAME_EDITOR_BIN_SRC" "$STAGE_DIR/firestaff_savegame_editor.exe"
cp "$ROOT/assets/branding/firestaff-startup-intro.ppm" "$STAGE_DIR/firestaff-startup-intro.ppm"
cp "$ROOT/assets/branding/firestaff-startup-dungeon-v2.ppm" "$STAGE_DIR/firestaff-startup-dungeon-v2.ppm"
cp "$ROOT/assets/cards/platforms/platforms.ppm" "$STAGE_DIR/firestaff-platform-cards.ppm"
cp "$README_SRC" "$STAGE_DIR/README.md"
if [[ -n "$RELEASE_NOTES_VERSION" ]]; then
  python3 "$ROOT/scripts/extract_release_notes.py" \
    --notes "$RELEASE_NOTES_SRC" \
    --version "$RELEASE_NOTES_VERSION" \
    --output "$STAGE_DIR/RELEASE_NOTES.md"
else
  cp "$RELEASE_NOTES_SRC" "$STAGE_DIR/RELEASE_NOTES.md"
fi

SDL_DLL=""
for candidate in \
  "${MINGW_PREFIX:-}/bin/SDL3.dll" \
  "/ucrt64/bin/SDL3.dll" \
  "/mingw64/bin/SDL3.dll"; do
  if [[ -n "$candidate" && -f "$candidate" ]]; then
    SDL_DLL="$candidate"
    break
  fi
done

if [[ -z "$SDL_DLL" ]]; then
  echo "Could not locate SDL3.dll" >&2
  exit 1
fi
# Bundle the complete native import tree. SDL3 from MSYS2 may itself import
# libiconv-2.dll (and compiler runtimes), which copying SDL3.dll alone misses.
cmake \
  -DFIRESTAFF_EXE="$BIN_SRC" \
  -DRUNTIME_DIR="$(dirname "$SDL_DLL")" \
  -DSTAGE_DIR="$STAGE_DIR" \
  -P "$ROOT/scripts/bundle_windows_runtime.cmake"

(
  cd "$ROOT/release/windows-stage"
  rm -f "$ZIP_PATH"
  if command -v 7z >/dev/null 2>&1; then
    7z a -tzip "$ZIP_PATH" "$(basename "$STAGE_DIR")" >/dev/null
  else
    if ! command -v cygpath >/dev/null 2>&1; then
      echo "Missing 7z and cygpath for Windows zip packaging" >&2
      exit 1
    fi
    STAGE_WIN="$(cygpath -w "$STAGE_DIR")"
    ZIP_WIN="$(cygpath -w "$ZIP_PATH")"
    powershell -NoProfile -Command "Compress-Archive -Path '$STAGE_WIN' -DestinationPath '$ZIP_WIN' -Force"
  fi
)

echo "Created: $ZIP_PATH"
ls -lh "$ZIP_PATH"
