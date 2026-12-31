#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
VERSION="${VERSION:-0.2.9-preview}"
if [[ ! "$VERSION" =~ ^[0-9][A-Za-z0-9.+~_-]*$ ]]; then
  echo "Invalid package version: $VERSION" >&2
  exit 1
fi
ARCH_DEB="${ARCH_DEB:-$(dpkg --print-architecture 2>/dev/null || echo amd64)}"
ARCH_RPM="${ARCH_RPM:-$(uname -m)}"
RELEASE_NOTES_SRC="${RELEASE_NOTES_SRC:-$ROOT/README.md}"
RELEASE_NOTES_VERSION="${RELEASE_NOTES_VERSION:-}"
README_SRC="$ROOT/README.md"
BIN_SRC="$BUILD_DIR/firestaff"
ARTPACK_STUDIO_BIN_SRC="${ARTPACK_STUDIO_BIN_SRC:-$BUILD_DIR/artpack-studio-bundle/dist/firestaff_artpack_studio}"
DUNGEON_STUDIO_BIN_SRC="${DUNGEON_STUDIO_BIN_SRC:-$BUILD_DIR/dungeon-studio-bundle/dist/firestaff_dungeon_studio}"
SAVEGAME_EDITOR_BIN_SRC="${SAVEGAME_EDITOR_BIN_SRC:-$BUILD_DIR/savegame-editor-bundle/dist/firestaff_savegame_editor}"
OUT_DIR="${OUT_DIR:-$ROOT/release}"
PKG_NAME="firestaff"
SUMMARY="Firestaff native Dungeon Master engine"
DESCRIPTION="Firestaff provides source-faithful Dungeon Master compatibility work. This package does not bundle original game data."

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

mkdir -p "$OUT_DIR"
# Keep all analyzer/rpm temporary files inside this packaging task.
mkdir -p "$OUT_DIR/tmp"
export TMPDIR="$OUT_DIR/tmp"
DEPENDENCY_PYTHON="${DEPENDENCY_PYTHON:-$BUILD_DIR/artpack-studio-bundle/venv/bin/python}"
DEPENDENCY_DIR="$OUT_DIR/runtime-dependencies"
# Do not infer the linked SDK from whichever pkg-config is installed here.
: "${SDL_RUNTIME_VERSION:?Set SDL_RUNTIME_VERSION from the artifact build SDK}"
: "${TTF_RUNTIME_VERSION:?Set TTF_RUNTIME_VERSION from the artifact build SDK}"
"$DEPENDENCY_PYTHON" "$ROOT/scripts/linux_runtime_dependencies.py" \
  --executable "$BIN_SRC" \
  --bundle "$ARTPACK_STUDIO_BIN_SRC" \
  --bundle "$DUNGEON_STUDIO_BIN_SRC" \
  --bundle "$SAVEGAME_EDITOR_BIN_SRC" \
  --output-dir "$DEPENDENCY_DIR" \
  --sdl-version "$SDL_RUNTIME_VERSION" --ttf-version "$TTF_RUNTIME_VERSION" \
  --deb-arch "$ARCH_DEB" --rpm-arch "$ARCH_RPM"
SDL_RUNTIME_VERSION="$(cat "$DEPENDENCY_DIR/sdl.version")"
TTF_RUNTIME_VERSION="$(cat "$DEPENDENCY_DIR/ttf.version")"

