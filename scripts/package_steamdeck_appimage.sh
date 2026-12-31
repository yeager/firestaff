#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
VERSION="${VERSION:-0.2.9-preview}"
RELEASE_NOTES_SRC="${RELEASE_NOTES_SRC:-$ROOT/README.md}"
RELEASE_NOTES_VERSION="${RELEASE_NOTES_VERSION:-}"
LINUXDEPLOY="${LINUXDEPLOY:-linuxdeploy}"
BIN_SRC="$BUILD_DIR/firestaff"
ARTPACK_STUDIO_BIN_SRC="${ARTPACK_STUDIO_BIN_SRC:-$BUILD_DIR/artpack-studio-bundle/dist/firestaff_artpack_studio}"
DUNGEON_STUDIO_BIN_SRC="${DUNGEON_STUDIO_BIN_SRC:-$BUILD_DIR/dungeon-studio-bundle/dist/firestaff_dungeon_studio}"
SAVEGAME_EDITOR_BIN_SRC="${SAVEGAME_EDITOR_BIN_SRC:-$BUILD_DIR/savegame-editor-bundle/dist/firestaff_savegame_editor}"
OUT_DIR="$ROOT/release"
APPDIR="$OUT_DIR/steamdeck-appimage-stage/AppDir"
APPIMAGE_PATH="$OUT_DIR/Firestaff-${VERSION}-steamdeck-x86_64.AppImage"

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
if ! command -v "$LINUXDEPLOY" >/dev/null 2>&1 && [[ ! -x "$LINUXDEPLOY" ]]; then
  echo "Missing linuxdeploy; install it or set LINUXDEPLOY." >&2
  exit 1
fi

SDL3_LIB="${SDL3_LIB:-}"
SDL3_TTF_LIB="${SDL3_TTF_LIB:-}"
VORBISFILE_LIB="${VORBISFILE_LIB:-}"
if [[ -z "$SDL3_LIB" ]] && command -v ldd >/dev/null 2>&1; then
  SDL3_LIB="$(ldd "$BIN_SRC" 2>/dev/null | awk '/libSDL3[.]so/ {print $3; exit}')"
fi
if [[ -z "$SDL3_TTF_LIB" ]] && command -v ldd >/dev/null 2>&1; then
  SDL3_TTF_LIB="$(ldd "$BIN_SRC" 2>/dev/null | awk '/libSDL3_ttf[.]so/ {print $3; exit}')"
fi
if [[ -z "$VORBISFILE_LIB" ]] && command -v ldd >/dev/null 2>&1; then
  VORBISFILE_LIB="$(ldd "$BIN_SRC" 2>/dev/null | awk '/libvorbisfile[.]so/ {print $3; exit}')"
fi
if [[ -z "$SDL3_LIB" || ! -f "$SDL3_LIB" ]]; then
  echo "Missing SDL3 runtime library for Steam Deck AppImage." >&2
  echo "Set SDL3_LIB=/path/to/libSDL3.so.0 or build on Linux with ldd support." >&2
  exit 1
fi
if [[ -z "$SDL3_TTF_LIB" || ! -f "$SDL3_TTF_LIB" ]]; then
  echo "SDL3_ttf runtime library does not exist: $SDL3_TTF_LIB" >&2
  exit 1
fi
if [[ -n "$VORBISFILE_LIB" && ! -f "$VORBISFILE_LIB" ]]; then
  echo "Vorbis runtime library does not exist: $VORBISFILE_LIB" >&2
  exit 1
fi

rm -rf "$APPDIR"
mkdir -p \
  "$APPDIR/usr/bin" \
  "$APPDIR/usr/lib/firestaff" \
  "$APPDIR/usr/share/firestaff/po" \
  "$APPDIR/usr/share/firestaff/scripts" \
  "$APPDIR/usr/share/applications" \
  "$APPDIR/usr/share/icons/hicolor/256x256/apps" \
  "$APPDIR/usr/share/doc/firestaff"

