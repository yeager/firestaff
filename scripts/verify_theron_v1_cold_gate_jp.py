#!/usr/bin/env python3
"""Verify the private bounded cold JP gate capture without exposing media."""
import hashlib
import os
import pathlib
import sys

SHA256 = "6faa89cac6c64f78e637464d8367eabcb78ea71638c2a48484a0065f401c5f56"


def verify(path):
    data = pathlib.Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != SHA256:
        raise ValueError("unexpected capture identity")
    fields = dict(part.split("=", 1) for part in data.decode("ascii").split())
    expected = {"gate": "0", "frame": "4232", "pc": "cb9a", "pose": "010000",
                "enabled": "01", "busy": "00", "count": "00", "seed": "2942",
                "override": "00" * 7, "stage": "00" * 715, "text": "00" * 112}
    if fields != expected:
        raise ValueError("unexpected cold gate state")


if __name__ == "__main__":
    path = sys.argv[1] if len(sys.argv) == 2 else os.environ.get("FIRESTAFF_THERON_V1_COLD_GATE_JP")
    if len(sys.argv) > 2:
        raise SystemExit("usage: verify_theron_v1_cold_gate_jp.py [PRIVATE_CAPTURE]")
    if not path:
        raise SystemExit(77)
    try:
        verify(path)
    except (OSError, ValueError) as exc:
        raise SystemExit(str(exc)) from exc
    print("PASS: authenticated cold JP gate snapshot")