# Debian package -------------------------------------------------------------
DEB_ROOT="$OUT_DIR/deb-stage/${PKG_NAME}_${VERSION}_${ARCH_DEB}"
rm -rf "$DEB_ROOT"
mkdir -p "$DEB_ROOT/DEBIAN" "$DEB_ROOT/usr/bin" "$DEB_ROOT/usr/share/doc/$PKG_NAME" "$DEB_ROOT/usr/share/pixmaps" "$DEB_ROOT/usr/share/applications" "$DEB_ROOT/usr/share/firestaff/po" "$DEB_ROOT/usr/share/firestaff/scripts"
bash "$ROOT/scripts/package_license_notice.sh" "$DEB_ROOT/usr/share/doc/firestaff/licenses"
bash "$ROOT/scripts/package_modern_assets.sh" "$DEB_ROOT/usr/share" "$DEB_ROOT/usr/share/doc/firestaff/licenses"
cp "$BIN_SRC" "$DEB_ROOT/usr/bin/firestaff"
cp "$ARTPACK_STUDIO_BIN_SRC" "$DEB_ROOT/usr/bin/firestaff_artpack_studio"
cp "$DUNGEON_STUDIO_BIN_SRC" "$DEB_ROOT/usr/bin/firestaff_dungeon_studio"
cp "$SAVEGAME_EDITOR_BIN_SRC" "$DEB_ROOT/usr/bin/firestaff_savegame_editor"
cp "$ROOT/assets/branding/firestaff-startup-intro.ppm" "$DEB_ROOT/usr/share/firestaff/firestaff-startup-intro.ppm"
cp "$ROOT/assets/branding/firestaff-startup-dungeon-v2.ppm" "$DEB_ROOT/usr/share/firestaff/firestaff-startup-dungeon-v2.ppm"
cp "$ROOT/assets/cards/platforms/platforms.ppm" "$DEB_ROOT/usr/share/firestaff/firestaff-platform-cards.ppm"
for domain in startup-menu dm1 csb dm2 firestaff nexus theron; do
  cp "$ROOT"/po/"$domain".*.po "$DEB_ROOT/usr/share/firestaff/po/"
done
chmod 0755 "$DEB_ROOT/usr/bin/firestaff"
chmod 0755 "$DEB_ROOT/usr/bin/firestaff_artpack_studio"
chmod 0755 "$DEB_ROOT/usr/bin/firestaff_dungeon_studio"
chmod 0755 "$DEB_ROOT/usr/bin/firestaff_savegame_editor"
cp "$README_SRC" "$DEB_ROOT/usr/share/doc/$PKG_NAME/README.md"
if [[ -n "$RELEASE_NOTES_VERSION" ]]; then
  python3 "$ROOT/scripts/extract_release_notes.py" \
    --notes "$RELEASE_NOTES_SRC" \
    --version "$RELEASE_NOTES_VERSION" \
    --output "$DEB_ROOT/usr/share/doc/$PKG_NAME/RELEASE_NOTES.md"
else
  cp "$RELEASE_NOTES_SRC" "$DEB_ROOT/usr/share/doc/$PKG_NAME/RELEASE_NOTES.md"
fi
if [[ -f "$ROOT/assets/branding/firestaff-logo.png" ]]; then
  cp "$ROOT/assets/branding/firestaff-logo.png" "$DEB_ROOT/usr/share/pixmaps/firestaff.png"
fi
cat > "$DEB_ROOT/usr/share/applications/firestaff.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Firestaff
Name[sv]=Firestaff
Comment=Source-faithful Dungeon Master engine
Comment[sv]=Källtrogen spelmotor för Dungeon Master
Exec=firestaff
Icon=firestaff
Categories=Game;RolePlaying;
Terminal=false
DESKTOP
cat > "$DEB_ROOT/usr/share/applications/firestaff-artpack-studio.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Firestaff Artpack Studio
Comment=Create and edit Firestaff V2.2 artpacks
Exec=firestaff_artpack_studio
Icon=firestaff
Categories=Graphics;Game;RolePlaying;
Terminal=false
DESKTOP
cat > "$DEB_ROOT/usr/share/applications/firestaff-dungeon-studio.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Firestaff Dungeon Studio
Comment=Create and edit Firestaff dungeon data
Exec=firestaff_dungeon_studio
Icon=firestaff
Categories=Graphics;Game;RolePlaying;
Terminal=false
DESKTOP
cat > "$DEB_ROOT/usr/share/applications/firestaff-savegame-editor.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Firestaff Savegame Editor
Comment=Edit Firestaff savegame files
Exec=firestaff_savegame_editor
Icon=firestaff
Categories=Utility;Game;RolePlaying;
Terminal=false
DESKTOP
DEB_DEPENDS="$(cat "$DEPENDENCY_DIR/debian.depends")"
cat > "$DEB_ROOT/DEBIAN/control" <<CONTROL
Package: $PKG_NAME
Version: $VERSION
Section: games
Priority: optional
Architecture: $ARCH_DEB
Maintainer: Firestaff Preview <noreply@github.com>
Depends: $DEB_DEPENDS
Description: $SUMMARY
 $DESCRIPTION
