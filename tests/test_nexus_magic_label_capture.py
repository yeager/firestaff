"""Compare the MAGIC heading upload with a bounded Ymir VDP2 capture."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys


def checked(path, digest):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"Capture identity mismatch: {path}")
    return data


def main():
    root = os.environ.get("FIRESTAFF_NEXUS_MAGIC_WINDOW_VDP")
    if not root or len(sys.argv) != 2:
        return 77
    root = Path(root)
    folder = root / "magic-vdp-frame5"
    if not (root / "MENU.BPK").is_file() or not (root / "wram-hi.bin").is_file() or not folder.is_dir():
        return 77
    checked(root / "MENU.BPK", "740ab2a864f04b89cddb172ce2560044fcc8c6a7f98ae2fe50461aa8da886636")
    prefix = "vdp1-{}-vdp2-0-vdp2-{}.bin"
    before = checked(folder / prefix.format(5, "vram"), "6a5660371b4814156efdb6d62f80b884b2515b1014b075366666aa1d071dd711")
    after = checked(folder / prefix.format(7, "vram"), "13abf6999d4b2a06b8286954bd603bbc47181d0456c396c337cc45a92bd1c3d8")
    cram = checked(folder / prefix.format(7, "cram"), "61091ef6e57319e368c77274cd25d9b48877ddd105e80455821b587ca4056b3e")
    regs = checked(folder / prefix.format(7, "registers"), "e26d0632deaad24ae9672eff670536749cf86ae34fdf39b7ad8e06999ee9d607")
    actual = subprocess.check_output([sys.argv[1], "--label", str(root / "MENU.BPK")],
                                     input=before + cram + regs[:0x120])
    if actual != after:
        raise SystemExit("MAGIC heading upload differs from the captured VDP2 image")
    ram = checked(root / "wram-hi.bin", "62b4f015138cd0c0a1dcf0436660f9d9a92509a02383dd283f400c52a916348b")
    count = struct.unpack_from(">H", ram, 0x80090)[0]
    leader = struct.unpack_from(">I", ram, 0x8009c)[0]
    if not 0 <= leader < count <= 4:
        raise SystemExit("Unexpected captured leader context")
    offset = int(subprocess.check_output([sys.argv[1], "--active-row"], input=ram))
    if offset != 0x7fba0 + leader * 0x13c:
        raise SystemExit("Active champion row differs from the captured leader")
    print("PASS: retail MAGIC heading matches the complete captured VDP2 image")
    return 0


if __name__ == "__main__":
    sys.exit(main())
