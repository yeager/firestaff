#!/usr/bin/env python3
"""Verify the cold $A000 classification and actual return X boundaries."""
import hashlib
import os
from pathlib import Path
import sys

SHA256 = "2d29cfff0160ba80fa5e21b37ca19863a1e5d9eec6db17c8e3a5bce3cefe4393"


def main():
    path = os.environ.get("FIRESTAFF_THERON_A000_RETURN_TRACE")
    if not path:
        print("SKIP: private A000 return trace not staged")
        return 77
    try:
        raw = Path(path).read_bytes()
        if hashlib.sha256(raw).hexdigest() != SHA256:
            raise ValueError("unexpected capture hash")
        lines = raw.decode("ascii").splitlines()
        if lines[0] != "FIRESTAFF_THERON_SCENE_BOUNDARY_TRACE_V1" or lines[-1] != "end complete=1":
            raise ValueError("incomplete trace")
        rows = [dict(x.split("=", 1) for x in line.split()) for line in lines[1:-1]]
        if [int(r["seq"]) for r in rows] != list(range(len(rows))):
            raise ValueError("invalid event sequence")
        if (rows[0]["pc"], rows[0]["pose"], rows[426]["pc"], rows[426]["pose"]) != (
                "c7de", "000001", "a097", "020301"):
            raise ValueError("unexpected draw or display entry")
        for start, end in ((428, 444), (446, 462)):
            chunk = rows[start:end+1]
            pcs = [r["pc"] for r in chunk]
            for pc in ("a000", "a013", "a015", "a016", "a018", "59a3"):
                if pcs.count(pc) != 1:
                    raise ValueError(f"unexpected {pc} count")
            by_pc = {r["pc"]: r for r in chunk}
            final_pc = "a0cb" if start == 428 else "a0d3"
            if pcs[-1] != final_pc:
                raise ValueError("unexpected return")
            tile_class = int(by_pc["a013"]["a"], 16) & 0xe0
            if (int(by_pc["a016"]["x"], 16) != tile_class or
                int(by_pc["a018"]["x"], 16) != tile_class or
                int(by_pc["59a3"]["x"], 16) != tile_class or
                int(by_pc[final_pc]["x"], 16) != tile_class):
                raise ValueError("unexpected live classification or return X")
    except (OSError, ValueError, KeyError, IndexError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    print("PASS: authenticated A000 live classification and return X")
    return 0


if __name__ == "__main__":
    sys.exit(main())
