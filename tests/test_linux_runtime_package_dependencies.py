#!/usr/bin/env python3
"""Keep Linux runtime package dependencies aligned with shipped tools."""

from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]


def fail(message: str) -> None:
    raise SystemExit(f"FAIL: {message}")


def main() -> None:
    debian = (ROOT / "debian/control").read_text(encoding="utf-8")
    package_blocks = re.split(r"\n\s*\n", debian)
    firestaff = next((block for block in package_blocks
                      if re.search(r"(?m)^Package: firestaff$", block)), "")
    required_deb = {
        "python3", "python3-pil", "python3-pil.imagetk", "python3-tk"
    }
    depends = next((line.partition(":")[2] for line in firestaff.splitlines()
                    if line.startswith("Depends:")), "")
    missing_deb = sorted(package for package in required_deb
                         if not re.search(rf"(?<![\w.+-]){re.escape(package)}(?![\w.+-])", depends))
    if not firestaff or missing_deb:
        fail(f"Debian firestaff Depends misses Artpack Studio runtime packages: {missing_deb}")

    rpm = (ROOT / "packaging/rpm/firestaff.spec").read_text(encoding="utf-8")
    rpm_header = rpm.split("%description", 1)[0]
    required_rpm = {"python3", "python3-pillow", "python3-pillow-tk", "python3-tkinter"}
    rpm_requires = {line.split(":", 1)[1].strip()
                    for line in rpm_header.splitlines()
                    if line.startswith("Requires:")}
    if not required_rpm.issubset(rpm_requires):
        fail(f"RPM Requires misses Artpack Studio runtime packages: "
             f"{sorted(required_rpm - rpm_requires)}")

    linux_preview = (ROOT / "scripts/package_linux_preview.sh").read_text(encoding="utf-8")
    deb_preview = re.search(r'^DEB_DEPENDS="([^"]+)"', linux_preview, re.MULTILINE)
    rpm_preview_match = re.search(
        r'cat > "\$RPM_TOP/SPECS/firestaff\.spec" <<SPEC\n(.*?)\nSPEC\n',
        linux_preview,
        re.DOTALL,
    )
    rpm_preview = rpm_preview_match.group(1) if rpm_preview_match else ""
    if not deb_preview or re.search(r"\bpython3\b", deb_preview.group(1)):
        fail("Linux preview .deb must not require host Python for one-file studio bundles")
    if re.search(r"(?m)^Requires:\s+python3\s*$", rpm_preview):
        fail("Linux preview RPM must not require host Python for one-file studio bundles")

    steamdeck = (ROOT / "scripts/package_steamdeck_preview.sh").read_text(encoding="utf-8")
    runtime = re.search(r"STEAMDECK_RUNTIME_DEPENDS=\(([^)]*)\)", steamdeck)
    if not runtime or set(runtime.group(1).split()) != {"sdl3_ttf", "libvorbis"}:
        fail("Steam Deck package must require SDL3_ttf and Vorbis, with bundled SDL3")

    appimage = (ROOT / "scripts/package_steamdeck_appimage.sh").read_text(encoding="utf-8")
    if 'cp -L "$SDL3_TTF_LIB"' not in appimage or "--output appimage" not in appimage:
        fail("Steam Deck AppImage must stage SDL3_ttf and run dependency bundling")
    if '"$LINUXDEPLOY" --appdir "$APPDIR" --output appimage' not in appimage:
        fail("Steam Deck AppImage must use linuxdeploy to bundle linked ELF dependencies")
    if 'export LD_LIBRARY_PATH="$HERE/usr/lib/firestaff:$HERE/usr/lib' not in appimage:
        fail("Steam Deck AppRun must search both packaged library directories")
    if "ldd \"$staged_elf\" | grep -q 'not found'" not in appimage:
        fail("Steam Deck AppImage must fail packaging when an ELF dependency is unresolved")

    print("ok: Linux runtime dependencies match the packaged applications")


if __name__ == "__main__":
    main()
