#!/usr/bin/env python3
"""Verify the reference $4002 through first System Card IRQ RTI capture."""
import argparse
import hashlib
from pathlib import Path

from verify_direct_boot_ram_rbw import OFFSETS, ROW, verify

# The source reset clears $2200..$3FFF with TII and writes $2227=$1F.
# $2241/$2249 count VBlanks. $2228 reflects the reference RUN hold.
EXTRA_PC = {
    0x241: 0xe88a, 0x20c: 0xe892, 0x20d: 0xe892,
    0x210: 0xe89b, 0x211: 0xe89b, 0x21f: 0xe509,
    0x249: 0xe8a5, 0x228: 0xe4ae, 0x229: 0xe4ae,
    0x22a: 0xe4ae, 0x22b: 0xe4ae, 0x22c: 0xe4ae, 0x227: 0xe4e1,
}
DIGESTS = {
    "US": "ba360410559c08017339485d84cb408ef7da8eaae84d3a10689080a38f68b2a9",
    "JP": "ba21332e16b7f48baeb682ccdae1aadeb9ca22d1f5138dabbba96c6b08ca945a",
}

def verify_first_irq(region, trace, ram, done):
    if done != "first_irq_return\n":
        raise ValueError("capture did not reach the first System Card RTI")
    if len(ram) != 8192:
        raise ValueError("entry RAM must contain exactly 8192 bytes")
    values, base_rows = {}, []
    counters = 0x58 if region == "US" else 0x57
    nonzero = {0x241: counters, 0x249: counters, 0x228: 8, 0x227: 0x1f}
    for line in trace.splitlines():
        match = ROW.fullmatch(line)
        if not match:
            raise ValueError("invalid trace row: " + line)
        offset, value, pc, physical = (int(x, 16) for x in match.groups())
        if offset in values or physical > 0x1fffff or offset not in OFFSETS | EXTRA_PC.keys():
            raise ValueError(f"unexpected or repeated offset {offset:04x}")
        if ram[offset] != value:
            raise ValueError(f"entry RAM mismatch at {offset:04x}")
        if offset in OFFSETS:
            base_rows.append(line)
        elif pc != EXTRA_PC[offset] or value != nonzero.get(offset, 0):
            raise ValueError(f"IRQ evidence mismatch at {offset:04x}")
        values[offset] = value
    verify(region, "\n".join(base_rows), ram)
    if values.keys() != OFFSETS | EXTRA_PC.keys():
        raise ValueError("missing observed offsets")
    canonical = b"".join(i.to_bytes(2, "little") + bytes([values[i]]) for i in sorted(values))
    digest = hashlib.sha256(canonical).hexdigest()
    if digest != DIGESTS[region]:
        raise ValueError("canonical digest mismatch")
    return digest

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--region", choices=DIGESTS, required=True)
    for name in ("trace", "entry-ram", "done"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    try:
        digest = verify_first_irq(args.region, args.trace.read_text(encoding="ascii"),
                                  args.entry_ram.read_bytes(), args.done.read_text(encoding="ascii"))
    except (ValueError, OSError, UnicodeError) as error:
        parser.exit(1, str(error) + "\n")
    print(f"{args.region}: {len(OFFSETS) + len(EXTRA_PC)} observed offsets, SHA-256 {digest}")

if __name__ == "__main__":
    main()
