"""Verify the private US frame 2951 scanline capture before native replay."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys

prefix = os.environ.get("FIRESTAFF_THERON_US_SCANOUT_2951_PREFIX")
surface = os.environ.get("FIRESTAFF_THERON_US_SCANOUT_2951_SURFACE")
if not prefix or not surface:
    print("SKIP: private US scanout capture unavailable")
    sys.exit(77)
if len(sys.argv) != 2:
    sys.exit("usage: test_theron_v1_scanout_reference.py native-test")
expected = {
    Path(prefix + ".vram-lines"): "3938bbadb15c5d330f73732a3ba282f12d3b571c355c9d8c7cf3c5d45ba02e52",
    Path(prefix + ".sat"): "a23bbdb92c13455e1c7a40ad08b8afae2f59480eb5e33136b880bc8bdf769369",
    Path(prefix + ".vce"): "58c6fca4ca50d2433955453be234a40687de494d8ac8ac0b346e76e919c06e99",
    Path(prefix + ".vdc-state"): "2390ae5ddbd036b47bfbb5b64d497327169ab9528e2f9207232b68aaaf69e1f8",
    Path(surface): "0230b6d3b9028d7978af6abb6af1d390ca9e380c79f286a16f42905b3c9a84a7",
}
for path, digest in expected.items():
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        sys.exit(f"FAIL: capture identity mismatch: {path.name}")
sys.exit(subprocess.run([sys.argv[1], prefix, surface], check=False).returncode)