CONTROL
DEB_PATH="$OUT_DIR/${PKG_NAME}_${VERSION}_${ARCH_DEB}.deb"
rm -f "$DEB_PATH"
dpkg-deb --build --root-owner-group "$DEB_ROOT" "$DEB_PATH"

# RPM package ----------------------------------------------------------------
RPM_TOP="$OUT_DIR/rpmbuild"
RPM_ROOT="$RPM_TOP/BUILDROOT/${PKG_NAME}-${VERSION}-1.${ARCH_RPM}"
rm -rf "$RPM_TOP"
mkdir -p "$RPM_TOP/BUILD" "$RPM_TOP/RPMS" "$RPM_TOP/SOURCES" "$RPM_TOP/SPECS" "$RPM_TOP/SRPMS"
mkdir -p "$RPM_ROOT/usr/bin" "$RPM_ROOT/usr/share/doc/$PKG_NAME" "$RPM_ROOT/usr/share/pixmaps" "$RPM_ROOT/usr/share/applications" "$RPM_ROOT/usr/share/firestaff/po" "$RPM_ROOT/usr/share/firestaff/scripts"
bash "$ROOT/scripts/package_license_notice.sh" "$RPM_ROOT/usr/share/doc/firestaff/licenses"
bash "$ROOT/scripts/package_modern_assets.sh" "$RPM_ROOT/usr/share" "$RPM_ROOT/usr/share/doc/firestaff/licenses"
cp "$BIN_SRC" "$RPM_ROOT/usr/bin/firestaff"
cp "$ARTPACK_STUDIO_BIN_SRC" "$RPM_ROOT/usr/bin/firestaff_artpack_studio"
cp "$DUNGEON_STUDIO_BIN_SRC" "$RPM_ROOT/usr/bin/firestaff_dungeon_studio"
cp "$SAVEGAME_EDITOR_BIN_SRC" "$RPM_ROOT/usr/bin/firestaff_savegame_editor"
cp "$ROOT/assets/branding/firestaff-startup-intro.ppm" "$RPM_ROOT/usr/share/firestaff/firestaff-startup-intro.ppm"
cp "$ROOT/assets/branding/firestaff-startup-dungeon-v2.ppm" "$RPM_ROOT/usr/share/firestaff/firestaff-startup-dungeon-v2.ppm"
cp "$ROOT/assets/cards/platforms/platforms.ppm" "$RPM_ROOT/usr/share/firestaff/firestaff-platform-cards.ppm"
for domain in startup-menu dm1 csb dm2 firestaff nexus theron; do
  cp "$ROOT"/po/"$domain".*.po "$RPM_ROOT/usr/share/firestaff/po/"
done
chmod 0755 "$RPM_ROOT/usr/bin/firestaff"
chmod 0755 "$RPM_ROOT/usr/bin/firestaff_artpack_studio"
chmod 0755 "$RPM_ROOT/usr/bin/firestaff_dungeon_studio"
chmod 0755 "$RPM_ROOT/usr/bin/firestaff_savegame_editor"
cp "$README_SRC" "$RPM_ROOT/usr/share/doc/$PKG_NAME/README.md"
if [[ -n "$RELEASE_NOTES_VERSION" ]]; then
  cp "$DEB_ROOT/usr/share/doc/$PKG_NAME/RELEASE_NOTES.md" \
    "$RPM_ROOT/usr/share/doc/$PKG_NAME/RELEASE_NOTES.md"
else
  cp "$RELEASE_NOTES_SRC" "$RPM_ROOT/usr/share/doc/$PKG_NAME/RELEASE_NOTES.md"
fi
RPM_ICON_ENTRY=""
if [[ -f "$ROOT/assets/branding/firestaff-logo.png" ]]; then
  cp "$ROOT/assets/branding/firestaff-logo.png" "$RPM_ROOT/usr/share/pixmaps/firestaff.png"
  RPM_ICON_ENTRY="/usr/share/pixmaps/firestaff.png"