bash "$ROOT/scripts/package_license_notice.sh" "$APPDIR/usr/share/doc/firestaff/licenses"
bash "$ROOT/scripts/package_modern_assets.sh" "$APPDIR/usr/share" "$APPDIR/usr/share/doc/firestaff/licenses"
cp "$BIN_SRC" "$APPDIR/usr/bin/firestaff"
cp "$ARTPACK_STUDIO_BIN_SRC" "$APPDIR/usr/bin/firestaff_artpack_studio"
cp "$DUNGEON_STUDIO_BIN_SRC" "$APPDIR/usr/bin/firestaff_dungeon_studio"
cp "$SAVEGAME_EDITOR_BIN_SRC" "$APPDIR/usr/bin/firestaff_savegame_editor"
cp "$ROOT/assets/branding/firestaff-startup-intro.ppm" "$APPDIR/usr/share/firestaff/firestaff-startup-intro.ppm"
cp "$ROOT/assets/branding/firestaff-startup-dungeon-v2.ppm" "$APPDIR/usr/share/firestaff/firestaff-startup-dungeon-v2.ppm"
cp "$ROOT/assets/cards/platforms/platforms.ppm" "$APPDIR/usr/share/firestaff/firestaff-platform-cards.ppm"
for domain in startup-menu dm1 csb dm2 firestaff nexus theron; do
  cp "$ROOT"/po/"$domain".*.po "$APPDIR/usr/share/firestaff/po/"
done
chmod 0755 "$APPDIR/usr/bin/firestaff"
chmod 0755 "$APPDIR/usr/bin/firestaff_artpack_studio"
chmod 0755 "$APPDIR/usr/bin/firestaff_dungeon_studio"
chmod 0755 "$APPDIR/usr/bin/firestaff_savegame_editor"
cp -L "$SDL3_LIB" "$APPDIR/usr/lib/firestaff/libSDL3.so.0"
chmod 0755 "$APPDIR/usr/lib/firestaff/libSDL3.so.0"
cp -L "$SDL3_TTF_LIB" "$APPDIR/usr/lib/firestaff/$(basename "$SDL3_TTF_LIB")"
chmod 0755 "$APPDIR/usr/lib/firestaff/$(basename "$SDL3_TTF_LIB")"
if [[ -n "$VORBISFILE_LIB" ]]; then
  cp -L "$VORBISFILE_LIB" "$APPDIR/usr/lib/firestaff/libvorbisfile.so.3"
  chmod 0755 "$APPDIR/usr/lib/firestaff/libvorbisfile.so.3"
  LDD_OUTPUT="$(ldd "$VORBISFILE_LIB")"
  for soname in libvorbis.so.0 libogg.so.0; do
    runtime_lib="$(printf '%s\n' "$LDD_OUTPUT" | awk -v name="$soname" '$1 == name {print $3; exit}')"
    if [[ -n "$runtime_lib" && -f "$runtime_lib" ]]; then
      cp -L "$runtime_lib" "$APPDIR/usr/lib/firestaff/$soname"
      chmod 0755 "$APPDIR/usr/lib/firestaff/$soname"
    fi
  done
fi
if [[ -f "$ROOT/assets/branding/firestaff-logo.png" ]]; then
  cp "$ROOT/assets/branding/firestaff-logo.png" \
    "$APPDIR/usr/share/icons/hicolor/256x256/apps/firestaff.png"
else
  # AppImage requires a real root icon even when a branded source icon is
  # unavailable in a source checkout.  Emit a tiny opaque PNG fallback.
  python3 - "$APPDIR/usr/share/icons/hicolor/256x256/apps/firestaff.png" <<'PY'
import struct
import sys
import zlib

pixel = b'\x00\x22\xD7\xC8\xFF'
chunk = lambda kind, data: (struct.pack('>I', len(data)) + kind + data +
                            struct.pack('>I', zlib.crc32(kind + data) & 0xffffffff))
