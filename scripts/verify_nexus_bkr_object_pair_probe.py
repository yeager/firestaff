#!/usr/bin/env python3
"""Verify Ymir's non-skipped object-pair stores using the diagnostic card."""

import argparse
import hashlib
from pathlib import Path

from make_nexus_bkr_object_pair_probe import make_probe
from make_nexus_bkr_stat_probe import payload_offsets
from verify_nexus_bkr_level_table_trace import require, store_tuple, stores, trace, word


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("evidence", type=Path)
    parser.add_argument("--mode", choices=("pair", "flag"), default="pair")
    args = parser.parse_args()
    try:
        image = (args.evidence / "diagnostic.bkr").read_bytes()
        require(image == make_probe(args.original.read_bytes(), args.mode), "diagnostic card differs")
        require(hashlib.sha256(image).hexdigest() ==
                ({"pair": "1f393952d3ee33a059ae5bb8cfe9d1bdf1165cd1b776c698fac5d49d85838704",
                  "flag": "4097577f88042ca6ef8056950e7335b48522dc7ab42e73eb96edd327e0da8063"}
                 [args.mode]),
                "unexpected diagnostic card hash")
        payload = bytes(image[i] for i in payload_offsets(image))
        section = word(payload, 0x30)
        record = section + word(payload, section + 0x24) + 4
        pair = payload[record + 8:record + 10]
        rows = trace(args.evidence)
        if args.mode == "flag":
            initial = [r for r in stores(rows, 0x0603d300, 0x0603d536)
                       if int(r["address"], 0) == 0x06080cec]
            flag = stores(rows, 0x060312cc, 0x060314e8)
            require(len(initial) == len(flag) == 1 and store_tuple(initial[0]) == (0x06080cec, 2, 3) and
                    store_tuple(flag[0]) == (0x06080cec, 2, 0x203), "direct flag store differs")
            pointer_rows = trace(args.evidence / "pointer")
            before = stores(pointer_rows, 0x06033f7e, 0x06033fa4)
            indirect = stores(pointer_rows, 0x060312cc, 0x060314f2)
            require(len(before) == len(indirect) == 1 and
                    store_tuple(before[0]) == (0x0607a584, 4, 0x21) and
                    store_tuple(indirect[0]) == (0x0607a584, 4, 0x221),
                    "indirect flag store differs")
            timeline = trace(args.evidence / "timeline")
            for pc, expected in ((0x0602d67e, (0x06079b50, 1, 0x80)),
                                 (0x0602d682, (0x06079b54, 4, 0x0607a584)),
                                 (0x0602d686, (0x06079b51, 1, 0)),
                                 (0x0602d68a, (0x06079b52, 2, 1))):
                observed = stores(timeline, 0x0602d650, pc)
                require(len(observed) == 1 and store_tuple(observed[0]) == expected,
                        "object timeline event differs")
            print("PASS: diagnostic object flag stores match Ymir")
            return
        for pc, address, value in ((0x060313f0, 0x06080d3c, pair[0]),
                                   (0x06031400, 0x06080d3e, pair[1])):
            observed = stores(rows, 0x060312cc, pc)
            require(len(observed) == 1 and store_tuple(observed[0]) == (address, 2, value),
                    "object pair store differs")
        for pc in (0x06031430, 0x06031440, 0x06031470, 0x06031482, 0x060314b4, 0x060314c4):
            require(not stores(rows, 0x060312cc, pc), "unexpected skipped-pair store")
    except (OSError, ValueError, IndexError, KeyError) as error:
        parser.exit(1, f"FAIL: {error}\n")
    print("PASS: diagnostic object pair stores match Ymir")


if __name__ == "__main__":
    main()