fi
cp "$DEB_ROOT/usr/share/applications/firestaff.desktop" "$RPM_ROOT/usr/share/applications/firestaff.desktop"
cp "$DEB_ROOT/usr/share/applications/firestaff-artpack-studio.desktop" "$RPM_ROOT/usr/share/applications/firestaff-artpack-studio.desktop"
cp "$DEB_ROOT/usr/share/applications/firestaff-dungeon-studio.desktop" "$RPM_ROOT/usr/share/applications/firestaff-dungeon-studio.desktop"
cp "$DEB_ROOT/usr/share/applications/firestaff-savegame-editor.desktop" "$RPM_ROOT/usr/share/applications/firestaff-savegame-editor.desktop"
cat > "$RPM_TOP/SPECS/firestaff.spec" <<SPEC
%define _build_id_links none
Name:           $PKG_NAME
Version:        ${VERSION//-/_}
Release:        1%{?dist}
Summary:        $SUMMARY
License:        MIT
URL:            https://github.com/yeager/firestaff
AutoReqProv:    yes
Requires:       SDL3 >= $SDL_RUNTIME_VERSION
Requires:       SDL3_ttf >= $TTF_RUNTIME_VERSION
Requires:       libvorbis
$(sed 's/^/Requires:       /' "$DEPENDENCY_DIR/rpm.requires")

%description
$DESCRIPTION

%files
/usr/bin/firestaff
/usr/bin/firestaff_artpack_studio
/usr/bin/firestaff_dungeon_studio
/usr/bin/firestaff_savegame_editor
/usr/share/doc/$PKG_NAME/README.md
/usr/share/doc/$PKG_NAME/RELEASE_NOTES.md
/usr/share/doc/$PKG_NAME/licenses/
/usr/share/applications/firestaff.desktop
/usr/share/applications/firestaff-artpack-studio.desktop
/usr/share/applications/firestaff-dungeon-studio.desktop
/usr/share/applications/firestaff-savegame-editor.desktop
/usr/share/firestaff/firestaff-startup-intro.ppm
/usr/share/firestaff/firestaff-startup-dungeon-v2.ppm
/usr/share/firestaff/firestaff-platform-cards.ppm
/usr/share/firestaff/po/*.po
/usr/share/firestaff/creatures/
/usr/share/firestaff/csb/
/usr/share/firestaff/upscale/
$RPM_ICON_ENTRY
SPEC
# `--buildroot` is the documented command-line contract.  A `buildroot`
# macro happens to work with older rpm releases, but rpm 6 ignores it here
# and silently selects its generated empty BUILDROOT instead.
rpmbuild --define "_topdir $RPM_TOP" --buildroot "$RPM_ROOT" --target "$ARCH_RPM" -bb "$RPM_TOP/SPECS/firestaff.spec"
RPM_PATH="$(find "$RPM_TOP/RPMS" -type f -name '*.rpm' | head -1)"
cp "$RPM_PATH" "$OUT_DIR/${PKG_NAME}-${VERSION}.${ARCH_RPM}.rpm"

# Verify the actual output packages, not just the input control/spec text.
dpkg-deb -f "$DEB_PATH" Depends > "$DEPENDENCY_DIR/debian.actual-depends"
[[ "$(cat "$DEPENDENCY_DIR/debian.actual-depends")" == "$DEB_DEPENDS" ]]
rpm -qp --requires "$OUT_DIR/${PKG_NAME}-${VERSION}.${ARCH_RPM}.rpm" \
  > "$DEPENDENCY_DIR/rpm.actual-requires"
while IFS= read -r requirement; do
  grep -Fxq -- "$requirement" "$DEPENDENCY_DIR/rpm.actual-requires"
done < "$DEPENDENCY_DIR/rpm.requires"
grep -Fxq "SDL3 >= $SDL_RUNTIME_VERSION" "$DEPENDENCY_DIR/rpm.actual-requires"
grep -Fxq "SDL3_ttf >= $TTF_RUNTIME_VERSION" "$DEPENDENCY_DIR/rpm.actual-requires"
grep -Fxq 'libvorbis' "$DEPENDENCY_DIR/rpm.actual-requires"

ls -lh "$DEB_PATH" "$OUT_DIR/${PKG_NAME}-${VERSION}.${ARCH_RPM}.rpm"
