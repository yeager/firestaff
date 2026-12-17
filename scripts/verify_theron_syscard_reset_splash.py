#!/usr/bin/env python3
"""Offline-only System Card splash source verification. No firmware is distributed."""
import hashlib
import os
from pathlib import Path


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def main():
    path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if not path:
        print("SKIP: private System Card 3 firmware not staged")
        return 77
    raw = Path(path).read_bytes()
    if len(raw) != 262656 or sha256(raw) != (
            "df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1"):
        raise ValueError("Unexpected System Card 3 image")
    rom = raw[512:]
    # Bank 1 maps CPU $C000-$DFFF. The code at $CCBD-$CCF8 writes
    # 4096 words through VDC ports 2/3, then executes TIA $8000,$0002,$2000.
    # This verifies the bounded source and the bank $16 payload identity only.
    # It does not establish that the transferred pixels are unobservable.
    for lo, hi, digest in (
        (0x11b, 0x1a4, "111c0c29d78ef53de202bbe231bee990ed5b341540a30fb7647039a938c3e896"),
        (0x2c17, 0x2c9e, "fd509a25dbabf0786eb6834ffb403531fedf2fb86e5024f1b8de8475434ab7b0"),
        (0x600, 0x621, "1d6810c0b84e2cd53598e3ca1ebfeba33a19fffb55b1abbb77d6e70c53caf817"),
        (0x118, 0x12c, "266246ebb133caff02a83e84359f4b3a69197fe082443cb53fdda1ce3643d909"),
        (0x10a9, 0x1104, "9695cbf87ed12e46873cc43ad2b1cef0d7c870ee824de8ce4310fa62d746b1e2"),
        (0xff1, 0x102d, "a7290ef5bd74868b2d3dfe136535f59906a316c3d0e021bd94e1f38dd628cd69"),
        (0x1309, 0x1337, "2c287ee10c23f8b64db912b5a67658ff203a188a87ecf1c2e07d0e9dfd4a62bc"),
        (0xa3b, 0xa79, "6b1d3fa3906f7821eeff7d55440c4171904a84831aa6ce764c18de7072c8217e"),
        (0x19c5, 0x1a27, "efc8a526874551cd9504650b180d59cc503420c52b8144b1010741f007b1873d"),
        (0x109b, 0x10a9, "e30b3b9e48e0cffc9b322e52dad7137ab851b9874b511e403ff96a7ce6f0b4c2"),
        (0x28e6, 0x28ed, "05e4a1511914427c36bc96bb6a0ad98df4e52e8462f134fb71c40f12fa50102a"),
        (0x10c, 0x119, "2f68a05901b2ee52959e63ea6e349f60df2d5100a0c4e8b64d898f4d2c8d979b"),
        (0x1091, 0x10f9, "85a9b8912a5f4a9c92b4f5f46bc7418cdf45b4c9c9a0921a3795c96b14300ef2"),
        (0x1900, 0x19c5, "2d843d8969a48029db50e42246bd17f92b20f2fc5feeea664e0f91778f870113"),
        (0x1a27, 0x1a3b, "2637f6be96dad3eb03288f8722fb8069b2620e46ba44c95cad48b390d2fdde8d"),
        (0x28c4, 0x28e9, "65d0c4bcc6db0bb821361a6d7ad05fc89b8729db37dc50955cf6d14d4c8fadd3"),
        (0x1e92, 0x1ec2, "77cae5fef9cb3c119d59f5c5e21c732b5ec51e120606ad3955fb0cf57296117b"),
        (0x286b, 0x28c4, "392d839c1340063cf245e98099511c753eec9bd7c254a8df0f7911aaf49396c6"),
        (0x2922, 0x297b, "0b442672901f5a4f632e16a0aba2151ede48de7370059d61caf283d0a3c4c43e"),
        (0x2cbd, 0x2cf9, "544b5bc50ac4fdd2b5600131426fb31463c96197e4425b33085e60032bfb9f3b"),
        (0x2c000, 0x2e000, "f6318015102f6982dbc4357cc492d213579c20f3112689d0195a8e62b2d5dbc8"),
    ):
        if sha256(rom[lo:hi]) != digest:
            raise ValueError(f"Unexpected ROM window {lo:05x}")
    if rom[0x2ceb:0x2cf2] != bytes.fromhex("e3 00 80 02 00 00 20"):
        raise ValueError("Unexpected TIA instruction")
    # Verify only the decoded UI structure, never distribute glyph payload.
    # $C950 reads a header (high byte, X, Y), followed by an $FF-
    # terminated stream. A second $FF terminates the record list.
    bank = rom[0x2000:0x4000]
    expected = {
        0x97b: [(0,0,1,11,29),(0x21,0,15,10,1),(0x26,0,1,12,29),
                (0x47,16,30,11,2),(0x4d,16,30,12,2),(0x53,0,21,14,9),
                (0x60,0,6,23,20),(0x78,0,6,25,20)],
        0xa0c: [(0,0,8,3,15),(0x13,0,8,4,16),(0x27,0,17,5,2),
                (0x2d,0,11,7,10),(0x3b,0,11,8,10)],
        0xa56: [(0,0,8,5,15),(0x13,0,8,6,16),(0x27,0,17,7,2)],
        0xa84: [(0,16,8,18,16)],
        0xa99: [(0,0,7,20,19)],
        0xab1: [(0,16,8,18,16)],
    }
    for start, records in expected.items():
        offset = start
        structure = []
        while bank[offset] != 0xff:
            position = offset
            high, x, y = bank[offset:offset+3]
            offset += 3
            first = offset
            while bank[offset] != 0xff:
                offset += 1
            structure.append((position-start, high, x, y, offset-first))
            offset += 1
            if len(structure) > len(records):
                raise ValueError("Unexpected UI record count")
        if structure != records:
            raise ValueError(f"Unexpected UI display structure at {start:04x}")
    # $CA9C starts inside an existing run. Only its stream length and
    # terminators are projected by the cold owner.
    if bank[0xa9c:0xaaf].find(b"\xff") != -1 or bank[0xaaf:0xab1] != b"\xff\xff":
        raise ValueError("Unexpected counter display continuation")
    print("PASS: authentic bounded splash code and UI structure")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
