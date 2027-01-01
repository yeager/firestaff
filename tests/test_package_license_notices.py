#!/usr/bin/env python3
"""Check that each release packager includes the libxmp-lite MIT notice."""
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SCRIPTS = ROOT / "scripts"
NOTICE = ROOT / "third_party/libxmp-lite/LICENSE"
DESTINATIONS = {
    "package_macos_preview.sh": ["$RESOURCES_DIR"],
    "package_linux_preview.sh": [
        "$DEB_ROOT/usr/share/doc/firestaff/licenses",
        "$RPM_ROOT/usr/share/doc/firestaff/licenses",
    ],
    "package_windows_preview.sh": ["$STAGE_DIR/licenses"],
    "package_steamdeck_preview.sh": ["$PKG_ROOT/usr/share/doc/firestaff/licenses"],
    "package_steamdeck_appimage.sh": ["$APPDIR/usr/share/doc/firestaff/licenses"],
    "package_ios.sh": ["${BUNDLE_DIR}/licenses"],
    "package_android.sh": ["${APK_STAGING}/assets/licenses"],
}


def main():
    notice = NOTICE.read_bytes()
    assert b"Permission is hereby granted" in notice
    assert b"Claudio Matsuoka" in notice
    for script, destinations in DESTINATIONS.items():
        text = (SCRIPTS / script).read_text(encoding="utf-8")
        for destination in destinations:
            assert f'package_license_notice.sh" "{destination}"' in text, (
                script, destination
            )
        if shutil.which("bash"):
            subprocess.run(["bash", "-n", str(SCRIPTS / script)], check=True)
    if shutil.which("bash"):
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run(
                ["bash", str(SCRIPTS / "package_license_notice.sh"), tmp],
                check=True,
            )
            assert (Path(tmp) / "libxmp-lite-LICENSE.txt").read_bytes() == notice
            fonts = (ROOT / "assets/fonts/OFL.txt").read_bytes()
            assert b"SIL OPEN FONT LICENSE" in fonts
            assert (Path(tmp) / "Alegreya-OFL.txt").read_bytes() == fonts
    print("Release license notice regression: PASS")


if __name__ == "__main__":
    main()