png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 1, 1, 8, 6, 0, 0, 0))
png += chunk(b'IDAT', zlib.compress(pixel)) + chunk(b'IEND', b'')
open(sys.argv[1], 'wb').write(png)
PY
fi
cp "$ROOT/README.md" "$APPDIR/usr/share/doc/firestaff/README.md"
if [[ -n "$RELEASE_NOTES_VERSION" ]]; then
  python3 "$ROOT/scripts/extract_release_notes.py" \
    --notes "$RELEASE_NOTES_SRC" \
    --version "$RELEASE_NOTES_VERSION" \
    --output "$APPDIR/usr/share/doc/firestaff/RELEASE_NOTES.md"
else
  cp "$RELEASE_NOTES_SRC" "$APPDIR/usr/share/doc/firestaff/RELEASE_NOTES.md"
fi

cat > "$APPDIR/firestaff.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Firestaff
Name[sv]=Firestaff
Comment=Firestaff source-faithful Dungeon Master engine
Comment[sv]=Källtrogen spelmotor för Dungeon Master
Exec=firestaff
Icon=firestaff
Categories=Game;RolePlaying;
Terminal=false
DESKTOP
cp "$APPDIR/firestaff.desktop" "$APPDIR/usr/share/applications/firestaff.desktop"
cat > "$APPDIR/usr/share/applications/firestaff-artpack-studio.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Firestaff Artpack Studio
Comment=Create and edit Firestaff V2.2 artpacks
Exec=firestaff_artpack_studio
Icon=firestaff
Categories=Graphics;Game;RolePlaying;
Terminal=false
DESKTOP
cat > "$APPDIR/usr/share/applications/firestaff-savegame-editor.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Firestaff Savegame Editor
Comment=Edit Firestaff savegame files
Exec=firestaff_savegame_editor
Icon=firestaff
Categories=Utility;Game;RolePlaying;
Terminal=false
DESKTOP
ln -sf usr/share/icons/hicolor/256x256/apps/firestaff.png "$APPDIR/firestaff.png"

cat > "$APPDIR/AppRun" <<'APPRUN'
#!/usr/bin/env sh
set -eu
HERE="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
export LD_LIBRARY_PATH="$HERE/usr/lib/firestaff:$HERE/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export FIRESTAFF_LOCALE_DIR="$HERE/usr/share/firestaff/po"
exec "$HERE/usr/bin/firestaff" "$@"
APPRUN
chmod 0755 "$APPDIR/AppRun"

mkdir -p "$OUT_DIR"
rm -f "$APPIMAGE_PATH"
APPIMAGE_EXTRACT_AND_RUN=1 ARCH=x86_64 LDAI_OUTPUT="$APPIMAGE_PATH" \
  "$LINUXDEPLOY" --appdir "$APPDIR" --output appimage
if [[ ! -f "$APPIMAGE_PATH" ]]; then
  echo "linuxdeploy did not create the expected AppImage: $APPIMAGE_PATH" >&2
  exit 1
fi
TTF_RESOLVED="$(LD_LIBRARY_PATH="$APPDIR/usr/lib/firestaff:$APPDIR/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
  ldd "$APPDIR/usr/bin/firestaff" | awk '/libSDL3_ttf[.]so/ {print $3; exit}')"
if [[ "$TTF_RESOLVED" != "$APPDIR/usr/lib/firestaff/"* ]]; then
  echo "Steam Deck AppImage does not resolve SDL3_ttf from its bundled runtime: $TTF_RESOLVED" >&2
  exit 1
fi
for staged_elf in "$APPDIR/usr/bin/"* "$APPDIR/usr/lib/firestaff/"*.so*; do
  [[ -f "$staged_elf" ]] || continue
  if LD_LIBRARY_PATH="$APPDIR/usr/lib/firestaff:$APPDIR/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" \
      ldd "$staged_elf" | grep -q 'not found'; then
    echo "Unresolved dependency in Steam Deck AppImage ELF: $staged_elf" >&2
    exit 1
  fi
done
chmod 0755 "$APPIMAGE_PATH"
ls -lh "$APPIMAGE_PATH"
