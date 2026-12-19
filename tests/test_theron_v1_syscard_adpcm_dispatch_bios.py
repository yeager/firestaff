#!/usr/bin/env python3
"""Verify the private System Card 3 routines used by the ADPCM adapter."""
import hashlib
import os
import re
from pathlib import Path

def main():
    path = os.environ.get("FIRESTAFF_THERON_SYSCARD3_RAW")
    if not path:
        print("SKIP: private System Card 3 firmware not staged")
        return 77
    data = Path(path).read_bytes()
    if len(data) != 262656 or hashlib.md5(data).hexdigest() != "ff1a674273fe3540ccef576376407d1d":
        raise ValueError("Unexpected System Card 3 identity")
    def span(lo, hi):
        return data[512+lo-0xe000:512+hi-0xe000]
    for lo, hi, digest in [
        (0xe03c,0xe048,"e2f8d951970ada7ad29f6def8f738d747e8593afb612f3c63e410586e395d229"),
        (0xf5c6,0xf61f,"e0cf9481fe7506f7fd5155c4a7ad17648c1464fb28940d5224569016f05af36d"),
        (0xf6c1,0xf6db,"c050742f09671fdd52eef1a162bc9d509aa2404fec51e96d1bafdac40a29f582"),
        (0xf6db,0xf6f5,"58dcbf6f0542148e30ed786f080e73dd8140ded900b831af3aa3402052d3b4b4"),
    ]:
        if hashlib.sha256(span(lo,hi)).hexdigest() != digest:
            raise ValueError(f"Unexpected BIOS routine at {lo:04x}")
    source = (Path(__file__).resolve().parents[1] /
              "src/theron/theron_v1_native_reset_irq2.c").read_text()
    match = re.search(r"static const uint8_t transfer_math\[\]=\{([^}]+)\}", source)
    if not match:
        raise ValueError("Missing IRQ2 transfer arithmetic source guard")
    expected = bytes(int(x.strip(), 0) for x in match.group(1).split(","))
    if len(expected) != 0x35 or span(0xf68c, 0xf6c1) != expected:
        raise ValueError("Unexpected IRQ2 transfer arithmetic source")
    print("PASS: authentic System Card 3 ADPCM and IRQ2 transfer routines")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
